// ============================================================================
//  ASL/CodeDom/CodeBuilderFast.h
//  代码片段一次预留拼接：精确长度计算、引号字面量与行尾追加
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器按片段拼装语句时重复 Append 会多次触发容量检查与扩容。
//  本文件先一次算出全部片段与分隔符的精确长度并 Reserve，再顺序写入；
//  同时提供引号字符串字面量双写与统一行尾追加，保持输出编码一致。
// ============================================================================
#ifndef ASL_CODEDOM_CODEBUILDERFAST_H
#define ASL_CODEDOM_CODEBUILDERFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>代码片段精确预留拼接工具。</summary>
    class CodeBuilderFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CodeBuilderFast() = delete;

        /// <summary>计算片段与分隔符拼接后的总字节数。</summary>
        /// <param name="parts">片段数组。</param>
        /// <param name="count">片段个数。</param>
        /// <param name="separator">片段间分隔符。</param>
        /// <returns>总字节数；空指针或零片段返回 0。</returns>
        [[nodiscard]] static SizeType TotalLength(const StringView* parts,
                                                    SizeType count,
                                                    StringView separator) noexcept
        {
            if (parts == nullptr || count == 0) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i) { total += parts[i].Length(); }
            return total + separator.Length() * (count - 1);
        }

        /// <summary>把片段按分隔符追加到已有 String（一次预留）。</summary>
        /// <param name="parts">片段数组。</param>
        /// <param name="count">片段个数。</param>
        /// <param name="separator">分隔符。</param>
        /// <param name="output">目标字符串，保留原有内容。</param>
        /// <returns>本次追加字节数。</returns>
        [[nodiscard]] static SizeType AppendParts(const StringView* parts,
                                                    SizeType count,
                                                    StringView separator,
                                                    String& output)
        {
            const SizeType added = TotalLength(parts, count, separator);
            if (added == 0) { return 0; }
            output.Reserve(output.Length() + added);
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0)
                {
                    for (SizeType j = 0; j < separator.Length(); ++j)
                    {
                        output.PushBack(separator[j]);
                    }
                }
                const StringView part = parts[i];
                for (SizeType j = 0; j < part.Length(); ++j)
                {
                    output.PushBack(part[j]);
                }
            }
            return added;
        }

        /// <summary>追加带引号并双写内部引号的字面量。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="quote">引用字符。</param>
        /// <param name="output">目标字符串，保留原有内容。</param>
        /// <returns>本次追加字节数。</returns>
        [[nodiscard]] static SizeType AppendQuoted(StringView text, char quote,
                                                     String& output)
        {
            SizeType length = 2;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                ++length;
                if (text[i] == quote) { ++length; }
            }
            output.Reserve(output.Length() + length);
            output.PushBack(quote);
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == quote) { output.PushBack(quote); }
                output.PushBack(text[i]);
            }
            output.PushBack(quote);
            return length;
        }

        /// <summary>追加一行文本与行尾符。</summary>
        /// <param name="text">行内容。</param>
        /// <param name="eol">行尾符（如 "\\n" 或 "\\r\\n"）。</param>
        /// <param name="output">目标字符串，保留原有内容。</param>
        /// <returns>本次追加字节数。</returns>
        [[nodiscard]] static SizeType AppendLine(StringView text, StringView eol,
                                                   String& output)
        {
            output.Reserve(output.Length() + text.Length() + eol.Length());
            SizeType added = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                output.PushBack(text[i]);
                ++added;
            }
            for (SizeType i = 0; i < eol.Length(); ++i)
            {
                output.PushBack(eol[i]);
                ++added;
            }
            return added;
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_CODEBUILDERFAST_H
