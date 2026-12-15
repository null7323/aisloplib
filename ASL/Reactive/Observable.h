#pragma once

// ============================================================================
//  ASL/Reactive/Observable.h
//  事件流（对应 System.Reactive 的 IObservable<T> / IObserver<T> / Subject<T>）
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.IObservable<T>            → Reactive::IObservable<T>
//    System.IObserver<T>              → Reactive::IObserver<T>
//    System.Reactive.Subjects.Subject<T>
//                                     → Reactive::Subject<T>
//    BehaviorSubject<T>               → Reactive::BehaviorSubject<T>
//    Observable.Subscribe / Select / Where / Take / Create / FromList
//                                     → Reactive::Observable::…
//    IDisposable（订阅句柄）           → Reactive::Subscription（析构即退订）
//
//  和回调列表的区别
//  --------------------------------------------------------------------------
//  普通回调只能"发值"；事件流多了两条终止信号（OnError / OnCompleted），
//  而且终止是**一次性**的：终止之后再发值一律忽略，新订阅者立即收到终止。
//  这就是 Subject 与"一个 vector<function<>>"的全部差别，也是组合子能正确
//  收尾的前提（Take 到量之后要给下游发 OnCompleted）。
//
//  线程模型
//  --------------------------------------------------------------------------
//  Subject 内部用互斥量保护订阅表；OnNext 在锁外**逐条**回调，因此回调里
//  再订阅 / 退订是安全的（会先拷贝一份订阅者快照）。但回调本身不保证串行：
//  多个线程同时 OnNext 时，同一个观察者会被并发调用——需要串行语义就自己加锁。
//
//  生命周期
//  --------------------------------------------------------------------------
//  Subscription 里存的是 `[this, id]`，退订时回到 Subject 上摘表。
//  **订阅句柄必须早于其 Subject 销毁**（与 .NET 的 IDisposable 一样）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <functional>
#include <mutex>
#include <utility>

namespace ASL::Reactive
{
    // ========================================================================
    //  Subscription —— 订阅句柄（RAII，析构即退订）
    // ========================================================================
    /// <summary>类型 <c>Subscription</c>：职责与用法见下列公开成员。</summary>
    class Subscription
    {
    private:
        /// <summary>用 shared_ptr 包一层：Subscription 可移动，且函数对象可能很大</summary>
        Memory::SharedPointer<Delegate<void()>> cancel;

    public:
        /// <summary>提供 <c>Subscription</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Subscription() noexcept = default;

        /// <summary>构造 <c>Subscription</c>：按参数初始化实例。</summary>
        /// <param name="action">输入参数 <c>action</c>。</param>
        explicit Subscription(Delegate<void()> action)
            : cancel(Memory::MakeShared<Delegate<void()>>(std::move(action)))
        {}

        /// <summary>提供 <c>Subscription</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Subscription(Subscription&& other) noexcept
            : cancel(std::move(other.cancel))
        {}

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Subscription& operator=(Subscription&& other) noexcept
        {
            if (this != &other)
            {
                Unsubscribe();
                cancel = std::move(other.cancel);
            }
            return *this;
        }

        /// <summary>构造 <c>Subscription</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Subscription&amp;</c>。</param>
        Subscription(const Subscription&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Subscription& operator=(const Subscription&) = delete;

        /// <summary>提供 <c>~Subscription</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Subscription()
        {
            Unsubscribe();
        }

        /// <summary>提供 <c>Unsubscribe</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Unsubscribe()
        {
            if (cancel)
            {
                // 先取出函数再执行：回调里可能重新进入 Unsubscribe
                Delegate<void()> action;
                {
                    action = std::move(*cancel);
                    cancel.Reset();
                }
                if (action)
                {
                    action();
                }
            }
        }

        /// <summary>判断 <c>IsSubscribed</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSubscribed() const noexcept
        {
            return cancel && static_cast<bool>(*cancel);
        }
    };

    // ========================================================================
    //  IObserver<T> / IObservable<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>IObserver</c>：职责与用法见下列公开成员。</summary>
    class IObserver
    {
    public:
        /// <summary>提供 <c>~IObserver</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~IObserver() = default;

