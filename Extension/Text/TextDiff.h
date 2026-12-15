#pragma once

// ============================================================================
//  Extension/TextDiff.h
//  TextDiff —— 行级差异（LCS）与 unified diff 输出
//
//  实现
//  --------------------------------------------------------------------------
//    * 按行拆分（LF / CRLF 都支持；末尾无换行的行也算一行）。
//    * 用最长公共子序列 DP 生成 Equal / Added / Removed 序列，稳定且直观；
//      空间 O(m*n)，适合配置文件、脚本这类中小文本，不适合 MB 级大文件
//      （那种场景应换 Myers 线性空间算法）。
//    * ToUnifiedDiff 生成带 `@@ -a,b +c,d @@` 的补丁文本，context 可配；
//      无差异时返回空串。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Runtime/Convert.h"
#include "../../ASL/String.h"

#include <vector>

namespace ASL::Text
{
    /// <summary>差异行的类型。</summary>
    enum class DiffChangeType : UInt8
    {
        /// <summary>两边都有的行。</summary>
        Equal = 0,
        /// <summary>只在左边（旧文本）出现的行。</summary>
        Removed = 1,
        /// <summary>只在右边（新文本）出现的行。</summary>
        Added = 2
    };

    /// <summary>一条差异记录。</summary>
    struct DiffLine
    {
        /// <summary>变化类型。</summary>
        DiffChangeType Type = DiffChangeType::Equal;
        /// <summary>行内容（不含换行符）。</summary>
        String Text;
        /// <summary>旧文本中的 1 基行号；Added 行为 0。</summary>
        SizeType OldLineNumber = 0;
        /// <summary>新文本中的 1 基行号；Removed 行为 0。</summary>
        SizeType NewLineNumber = 0;
    };

