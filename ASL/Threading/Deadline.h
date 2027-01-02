#pragma once

// ============================================================================
//  ASL/Threading/Deadline.h
//  单调时钟的时间预算（Deadline / 超时传播）
//
//  解决什么问题
//  --------------------------------------------------------------------------
//  "整体 3 秒超时，内部有 5 次重试，每次 2 秒"——如果每层都用自己独立的
//  计时器，最坏情况会等 10 秒。正确做法是把"还剩多少时间"作为预算往下传，
//  每层只花剩下的那部分。Deadline 就是这个预算对象：
//
//      const Deadline deadline = Deadline::After(TimeSpan::FromMilliseconds(3000));
//      for (int attempt = 0; attempt < 5; ++attempt)
//      {
//          if (!deadline.HasTimeLeft()) { break; }
//          Request(deadline.Slice(5 - attempt));   // 平分剩余时间
//      }
//
//  特性
//  --------------------------------------------------------------------------
//  * 基于 TimeProvider::GetTimestamp()（单调计数，不受系统时间调整影响）；
//  * Infinite 表示不限时，Remaining 返回 TimeSpan::MaxValue；
//  * Slice(n) 把剩余预算平分成 n 份，适合并行 fan-out 或重试；
//  * Capped(limit) 取"自身剩余"与"limit"的较小者，用于嵌套调用收紧预算；
//  * ThrowIfExpired 抛 TimeoutException，便于在深调用栈里快速退出。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Time/TimeProvider.h"
#include "../Time/TimeSpan.h"

namespace ASL::Threading
{
    /// <summary>单调时钟上的时间预算。</summary>
    class Deadline final
    {
    private:
        /// <summary>到期时间戳（单调刻度，100ns 单位）；Int64 最大值表示无限。</summary>
        Int64 expiresAt_ = MaxTimestamp();

        /// <summary>无限远的时间戳。</summary>
        /// <returns>Int64 最大值。</returns>
        [[nodiscard]] static constexpr Int64 MaxTimestamp() noexcept
        {
            return static_cast<Int64>(0x7FFFFFFFFFFFFFFFll);
        }

        /// <summary>当前单调时间戳。</summary>
        /// <returns>100ns 单位的单调刻度。</returns>
        [[nodiscard]] static Int64 Now() noexcept
        {
            return Time::TimeProvider::System().GetTimestamp();
        }

        /// <summary>由绝对时间戳构造。</summary>
        /// <param name="expiresAt">到期时间戳。</param>
        /// <param name="tag">区分重载。</param>
        Deadline(Int64 expiresAt, bool tag) noexcept
            : expiresAt_(tag ? expiresAt : MaxTimestamp())
        {}

    public:
        /// <summary>构造无限期预算。</summary>
        Deadline() = default;

        /// <summary>无限期预算（明确语义）。</summary>
        /// <returns>不超时的预算。</returns>
        [[nodiscard]] static Deadline Infinite() noexcept { return Deadline(); }

        /// <summary>从现在起给定时长。</summary>
        /// <param name="budget">预算时长（≤0 表示立即到期）。</param>
        /// <returns>预算对象。</returns>
        [[nodiscard]] static Deadline After(Time::TimeSpan budget) noexcept
        {
            const Int64 now = Now();
            const Int64 ticks = budget.Ticks();
            if (ticks <= 0) { return Deadline(now, true); }
            if (ticks > MaxTimestamp() - now) { return Deadline(); }
            return Deadline(now + ticks, true);
        }

        /// <summary>从现在起给定毫秒数。</summary>
        /// <param name="milliseconds">毫秒。</param>
        /// <returns>预算对象。</returns>
        [[nodiscard]] static Deadline AfterMilliseconds(Int64 milliseconds) noexcept
        {
            return After(Time::TimeSpan::FromMilliseconds(milliseconds));
        }

        /// <summary>绝对到期时间戳（与 TimeProvider::GetTimestamp 同一时间轴）。</summary>
        /// <param name="timestamp">到期刻度。</param>
        /// <returns>预算对象。</returns>
        [[nodiscard]] static Deadline AtTimestamp(Int64 timestamp) noexcept
        {
            return Deadline(timestamp, true);
        }

