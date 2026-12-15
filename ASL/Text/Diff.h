#pragma once

// ============================================================================
//  ASL/Text/Diff.h
//  Diff —— 基于 Myers 差分算法的文本差分与统一格式输出
//
//  为什么用 Myers 1986
//  --------------------------------------------------------------------------
//    逐行比较两个文件时，最自然的度量是「最短编辑脚本」（SES）：只允许
//    插入 / 删除整行，不允许替换。Myers 的算法把问题映射到 edit graph 上，
//    以「编辑距离 D」为外层循环、以对角线斜率 k = x - y 为内层循环，在
//    O((N+M)*D) 时间内同时求出最短距离和一条最优路径，且当两段文本很相似
//    （D 远小于 N+M，例如日常改动的源码文件）时远快于 O(N*M) 的动态规划。
//
//    参考：E. W. Myers, "An O(ND) Difference Algorithm and Its Variations",
//          Algorithmica 1(2), 1986, pp. 251-266.
//
//  实现要点与代价
//  --------------------------------------------------------------------------
//    * 核心是 V 数组 + trace 回溯：第 d 轮只保存斜率区间 [-d, d] 上的 x
//      坐标（奇偶各半），因此 trace 总内存为 O(D^2)，而不是 O(D*(N+M))。
//      代价是 D 很大时（两段文本几乎完全不同）内存会按平方增长；这种场景
//      下应当用 maxDistance 设上限，或者改用更适合大 D 的线性空间分治版本。
//    * 时间 O((N+M)*D)，空间 O(D^2)（trace）+ O(N+M)（结果）。
//    * maxDistance 是「提前放弃」阈值：第 D 轮仍找不到终点就返回
//      Distance = maxDistance + 1 且 Edits 为空。调用方通常只想知道
//      「差异是否在一个可接受范围内」（例如增量同步的快速判定），
//      没必要为了一份用不上的编辑脚本付出 O(D^2) 的内存。
//    * 结果是「从左到右」的合并序列：Equal / Delete / Insert 交错排列，
//      把 left 依次应用这些编辑（Equal 保留、Delete 跳过、Insert 追加）
//      得到的序列严格等于 right。
//
//  字节语义
//  --------------------------------------------------------------------------
//    StringView 是 UTF-8 字节视图，本模块只做「视图相等」比较，不理解编码。
//    行切分按 '\n' 字节进行；CRLF 文本的 '\r' 会留在行尾参与比较，需要
//    忽略它时请调用方先做规范化。
//
//  空输入约定
//  --------------------------------------------------------------------------
//    * 两侧都为空：Edits 为空、Distance = 0、CommonLength = 0；
//    * 仅一侧为空：Distance 等于非空侧长度，Edits 全为 Insert 或全为 Delete。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

#include <algorithm>
#include <string>
#include <vector>

namespace ASL::Text
{
    /// <summary>
    /// 文本差分器：Myers 1986 O(ND) 最短编辑脚本 + 统一格式（unified diff）输出。
    /// </summary>
    /// <remarks>
    /// 无状态工具类，禁止构造。所有入口都是静态函数；输入的 <see cref="StringView"/>
    /// 只被引用，不会复制，因此返回的 <see cref="Edit::Text"/> 依赖调用方缓冲区
    /// 的生命周期。
    /// </remarks>
    class Diff final
    {
    public:
        /// <summary>编辑操作种类。</summary>
        /// <remarks>
        /// 只有三种：Myers 的 SES 不允许「替换」，一次替换会被表示成
        /// 相邻的一次 Delete 加一次 Insert。
        /// </remarks>
        enum class EditKind : UInt8
        {
            /// <summary>两侧都有该行（LCS 中的匹配行）。</summary>
            Equal,
            /// <summary>该行只出现在右侧，需要插入。</summary>
            Insert,
            /// <summary>该行只出现在左侧，需要删除。</summary>
            Delete,
        };

        /// <summary>一条编辑记录。文本是输入视图的切片，不拥有内存。</summary>
        struct Edit final
        {
            /// <summary>操作种类。</summary>
            EditKind Kind;
            /// <summary>指向对应输入序列中某一项的视图（不拥有内存）。</summary>
            StringView Text;
        };

