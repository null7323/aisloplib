// ASL/Algorithms/FenwickTreeLite.h
// 树状数组
#ifndef ASL_ALGORITHMS_FENWICKTREELITE_H
#define ASL_ALGORITHMS_FENWICKTREELITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>调用方持有缓冲的树状数组。</summary>
    /// <remarks>
    /// 树状数组把每个下标 i 的管辖范围定成 lowbit(i)，因此点更新只需沿
    /// i += lowbit(i) 上溯，前缀和只需 i -= lowbit(i) 下跳，两者都是 O(log n)。
    /// 缓冲长度是 count + 1，下标 0 不用，这样可以避免大量减一运算。
    /// </remarks>
    class FenwickTreeLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FenwickTreeLite() = delete;
        /// <summary>由原数组构建树。</summary>
        /// <param name="tree">树缓冲，长度不小于 count + 1。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="values">原数组，可为 nullptr（等价于全零）。</param>
        /// <returns>写入的树长度。</returns>
        static SizeType Build(Int64* tree, SizeType count, const Int32* values) noexcept
        {
            if (tree == nullptr) { return 0; }
            tree[0] = 0;
            for (SizeType index = 1; index <= count; ++index)
            {
                tree[index] = values == nullptr ? 0 : static_cast<Int64>(values[index - 1]);
            }
            for (SizeType index = 1; index <= count; ++index)
            {
                const SizeType parent = index + (index & (~index + 1));
                if (parent <= count) { tree[parent] += tree[index]; }
            }
            return count + 1;
        }
        /// <summary>点更新：第 index 个元素加 delta。</summary>
        /// <param name="tree">树缓冲。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="index">下标，从 1 开始。</param>
        /// <param name="delta">增量。</param>
        /// <returns>更新的结点个数。</returns>
        static SizeType Add(Int64* tree, SizeType count, SizeType index, Int64 delta) noexcept
        {
            if (tree == nullptr || index == 0) { return 0; }
            SizeType steps = 0;
            for (SizeType cursor = index; cursor <= count;
                 cursor += cursor & (~cursor + 1))
            {
                tree[cursor] += delta;
                ++steps;
            }
            return steps;
        }
        /// <summary>前缀和：前 index 个元素之和。</summary>
        /// <param name="tree">树缓冲。</param>
        /// <param name="index">元素个数，0 表示空前缀。</param>
        /// <returns>前缀和。</returns>
        [[nodiscard]] static Int64 PrefixSum(const Int64* tree, SizeType index) noexcept
        {
            if (tree == nullptr) { return 0; }
            Int64 total = 0;
            for (SizeType cursor = index; cursor > 0; cursor -= cursor & (~cursor + 1))
            {
                total += tree[cursor];
            }
            return total;
        }
        /// <summary>区间和（1 基，闭开区间 [begin, end)）。</summary>
        /// <param name="tree">树缓冲。</param>
        /// <param name="begin">起点，从 1 开始。</param>
        /// <param name="end">终点（不含），从 1 开始计。</param>
        /// <returns>区间和。</returns>
        [[nodiscard]] static Int64 RangeSum(const Int64* tree, SizeType begin,
                                            SizeType end) noexcept
        {
            if (begin >= end) { return 0; }
            return PrefixSum(tree, end - 1) - PrefixSum(tree, begin - 1);
        }
        /// <summary>求前缀和首次达到目标值的位置。</summary>
        /// <param name="tree">树缓冲。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标前缀和（须为正）。</param>
        /// <returns>下标（1 基）；不存在返回 0。</returns>
        [[nodiscard]] static SizeType LowerBound(const Int64* tree, SizeType count,
                                                 Int64 target) noexcept
        {
            if (tree == nullptr || target <= 0) { return 0; }
            SizeType step = 1;
            while (step < count) { step *= 2; }
            SizeType position = 0;
            Int64 accumulated = 0;
            for (; step > 0; step /= 2)
            {
                const SizeType next = position + step;
                if (next <= count && accumulated + tree[next] < target)
                {
                    position = next;
                    accumulated += tree[next];
                }
            }
            return position + 1 <= count ? position + 1 : 0;
        }
    };
}
#endif  // ASL_ALGORITHMS_FENWICKTREELITE_H
