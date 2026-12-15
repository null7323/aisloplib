#pragma once

// ============================================================================
//  ASL/Algorithms/Monotonic.h
//  单调栈 / 单调队列算法族 —— 线性时间解决「窗口极值」「下一个更大元素」
//  「最长递增子序列」「直方图最大矩形」
//
//  性能约定（本模块的重点）
//  --------------------------------------------------------------------------
//  * 每个算法都是 O(n)（LIS 为 O(n log n)），每个元素最多入栈/出栈一次；
//  * 主接口接受调用方提供的 Collections::Span 输出与工作缓冲，**零分配**，
//    可放进热路径循环、可复用缓冲、可对同一份数据连续跑多次；
//  * 便利重载（只传输入）内部用一次 List::Reserve 分配工作缓冲，适合一次性调用；
//  * 内部队列用「下标数组 + head 游标」而非 std::deque，避免分块间接寻址，
//    也避免 pop_front 的元素搬移。
//
//  与既有模块的分工
//  --------------------------------------------------------------------------
//    SparseTable    静态数组 **任意** 区间最值查询，O(n log n) 空间 / O(1) 查询；
//    SegmentTree    支持点更新，O(log n) 查询；
//    Monotonic      **固定窗口** 滑过整个序列，一次算出所有窗口的最值，
//                    O(n) 时间 / O(k) 空间，不做随机区间查询。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * 半开语义：输出第 j 项对应窗口 [j, j + window)；
//  * window == 0 或 window > input.Count() 时返回 0（不写输出）；
//  * 输出/工作缓冲容量不足时返回 0，不越界写；
//  * NextGreater / NextSmaller 的「无解」用 InvalidIndex 表示；相等元素不算
//    严格更大/更小，会被弹出（即结果是严格关系）；
//  * LargestRectangleInHistogram 的输入高度必须非负，返回 UInt64 面积。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"

#include <algorithm>
#include <functional>
#include <utility>

namespace ASL::Algorithms
{
    /// <summary>单调栈 / 单调队列算法（全部静态，无状态）。</summary>
    class Monotonic final
    {
    public:
        /// <summary>构造 <c>Monotonic</c>：按参数初始化实例。</summary>
        Monotonic() = delete;

        // ====================================================================
        //  滑动窗口最值
        // ====================================================================

        /// <summary>零分配计算所有窗口最小值；返回写入的元素个数。</summary>
        /// <param name="input">输入序列。</param>
        /// <param name="window">窗口长度。</param>
        /// <param name="output">结果缓冲，至少需要 input.Count() - window + 1 项。</param>
        /// <param name="work">下标工作缓冲，至少需要 input.Count() 项。</param>
        /// <param name="compare">严格弱序比较器。</param>
        /// <returns>写入个数；参数非法或缓冲不足返回 0。</returns>
        template <typename T, typename Compare = std::less<T>>
        [[nodiscard]] static SizeType SlidingMinimum(Collections::Span<const T> input,
                                                     SizeType window,
                                                     Collections::Span<T> output,
                                                     Collections::Span<SizeType> work,
                                                     Compare compare = Compare())
        {
            return SlidingCore<T, Compare>(input, window, output, work, compare);
        }

        /// <summary>零分配计算所有窗口最大值；返回写入的元素个数。</summary>
        template <typename T, typename Compare = std::greater<T>>
        [[nodiscard]] static SizeType SlidingMaximum(Collections::Span<const T> input,
                                                     SizeType window,
                                                     Collections::Span<T> output,
                                                     Collections::Span<SizeType> work,
                                                     Compare compare = Compare())
        {
            return SlidingCore<T, Compare>(input, window, output, work, compare);
        }

        /// <summary>便利重载：返回所有窗口最小值（内部分配一次工作缓冲）。</summary>
        template <typename T, typename Compare = std::less<T>>
        [[nodiscard]] static Collections::List<T> SlidingMinimum(
            Collections::Span<const T> input, SizeType window, Compare compare = Compare())
        {
            Collections::List<T> output;
            if (window == 0 || window > input.Count()) { return output; }
            const SizeType resultCount = input.Count() - window + 1;
            output.Resize(resultCount);
            Collections::List<SizeType> work;
            work.Resize(input.Count());
            SlidingCore<T, Compare>(input, window,
                                          Collections::Span<T>(output.Data(), resultCount),
                                          Collections::Span<SizeType>(work.Data(), input.Count()),
                                          compare);
            return output;
        }

        /// <summary>便利重载：返回所有窗口最大值（内部分配一次工作缓冲）。</summary>
        template <typename T, typename Compare = std::greater<T>>
        [[nodiscard]] static Collections::List<T> SlidingMaximum(
            Collections::Span<const T> input, SizeType window, Compare compare = Compare())
        {
            Collections::List<T> output;
            if (window == 0 || window > input.Count()) { return output; }
            const SizeType resultCount = input.Count() - window + 1;
            output.Resize(resultCount);
            Collections::List<SizeType> work;
            work.Resize(input.Count());
            SlidingCore<T, Compare>(input, window,
                                           Collections::Span<T>(output.Data(), resultCount),
                                           Collections::Span<SizeType>(work.Data(), input.Count()),
                                           compare);
            return output;
        }

