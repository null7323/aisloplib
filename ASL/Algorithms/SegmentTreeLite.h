// ASL/Algorithms/SegmentTreeLite.h
// 区间最小值线段树
#ifndef ASL_ALGORITHMS_SEGMENTTREELITE_H
#define ASL_ALGORITHMS_SEGMENTTREELITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>调用方持有缓冲的区间最小值线段树。</summary>
    /// <remarks>
    /// 叶子补齐到 2 的幂后，父子下标关系变成 2i / 2i+1 的纯位移，
    /// 因此查找与更新都不需要递归下降，也不需要额外栈。
    /// 补齐区的叶子填最大整数，避免影响真实区间的最小值。
    /// </remarks>
    class SegmentTreeLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SegmentTreeLite() = delete;
        /// <summary>求所需的缓冲长度。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>2 倍补齐长度的最小值。</returns>
        [[nodiscard]] static SizeType RequiredCapacity(SizeType count) noexcept
        {
            SizeType leaf = 1;
            while (leaf < count) { leaf *= 2; }
            return leaf * 2;
        }
        /// <summary>建树。</summary>
        /// <param name="tree">树缓冲，长度不小于 RequiredCapacity(count)。</param>
        /// <param name="capacity">缓冲长度。</param>
        /// <param name="values">原数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>叶子区起点（叶子数）；失败返回 0。</returns>
        static SizeType Build(Int32* tree, SizeType capacity, const Int32* values,
                              SizeType count) noexcept
        {
            if (tree == nullptr || values == nullptr || count == 0) { return 0; }
            SizeType leaf = 1;
            while (leaf < count) { leaf *= 2; }
            if (capacity < leaf * 2) { return 0; }
            for (SizeType index = 0; index < leaf; ++index)
            {
                tree[leaf + index] = index < count ? values[index] : 2147483647;
            }
            for (SizeType index = leaf - 1; index > 0; --index)
            {
                const Int32 left = tree[index * 2];
                const Int32 right = tree[index * 2 + 1];
                tree[index] = left < right ? left : right;
            }
            return leaf;
        }
        /// <summary>查询闭开区间 [begin, end) 的最小值。</summary>
        /// <param name="tree">树缓冲。</param>
        /// <param name="leaf">Build 返回的叶子区起点。</param>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点（不含）。</param>
        /// <returns>区间最小值；空区间返回最大整数。</returns>
        [[nodiscard]] static Int32 RangeMin(const Int32* tree, SizeType leaf, SizeType begin,
                                            SizeType end) noexcept
        {
            if (tree == nullptr || begin >= end) { return 2147483647; }
            Int32 result = 2147483647;
            SizeType left = begin + leaf;
            SizeType right = end + leaf;
            while (left < right)
            {
                if ((left & 1u) != 0)
                {
                    if (tree[left] < result) { result = tree[left]; }
                    ++left;
                }
                if ((right & 1u) != 0)
                {
                    --right;
                    if (tree[right] < result) { result = tree[right]; }
                }
                left >>= 1;
                right >>= 1;
            }
            return result;
        }
        /// <summary>更新单个叶子并向上修复。</summary>
        /// <param name="tree">树缓冲。</param>
        /// <param name="leaf">Build 返回的叶子区起点。</param>
        /// <param name="index">元素下标。</param>
        /// <param name="value">新值。</param>
        /// <returns>修复的结点层数。</returns>
        static SizeType Update(Int32* tree, SizeType leaf, SizeType index, Int32 value) noexcept
        {
            if (tree == nullptr || leaf == 0) { return 0; }
            SizeType node = leaf + index;
            tree[node] = value;
            SizeType levels = 0;
            for (node >>= 1; node > 0; node >>= 1)
            {
                const Int32 left = tree[node * 2];
                const Int32 right = tree[node * 2 + 1];
                tree[node] = left < right ? left : right;
                ++levels;
            }
            return levels;
        }
    };
}
#endif  // ASL_ALGORITHMS_SEGMENTTREELITE_H
