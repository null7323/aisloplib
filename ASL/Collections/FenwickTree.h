#pragma once

// ============================================================================
//  ASL/Collections/FenwickTree.h
//  FenwickTree —— 树状数组（Binary Indexed Tree）
//
//    * Add(index, delta)      —— 单点加（O(log n)）
//    * SetValue(index, value) —— 单点赋（先查旧值再加差量）
//    * PrefixSum(end)         —— 前缀和 [0, end)（O(log n)）
//    * RangeSum(start, end)   —— 区间和 [start, end)
//    * LowerBound(target)     —— 最小下标 index（0 基）使累计和 [0..index] >= target
//                                （target <= 0 返回 0；超过总和返回 Size）
//
//  全部为 Int64 累计；下标 0 起（对外），内部 1 起。长度不可变
//  （变长场景请重建）。
// ============================================================================

#include "List.h"
#include "../Core/Types.h"

#include <vector>

namespace ASL::Collections
{
    /// <summary>树状数组（前缀和 / 单点更新）。</summary>
    class FenwickTree final
    {
    public:
        /// <summary>构造全零数组。</summary>
        /// <param name="size">元素个数。</param>
        explicit FenwickTree(SizeType size)
            : tree(size + 1u, 0u)
            , elementCount(size)
        {}

        /// <summary>由初值构造（n 次 O(log n) 插入）。</summary>
        /// <param name="initialValues">初值列表。</param>
        explicit FenwickTree(const List<Int64>& initialValues)
            : tree(initialValues.Count() + 1u, 0u)
            , elementCount(initialValues.Count())
        {
            const SizeType initialValuesCount = initialValues.Count();
            for (SizeType index = 0; index < initialValuesCount; ++index)
            {
                Add(static_cast<Int32>(index), initialValues[index]);
            }
        }

        /// <summary>元素个数。</summary>
        /// <returns>个数。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return elementCount; }

        /// <summary>单点加 delta。</summary>
        /// <param name="index">下标（0 起）。</param>
        /// <param name="delta">增量。</param>
        void Add(Int32 index, Int64 delta)
        {
            for (SizeType i = static_cast<SizeType>(index) + 1u;
                 i <= elementCount; i += i & (~i + 1u))
            {
                tree[i] += delta;
            }
        }

        /// <summary>单点赋值（内部按差量更新）。</summary>
        /// <param name="index">下标。</param>
        /// <param name="value">新值。</param>
        void SetValue(Int32 index, Int64 value)
        {
            Add(index, value - GetValue(index));
        }

        /// <summary>读单点值。</summary>
        /// <param name="index">下标。</param>
        /// <returns>当前值。</returns>
        [[nodiscard]] Int64 GetValue(Int32 index) const
        {
            return PrefixSum(index + 1) - PrefixSum(index);
        }

        /// <summary>前缀和 [0, end)（end == Size 返回总和；越界按总和截断）。</summary>
        /// <param name="end">排他上界。</param>
        /// <returns>前缀和。</returns>
        [[nodiscard]] Int64 PrefixSum(Int32 end) const
        {
            SizeType i = static_cast<SizeType>(end);
            if (i > elementCount)
            {
                i = elementCount;
            }
            Int64 sum = 0;
            while (i > 0)
            {
                sum += tree[i];
                i -= i & (~i + 1u);
            }
            return sum;
        }

        /// <summary>区间和 [start, end)。</summary>
        /// <param name="start">起点（含）。</param>
        /// <param name="end">终点（排他）。</param>
        /// <returns>区间和。</returns>
        [[nodiscard]] Int64 RangeSum(Int32 start, Int32 end) const
        {
            if (end <= start)
            {
                return 0;
            }
            return PrefixSum(end) - PrefixSum(start);
        }

        /// <summary>总和。</summary>
        /// <returns>全部元素之和。</returns>
        [[nodiscard]] Int64 TotalSum() const { return PrefixSum(static_cast<Int32>(elementCount)); }