        /// <summary>差分结果。</summary>
        struct Result final
        {
            /// <summary>从左到右的合并编辑序列。</summary>
            /// <remarks>
            /// 按顺序应用后，left 会变成 right。提前放弃时（见 <see cref="Compute"/>）
            /// 本列表为空。
            /// </remarks>
            Collections::List<Edit> Edits;
            /// <summary>编辑距离（插入数 + 删除数，即 Myers 的 D）。</summary>
            SizeType Distance = 0;
            /// <summary>最长公共子序列（LCS）长度。</summary>
            /// <remarks>
            /// 与 Distance 满足 <c>Distance = (N - CommonLength) + (M - CommonLength)</c>。
            /// 提前放弃时无法确定，固定为 0。
            /// </remarks>
            SizeType CommonLength = 0;
        };

        /// <summary>禁止构造：本类只提供静态算法入口。</summary>
        Diff() = delete;

        /// <summary>
        /// 对已切分好的行 / 项序列执行 Myers 差分。
        /// </summary>
        /// <param name="left">左侧序列（旧文本的行）。</param>
        /// <param name="right">右侧序列（新文本的行）。</param>
        /// <param name="maxDistance">
        /// 编辑距离上限；0 表示不限制。非 0 且实际距离超过该值时提前返回，
        /// 此时 <c>Distance == maxDistance + 1</c>、<c>Edits</c> 为空。
        /// </param>
        /// <returns>
        /// 差分结果；<c>Edits</c> 为从左到右的合并序列，<c>Distance</c> 为 D，
        /// <c>CommonLength</c> 为 LCS 长度。
        /// </returns>
        /// <remarks>
        /// 时间复杂度 O((N+M)*D)，空间复杂度 O(D^2)（trace 快照）外加结果本身。
        /// 内层循环只保存 [-d, d] 的 V 片段，因此 trace 总共约 (D+1)^2 个
        /// ptrdiff_t，而不是每轮一份完整的 2(N+M)+1 数组。
        /// maxDistance 适合「只关心差异是否过大」的快速判定：它在第
        /// maxDistance 轮结束仍未见终点时立即放弃，避免 D 很大时 trace 的
        /// 平方级内存膨胀。
        /// </remarks>
        [[nodiscard]] static Result Compute(const Collections::List<StringView>& left,
                                            const Collections::List<StringView>& right,
                                            SizeType maxDistance = 0)
        {
            return Implementation::Compute(left, right, maxDistance);
        }

        /// <summary>
        /// 便捷入口：把两段文本按 '\n' 切分后做差分。
        /// </summary>
        /// <param name="left">左侧完整文本。</param>
        /// <param name="right">右侧完整文本。</param>
        /// <returns>差分结果；<c>Edit::Text</c> 指向 <paramref name="left"/> / <paramref name="right"/> 的缓冲区。</returns>
        /// <remarks>
        /// 切分规则：以 '\n' 为分隔符，行内容不含 '\n'；末尾的 '\n' 不会额外
        /// 产生一个空行（"a\nb\n" 是两行），空文本是零行。因此本函数与常见
        /// 文本编辑器的「行」概念一致。CRLF 的 '\r' 属于行内容，不做剥离。
        /// </remarks>
        [[nodiscard]] static Result ComputeLines(StringView left, StringView right)
        {
            const Collections::List<StringView> leftLines = Implementation::SplitLines(left);
            const Collections::List<StringView> rightLines = Implementation::SplitLines(right);
            return Implementation::Compute(leftLines, rightLines, 0);
        }

