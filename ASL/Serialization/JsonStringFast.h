// ============================================================================
//  ASL/Serialization/JsonStringFast.h
//  JSON 字符串转义快速路径：精确长度预计算 + 查表 + 安全区段批量拷贝
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  JsonValue::AppendQuoted 逐字节调用 StringBuilder::Append，长字符串里
//  绝大多数字节都无需转义，却要反复经过字符分发。本文件先用查表一次算出
//  精确输出长度（含首尾引号可选），一次 Reserve 后按"安全区段 memcpy +
//  转义字节表写"推进，与 JsonValue::AppendQuoted 的字节输出完全一致。
// ============================================================================
#ifndef ASL_SERIALIZATION_JSONSTRINGFAST_H
#define ASL_SERIALIZATION_JSONSTRINGFAST_H

#include "../Core/Types.h"
#include "../String.h"
#include "Json.h"

#include <cstring>

namespace ASL::Serialization
{
    /// <summary>JSON 字符串转义快速路径。</summary>
    class JsonStringFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonStringFast() = delete;

        /// <summary>返回 256 项转义长度表（不含首尾引号）。</summary>
        /// <returns>表指针：普通字节为 1，需转义字节为 2 或 6。</returns>
        [[nodiscard]] static const UInt8* EscapeWidthTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 1; }
                    for (int i = 0x00; i < 0x20; ++i) { values[i] = 6; }
                    values['\b'] = 2;
                    values['\f'] = 2;
                    values['\n'] = 2;
                    values['\r'] = 2;
                    values['\t'] = 2;
                    values['"'] = 2;
                    values['\\'] = 2;
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>计算转义后所需字节数。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="quoted">是否包含首尾双引号。</param>
        /// <returns>精确字节数或 0（输入为空且 quoted 为 false）。</returns>
        [[nodiscard]] static SizeType EscapedLength(StringView text,
                                                    bool quoted = true) noexcept
        {
            const UInt8* table = EscapeWidthTable();
            SizeType total = quoted ? 2 : 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                total += table[static_cast<unsigned char>(text[i])];
            }
            return total;
        }

        /// <summary>把转义结果追加到已有 String，一次预留精确容量。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">目标字符串（内容为已有前缀 + 转义结果）。</param>
        /// <param name="quoted">是否写入首尾双引号。</param>
        static void AppendEscaped(StringView text, String& output,
                                  bool quoted = true)
        {
            const SizeType extra = EscapedLength(text, quoted);
            if (extra == 0) { return; }
            output.Reserve(output.Length() + extra);
            if (quoted) { output.PushBack('"'); }
            const UInt8* table = EscapeWidthTable();
            SizeType safeStart = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const unsigned char code = static_cast<unsigned char>(text[i]);
                const UInt8 width = table[code];
                if (width == 1) { continue; }
                if (i > safeStart)
                {
                    output.Append(StringView(text.Data() + safeStart, i - safeStart));
                }
                switch (code)
                {
                case '"':  output.Append(StringView("\\\"")); break;
                case '\\': output.Append(StringView("\\\\")); break;
                case '\b': output.Append(StringView("\\b")); break;
                case '\f': output.Append(StringView("\\f")); break;
                case '\n': output.Append(StringView("\\n")); break;
                case '\r': output.Append(StringView("\\r")); break;
                case '\t': output.Append(StringView("\\t")); break;
                default:
                {
                    static const char digits[] = "0123456789abcdef";
                    char buffer[6] = { '\\', 'u', '0', '0',
                                       digits[(code >> 4) & 0xFu],
                                       digits[code & 0xFu] };
                    output.Append(StringView(buffer, sizeof(buffer)));
                    break;
                }
                }
                safeStart = i + 1;
            }
            if (text.Length() > safeStart)
            {
                output.Append(StringView(text.Data() + safeStart,
                                         text.Length() - safeStart));
            }
            if (quoted) { output.PushBack('"'); }
        }

        /// <summary>转义为独立 JSON 字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="quoted">是否包含首尾双引号。</param>
        /// <returns>转义后的字符串。</returns>
        [[nodiscard]] static String Escape(StringView text, bool quoted = true)
        {
            String output;
            AppendEscaped(text, output, quoted);
            return output;
        }
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_JSONSTRINGFAST_H
