// ============================================================================
//  ASL/Net/UrlCodecFast.h
//  URL 百分号编解码快速路径：256 项安全位图 + 大写十六进制表 + 批量写
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  构造查询串、路径段与表单正文时需要逐字节判断是否属于 RFC 3986 的
//  unreserved 集合。逐字符范围判断比较分支多；本文件以 256 项位图一次
//  判定可直写字节，其余字节查表写 %XX，并支持表单空格 '+' 与保留 '/' 的
//  路径编码。解码对非法 % 序列返回 false 且不修改输出。
// ============================================================================
#ifndef ASL_NET_URLCODECFAST_H
#define ASL_NET_URLCODECFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>URL 百分号编解码器。</summary>
    class UrlCodecFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlCodecFast() = delete;

        /// <summary>返回 256 项安全字节位图（unreserved 字符置 1）。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* SafeTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0; }
                    for (char c = 'a'; c <= 'z'; ++c) { values[static_cast<unsigned char>(c)] = 1; }
                    for (char c = 'A'; c <= 'Z'; ++c) { values[static_cast<unsigned char>(c)] = 1; }
                    for (char c = '0'; c <= '9'; ++c) { values[static_cast<unsigned char>(c)] = 1; }
                    values['-'] = 1; values['_'] = 1; values['.'] = 1; values['~'] = 1;
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>执行百分号编码。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="spaceAsPlus">true 时空格编码为 '+'（application/x-www-form-urlencoded）。</param>
        /// <param name="keepSlash">true 时保留 '/' 不编码（路径整体编码）。</param>
        /// <returns>编码后的文本。</returns>
        [[nodiscard]] static String Encode(StringView text, bool spaceAsPlus = false,
                                            bool keepSlash = false)
        {
            String output;
            AppendEncoded(text, output, spaceAsPlus, keepSlash);
            return output;
        }

        /// <summary>把百分号编码结果追加到目标字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="spaceAsPlus">空格是否编码为 '+'。</param>
        /// <param name="keepSlash">是否保留 '/'。</param>
        static void AppendEncoded(StringView text, String& output,
                                   bool spaceAsPlus = false, bool keepSlash = false)
        {
            if (text.IsEmpty()) { return; }
            const UInt8* table = SafeTable();
            output.Reserve(output.Length() + text.Length() * 3);
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const unsigned char value = static_cast<unsigned char>(text[i]);
                if (table[value] != 0 ||
                    (keepSlash && value == static_cast<unsigned char>('/')))
                {
                    output.PushBack(static_cast<char>(value));
                    continue;
                }
                if (spaceAsPlus && value == static_cast<unsigned char>(' '))
                {
                    output.PushBack('+');
                    continue;
                }
                static const char digits[] = "0123456789ABCDEF";
                output.PushBack('%');
                output.PushBack(digits[value >> 4]);
                output.PushBack(digits[value & 0x0Fu]);
            }
        }

        /// <summary>解码百分号编码文本到目标（失败时目标保持不变）。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="plusAsSpace">true 时 '+' 还原为空格。</param>
        /// <returns>全部 % 后均为两个十六进制字符返回 true，否则 false 且不追加。</returns>
        static bool DecodeInto(StringView text, String& output,
                                bool plusAsSpace = false)
        {
            String decoded;
            decoded.Reserve(text.Length());
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == '%')
                {
                    if (i + 2 >= text.Length()) { return false; }
                    const int high = HexValue(text[i + 1]);
                    const int low = HexValue(text[i + 2]);
                    if (high < 0 || low < 0) { return false; }
                    decoded.PushBack(static_cast<char>((high << 4) | low));
                    i += 2;
                }
                else if (plusAsSpace && ch == '+')
                {
                    decoded.PushBack(' ');
                }
                else
                {
                    decoded.PushBack(ch);
                }
            }
            output.Append(StringView(decoded));
            return true;
        }

        /// <summary>解码百分号编码文本；失败返回空串。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="plusAsSpace">'+' 是否还原为空格。</param>
        /// <returns>解码结果。</returns>
        [[nodiscard]] static String DecodeOrEmpty(StringView text,
                                                   bool plusAsSpace = false)
        {
            String output;
            return DecodeInto(text, output, plusAsSpace) ? output : String();
        }

    private:
        static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_URLCODECFAST_H
