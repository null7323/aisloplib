#pragma once

// ============================================================================
//  Extension/Diff3.h
//  基于行的三方合并（base / ours / theirs）与冲突块
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    TextDiff.h 只做两方比较与 unified diff；「共同祖先 + 两路修改合成一份」
//    是另一类问题：两处不重叠的修改要自动合并，重叠但结果相同的修改不算冲突，
//    真正冲突才写冲突标记。手写三方合并最容易错在：把相邻修改误判为冲突、
//    插入点相同却顺序错乱、以及冲突标记与原文行混淆。
//
//  算法
//  --------------------------------------------------------------------------
//    * 先分别求 base→ours、base→theirs 的行级 LCS 变更区间；
//    * 两个变更列表中重叠或相接的区间合并为一个块（保守策略，宁可多报冲突
//      也不静默丢改动）；
//    * 块内：只有一方修改取该方；两方修改结果相同取一次；不同则冲突；
//    * 冲突块输出标准标记 <<<<<<< ours / ======= / >>>>>>> theirs；
//    * 未修改的 base 行原样输出。
//
//  限制
//  --------------------------------------------------------------------------
//    * 行级合并，不识别行内改动；统一以 LF 输出，输入中的 CRLF 会被规范化；
//    * LCS 为 O(n*m) DP，单边超过 2000 行时退化为「整文件替换」，避免耗时
//      失控（此时通常会产生一个冲突块，属于保守行为）。
//
//  命名空间按功能命名为 ASL::Text，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <string>
#include <vector>

namespace ASL::Text
{
    /// <summary>合并块类型。</summary>
    enum class MergeChunkKind : UInt8
    {
        /// <summary>未修改的 base 内容。</summary>
        Unchanged,
        /// <summary>只有 ours 修改。</summary>
        OursOnly,
        /// <summary>只有 theirs 修改。</summary>
        TheirsOnly,
        /// <summary>双方都改但结果相同。</summary>
        BothSame,
        /// <summary>双方修改不同，产生冲突。</summary>
        Conflict
    };

    /// <summary>一个合并块。</summary>
    struct MergeChunk
    {
        /// <summary>块类型。</summary>
        MergeChunkKind Kind = MergeChunkKind::Unchanged;
        /// <summary>base 中对应的行。</summary>
        Collections::List<String> BaseLines;
        /// <summary>ours 侧的结果行。</summary>
        Collections::List<String> OursLines;
        /// <summary>theirs 侧的结果行。</summary>
        Collections::List<String> TheirsLines;
    };

    /// <summary>三方合并结果。</summary>
    struct MergeResult
    {
        /// <summary>合并后的文本（冲突时含标记）。</summary>
        String Merged;
        /// <summary>是否产生冲突。</summary>
        bool HasConflicts = false;
        /// <summary>冲突块数量。</summary>
        SizeType ConflictCount = 0;
        /// <summary>全部合并块（按出现顺序）。</summary>
        Collections::List<MergeChunk> Chunks;
    };

    /// <summary>基于行的三方合并。</summary>
    class Diff3 final
    {
    private:
        /// <summary>一个变更区间：base 的 [Start, End) 被 Replacement 替换。</summary>
        struct Change
        {
            /// <summary>起始行（含）。</summary>
            SizeType Start = 0;
            /// <summary>结束行（不含）。</summary>
            SizeType End = 0;
            /// <summary>替换后的行。</summary>
            std::vector<std::string> Replacement;
        };

        /// <summary>超过该行数时退化为整文件替换。</summary>
        static constexpr SizeType MaxDiffLines = 2000;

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

        /// <summary>求 base 到 variant 的变更区间。</summary>
        /// <param name="base">共同祖先行。</param>
        /// <param name="variant">一侧修改后的行。</param>
        /// <returns>按位置排序的变更列表。</returns>
        [[nodiscard]] static std::vector<Change> ComputeChanges(
            const std::vector<std::string>& base,
            const std::vector<std::string>& variant)
        {
            const SizeType n = base.size();
            const SizeType m = variant.size();
            std::vector<Change> changes;
            if (n > MaxDiffLines || m > MaxDiffLines)
            {
                Change whole;
                whole.Start = 0;
                whole.End = n;
                whole.Replacement = variant;
                changes.push_back(whole);
                return changes;
            }
            const SizeType width = m + 1;
            std::vector<UInt32> dp((n + 1) * width, 0U);
            for (SizeType i = n; i > 0; --i)
            {
                for (SizeType j = m; j > 0; --j)
                {
                    const SizeType row = (i - 1) * width + (j - 1);
                    if (base[i - 1] == variant[j - 1])
                    {
                        dp[row] = dp[i * width + j] + 1U;
                    }
                    else
                    {
                        dp[row] = std::max(dp[i * width + (j - 1)], dp[(i - 1) * width + j]);
                    }
                }
            }
            SizeType i = 0;
            SizeType j = 0;
            while (i < n || j < m)
            {
                if (i < n && j < m && base[i] == variant[j])
                {
                    ++i;
                    ++j;
                    continue;
                }
                Change change;
                change.Start = i;
                const SizeType replacementStart = j;
                while (i < n || j < m)
                {
                    if (i < n && j < m && base[i] == variant[j]) { break; }
                    if (j < m && (i >= n || dp[i * width + (j + 1)] >=
                                                 dp[(i + 1) * width + j]))
                    {
                        ++j;
                    }
                    else { ++i; }
                }
                change.End = i;
                change.Replacement.assign(
                    variant.begin() + static_cast<std::ptrdiff_t>(replacementStart),
                    variant.begin() + static_cast<std::ptrdiff_t>(j));
                changes.push_back(change);
            }
            return changes;
        }

