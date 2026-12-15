#pragma once

// ============================================================================
//  Extension/WordDiff.h
//  词级差异（token diff）与内联 / HTML 渲染
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    TextDiff 是行级比较，适合补丁；但「这句话改了几个词」需要词级粒度。
//    直接用字符级 diff 会把英文单词拆成字母，读起来是噪声；按空白切分又会
//    把标点粘在词上，导致 "word," 与 "word" 被当成不同词。本头按
//    「字母数字连续段 / 单个 UTF-8 字符 / 单个标点或空白」切分，再做 LCS。
//
//  约定
//  --------------------------------------------------------------------------
//    * ASCII 字母数字连续段算一个词；非 ASCII 按 UTF-8 字符整体算一个词
//      （中文逐字比较，不切断字节）；其它字符逐个成 token；
//    * 相邻同类型片段会合并，输出紧凑；
//    * LCS 为 O(n*m)，单边超过 4000 个 token 时退化为整段删除 + 插入；
//    * ToHtml 对所有文本做 HTML 转义，避免把用户内容当标签注入。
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
    /// <summary>词级差异类型。</summary>
    enum class WordChangeType : UInt8
    {
        /// <summary>未变化。</summary>
        Equal,
        /// <summary>右侧新增。</summary>
        Insert,
        /// <summary>右侧删除。</summary>
        Delete
    };

    /// <summary>一个词级差异片段。</summary>
    struct WordDiffSegment
    {
        /// <summary>片段类型。</summary>
        WordChangeType Type = WordChangeType::Equal;
        /// <summary>片段文本（可能包含多个相邻 token）。</summary>
        String Text;
    };

    /// <summary>词级差异。</summary>
    class WordDiff final
    {
    private:
        /// <summary>LCS 上限。</summary>
        static constexpr SizeType MaxTokens = 4000;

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

        /// <summary>是否 ASCII 字母数字。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] static bool IsAsciiAlnum(unsigned char c) noexcept
        {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
                   (c >= 'A' && c <= 'Z');
        }

        /// <summary>按词 / UTF-8 字符 / 单字符切分。</summary>
        /// <param name="text">原文。</param>
        /// <returns>token 序列。</returns>
        [[nodiscard]] static std::vector<std::string> Tokenize(const std::string& text)
        {
            std::vector<std::string> tokens;
            std::string::size_type index = 0;
            while (index < text.size())
            {
                const unsigned char c = static_cast<unsigned char>(text[index]);
                if (IsAsciiAlnum(c))
                {
                    const std::string::size_type start = index;
                    while (index < text.size() &&
                           IsAsciiAlnum(static_cast<unsigned char>(text[index]))) { ++index; }
                    tokens.push_back(text.substr(start, index - start));
                    continue;
                }
                if (c >= 0x80)
                {
                    std::string::size_type length = 1;
                    if (c >= 0xF0) { length = 4; }
                    else if (c >= 0xE0) { length = 3; }
                    else if (c >= 0xC0) { length = 2; }
                    if (index + length > text.size()) { length = 1; }
                    tokens.push_back(text.substr(index, length));
                    index += length;
                    continue;
                }
                tokens.push_back(std::string(1, static_cast<char>(c)));
                ++index;
            }
            return tokens;
        }

        /// <summary>追加片段并合并相邻同类型。</summary>
        /// <param name="segments">片段列表。</param>
        /// <param name="type">类型。</param>
        /// <param name="text">文本。</param>
        static void AppendSegment(std::vector<WordDiffSegment>& segments,
                                  WordChangeType type, const std::string& text)
        {
            if (text.empty()) { return; }
            if (!segments.empty() && segments.back().Type == type)
            {
                const std::string previous(segments.back().Text.Data(),
                                           segments.back().Text.Length());
                segments.back().Text = MakeString(previous + text);
                return;
            }
            WordDiffSegment segment;
            segment.Type = type;
            segment.Text = MakeString(text);
            segments.push_back(segment);
        }

        /// <summary>HTML 转义。</summary>
        /// <param name="text">原文。</param>
        /// <returns>转义文本。</returns>
        [[nodiscard]] static std::string EscapeHtml(const std::string& text)
        {
            std::string result;
            for (const char c : text)
            {
                switch (c)
                {
                    case '&': result += "&amp;"; break;
                    case '<': result += "&lt;"; break;
                    case '>': result += "&gt;"; break;
                    case '"': result += "&quot;"; break;
                    default: result += c; break;
                }
            }
            return result;
        }

    public:
        /// <summary>比较两段文本。</summary>
        /// <param name="left">原文。</param>
        /// <param name="right">新文。</param>
        /// <returns>按顺序排列的差异片段。</returns>
        [[nodiscard]] static Collections::List<WordDiffSegment> Compare(const String& left,
                                                                        const String& right)
        {
            const std::vector<std::string> a = Tokenize(ToStd(left));
            const std::vector<std::string> b = Tokenize(ToStd(right));
            std::vector<WordDiffSegment> segments;
            if (a.size() > MaxTokens || b.size() > MaxTokens)
            {
                std::string deleted;
                for (const std::string& token : a) { deleted += token; }
                std::string inserted;
                for (const std::string& token : b) { inserted += token; }
                AppendSegment(segments, WordChangeType::Delete, deleted);
                AppendSegment(segments, WordChangeType::Insert, inserted);
                Collections::List<WordDiffSegment> fallback;
                for (const WordDiffSegment& segment : segments) { fallback.Add(segment); }
                return fallback;
            }
            const SizeType n = a.size();
            const SizeType m = b.size();
            const SizeType width = m + 1;
            std::vector<UInt32> dp((n + 1) * width, 0U);
            for (SizeType i = n; i > 0; --i)
            {
                for (SizeType j = m; j > 0; --j)
                {
                    if (a[i - 1] == b[j - 1])
                    {
                        dp[(i - 1) * width + (j - 1)] = dp[i * width + j] + 1U;
                    }
                    else
                    {
                        dp[(i - 1) * width + (j - 1)] =
                            std::max(dp[i * width + (j - 1)], dp[(i - 1) * width + j]);
                    }
                }
            }
            SizeType i = 0;
            SizeType j = 0;
            while (i < n && j < m)
            {
                if (a[i] == b[j])
                {
                    AppendSegment(segments, WordChangeType::Equal, a[i]);
                    ++i;
                    ++j;
                }
                else if (dp[i * width + (j + 1)] > dp[(i + 1) * width + j])
                {
                    AppendSegment(segments, WordChangeType::Insert, b[j]);
                    ++j;
                }
                else
                {
                    // 两个方向等价时优先删除，使输出呈「先删后插」的自然顺序
                    AppendSegment(segments, WordChangeType::Delete, a[i]);
                    ++i;
                }
            }
            while (i < n)
            {
                AppendSegment(segments, WordChangeType::Delete, a[i]);
                ++i;
            }
            while (j < m)
            {
                AppendSegment(segments, WordChangeType::Insert, b[j]);
                ++j;
            }
            Collections::List<WordDiffSegment> result;
            for (const WordDiffSegment& segment : segments) { result.Add(segment); }
            return result;
        }

        /// <summary>渲染为内联标记（[-删除-]{+插入+}）。</summary>
        /// <param name="left">原文。</param>
        /// <param name="right">新文。</param>
        /// <returns>内联差异文本。</returns>
        [[nodiscard]] static String ToInline(const String& left, const String& right)
        {
            const Collections::List<WordDiffSegment> segments = Compare(left, right);
            std::string result;
            for (SizeType i = 0; i < segments.Count(); ++i)
            {
                const std::string text = ToStd(segments[i].Text);
                if (segments[i].Type == WordChangeType::Equal) { result += text; }
                else if (segments[i].Type == WordChangeType::Delete)
                {
                    result += "[-" + text + "-]";
                }
                else { result += "{+" + text + "+}"; }
            }
            return MakeString(result);
        }

        /// <summary>渲染为 HTML（del / ins）。</summary>
        /// <param name="left">原文。</param>
        /// <param name="right">新文。</param>
        /// <returns>HTML 片段（已转义）。</returns>
        [[nodiscard]] static String ToHtml(const String& left, const String& right)
        {
            const Collections::List<WordDiffSegment> segments = Compare(left, right);
            std::string result;
            for (SizeType i = 0; i < segments.Count(); ++i)
            {
                const std::string text = EscapeHtml(ToStd(segments[i].Text));
                if (segments[i].Type == WordChangeType::Equal) { result += text; }
                else if (segments[i].Type == WordChangeType::Delete)
                {
                    result += "<del>" + text + "</del>";
                }
                else { result += "<ins>" + text + "</ins>"; }
            }
            return MakeString(result);
        }
    };
}  // namespace ASL::Text