        /// <summary>提供 <c>OnNext</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void OnNext(const T& value) = 0;

        /// <summary>提供 <c>OnError</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void OnError(const Runtime::Exception& error) = 0;

        /// <summary>提供 <c>OnCompleted</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void OnCompleted() = 0;
    };

    template <typename T>
    /// <summary>类型 <c>IObservable</c>：职责与用法见下列公开成员。</summary>
    class IObservable
    {
    public:
        /// <summary>提供 <c>~IObservable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~IObservable() = default;

        /// <summary>提供 <c>Subscribe</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="observer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual Subscription Subscribe(IObserver<T>& observer) = 0;
    };

    // ========================================================================
    //  AnonymousObserver<T> —— 用三个函数对象拼出来的观察者
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>AnonymousObserver</c>：职责与用法见下列公开成员。</summary>
    class AnonymousObserver final : public IObserver<T>
    {
    public:
        /// <summary>别名 <c>NextHandler</c>：等价于声明中的目标类型。</summary>
        using NextHandler = Delegate<void(const T&)>;
        /// <summary>别名 <c>ErrorHandler</c>：等价于声明中的目标类型。</summary>
        using ErrorHandler = Delegate<void(const Runtime::Exception&)>;
        /// <summary>别名 <c>CompletedHandler</c>：等价于声明中的目标类型。</summary>
        using CompletedHandler = Delegate<void()>;

    private:
        /// <summary>保存 <c>onNext</c> 的状态；类型与取值范围见声明。</summary>
        NextHandler onNext;
        /// <summary>保存 <c>onError</c> 的状态；类型与取值范围见声明。</summary>
        ErrorHandler onError;
        /// <summary>保存 <c>onCompleted</c> 的状态；类型与取值范围见声明。</summary>
        CompletedHandler onCompleted;

    public:
        /// <summary>提供 <c>AnonymousObserver</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="next">其类型与用途由方法签名决定。</param>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <param name="completed">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        AnonymousObserver(NextHandler next, ErrorHandler error, CompletedHandler completed)
            : onNext(std::move(next))
            , onError(std::move(error))
            , onCompleted(std::move(completed))
        {}

        /// <summary>提供 <c>OnNext</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void OnNext(const T& value) override
        {
            if (onNext)
            {
                onNext(value);
            }
        }

        /// <summary>提供 <c>OnError</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void OnError(const Runtime::Exception& error) override
        {
            if (onError)
            {
                onError(error);
            }
        }

        /// <summary>提供 <c>OnCompleted</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void OnCompleted() override
        {
            if (onCompleted)
            {
                onCompleted();
            }
        }
    };

    // ========================================================================
    //  Subject<T> —— 既是观察者又是可观察对象
    //
    //  注意：T 必须可拷贝——同一个值要分发给所有订阅者。
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>Subject</c>：职责与用法见下列公开成员。</summary>
    class Subject : public IObservable<T>, public IObserver<T>
    {
    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

    private:
        /// <summary>类型 <c>Entry</c>：职责与用法见下列公开成员。</summary>
        struct Entry
        {
            /// <summary>保存 <c>id</c> 的状态；类型与取值范围见声明。</summary>
            UInt64 id = 0;
            /// <summary>保存 <c>observer</c> 的状态；类型与取值范围见声明。</summary>
            IObserver<T>* observer = nullptr;
        };

        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>entries</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Entry> entries;
        /// <summary>保存 <c>nextId</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 nextId = 1;
        /// <summary>保存 <c>stopped</c> 的状态；类型与取值范围见声明。</summary>
        bool stopped = false;
        /// <summary>保存 <c>faulted</c> 的状态；类型与取值范围见声明。</summary>
        bool faulted = false;
        /// <summary>保存 <c>faultMessage</c> 的状态；类型与取值范围见声明。</summary>
        String faultMessage;

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="id">外部标识符，用于在堆或表中稳定定位元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Remove(UInt64 id) noexcept
        {
            std::lock_guard<std::mutex> guard(mutex);
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                if (entries[i].id == id)
                {
                    entries.RemoveAt(static_cast<Int32>(i));
                    return;
                }
            }
        }

