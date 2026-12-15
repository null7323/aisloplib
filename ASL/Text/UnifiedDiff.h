#pragma once

// ============================================================================
//  ASL/Text/UnifiedDiff.h
//  UnifiedDiff —— 基于 Myers O(ND) 的行级统一差分（unified diff）
//
//  与同目录 Diff.h 的区别
//  --------------------------------------------------------------------------
//    * `Diff.h` 是共享的 Myers O(ND) 算法底座；本门面把拥有型行暂时转换为
//      StringView，算法返回后立即拷贝成 hunk 字符串，因此结果不依赖输入生命周期。
//    * `Create` 输出带行号和标记的结构化 `DiffHunk`；`ToText` 只负责格式化，
//      `Apply` 校验后事务式应用，原有结果与失败语义保持不变。
//
//  Algorithm
//  --------------------------------------------------------------------------
//    Myers 最短编辑脚本在 O((N+M)*D) 时间中运行、保留 O(D²) trace。相比此前
//    O(M*N) 的 LCS 矩阵，相似文件的代价随实际差异 D 缩小；不相似输入可通过
//    `Diff::Compute` 的最大编辑距离限制放弃，或单独采用线性空间分治算法。
//
//  行号与空侧约定
//  --------------------------------------------------------------------------
//    OldStart / NewStart 是 1 起始行号（hunk 在该文件中的第一行位置）。
//    当某一侧行数为 0（纯插入的旧侧、纯删除的新侧）时，该侧没有"第一行"，
//    按 GNU diff 的惯例取插入点之前已消费的行数（文件开头插入即为 0），
//    从而输出标准的 `-0,0` / `+0,0` 形式。Apply 也按同一约定校验行号。
//
//  Apply 的严格性
//  --------------------------------------------------------------------------
//    * 逐 hunk 校验头部行号与当前位置一致、行数与正文标记数量一致；
//    * ' ' / '-' 行必须与旧序列对应位置的文本逐字相等；
//    * 任意不一致立即返回 false，且完全不写入 result（先在临时列表里
//      构造，全部成功后再一次性赋值）。
//
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "Diff.h"

#include <string>
#include <utility>

namespace ASL::Text
{
    /// <summary>一个统一差分块：带行号、行数与 ' '/ '-' / '+' 标记。</summary>
    /// <remarks>hunk 行字符串拥有其数据，不依赖输入缓冲区生命周期。</remarks>
    struct DiffHunk final
    {
        /// <summary>旧序列起始行号；OldCount 为 0 时是插入点之前的行数。</summary>
        SizeType OldStart = 0;
        /// <summary>旧序列中被覆盖的行数。</summary>
        SizeType OldCount = 0;
        /// <summary>新序列起始行号；NewCount 为 0 时是插入点之前的行数。</summary>
        SizeType NewStart = 0;
        /// <summary>新序列中被覆盖的行数。</summary>
        SizeType NewCount = 0;
        /// <summary>每行带一个 ' '/ '-' / '+' 前缀的拥有型文本。</summary>
        Collections::List<String> Lines;
    };

    /// <summary>
    /// 行级统一差分工具：Myers 编辑脚本 → 合并 hunk → 文本化 → 严格回应用。
    /// </summary>
    /// <remarks>
    /// 无状态工具类；所有入口均为静态函数。构造被禁止。输入的行序列只被
    /// 读取，返回的 <see cref="DiffHunk"/> 持有的是独立拷贝。
    /// </remarks>
    class UnifiedDiff final
    {
    public:
        /// <summary>禁止构造：本类只提供静态算法入口。</summary>
        UnifiedDiff() = delete;

        /// <summary>
        /// 比较两组行，生成统一差分 hunk 列表。
        /// </summary>
        /// <param name="oldLines">旧行序列。</param>
        /// <param name="newLines">新行序列。</param>
        /// <param name="context">每个 hunk 改动前后保留的上下文行数，默认 3。</param>
        /// <returns>
        /// hunk 列表（按行序排列）；两侧完全相同时返回空列表。相邻改动之间
        /// 的相等行数不超过 <c>2 * context</c> 时合并进同一个 hunk。
        /// </returns>
        /// <remarks>
        /// Myers 内核把相同内容作为 context，其余操作作为 Delete 或 Insert。随后 Create 将
        /// 视图片段拷贝到拥有型 hunk 行，结果与输入缓冲生命周期无关。
        /// </remarks>
        [[nodiscard]] static Collections::List<DiffHunk> Create(
            const Collections::List<String>& oldLines,
            const Collections::List<String>& newLines,
            UInt32 context = 3)
        {
            return Implementation::Create(oldLines, newLines, context);
        }

