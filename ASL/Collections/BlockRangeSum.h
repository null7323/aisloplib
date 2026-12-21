// ASL/Collections/BlockRangeSum.h
// 平方根分块：区间和查询与单点加法（O(sqrt n) / O(1)）
#ifndef ASL_COLLECTIONS_BLOCKRANGESUM_H
#define ASL_COLLECTIONS_BLOCKRANGESUM_H

#include "../Core/Types.h"
#include <vector>

namespace ASL::Collections
{
    /// <summary>平方根分块动态区间求和。</summary>
    class BlockRangeSum final
    {
    public:
        /// <summary>用初始数组初始化。</summary>
        /// <param name="values">初始值数组。</param>
        /// <param name="count">元素个数。</param>
        void Initialize(const Int64* values, SizeType count)
        {
            data_.assign(values, values + count);
            const SizeType n = count == 0 ? 1 : count;
            blockSize_ = 1;
            while (blockSize_ * blockSize_ < n) { ++blockSize_; }
            const SizeType blocks = (count + blockSize_ - 1) / blockSize_;
            sums_.assign(blocks, 0);
            for (SizeType i = 0; i < count; ++i)
            {
                sums_[i / blockSize_] += data_[i];
            }
        }

        /// <summary>单点增加。</summary>
        /// <param name="index">下标。</param>
        /// <param name="delta">增量。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] bool PointAdd(SizeType index, Int64 delta) noexcept
        {
            if (index >= data_.size()) { return false; }
            data_[index] += delta;
            sums_[index / blockSize_] += delta;
            return true;
        }

        /// <summary>区间 [left, right) 求和。</summary>
        /// <param name="left">起始下标（含）。</param>
        /// <param name="right">结束下标（不含）。</param>
        /// <returns>区间和；越界裁剪。</returns>
        [[nodiscard]] Int64 RangeSum(SizeType left, SizeType right) const noexcept
        {
            const SizeType n = data_.size();
            if (left >= n || left >= right) { return 0; }
            if (right > n) { right = n; }
            Int64 total = 0;
            while (left < right && (left % blockSize_) != 0)
            {
                total += data_[left++];
            }
            while (left + blockSize_ <= right)
            {
                total += sums_[left / blockSize_];
                left += blockSize_;
            }
            while (left < right) { total += data_[left++]; }
            return total;
        }

        /// <summary>元素个数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return data_.size(); }

    private:
        std::vector<Int64> data_;
        std::vector<Int64> sums_;
        SizeType blockSize_ = 1;
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_BLOCKRANGESUM_H