        /// <summary>变更是否与块 [start, end) 相交（纯插入按点判断）。</summary>
        /// <param name="change">变更。</param>
        /// <param name="start">块起始。</param>
        /// <param name="end">块结束。</param>
        /// <returns>相交时 true。</returns>
        [[nodiscard]] static bool Overlaps(const Change& change, SizeType start,
                                           SizeType end)
        {
            if (change.Start == change.End)
            {
                return change.Start >= start && change.Start <= end;
            }
            return change.Start < end && change.End > start;
        }

        /// <summary>重建一侧在块 [start, end) 内的行序列。</summary>
        /// <param name="base">base 行。</param>
        /// <param name="changes">该侧变更。</param>
        /// <param name="start">块起始。</param>
        /// <param name="end">块结束。</param>
        /// <returns>该侧片段。</returns>
        [[nodiscard]] static std::vector<std::string> BuildSide(
            const std::vector<std::string>& base, const std::vector<Change>& changes,
            SizeType start, SizeType end)
        {
            std::vector<std::string> result;
            SizeType position = start;
            for (const Change& change : changes)
            {
                if (!Overlaps(change, start, end)) { continue; }
                const SizeType changeStart = std::max(change.Start, start);
                for (SizeType k = position; k < changeStart && k < end; ++k)
                {
                    result.push_back(base[k]);
                }
                result.insert(result.end(), change.Replacement.begin(),
                              change.Replacement.end());
                position = std::min(std::max(change.End, position), end);
            }
            for (SizeType k = position; k < end; ++k) { result.push_back(base[k]); }
            return result;
        }

        /// <summary>该侧在块内是否有变更。</summary>
        /// <param name="changes">该侧变更。</param>
        /// <param name="start">块起始。</param>
        /// <param name="end">块结束。</param>
        /// <returns>有变更时 true。</returns>
        [[nodiscard]] static bool Changed(const std::vector<Change>& changes,
                                          SizeType start, SizeType end)
        {
            for (const Change& change : changes)
            {
                if (Overlaps(change, start, end)) { return true; }
            }
            return false;
        }

        /// <summary>把 std::vector 行转成 List。</summary>
        /// <param name="lines">行。</param>
        /// <returns>列表。</returns>
        [[nodiscard]] static Collections::List<String> ToList(
            const std::vector<std::string>& lines)
        {
            Collections::List<String> result;
            for (const std::string& line : lines) { result.Add(MakeString(line)); }
            return result;
        }

        /// <summary>追加若干行到输出。</summary>
        /// <param name="output">输出。</param>
        /// <param name="lines">行。</param>
        static void Append(std::vector<std::string>& output,
                           const std::vector<std::string>& lines)
        {
            output.insert(output.end(), lines.begin(), lines.end());
        }

    public:
        /// <summary>按 LF 切分文本（去除行尾 CR，末尾换行不产生空行）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>行列表。</returns>
        [[nodiscard]] static Collections::List<String> SplitLines(const String& text)
        {
            const std::string source = ToStd(text);
            Collections::List<String> result;
            std::string current;
            for (const char c : source)
            {
                if (c == '\n')
                {
                    if (!current.empty() && current.back() == '\r') { current.pop_back(); }
                    result.Add(MakeString(current));
                    current.clear();
                }
                else { current += c; }
            }
            if (!current.empty())
            {
                if (current.back() == '\r') { current.pop_back(); }
                result.Add(MakeString(current));
            }
            return result;
        }

        /// <summary>用 LF 连接行。</summary>
        /// <param name="lines">行。</param>
        /// <returns>文本。</returns>
        [[nodiscard]] static String JoinLines(const Collections::List<String>& lines)
        {
            std::string result;
            for (SizeType i = 0; i < lines.Count(); ++i)
            {
                if (i != 0) { result += '\n'; }
                result += ToStd(lines[i]);
            }
            return MakeString(result);
        }