        /// <summary>
        /// 把 hunk 列表格式化为标准 unified diff 文本（仅含 hunk 头与正文）。
        /// </summary>
        /// <param name="hunks">由 <see cref="Create"/> 得到的 hunk 列表。</param>
        /// <returns>
        /// 每个 hunk 以 `@@ -a,b +c,d @@\n` 开头，后跟逐行正文（含首字符
        /// 标记），每行以 '\n' 结尾；<paramref name="hunks"/> 为空时返回空串。
        /// </returns>
        /// <remarks>
        /// 不包含 `---` / `+++` 文件名头：那属于调用方的职责。行号与行数
        /// 直接取自 <see cref="DiffHunk"/> 的四个字段，空侧的 0 行号按
        /// GNU diff 惯例输出。
        /// </remarks>
        [[nodiscard]] static String ToText(const Collections::List<DiffHunk>& hunks)
        {
            return Implementation::ToText(hunks);
        }

        /// <summary>
        /// 把 hunk 严格应用到旧行序列，还原出新的行序列。
        /// </summary>
        /// <param name="oldLines">旧行序列。</param>
        /// <param name="hunks">要应用的 hunk 列表。</param>
        /// <param name="result">
        /// 成功时写入还原后的行序列；失败时保持原样（不写入任何内容）。
        /// </param>
        /// <returns>全部校验通过返回 true，任何不一致返回 false。</returns>
        /// <remarks>
        /// 校验项包括：hunk 头部行号与当前位置一致、头部行数与正文标记
        /// 数量一致、标记本身合法、' ' 与 '-' 行的文本与旧序列对应行逐字
        /// 相等。hunk 之间未被覆盖的旧行原样拷贝。'+' 行作为权威新内容
        /// 直接写入结果，不参与文本校验（详见类级说明）。
        /// </remarks>
        [[nodiscard]] static bool Apply(const Collections::List<String>& oldLines,
                                        const Collections::List<DiffHunk>& hunks,
                                        Collections::List<String>& result)
        {
            return Implementation::Apply(oldLines, hunks, result);
        }

    private:
        /// <summary>算法内部实现；不属于公开 API。</summary>
        struct Implementation final
        {
            /// <summary>一条编辑记录：标记 + 行文本。</summary>
            struct Edit final
            {
                /// <summary>标记：' ' 相等、'-' 删除、'+' 插入。</summary>
                char Mark;
                /// <summary>该行的原始文本（不含换行符）。</summary>
                String Text;
            };

            /// <summary>把无符号整数追加到输出串（避免引入格式化依赖）。</summary>
            /// <param name="output">目标串。</param>
            /// <param name="value">待追加的数值。</param>
            static void AppendNumber(String& output, SizeType value)
            {
                const std::string digits = std::to_string(value);
                output.Append(digits.c_str(), digits.length());
            }

            /// <summary>复用 Myers 算法生成从左到右的拥有型编辑序列。</summary>
            /// <param name="oldLines">旧行序列。</param>
            /// <param name="newLines">新行序列。</param>
            /// <returns>合并后的编辑序列（context / Delete / Insert）。</returns>
            [[nodiscard]] static Collections::List<Edit> BuildEdits(
                const Collections::List<String>& oldLines,
                const Collections::List<String>& newLines)
            {
                Collections::List<StringView> oldViews;
                Collections::List<StringView> newViews;
                oldViews.Reserve(oldLines.Count());
                newViews.Reserve(newLines.Count());
                for (const String& line : oldLines)
                {
                    oldViews.PushBack(static_cast<StringView>(line));
                }
                for (const String& line : newLines)
                {
                    newViews.PushBack(static_cast<StringView>(line));
                }

                const Diff::Result myers = Diff::Compute(oldViews, newViews);
                Collections::List<Edit> edits;
                edits.Reserve(myers.Edits.Count());
                for (const Diff::Edit& source : myers.Edits)
                {
                    Edit edit;
                    edit.Mark = source.Kind == Diff::EditKind::Equal ? ' '
                        : (source.Kind == Diff::EditKind::Delete ? '-' : '+');
                    edit.Text = String(source.Text);
                    edits.PushBack(std::move(edit));
                }
                return edits;
            }

