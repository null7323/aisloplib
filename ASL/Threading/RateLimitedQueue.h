#pragma once

// ============================================================================
//  ASL/Threading/RateLimitedQueue.h
//  RateLimitedQueue —— 限速队列（字符串入队 + 令牌桶出口）
//
//  何时使用：
//    * 需要"削峰"的生产者-消费者流水线：生产端可以突发写满队列，
//      消费端按固定速率取出，避免瞬时打爆下游（日志上报、网络发送等）。
//    * 队列本身只承担缓冲与限速，不承担线程调度。
//
//  实现要点：
//  1. 一把互斥量 + 一个条件变量。临界区里只做入队 / 出队 / 令牌结算，
//     不做任何用户回调，因此不存在"持锁执行用户代码"的问题。
//  2. 等待统一用 predicate 循环（wait / wait_until 的谓词重入），
//     避免虚假唤醒导致空转或提前返回。
//  3. 令牌桶内嵌在本类中而不是复用 TokenBucketLimiter：队列出队与令牌扣除
//     必须在同一个临界区里完成，否则会出现"拿到令牌但队列被别人取空"的
//     竞态；两个类各自持锁再组合反而无法保证原子性。
//  4. 时间源为 std::chrono::steady_clock（毫秒）；为了便于编写确定性的
//     单元测试，出队逻辑被拆成"按给定时刻"的入口 TryPopAt。
//
//  语义约定：
//    * capacity <= 0      —— 队列无界（只受内存限制）。
//    * tokensPerSecond<=0 —— 不限速（每个有数据的时刻都可以立即取走）。
//    * 令牌桶容量 = ceil(max(1, tokensPerSecond))，即至少能攒 1 个令牌，
//      因此任何正的速率都保证"隔一段时间就有令牌可用"。
//    * Clear() 只清空数据，不重置令牌账本（与"消费速率"这一物理量无关）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <utility>

namespace ASL::Threading
{
    /// <summary>
    /// 线程安全的限速队列：<c>TryPush</c> 负责有界缓冲，出队侧由令牌桶控制速率。
    /// 所有公开方法均可被多个线程并发调用；不抛异常（内存分配失败与构造除外）。
    /// </summary>
    class RateLimitedQueue final
    {
    private:
        /// <summary>保护队列与令牌账本的互斥量。</summary>
        mutable std::mutex mutex_;

        /// <summary>有新元素入队时唤醒等待者。</summary>
        std::condition_variable notEmpty_;

        /// <summary>待消费元素（FIFO）。</summary>
        std::deque<String> items_;

        /// <summary>队列上限；&lt;= 0 表示无界（构造后不变）。</summary>
        const Int64 capacity_;

        /// <summary>每秒可消费的条目数；&lt;= 0 表示不限速（构造后不变）。</summary>
        const double tokensPerSecond_;

        /// <summary>令牌桶容量，= ceil(max(1, tokensPerSecond))（构造后不变）。</summary>
        const double tokenCapacity_;

        /// <summary>是否为不限速模式（构造后不变）。</summary>
        const bool unlimited_;

        /// <summary>当前可用令牌数（含小数）；用 double 避免长期运行的精度漂移。</summary>
        double tokens_;

        /// <summary>上次结算令牌的时刻（毫秒）；0 表示尚未推进过。</summary>
        Int64 lastRefillMs_;

        /// <summary>steady_clock 的当前时刻（毫秒，自 epoch 起）。</summary>
        /// <returns>当前单调时钟的毫秒数。</returns>
        [[nodiscard]] static Int64 NowMs() noexcept
        {
            const auto sinceEpoch = std::chrono::steady_clock::now().time_since_epoch();
            return std::chrono::duration_cast<std::chrono::milliseconds>(sinceEpoch).count();
        }

        /// <summary>向上取整到 Int64（不引入 &lt;cmath&gt;）。</summary>
        /// <param name="value">待取整的非负实数。</param>
        /// <returns>不小于 <paramref name="value"/> 的最小整数。</returns>
        [[nodiscard]] static Int64 CeilToInt64(double value) noexcept
        {
            const Int64 truncated = static_cast<Int64>(value);
            return (static_cast<double>(truncated) < value) ? (truncated + 1) : truncated;
        }

