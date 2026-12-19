// ============================================================================
//  ASL/Text/HexFast.h
//  十六进制查表编解码：512 字节双字符表、批量写与严格解码
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  摘要、令牌、事件 ID 与调试输出频繁在字节串与十六进制文本间转换。
//  逐字节取模与拼接字符需要多次分支和格式判断；本文件预置 256 项双字符
//  查表（小写/大写各一），编码时每个字节两次查表写入预分配缓冲；解码
//  用 256 项半字节表一次合并高低位，支持可选空白跳过与严格失败不改输出。
// ============================================================================
#ifndef ASL_TEXT_HEXFAST_H
#define ASL_TEXT_HEXFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>十六进制文本与字节串互转快速路径。</summary>
    class HexFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexFast() = delete;

        /// <summary>返回小写双字符表（长度 512，每个字节占两项）。</summary>
        /// <returns>只读字符表指针。</returns>
        [[nodiscard]] static const char* LowerPairTable() noexcept
        {
            struct Table
            {
                char values[512];
                Table()
                {
                    const char* digits = "0123456789abcdef";
                    for (int i = 0; i < 256; ++i)
                    {
                        values[i * 2] = digits[(i >> 4) & 0xF];
                        values[i * 2 + 1] = digits[i & 0xF];
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>返回大写双字符表（长度 512）。</summary>
        /// <returns>只读字符表指针。</returns>
        [[nodiscard]] static const char* UpperPairTable() noexcept
        {
            struct Table
            {
                char values[512];
                Table()
                {
                    const char* digits = "0123456789ABCDEF";
                    for (int i = 0; i < 256; ++i)
                    {
                        values[i * 2] = digits[(i >> 4) & 0xF];
                        values[i * 2 + 1] = digits[i & 0xF];
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>返回 256 项半字节值表（非十六进制字符为 0xFF）。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* NibbleTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0xFFu; }
                    for (int i = '0'; i <= '9'; ++i) { values[i] = static_cast<UInt8>(i - '0'); }
                    for (int i = 'a'; i <= 'f'; ++i) { values[i] = static_cast<UInt8>(i - 'a' + 10); }
                    for (int i = 'A'; i <= 'F'; ++i) { values[i] = static_cast<UInt8>(i - 'A' + 10); }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>换算单个十六进制字符的半字节值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0–15；非法字符返回 -1。</returns>
        [[nodiscard]] static int Nibble(char ch) noexcept
        {
            const UInt8 value = NibbleTable()[static_cast<unsigned char>(ch)];
            return value == 0xFFu ? -1 : static_cast<int>(value);
        }

        /// <summary>判断文本是否为严格偶数长度的十六进制串。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>长度偶数且全部字符合法返回 true（空串返回 true）。</returns>
        [[nodiscard]] static bool IsHex(StringView text) noexcept
        {
            if ((text.Length() % 2) != 0) { return false; }
            const UInt8* table = NibbleTable();
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (table[static_cast<unsigned char>(text[i])] == 0xFFu) { return false; }
            }
            return true;
        }

        /// <summary>把字节串追加编码为十六进制文本。</summary>
        /// <param name="bytes">原始字节。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="upper">true 使用大写字母，false 使用小写。</param>
        static void AppendEncode(StringView bytes, String& output, bool upper = false)
        {
            if (bytes.IsEmpty()) { return; }
            output.Reserve(output.Length() + bytes.Length() * 2);
            const char* table = upper ? UpperPairTable() : LowerPairTable();
            for (SizeType i = 0; i < bytes.Length(); ++i)
            {
                const unsigned char value = static_cast<unsigned char>(bytes[i]);
                output.PushBack(table[value * 2]);
                output.PushBack(table[value * 2 + 1]);
            }
        }

        /// <summary>编码为独立十六进制字符串。</summary>
        /// <param name="bytes">原始字节。</param>
        /// <param name="upper">true 使用大写字母。</param>
        /// <returns>十六进制文本；空输入返回空串。</returns>
        [[nodiscard]] static String Encode(StringView bytes, bool upper = false)
        {
            String output;
            AppendEncode(bytes, output, upper);
            return output;
        }

        /// <summary>严格解码十六进制文本为字节串。</summary>
        /// <param name="hex">十六进制文本；allowWhitespace 为 true 时忽略 ASCII 空白。</param>
        /// <param name="output">追加目标；失败时保持不变。</param>
        /// <param name="allowWhitespace">是否跳过空格/制表/换行。</param>
        /// <returns>全部合法且高半字节齐全返回 true。</returns>
        static bool TryDecode(StringView hex, String& output, bool allowWhitespace = false)
        {
            const UInt8* table = NibbleTable();
            String decoded;
            SizeType pos = 0;
            SizeType digits = 0;
            UInt8 high = 0;
            while (pos < hex.Length())
            {
                const char ch = hex[pos++];
                const UInt8 value = table[static_cast<unsigned char>(ch)];
                if (value == 0xFFu)
                {
                    if (allowWhitespace && (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'))
                    {
                        continue;
                    }
                    return false;
                }
                if ((digits & 1u) == 0)
                {
                    high = value;
                }
                else
                {
                    decoded.PushBack(static_cast<char>((high << 4) | value));
                }
                ++digits;
            }
            if ((digits & 1u) != 0) { return false; }
            output.Append(StringView(decoded));
            return true;
        }

        /// <summary>解码为独立字节串；失败返回空串。</summary>
        /// <param name="hex">十六进制文本。</param>
        /// <param name="allowWhitespace">是否忽略 ASCII 空白。</param>
        /// <returns>解码字节；非法输入返回空串。</returns>
        [[nodiscard]] static String DecodeOrEmpty(StringView hex,
                                                  bool allowWhitespace = false)
        {
            String output;
            return TryDecode(hex, output, allowWhitespace) ? output : String();
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_HEXFAST_H