        /// <summary>
        /// 把差分结果格式化为统一格式（unified diff）。
        /// </summary>
        /// <param name="result">由 <see cref="Compute"/> / <see cref="ComputeLines"/> 得到的结果。</param>
        /// <param name="leftName">左文件名，写入 <c>---</c> 头。</param>
        /// <param name="rightName">右文件名，写入 <c>+++</c> 头。</param>
        /// <param name="contextLines">每个 hunk 在改动前后保留的上下文行数，默认 3。</param>
        /// <returns>以 '\n' 结尾的 diff 文本；无改动时只含两行文件头。</returns>
        /// <remarks>
        /// 输出严格遵循 unified diff 约定：
        /// <code>
        /// --- leftName
        /// +++ rightName
        /// @@ -a,b +c,d @@
        ///  上下文行
        /// -删除行
        /// +插入行
        /// </code>
        /// hunk 头中的 a / c 是 1 起始的行号，b / d 是行数；当某侧行数为 0
        /// （纯插入或纯删除）时，行号取插入点之前已消费的行数，与 GNU diff
        /// 的 <c>-0,0</c> 风格一致。相邻改动之间若只隔不超过
        /// <c>2 * contextLines</c> 行上下文，就合并进同一个 hunk。
        /// </remarks>
        [[nodiscard]] static String FormatUnified(const Result& result,
                                                  StringView leftName, StringView rightName,
                                                  SizeType contextLines = 3)
        {
            return Implementation::FormatUnifiedImpl(result, leftName, rightName, contextLines);
        }

        /// <summary>
        /// 计算简单相似度：LCS 长度 / 两侧较长序列长度。
        /// </summary>
        /// <param name="result">对应的差分结果。</param>
        /// <param name="left">左侧序列（用于取长度）。</param>
        /// <param name="right">右侧序列（用于取长度）。</param>
        /// <returns>两侧都为空时为 1.0；否则为 <c>CommonLength / max(|left|, |right|)</c>，范围 [0,1]。</returns>
        /// <remarks>
        /// 用较长侧作分母而不是较短侧，避免「短串完全包含在长串里」时
        /// 相似度虚高为 1.0。该度量与编辑距离的关系是
        /// <c>Similarity = 1 - Distance / (|left| + |right|)</c> 只在两侧等长时成立，
        /// 一般情况请以本函数的定义为准。提前放弃的结果（CommonLength=0）会得到 0。
        /// </remarks>
        [[nodiscard]] static Float64 Similarity(const Result& result,
                                                const Collections::List<StringView>& left,
                                                const Collections::List<StringView>& right)
        {
            return Implementation::SimilarityImpl(result, left, right);
        }

    private:
        /// <summary>算法内部实现；不属于公开 API。</summary>
        struct Implementation final
        {
            /// <summary>读取第 <paramref name="distance"/> 轮快照中斜率 <paramref name="k"/> 的 x 坐标。</summary>
            /// <param name="snapshot">该轮只含 [-d, d] 的 V 片段。</param>
            /// <param name="distance">轮次 d，用于把 k 平移到数组下标。</param>
            /// <param name="k">斜率 k = x - y，必须落在 [-d, d] 内。</param>
            /// <returns>该斜线上最远到达的 x。</returns>
            [[nodiscard]] static std::ptrdiff_t TraceX(const std::vector<std::ptrdiff_t>& snapshot,
                                                       std::ptrdiff_t distance,
                                                       std::ptrdiff_t k) noexcept
            {
                return snapshot[static_cast<SizeType>(k + distance)];
            }

            /// <summary>按 '\n' 切分文本，保留空行但丢弃末尾分隔符产生的伪空行。</summary>
            /// <param name="text">待切分文本。</param>
            /// <returns>行视图列表；视图指向 <paramref name="text"/> 的缓冲区。</returns>
            [[nodiscard]] static Collections::List<StringView> SplitLines(StringView text)
            {
                Collections::List<StringView> lines;
                const SizeType length = text.Length();
                SizeType start = 0;
                while (start < length)
                {
                    SizeType end = start;
                    while (end < length && text[end] != '\n')
                    {
                        ++end;
                    }
                    lines.PushBack(text.SubView(start, end - start));
                    if (end >= length)
                    {
                        break;
                    }
                    start = end + 1;
                }
                return lines;
            }

            /// <summary>把无符号整数追加到输出串（避免引入格式化依赖）。</summary>
            /// <param name="output">目标串。</param>
            /// <param name="value">待追加的数值。</param>
            static void AppendNumber(String& output, SizeType value)
            {
                const std::string digits = std::to_string(value);
                output.Append(digits.c_str(), digits.length());
            }

