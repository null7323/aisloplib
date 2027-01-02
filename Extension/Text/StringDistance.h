#pragma once

// ============================================================================
//  Extension/StringDistance.h
//  StringMetrics —— 常用字符串距离 / 相似度
//
//  说明
//  --------------------------------------------------------------------------
//    * 输入是 ASL::StringView（UTF-8 字节视图）。距离按**字节**计：
//      对 ASCII 文本与大多数编辑距离用途完全够用；多字节字符会被当作
//      多个单元参与比较。做"字符级"精确度量前请先转 UTF-32。
//    * 全部实现使用两行滚动数组，空间 O(min(m, n))，时间 O(m * n)。
//    * Damerau-Levenshtein 是 **OSA（Optimal String Alignment）** 变体：
//      每个子串最多转置一次，与常见 "fuzzy matching" 库的语义一致；
//      不是完整受限/不受限 Damerau 距离（两者在此场景下极少用到）。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/Runtime/Exceptions.h"
#include "../../ASL/String.h"

#include <utility>
#include <vector>

namespace ASL::Text
{
    /// <summary>字符串距离与相似度算法集合。</summary>
    class StringMetrics final
    {
    public:
        /// <summary>Levenshtein 编辑距离（插入 / 删除 / 替换，各代价 1）。</summary>
        /// <param name="first">第一个字符串视图。</param>
        /// <param name="second">第二个字符串视图。</param>
        /// <returns>最小编辑操作次数。</returns>
        [[nodiscard]] static SizeType LevenshteinDistance(StringView first, StringView second)
        {
            const SizeType leftLength = first.Length();
            const SizeType rightLength = second.Length();
            if (leftLength == 0)
            {
                return rightLength;
            }
            if (rightLength == 0)
            {
                return leftLength;
            }

            // 滚动数组按较短的一侧开，节省内存
            const char* shortText = first.Data();
            const char* longText = second.Data();
            SizeType shortLength = leftLength;
            SizeType longLength = rightLength;
            if (shortLength > longLength)
            {
                std::swap(shortText, longText);
                std::swap(shortLength, longLength);
            }

            std::vector<SizeType> previous(shortLength + 1);
            std::vector<SizeType> current(shortLength + 1);
            for (SizeType i = 0; i <= shortLength; ++i)
            {
                previous[i] = i;
            }

            for (SizeType j = 1; j <= longLength; ++j)
            {
                current[0] = j;
                const char longChar = longText[j - 1];
                for (SizeType i = 1; i <= shortLength; ++i)
                {
                    const SizeType substitution = previous[i - 1] + (shortText[i - 1] == longChar ? 0u : 1u);
                    const SizeType deletion = previous[i] + 1;
                    const SizeType insertion = current[i - 1] + 1;
                    // 不依赖算法库的 min：windows.h 的宏会改写它
                    SizeType best = substitution < deletion ? substitution : deletion;
                    if (insertion < best) { best = insertion; }
                    current[i] = best;
                }
                std::swap(previous, current);
            }
            return previous[shortLength];
        }

