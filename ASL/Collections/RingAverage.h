// ============================================================================
//  ASL/Collections/RingAverage.h
//  定容环形均值：O(1) 写入、淘汰与读取均值
// ============================================================================
#ifndef ASL_COLLECTIONS_RINGAVERAGE_H
#define ASL_COLLECTIONS_RINGAVERAGE_H

#include "../Core/Types.h"
#include "List.h"

namespace ASL::Collections
{
    /// <summary>固定窗口大小的滑动平均值计算器。</summary>
    class RingAverage final
    {
    public:
        /// <summary>构造空窗口。</summary>
        RingAverage() = default;

        /// <summary>初始化窗口容量。</summary>
        /// <param name="capacity">窗口大小；0 表示保持为空。</param>
        void Initialize(SizeType capacity)
        {
            capacity_ = capacity;
            values_.Clear();
            values_.Resize(capacity);
            count_ = 0;
            cursor_ = 0;
            sum_ = 0.0;
        }

        /// <summary>写入一个样本并返回窗口均值。</summary>
        /// <param name="value">新样本。</param>
        /// <returns>加入后的均值；未初始化返回 0。</returns>
        Float64 Push(Float64 value)
        {
            if (capacity_ == 0) { return 0.0; }
            if (count_ < capacity_)
            {
                values_[cursor_] = value;
                sum_ += value;
                ++count_;
            }
            else
            {
                sum_ -= values_[cursor_];
                values_[cursor_] = value;
                sum_ += value;
            }
            cursor_ = (cursor_ + 1) % capacity_;
            return Average();
        }

        /// <summary>当前窗口均值。</summary>
        /// <returns>均值；窗口为空返回 0。</returns>
        [[nodiscard]] Float64 Average() const noexcept
        {
            return count_ == 0 ? 0.0 : sum_ / static_cast<Float64>(count_);
        }

        /// <summary>当前样本数。</summary>
        /// <returns>样本数（不超过容量）。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>窗口容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>清空样本但保留容量。</summary>
        void Reset() noexcept
        {
            count_ = 0;
            cursor_ = 0;
            sum_ = 0.0;
        }

    private:
        SizeType capacity_ = 0;
        List<Float64> values_;
        SizeType count_ = 0;
        SizeType cursor_ = 0;
        Float64 sum_ = 0.0;
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_RINGAVERAGE_H