        /// <summary>
        /// 按给定时刻补充令牌（调用前必须已持有 <c>mutex_</c>）。
        /// 时间倒退（<paramref name="nowMs"/> 不大于上次结算时刻）时不补充，
        /// 也不回退记录的时间点，保证时间轴单调推进。
        /// </summary>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        void RefillLocked(Int64 nowMs) noexcept
        {
            if (unlimited_ || nowMs <= lastRefillMs_)
            {
                return;
            }

            const double elapsedMs = static_cast<double>(nowMs - lastRefillMs_);
            tokens_ += elapsedMs * tokensPerSecond_ / 1000.0;
            if (tokens_ > tokenCapacity_)
            {
                tokens_ = tokenCapacity_;
            }

            lastRefillMs_ = nowMs;
        }

        /// <summary>
        /// 在已持锁的前提下，按给定时刻尝试取出一项。
        /// 队空或令牌不足都返回 false，且不会修改队列内容。
        /// </summary>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <param name="out">成功时写入取出的元素。</param>
        /// <returns>取出成功返回 true，否则返回 false。</returns>
        bool TryPopAtLocked(Int64 nowMs, String& out)
        {
            RefillLocked(nowMs);

            if (items_.empty())
            {
                return false;
            }

            if (!unlimited_)
            {
                if (tokens_ < 1.0)
                {
                    return false;
                }
                tokens_ -= 1.0;
            }

            out = std::move(items_.front());
            items_.pop_front();
            return true;
        }

        /// <summary>
        /// 距离"下一个令牌凑够 1 个"还需要的毫秒数（调用前必须已持有 <c>mutex_</c>）。
        /// 不限速或令牌已足够时返回 0。结果至少为 1，避免调用方空转。
        /// </summary>
        /// <returns>需要等待的毫秒数。</returns>
        [[nodiscard]] Int64 MsUntilNextTokenLocked() const noexcept
        {
            if (unlimited_ || tokens_ >= 1.0)
            {
                return 0;
            }

            const double missing = 1.0 - tokens_;
            const double waitMs = missing * 1000.0 / tokensPerSecond_;
            return (waitMs < 1.0) ? 1 : static_cast<Int64>(waitMs);
        }

    public:
        /// <summary>构造一个空的限速队列，令牌桶初始为满。</summary>
        /// <param name="capacity">队列最大长度；&lt;= 0 视为无界。</param>
        /// <param name="tokensPerSecond">消费速率（每秒条目数）；&lt;= 0 视为不限速。</param>
        RateLimitedQueue(Int64 capacity, double tokensPerSecond)
            : capacity_(capacity)
            , tokensPerSecond_(tokensPerSecond)
            , tokenCapacity_(CeilToInt64(tokensPerSecond > 1.0 ? tokensPerSecond : 1.0))
            , unlimited_(tokensPerSecond <= 0.0)
            , tokens_(tokenCapacity_)
            , lastRefillMs_(0)
        {
        }

        /// <summary>构造 <c>RateLimitedQueue</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const RateLimitedQueue&amp;</c>。</param>
        RateLimitedQueue(const RateLimitedQueue&) = delete;
        /// <summary>拷贝赋值被禁用（互斥量与条件变量不可复制）。</summary>
        RateLimitedQueue& operator=(const RateLimitedQueue&) = delete;

        /// <summary>
        /// 入队一个元素；队列已满时立即返回 false，不阻塞。
        /// 入队成功后唤醒一个正在 <see cref="PopWait"/> 中等待的消费者。
        /// </summary>
        /// <param name="item">待入队的内容（按值拷贝进队列）。</param>
        /// <returns>入队成功返回 true；队列已达 <c>capacity</c> 时返回 false。</returns>
        [[nodiscard]] bool TryPush(StringView item)
        {
            {
                std::lock_guard<std::mutex> lock(mutex_);
                if (capacity_ > 0 && items_.size() >= static_cast<SizeType>(capacity_))
                {
                    return false;
                }
                items_.emplace_back(item);
            }
            notEmpty_.notify_one();
            return true;
        }

