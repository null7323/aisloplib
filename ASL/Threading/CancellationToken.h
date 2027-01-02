#pragma once

// ============================================================================
//  ASL/Threading/CancellationToken.h
//  协作式取消（对应 System.Threading.CancellationToken / CancellationTokenSource）
//
//  模型
//  --------------------------------------------------------------------------
//    CancellationTokenSource 持有状态；CancellationToken 是它的轻量只读副本
//    （拷贝库内引用计数句柄，不复制状态本身），可以安全地传进任务、线程
//    和异步回调。
//    取消是**协作式**的：令牌只负责把"已取消"这件事广播出去，
//    真正退出循环还是靠调用方检查 IsCancellationRequested 或
//    ThrowIfCancellationRequested。
//
//  典型用法
//  --------------------------------------------------------------------------
//      CancellationTokenSource source;
//      auto token = source.Token();
//
//      Thread worker([&]()
//      {
//          while (!token.IsCancellationRequested())
//          {
//              DoOnePieceOfWork();
//          }
//      });
//      ...
//      source.Cancel();      // 触发所有已注册的回调
//      worker.Join();
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Runtime/Exceptions.h"
#include "../Time/TimeSpan.h"

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

namespace ASL::Threading
{
    namespace Implementation
    {
        /// <summary>令牌与源共享的状态</summary>
        struct CancellationState
        {
            /// <summary>保存 <c>cancelled</c> 的状态；类型与取值范围见声明。</summary>
            std::atomic<bool> cancelled;
            /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
            mutable std::mutex mutex;
            /// <summary>函数 <c>void</c>：按参数完成对应操作。</summary>
            Collections::List<Delegate<void()>> callbacks;

            /// <summary>提供 <c>CancellationState</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            CancellationState() noexcept
                : cancelled(false)
            {}
        };
    }  // namespace Implementation

    class CancellationTokenSource;

    // ========================================================================
    //  CancellationToken
    // ========================================================================
    class CancellationToken
    {
    private:
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<Implementation::CancellationState> state;

        /// <summary>提供 <c>CancellationToken</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="shared">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        explicit CancellationToken(Memory::SharedPointer<Implementation::CancellationState> shared) noexcept
            : state(std::move(shared))
        {}

        /// <summary>字段 <c>CancellationTokenSource</c>：保存所属类型的状态。</summary>
        friend class CancellationTokenSource;

    public:
        /// <summary>默认令牌：永远不会被取消</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        CancellationToken() noexcept = default;

        /// <summary>判断当前对象能否执行 <c>CanBeCanceled</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanBeCanceled() const noexcept
        {
            return state.Get() != nullptr;
        }

        /// <summary>判断 <c>IsCancellationRequested</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCancellationRequested() const noexcept
        {
            return state.Get() != nullptr && state->cancelled.load(std::memory_order_acquire);
        }

        /// <summary>已取消则抛 OperationCanceledException</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void ThrowIfCancellationRequested() const
        {
            if (IsCancellationRequested())
            {
                Runtime::ThrowHelper::Throw<Runtime::OperationCanceledException>();
            }
        }

        /// <summary>注册取消回调；若已经取消，回调会立即执行</summary>
        void Register(Delegate<void()> callback) const
        {
            if (!callback)
            {
                return;
            }
            if (state.Get() == nullptr)
            {
                return;   // 不可取消的令牌：回调永远不会触发
            }

            {
                std::lock_guard<std::mutex> guard(state->mutex);
                if (!state->cancelled.load(std::memory_order_relaxed))
                {
                    state->callbacks.PushBack(std::move(callback));
                    return;
                }
            }
            callback();
        }
    };

    // ========================================================================
    //  CancellationTokenSource
    // ========================================================================
    /// <summary>类型 <c>CancellationTokenSource</c>：职责与用法见下列公开成员。</summary>
    class CancellationTokenSource
    {
    private:
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<Implementation::CancellationState> state;
        /// <summary>保存 <c>delayedWorker</c> 的状态；类型与取值范围见声明。</summary>
        std::thread delayedWorker;
        /// <summary>保存 <c>disposed</c> 的状态；类型与取值范围见声明。</summary>
        bool disposed;

        /// <summary>提供 <c>JoinDelayedWorker</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void JoinDelayedWorker()
        {
            if (delayedWorker.joinable())
            {
                delayedWorker.join();
            }
        }

    public:
        /// <summary>提供 <c>CancellationTokenSource</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        CancellationTokenSource()
            : state(Memory::MakeShared<Implementation::CancellationState>())
            , disposed(false)
        {}

        /// <summary>构造 <c>CancellationTokenSource</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const CancellationTokenSource&amp;</c>。</param>
        CancellationTokenSource(const CancellationTokenSource&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        CancellationTokenSource& operator=(const CancellationTokenSource&) = delete;

        /// <summary>提供 <c>~CancellationTokenSource</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~CancellationTokenSource()
        {
            // 先取消并回收延时线程，避免线程在对象析构后还访问 state
            Cancel();
            JoinDelayedWorker();
        }

        /// <summary>提供 <c>Token</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] CancellationToken Token() const noexcept
        {
            return CancellationToken(state);
        }

        /// <summary>判断 <c>IsCancellationRequested</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCancellationRequested() const noexcept
        {
            return state->cancelled.load(std::memory_order_acquire);
        }

        /// <summary>触发取消：置位后依次执行已注册的回调</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Cancel()
        {
            if (state->cancelled.exchange(true, std::memory_order_acq_rel))
            {
                return;   // 已经取消过
            }

            Collections::List<Delegate<void()>> pending;
            {
                std::lock_guard<std::mutex> guard(state->mutex);
                pending = std::move(state->callbacks);
                state->callbacks.Clear();
            }

            for (SizeType i = 0; i < pending.Count(); ++i)
            {
                try
                {
                    pending[i]();
                }
                catch (...)
                {
                    // 单个回调异常不应影响其它回调
                }
            }
        }

        /// <summary>延时取消：到点后自动 Cancel</summary>
        /// <param name="delay">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void CancelAfter(const Time::TimeSpan& delay)
        {
            JoinDelayedWorker();
            if (delay.TotalMilliseconds() <= 0.0)
            {
                Cancel();
                return;
            }

            delayedWorker = std::thread([this, delay]()
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(
                    static_cast<long long>(delay.TotalMilliseconds())));
                Cancel();
            });
        }

        /// <summary>释放：取消并忽略后续请求（与 .NET 的 Dispose 语义一致）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Dispose()
        {
            if (disposed)
            {
                return;
            }
            disposed = true;
            Cancel();
            JoinDelayedWorker();
        }
    };
}  // namespace ASL::Threading