        /// <summary>标记终止并取出当前订阅者快照（调用方在锁外回调）</summary>
        /// <param name="isError">其类型与用途由方法签名决定。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Collections::List<IObserver<T>*> Terminate(bool isError, String message)
        {
            Collections::List<IObserver<T>*> snapshot;
            {
                std::lock_guard<std::mutex> guard(mutex);
                if (stopped)
                {
                    return snapshot;
                }
                stopped = true;
                faulted = isError;
                faultMessage = std::move(message);
                for (const Entry& entry : entries)
                {
                    snapshot.PushBack(entry.observer);
                }
                entries.Clear();
            }
            return snapshot;
        }

    public:
        /// <summary>提供 <c>Subject</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Subject() = default;

        /// <summary>提供 <c>~Subject</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Subject() override = default;

        /// <summary>构造 <c>Subject</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Subject&amp;</c>。</param>
        Subject(const Subject&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Subject& operator=(const Subject&) = delete;

        /// <summary>提供 <c>ObserverCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ObserverCount() const
        {
            std::lock_guard<std::mutex> guard(mutex);
            return entries.Count();
        }

        /// <summary>已经终止（完成或出错）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsStopped() const
        {
            std::lock_guard<std::mutex> guard(mutex);
            return stopped;
        }

        /// <summary>提供 <c>Subscribe</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="observer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Subscription Subscribe(IObserver<T>& observer) override
        {
            UInt64 id = 0;
            bool alreadyStopped = false;
            bool wasFaulted = false;
            String message;
            {
                std::lock_guard<std::mutex> guard(mutex);
                if (!stopped)
                {
                    id = nextId++;
                    entries.PushBack(Entry{id, &observer});
                }
                else
                {
                    alreadyStopped = true;
                    wasFaulted = faulted;
                    message = faultMessage;
                }
            }

            if (alreadyStopped)
            {
                // 迟到的订阅者立刻收到终止信号（与 .NET 一致）
                if (wasFaulted)
                {
                    observer.OnError(Runtime::InvalidOperationException(message));
                }
                else
                {
                    observer.OnCompleted();
                }
                return Subscription();
            }

            return Subscription([this, id]() { Remove(id); });
        }

        /// <summary>提供 <c>OnNext</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void OnNext(const T& value) override
        {
            Collections::List<IObserver<T>*> snapshot;
            {
                std::lock_guard<std::mutex> guard(mutex);
                if (stopped)
                {
                    return;
                }
                for (const Entry& entry : entries)
                {
                    snapshot.PushBack(entry.observer);
                }
            }
            for (IObserver<T>* observer : snapshot)
            {
                observer->OnNext(value);
            }
        }

        /// <summary>提供 <c>OnError</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void OnError(const Runtime::Exception& error) override
        {
            const Collections::List<IObserver<T>*> snapshot = Terminate(true, String(error.Message()));
            for (IObserver<T>* observer : snapshot)
            {
                observer->OnError(error);
            }
        }

        /// <summary>提供 <c>OnCompleted</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void OnCompleted() override
        {
            const Collections::List<IObserver<T>*> snapshot = Terminate(false, String());
            for (IObserver<T>* observer : snapshot)
            {
                observer->OnCompleted();
            }
        }
    };

    // ========================================================================
    //  BehaviorSubject<T> —— 记住最新值，新订阅者立刻收到
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>BehaviorSubject</c>：职责与用法见下列公开成员。</summary>
    class BehaviorSubject final : public IObservable<T>, public IObserver<T>
    {
    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

    private:
        /// <summary>保存 <c>inner</c> 的状态；类型与取值范围见声明。</summary>
        Subject<T> inner;
        /// <summary>保存 <c>valueMutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex valueMutex;
        /// <summary>保存 <c>latest</c> 的状态；类型与取值范围见声明。</summary>
        T latest;

    public:
        /// <summary>提供 <c>BehaviorSubject</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit BehaviorSubject(T initialValue)
            : latest(std::move(initialValue))
        {}

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Value() const
        {
            std::lock_guard<std::mutex> guard(valueMutex);
            return latest;
        }

        /// <summary>提供 <c>ObserverCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ObserverCount() const
        {
            return inner.ObserverCount();
        }

