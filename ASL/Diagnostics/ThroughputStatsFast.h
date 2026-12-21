// ============================================================================
//  ASL/Diagnostics/ThroughputStatsFast.h
//  滑动窗口吞吐统计：外部环形样本、总和数据与极值/均值查询
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  性能监控常只需最近 N 次采样的总量、峰值与平均值，而不需要保留历史
//  对象。本文件在调用方 UInt64 数组上维护环形窗口与累加和，Add 为 O(1)
//  写点与 O(n) 窗口极值重算，均值以浮点输出，零额外分配。
// ============================================================================
#ifndef ASL_DIAGNOSTICS_THROUGHPUTSTATSFAST_H
#define ASL_DIAGNOSTICS_THROUGHPUTSTATSFAST_H

#include "../Core/Types.h"

namespace ASL::Diagnostics
{
    /// <summary>绑定外部数组的滑动窗口数值统计器。</summary>
    class ThroughputStatsFast final
    {
    public:
        /// <summary>构造未绑定的空统计器。</summary>
        ThroughputStatsFast() noexcept = default;

        /// <summary>绑定样本数组并清空统计。</summary>
        /// <param name="samples">UInt64 样本数组。</param>
        /// <param name="capacity">窗口容量。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt64* samples, SizeType capacity) noexcept
        {
            if (samples == nullptr || capacity == 0) { return false; }
            samples_ = samples;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空窗口与累计和。</summary>
        void Clear() noexcept
        {
            count_ = 0;
            head_ = 0;
            sum_ = 0;
        }

        /// <summary>当前窗口样本数。</summary>
        /// <returns>不超过容量的样本数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>窗口容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>加入一个样本，满窗口时覆盖最旧样本。</summary>
        /// <param name="value">样本值。</param>
        /// <returns>未绑定返回 false；成功返回 true。</returns>
        [[nodiscard]] bool Add(UInt64 value) noexcept
        {
            if (samples_ == nullptr) { return false; }
            if (count_ < capacity_)
            {
                samples_[(head_ + count_) % capacity_] = value;
                ++count_;
                sum_ += value;
            }
            else
            {
                sum_ += value - samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1) % capacity_;
            }
            return true;
        }

        /// <summary>窗口内所有样本之和（UInt64 自然回绕）。</summary>
        /// <returns>累加和。</returns>
        [[nodiscard]] UInt64 Sum() const noexcept { return sum_; }

        /// <summary>窗口最小值。</summary>
        /// <param name="value">成功时写入最小值。</param>
        /// <returns>窗口非空返回 true。</returns>
        [[nodiscard]] bool Min(UInt64& value) const noexcept
        {
            if (count_ == 0) { return false; }
            UInt64 best = samples_[head_];
            for (SizeType i = 1; i < count_; ++i)
            {
                const UInt64 current = samples_[(head_ + i) % capacity_];
                if (current < best) { best = current; }
            }
            value = best;
            return true;
        }

        /// <summary>窗口最大值。</summary>
        /// <param name="value">成功时写入最大值。</param>
        /// <returns>窗口非空返回 true。</returns>
        [[nodiscard]] bool Max(UInt64& value) const noexcept
        {
            if (count_ == 0) { return false; }
            UInt64 best = samples_[head_];
            for (SizeType i = 1; i < count_; ++i)
            {
                const UInt64 current = samples_[(head_ + i) % capacity_];
                if (current > best) { best = current; }
            }
            value = best;
            return true;
        }

        /// <summary>计算窗口均值。</summary>
        /// <param name="value">成功时写入均值。</param>
        /// <returns>窗口非空返回 true。</returns>
        [[nodiscard]] bool Average(double& value) const noexcept
        {
            if (count_ == 0) { return false; }
            value = static_cast<double>(sum_) / static_cast<double>(count_);
            return true;
        }

    private:
        UInt64* samples_ = nullptr;
        SizeType capacity_ = 0;
        SizeType count_ = 0;
        SizeType head_ = 0;
        UInt64 sum_ = 0;
    };
}  // namespace ASL::Diagnostics

#endif  // ASL_DIAGNOSTICS_THROUGHPUTSTATSFAST_H
