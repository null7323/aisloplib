#pragma once

// ============================================================================
//  ASL/Threading/Context.h
//  线程本地存储与执行上下文
//  （对应 System.Threading.ThreadLocal<T> / AsyncLocal<T> / SynchronizationContext）
//
//  三个类型各自的语义
//  --------------------------------------------------------------------------
//  * ThreadLocal<T>        —— 每个线程一份独立的值，惰性创建，可 Dispose。
//                             它是“共享对象、线程私有值”，所以每次 Value 访问
//                             都要取锁（.NET 同样如此）。
//  * AsyncLocal<T>         —— .NET 里随 ExecutionContext 流动、在 await 之间传递。
//                             C++ 没有 await 与执行上下文切换，这里退化为
//                             “线程本地”（thread_local），语义边界写清楚：
//                             同一线程内隐式传递，跨线程不流动。
//  * SynchronizationContext—— 把回调“投递回某个上下文”的抽象。默认实现直接
//                             在新线程上执行 Post，派生类可以改写成消息循环。
//
//  为什么 ThreadLocal 不用 C++ 的 thread_local
//  --------------------------------------------------------------------------
//  thread_local 变量是“每个线程一份、按变量地址区分”，但那是**静态**变量：
//  每个线程只能有一个。而 .NET 的 ThreadLocal<T> 是**实例**对象——同一个
//  线程可以有任意多个 ThreadLocal 实例，每个实例在该线程各有一份值。
//  因此必须用 实例指针 → 值 的映射，无法直接用 thread_local 变量表达。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "Thread.h"

#include <functional>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>

namespace ASL::Threading
{
    // ========================================================================
    //  ThreadLocal<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ThreadLocal</c>：职责与用法见下列公开成员。</summary>
    class ThreadLocal
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>values</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::map<std::thread::id, T> values;
        Delegate<T()> factory;

    public:
        /// <summary>提供 <c>ThreadLocal</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ThreadLocal()
            : factory([]() { return T(); })
        {}