        /// <summary>提供 <c>Subscribe</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="observer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Subscription Subscribe(IObserver<T>& observer) override
        {
            // 先订阅再发当前值：这样订阅期间的新值不会漏
            Subscription subscription = inner.Subscribe(observer);
            T snapshot;
            {
                std::lock_guard<std::mutex> guard(valueMutex);
                snapshot = latest;
            }
            observer.OnNext(snapshot);
            return subscription;
        }

        /// <summary>提供 <c>OnNext</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void OnNext(const T& value) override
        {
            {
                std::lock_guard<std::mutex> guard(valueMutex);
                latest = value;
            }
            inner.OnNext(value);
        }

        /// <summary>提供 <c>OnError</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void OnError(const Runtime::Exception& error) override
        {
            inner.OnError(error);
        }

        /// <summary>提供 <c>OnCompleted</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void OnCompleted() override
        {
            inner.OnCompleted();
        }
    };

    // ========================================================================
    //  AnonymousObservable<T> —— 由"订阅函数"定义的流（组合子的基础）
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>AnonymousObservable</c>：职责与用法见下列公开成员。</summary>
    class AnonymousObservable final : public IObservable<T>
    {
    public:
        /// <summary>别名 <c>SubscribeFunction</c>：等价于声明中的目标类型。</summary>
        using SubscribeFunction = Delegate<Subscription(IObserver<T>&)>;

    private:
        /// <summary>保存 <c>subscribeFunction</c> 的状态；类型与取值范围见声明。</summary>
        SubscribeFunction subscribeFunction;

    public:
        /// <summary>提供 <c>AnonymousObservable</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit AnonymousObservable(SubscribeFunction function)
            : subscribeFunction(std::move(function))
        {}

        /// <summary>提供 <c>Subscribe</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="observer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Subscription Subscribe(IObserver<T>& observer) override
        {
            if (!subscribeFunction)
            {
                observer.OnCompleted();
                return Subscription();
            }
            return subscribeFunction(observer);
        }
    };

    // ========================================================================
    //  Observable —— 静态工厂与组合子
    // ========================================================================
    /// <summary>类型 <c>Observable</c>：职责与用法见下列公开成员。</summary>
    struct Observable
    {
        template <typename T, typename SubscribeFunction>
        /// <summary>用"订阅时做什么"定义一个流</summary>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Create(SubscribeFunction function)
        {
            return Memory::MakeUnique<AnonymousObservable<T>>(
                typename AnonymousObservable<T>::SubscribeFunction(std::move(function)));
        }

        template <typename T, typename OnNext>
        /// <summary>用 lambda 订阅（onNext 必填，onError / onCompleted 可省）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="onNext">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Subscription Subscribe(IObservable<T>& source, OnNext onNext)
        {
            // 观察者必须比订阅活得久：Subject 里存的是它的地址，如果放在栈上，
            // Subscribe 一返回就析构，下一次 OnNext 就是悬空调用
            auto observer = Memory::MakeShared<AnonymousObserver<T>>(
                Delegate<void(const T&)>(std::move(onNext)),
                Delegate<void(const Runtime::Exception&)>(),
                Delegate<void()>());
            auto link = Memory::MakeShared<Subscription>(source.Subscribe(*observer));
            return Subscription([observer, link]() { link->Unsubscribe(); });
        }

        template <typename T, typename OnNext, typename OnError>
        /// <summary>提供 <c>Subscribe</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="onNext">其类型与用途由方法签名决定。</param>
        /// <param name="onError">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Subscription Subscribe(IObservable<T>& source, OnNext onNext, OnError onError)
        {
            auto observer = Memory::MakeShared<AnonymousObserver<T>>(
                Delegate<void(const T&)>(std::move(onNext)),
                Delegate<void(const Runtime::Exception&)>(std::move(onError)),
                Delegate<void()>());
            auto link = Memory::MakeShared<Subscription>(source.Subscribe(*observer));
            return Subscription([observer, link]() { link->Unsubscribe(); });
        }