        /// <summary>三方合并行序列。</summary>
        /// <param name="base">共同祖先。</param>
        /// <param name="ours">本地修改。</param>
        /// <param name="theirs">对方修改。</param>
        /// <param name="oursLabel">冲突标记中的本地标签。</param>
        /// <param name="theirsLabel">冲突标记中的对方标签。</param>
        /// <returns>合并结果。</returns>
        [[nodiscard]] static MergeResult Merge(const Collections::List<String>& base,
                                               const Collections::List<String>& ours,
                                               const Collections::List<String>& theirs,
                                               const String& oursLabel = String("ours"),
                                               const String& theirsLabel = String("theirs"))
        {
            std::vector<std::string> baseLines;
            std::vector<std::string> oursLines;
            std::vector<std::string> theirsLines;
            for (SizeType i = 0; i < base.Count(); ++i)
            {
                baseLines.push_back(ToStd(base[i]));
            }
            for (SizeType i = 0; i < ours.Count(); ++i)
            {
                oursLines.push_back(ToStd(ours[i]));
            }
            for (SizeType i = 0; i < theirs.Count(); ++i)
            {
                theirsLines.push_back(ToStd(theirs[i]));
            }

            const std::vector<Change> oursChanges = ComputeChanges(baseLines, oursLines);
            const std::vector<Change> theirsChanges = ComputeChanges(baseLines, theirsLines);
            std::vector<Change> all = oursChanges;
            all.insert(all.end(), theirsChanges.begin(), theirsChanges.end());
            std::sort(all.begin(), all.end(), [](const Change& left, const Change& right)
                      { return left.Start < right.Start; });

            const std::string oursTag = ToStd(oursLabel);
            const std::string theirsTag = ToStd(theirsLabel);
            std::vector<std::string> output;
            MergeResult result;
            SizeType position = 0;
            SizeType index = 0;
            while (index < all.size())
            {
                const SizeType start = all[index].Start;
                SizeType end = all[index].End;
                SizeType next = index + 1;
                while (next < all.size())
                {
                    // 只有真正重叠，或两处都在同一点插入时才合并；
                    // 相邻但不重叠的修改必须分开处理，否则会被误判为冲突。
                    const bool bothInsertAtSamePoint =
                        all[index].Start == all[index].End &&
                        all[next].Start == all[next].End &&
                        all[next].Start == all[index].Start;
                    if (!(all[next].Start < end || bothInsertAtSamePoint)) { break; }
                    end = std::max(end, all[next].End);
                    ++next;
                }
                for (SizeType k = position; k < start; ++k)
                {
                    output.push_back(baseLines[k]);
                }
                const std::vector<std::string> oursSide =
                    BuildSide(baseLines, oursChanges, start, end);
                const std::vector<std::string> theirsSide =
                    BuildSide(baseLines, theirsChanges, start, end);
                const bool oursChanged = Changed(oursChanges, start, end);
                const bool theirsChanged = Changed(theirsChanges, start, end);

                MergeChunk chunk;
                chunk.BaseLines = ToList(std::vector<std::string>(
                    baseLines.begin() + static_cast<std::ptrdiff_t>(start),
                    baseLines.begin() + static_cast<std::ptrdiff_t>(end)));
                chunk.OursLines = ToList(oursSide);
                chunk.TheirsLines = ToList(theirsSide);

                if (oursChanged && theirsChanged)
                {
                    if (oursSide == theirsSide)
                    {
                        chunk.Kind = MergeChunkKind::BothSame;
                        Append(output, oursSide);
                    }
                    else
                    {
                        chunk.Kind = MergeChunkKind::Conflict;
                        output.push_back("<<<<<<< " + oursTag);
                        Append(output, oursSide);
                        output.push_back("=======");
                        Append(output, theirsSide);
                        output.push_back(">>>>>>> " + theirsTag);
                        ++result.ConflictCount;
                        result.HasConflicts = true;
                    }
                }
                else if (oursChanged)
                {
                    chunk.Kind = MergeChunkKind::OursOnly;
                    Append(output, oursSide);
                }
                else
                {
                    chunk.Kind = MergeChunkKind::TheirsOnly;
                    Append(output, theirsSide);
                }
                result.Chunks.Add(chunk);
                position = end;
                index = next;
            }
            for (SizeType k = position; k < baseLines.size(); ++k)
            {
                output.push_back(baseLines[k]);
            }
            result.Merged = MakeString([&output]()
            {
                std::string text;
                for (SizeType i = 0; i < output.size(); ++i)
                {
                    if (i != 0) { text += '\n'; }
                    text += output[i];
                }
                return text;
            }());
            return result;
        }

        /// <summary>三方合并文本（按行）。</summary>
        /// <param name="baseText">共同祖先文本。</param>
        /// <param name="oursText">本地文本。</param>
        /// <param name="theirsText">对方文本。</param>
        /// <param name="oursLabel">本地标签。</param>
        /// <param name="theirsLabel">对方标签。</param>
        /// <returns>合并结果。</returns>
        [[nodiscard]] static MergeResult MergeText(const String& baseText,
                                                   const String& oursText,
                                                   const String& theirsText,
                                                   const String& oursLabel = String("ours"),
                                                   const String& theirsLabel = String("theirs"))
        {
            return Merge(SplitLines(baseText), SplitLines(oursText), SplitLines(theirsText),
                         oursLabel, theirsLabel);
        }
    };
}  // namespace ASL::Text
