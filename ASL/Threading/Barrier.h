#pragma once

// ============================================================================
//  ASL/Threading/Barrier.h
//  多阶段同步屏障（对应 System.Threading.Barrier）
//
//  用途
//  --------------------------------------------------------------------------
//  让 N 个线程在"阶段边界"汇合：每个参与者做完本阶段工作后调用
//  SignalAndWait()，全部到齐后一起进入下一阶段。与 CountdownEvent 的差别是
//  Barrier 会自动复位（计数重新装满），适合迭代式并行算法。
//
//  语义（与 .NET 一致）
//  --------------------------------------------------------------------------
//  * SignalAndWait 返回"刚刚完成的那个阶段号"（从 0 开始递增）；
//  * 最后一个到达者负责推进阶段并唤醒所有等待者；
//  * 超时返回 false，但该参与者的信号已经计入（与 .NET 相同）；
//  * AddParticipant / RemoveParticipant 可在阶段之间调整参与者数量。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Time/TimeSpan.h"

#include <chrono>
#include <condition_variable>
#include <mutex>

namespace ASL::Threading
{
    /// <summary>类型 <c>Barrier</c>：职责与用法见下列公开成员。</summary>
    class Barrier
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable condition;
        /// <summary>保存 <c>participantCount</c> 的状态；类型与取值范围见声明。</summary>
        Int32 participantCount;
        /// <summary>保存 <c>currentCount</c> 的状态；类型与取值范围见声明。</summary>
        Int32 currentCount;
        /// <summary>保存 <c>currentPhase</c> 的状态；类型与取值范围见声明。</summary>
        Int64 currentPhase;
        /// <summary>保存 <c>disposed</c> 的状态；类型与取值范围见声明。</summary>
        bool disposed;

        /// <summary>提供 <c>ToNanoseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        static std::chrono::nanoseconds ToNanoseconds(Time::TimeSpan span) noexcept
        {
            return std::chrono::nanoseconds(span.Ticks() * 100);
        }

    public:
        /// <summary>提供 <c>Barrier</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="participantCountValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Barrier(Int32 participantCountValue)
            : participantCount(participantCountValue)
            , currentCount(participantCountValue)
            , currentPhase(0)
            , disposed(false)
        {
            if (participantCountValue <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("participantCount");
            }
        }

        /// <summary>构造 <c>Barrier</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Barrier&amp;</c>。</param>
        Barrier(const Barrier&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Barrier& operator=(const Barrier&) = delete;

        /// <summary>提供 <c>ParticipantCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 ParticipantCount() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return participantCount;
        }

        /// <summary>提供 <c>ParticipantsRemaining</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 ParticipantsRemaining() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return currentCount;
        }

        /// <summary>提供 <c>CurrentPhaseNumber</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 CurrentPhaseNumber() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return currentPhase;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddParticipant()
        {
            AddParticipants(1);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddParticipants(Int32 count)
        {
            if (count <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("count");
            }
            {
                std::lock_guard<std::mutex> lock(mutex);
                ThrowIfDisposed();
                participantCount += count;
                currentCount += count;
            }
            condition.notify_all();
        }

        /// <summary>移除 <c>RemoveParticipant</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RemoveParticipant()
        {
            RemoveParticipants(1);
        }

        /// <summary>移除 <c>RemoveParticipants</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RemoveParticipants(Int32 count)
        {
            if (count <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("count");
            }
            {
                std::lock_guard<std::mutex> lock(mutex);
                ThrowIfDisposed();
                if (count >= participantCount)
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation(
                        "Cannot remove all participants from a barrier");
                }
                participantCount -= count;
                if (currentCount > participantCount)
                {
                    currentCount = participantCount;
                }
            }
            condition.notify_all();
        }

        /// <summary>到达屏障并等待其它参与者；返回刚完成的阶段号</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Int64 SignalAndWait()
        {
            std::unique_lock<std::mutex> lock(mutex);
            ThrowIfDisposed();
            Int64 phase = AdvanceLocked();
            condition.wait(lock, [this, phase]() { return currentPhase > phase || disposed; });
            return phase;
        }

        /// <summary>带超时的版本；超时返回 false（但信号已计入）</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <param name="phase">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool SignalAndWait(Time::TimeSpan timeout, Int64& phase)
        {
            if (timeout.Ticks() < 0)
            {
                phase = SignalAndWait();
                return true;
            }
            std::unique_lock<std::mutex> lock(mutex);
            ThrowIfDisposed();
            Int64 observed = AdvanceLocked();
            phase = observed;
            return condition.wait_for(lock, ToNanoseconds(timeout),
                                      [this, observed]() { return currentPhase > observed || disposed; });
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose()
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                disposed = true;
            }
            condition.notify_all();
        }

    private:
        /// <summary>提供 <c>ThrowIfDisposed</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ThrowIfDisposed() const
        {
            if (disposed)
            {
                Runtime::ThrowHelpers::ThrowObjectDisposed("Barrier");
            }
        }

        /// <summary>记录一个到达者；返回当前阶段号。最后一个到达者推进阶段。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Int64 AdvanceLocked()
        {
            Int64 phase = currentPhase;
            --currentCount;
            if (currentCount == 0)
            {
                currentCount = participantCount;
                ++currentPhase;
                condition.notify_all();
            }
            return phase;
        }
    };
}  // namespace ASL::Threading