        template <typename T, typename OnNext, typename OnError, typename OnCompleted>
        /// <summary>函数 <c>Subscribe</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="onNext">输入参数 <c>onNext</c>。</param>
        /// <param name="onError">输入参数 <c>onError</c>。</param>
        /// <param name="onCompleted">输入参数 <c>onCompleted</c>。</param>
        /// <returns>操作结果。</returns>
        static Subscription Subscribe(IObservable<T>& source, OnNext onNext, OnError onError,
                                      OnCompleted onCompleted)
        {
            auto observer = Memory::MakeShared<AnonymousObserver<T>>(
                Delegate<void(const T&)>(std::move(onNext)),
                Delegate<void(const Runtime::Exception&)>(std::move(onError)),
                Delegate<void()>(std::move(onCompleted)));
            auto link = Memory::MakeShared<Subscription>(source.Subscribe(*observer));
            return Subscription([observer, link]() { link->Unsubscribe(); });
        }

        template <typename T, typename Selector>
        /// <summary>映射</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="selector">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static auto Select(IObservable<T>& source, Selector selector)
            -> Memory::UniquePointer<IObservable<std::invoke_result_t<Selector, const T&>>>
        {
            using ResultType = std::invoke_result_t<Selector, const T&>;
            return Memory::MakeUnique<AnonymousObservable<ResultType>>(
                [&source, selector](IObserver<ResultType>& observer) -> Subscription {
                    using ObserverType = ForwardObserver<T, ResultType>;
                    Memory::SharedPointer<ObserverType> inner = Memory::MakeShared<ObserverType>(
                        observer, typename ObserverType::SelectorFunction(selector));
                    // Subscription 只能移动，塞进 Delegate 要先包一层
                    Memory::SharedPointer<Subscription> link = Memory::MakeShared<Subscription>(
                        source.Subscribe(*inner));
                    return Subscription([link, inner]() { link->Unsubscribe(); });
                });
        }

        /// <summary>过滤</summary>
        template <typename T, typename Predicate>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Where(IObservable<T>& source,
                                                                        Predicate predicate)
        {
            return Memory::MakeUnique<AnonymousObservable<T>>(
                [&source, predicate](IObserver<T>& observer) -> Subscription {
                    using ObserverType = FilterObserver<T>;
                    Memory::SharedPointer<ObserverType> inner = Memory::MakeShared<ObserverType>(
                        observer, typename ObserverType::PredicateFunction(predicate));
                    Memory::SharedPointer<Subscription> link = Memory::MakeShared<Subscription>(
                        source.Subscribe(*inner));
                    return Subscription([link, inner]() { link->Unsubscribe(); });
                });
        }

        template <typename T>
        /// <summary>只取前 count 个，取满后自动 OnCompleted</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Take(IObservable<T>& source, SizeType count)
        {
            return Memory::MakeUnique<AnonymousObservable<T>>(
                [&source, count](IObserver<T>& observer) -> Subscription {
                    Memory::SharedPointer<TakeObserver<T>> inner = Memory::MakeShared<TakeObserver<T>>(observer, count);
                    Memory::SharedPointer<Subscription> link = Memory::MakeShared<Subscription>(
                        source.Subscribe(*inner));
                    return Subscription([link, inner]() { link->Unsubscribe(); });
                });
        }

        template <typename T, typename Container>
        /// <summary>依次发出容器里的元素，然后 OnCompleted</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> FromList(Container values)
        {
            auto shared = Memory::MakeShared<Container>(std::move(values));
            return Memory::MakeUnique<AnonymousObservable<T>>(
                [shared](IObserver<T>& observer) -> Subscription {
                    for (SizeType i = 0; i < shared->Count(); ++i)
                    {
                        observer.OnNext((*shared)[i]);
                    }
                    observer.OnCompleted();
                    return Subscription();
                });
        }

        template <typename T>
        /// <summary>空流：立刻 OnCompleted</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Empty()
        {
            return Memory::MakeUnique<AnonymousObservable<T>>([](IObserver<T>& observer) -> Subscription {
                observer.OnCompleted();
                return Subscription();
            });
        }

    private:
        // ---- 组合子内部用的一次性观察者 ----

