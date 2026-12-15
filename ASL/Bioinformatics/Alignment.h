#pragma once

// ============================================================================
//  ASL/Bioinformatics/Alignment.h
//  序列比对：Needleman-Wunsch 全局比对、Smith-Waterman 局部比对、
//  Levenshtein 编辑距离
//
//  约定
//  --------------------------------------------------------------------------
//    * 打分参数 match / mismatch / gap 由调用方给出，默认 2 / -1 / -2；
//    * 空位统一用 '-' 表示；比对结果中的 StartA / StartB 指局部比对在
//      原序列上的 0 基起点（全局比对恒为 0）；
//    * 平局时优先走对角线（替换/匹配），其次是上方、左侧，保证结果确定；
//    * 所有算法用扁平矩阵，长度乘积过大时由调用方自行控制输入规模。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
#include <vector>

namespace ASL::Bioinformatics
{
    /// <summary>序列比对结果。</summary>
    struct AlignmentResult final
    {
        /// <summary>比对得分。</summary>
        Int32 Score = 0;
        /// <summary>带空位的序列 A。</summary>
        String AlignedA;
        /// <summary>带空位的序列 B。</summary>
        String AlignedB;
        /// <summary>A 的比对起点（0 基）。</summary>
        SizeType StartA = 0;
        /// <summary>B 的比对起点（0 基）。</summary>
        SizeType StartB = 0;
    };

    /// <summary>动态规划序列比对。</summary>
    class Alignment final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        Alignment() = delete;

        /// <summary>Needleman-Wunsch 全局比对。</summary>
        /// <param name="first">序列 A。</param>
        /// <param name="second">序列 B。</param>
        /// <param name="matchScore">匹配得分。</param>
        /// <param name="mismatchScore">错配得分。</param>
        /// <param name="gapScore">空位得分（通常为负）。</param>
        /// <returns>全局比对结果。</returns>
        [[nodiscard]] static AlignmentResult NeedlemanWunsch(
            const StringView& first, const StringView& second,
            Int32 matchScore = 2, Int32 mismatchScore = -1, Int32 gapScore = -2)
        {
            const SizeType m = first.Length();
            const SizeType n = second.Length();
            const SizeType stride = n + 1;
            std::vector<Int32> score((m + 1) * stride, 0);
            std::vector<UInt8> direction((m + 1) * stride, 0);
            for (SizeType i = 1; i <= m; ++i)
            {
                score[i * stride] = static_cast<Int32>(i) * gapScore;
                direction[i * stride] = 2;
            }
            for (SizeType j = 1; j <= n; ++j)
            {
                score[j] = static_cast<Int32>(j) * gapScore;
                direction[j] = 3;
            }
            for (SizeType i = 1; i <= m; ++i)
            {
                for (SizeType j = 1; j <= n; ++j)
                {
                    const Int32 diagonal = score[(i - 1) * stride + (j - 1)] +
                                           (first[i - 1] == second[j - 1] ? matchScore
                                                                          : mismatchScore);
                    const Int32 up = score[(i - 1) * stride + j] + gapScore;
                    const Int32 left = score[i * stride + (j - 1)] + gapScore;
                    const Int32 best = (std::max)(diagonal, (std::max)(up, left));
                    score[i * stride + j] = best;
                    direction[i * stride + j] = (best == diagonal) ? 1 : ((best == up) ? 2 : 3);
                }
            }

            AlignmentResult result;
            result.Score = score[m * stride + n];
            String reversedA;
            String reversedB;
            SizeType i = m;
            SizeType j = n;
            while (i > 0 || j > 0)
            {
                UInt8 step = (i > 0 && j > 0) ? direction[i * stride + j]
                                              : static_cast<UInt8>(i > 0 ? 2 : 3);
                if (step == 1)
                {
                    reversedA.PushBack(first[i - 1]);
                    reversedB.PushBack(second[j - 1]);
                    --i;
                    --j;
                }
                else if (step == 2)
                {
                    reversedA.PushBack(first[i - 1]);
                    reversedB.PushBack('-');
                    --i;
                }
                else
                {
                    reversedA.PushBack('-');
                    reversedB.PushBack(second[j - 1]);
                    --j;
                }
            }
            result.AlignedA = Reverse(reversedA);
            result.AlignedB = Reverse(reversedB);
            return result;
        }

