#pragma once

// ============================================================================
//  ASL/ComponentModel/ComponentModel.h
//  组件模型基础类型（对应 System.ComponentModel 的常用子集）
//
//  提供
//  --------------------------------------------------------------------------
//    PropertyChangedEventArgs / ObservableObject —— 属性变更通知
//    Progress<T>                                —— 把进度回报投递到指定执行器
//    AsyncCompletedEventArgs                    —— 异步操作完成事件参数
//    BackgroundWorker                           —— 带进度与取消的后台任务
//
//  同目录的 DataAnnotations.h 提供 System.ComponentModel.DataAnnotations
//  的校验特性子集（Required / StringLength / Range / RegularExpression …）。
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * .NET 的 Progress<T> 依赖 SynchronizationContext；C++ 里没有这个概念，
//    因此用"投递函数"代替：默认直接同步调用，也可以传入把回调排到 UI 线程
//    的实现（例如 post 到消息队列）；
//  * BackgroundWorker 的 RunWorkerAsync 用 std::thread 实现，
//    ProgressChanged / RunWorkerCompleted 在调用线程上同步触发（.NET 是
//    通过 SynchronizationContext 回到创建线程），调用方需自行加锁或投递。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <atomic>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include "PropertyPerfKernels.h"

namespace ASL::ComponentModel
{
    // ========================================================================
    //  PropertyChangedEventArgs
    // ========================================================================
    /// <summary>类型 <c>PropertyChangedEventArgs</c>：职责与用法见下列公开成员。</summary>
    class PropertyChangedEventArgs
    {
    private:
        /// <summary>保存 <c>propertyName</c> 的状态；类型与取值范围见声明。</summary>
        String propertyName;

    public:
        /// <summary>提供 <c>PropertyChangedEventArgs</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PropertyChangedEventArgs(const String& name)
            : propertyName(name)
        {}

        /// <summary>提供 <c>PropertyName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& PropertyName() const noexcept
        {
            return propertyName;
        }
    };

    /// <summary>可观察对象：派生类在属性变化后调用 RaisePropertyChanged</summary>
    class ObservableObject
    {
    public:
        /// <summary>别名 <c>PropertyChangedHandler</c>：等价于声明中的目标类型。</summary>
        using PropertyChangedHandler = Delegate<void(const PropertyChangedEventArgs&)>;

    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>handlers</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<PropertyChangedHandler> handlers;

    public:
        /// <summary>提供 <c>ObservableObject</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ObservableObject() = default;
        /// <summary>提供 <c>~ObservableObject</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~ObservableObject() = default;

        /// <summary>提供 <c>PropertyChanged</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="handler">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PropertyChanged(PropertyChangedHandler handler)
        {
            if (!handler)
            {
                return;
            }
            std::lock_guard<std::mutex> lock(mutex);
            handlers.PushBack(std::move(handler));
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ClearPropertyChangedHandlers()
        {
            std::lock_guard<std::mutex> lock(mutex);
            handlers.Clear();
        }

        /// <summary>提供 <c>HandlerCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType HandlerCount() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return handlers.Count();
        }

    protected:
        /// <summary>触发通知；回调在锁外执行，允许回调里再次读写对象</summary>
        /// <param name="propertyName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RaisePropertyChanged(const String& propertyName) noexcept
        {
            Collections::List<PropertyChangedHandler> snapshot;
            {
                std::lock_guard<std::mutex> lock(mutex);
                snapshot = handlers;
            }
            PropertyChangedEventArgs arguments(propertyName);
            for (const PropertyChangedHandler& handler : snapshot)
            {
                try
                {
                    if (handler)
                    {
                        handler(arguments);
                    }
                }
                catch (...)
                {
                }
            }
        }
    };

    // ========================================================================
    //  Progress<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>Progress</c>：职责与用法见下列公开成员。</summary>
    class Progress
    {
    public:
        /// <summary>别名 <c>Handler</c>：等价于声明中的目标类型。</summary>
        using Handler = Delegate<void(const T&)>;
        /// <summary>别名 <c>Dispatcher</c>：等价于声明中的目标类型。</summary>
        using Dispatcher = Delegate<void(Delegate<void()>)>;

    private:
        /// <summary>保存 <c>handler</c> 的状态；类型与取值范围见声明。</summary>
        Handler handler;
        /// <summary>保存 <c>dispatcher</c> 的状态；类型与取值范围见声明。</summary>
        Dispatcher dispatcher;

    public:
        /// <summary>提供 <c>Progress</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="reportHandler">其类型与用途由方法签名决定。</param>
        /// <param name="dispatcherFunction">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Progress(Handler reportHandler, Dispatcher dispatcherFunction = Dispatcher())
            : handler(std::move(reportHandler))
            , dispatcher(std::move(dispatcherFunction))
        {}

        /// <summary>回报进度</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Report(const T& value)
        {
            if (!handler)
            {
                return;
            }
            if (dispatcher)
            {
                // init-capture 直接移动，避免 lambda 再拷贝一次 Handler；
                // 派发器可能异步执行，这里必须持有副本，不能用 DelegateRef。
                Handler copied = handler;
                dispatcher([captured = std::move(copied), value]() { captured(value); });
                return;
            }
            handler(value);
        }
    };

    // ========================================================================
    //  AsyncCompletedEventArgs
    // ========================================================================
    /// <summary>类型 <c>AsyncCompletedEventArgs</c>：职责与用法见下列公开成员。</summary>
    class AsyncCompletedEventArgs
    {
    private:
        /// <summary>保存 <c>canceled</c> 的状态；类型与取值范围见声明。</summary>
        bool canceled;
        /// <summary>保存 <c>error</c> 的状态；类型与取值范围见声明。</summary>
        String error;