        template <typename T, typename ResultType>
        /// <summary>类型 <c>ForwardObserver</c>：职责与用法见下列公开成员。</summary>
        class ForwardObserver final : public IObserver<T>
        {
        public:
            /// <summary>别名 <c>SelectorFunction</c>：等价于声明中的目标类型。</summary>
            using SelectorFunction = Delegate<ResultType(const T&)>;

        private:
            /// <summary>保存 <c>downstream</c> 的状态；类型与取值范围见声明。</summary>
            IObserver<ResultType>& downstream;
            /// <summary>保存 <c>selector</c> 的状态；类型与取值范围见声明。</summary>
            SelectorFunction selector;

        public:
            /// <summary>提供 <c>ForwardObserver</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="target">其类型与用途由方法签名决定。</param>
            /// <param name="function">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ForwardObserver(IObserver<ResultType>& target, SelectorFunction function)
                : downstream(target)
                , selector(std::move(function))
            {}

            /// <summary>提供 <c>OnNext</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void OnNext(const T& value) override
            {
                downstream.OnNext(selector(value));
            }

            /// <summary>提供 <c>OnError</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="error">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void OnError(const Runtime::Exception& error) override
            {
                downstream.OnError(error);
            }

            /// <summary>提供 <c>OnCompleted</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void OnCompleted() override
            {
                downstream.OnCompleted();
            }
        };

        template <typename T>
        /// <summary>类型 <c>FilterObserver</c>：职责与用法见下列公开成员。</summary>
        class FilterObserver final : public IObserver<T>
        {
        public:
            /// <summary>别名 <c>PredicateFunction</c>：等价于声明中的目标类型。</summary>
            using PredicateFunction = Delegate<bool(const T&)>;

        private:
            /// <summary>保存 <c>downstream</c> 的状态；类型与取值范围见声明。</summary>
            IObserver<T>& downstream;
            /// <summary>保存 <c>predicate</c> 的状态；类型与取值范围见声明。</summary>
            PredicateFunction predicate;

        public:
            /// <summary>提供 <c>FilterObserver</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="target">其类型与用途由方法签名决定。</param>
            /// <param name="function">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            FilterObserver(IObserver<T>& target, PredicateFunction function)
                : downstream(target)
                , predicate(std::move(function))
            {}

            /// <summary>提供 <c>OnNext</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void OnNext(const T& value) override
            {
                if (predicate(value))
                {
                    downstream.OnNext(value);
                }
            }

            /// <summary>提供 <c>OnError</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="error">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void OnError(const Runtime::Exception& error) override
            {
                downstream.OnError(error);
            }

            /// <summary>提供 <c>OnCompleted</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void OnCompleted() override
            {
                downstream.OnCompleted();
            }
        };

        template <typename T>
        /// <summary>类型 <c>TakeObserver</c>：职责与用法见下列公开成员。</summary>
        class TakeObserver final : public IObserver<T>
        {
        private:
            /// <summary>保存 <c>downstream</c> 的状态；类型与取值范围见声明。</summary>
            IObserver<T>& downstream;
            /// <summary>保存 <c>remaining</c> 的状态；类型与取值范围见声明。</summary>
            SizeType remaining;
            /// <summary>保存 <c>finished</c> 的状态；类型与取值范围见声明。</summary>
            bool finished = false;

        public:
            /// <summary>提供 <c>TakeObserver</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="target">其类型与用途由方法签名决定。</param>
            /// <param name="count">元素个数。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            TakeObserver(IObserver<T>& target, SizeType count)
                : downstream(target)
                , remaining(count)
            {}

            /// <summary>提供 <c>OnNext</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void OnNext(const T& value) override
            {
                if (finished || remaining == 0)
                {
                    return;
                }
                --remaining;
                downstream.OnNext(value);
                if (remaining == 0)
                {
                    finished = true;
                    downstream.OnCompleted();
                }
            }

            /// <summary>提供 <c>OnError</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="error">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void OnError(const Runtime::Exception& error) override
            {
                if (!finished)
                {
                    finished = true;
                    downstream.OnError(error);
                }
            }

            /// <summary>提供 <c>OnCompleted</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void OnCompleted() override
            {
                if (!finished)
                {
                    finished = true;
                    downstream.OnCompleted();
                }
            }
        };
    };
}  // namespace ASL::Reactive