            /// <summary>把一个改动区间连同两侧 context 组装成 DiffHunk。</summary>
            /// <param name="edits">完整编辑序列。</param>
            /// <param name="oldConsumed">处理每条编辑前旧侧已消费的行数（长度 = 编辑数 + 1）。</param>
            /// <param name="newConsumed">处理每条编辑前新侧已消费的行数（长度 = 编辑数 + 1）。</param>
            /// <param name="changeBegin">本 hunk 第一个改动在编辑序列中的下标。</param>
            /// <param name="changeEnd">本 hunk 最后一个改动在编辑序列中的下标（含）。</param>
            /// <param name="context">上下文行数。</param>
            /// <returns>组装好的 hunk。</returns>
            [[nodiscard]] static DiffHunk BuildHunk(
                const Collections::List<Edit>& edits,
                const Collections::List<SizeType>& oldConsumed,
                const Collections::List<SizeType>& newConsumed,
                SizeType changeBegin, SizeType changeEnd, SizeType context)
            {
                const SizeType editCount = edits.Count();
                const SizeType hunkBegin = (changeBegin >= context) ? (changeBegin - context) : 0;
                const SizeType afterChange = changeEnd + 1;
                const SizeType hunkEnd = (context <= editCount - afterChange)
                    ? (afterChange + context) : editCount;

                DiffHunk hunk;
                hunk.OldCount = oldConsumed[hunkEnd] - oldConsumed[hunkBegin];
                hunk.NewCount = newConsumed[hunkEnd] - newConsumed[hunkBegin];

                // 非空侧取 1 起始行号；空侧按 GNU diff 取插入点之前的行数。
                hunk.OldStart = (hunk.OldCount == 0) ? oldConsumed[hunkBegin] : (oldConsumed[hunkBegin] + 1);
                hunk.NewStart = (hunk.NewCount == 0) ? newConsumed[hunkBegin] : (newConsumed[hunkBegin] + 1);

                for (SizeType k = hunkBegin; k < hunkEnd; ++k)
                {
                    String line;
                    line.Append(edits[k].Mark);
                    line.Append(edits[k].Text);
                    hunk.Lines.PushBack(line);
                }
                return hunk;
            }

            /// <summary>实现 <see cref="UnifiedDiff::Create"/>。</summary>
            /// <param name="oldLines">旧行序列。</param>
            /// <param name="newLines">新行序列。</param>
            /// <param name="context">上下文行数。</param>
            /// <returns>hunk 列表。</returns>
            [[nodiscard]] static Collections::List<DiffHunk> Create(
                const Collections::List<String>& oldLines,
                const Collections::List<String>& newLines,
                UInt32 context)
            {
                const Collections::List<Edit> edits = BuildEdits(oldLines, newLines);
                const SizeType editCount = edits.Count();
                const SizeType contextLines = static_cast<SizeType>(context);

                Collections::List<DiffHunk> hunks;

                // 前缀和：第 k 项 = 处理完前 k 条编辑后两侧各自消费的行数。
                Collections::List<SizeType> oldConsumed;
                Collections::List<SizeType> newConsumed;
                oldConsumed.PushBack(0);
                newConsumed.PushBack(0);
                for (SizeType k = 0; k < editCount; ++k)
                {
                    const char mark = edits[k].Mark;
                    oldConsumed.PushBack(oldConsumed[k] + ((mark == '+') ? 0u : 1u));
                    newConsumed.PushBack(newConsumed[k] + ((mark == '-') ? 0u : 1u));
                }

                // 所有非 context 编辑的下标。
                Collections::List<SizeType> changes;
                for (SizeType k = 0; k < editCount; ++k)
                {
                    if (edits[k].Mark != ' ')
                    {
                        changes.PushBack(k);
                    }
                }
                if (changes.Count() == 0)
                {
                    return hunks;
                }

                SizeType groupBegin = changes[0];
                SizeType groupEnd = changes[0];
                const SizeType changeCount = changes.Count();
                for (SizeType index = 1; index < changeCount; ++index)
                {
                    const SizeType nextChange = changes[index];
                    const SizeType equalGap = nextChange - groupEnd - 1;
                    if (equalGap <= contextLines * 2)
                    {
                        groupEnd = nextChange;
                        continue;
                    }

                    hunks.PushBack(BuildHunk(edits, oldConsumed, newConsumed,
                                             groupBegin, groupEnd, contextLines));
                    groupBegin = nextChange;
                    groupEnd = nextChange;
                }
                hunks.PushBack(BuildHunk(edits, oldConsumed, newConsumed,
                                         groupBegin, groupEnd, contextLines));
                return hunks;
            }

