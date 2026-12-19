// ============================================================================
//  ASL/Cryptography/Base64Fast.h
//  Base64 查表快速编解码（与 Cryptography::Base64 字节级对拍）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Cryptography/Encoding.h 里的 Base64 逐字符判断字母表区间（每次 4 次比较），
//  解码端也逐字符 6 位拼接。Base64 的负载常见于 JWT、Basic 认证、内嵌资源，
//  属于"小而高频"的热点。本文件用两张 256 项查表把编码/解码都降为一次内存
//  访问，并在编码端按 3 字节一组批量输出，保持与原实现**完全相同**的输出。
//
//  兼容性约定（与 Cryptography::Base64 一致）
//  --------------------------------------------------------------------------
//  * 标准字母表 A-Z a-z 0-9 + /，URL 安全字母表把 +/ 换成 -_；
//  * urlSafe 为 true 时**不写** '=' 填充；
//  * 解码跳过 '='、换行、回车、空格、制表符，其余非法字符返回 false；
//  * 输入为空时编码返回空串、解码返回空结果且成功。
// ============================================================================
#ifndef ASL_CRYPTOGRAPHY_BASE64FAST_H
#define ASL_CRYPTOGRAPHY_BASE64FAST_H

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Cryptography
{
    /// <summary>查表版 Base64 编解码器。</summary>
    class Base64Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base64Fast() = delete;

        /// <summary>编码为 Base64 文本。</summary>
        /// <param name="data">字节指针（长度非零时不可为空）。</param>
        /// <param name="length">字节数。</param>
        /// <param name="urlSafe">是否使用 URL 安全字母表且不填充。</param>
        /// <returns>编码文本；空输入返回空串。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length,
                                           bool urlSafe = false)
        {
            if (length == 0 || data == nullptr) { return String(); }
            const Byte* bytes = static_cast<const Byte*>(data);
            const char* table = urlSafe ? UrlAlphabet() : StandardAlphabet();
            const SizeType fullGroups = length / 3;
            const SizeType remaining = length - fullGroups * 3;
            SizeType encodedLength = fullGroups * 4;
            if (remaining != 0) { encodedLength += urlSafe ? remaining + 1 : 4; }
            String text;
            text.Reserve(encodedLength + 1);
            SizeType index = 0;
            for (SizeType group = 0; group < fullGroups; ++group)
            {
                const UInt32 triple = (static_cast<UInt32>(bytes[index]) << 16) |
                                      (static_cast<UInt32>(bytes[index + 1]) << 8) |
                                      static_cast<UInt32>(bytes[index + 2]);
                index += 3;
                text.PushBack(table[(triple >> 18) & 0x3F]);
                text.PushBack(table[(triple >> 12) & 0x3F]);
                text.PushBack(table[(triple >> 6) & 0x3F]);
                text.PushBack(table[triple & 0x3F]);
            }
            if (remaining == 1)
            {
                const UInt32 triple = static_cast<UInt32>(bytes[index]) << 16;
                text.PushBack(table[(triple >> 18) & 0x3F]);
                text.PushBack(table[(triple >> 12) & 0x3F]);
                if (!urlSafe)
                {
                    text.PushBack('=');
                    text.PushBack('=');
                }
            }
            else if (remaining == 2)
            {
                const UInt32 triple = (static_cast<UInt32>(bytes[index]) << 16) |
                                      (static_cast<UInt32>(bytes[index + 1]) << 8);
                text.PushBack(table[(triple >> 18) & 0x3F]);
                text.PushBack(table[(triple >> 12) & 0x3F]);
                text.PushBack(table[(triple >> 6) & 0x3F]);
                if (!urlSafe) { text.PushBack('='); }
            }
            return text;
        }

        /// <summary>编码字节列表。</summary>
        /// <param name="data">字节列表。</param>
        /// <param name="urlSafe">是否 URL 安全字母表。</param>
        /// <returns>编码文本。</returns>
        [[nodiscard]] static String Encode(const Collections::List<Byte>& data,
                                           bool urlSafe = false)
        {
            return Encode(data.Data(), data.Count(), urlSafe);
        }

        /// <summary>解码 Base64 文本（同时接受两种字母表）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出（成功时被写入；失败时清空）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, Collections::List<Byte>& output)
        {
            output.Clear();
            output.Reserve((text.Length() / 4) * 3 + 3);
            const UInt8* table = DecodeTable();
            UInt32 accumulator = 0;
            int bits = 0;
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const unsigned char c = static_cast<unsigned char>(text[index]);
                if (c == '=' || c == '\n' || c == '\r' || c == ' ' || c == '\t')
                {
                    continue;
                }
                const UInt8 value = table[c];
                if (value == 0xFF)
                {
                    output.Clear();
                    return false;
                }
                accumulator = (accumulator << 6) | static_cast<UInt32>(value);
                bits += 6;
                if (bits >= 8)
                {
                    bits -= 8;
                    output.PushBack(static_cast<Byte>((accumulator >> bits) & 0xFF));
                }
            }
            return true;
        }

        /// <summary>解码并返回字节列表（失败时返回空列表）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>解码结果。</returns>
        [[nodiscard]] static Collections::List<Byte> Decode(StringView text)
        {
            Collections::List<Byte> result;
            (void)Decode(text, result);
            return result;
        }

        /// <summary>标准字母表。</summary>
        /// <returns>64 字符表指针。</returns>
        [[nodiscard]] static const char* StandardAlphabet() noexcept
        {
            return "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        }

        /// <summary>URL 安全字母表。</summary>
        /// <returns>64 字符表指针。</returns>
        [[nodiscard]] static const char* UrlAlphabet() noexcept
        {
            return "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
        }

        /// <summary>解码查表（0–63 为有效值，0xFF 为非法）。</summary>
        /// <returns>256 项表指针。</returns>
        [[nodiscard]] static const UInt8* DecodeTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int index = 0; index < 256; ++index)
                    {
                        values[index] = 0xFF;
                    }
                    const char* standard = StandardAlphabet();
                    for (int index = 0; index < 64; ++index)
                    {
                        values[static_cast<unsigned char>(standard[index])] =
                            static_cast<UInt8>(index);
                    }
                    values[static_cast<unsigned char>('-')] = 62;
                    values[static_cast<unsigned char>('_')] = 63;
                }
            };
            static const Table table;
            return table.values;
        }
    };
}  // namespace ASL::Cryptography

#endif  // ASL_CRYPTOGRAPHY_BASE64FAST_H