        // ====================================================================
        //  下一个严格更大 / 更小元素
        // ====================================================================

        /// <summary>零分配：output[i] = 右侧第一个严格大于 input[i] 的下标。</summary>
        template <typename T, typename Compare = std::less<T>>
        [[nodiscard]] static SizeType NextGreater(Collections::Span<const T> input,
                                                  Collections::Span<SizeType> output,
                                                  Collections::Span<SizeType> work,
                                                  Compare compare = Compare())
        {
            return NextCore<true, T, Compare>(input, output, work, compare);
        }

        /// <summary>零分配：output[i] = 右侧第一个严格小于 input[i] 的下标。</summary>
        template <typename T, typename Compare = std::less<T>>
        [[nodiscard]] static SizeType NextSmaller(Collections::Span<const T> input,
                                                  Collections::Span<SizeType> output,
                                                  Collections::Span<SizeType> work,
                                                  Compare compare = Compare())
        {
            return NextCore<false, T, Compare>(input, output, work, compare);
        }

        /// <summary>便利重载：右侧第一个严格更大元素的下标列表。</summary>
        template <typename T, typename Compare = std::less<T>>
        [[nodiscard]] static Collections::List<SizeType> NextGreater(
            Collections::Span<const T> input, Compare compare = Compare())
        {
            Collections::List<SizeType> output;
            output.Resize(input.Count());
            Collections::List<SizeType> work;
            work.Resize(input.Count());
            NextCore<true, T, Compare>(input,
                                       Collections::Span<SizeType>(output.Data(), input.Count()),
                                       Collections::Span<SizeType>(work.Data(), input.Count()),
                                       compare);
            return output;
        }

        /// <summary>便利重载：右侧第一个严格更小元素的下标列表。</summary>
        template <typename T, typename Compare = std::less<T>>
        [[nodiscard]] static Collections::List<SizeType> NextSmaller(
            Collections::Span<const T> input, Compare compare = Compare())
        {
            Collections::List<SizeType> output;
            output.Resize(input.Count());
            Collections::List<SizeType> work;
            work.Resize(input.Count());
            NextCore<false, T, Compare>(input,
                                        Collections::Span<SizeType>(output.Data(), input.Count()),
                                        Collections::Span<SizeType>(work.Data(), input.Count()),
                                        compare);
            return output;
        }

        // ====================================================================
        //  最长递增子序列（Patience sorting）
        // ====================================================================

        /// <summary>零分配：最长严格递增子序列长度；tails/work 至少 input.Count() 项。</summary>
        template <typename T, typename Compare = std::less<T>>
        [[nodiscard]] static SizeType LongestIncreasingSubsequenceLength(
            Collections::Span<const T> input,
            Collections::Span<T> tails,
            Compare compare = Compare())
        {
            if (tails.Count() < input.Count()) { return 0; }
            SizeType length = 0;
            for (SizeType i = 0; i < input.Count(); ++i)
            {
                const T& value = input[i];
                // 第一个 >= value 的位置：严格递增用 lower_bound
                SizeType low = 0;
                SizeType high = length;
                while (low < high)
                {
                    const SizeType mid = low + (high - low) / 2;
                    if (compare(tails[mid], value))
                    {
                        low = mid + 1;
                    }
                    else
                    {
                        high = mid;
                    }
                }
                tails[low] = value;
                if (low == length) { ++length; }
            }
            return length;
        }

        /// <summary>便利重载：最长严格递增子序列长度。</summary>
        template <typename T, typename Compare = std::less<T>>
        [[nodiscard]] static SizeType LongestIncreasingSubsequenceLength(
            Collections::Span<const T> input, Compare compare = Compare())
        {
            Collections::List<T> tails;
            tails.Resize(input.Count());
            return LongestIncreasingSubsequenceLength<T, Compare>(
                input, Collections::Span<T>(tails.Data(), input.Count()), compare);
        }

        /// <summary>重建一个最长严格递增子序列（按值）。</summary>
        template <typename T, typename Compare = std::less<T>>
        [[nodiscard]] static Collections::List<T> LongestIncreasingSubsequence(
            Collections::Span<const T> input, Compare compare = Compare())
        {
            const SizeType count = input.Count();
            Collections::List<T> tails;
            Collections::List<SizeType> tailIndices;
            Collections::List<SizeType> previous;
            tails.Resize(count);
            tailIndices.Resize(count);
            previous.Resize(count);

            SizeType length = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                SizeType low = 0;
                SizeType high = length;
                while (low < high)
                {
                    const SizeType mid = low + (high - low) / 2;
                    if (compare(tails[mid], input[i])) { low = mid + 1; }
                    else { high = mid; }
                }
                tails[low] = input[i];
                tailIndices[low] = i;
                previous[i] = (low == 0) ? InvalidIndex : tailIndices[low - 1];
                if (low == length) { ++length; }
            }

