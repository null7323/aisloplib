#pragma once

// ============================================================================
//  Extension/UnifiedPatch.h
//  解析并应用 unified diff（与 TextDiff::ToUnifiedDiff 闭环）
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    TextDiff 只负责生成 `--- / +++ / @@` 格式的补丁；实际工具经常需要反向
//    操作：把补丁打回文本。手写补丁应用最容易错在：把 1 基行号当成 0 基、
//    在 `-0,0` 这种「纯插入」hunk 上偏移一行、多个 hunk 顺序应用后忘记更新
//    游标，以及上下文不匹配时静默产出错位结果。
//
//  规则
//  --------------------------------------------------------------------------
//    * 支持 `---` / `+++` 文件头与多个 `@@ -a,b +c,d @@` hunk；
//    * 行前缀只接受空格（上下文）、`-`（删除）、`+`（新增）；
//    * OldCount 为 0 时 a 表示「在第 a 行之后插入」（a=0 即文件开头），
//      否则定位索引为 a-1；
//    * 默认严格定位；searchRadius 大于 0 时在该半径内寻找最近的匹配位置，
//      便于补丁在目标文件轻微漂移后仍能应用；
//    * 应用结果保持原文本的末尾换行状态：原文以 LF 结尾则结果也以 LF 结尾；
//      unified diff 不携带末尾空行信息，末尾连续空行可能无法完全还原；
//    * 任一 hunk 定位失败则整体失败，不返回半应用结果。
//
//  命名空间按功能命名为 ASL::Text，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <string>
#include <vector>

namespace ASL::Text
{
    /// <summary>一个 hunk 中的行。</summary>
    struct PatchHunkLine
    {
        /// <summary>' ' / '-' / '+'。</summary>
        char Prefix = ' ';
        /// <summary>行内容（不含前缀与换行）。</summary>
        String Text;
    };

    /// <summary>一个补丁块。</summary>
    struct PatchHunk
    {
        /// <summary>旧文件起始行（1 基；OldCount 为 0 时表示插入点行号）。</summary>
        SizeType OldStart = 0;
        /// <summary>旧文件行数。</summary>
        SizeType OldCount = 0;
        /// <summary>新文件起始行。</summary>
        SizeType NewStart = 0;
        /// <summary>新文件行数。</summary>
        SizeType NewCount = 0;
        /// <summary>块内行。</summary>
        Collections::List<PatchHunkLine> Lines;
    };

    /// <summary>补丁应用结果。</summary>
    struct PatchApplyResult
    {
        /// <summary>是否全部应用成功。</summary>
        bool Success = false;
        /// <summary>成功时的完整文本（失败时为空）。</summary>
        String Output;
        /// <summary>成功应用的 hunk 数。</summary>
        SizeType AppliedHunks = 0;
        /// <summary>失败原因。</summary>
        String Error;
    };

    /// <summary>unified diff 解析与应用。</summary>
    class UnifiedPatch final
    {
    private:
        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>按 LF 切分（去 CR，末尾换行不产生空行）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>行列表。</returns>
        [[nodiscard]] static std::vector<std::string> SplitLines(
            const std::string& text)
        {
            std::vector<std::string> lines;
            std::string current;
            for (const char c : text)
            {
                if (c == '\n')
                {
                    if (!current.empty() && current.back() == '\r') { current.pop_back(); }
                    lines.push_back(current);
                    current.clear();
                }
                else { current += c; }
            }
            if (!current.empty())
            {
                if (current.back() == '\r') { current.pop_back(); }
                lines.push_back(current);
            }
            return lines;
        }

        /// <summary>以 LF 连接。</summary>
        /// <param name="lines">行。</param>
        /// <returns>文本。</returns>
        [[nodiscard]] static std::string JoinLines(
            const std::vector<std::string>& lines)
        {
            std::string result;
            for (std::size_t i = 0; i < lines.size(); ++i)
            {
                if (i != 0) { result += '\n'; }
                result += lines[i];
            }
            return result;
        }

