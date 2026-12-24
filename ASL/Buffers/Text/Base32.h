#pragma once

// ============================================================================
//  ASL/Buffers/Text/Base32.h
//  Base32 / Base32Hex（RFC 4648）
//
//    Base32     —— 字母表 A-Z2-7，大小写不敏感，5 位一组
//    Base32Hex  —— 字母表 0-9A-V，编码结果可按字典序排序（DNSSEC 等场景）
//
//  与 Base64 的分工
//  --------------------------------------------------------------------------
//  Base32 每个字符只携带 5 位，体积比 Base64 大约 25%，但字母表不含
//  `0/O`、`1/I/l` 这类易混字符（都用数字 2-7 替代），适合人工抄写、
//  大小写不敏感的配置项、TOTP 密钥（RFC 6238 默认就用 Base32）。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * 编码结果按 RFC 4648 补 `=` 到 8 的倍数；空输入编码为空串；
//  * 解码接受大小写混合、允许省略 padding，但 `=` 只能出现在末尾且之后
//    不能再有数据；
//  * 解码遇到非法字符、非法 padding 位置、或尾部有多余的非零位时返回
//    false，并且**不向输出追加部分结果**（要么完整成功，要么输出清空）。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"

namespace ASL::Buffers::Text
{
    /// <summary>Base32 与 Base32Hex 编解码（RFC 4648）。</summary>
    class Base32 final
    {
    public:
        /// <summary>构造 <c>Base32</c>：按参数初始化实例。</summary>
        Base32() = delete;

        /// <summary>编码为标准 Base32（A-Z2-7）。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Base32 文本（含 padding）。</returns>
        [[nodiscard]] static String Encode(const Byte* data, SizeType length)
        {
            return EncodeWith(kStandard, data, length);
        }

        /// <summary>解码标准 Base32。</summary>
        /// <param name="text">Base32 文本（大小写不敏感，padding 可省略）。</param>
        /// <param name="output">输出字节（失败时清空）。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool TryDecode(StringView text, Collections::List<Byte>& output)
        {
            return TryDecodeWith(kStandard, text, output);
        }

        /// <summary>编码为 Base32Hex（0-9A-V）。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Base32Hex 文本（含 padding）。</returns>
        [[nodiscard]] static String EncodeHex(const Byte* data, SizeType length)
        {
            return EncodeWith(kHex, data, length);
        }

        /// <summary>解码 Base32Hex。</summary>
        /// <param name="text">Base32Hex 文本。</param>
        /// <param name="output">输出字节（失败时清空）。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool TryDecodeHex(StringView text, Collections::List<Byte>& output)
        {
            return TryDecodeWith(kHex, text, output);
        }

    private:
        /// <summary>标准字母表。</summary>
        static constexpr const char* kStandard = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
        /// <summary>Hex 字母表。</summary>
        static constexpr const char* kHex = "0123456789ABCDEFGHIJKLMNOPQRSTUV";

        /// <summary>按字母表编码。</summary>
        /// <param name="alphabet">32 字符的字母表。</param>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>编码文本。</returns>
        [[nodiscard]] static String EncodeWith(const char* alphabet, const Byte* data,
                                               SizeType length)
        {
            String result;
            if (data == nullptr || length == 0) { return result; }
            result.Reserve(((length * 8u) + 4u) / 5u + 8u);
            UInt32 buffer = 0;
            UInt32 bits = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                buffer = (buffer << 8u) | data[i];
                bits += 8u;
                while (bits >= 5u)
                {
                    bits -= 5u;
                    result.Append(alphabet[(buffer >> bits) & 0x1Fu]);
                }
            }
            if (bits > 0u)
            {
                result.Append(alphabet[(buffer << (5u - bits)) & 0x1Fu]);
            }
            while ((result.Length() % 8u) != 0u) { result.Append('='); }
            return result;
        }

        /// <summary>按字母表解码。</summary>
        /// <param name="alphabet">32 字符的字母表（用于判定 hex 模式）。</param>
        /// <param name="text">文本。</param>
        /// <param name="output">输出字节。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool TryDecodeWith(const char* alphabet, StringView text,
                                                Collections::List<Byte>& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const bool hex = alphabet[0] == '0';
            UInt32 buffer = 0;
            UInt32 bits = 0;
            bool sawPadding = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char character = text[i];
                if (character == '=')
                {
                    sawPadding = true;
                    continue;
                }
                if (sawPadding)
                {
                    // padding 之后不允许再出现数据
                    output.Clear();
                    return false;
                }
                const Int32 value = DecodeValue(character, hex);
                if (value < 0)
                {
                    output.Clear();
                    return false;
                }
                buffer = (buffer << 5u) | static_cast<UInt32>(value);
                bits += 5u;
                if (bits >= 8u)
                {
                    bits -= 8u;
                    output.PushBack(static_cast<Byte>((buffer >> bits) & 0xFFu));
                }
            }
            // 尾部剩余位必须全零，否则不是合法编码
            if (bits > 0u && (buffer & ((1u << bits) - 1u)) != 0u)
            {
                output.Clear();
                return false;
            }
            return true;
        }

        /// <summary>把一个字符还原成 5 位值。</summary>
        /// <param name="character">字符。</param>
        /// <param name="hex">是否 Hex 字母表。</param>
        /// <returns>0..31；非法字符返回 -1。</returns>
        [[nodiscard]] static Int32 DecodeValue(char character, bool hex) noexcept
        {
            if (hex)
            {
                if (character >= '0' && character <= '9')
                {
                    return static_cast<Int32>(character - '0');
                }
                if (character >= 'A' && character <= 'V')
                {
                    return static_cast<Int32>(character - 'A') + 10;
                }
                if (character >= 'a' && character <= 'v')
                {
                    return static_cast<Int32>(character - 'a') + 10;
                }
                return -1;
            }
            if (character >= 'A' && character <= 'Z')
            {
                return static_cast<Int32>(character - 'A');
            }
            if (character >= 'a' && character <= 'z')
            {
                return static_cast<Int32>(character - 'a');
            }
            if (character >= '2' && character <= '7')
            {
                return static_cast<Int32>(character - '2') + 26;
            }
            return -1;
        }
    };
}
