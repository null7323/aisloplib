// ============================================================================
//  ASL/Text/EscapeHtmlFast.h
//  HTML 文本转义快速路径：精确长度 + 256 项宽度表 + 安全区段批量拷贝
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  模板引擎与 WebUI 输出频繁转义文本节点与属性值。逐字符分支并追加多段
//  常量会反复进入字符串追加函数；本文件先用 256 项宽度表一次算出精确
//  输出长度并预留容量，再按"安全区段 Append + 转义实体写入"推进，
//  映射为 &amp; &lt; &gt; &quot; 与 &#39;，与常见 HTML 文本/属性转义一致。
// ============================================================================
#ifndef ASL_TEXT_ESCAPEHTMLFAST_H
#define ASL_TEXT_ESCAPEHTMLFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>HTML 特殊字符转义快速路径。</summary>
    class EscapeHtmlFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EscapeHtmlFast() = delete;

        /// <summary>返回 256 项转义宽度表（普通字节为 1，特殊字符为实体长度）。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* EscapeWidthTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 1; }
                    values[static_cast<unsigned char>('&')] = 5;
                    values[static_cast<unsigned char>('<')] = 4;
                    values[static_cast<unsigned char>('>')] = 4;
                    values[static_cast<unsigned char>('"')] = 6;
                    values[static_cast<unsigned char>('\'')] = 5;
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>计算转义后的精确字节数。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>转义输出长度。</returns>
        [[nodiscard]] static SizeType EscapedLength(StringView text) noexcept
        {
            const UInt8* table = EscapeWidthTable();
            SizeType total = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                total += table[static_cast<unsigned char>(text[i])];
            }
            return total;
        }

        /// <summary>判断文本是否无需转义（不含任何 HTML 特殊字符）。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>无需转义返回 true（空文本返回 true）。</returns>
        [[nodiscard]] static bool IsSafe(StringView text) noexcept
        {
            const UInt8* table = EscapeWidthTable();
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (table[static_cast<unsigned char>(text[i])] != 1) { return false; }
            }
            return true;
        }

        /// <summary>把转义结果追加到目标字符串（一次预留精确容量）。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">追加目标。</param>
        static void AppendEscaped(StringView text, String& output)
        {
            if (text.IsEmpty()) { return; }
            const UInt8* table = EscapeWidthTable();
            output.Reserve(output.Length() + EscapedLength(text));
            SizeType safeStart = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                switch (text[i])
                {
                case '&': case '<': case '>': case '"': case '\'':
                    if (i > safeStart)
                    {
                        output.Append(StringView(text.Data() + safeStart, i - safeStart));
                    }
                    switch (text[i])
                    {
                    case '&': output.Append(StringView("&amp;")); break;
                    case '<': output.Append(StringView("&lt;")); break;
                    case '>': output.Append(StringView("&gt;")); break;
                    case '"': output.Append(StringView("&quot;")); break;
                    default: output.Append(StringView("&#39;")); break;
                    }
                    safeStart = i + 1;
                    break;
                default:
                    break;
                }
                (void)table;
            }
            if (text.Length() > safeStart)
            {
                output.Append(StringView(text.Data() + safeStart,
                                         text.Length() - safeStart));
            }
        }

        /// <summary>转义并返回独立字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>转义结果。</returns>
        [[nodiscard]] static String Escape(StringView text)
        {
            String output;
            AppendEscaped(text, output);
            return output;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_ESCAPEHTMLFAST_H