        /// <summary>是否以某前缀开头。</summary>
        /// <param name="text">文本。</param>
        /// <param name="prefix">前缀。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] static bool StartsWith(const std::string& text,
                                             const char* prefix)
        {
            const std::string value(prefix);
            return text.size() >= value.size() &&
                   text.compare(0, value.size(), value) == 0;
        }

        /// <summary>解析 hunk 头 "@@ -a,b +c,d @@"（也接受省略 count 的形式）。</summary>
        /// <param name="line">头行。</param>
        /// <param name="hunk">输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool ParseHeader(const std::string& line,
                                              PatchHunk& hunk)
        {
            if (line.compare(0, 4, "@@ -") != 0) { return false; }
            std::string::size_type position = 4;
            auto readNumber = [&position, &line](SizeType& value) -> bool
            {
                const std::string::size_type start = position;
                while (position < line.size() && line[position] >= '0' &&
                       line[position] <= '9') { ++position; }
                if (position == start) { return false; }
                value = static_cast<SizeType>(
                    std::stoull(line.substr(start, position - start)));
                return true;
            };
            SizeType oldStart = 0;
            SizeType oldCount = 1;
            SizeType newStart = 0;
            SizeType newCount = 1;
            if (!readNumber(oldStart)) { return false; }
            if (position < line.size() && line[position] == ',')
            {
                ++position;
                if (!readNumber(oldCount)) { return false; }
            }
            if (line.compare(position, 2, " +") != 0) { return false; }
            position += 2;
            if (!readNumber(newStart)) { return false; }
            if (position < line.size() && line[position] == ',')
            {
                ++position;
                if (!readNumber(newCount)) { return false; }
            }
            if (line.compare(position, 3, " @@") != 0) { return false; }
            hunk.OldStart = oldStart;
            hunk.OldCount = oldCount;
            hunk.NewStart = newStart;
            hunk.NewCount = newCount;
            return true;
        }

        /// <summary>收集 hunk 的旧行（上下文 + 删除）。</summary>
        /// <param name="hunk">块。</param>
        /// <returns>旧行。</returns>
        [[nodiscard]] static std::vector<std::string> OldLines(const PatchHunk& hunk)
        {
            std::vector<std::string> lines;
            for (SizeType i = 0; i < hunk.Lines.Count(); ++i)
            {
                if (hunk.Lines[i].Prefix != '+')
                {
                    lines.push_back(ToStd(hunk.Lines[i].Text));
                }
            }
            return lines;
        }

        /// <summary>在指定位置是否匹配旧行。</summary>
        /// <param name="document">目标行。</param>
        /// <param name="position">起始下标。</param>
        /// <param name="expected">期望行。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] static bool MatchesAt(const std::vector<std::string>& document,
                                            SizeType position,
                                            const std::vector<std::string>& expected)
        {
            if (position + expected.size() > document.size()) { return false; }
            for (SizeType i = 0; i < expected.size(); ++i)
            {
                if (document[position + i] != expected[i]) { return false; }
            }
            return true;
        }

    public:
        /// <summary>解析补丁为 hunk 列表。</summary>
        /// <param name="patch">补丁文本。</param>
        /// <param name="hunks">成功时写入 hunk 列表（可为空表示无变化）。</param>
        /// <returns>格式合法时 true。</returns>
        [[nodiscard]] static bool TryParse(const String& patch,
                                           Collections::List<PatchHunk>& hunks)
        {
            const std::vector<std::string> lines = SplitLines(ToStd(patch));
            std::vector<PatchHunk> parsed;
            SizeType i = 0;
            while (i < lines.size())
            {
                if (!StartsWith(lines[i], "@@ ")) { ++i; continue; }
                PatchHunk hunk;
                if (!ParseHeader(lines[i], hunk)) { return false; }
                ++i;
                while (i < lines.size() && !StartsWith(lines[i], "@@ "))
                {
                    if (lines[i].empty()) { ++i; continue; }
                    const char prefix = lines[i][0];
                    if (prefix != ' ' && prefix != '-' && prefix != '+') { break; }
                    PatchHunkLine line;
                    line.Prefix = prefix;
                    line.Text = MakeString(lines[i].substr(1));
                    hunk.Lines.Add(line);
                    ++i;
                }
                std::vector<std::string> oldLines = OldLines(hunk);
                if (oldLines.size() != hunk.OldCount) { return false; }
                parsed.push_back(hunk);
            }
            Collections::List<PatchHunk> result;
            for (const PatchHunk& hunk : parsed) { result.Add(hunk); }
            hunks = result;
            return true;
        }

        /// <summary>应用补丁。</summary>
        /// <param name="original">原始文本。</param>
        /// <param name="patch">补丁文本；为空表示无变化。</param>
        /// <param name="searchRadius">定位失败时允许的搜索半径（行）。</param>
        /// <returns>应用结果。</returns>
        [[nodiscard]] static PatchApplyResult Apply(const String& original,
                                                    const String& patch,
                                                    SizeType searchRadius = 0)
        {
            PatchApplyResult result;
            Collections::List<PatchHunk> hunks;
            if (!TryParse(patch, hunks))
            {
                result.Error = String("补丁格式非法");
                return result;
            }
            const std::vector<std::string> document = SplitLines(ToStd(original));
            if (hunks.IsEmpty())
            {
                result.Success = true;
                result.Output = original;
                return result;
            }
            std::vector<std::string> output;
            SizeType cursor = 0;
            for (SizeType index = 0; index < hunks.Count(); ++index)
            {
                const PatchHunk& hunk = hunks[index];
                const std::vector<std::string> expected = OldLines(hunk);
                // OldCount 为 0 时 OldStart 是「插入点行号」，否则是 1 基起始行
                const SizeType desired = hunk.OldCount == 0
                                             ? hunk.OldStart
                                             : (hunk.OldStart > 0 ? hunk.OldStart - 1 : 0);
                if (desired < cursor)
                {
                    result.Error = String("hunk 顺序非法");
                    return result;
                }
                SizeType target = desired;
                if (!MatchesAt(document, target, expected))
                {
                    bool found = false;
                    for (SizeType radius = 1; radius <= searchRadius && !found; ++radius)
                    {
                        if (target >= radius && MatchesAt(document, target - radius, expected))
                        {
                            target -= radius;
                            found = true;
                            break;
                        }
                        if (MatchesAt(document, target + radius, expected))
                        {
                            target += radius;
                            found = true;
                            break;
                        }
                    }
                    if (!found)
                    {
                        result.Error = String("hunk 上下文不匹配（第 ") +
                                       String(std::to_string(index + 1).c_str()) +
                                       String(" 块）");
                        return result;
                    }
                }
                for (SizeType k = cursor; k < target; ++k) { output.push_back(document[k]); }
                for (SizeType i = 0; i < hunk.Lines.Count(); ++i)
                {
                    const PatchHunkLine& line = hunk.Lines[i];
                    if (line.Prefix == '+') { output.push_back(ToStd(line.Text)); }
                    else if (line.Prefix == ' ') { output.push_back(ToStd(line.Text)); }
                }
                cursor = target + expected.size();
                ++result.AppliedHunks;
            }
            for (SizeType k = cursor; k < document.size(); ++k)
            {
                output.push_back(document[k]);
            }
            // 保持原文本的末尾换行状态：以 LF 结尾的输入仍以 LF 结尾，
            // 否则最后一行不追加换行，避免「空行丢失」的往返不对称。
            const bool trailingNewline = !original.IsEmpty() &&
                                         original[original.Length() - 1] == '\n';
            std::string text;
            for (std::size_t i = 0; i < output.size(); ++i)
            {
                text += output[i];
                if (i + 1 < output.size() || trailingNewline) { text += '\n'; }
            }
            result.Success = true;
            result.Output = MakeString(text);
            return result;
        }

        /// <summary>按 LF 切分文本（供调用方对齐行语义）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>行列表。</returns>
        [[nodiscard]] static Collections::List<String> SplitLines(const String& text)
        {
            Collections::List<String> result;
            for (const std::string& line : SplitLines(ToStd(text)))
            {
                result.Add(MakeString(line));
            }
            return result;
        }
    };
}  // namespace ASL::Text