        /// <summary>
        /// 以 steady_clock 的当前时刻尝试取出一项（生产环境入口）。
        /// 队列为空或令牌不足时立即返回 false，不阻塞。
        /// </summary>
        /// <param name="out">成功时写入取出的元素。</param>
        /// <returns>取出成功返回 true，否则返回 false。</returns>
        [[nodiscard]] bool TryPop(String& out)
        {
            return TryPopAt(NowMs(), out);
        }

        /// <summary>
        /// 按调用方给定的时刻尝试取出一项。
        /// <para>
        /// 这是**确定性测试入口**：生产代码请用 <see cref="TryPop"/> 或
        /// <see cref="PopWait"/>，仅在单元测试里显式推进虚拟时钟时使用本方法，
        /// 以便断言"第 0 毫秒取到、第 1000 毫秒才能再取到"这类令牌行为。
        /// </para>
        /// </summary>
        /// <param name="nowMs">虚拟当前时刻（毫秒），需单调不减才能正确补充令牌。</param>
        /// <param name="out">成功时写入取出的元素。</param>
        /// <returns>取出成功返回 true；队空或无令牌返回 false。</returns>
        [[nodiscard]] bool TryPopAt(Int64 nowMs, String& out)
        {
            std::lock_guard<std::mutex> lock(mutex_);
            return TryPopAtLocked(nowMs, out);
        }

        /// <summary>
        /// 取出一项，最多等待 <paramref name="timeoutMs"/> 毫秒。
        /// <para>
        /// 队列为空时等待入队通知；有数据但令牌不足时等到下一个令牌可用
        /// （两者同时受总超时约束）。<paramref name="timeoutMs"/> &lt; 0 表示一直等，
        /// 0 表示只尝试一次。
        /// </para>
        /// </summary>
        /// <param name="out">成功时写入取出的元素。</param>
        /// <param name="timeoutMs">最长等待毫秒数；&lt; 0 表示无限等待，0 表示不等待。</param>
        /// <returns>取出成功返回 true；超时返回 false。</returns>
        [[nodiscard]] bool PopWait(String& out, Int64 timeoutMs)
        {
            const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
            std::unique_lock<std::mutex> lock(mutex_);

            for (;;)
            {
                const Int64 nowMs = NowMs();
                if (TryPopAtLocked(nowMs, out))
                {
                    return true;
                }

                if (timeoutMs == 0)
                {
                    return false;
                }

                const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
                std::chrono::steady_clock::time_point deadline{};
                if (timeoutMs > 0)
                {
                    deadline = start + std::chrono::milliseconds(timeoutMs);
                    if (now >= deadline)
                    {
                        return false;
                    }
                }

                if (items_.empty())
                {
                    // 等待生产者入队；有限超时时用 wait_until 兜底。
                    if (timeoutMs > 0)
                    {
                        notEmpty_.wait_until(lock, deadline);
                    }
                    else
                    {
                        notEmpty_.wait(lock);
                    }
                    continue;
                }

                // 有数据但没有令牌：令牌补充不会发通知，故按"下一个令牌时刻"唤醒。
                std::chrono::steady_clock::time_point wakeAt =
                    now + std::chrono::milliseconds(MsUntilNextTokenLocked());
                if (timeoutMs > 0 && deadline < wakeAt)
                {
                    wakeAt = deadline;
                }
                notEmpty_.wait_until(lock, wakeAt);
            }
        }

        /// <summary>当前排队元素个数（线程安全快照）。</summary>
        /// <returns>队列长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            std::lock_guard<std::mutex> lock(mutex_);
            return items_.size();
        }

        /// <summary>队列是否为空（线程安全快照）。</summary>
        /// <returns>为空返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            std::lock_guard<std::mutex> lock(mutex_);
            return items_.empty();
        }

        /// <summary>
        /// 清空所有排队元素。令牌账本保持原样，因此清空后仍需按速率重新积累令牌。
        /// </summary>
        void Clear() noexcept
        {
            std::lock_guard<std::mutex> lock(mutex_);
            items_.clear();
        }
    };
} // namespace ASL::Threading