    /// <summary>行级差异计算与 unified diff 渲染。</summary>
    class TextDiff final
    {
    private:
        /// <summary>把文本拆成行（去掉 CR 与换行符）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>行列表。</returns>
        [[nodiscard]] static Collections::List<String> SplitLines(StringView text)
        {
            Collections::List<String> lines;
            SizeType start = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] != '\n')
                {
                    continue;
                }
                SizeType end = i;
                if (end > start && text[end - 1] == '\r')
                {
                    --end;
                }
                lines.Add(String(text.Data() + start, end - start));
                start = i + 1;
            }
            if (start < text.Length())
            {
                lines.Add(String(text.Data() + start, text.Length() - start));
            }
            return lines;
        }

        /// <summary>把数字追加到字符串。</summary>
        /// <param name="target">输出文本。</param>
        /// <param name="value">数字。</param>
        static void AppendNumber(String& target, SizeType value)
        {
            target.Append(Runtime::Convert::ToString(static_cast<UInt64>(value)));
        }

    public:
        /// <summary>计算两份文本的逐行差异。</summary>
        /// <param name="left">旧文本。</param>
        /// <param name="right">新文本。</param>
        /// <returns>按出现顺序排列的差异序列。</returns>
        [[nodiscard]] static Collections::List<DiffLine> Compare(StringView left, StringView right)
        {
            Collections::List<String> leftLines = SplitLines(left);
            Collections::List<String> rightLines = SplitLines(right);
            const SizeType leftCount = leftLines.Count();
            const SizeType rightCount = rightLines.Count();

            // dp[i][j] = left 前 i 行与 right 前 j 行的 LCS 长度
            std::vector<SizeType> table((leftCount + 1) * (rightCount + 1), 0);
            auto at = [rightCount](std::vector<SizeType>& data, SizeType i, SizeType j) -> SizeType&
            {
                return data[i * (rightCount + 1) + j];
            };
            for (SizeType i = 1; i <= leftCount; ++i)
            {
                for (SizeType j = 1; j <= rightCount; ++j)
                {
                    if (leftLines[i - 1] == rightLines[j - 1])
                    {
                        at(table, i, j) = at(table, i - 1, j - 1) + 1;
                    }
                    else
                    {
                        const SizeType remove = at(table, i - 1, j);
                        const SizeType add = at(table, i, j - 1);
                        at(table, i, j) = remove > add ? remove : add;
                    }
                }
            }

            // 逆序回溯，最后倒过来输出
            std::vector<DiffLine> reversed;
            SizeType i = leftCount;
            SizeType j = rightCount;
            while (i > 0 || j > 0)
            {
                DiffLine change;
                if (i > 0 && j > 0 && leftLines[i - 1] == rightLines[j - 1])
                {
                    change.Type = DiffChangeType::Equal;
                    change.Text = leftLines[i - 1];
                    change.OldLineNumber = i;
                    change.NewLineNumber = j;
                    --i;
                    --j;
                }
                // 相等时优先走 Added 分支：逆序回溯再倒过来之后，
                // 同一处的 Removed 会排在 Added 前面，符合 unified diff 惯例
                else if (i > 0 && (j == 0 || at(table, i - 1, j) > at(table, i, j - 1)))
                {
                    change.Type = DiffChangeType::Removed;
                    change.Text = leftLines[i - 1];
                    change.OldLineNumber = i;
                    --i;
                }
                else
                {
                    change.Type = DiffChangeType::Added;
                    change.Text = rightLines[j - 1];
                    change.NewLineNumber = j;
                    --j;
                }
                reversed.push_back(change);
            }

            Collections::List<DiffLine> result;
            for (SizeType k = reversed.size(); k > 0; --k)
            {
                result.Add(reversed[k - 1]);
            }
            return result;
        }

        /// <summary>渲染 unified diff（无差异时返回空串）。</summary>
        /// <param name="left">旧文本。</param>
        /// <param name="right">新文本。</param>
        /// <param name="context">每个 hunk 前后保留的上下文行数。</param>
        /// <param name="leftName">旧文件名。</param>
        /// <param name="rightName">新文件名。</param>
        /// <returns>补丁文本。</returns>
        [[nodiscard]] static String ToUnifiedDiff(StringView left, StringView right,
                                                  SizeType context = 3,
                                                  StringView leftName = StringView("a"),
                                                  StringView rightName = StringView("b"))
        {
            Collections::List<DiffLine> changes = Compare(left, right);
            const SizeType count = changes.Count();
            bool hasChange = false;
            for (SizeType k = 0; k < count; ++k)
            {
                if (changes[k].Type != DiffChangeType::Equal)
                {
                    hasChange = true;
                    break;
                }
            }
            if (!hasChange)
            {
                return String();
            }

            // 标记每个变化行（含上下文）属于哪个 hunk：先算布尔数组
            std::vector<UInt8> included(count, 0);
            for (SizeType k = 0; k < count; ++k)
            {
                if (changes[k].Type == DiffChangeType::Equal)
                {
                    continue;
                }
                const SizeType from = k > context ? k - context : 0;
                const SizeType to = (k + context < count) ? k + context : count - 1;
                for (SizeType t = from; t <= to; ++t)
                {
                    included[t] = 1;
                }
            }

            // 逐行累计旧 / 新行号，用于生成 hunk 头
            std::vector<SizeType> oldAt(count + 1, 0);
            std::vector<SizeType> newAt(count + 1, 0);
            SizeType oldLine = 1;
            SizeType newLine = 1;
            for (SizeType k = 0; k < count; ++k)
            {
                oldAt[k] = oldLine;
                newAt[k] = newLine;
                if (changes[k].Type != DiffChangeType::Added) { ++oldLine; }
                if (changes[k].Type != DiffChangeType::Removed) { ++newLine; }
            }
            oldAt[count] = oldLine;
            newAt[count] = newLine;

            String output;
            output.Append(String("--- "));
            output.Append(String(leftName.Data(), leftName.Length()));
            output.PushBack('\n');
            output.Append(String("+++ "));
            output.Append(String(rightName.Data(), rightName.Length()));
            output.PushBack('\n');

            SizeType k = 0;
            while (k < count)
            {
                if (included[k] == 0)
                {
                    ++k;
                    continue;
                }
                SizeType hunkStart = k;
                SizeType hunkEnd = k;
                while (hunkEnd + 1 < count && included[hunkEnd + 1] != 0)
                {
                    ++hunkEnd;
                }
                SizeType oldCount = 0;
                SizeType newCount = 0;
                for (SizeType t = hunkStart; t <= hunkEnd; ++t)
                {
                    if (changes[t].Type != DiffChangeType::Added) { ++oldCount; }
                    if (changes[t].Type != DiffChangeType::Removed) { ++newCount; }
                }
                // 纯插入 / 纯删除的 hunk，其起始行号表示「插入点之前的行号」，
                // 需要比累计的下一行号少 1（否则标准解析器会定位到下一行之后）
                SizeType oldStartValue = oldAt[hunkStart];
                SizeType newStartValue = newAt[hunkStart];
                if (oldCount == 0 && oldStartValue > 0) { --oldStartValue; }
                if (newCount == 0 && newStartValue > 0) { --newStartValue; }
                output.Append(String("@@ -"));
                AppendNumber(output, oldStartValue);
                output.PushBack(',');
                AppendNumber(output, oldCount);
                output.Append(String(" +"));
                AppendNumber(output, newStartValue);
                output.PushBack(',');
                AppendNumber(output, newCount);
                output.Append(String(" @@\n"));
                for (SizeType t = hunkStart; t <= hunkEnd; ++t)
                {
                    const DiffLine& line = changes[t];
                    output.PushBack(line.Type == DiffChangeType::Equal ? ' ' :
                                    line.Type == DiffChangeType::Removed ? '-' : '+');
                    output.Append(line.Text);
                    output.PushBack('\n');
                }
                k = hunkEnd + 1;
            }
            return output;
        }
    };
}