            /// <summary>执行 Myers O(ND) 差分并回溯出编辑序列。</summary>
            /// <param name="left">左侧序列。</param>
            /// <param name="right">右侧序列。</param>
            /// <param name="maxDistance">距离上限；0 表示不限。</param>
            /// <returns>差分结果。</returns>
            [[nodiscard]] static Result Compute(const Collections::List<StringView>& left,
                                                const Collections::List<StringView>& right,
                                                SizeType maxDistance)
            {
                Result result;

                const std::ptrdiff_t leftCount = static_cast<std::ptrdiff_t>(left.Count());
                const std::ptrdiff_t rightCount = static_cast<std::ptrdiff_t>(right.Count());

                // 任何编辑脚本的长度都不可能小于两侧长度之差；先做一次
                // 常数时间下界检查，避免 maxDistance 很小时还去跑循环。
                const std::ptrdiff_t lengthDifference =
                    (leftCount >= rightCount) ? (leftCount - rightCount) : (rightCount - leftCount);

                std::ptrdiff_t limit = leftCount + rightCount;
                if (maxDistance > 0)
                {
                    const std::ptrdiff_t requested = static_cast<std::ptrdiff_t>(maxDistance);
                    if (requested < limit)
                    {
                        limit = requested;
                    }
                    if (limit < lengthDifference)
                    {
                        result.Distance = maxDistance + 1;
                        return result;
                    }
                }

                // trace[d] 保存第 d 轮结束时 V 在 k = -d, -d+2, ..., d 上的值，
                // 下标为 k + d。只存这段奇偶切片，总元素数约为 (D+1)^2。
                std::vector<std::vector<std::ptrdiff_t>> trace;
                trace.reserve(static_cast<SizeType>(limit) + 1);

                std::ptrdiff_t finalDistance = 0;
                bool found = false;

                for (std::ptrdiff_t d = 0; d <= limit && !found; ++d)
                {
                    std::vector<std::ptrdiff_t> current(static_cast<SizeType>(2 * d + 1), 0);

                    for (std::ptrdiff_t k = -d; k <= d; k += 2)
                    {
                        std::ptrdiff_t x = 0;

                        if (d > 0)
                        {
                            const std::vector<std::ptrdiff_t>& previous =
                                trace[static_cast<SizeType>(d - 1)];
                            const std::ptrdiff_t previousDistance = d - 1;
                            const std::ptrdiff_t downX = TraceX(previous, previousDistance, k + 1);

                            if (k == -d)
                            {
                                // 只能从上方（k+1）走一步「插入」下来。
                                x = downX;
                            }
                            else if (k != d &&
                                     TraceX(previous, previousDistance, k - 1) < downX)
                            {
                                // 左侧 x 更小，说明下方（k+1）这条路径更远。
                                x = downX;
                            }
                            else
                            {
                                // 从下方（k-1）走一步「删除」过来。
                                x = TraceX(previous, previousDistance, k - 1) + 1;
                            }
                        }

                        std::ptrdiff_t y = x - k;

                        // 沿对角线尽可能远地滑行（匹配行免费）。
                        while (x < leftCount && y < rightCount &&
                               left[static_cast<SizeType>(x)] == right[static_cast<SizeType>(y)])
                        {
                            ++x;
                            ++y;
                        }

                        current[static_cast<SizeType>(k + d)] = x;

                        if (x >= leftCount && y >= rightCount)
                        {
                            found = true;
                            finalDistance = d;
                            break;
                        }
                    }

                    trace.push_back(std::move(current));
                }

                if (!found)
                {
                    // maxDistance > 0 时才会到这里（0 表示上限为 N+M，必然可达）。
                    result.Distance = maxDistance + 1;
                    return result;
                }

                // ---------- 回溯 ----------
                // 从终点 (N, M) 反推每一轮的「前驱斜线」，把中间的匹配段记为
                // Equal，把跨轮的那一步记为 Insert 或 Delete。反向收集后翻转。
                std::vector<Edit> reversed;
                reversed.reserve(static_cast<SizeType>(leftCount + rightCount));

                SizeType commonLength = 0;
                std::ptrdiff_t x = leftCount;
                std::ptrdiff_t y = rightCount;

                for (std::ptrdiff_t d = finalDistance; d > 0; --d)
                {
                    const std::vector<std::ptrdiff_t>& previous =
                        trace[static_cast<SizeType>(d - 1)];
                    const std::ptrdiff_t previousDistance = d - 1;
                    const std::ptrdiff_t k = x - y;

                    std::ptrdiff_t previousK = 0;
                    if (k == -d)
                    {
                        previousK = k + 1;
                    }
                    else if (k != d &&
                             TraceX(previous, previousDistance, k - 1) <
                                 TraceX(previous, previousDistance, k + 1))
                    {
                        previousK = k + 1;
                    }
                    else
                    {
                        previousK = k - 1;
                    }

                    const std::ptrdiff_t previousX = TraceX(previous, previousDistance, previousK);
                    const std::ptrdiff_t previousY = previousX - previousK;

                    // 先吃掉这段对角线（对应若干匹配行）。
                    while (x > previousX && y > previousY)
                    {
                        reversed.push_back(Edit{EditKind::Equal, left[static_cast<SizeType>(x - 1)]});
                        ++commonLength;
                        --x;
                        --y;
                    }

                    // 再还原跨轮的那一步：x 没变是插入，x 减一是删除。
                    if (x == previousX)
                    {
                        reversed.push_back(Edit{EditKind::Insert, right[static_cast<SizeType>(y - 1)]});
                        --y;
                    }
                    else
                    {
                        reversed.push_back(Edit{EditKind::Delete, left[static_cast<SizeType>(x - 1)]});
                        --x;
                    }
                }

                // 第 0 轮之前的公共前缀（此时 x、y 应同时归零）。
                while (x > 0 && y > 0)
                {
                    reversed.push_back(Edit{EditKind::Equal, left[static_cast<SizeType>(x - 1)]});
                    ++commonLength;
                    --x;
                    --y;
                }

                result.Edits.Reserve(reversed.size());
                for (SizeType index = reversed.size(); index > 0; --index)
                {
                    result.Edits.PushBack(reversed[index - 1]);
                }

                result.Distance = static_cast<SizeType>(finalDistance);
                result.CommonLength = commonLength;
                return result;
            }

