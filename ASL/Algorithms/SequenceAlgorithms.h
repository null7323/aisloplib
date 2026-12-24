// ============================================================================
//  ASL/Algorithms/SequenceAlgorithms.h
//  序列算法合集：
//    * MaximumSubarray           —— 最大子段和（Kadane，返回区间）
//    * Diff                      —— 基于 LCS 的最短编辑脚本（Keep/Insert/Delete）
//    * ShortestCommonSupersequence —— 最短公共超序列
//    * LongestPalindromicSubsequence(Length) —— 最长回文子序列（非子串）
//    * LongestBitonicSubsequenceLength —— 最长双调子序列长度
//    * MinimumWindowSubstring    —— 最小覆盖窗口
// ============================================================================
#ifndef ASL_ALGORITHMS_SEQUENCEALGORITHMS_H
#define ASL_ALGORITHMS_SEQUENCEALGORITHMS_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>最大子段和的结果：和值、起止下标（含）与是否存在。</summary>
    struct MaximumSubarrayResult final
    {
        /// <summary>输入非空时返回 true。</summary>
        bool Found = false;
        /// <summary>子段起始下标（0 基）。</summary>
        SizeType Start = 0;
        /// <summary>子段结束下标（含）。</summary>
        SizeType End = 0;
        /// <summary>子段元素之和。</summary>
        Int64 Sum = 0;
    };

    /// <summary>编辑脚本中的一步操作。</summary>
    struct EditStep final
    {
        /// <summary>操作种类。</summary>
        enum class Kind : UInt8
        {
            /// <summary>两侧字符相同，保留。</summary>
            Keep,
            /// <summary>从右侧插入一个字符。</summary>
            Insert,
            /// <summary>从左侧删除一个字符。</summary>
            Delete
        };

        /// <summary>本步操作。</summary>
        Kind Operation = Kind::Keep;
        /// <summary>左侧字符串中的下标；Insert 时指向插入位置。</summary>
        SizeType LeftIndex = 0;
        /// <summary>右侧字符串中的下标；Delete 时指向删除位置。</summary>
        SizeType RightIndex = 0;
        /// <summary>涉及的字符（Insert 为右侧字符，Delete 为左侧字符）。</summary>
        char Value = '\0';
    };

    /// <summary>最小覆盖窗口的结果：是否找到、起点与长度。</summary>
    struct WindowResult final
    {
        /// <summary>找到覆盖窗口时为 true。</summary>
        bool Found = false;
        /// <summary>窗口起始下标。</summary>
        SizeType Start = 0;
        /// <summary>窗口长度（字符数）。</summary>
        SizeType Length = 0;
    };

    /// <summary>常用序列算法的静态入口。</summary>
    class SequenceAlgorithms final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        SequenceAlgorithms() = delete;

        /// <summary>最大子段和（Kadane，O(n)）：返回和最大的连续区间。</summary>
        /// <param name="values">元素数组；允许全为负数。</param>
        /// <param name="count">元素个数；0 表示空输入。</param>
        /// <returns>和值、起止下标；空输入时 <c>Found</c> 为 false。</returns>
        [[nodiscard]] static MaximumSubarrayResult MaximumSubarray(
            const Int32* values, SizeType count) noexcept
        {
            MaximumSubarrayResult result;
            if (values == nullptr || count == 0) { return result; }
            result.Found = true;
            Int64 best = static_cast<Int64>(values[0]);
            Int64 current = best;
            SizeType bestStart = 0;
            SizeType bestEnd = 0;
            SizeType currentStart = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (current < 0)
                {
                    current = static_cast<Int64>(values[index]);
                    currentStart = index;
                }
                else
                {
                    current += static_cast<Int64>(values[index]);
                }
                if (current > best)
                {
                    best = current;
                    bestStart = currentStart;
                    bestEnd = index;
                }
            }
            result.Start = bestStart;
            result.End = bestEnd;
            result.Sum = best;
            return result;
        }

        /// <summary>最大子段和（列表重载）。</summary>
        /// <param name="values">输入列表。</param>
        /// <returns>和值、起止下标；空列表时 <c>Found</c> 为 false。</returns>
        [[nodiscard]] static MaximumSubarrayResult MaximumSubarray(
            const Collections::List<Int32>& values)
        {
            return MaximumSubarray(values.Data(), values.Count());
        }

        /// <summary>基于最长公共子序列的最短编辑脚本（只产生 Keep/Insert/Delete）。</summary>
        /// <param name="left">原始序列。</param>
        /// <param name="right">目标序列。</param>
        /// <returns>按从左到右顺序排列的编辑步骤。</returns>
        [[nodiscard]] static Collections::List<EditStep> Diff(StringView left,
                                                              StringView right)
        {
            const SizeType leftLength = left.Length();
            const SizeType rightLength = right.Length();
            const SizeType columns = rightLength + 1;
            std::vector<UInt32> table((leftLength + 1) * columns, 0);
            for (SizeType i = leftLength; i-- > 0;)
            {
                for (SizeType j = rightLength; j-- > 0;)
                {
                    const SizeType cell = i * columns + j;
                    if (left[i] == right[j])
                    {
                        table[cell] = table[(i + 1) * columns + (j + 1)] + 1;
                    }
                    else
                    {
                        const UInt32 skipLeft = table[(i + 1) * columns + j];
                        const UInt32 skipRight = table[i * columns + (j + 1)];
                        table[cell] = skipLeft >= skipRight ? skipLeft : skipRight;
                    }
                }
            }
            Collections::List<EditStep> steps;
            SizeType i = 0;
            SizeType j = 0;
            while (i < leftLength && j < rightLength)
            {
                if (left[i] == right[j])
                {
                    EditStep step;
                    step.Operation = EditStep::Kind::Keep;
                    step.LeftIndex = i;
                    step.RightIndex = j;
                    step.Value = left[i];
                    steps.PushBack(step);
                    ++i;
                    ++j;
                }
                else if (table[(i + 1) * columns + j] >=
                         table[i * columns + (j + 1)])
                {
                    EditStep step;
                    step.Operation = EditStep::Kind::Delete;
                    step.LeftIndex = i;
                    step.RightIndex = j;
                    step.Value = left[i];
                    steps.PushBack(step);
                    ++i;
                }
                else
                {
                    EditStep step;
                    step.Operation = EditStep::Kind::Insert;
                    step.LeftIndex = i;
                    step.RightIndex = j;
                    step.Value = right[j];
                    steps.PushBack(step);
                    ++j;
                }
            }
            while (i < leftLength)
            {
                EditStep step;
                step.Operation = EditStep::Kind::Delete;
                step.LeftIndex = i;
                step.RightIndex = j;
                step.Value = left[i];
                steps.PushBack(step);
                ++i;
            }
            while (j < rightLength)
            {
                EditStep step;
                step.Operation = EditStep::Kind::Insert;
                step.LeftIndex = i;
                step.RightIndex = j;
                step.Value = right[j];
                steps.PushBack(step);
                ++j;
            }
            return steps;
        }

        /// <summary>最短公共超序列：同时以 left 与 right 为子序列的最短字符串。</summary>
        /// <param name="left">第一个序列。</param>
        /// <param name="right">第二个序列。</param>
        /// <returns>最短公共超序列；任一为空时返回另一个的副本。</returns>
        [[nodiscard]] static String ShortestCommonSupersequence(StringView left,
                                                                StringView right)
        {
            const SizeType leftLength = left.Length();
            const SizeType rightLength = right.Length();
            if (leftLength == 0) { return String(right); }
            if (rightLength == 0) { return String(left); }
            const SizeType columns = rightLength + 1;
            std::vector<UInt32> table((leftLength + 1) * columns, 0);
            for (SizeType i = leftLength; i-- > 0;)
            {
                for (SizeType j = rightLength; j-- > 0;)
                {
                    const SizeType cell = i * columns + j;
                    if (left[i] == right[j])
                    {
                        table[cell] = table[(i + 1) * columns + (j + 1)] + 1;
                    }
                    else
                    {
                        const UInt32 skipLeft = table[(i + 1) * columns + j];
                        const UInt32 skipRight = table[i * columns + (j + 1)];
                        table[cell] = skipLeft >= skipRight ? skipLeft : skipRight;
                    }
                }
            }
            String result;
            SizeType i = 0;
            SizeType j = 0;
            while (i < leftLength && j < rightLength)
            {
                if (left[i] == right[j])
                {
                    result.PushBack(left[i]);
                    ++i;
                    ++j;
                }
                else if (table[(i + 1) * columns + j] >=
                         table[i * columns + (j + 1)])
                {
                    result.PushBack(left[i]);
                    ++i;
                }
                else
                {
                    result.PushBack(right[j]);
                    ++j;
                }
            }
            while (i < leftLength) { result.PushBack(left[i]); ++i; }
            while (j < rightLength) { result.PushBack(right[j]); ++j; }
            return result;
        }

        /// <summary>最长回文子序列长度（不要求连续）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长回文子序列的字符数；空串返回 0。</returns>
        [[nodiscard]] static SizeType LongestPalindromicSubsequenceLength(
            StringView text)
        {
            const SizeType length = text.Length();
            if (length == 0) { return 0; }
            std::vector<UInt32> table(length * length, 0);
            for (SizeType span = 1; span <= length; ++span)
            {
                for (SizeType i = 0; i + span <= length; ++i)
                {
                    const SizeType j = i + span - 1;
                    if (i == j)
                    {
                        table[i * length + j] = 1;
                    }
                    else if (text[i] == text[j])
                    {
                        const UInt32 inner = span == 2
                                                 ? 0
                                                 : table[(i + 1) * length + (j - 1)];
                        table[i * length + j] = inner + 2;
                    }
                    else
                    {
                        const UInt32 left = table[(i + 1) * length + j];
                        const UInt32 right = table[i * length + (j - 1)];
                        table[i * length + j] = left >= right ? left : right;
                    }
                }
            }
            return static_cast<SizeType>(table[length - 1]);
        }

        /// <summary>最长回文子序列本身（字典序不保证唯一，返回一种最优解）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长回文子序列；空串返回空串。</returns>
        [[nodiscard]] static String LongestPalindromicSubsequence(StringView text)
        {
            const SizeType length = text.Length();
            if (length == 0) { return String(); }
            std::vector<UInt32> table(length * length, 0);
            for (SizeType span = 1; span <= length; ++span)
            {
                for (SizeType i = 0; i + span <= length; ++i)
                {
                    const SizeType j = i + span - 1;
                    if (i == j)
                    {
                        table[i * length + j] = 1;
                    }
                    else if (text[i] == text[j])
                    {
                        const UInt32 inner = span == 2
                                                 ? 0
                                                 : table[(i + 1) * length + (j - 1)];
                        table[i * length + j] = inner + 2;
                    }
                    else
                    {
                        const UInt32 left = table[(i + 1) * length + j];
                        const UInt32 right = table[i * length + (j - 1)];
                        table[i * length + j] = left >= right ? left : right;
                    }
                }
            }
            String half;
            SizeType i = 0;
            SizeType j = length - 1;
            while (i < j)
            {
                if (text[i] == text[j])
                {
                    half.PushBack(text[i]);
                    ++i;
                    --j;
                }
                else if (table[(i + 1) * length + j] >=
                         table[i * length + (j - 1)])
                {
                    ++i;
                }
                else
                {
                    --j;
                }
            }
            String result = half;
            if (i == j) { result.PushBack(text[i]); }
            const String reversed = half.Reverse();
            for (SizeType index = 0; index < reversed.Length(); ++index)
            {
                result.PushBack(reversed[index]);
            }
            return result;
        }

        /// <summary>最长双调子序列长度（先严格递增后严格递减）。</summary>
        /// <param name="values">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最长双调子序列长度；空输入返回 0。</returns>
        [[nodiscard]] static SizeType LongestBitonicSubsequenceLength(
            const Int32* values, SizeType count)
        {
            if (values == nullptr || count == 0) { return 0; }
            std::vector<UInt32> increasing(count, 1);
            std::vector<UInt32> decreasing(count, 1);
            for (SizeType i = 1; i < count; ++i)
            {
                for (SizeType j = 0; j < i; ++j)
                {
                    if (values[j] < values[i] &&
                        increasing[j] + 1 > increasing[i])
                    {
                        increasing[i] = increasing[j] + 1;
                    }
                }
            }
            for (SizeType i = count - 1; i-- > 0;)
            {
                for (SizeType j = i + 1; j < count; ++j)
                {
                    if (values[j] < values[i] &&
                        decreasing[j] + 1 > decreasing[i])
                    {
                        decreasing[i] = decreasing[j] + 1;
                    }
                }
            }
            SizeType best = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const SizeType length =
                    static_cast<SizeType>(increasing[i] + decreasing[i] - 1);
                if (length > best) { best = length; }
            }
            return best;
        }

        /// <summary>最长双调子序列长度（列表重载）。</summary>
        /// <param name="values">输入列表。</param>
        /// <returns>最长双调子序列长度；空列表返回 0。</returns>
        [[nodiscard]] static SizeType LongestBitonicSubsequenceLength(
            const Collections::List<Int32>& values)
        {
            return LongestBitonicSubsequenceLength(values.Data(), values.Count());
        }

        /// <summary>最小覆盖窗口：包含 required 全部字符（含重复次数）的最短连续区间。</summary>
        /// <param name="source">被搜索的文本。</param>
        /// <param name="required">需要覆盖的字符集合（按 ASCII 统计）。</param>
        /// <returns>窗口位置与长度；不存在时 <c>Found</c> 为 false。</returns>
        [[nodiscard]] static WindowResult MinimumWindowSubstring(StringView source,
                                                                 StringView required)
        {
            WindowResult result;
            if (required.Length() == 0)
            {
                result.Found = true;
                return result;
            }
            if (source.Length() == 0 || source.Length() < required.Length())
            {
                return result;
            }
            Int32 need[256] = {};
            Int32 have[256] = {};
            SizeType distinct = 0;
            const SizeType requiredLength = required.Length();
            for (SizeType index = 0; index < requiredLength; ++index)
            {
                const unsigned char key =
                    static_cast<unsigned char>(required[index]);
                if (need[key] == 0) { ++distinct; }
                ++need[key];
            }
            SizeType matched = 0;
            SizeType left = 0;
            SizeType bestStart = 0;
            SizeType bestLength = 0;
            bool found = false;
            const SizeType sourceLength = source.Length();
            for (SizeType right = 0; right < sourceLength; ++right)
            {
                const unsigned char key =
                    static_cast<unsigned char>(source[right]);
                ++have[key];
                if (need[key] > 0 && have[key] == need[key]) { ++matched; }
                while (matched == distinct)
                {
                    const SizeType windowLength = right - left + 1;
                    if (!found || windowLength < bestLength)
                    {
                        found = true;
                        bestStart = left;
                        bestLength = windowLength;
                    }
                    const unsigned char leftKey =
                        static_cast<unsigned char>(source[left]);
                    --have[leftKey];
                    if (need[leftKey] > 0 && have[leftKey] < need[leftKey])
                    {
                        --matched;
                    }
                    ++left;
                }
            }
            result.Found = found;
            result.Start = bestStart;
            result.Length = bestLength;
            return result;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_SEQUENCEALGORITHMS_H