        /// <summary>构造 <c>ThreadLocal</c>：按参数初始化实例。</summary>
        /// <param name="valueFactory">输入参数 <c>valueFactory</c>。</param>
        explicit ThreadLocal(Delegate<T()> valueFactory)
            : factory(std::move(valueFactory))
        {
            if (!factory)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentNullException>(String("valueFactory"));
            }
        }

        /// <summary>构造 <c>ThreadLocal</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ThreadLocal&amp;</c>。</param>
        ThreadLocal(const ThreadLocal&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ThreadLocal& operator=(const ThreadLocal&) = delete;

        /// <summary>当前线程的值；首次访问时用工厂创建</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        T& Value()
        {
            const auto self = std::this_thread::get_id();
            std::lock_guard<std::mutex> lock(mutex);
            const auto found = values.find(self);
            if (found != values.end())
            {
                return found->second;
            }
            // std::map 的节点地址稳定：返回引用在后续插入后依然有效
            return values.emplace(self, factory()).first->second;
        }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T& Value() const
        {
            return const_cast<ThreadLocal*>(this)->Value();
        }

        /// <summary>当前线程是否已经创建过值</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsValueCreated() const
        {
            const auto self = std::this_thread::get_id();
            std::lock_guard<std::mutex> lock(mutex);
            return values.find(self) != values.end();
        }

        /// <summary>丢弃当前线程的值（下次访问会重新创建）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose()
        {
            const auto self = std::this_thread::get_id();
            std::lock_guard<std::mutex> lock(mutex);
            values.erase(self);
        }

        /// <summary>丢弃所有线程的值（析构/重置用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DisposeAll()
        {
            std::lock_guard<std::mutex> lock(mutex);
            values.clear();
        }

        /// <summary>当前已有值的线程数（诊断用，.NET 没有对应成员）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType TrackedThreadCount() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return static_cast<SizeType>(values.size());
        }
    };

    // ========================================================================
    //  AsyncLocal<T>
    //
    //  语义边界：C++ 侧没有 await 与 ExecutionContext 切换，因此这里就是
    //  “按 实例 + 线程”隔离的一份值。同一线程内读到的始终是最近一次 Set 的值，
    //  新建线程读到的则是构造时给的默认值——不会像 .NET 那样从父上下文复制。
    // ========================================================================
    template <typename T>
    /// <summary>保存 <c>AsyncLocalStorage</c> 的状态；类型与取值范围见声明。</summary>
    inline thread_local std::map<const void*, T> AsyncLocalStorage;

    template <typename T>
    /// <summary>类型 <c>AsyncLocal</c>：职责与用法见下列公开成员。</summary>
    class AsyncLocal
    {
    private:
        /// <summary>保存 <c>defaultValue</c> 的状态；类型与取值范围见声明。</summary>
        T defaultValue;
        mutable std::mutex mutex;   // 只保护 defaultValue 的修改

    public:
        /// <summary>提供 <c>AsyncLocal</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        AsyncLocal()
            : defaultValue()
        {}

        /// <summary>提供 <c>AsyncLocal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit AsyncLocal(const T& initialValue)
            : defaultValue(initialValue)
        {}

        /// <summary>构造 <c>AsyncLocal</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const AsyncLocal&amp;</c>。</param>
        AsyncLocal(const AsyncLocal&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        AsyncLocal& operator=(const AsyncLocal&) = delete;

        /// <summary>读取当前线程的值（未设置时返回默认值）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Value() const
        {
            const auto& store = AsyncLocalStorage<T>;
            const auto found = store.find(this);
            if (found != store.end())
            {
                return found->second;
            }
            std::lock_guard<std::mutex> lock(mutex);
            return defaultValue;
        }

        /// <summary>设置 <c>SetValue</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetValue(const T& value)
        {
            AsyncLocalStorage<T>[this] = value;
        }

        /// <summary>清除当前线程的设置，回到默认值</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear()
        {
            AsyncLocalStorage<T>.erase(this);
        }
    };

    // ========================================================================
    //  SynchronizationContext
    // ========================================================================
    /// <summary>类型 <c>SynchronizationContext</c>：职责与用法见下列公开成员。</summary>
    class SynchronizationContext
    {
    private:
        std::atomic<Int32> operationCount{0};

    public:
        /// <summary>提供 <c>~SynchronizationContext</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~SynchronizationContext() = default;

        /// <summary>提供 <c>SynchronizationContext</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SynchronizationContext() = default;

        /// <summary>构造 <c>SynchronizationContext</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const SynchronizationContext&amp;</c>。</param>
        SynchronizationContext(const SynchronizationContext&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        SynchronizationContext& operator=(const SynchronizationContext&) = delete;

        /// <summary>异步投递（默认实现：开一个新线程执行）</summary>
        virtual void Post(Delegate<void()> callback)
        {
            if (!callback)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentNullException>(String("callback"));
            }
            std::thread([callback = std::move(callback)]() {
                callback();
            }).detach();
        }

        /// <summary>同步执行（默认实现：就地调用）</summary>
        virtual void Send(Delegate<void()> callback)
        {
            if (!callback)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentNullException>(String("callback"));
            }
            callback();
        }

        /// <summary>派生类可返回一个语义相同的副本（.NET 用于把上下文带进新线程）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual SynchronizationContext* CreateCopy()
        {
            return nullptr;
        }

        /// <summary>提供 <c>OperationStarted</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void OperationStarted() noexcept
        {
            operationCount.fetch_add(1, std::memory_order_relaxed);
        }

        /// <summary>提供 <c>OperationCompleted</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void OperationCompleted() noexcept
        {
            operationCount.fetch_sub(1, std::memory_order_relaxed);
        }

        /// <summary>提供 <c>PendingOperationCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 PendingOperationCount() const noexcept
        {
            return operationCount.load(std::memory_order_relaxed);
        }

        /// <summary>当前线程绑定的上下文（没有则为 nullptr）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SynchronizationContext* Current() noexcept
        {
            return CurrentSlot();
        }

        /// <summary>设置 <c>SetSynchronizationContext</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="context">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SetSynchronizationContext(SynchronizationContext* context) noexcept
        {
            CurrentSlot() = context;
        }

        /// <summary>是否要求等待（.NET 在 STA 场景返回 true；这里恒为 false）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool IsWaitNotificationRequired() noexcept
        {
            return false;
        }

    private:
        /// <summary>提供 <c>CurrentSlot</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static SynchronizationContext*& CurrentSlot() noexcept
        {
            static thread_local SynchronizationContext* current = nullptr;
            return current;
        }
    };
}  // namespace ASL::Threading