            /// <summary>实现 <see cref="UnifiedDiff::ToText"/>。</summary>
            /// <param name="hunks">hunk 列表。</param>
            /// <returns>unified diff 文本。</returns>
            [[nodiscard]] static String ToText(const Collections::List<DiffHunk>& hunks)
            {
                String output;
                const SizeType hunkCount = hunks.Count();
                for (SizeType h = 0; h < hunkCount; ++h)
                {
                    const DiffHunk& hunk = hunks[h];
                    output.Append("@@ -");
                    AppendNumber(output, hunk.OldStart);
                    output.Append(',');
                    AppendNumber(output, hunk.OldCount);
                    output.Append(" +");
                    AppendNumber(output, hunk.NewStart);
                    output.Append(',');
                    AppendNumber(output, hunk.NewCount);
                    output.Append(" @@\n");

                    const SizeType lineCount = hunk.Lines.Count();
                    for (SizeType k = 0; k < lineCount; ++k)
                    {
                        output.Append(hunk.Lines[k]);
                        output.Append('\n');
                    }
                }
                return output;
            }

            /// <summary>实现 <see cref="UnifiedDiff::Apply"/>。</summary>
            /// <param name="oldLines">旧行序列。</param>
            /// <param name="hunks">hunk 列表。</param>
            /// <param name="result">成功时写入还原结果。</param>
            /// <returns>全部校验通过返回 true，否则 false。</returns>
            [[nodiscard]] static bool Apply(const Collections::List<String>& oldLines,
                                            const Collections::List<DiffHunk>& hunks,
                                            Collections::List<String>& result)
            {
                Collections::List<String> output;
                SizeType oldPos = 0;
                SizeType newPos = 0;

                const SizeType hunkCount = hunks.Count();
                for (SizeType h = 0; h < hunkCount; ++h)
                {
                    const DiffHunk& hunk = hunks[h];

                    // 结构校验：标记合法，且头部行数与正文标记数量一致。
                    SizeType oldSideLines = 0;
                    SizeType newSideLines = 0;
                    const SizeType lineCount = hunk.Lines.Count();
                    for (SizeType k = 0; k < lineCount; ++k)
                    {
                        const String& line = hunk.Lines[k];
                        if (line.Length() == 0)
                        {
                            return false;
                        }
                        const char mark = line[0];
                        if (mark == ' ' || mark == '-')
                        {
                            ++oldSideLines;
                        }
                        if (mark == ' ' || mark == '+')
                        {
                            // context 行同时属于新旧两侧。
                            ++newSideLines;
                        }
                        if (mark != ' ' && mark != '-' && mark != '+')
                        {
                            return false;
                        }
                    }
                    if (oldSideLines != hunk.OldCount || newSideLines != hunk.NewCount)
                    {
                        return false;
                    }

                    // 由旧侧头部行号推出本 hunk 在旧序列中的 0 起始位置。
                    SizeType hunkStart = 0;
                    if (hunk.OldCount == 0)
                    {
                        hunkStart = hunk.OldStart;
                    }
                    else
                    {
                        if (hunk.OldStart == 0)
                        {
                            return false;
                        }
                        hunkStart = hunk.OldStart - 1;
                    }
                    if (hunkStart < oldPos || hunkStart > oldLines.Count())
                    {
                        return false;
                    }

                    // 两个 hunk 之间未被覆盖的旧行原样拷贝。
                    while (oldPos < hunkStart)
                    {
                        output.PushBack(oldLines[oldPos]);
                        ++oldPos;
                        ++newPos;
                    }

                    // 新侧行号必须与"当前已产出的新行数"一致（间隔行已计入）。
                    const SizeType expectedNewStart = (hunk.NewCount == 0) ? newPos : (newPos + 1);
                    if (hunk.NewStart != expectedNewStart)
                    {
                        return false;
                    }

                    // 逐行应用：' ' 保留，'-' 跳过，'+' 插入；' ' / '-' 逐字校验。
                    for (SizeType k = 0; k < lineCount; ++k)
                    {
                        const String& line = hunk.Lines[k];
                        const char mark = line[0];
                        const String text = line.SubString(1);
                        if (mark == ' ' || mark == '-')
                        {
                            if (oldPos >= oldLines.Count())
                            {
                                return false;
                            }
                            if (!(oldLines[oldPos] == text))
                            {
                                return false;
                            }
                            if (mark == ' ')
                            {
                                output.PushBack(text);
                                ++newPos;
                            }
                            ++oldPos;
                        }
                        else  // '+'
                        {
                            output.PushBack(text);
                            ++newPos;
                        }
                    }
                }

                // 末尾未被任何 hunk 覆盖的旧行。
                while (oldPos < oldLines.Count())
                {
                    output.PushBack(oldLines[oldPos]);
                    ++oldPos;
                    ++newPos;
                }

                // 全部成功后才写入，保证失败时 result 完全不被改动。
                result = output;
                return true;
            }
        };
    };
}  // namespace ASL::Text