        /// <summary>Smith-Waterman 局部比对。</summary>
        /// <param name="first">序列 A。</param>
        /// <param name="second">序列 B。</param>
        /// <param name="matchScore">匹配得分。</param>
        /// <param name="mismatchScore">错配得分。</param>
        /// <param name="gapScore">空位得分（通常为负）。</param>
        /// <returns>得分最高的局部比对；全为负分时返回空比对。</returns>
        [[nodiscard]] static AlignmentResult SmithWaterman(
            const StringView& first, const StringView& second,
            Int32 matchScore = 2, Int32 mismatchScore = -1, Int32 gapScore = -2)
        {
            const SizeType m = first.Length();
            const SizeType n = second.Length();
            const SizeType stride = n + 1;
            std::vector<Int32> score((m + 1) * stride, 0);
            std::vector<UInt8> direction((m + 1) * stride, 0);
            Int32 bestScore = 0;
            SizeType bestI = 0;
            SizeType bestJ = 0;
            for (SizeType i = 1; i <= m; ++i)
            {
                for (SizeType j = 1; j <= n; ++j)
                {
                    const Int32 diagonal = score[(i - 1) * stride + (j - 1)] +
                                           (first[i - 1] == second[j - 1] ? matchScore
                                                                          : mismatchScore);
                    const Int32 up = score[(i - 1) * stride + j] + gapScore;
                    const Int32 left = score[i * stride + (j - 1)] + gapScore;
                    const Int32 candidate = (std::max)(diagonal, (std::max)(up, left));
                    if (candidate > 0)
                    {
                        score[i * stride + j] = candidate;
                        direction[i * stride + j] =
                            (candidate == diagonal) ? 1 : ((candidate == up) ? 2 : 3);
                        if (candidate > bestScore)
                        {
                            bestScore = candidate;
                            bestI = i;
                            bestJ = j;
                        }
                    }
                }
            }

            AlignmentResult result;
            result.Score = bestScore;
            if (bestScore == 0)
            {
                return result;
            }
            String reversedA;
            String reversedB;
            SizeType i = bestI;
            SizeType j = bestJ;
            while (i > 0 && j > 0 && score[i * stride + j] > 0)
            {
                const UInt8 step = direction[i * stride + j];
                if (step == 0)
                {
                    break;
                }
                if (step == 1)
                {
                    reversedA.PushBack(first[i - 1]);
                    reversedB.PushBack(second[j - 1]);
                    --i;
                    --j;
                }
                else if (step == 2)
                {
                    reversedA.PushBack(first[i - 1]);
                    reversedB.PushBack('-');
                    --i;
                }
                else
                {
                    reversedA.PushBack('-');
                    reversedB.PushBack(second[j - 1]);
                    --j;
                }
            }
            result.AlignedA = Reverse(reversedA);
            result.AlignedB = Reverse(reversedB);
            result.StartA = i;
            result.StartB = j;
            return result;
        }

        /// <summary>Levenshtein 编辑距离（插入 / 删除 / 替换代价均为 1）。</summary>
        /// <param name="first">序列 A。</param>
        /// <param name="second">序列 B。</param>
        /// <returns>编辑距离。</returns>
        [[nodiscard]] static Int32 EditDistance(const StringView& first,
                                                const StringView& second)
        {
            const SizeType m = first.Length();
            const SizeType n = second.Length();
            std::vector<Int32> previous(n + 1, 0);
            std::vector<Int32> current(n + 1, 0);
            for (SizeType j = 0; j <= n; ++j)
            {
                previous[j] = static_cast<Int32>(j);
            }
            for (SizeType i = 1; i <= m; ++i)
            {
                current[0] = static_cast<Int32>(i);
                for (SizeType j = 1; j <= n; ++j)
                {
                    const Int32 substitution = previous[j - 1] +
                                               (first[i - 1] == second[j - 1] ? 0 : 1);
                    const Int32 deletion = previous[j] + 1;
                    const Int32 insertion = current[j - 1] + 1;
                    current[j] = (std::min)(substitution,
                                            (std::min)(deletion, insertion));
                }
                previous.swap(current);
            }
            return previous[n];
        }

        /// <summary>比对一致率（不含空位列）。</summary>
        /// <param name="result">比对结果。</param>
        /// <returns>相同字符占对齐长度的比例；空比对返回 0。</returns>
        [[nodiscard]] static Float64 Identity(const AlignmentResult& result) noexcept
        {
            const SizeType length = result.AlignedA.Length();
            if (length == 0 || length != result.AlignedB.Length())
            {
                return 0.0;
            }
            SizeType same = 0;
            SizeType columns = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                if (result.AlignedA[index] == '-' || result.AlignedB[index] == '-')
                {
                    continue;
                }
                ++columns;
                if (result.AlignedA[index] == result.AlignedB[index])
                {
                    ++same;
                }
            }
            return columns == 0 ? 0.0
                                : static_cast<Float64>(same) / static_cast<Float64>(columns);
        }

    private:
        /// <summary>反转字符串。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>反转结果。</returns>
        [[nodiscard]] static String Reverse(const String& text)
        {
            String result;
            for (SizeType index = text.Length(); index > 0; --index)
            {
                result.PushBack(text[index - 1]);
            }
            return result;
        }
    };
}  // namespace ASL::Bioinformatics