        /// <summary>Damerau-Levenshtein（OSA 变体）：在 Levenshtein 基础上允许相邻转置。</summary>
        /// <param name="first">第一个字符串视图。</param>
        /// <param name="second">第二个字符串视图。</param>
        /// <returns>最小编辑操作次数（含相邻转置）。</returns>
        [[nodiscard]] static SizeType DamerauLevenshteinDistance(StringView first, StringView second)
        {
            const SizeType leftLength = first.Length();
            const SizeType rightLength = second.Length();
            if (leftLength == 0)
            {
                return rightLength;
            }
            if (rightLength == 0)
            {
                return leftLength;
            }

            const char* a = first.Data();
            const char* b = second.Data();

            // 三行滚动：当前行、上一行、上上行（转置需要看 i-2 / j-2）
            std::vector<SizeType> previousTwo(rightLength + 1);
            std::vector<SizeType> previous(rightLength + 1);
            std::vector<SizeType> current(rightLength + 1);

            for (SizeType j = 0; j <= rightLength; ++j)
            {
                previous[j] = j;
            }

            for (SizeType i = 1; i <= leftLength; ++i)
            {
                current[0] = i;
                for (SizeType j = 1; j <= rightLength; ++j)
                {
                    const SizeType substitution = previous[j - 1] + (a[i - 1] == b[j - 1] ? 0u : 1u);
                    const SizeType deletion = previous[j] + 1;
                    const SizeType insertion = current[j - 1] + 1;
                    SizeType best = substitution < deletion ? substitution : deletion;
                    if (insertion < best) { best = insertion; }
                    if (i >= 2 && j >= 2 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1])
                    {
                        const SizeType transposed = previousTwo[j - 2] + 1;
                        if (transposed < best) { best = transposed; }
                    }
                    current[j] = best;
                }
                std::swap(previousTwo, previous);
                std::swap(previous, current);
            }
            return previous[rightLength];
        }

        /// <summary>Hamming 距离：等长字符串中对应位置不同的个数。</summary>
        /// <param name="first">第一个字符串视图。</param>
        /// <param name="second">第二个字符串视图；长度必须相同。</param>
        /// <returns>不同的位置数。</returns>
        [[nodiscard]] static SizeType HammingDistance(StringView first, StringView second)
        {
            if (first.Length() != second.Length())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("HammingDistance 要求两个字符串等长");
            }
            SizeType distance = 0;
            for (SizeType i = 0; i < first.Length(); ++i)
            {
                if (first[i] != second[i])
                {
                    ++distance;
                }
            }
            return distance;
        }

        /// <summary>最长公共子序列（LCS）长度；不要求连续。</summary>
        /// <param name="first">第一个字符串视图。</param>
        /// <param name="second">第二个字符串视图。</param>
        /// <returns>LCS 长度（按字节）。</returns>
        [[nodiscard]] static SizeType LongestCommonSubsequenceLength(StringView first, StringView second)
        {
            const SizeType leftLength = first.Length();
            const SizeType rightLength = second.Length();
            if (leftLength == 0 || rightLength == 0)
            {
                return 0;
            }

            // 两行滚动 + 一格对角缓存：diagonal 保存上一轮 [j-1] 的旧值
            std::vector<SizeType> previous(rightLength + 1);
            std::vector<SizeType> current(rightLength + 1);
            for (SizeType j = 0; j <= rightLength; ++j)
            {
                previous[j] = 0;
            }

            for (SizeType i = 1; i <= leftLength; ++i)
            {
                SizeType diagonal = 0;
                current[0] = 0;
                const char leftChar = first[i - 1];
                for (SizeType j = 1; j <= rightLength; ++j)
                {
                    const SizeType upper = previous[j];
                    if (leftChar == second[j - 1])
                    {
                        current[j] = diagonal + 1;
                    }
                    else
                    {
                        current[j] = upper > current[j - 1] ? upper : current[j - 1];
                    }
                    diagonal = upper;
                }
                std::swap(previous, current);
            }
            return previous[rightLength];
        }

        /// <summary>相似度 = 1 - Levenshtein / max(长度)。两个空串视为完全相同。</summary>
        /// <param name="first">第一个字符串视图。</param>
        /// <param name="second">第二个字符串视图。</param>
        /// <returns>[0, 1] 区间的相似度。</returns>
        [[nodiscard]] static Float64 SimilarityRatio(StringView first, StringView second)
        {
            const SizeType leftLength = first.Length();
            const SizeType rightLength = second.Length();
            if (leftLength == 0 && rightLength == 0)
            {
                return 1.0;
            }
            const SizeType longer = leftLength > rightLength ? leftLength : rightLength;
            return 1.0 - static_cast<Float64>(LevenshteinDistance(first, second)) / static_cast<Float64>(longer);
        }
    };
}
