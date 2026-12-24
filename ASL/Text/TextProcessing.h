#pragma once

// ============================================================================
//  ASL/Text/TextProcessing.h
//  文本处理六件套：分句 / 标题大小写 / 姓名解析 / URL 规范化 / 编辑距离 / 自动换行
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Text/ 有编码、模板、格式化，但缺"自然语言表层处理"这一层。分句、标题
//  大小写、姓名拆分、URL 规范化、编辑距离、按宽换行是排版、搜索、清洗的
//  常见需求。本文件把六个独立纯函数集中在一处，各自可用 Python 对拍。
//
//  实现要点
//  * SplitSentences：按 . ! ? 切分并去掉空段；
//  * ToTitleCase：保留 a/an/the/of 等小词（非首词）为小写；
//  * ParseName：按最后一个空格拆 first/last；
//  * NormalizeUrl：scheme/host 小写、去默认端口、去根路径 '/'；
//  * LevenshteinDistance：经典 DP；
//  * WrapText：贪心按宽切词。
//
//  边界
//  --------------------------------------------------------------------------
//  各自对空输入返回空/0；URL 不合法时原样返回。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <vector>

namespace ASL::Text
{
    /// <summary>文本处理工具集。</summary>
    class TextProcessing final
    {
    private:
        /// <summary>转小写。</summary>
        [[nodiscard]] static String ToLower(StringView text)
        {
            String output;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char c = text[i];
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c + 32); }
                output.Append(c);
            }
            return output;
        }

        /// <summary>是否是标题中的小词。</summary>
        [[nodiscard]] static bool IsSmallWord(StringView word) noexcept
        {
            return word == StringView("a") || word == StringView("an")
                || word == StringView("the") || word == StringView("of")
                || word == StringView("in") || word == StringView("on")
                || word == StringView("at") || word == StringView("to")
                || word == StringView("and") || word == StringView("or")
                || word == StringView("for");
        }

    public:
        /// <summary>构造 <c>TextProcessing</c>：按参数初始化实例。</summary>
        TextProcessing() = delete;

        /// <summary>分句。</summary>
        /// <param name="text">文本。</param>
        /// <returns>句子列表（已去首尾空白）。</returns>
        [[nodiscard]] static std::vector<String> SplitSentences(StringView text)
        {
            std::vector<String> sentences;
            SizeType start = 0;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                const bool end = (i == text.Length());
                const char c = end ? ' ' : text[i];
                if (end || c == '.' || c == '!' || c == '?')
                {
                    StringView piece = text.SubView(start, i - start);
                    while (piece.Length() > 0 && (piece[0] == ' ' || piece[0] == '\t'))
                    {
                        piece = piece.SubView(1);
                    }
                    while (piece.Length() > 0
                           && (piece[piece.Length() - 1] == ' ' || piece[piece.Length() - 1] == '\t'))
                    {
                        piece = piece.SubView(0, piece.Length() - 1);
                    }
                    if (piece.Length() > 0) { sentences.push_back(String(piece)); }
                    start = i + 1;
                }
            }
            return sentences;
        }

        /// <summary>标题大小写。</summary>
        /// <param name="text">输入。</param>
        /// <returns>转换结果。</returns>
        [[nodiscard]] static String ToTitleCase(StringView text)
        {
            String output;
            SizeType start = 0;
            bool firstWord = true;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i == text.Length() || text[i] == ' ')
                {
                    const StringView word = text.SubView(start, i - start);
                    if (word.Length() > 0)
                    {
                        const String lower = ToLower(word);
                        if (!firstWord && IsSmallWord(lower))
                        {
                            output.Append(lower);
                        }
                        else
                        {
                            char first = word[0];
                            if (first >= 'a' && first <= 'z') { first = static_cast<char>(first - 32); }
                            output.Append(first);
                            output.Append(lower.SubView(1, lower.Length() - 1));
                        }
                        firstWord = false;
                    }
                    if (i < text.Length()) { output.Append(' '); }
                    start = i + 1;
                }
            }
            return output;
        }

        /// <summary>姓名解析。</summary>
        /// <param name="full">全名。</param>
        /// <param name="firstName">输出名。</param>
        /// <param name="lastName">输出姓。</param>
        static void ParseName(StringView full, String& firstName, String& lastName)
        {
            // 找最后一个空格
            SizeType lastSpace = StringView::NPos;
            const SizeType fullLength = full.Length();
            for (SizeType i = 0; i < fullLength; ++i)
            {
                if (full[i] == ' ') { lastSpace = i; }
            }
            if (lastSpace == StringView::NPos)
            {
                firstName = String(full);
                lastName = String();
                return;
            }
            firstName = String(full.SubView(0, lastSpace));
            lastName = String(full.SubView(lastSpace + 1));
        }

        /// <summary>URL 规范化。</summary>
        /// <param name="url">URL。</param>
        /// <returns>规范化结果。</returns>
        [[nodiscard]] static String NormalizeUrl(StringView url)
        {
            const SizeType separator = url.IndexOf(':');
            if (separator == StringView::NPos || separator + 2 >= url.Length()
                || url[separator + 1] != '/' || url[separator + 2] != '/')
            {
                return String(url);
            }
            const String scheme = ToLower(url.SubView(0, separator));
            SizeType hostStart = separator + 3;
            SizeType hostEnd = hostStart;
            while (hostEnd < url.Length() && url[hostEnd] != '/' && url[hostEnd] != ':')
            {
                ++hostEnd;
            }
            const String host = ToLower(url.SubView(hostStart, hostEnd - hostStart));
            String port;
            if (hostEnd < url.Length() && url[hostEnd] == ':')
            {
                SizeType portEnd = hostEnd + 1;
                while (portEnd < url.Length() && url[portEnd] >= '0' && url[portEnd] <= '9')
                {
                    ++portEnd;
                }
                port = String(url.SubView(hostEnd + 1, portEnd - hostEnd - 1));
                hostEnd = portEnd;
            }
            StringView path = url.SubView(hostEnd);
            if (path == StringView("/")) { path = StringView(); }
            const bool defaultPort = (scheme == StringView("http") && port == StringView("80"))
                || (scheme == StringView("https") && port == StringView("443"));
            String output;
            output.Append(scheme);
            output.Append(StringView("://"));
            output.Append(host);
            if (!defaultPort && !port.IsEmpty())
            {
                output.Append(':');
                output.Append(port);
            }
            output.Append(path);
            return output;
        }

        /// <summary>Levenshtein 编辑距离。</summary>
        /// <param name="left">串 a。</param>
        /// <param name="right">串 b。</param>
        /// <returns>距离。</returns>
        [[nodiscard]] static SizeType LevenshteinDistance(StringView left, StringView right)
        {
            const SizeType rows = left.Length() + 1;
            const SizeType columns = right.Length() + 1;
            std::vector<SizeType> previous(columns);
            std::vector<SizeType> current(columns);
            for (SizeType j = 0; j < columns; ++j) { previous[j] = j; }
            for (SizeType i = 1; i < rows; ++i)
            {
                current[0] = i;
                for (SizeType j = 1; j < columns; ++j)
                {
                    const SizeType cost = (left[i - 1] == right[j - 1]) ? 0 : 1;
                    SizeType best = previous[j - 1] + cost;          // 替换
                    if (previous[j] + 1 < best) { best = previous[j] + 1; }    // 删除
                    if (current[j - 1] + 1 < best) { best = current[j - 1] + 1; }   // 插入
                    current[j] = best;
                }
                previous.swap(current);
            }
            return previous[columns - 1];
        }

        /// <summary>按宽度自动换行。</summary>
        /// <param name="text">文本。</param>
        /// <param name="width">每行最大宽度。</param>
        /// <returns>行列表。</returns>
        [[nodiscard]] static std::vector<String> WrapText(StringView text, SizeType width)
        {
            std::vector<String> lines;
            const SizeType limit = (width == 0) ? 1 : width;
            SizeType start = 0;
            String current;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i == text.Length() || text[i] == ' ')
                {
                    const StringView word = text.SubView(start, i - start);
                    start = i + 1;
                    if (word.Length() == 0) { continue; }
                    if (current.IsEmpty())
                    {
                        current = String(word);
                    }
                    else if (current.Length() + 1 + word.Length() <= limit)
                    {
                        current.Append(' ');
                        current.Append(word);
                    }
                    else
                    {
                        lines.push_back(current);
                        current = String(word);
                    }
                }
            }
            if (!current.IsEmpty()) { lines.push_back(current); }
            return lines;
        }
    };
}  // namespace ASL::Text
