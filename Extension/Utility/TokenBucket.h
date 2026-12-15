#pragma once

// ============================================================================
//  Extension/TokenBucket.h
//  令牌桶限流器（GCRA 之外的经典"容量 + 补充速率"模型）
//
//  模型
//  --------------------------------------------------------------------------
//  * 桶容量 capacity，按 refillPerSecond 个令牌/秒匀速补充，上限为 capacity；
//  * TryConsume(amount) 成功时扣减令牌，失败时不改变桶状态；
//  * 允许突发：空闲一段时间攒满后，一次可以消费最多 capacity 个令牌。
//
//  时间源
//  --------------------------------------------------------------------------
//  * 默认用 std::chrono::steady_clock，不受系统时钟回拨影响；
//  * 每个方法都接受显式 nowMs，便于单元测试用确定性时间序列驱动，
//    也便于把外部时间源（例如模拟器时钟）接进来；
//  * nowMs 必须单调不减；回拨的采样会被忽略，不会倒扣令牌。
//
//  用法
//  --------------------------------------------------------------------------
//      ASL::Utility::TokenBucket bucket(10.0, 2.0);
//      if (bucket.TryConsume(3.0)) { /* 通过 */ }
//      bucket.TryConsume(1.0, 1500);   // 用外部时间
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <chrono>

namespace ASL::Utility
{
    /// <summary>令牌桶限流器。</summary>
    class TokenBucket final
    {
    private:
        /// <summary>保存 <c>capacity_</c> 的状态；类型与取值范围见声明。</summary>
        double capacity_;
        /// <summary>保存 <c>refillPerSecond_</c> 的状态；类型与取值范围见声明。</summary>
        double refillPerSecond_;
        /// <summary>保存 <c>tokens_</c> 的状态；类型与取值范围见声明。</summary>
        double tokens_;
        /// <summary>保存 <c>lastMilliseconds_</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 lastMilliseconds_;

    public:
        /// <summary>构造一个装满令牌的桶。</summary>
        /// <param name="capacity">桶容量（必须为正）。</param>
        /// <param name="refillPerSecond">每秒补充的令牌数（非负）。</param>
        explicit TokenBucket(double capacity, double refillPerSecond)
            : capacity_(capacity > 0.0 ? capacity : 1.0)
            , refillPerSecond_(refillPerSecond > 0.0 ? refillPerSecond : 0.0)
            , tokens_(capacity > 0.0 ? capacity : 1.0)
            , lastMilliseconds_(NowMilliseconds())
        {}

        /// <summary>取当前稳态时钟的毫秒值。</summary>
        /// <returns>毫秒数。</returns>
        [[nodiscard]] static UInt64 NowMilliseconds() noexcept
        {
            const auto now = std::chrono::steady_clock::now();
            return static_cast<UInt64>(
                std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
        }

        /// <summary>按给定时间补充令牌。</summary>
        /// <param name="nowMs">当前毫秒数（单调不减）。</param>
        void Refill(UInt64 nowMs)
        {
            if (nowMs <= lastMilliseconds_) { return; }
            const UInt64 elapsed = nowMs - lastMilliseconds_;
            tokens_ += static_cast<double>(elapsed) * refillPerSecond_ / 1000.0;
            if (tokens_ > capacity_) { tokens_ = capacity_; }
            lastMilliseconds_ = nowMs;
        }

        /// <summary>尝试消费指定数量的令牌。</summary>
        /// <param name="amount">令牌数量。</param>
        /// <param name="nowMs">当前毫秒数。</param>
        /// <returns>令牌足够并已扣减时返回 true。</returns>
        [[nodiscard]] bool TryConsume(double amount, UInt64 nowMs)
        {
            if (amount < 0.0) { return false; }
            Refill(nowMs);
            if (tokens_ + 1e-9 < amount) { return false; }
            tokens_ -= amount;
            return true;
        }

        /// <summary>用当前稳态时钟尝试消费令牌。</summary>
        /// <param name="amount">令牌数量。</param>
        /// <returns>令牌足够并已扣减时返回 true。</returns>
        [[nodiscard]] bool TryConsume(double amount = 1.0)
        {
            return TryConsume(amount, NowMilliseconds());
        }

        /// <summary>查询当前可用令牌数（会先按时间补充）。</summary>
        /// <param name="nowMs">当前毫秒数。</param>
        /// <returns>可用令牌数。</returns>
        [[nodiscard]] double Available(UInt64 nowMs)
        {
            Refill(nowMs);
            return tokens_;
        }

        /// <summary>桶容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] double Capacity() const noexcept { return capacity_; }

        /// <summary>每秒补充速率。</summary>
        /// <returns>令牌/秒。</returns>
        [[nodiscard]] double RefillRate() const noexcept { return refillPerSecond_; }

        /// <summary>把桶重新装满并重置时间基准。</summary>
        /// <param name="nowMs">新的时间基准。</param>
        void Reset(UInt64 nowMs)
        {
            tokens_ = capacity_;
            lastMilliseconds_ = nowMs;
        }
    };
}  // namespace ASL::Utility