        /// <summary>是否不限时。</summary>
        /// <returns>无限期时 true。</returns>
        [[nodiscard]] bool IsInfinite() const noexcept { return expiresAt_ == MaxTimestamp(); }

        /// <summary>是否已到期（无限期恒为 false）。</summary>
        /// <returns>到期时 true。</returns>
        [[nodiscard]] bool IsExpired() const noexcept
        {
            return !IsInfinite() && Now() >= expiresAt_;
        }

        /// <summary>是否还有剩余时间。</summary>
        /// <returns>未到期时 true。</returns>
        [[nodiscard]] bool HasTimeLeft() const noexcept { return !IsExpired(); }

        /// <summary>剩余时间（无限期为 TimeSpan::MaxValue，已过期为 0）。</summary>
        /// <returns>剩余时长。</returns>
        [[nodiscard]] Time::TimeSpan Remaining() const noexcept
        {
            if (IsInfinite()) { return Time::TimeSpan::MaxValue(); }
            const Int64 now = Now();
            if (now >= expiresAt_) { return Time::TimeSpan::Zero(); }
            return Time::TimeSpan::FromTicks(expiresAt_ - now);
        }

        /// <summary>剩余毫秒数（无限期为 double 最大值）。</summary>
        /// <returns>毫秒。</returns>
        [[nodiscard]] double RemainingMilliseconds() const noexcept
        {
            if (IsInfinite()) { return 1.7976931348623157e308; }
            return Remaining().TotalMilliseconds();
        }

        /// <summary>把剩余预算平分成 parts 份（至少 1 份）。</summary>
        /// <param name="parts">份数。</param>
        /// <returns>每份的预算。</returns>
        [[nodiscard]] Deadline Slice(Int32 parts) const noexcept
        {
            if (IsInfinite()) { return *this; }
            if (parts <= 1) { return *this; }
            const Int64 now = Now();
            if (now >= expiresAt_) { return Deadline(now, true); }
            const Int64 share = (expiresAt_ - now) / parts;
            return Deadline(now + share, true);
        }

        /// <summary>按比例收紧剩余预算（fraction ∈ (0,1]）。</summary>
        /// <param name="fraction">比例。</param>
        /// <returns>收紧后的预算。</returns>
        [[nodiscard]] Deadline SliceFraction(double fraction) const noexcept
        {
            if (IsInfinite() || !(fraction > 0.0)) { return *this; }
            if (fraction >= 1.0) { return *this; }
            const Int64 now = Now();
            if (now >= expiresAt_) { return Deadline(now, true); }
            const Int64 remaining = expiresAt_ - now;
            const Int64 share = static_cast<Int64>(static_cast<double>(remaining) * fraction);
            return Deadline(now + (share > 0 ? share : 0), true);
        }

        /// <summary>取"自身剩余"与"limit"的较小者。</summary>
        /// <param name="limit">上限时长。</param>
        /// <returns>收紧后的预算。</returns>
        [[nodiscard]] Deadline Capped(Time::TimeSpan limit) const noexcept
        {
            const Deadline other = After(limit);
            if (IsInfinite()) { return other; }
            if (other.IsInfinite()) { return *this; }
            return expiresAt_ <= other.expiresAt_ ? *this : other;
        }

        /// <summary>到期则抛 TimeoutException。</summary>
        void ThrowIfExpired() const
        {
            if (IsExpired())
            {
                Runtime::ThrowHelpers::ThrowTimeout();
            }
        }

        /// <summary>底层到期时间戳。</summary>
        /// <returns>单调刻度。</returns>
        [[nodiscard]] Int64 ExpiresAt() const noexcept { return expiresAt_; }

        /// <summary>当前单调时间戳（便于外部自行计算）。</summary>
        /// <returns>单调刻度。</returns>
        [[nodiscard]] static Int64 CurrentTimestamp() noexcept { return Now(); }
    };
}