            /// <summary>追加一个 hunk 的头和正文。</summary>
            /// <param name="output">输出串。</param>
            /// <param name="edits">完整编辑序列。</param>
            /// <param name="leftLines">编辑序列每个位置之前已消费的左侧行数。</param>
            /// <param name="rightLines">编辑序列每个位置之前已消费的右侧行数。</param>
            /// <param name="editCount">编辑序列长度。</param>
            /// <param name="changeBegin">本 hunk 第一个改动的下标。</param>
            /// <param name="changeEnd">本 hunk 最后一个改动的下标（含）。</param>
            /// <param name="contextLines">上下文行数。</param>
            static void AppendHunk(String& output,
                                   const Collections::List<Edit>& edits,
                                   const std::vector<SizeType>& leftLines,
                                   const std::vector<SizeType>& rightLines,
                                   SizeType editCount,
                                   SizeType changeBegin, SizeType changeEnd,
                                   SizeType contextLines)
            {
                const SizeType hunkBegin = (changeBegin >= contextLines) ? (changeBegin - contextLines) : 0;

                const SizeType afterChange = changeEnd + 1;
                const SizeType hunkEnd =
                    (contextLines <= editCount - afterChange) ? (afterChange + contextLines) : editCount;

                const SizeType leftCount = leftLines[hunkEnd] - leftLines[hunkBegin];
                const SizeType rightCount = rightLines[hunkEnd] - rightLines[hunkBegin];

                // 行数非 0 时行号 1 起始；行数为 0 时取插入点之前已消费的行数
                // （GNU diff 的 "-0,0" 约定）。
                SizeType leftStart = leftLines[hunkBegin] + 1;
                if (leftCount == 0)
                {
                    leftStart = leftLines[hunkBegin];
                }
                SizeType rightStart = rightLines[hunkBegin] + 1;
                if (rightCount == 0)
                {
                    rightStart = rightLines[hunkBegin];
                }

                output.Append("@@ -");
                AppendNumber(output, leftStart);
                output.Append(',');
                AppendNumber(output, leftCount);
                output.Append(" +");
                AppendNumber(output, rightStart);
                output.Append(',');
                AppendNumber(output, rightCount);
                output.Append(" @@\n");

                for (SizeType index = hunkBegin; index < hunkEnd; ++index)
                {
                    const Edit& edit = edits[index];
                    switch (edit.Kind)
                    {
                    case EditKind::Equal:
                        output.Append(' ');
                        break;
                    case EditKind::Insert:
                        output.Append('+');
                        break;
                    case EditKind::Delete:
                        output.Append('-');
                        break;
                    }
                    output.Append(edit.Text);
                    output.Append('\n');
                }
            }