            Collections::List<T> result;
            result.Resize(length);
            SizeType cursor = (length == 0) ? InvalidIndex : tailIndices[length - 1];
            for (SizeType k = length; k > 0; --k)
            {
                result[k - 1] = input[cursor];
                cursor = previous[cursor];
            }
            return result;
        }

        // ====================================================================
        //  直方图最大矩形
        // ====================================================================

        /// <summary>零分配：柱状图最大矩形面积；work 至少 input.Count() + 1 项。</summary>
        template <typename T, typename Compare = std::less<T>>
        [[nodiscard]] static UInt64 LargestRectangleInHistogram(
            Collections::Span<const T> input,
            Collections::Span<SizeType> work,
            Compare compare = Compare())
        {
            const SizeType count = input.Count();
            if (work.Count() < count + 1) { return 0; }

            SizeType top = 0;
            UInt64 best = 0;
            for (SizeType i = 0; i <= count; ++i)
            {
                // i == count 是虚拟哨兵：强制清空栈，且不依赖具体「零高度」类型，
                // 因此浮点 / 自定义高度类型同样可用。
                const bool sentinel = (i == count);
                while (top > 0 &&
                       (sentinel || compare(input[i], input[work[top - 1]])))
                {
                    --top;
                    const UInt64 height = static_cast<UInt64>(input[work[top]]);
                    const SizeType left = (top == 0) ? 0 : work[top - 1] + 1;
                    const UInt64 width = static_cast<UInt64>(i - left);
                    best = (std::max)(best, height * width);
                }
                if (!sentinel)
                {
                    work[top++] = i;
                }
            }
            return best;
        }

        /// <summary>便利重载：柱状图最大矩形面积。</summary>
        template <typename T, typename Compare = std::less<T>>
        [[nodiscard]] static UInt64 LargestRectangleInHistogram(
            Collections::Span<const T> input, Compare compare = Compare())
        {
            Collections::List<SizeType> work;
            work.Resize(input.Count() + 1);
            return LargestRectangleInHistogram<T, Compare>(
                input, Collections::Span<SizeType>(work.Data(), input.Count() + 1), compare);
        }

    private:
        template <typename T, typename Compare>
        static SizeType SlidingCore(Collections::Span<const T> input, SizeType window,
                                    Collections::Span<T> output,
                                    Collections::Span<SizeType> work,
                                    Compare compare)
        {
            const SizeType count = input.Count();
            if (window == 0 || window > count) { return 0; }
            const SizeType resultCount = count - window + 1;
            if (output.Count() < resultCount || work.Count() < count) { return 0; }

            SizeType head = 0;
            SizeType tail = 0;   // 队列有效区间 [head, tail)
            SizeType written = 0;

            for (SizeType i = 0; i < count; ++i)
            {
                // 尾部所有「不优于新元素」的下标出队。
                // Compare 表达「优先」关系：最小值用 less（小的优先），
                // 最大值用 greater（大的优先）。两种情形下统一的淘汰条件都是
                // !compare(队尾, 新元素)，即「队尾不比新元素更优先」。
                while (tail > head)
                {
                    const SizeType last = work[tail - 1];
                    if (compare(input[last], input[i])) { break; }
                    --tail;
                }
                work[tail++] = i;

                // 窗口左边界越过队头则出队（每个下标最多出队一次，均摊 O(1)）
                while (head < tail && work[head] + window <= i)
                {
                    ++head;
                }

                if (i + 1 >= window)
                {
                    output[written++] = input[work[head]];
                }
            }
            return written;
        }

        template <bool Greater, typename T, typename Compare>
        static SizeType NextCore(Collections::Span<const T> input,
                                 Collections::Span<SizeType> output,
                                 Collections::Span<SizeType> work,
                                 Compare compare)
        {
            const SizeType count = input.Count();
            if (output.Count() < count || work.Count() < count) { return 0; }

            SizeType top = 0;
            for (SizeType i = count; i > 0; --i)
            {
                const SizeType index = i - 1;
                while (top > 0)
                {
                    const SizeType candidate = work[top - 1];
                    // 严格更大：栈顶 <= 当前则弹出；严格更小：栈顶 >= 当前则弹出
                    const bool shouldPop = Greater
                        ? !compare(input[index], input[candidate])   // !(cur < top) → top <= cur
                        : !compare(input[candidate], input[index]);  // !(top < cur) → top >= cur
                    if (!shouldPop) { break; }
                    --top;
                }
                output[index] = (top == 0) ? InvalidIndex : work[top - 1];
                work[top++] = index;
            }
            return count;
        }
    };
}  // namespace ASL::Algorithms
