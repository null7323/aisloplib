#pragma once

// ============================================================================
//  ASL/Threading/CountdownEvent.h
//  倒计数事件（对应 System.Threading.CountdownEvent）
//
//  典型用法：主线程先设好 N，再启动 N 个工作线程；每个线程做完 Signal()，
//  主线程 Wait() 直到计数归零。相比"每个线程 join 一次"，它允许动态增减
//  参与者（AddCount / TryAddCount），也不需要持有线程句柄。
//
//  语义（与 .NET 一致）
//  --------------------------------------------------------------------------
//  * Signal 使计数减 1；已经为 0 时再 Signal 会抛 InvalidOperationException；
//  * AddCount 在已归零后调用同样非法（Reset 之后才允许）；
//  * 计数归零后所有 Wait 立即返回，直到 Reset 重新装载。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Time/TimeSpan.h"

#include <condition_variable>
#include <mutex>

namespace ASL::Threading
{
    /// <summary>类型 <c>CountdownEvent</c>：职责与用法见下列公开成员。</summary>
    class CountdownEvent
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable condition;
        /// <summary>保存 <c>initialCount</c> 的状态；类型与取值范围见声明。</summary>
        Int32 initialCount;
        /// <summary>保存 <c>currentCount</c> 的状态；类型与取值范围见声明。</summary>
        Int32 currentCount;

        /// <summary>提供 <c>ToNanoseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        static std::chrono::nanoseconds ToNanoseconds(Time::TimeSpan span) noexcept
        {
            return std::chrono::nanoseconds(span.Ticks() * 100);
        }

    public:
        /// <summary>提供 <c>CountdownEvent</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialCountValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        explicit CountdownEvent(Int32 initialCountValue)
            : initialCount(initialCountValue)
            , currentCount(initialCountValue)
        {
            if (initialCountValue < 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("initialCount");
            }
        }

        /// <summary>构造 <c>CountdownEvent</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const CountdownEvent&amp;</c>。</param>
        CountdownEvent(const CountdownEvent&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        CountdownEvent& operator=(const CountdownEvent&) = delete;

        /// <summary>提供 <c>InitialCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 InitialCount() const noexcept
        {
            return initialCount;
        }

        /// <summary>提供 <c>CurrentCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 CurrentCount() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return currentCount;
        }

        /// <summary>判断 <c>IsSet</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSet() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return currentCount == 0;
        }

        /// <summary>计数减 1；返回是否因此归零</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        bool Signal()
        {
            return Signal(1);
        }

        /// <summary>提供 <c>Signal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Signal(Int32 count)
        {
            if (count < 1)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("count");
            }
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (currentCount == 0)
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation("Countdown already reached zero");
                }
                if (count > currentCount)
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation("Signal count exceeds current count");
                }
                currentCount -= count;
                if (currentCount != 0)
                {
                    return false;
                }
            }
            condition.notify_all();
            return true;
        }

        /// <summary>尝试完成 <c>TryAddCount</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryAddCount()
        {
            return TryAddCount(1);
        }

        /// <summary>计数归零后返回 false（.NET 的 TryAddCount 语义）</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryAddCount(Int32 count)
        {
            if (count < 1)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("count");
            }
            std::lock_guard<std::mutex> lock(mutex);
            if (currentCount == 0)
            {
                return false;
            }
            currentCount += count;
            return true;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddCount()
        {
            AddCount(1);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddCount(Int32 count)
        {
            if (!TryAddCount(count))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Countdown already reached zero");
            }
        }

        /// <summary>重置为构造时的计数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset()
        {
            Reset(initialCount);
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset(Int32 count)
        {
            if (count < 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("count");
            }
            {
                std::lock_guard<std::mutex> lock(mutex);
                initialCount = count;
                currentCount = count;
            }
            condition.notify_all();
        }

        /// <summary>阻塞到计数归零</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Wait()
        {
            std::unique_lock<std::mutex> lock(mutex);
            condition.wait(lock, [this]() { return currentCount == 0; });
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(Time::TimeSpan timeout)
        {
            std::unique_lock<std::mutex> lock(mutex);
            if (timeout.Ticks() < 0)
            {
                condition.wait(lock, [this]() { return currentCount == 0; });
                return true;
            }
            return condition.wait_for(lock, ToNanoseconds(timeout),
                                      [this]() { return currentCount == 0; });
        }
    };
}  // namespace ASL::Threading
