// ============================================================================
//  ASL/Collections/OrderStatisticFast.h
//  外部树数组上的 Fenwick 顺序统计：O(log n) 前缀和与按频次查找
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  滑动窗口频次、权重抽样与排名查询需要动态累加非负权并求"第 k 个单元"
//  落在哪个下标。每次线性扫描前缀和在窗口较大时退化；本文件把调用方提供
//  的 size+1 项数组当作 Fenwick 树，按最低位跳跃更新与求和，并用二进制
//  提升一次定位顺序统计位置，零额外分配。
// ============================================================================
#ifndef ASL_COLLECTIONS_ORDERSTATISTICFAST_H
#define ASL_COLLECTIONS_ORDERSTATISTICFAST_H

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>绑定外部数组的 Fenwick 树与顺序统计查询。</summary>
    class OrderStatisticFast final
    {
    public:
        /// <summary>构造未绑定数组的空树。</summary>
        OrderStatisticFast() noexcept = default;

        /// <summary>绑定调用方提供的 Fenwick 树数组并清零。</summary>
        /// <param name="tree">长度至少为 size+1 的可写数组。</param>
        /// <param name="size">逻辑元素个数。</param>
        /// <returns>绑定成功返回 true；空指针或 size 为 0 返回 false。</returns>
        [[nodiscard]] bool Bind(UInt32* tree, SizeType size) noexcept
        {
            if (tree == nullptr || size == 0) { return false; }
            tree_ = tree;
            size_ = size;
            Reset();
            return true;
        }

        /// <summary>把整棵树清零并重置为无权重状态。</summary>
        void Reset() noexcept
        {
            if (tree_ == nullptr) { return; }
            for (SizeType i = 0; i <= size_; ++i) { tree_[i] = 0; }
        }

        /// <summary>返回逻辑元素个数。</summary>
        /// <returns>元素个数；未绑定为 0。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }

        /// <summary>给指定下标的权重累加非负增量。</summary>
        /// <param name="index">0 基下标。</param>
        /// <param name="delta">增量。</param>
        /// <returns>下标合法返回 true；未绑定或越界返回 false。</returns>
        [[nodiscard]] bool Add(SizeType index, UInt32 delta) noexcept
        {
            if (tree_ == nullptr || index >= size_) { return false; }
            for (SizeType i = index + 1; i <= size_; i += i & (~i + 1))
            {
                tree_[i] += delta;
            }
            return true;
        }

        /// <summary>查询前 count 个元素的权重和。</summary>
        /// <param name="count">元素个数，大于 size 时按 size 处理。</param>
        /// <returns>[0, min(count, Size())) 的权重和。</returns>
        [[nodiscard]] UInt32 PrefixSum(SizeType count) const noexcept
        {
            if (tree_ == nullptr || count == 0) { return 0; }
            if (count > size_) { count = size_; }
            UInt32 sum = 0;
            for (SizeType i = count; i > 0; i -= i & (~i + 1)) { sum += tree_[i]; }
            return sum;
        }

        /// <summary>查询半开区间 [begin, end) 的权重和。</summary>
        /// <param name="begin">起始下标，超过 size 时钳制。</param>
        /// <param name="end">结束下标，超过 size 时钳制。</param>
        /// <returns>区间权重和；end 不大于 begin 时返回 0。</returns>
        [[nodiscard]] UInt32 RangeSum(SizeType begin, SizeType end) const noexcept
        {
            if (end <= begin) { return 0; }
            return PrefixSum(end) - PrefixSum(begin);
        }

        /// <summary>返回全部元素的权重和。</summary>
        /// <returns>总权重。</returns>
        [[nodiscard]] UInt32 Total() const noexcept { return PrefixSum(size_); }

        /// <summary>按权重序号查找所在下标。</summary>
        /// <param name="order">0 基权重序号，范围为 [0, Total())。</param>
        /// <returns>最小满足前缀和大于 order 的下标；越界或无权重返回 Size()。</returns>
        [[nodiscard]] SizeType FindByOrder(UInt32 order) const noexcept
        {
            if (tree_ == nullptr || order >= Total()) { return size_; }
            SizeType index = 0;
            UInt32 accumulated = 0;
            SizeType step = 1;
            while ((step << 1) <= size_) { step <<= 1; }
            for (; step != 0; step >>= 1)
            {
                const SizeType next = index + step;
                if (next <= size_ && accumulated + tree_[next] <= order)
                {
                    index = next;
                    accumulated += tree_[next];
                }
            }
            return index < size_ ? index : size_;
        }

    private:
        UInt32* tree_ = nullptr;
        SizeType size_ = 0;
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_ORDERSTATISTICFAST_H
