// ============================================================================
//  ASL/Text/LineDiffFast.h
//  行级差异计算：外部 DP 表的 LCS 回溯与三类编辑操作输出
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码审查、生成文件对比与补丁预览需要按行给出相等/删除/插入序列。
//  本文件在调用方提供的 UInt32 DP 表上计算最长公共子序列，再从右下角
//  回溯并翻转得到操作序列（1=相等，2=删除，3=插入），零内部容器分配，
//  容量不足时返回 false 且不改输出。
// ============================================================================
#ifndef ASL_TEXT_LINEDIFFFAST_H
#define ASL_TEXT_LINEDIFFFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>按行 LCS 差异计算工具。</summary>
    class LineDiffFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineDiffFast() = delete;

        /// <summary>计算 DP 表所需 UInt32 单元数。</summary>
        /// <param name="leftCount">左行数。</param>
        /// <param name="rightCount">右行数。</param>
        /// <returns>(m+1)*(n+1)；溢出时返回 0。</returns>
        [[nodiscard]] static SizeType RequiredCells(SizeType leftCount,
                                                      SizeType rightCount) noexcept
        {
            const SizeType rows = leftCount + 1;
            const SizeType cols = rightCount + 1;
            if (rows == 0 || cols == 0 || rows > static_cast<SizeType>(-1) / cols)
            {
                return 0;
            }
            return rows * cols;
        }

        /// <summary>计算两组行的 LCS 长度。</summary>
        /// <param name="left">左行数组。</param>
        /// <param name="leftCount">左行数。</param>
        /// <param name="right">右行数组。</param>
        /// <param name="rightCount">右行数。</param>
        /// <param name="dp">长度至少 RequiredCells 的 DP 数组。</param>
        /// <param name="dpCapacity">DP 数组容量。</param>
        /// <returns>公共行数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType LcsLength(const StringView* left,
                                                  SizeType leftCount,
                                                  const StringView* right,
                                                  SizeType rightCount,
                                                  UInt32* dp,
                                                  SizeType dpCapacity) noexcept
        {
            const SizeType cells = RequiredCells(leftCount, rightCount);
            if (cells == 0 || dp == nullptr || dpCapacity < cells ||
                (leftCount > 0 && left == nullptr) ||
                (rightCount > 0 && right == nullptr))
            {
                return 0;
            }
            const SizeType cols = rightCount + 1;
            for (SizeType i = 0; i <= leftCount; ++i)
            {
                for (SizeType j = 0; j <= rightCount; ++j)
                {
                    const SizeType at = i * cols + j;
                    if (i == 0 || j == 0) { dp[at] = 0; }
                    else if (left[i - 1] == right[j - 1])
                    {
                        dp[at] = dp[(i - 1) * cols + (j - 1)] + 1u;
                    }
                    else
                    {
                        const UInt32 up = dp[(i - 1) * cols + j];
                        const UInt32 before = dp[i * cols + (j - 1)];
                        dp[at] = up > before ? up : before;
                    }
                }
            }
            return static_cast<SizeType>(dp[leftCount * cols + rightCount]);
        }

        /// <summary>回溯生成行级操作序列。</summary>
        /// <param name="left">左行数组。</param>
        /// <param name="leftCount">左行数。</param>
        /// <param name="right">右行数组。</param>
        /// <param name="rightCount">右行数。</param>
        /// <param name="dp">DP 数组。</param>
        /// <param name="dpCapacity">DP 容量。</param>
        /// <param name="ops">操作数组：1=相等，2=删除左行，3=插入右行。</param>
        /// <param name="opCapacity">至少 leftCount+rightCount。</param>
        /// <param name="opCount">成功时写入操作条数。</param>
        /// <returns>容量足够返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool Diff(const StringView* left, SizeType leftCount,
                                         const StringView* right,
                                         SizeType rightCount, UInt32* dp,
                                         SizeType dpCapacity, UInt8* ops,
                                         SizeType opCapacity,
                                         SizeType& opCount) noexcept
        {
            if (dp == nullptr || ops == nullptr ||
                opCapacity < leftCount + rightCount ||
                LcsLength(left, leftCount, right, rightCount, dp, dpCapacity) == 0 &&
                (leftCount != 0 || rightCount != 0))
            {
                return false;
            }
            const SizeType cells = RequiredCells(leftCount, rightCount);
            if (cells == 0 || dpCapacity < cells) { return false; }
            const SizeType cols = rightCount + 1;
            SizeType i = leftCount;
            SizeType j = rightCount;
            SizeType count = 0;
            while (i > 0 || j > 0)
            {
                if (i > 0 && j > 0 && left[i - 1] == right[j - 1])
                {
                    ops[count++] = 1;
                    --i;
                    --j;
                }
                else if (i > 0 && (j == 0 || dp[(i - 1) * cols + j] >=
                                              dp[i * cols + (j - 1)]))
                {
                    ops[count++] = 2;
                    --i;
                }
                else
                {
                    ops[count++] = 3;
                    --j;
                }
            }
            for (SizeType a = 0, b = count; b > a + 1; ++a)
            {
                --b;
                const UInt8 temp = ops[a];
                ops[a] = ops[b];
                ops[b] = temp;
            }
            opCount = count;
            return true;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_LINEDIFFFAST_H