            /// <summary>实现 <see cref="Diff::FormatUnified"/>。</summary>
            /// <param name="result">差分结果。</param>
            /// <param name="leftName">左文件名。</param>
            /// <param name="rightName">右文件名。</param>
            /// <param name="contextLines">上下文行数。</param>
            /// <returns>unified diff 文本。</returns>
            [[nodiscard]] static String FormatUnifiedImpl(const Result& result,
                                                          StringView leftName, StringView rightName,
                                                          SizeType contextLines)
            {
                String output;
                output.Append("--- ");
                output.Append(leftName);
                output.Append('\n');
                output.Append("+++ ");
                output.Append(rightName);
                output.Append('\n');

                const Collections::List<Edit>& edits = result.Edits;
                const SizeType editCount = edits.Count();
                if (editCount == 0)
                {
                    return output;
                }

                // 前缀和：leftLines[i] / rightLines[i] 是处理完前 i 条编辑后
                // 两侧各自消费的行数，用来把编辑下标翻译成 1 起始行号。
                std::vector<SizeType> leftLines(editCount + 1, 0);
                std::vector<SizeType> rightLines(editCount + 1, 0);
                for (SizeType index = 0; index < editCount; ++index)
                {
                    const EditKind kind = edits[index].Kind;
                    leftLines[index + 1] = leftLines[index] + (kind != EditKind::Insert ? 1u : 0u);
                    rightLines[index + 1] = rightLines[index] + (kind != EditKind::Delete ? 1u : 0u);
                }

                std::vector<SizeType> changeIndices;
                for (SizeType index = 0; index < editCount; ++index)
                {
                    if (edits[index].Kind != EditKind::Equal)
                    {
                        changeIndices.push_back(index);
                    }
                }
                if (changeIndices.empty())
                {
                    return output;
                }

                // 相邻改动之间只隔不超过 2*contextLines 行时合并为一个 hunk，
                // 否则各自的上下文区不会重叠，分成两个 hunk 更易读。
                SizeType groupBegin = changeIndices[0];
                SizeType groupEnd = changeIndices[0];

                for (SizeType index = 1; index < changeIndices.size(); ++index)
                {
                    const SizeType nextChange = changeIndices[index];
                    const SizeType equalGap = nextChange - groupEnd - 1;
                    if (equalGap <= contextLines * 2)
                    {
                        groupEnd = nextChange;
                        continue;
                    }

                    AppendHunk(output, edits, leftLines, rightLines, editCount,
                               groupBegin, groupEnd, contextLines);
                    groupBegin = nextChange;
                    groupEnd = nextChange;
                }

                AppendHunk(output, edits, leftLines, rightLines, editCount,
                           groupBegin, groupEnd, contextLines);
                return output;
            }

            /// <summary>实现 <see cref="Diff::Similarity"/>。</summary>
            /// <param name="result">差分结果。</param>
            /// <param name="left">左侧序列。</param>
            /// <param name="right">右侧序列。</param>
            /// <returns>相似度，范围 [0,1]。</returns>
            [[nodiscard]] static Float64 SimilarityImpl(const Result& result,
                                                        const Collections::List<StringView>& left,
                                                        const Collections::List<StringView>& right)
            {
                const SizeType leftCount = left.Count();
                const SizeType rightCount = right.Count();
                const SizeType maxLength = (leftCount >= rightCount) ? leftCount : rightCount;

                // 两侧都为空视为完全相似；否则 0/0 无定义。
                if (maxLength == 0)
                {
                    return 1.0;
                }
                return static_cast<Float64>(result.CommonLength) / static_cast<Float64>(maxLength);
            }
        };
    };
}  // namespace ASL::Text
