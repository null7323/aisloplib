// ============================================================================
//  ASL/Text/TrimQuotes.h
//  成对引号/括号剥离：("") [] {} <> '' "" ``
// ============================================================================
#ifndef ASL_TEXT_TRIMQUOTES_H
#define ASL_TEXT_TRIMQUOTES_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>成对外壳剥离工具。</summary>
    class TrimQuotes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TrimQuotes() = delete;

        /// <summary>剥离首尾匹配的引号或括号对。</summary>
        /// <param name="text">输入文本（忽略首尾空格与制表符）。</param>
        /// <param name="inner">输出内部视图；未配对时为裁剪后的原文。</param>
        /// <returns>成功剥离一对返回 true。</returns>
        [[nodiscard]] static bool Unwrap(StringView text, StringView& inner) noexcept
        {
            const StringView trimmed = Trim(text);
            inner = trimmed;
            if (trimmed.Length() < 2) { return false; }
            const char open = trimmed[0];
            const char close = trimmed[trimmed.Length() - 1];
            if (!Matches(open, close)) { return false; }
            inner = trimmed.SubString(1, trimmed.Length() - 2);
            return true;
        }

        /// <summary>剥离所有可匹配的最外层成对符号，返回内部视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最内层文本视图。</returns>
        [[nodiscard]] static StringView DeepUnwrap(StringView text) noexcept
        {
            StringView current = Trim(text);
            while (true)
            {
                StringView inner;
                if (!Unwrap(current, inner)) { break; }
                current = inner;
            }
            return current;
        }

    private:
        /// <summary>去除首尾空格与制表符。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubString(start, end - start);
        }

        /// <summary>判断开闭字符是否为允许配对。</summary>
        /// <param name="open">首字符。</param>
        /// <param name="close">尾字符。</param>
        /// <returns>构成配对返回 true。</returns>
        [[nodiscard]] static bool Matches(char open, char close) noexcept
        {
            return (open == '(' && close == ')') ||
                   (open == '[' && close == ']') ||
                   (open == '{' && close == '}') ||
                   (open == '<' && close == '>') ||
                   (open == '"' && close == '"') ||
                   (open == '\'' && close == '\'') ||
                   (open == '`' && close == '`');
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_TRIMQUOTES_H