    public:
        /// <summary>提供 <c>AsyncCompletedEventArgs</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        AsyncCompletedEventArgs() noexcept
            : canceled(false)
        {}

        /// <summary>提供 <c>AsyncCompletedEventArgs</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="wasCanceled">其类型与用途由方法签名决定。</param>
        /// <param name="errorMessage">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        AsyncCompletedEventArgs(bool wasCanceled, String errorMessage)
            : canceled(wasCanceled)
            , error(std::move(errorMessage))
        {}

        /// <summary>提供 <c>Cancelled</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Cancelled() const noexcept
        {
            return canceled;
        }

        /// <summary>输出 <c>Error</c> 对应的日志级别消息。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Error() const noexcept
        {
            return error;
        }

        /// <summary>判断当前对象是否具有 <c>HasError</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasError() const noexcept
        {
            return !error.IsEmpty();
        }
    };

    // ========================================================================
    //  BackgroundWorker
    // ========================================================================
    /// <summary>类型 <c>BackgroundWorker</c>：职责与用法见下列公开成员。</summary>
    class BackgroundWorker
    {
    public:
        /// <summary>后台工作体：参数是"回报进度"与"是否已请求取消"</summary>
        using WorkerFunction = Delegate<void(Progress<Int32>&, const std::atomic<bool>&)>;

    private:
        /// <summary>保存 <c>worker</c> 的状态；类型与取值范围见声明。</summary>
        WorkerFunction worker;
        Delegate<void(const AsyncCompletedEventArgs&)> completedHandler;
        Delegate<void(Int32)> progressHandler;
        /// <summary>保存 <c>cancellationPending</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<bool> cancellationPending;
        /// <summary>保存 <c>running</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<bool> running;
        /// <summary>保存 <c>reportsProgress</c> 的状态；类型与取值范围见声明。</summary>
        bool reportsProgress;
        /// <summary>保存 <c>thread</c> 的状态；类型与取值范围见声明。</summary>
        std::thread thread;

    public:
        /// <summary>提供 <c>BackgroundWorker</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        BackgroundWorker()
            : cancellationPending(false)
            , running(false)
            , reportsProgress(true)
        {}

        /// <summary>提供 <c>~BackgroundWorker</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~BackgroundWorker()
        {
            CancelAsync();
            if (thread.joinable())
            {
                thread.join();
            }
        }

        /// <summary>构造 <c>BackgroundWorker</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const BackgroundWorker&amp;</c>。</param>
        BackgroundWorker(const BackgroundWorker&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        BackgroundWorker& operator=(const BackgroundWorker&) = delete;

        /// <summary>提供 <c>WorkerReportsProgress</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool WorkerReportsProgress() const noexcept
        {
            return reportsProgress;
        }

        /// <summary>设置 <c>SetWorkerReportsProgress</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetWorkerReportsProgress(bool value) noexcept
        {
            reportsProgress = value;
        }

        /// <summary>判断 <c>IsBusy</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsBusy() const noexcept
        {
            return running.load(std::memory_order_acquire);
        }

        /// <summary>提供 <c>CancellationPending</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CancellationPending() const noexcept
        {
            return cancellationPending.load(std::memory_order_acquire);
        }

        /// <summary>设置 <c>SetWorker</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetWorker(WorkerFunction function)
        {
            worker = std::move(function);
        }

        /// <summary>函数 <c>RunWorkerCompleted</c>：按参数完成对应操作。</summary>
        /// <param name="handler">输入参数 <c>handler</c>。</param>
        /// <returns>操作结果。</returns>
        void RunWorkerCompleted(Delegate<void(const AsyncCompletedEventArgs&)> handler)
        {
            completedHandler = std::move(handler);
        }

        /// <summary>函数 <c>ProgressChanged</c>：按参数完成对应操作。</summary>
        /// <param name="handler">输入参数 <c>handler</c>。</param>
        /// <returns>操作结果。</returns>
        void ProgressChanged(Delegate<void(Int32)> handler)
        {
            progressHandler = std::move(handler);
        }

        /// <summary>启动；已在运行则抛 InvalidOperationException</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RunWorkerAsync()
        {
            if (running.load(std::memory_order_acquire))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("BackgroundWorker is already running");
            }
            if (!worker)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("No worker function registered");
            }
            if (thread.joinable())
            {
                thread.join();   // 回收上一轮
            }
            cancellationPending.store(false, std::memory_order_release);
            running.store(true, std::memory_order_release);

            Progress<Int32> progress(
                [this](const Int32& value)
                {
                    if (reportsProgress && progressHandler)
                    {
                        progressHandler(value);
                    }
                });

            thread = std::thread([this, progress]() mutable
            {
                String error;
                bool canceled = false;
                try
                {
                    worker(progress, cancellationPending);
                    canceled = cancellationPending.load(std::memory_order_acquire);
                }
                catch (const Runtime::Exception& exception)
                {
                    error = exception.Message();
                }
                catch (const std::exception& exception)
                {
                    error = String(exception.what());
                }
                catch (...)
                {
                    error = String("Unknown error");
                }
                running.store(false, std::memory_order_release);
                if (completedHandler)
                {
                    completedHandler(AsyncCompletedEventArgs(canceled, error));
                }
            });
        }

        /// <summary>请求取消（不会强杀线程，工作体需要自己检查标志）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CancelAsync()
        {
            cancellationPending.store(true, std::memory_order_release);
        }

        /// <summary>等待当前轮次结束</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WaitForCompletion()
        {
            if (thread.joinable())
            {
                thread.join();
            }
        }
    };
}  // namespace ASL::ComponentModel