        /// <summary>最小下标（0 基）使闭前缀和 [0..index] >= target；target 超过总和返回 Size。</summary>
        /// <param name="target">目标累计值。</param>
        /// <returns>下标。</returns>
        [[nodiscard]] Int32 LowerBound(Int64 target) const
        {
            if (TotalSum() < target)
            {
                return static_cast<Int32>(elementCount);
            }
            SizeType position = 0;
            Int64 accumulated = 0;
            SizeType stride = 1u;
            while (stride * 2u <= elementCount)
            {
                stride *= 2u;
            }
            for (; stride > 0u; stride /= 2u)
            {
                const SizeType next = position + stride;
                if (next <= elementCount && accumulated + tree[next] < target)
                {
                    accumulated += tree[next];
                    position = next;
                }
            }
            return static_cast<Int32>(position);
        }

    private:
        /// <summary>字段 <c>tree</c>（1 起的内部数组）。</summary>
        List<Int64> tree;
        /// <summary>保存 <c>elementCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType elementCount;
    };

    /// <summary>区间加 + 区间和（双树状数组维护差分）。</summary>
    /// <remarks>
    /// 下标 0 起、区间闭；`AddRange(left, right, delta)` 与 `PrefixSum(index)`、
    /// `RangeSum(left, right)` 都按闭区间解释。越界与逆序区间视为 no-op / 0。
    /// </remarks>
    class FenwickRangeAdd final
    {
    private:
        /// <summary>差分 BIT（累加 delta）。</summary>
        std::vector<Int64> first_;
        /// <summary>差分 BIT（累加 delta * 下标）。</summary>
        std::vector<Int64> second_;
        /// <summary>元素个数。</summary>
        SizeType size_ = 0;

        /// <summary>内部加（1 基下标）。</summary>
        static void InternalAdd(std::vector<Int64>& tree, SizeType size, SizeType position,
                                Int64 delta) noexcept
        {
            while (position <= size)
            {
                tree[position] += delta;
                position += position & (~position + 1);
            }
        }

        /// <summary>内部前缀和（1 基下标）。</summary>
        [[nodiscard]] static Int64 InternalSum(const std::vector<Int64>& tree,
                                               SizeType position) noexcept
        {
            Int64 total = 0;
            while (position > 0)
            {
                total += tree[position];
                position -= position & (~position + 1);
            }
            return total;
        }

    public:
        /// <summary>构造长度为 size 的全零结构。</summary>
        /// <param name="size">元素个数。</param>
        explicit FenwickRangeAdd(SizeType size)
            : first_(size + 2, 0)
            , second_(size + 2, 0)
            , size_(size)
        {}

        /// <summary>元素个数。</summary>
        /// <returns>构造时的长度。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }

        /// <summary>闭区间 [left, right] 加 delta。</summary>
        /// <param name="left">左端点（含）。</param>
        /// <param name="right">右端点（含）。</param>
        /// <param name="delta">增量。</param>
        void AddRange(SizeType left, SizeType right, Int64 delta) noexcept
        {
            if (size_ == 0 || left > right || left >= size_)
            {
                return;
            }
            const SizeType last = (right < size_) ? right : size_ - 1;
            InternalAdd(first_, size_, left + 1, delta);
            InternalAdd(first_, size_, last + 2, -delta);
            InternalAdd(second_, size_, left + 1, delta * static_cast<Int64>(left));
            InternalAdd(second_, size_, last + 2, -delta * static_cast<Int64>(last + 1));
        }

        /// <summary>前缀和 [0, index]（闭区间，越界钳到末尾）。</summary>
        /// <param name="index">右端点（含）。</param>
        /// <returns>前缀和。</returns>
        [[nodiscard]] Int64 PrefixSum(SizeType index) const noexcept
        {
            if (size_ == 0)
            {
                return 0;
            }
            const SizeType last = (index < size_) ? index : size_ - 1;
            const Int64 count = static_cast<Int64>(last) + 1;
            return InternalSum(first_, last + 1) * count - InternalSum(second_, last + 1);
        }

        /// <summary>闭区间 [left, right] 的和。</summary>
        /// <param name="left">左端点（含）。</param>
        /// <param name="right">右端点（含）。</param>
        /// <returns>区间和；逆序或越界返回 0。</returns>
        [[nodiscard]] Int64 RangeSum(SizeType left, SizeType right) const noexcept
        {
            if (size_ == 0 || left > right || left >= size_)
            {
                return 0;
            }
            const Int64 high = PrefixSum(right);
            const Int64 low = (left == 0) ? 0 : PrefixSum(left - 1);
            return high - low;
        }
    };
}  // namespace ASL::Collections
