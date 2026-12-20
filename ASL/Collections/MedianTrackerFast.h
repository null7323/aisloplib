// ============================================================================
//  ASL/Collections/MedianTrackerFast.h
//  固定容量有序样本统计：二分插入 + O(1) 中位数/极值/百分位
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  延迟采样、分数分布与滑动窗口统计常维护少量样本并频繁读取中位数或
//  百分位。每次排序全部样本开销大；本文件在调用方提供的 Int32 缓冲中
//  保持升序，插入时二分定位后一次搬移，中位数、极值、百分位与包含查询
//  随即可得，全程零分配且容量不足时显式失败。
// ============================================================================
#ifndef ASL_COLLECTIONS_MEDIANTRACKERFAST_H
#define ASL_COLLECTIONS_MEDIANTRACKERFAST_H

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>固定容量升序样本集合与统计查询。</summary>
    class MedianTrackerFast final
    {
    public:
        /// <summary>构造未绑定存储的空跟踪器。</summary>
        MedianTrackerFast() noexcept = default;

        /// <summary>绑定调用方存储并清空样本计数。</summary>
        /// <param name="storage">可写 Int32 数组。</param>
        /// <param name="capacity">数组容量。</param>
        /// <returns>绑定成功返回 true；空指针或零容量返回 false。</returns>
        [[nodiscard]] bool Bind(Int32* storage, SizeType capacity) noexcept
        {
            if (storage == nullptr || capacity == 0) { return false; }
            data_ = storage;
            capacity_ = capacity;
            size_ = 0;
            return true;
        }

        /// <summary>清空样本计数（不修改底层数组内容）。</summary>
        void Clear() noexcept { size_ = 0; }

        /// <summary>当前样本个数。</summary>
        /// <returns>已插入样本数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return size_; }

        /// <summary>样本容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>是否已满。</summary>
        /// <returns>样本数等于容量返回 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept { return size_ >= capacity_; }

        /// <summary>保持升序插入一个样本。</summary>
        /// <param name="value">待插入值。</param>
        /// <returns>未绑定或已满返回 false；插入成功返回 true。</returns>
        [[nodiscard]] bool Add(Int32 value) noexcept
        {
            if (data_ == nullptr || size_ >= capacity_) { return false; }
            SizeType low = 0;
            SizeType high = size_;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data_[mid] <= value) { low = mid + 1; }
                else { high = mid; }
            }
            for (SizeType i = size_; i > low; --i) { data_[i] = data_[i - 1]; }
            data_[low] = value;
            ++size_;
            return true;
        }

        /// <summary>读取升序样本中指定下标的元素。</summary>
        /// <param name="index">0 基下标。</param>
        /// <param name="result">成功时写入元素值。</param>
        /// <returns>下标有效返回 true；否则返回 false。</returns>
        [[nodiscard]] bool ValueAt(SizeType index, Int32& result) const noexcept
        {
            if (index >= size_) { return false; }
            result = data_[index];
            return true;
        }

        /// <summary>计算中位数（偶数个样本时取中间两值平均）。</summary>
        /// <param name="result">非空时写入中位数。</param>
        /// <returns>存在样本返回 true；为空返回 false。</returns>
        [[nodiscard]] bool Median(double& result) const noexcept
        {
            if (size_ == 0) { return false; }
            const SizeType mid = size_ / 2;
            if ((size_ & 1u) != 0) { result = static_cast<double>(data_[mid]); }
            else
            {
                result = (static_cast<double>(data_[mid - 1]) +
                          static_cast<double>(data_[mid])) * 0.5;
            }
            return true;
        }

        /// <summary>按最近排名取百分位（下标 floor(percent × (n-1) / 100)）。</summary>
        /// <param name="percent">百分位，范围 0..100，越界时钳制。</param>
        /// <param name="result">非空时写入对应样本。</param>
        /// <returns>存在样本返回 true；为空返回 false。</returns>
        [[nodiscard]] bool Percentile(UInt32 percent, Int32& result) const noexcept
        {
            if (size_ == 0) { return false; }
            if (percent > 100u) { percent = 100u; }
            const SizeType index = (size_ - 1) * static_cast<SizeType>(percent) / 100;
            result = data_[index];
            return true;
        }

        /// <summary>读取最小值。</summary>
        /// <param name="result">非空时写入最小值。</param>
        /// <returns>存在样本返回 true；为空返回 false。</returns>
        [[nodiscard]] bool Min(Int32& result) const noexcept
        {
            if (size_ == 0) { return false; }
            result = data_[0];
            return true;
        }

        /// <summary>读取最大值。</summary>
        /// <param name="result">非空时写入最大值。</param>
        /// <returns>存在样本返回 true；为空返回 false。</returns>
        [[nodiscard]] bool Max(Int32& result) const noexcept
        {
            if (size_ == 0) { return false; }
            result = data_[size_ - 1];
            return true;
        }

        /// <summary>判断样本集合是否包含指定值（二分查找）。</summary>
        /// <param name="value">查找值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(Int32 value) const noexcept
        {
            SizeType low = 0;
            SizeType high = size_;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data_[mid] < value) { low = mid + 1; }
                else { high = mid; }
            }
            return low < size_ && data_[low] == value;
        }

    private:
        Int32* data_ = nullptr;
        SizeType size_ = 0;
        SizeType capacity_ = 0;
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_MEDIANTRACKERFAST_H
