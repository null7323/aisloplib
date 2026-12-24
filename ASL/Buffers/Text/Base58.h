#pragma once

// ============================================================================
//  ASL/Buffers/Text/Base58.h
//  Base58（比特币字母表 + Check 版本）与 Base85（Ascii85 / Z85）
//
//  内容
//  --------------------------------------------------------------------------
//    Base58       —— 省略 0/O/I/l 的 58 进制字母表，比特币地址、IPFS CID、
//                    短链接常用；前导 0x00 字节编码为前导 '1'
//    Base58Check  —— payload + 双 SHA-256 前 4 字节校验（比特币的地址格式）
//    Ascii85      —— Adobe PostScript/PDF 的 4:5 编码，全零组可缩写为 'z'
//    Z85          —— ZeroMQ 的 4:5 编码，长度必须是 4 的倍数
//
//  为什么不用 Base64
//  --------------------------------------------------------------------------
//  Base58 故意剔除了视觉上易混的字符（0 与 O、I 与 l），适合人工抄写；
//  Base85 每个字符携带约 6.4 位，比 Base64 的 6 位更紧凑，PDF 内嵌流常用。
//
//  设计
//  --------------------------------------------------------------------------
//  * Base58 用"大数逐位乘加"实现，不依赖任意精度整数类型；
//  * Base58 的空输入编码为空串，解码空串得到空结果；前导 '1' 与 0x00 一一对应；
//  * Base58Check 的校验是 SHA256(SHA256(payload)) 的前 4 字节，与比特币一致；
//  * Ascii85 编码时不足 4 字节的尾部补零，但只输出 (剩余字节数 + 1) 个字符，
//    解码时按剩余长度截断，因此可以严格往返；
//  * 所有解码器遇到非法字符都返回 false，且不向输出追加部分结果。
//
//  用法
//  --------------------------------------------------------------------------
//      String text = Buffers::Text::Base58::Encode(data, length);
//      String cold = Buffers::Text::Base58::EncodeCheck(data, length);
//
//      Collections::List<Byte> decoded;
//      if (!Buffers::Text::Base58::TryDecodeCheck(cold, decoded)) { ... }
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Cryptography/Hash.h"
#include "../../String.h"

namespace ASL::Buffers::Text
{
    namespace BaseEncodingImplementation
    {
        /// <summary>比特币的 Base58 字母表（不含 0 O I l）。</summary>
        inline constexpr char Base58Alphabet[] =
            "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";

        /// <summary>把字符映射回 Base58 下标，-1 表示非法。</summary>
        /// <param name="value">字符。</param>
        /// <returns>下标或 -1。</returns>
        inline Int32 Base58Index(char value) noexcept
        {
            // 字母表只有 58 项，线性扫描比维护一张 128 项映射表更不容易写错
            for (Int32 index = 0; index < 58; ++index)
            {
                if (Base58Alphabet[index] == value)
                {
                    return index;
                }
            }
            return -1;
        }

        /// <summary>Ascii85 字母表起点字符。</summary>
        inline constexpr char Ascii85First = '!';

        /// <summary>Z85 字母表（ZeroMQ 规范）。</summary>
        inline constexpr char Z85Alphabet[] =
            "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
            ".-:+=^!/*?&<>()[]{}@%$#";

        /// <summary>把字符映射回 Z85 下标，-1 表示非法。</summary>
        /// <param name="value">字符。</param>
        /// <returns>下标或 -1。</returns>
        inline Int32 Z85Index(char value) noexcept
        {
            for (Int32 index = 0; index < 85; ++index)
            {
                if (Z85Alphabet[index] == value)
                {
                    return index;
                }
            }
            return -1;
        }
    }  // namespace BaseEncodingImplementation

    // ========================================================================
    //  Base58
    // ========================================================================
    /// <summary>Base58 编解码（比特币字母表）。</summary>
    class Base58 final
    {
    public:
        /// <summary>编码为 Base58 文本。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>编码结果；输入为空时返回空串。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length)
        {
            if (data == nullptr || length == 0)
            {
                return String();
            }
            const Byte* bytes = static_cast<const Byte*>(data);

            // 统计前导零：它们在 Base58 中变成前导 '1'
            SizeType leadingZeros = 0;
            while (leadingZeros < length && bytes[leadingZeros] == 0)
            {
                ++leadingZeros;
            }

            // digits 是 58 进制的大数，低位在前
            Collections::List<Byte> digits;
            digits.Reserve(length * 138 / 100 + 1);
            for (SizeType index = leadingZeros; index < length; ++index)
            {
                UInt32 carry = bytes[index];
                for (SizeType digit = 0; digit < digits.Count(); ++digit)
                {
                    carry += static_cast<UInt32>(digits[digit]) << 8;
                    digits[digit] = static_cast<Byte>(carry % 58u);
                    carry /= 58u;
                }
                while (carry > 0)
                {
                    digits.PushBack(static_cast<Byte>(carry % 58u));
                    carry /= 58u;
                }
            }

            String result;
            result.Reserve(leadingZeros + digits.Count());
            for (SizeType index = 0; index < leadingZeros; ++index)
            {
                result.PushBack('1');
            }
            for (SizeType index = digits.Count(); index > 0; --index)
            {
                result.PushBack(BaseEncodingImplementation::Base58Alphabet[digits[index - 1]]);
            }
            return result;
        }

        /// <summary>把 Base58 文本解码为字节。</summary>
        /// <param name="text">Base58 文本。</param>
        /// <param name="output">输出列表，成功时被替换。</param>
        /// <returns>含非法字符时 false，且不修改输出。</returns>
        [[nodiscard]] static bool TryDecode(const String& text, Collections::List<Byte>& output)
        {
            const SizeType length = text.Length();
            SizeType leadingOnes = 0;
            while (leadingOnes < length && text[leadingOnes] == '1')
            {
                ++leadingOnes;
            }

            // 大数按 256 进制存放，低位在前
            Collections::List<Byte> bytes;
            bytes.Reserve(length);
            for (SizeType index = leadingOnes; index < length; ++index)
            {
                const Int32 digit = BaseEncodingImplementation::Base58Index(text[index]);
                if (digit < 0)
                {
                    return false;
                }
                UInt32 carry = static_cast<UInt32>(digit);
                for (SizeType position = 0; position < bytes.Count(); ++position)
                {
                    carry += static_cast<UInt32>(bytes[position]) * 58u;
                    bytes[position] = static_cast<Byte>(carry & 0xFFu);
                    carry >>= 8;
                }
                while (carry > 0)
                {
                    bytes.PushBack(static_cast<Byte>(carry & 0xFFu));
                    carry >>= 8;
                }
            }

            Collections::List<Byte> result;
            result.Reserve(leadingOnes + bytes.Count());
            for (SizeType index = 0; index < leadingOnes; ++index)
            {
                result.PushBack(0);
            }
            for (SizeType index = bytes.Count(); index > 0; --index)
            {
                result.PushBack(bytes[index - 1]);
            }
            output = std::move(result);
            return true;
        }

        /// <summary>编码为带双 SHA-256 校验的 Base58Check 文本。</summary>
        /// <param name="data">负载起点。</param>
        /// <param name="length">负载字节数。</param>
        /// <returns>Base58Check 文本。</returns>
        [[nodiscard]] static String EncodeCheck(const void* data, SizeType length)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            Collections::List<Byte> buffer;
            buffer.Reserve(length + 4);
            for (SizeType index = 0; index < length; ++index)
            {
                buffer.PushBack(bytes[index]);
            }

            Byte digest[Cryptography::Sha256::DigestSize] = {};
            {
                Cryptography::Sha256 first;
                first.Update(data, length);
                first.Final(digest);
                Cryptography::Sha256 second;
                second.Update(digest, sizeof(digest));
                second.Final(digest);
            }
            for (SizeType index = 0; index < 4; ++index)
            {
                buffer.PushBack(digest[index]);
            }
            return Encode(buffer.Data(), buffer.Count());
        }

        /// <summary>解码 Base58Check 文本并校验 4 字节校验和。</summary>
        /// <param name="text">Base58Check 文本。</param>
        /// <param name="output">输出负载（不含校验字节）。</param>
        /// <returns>格式非法或校验和不符时 false，且不修改输出。</returns>
        [[nodiscard]] static bool TryDecodeCheck(const String& text, Collections::List<Byte>& output)
        {
            Collections::List<Byte> raw;
            if (!TryDecode(text, raw))
            {
                return false;
            }
            if (raw.Count() < 4)
            {
                return false;
            }
            const SizeType payloadLength = raw.Count() - 4;
            Byte digest[Cryptography::Sha256::DigestSize] = {};
            {
                Cryptography::Sha256 first;
                first.Update(raw.Data(), payloadLength);
                first.Final(digest);
                Cryptography::Sha256 second;
                second.Update(digest, sizeof(digest));
                second.Final(digest);
            }
            for (SizeType index = 0; index < 4; ++index)
            {
                if (digest[index] != raw[payloadLength + index])
                {
                    return false;
                }
            }
            Collections::List<Byte> result;
            result.Reserve(payloadLength);
            for (SizeType index = 0; index < payloadLength; ++index)
            {
                result.PushBack(raw[index]);
            }
            output = std::move(result);
            return true;
        }
    };

    // ========================================================================
    //  Ascii85
    // ========================================================================
    /// <summary>Ascii85（Adobe）编解码。</summary>
    class Ascii85 final
    {
    public:
        /// <summary>编码为 Ascii85 文本。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <param name="useZ">整组全零是否缩写为单个 'z'。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length, bool useZ = true)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            String result;
            if (bytes == nullptr || length == 0)
            {
                return result;
            }
            result.Reserve((length + 3) / 4 * 5);
            const SizeType full = length / 4;
            for (SizeType group = 0; group < full; ++group)
            {
                const UInt32 value = (static_cast<UInt32>(bytes[group * 4]) << 24) |
                                     (static_cast<UInt32>(bytes[group * 4 + 1]) << 16) |
                                     (static_cast<UInt32>(bytes[group * 4 + 2]) << 8) |
                                     static_cast<UInt32>(bytes[group * 4 + 3]);
                if (useZ && value == 0)
                {
                    result.PushBack('z');
                    continue;
                }
                char encoded[5] = {};
                UInt32 remaining = value;
                for (Int32 index = 4; index >= 0; --index)
                {
                    encoded[index] = static_cast<char>(
                        BaseEncodingImplementation::Ascii85First +
                        static_cast<char>(remaining % 85u));
                    remaining /= 85u;
                }
                for (const char character : encoded)
                {
                    result.PushBack(character);
                }
            }
            const SizeType remainder = length - full * 4;
            if (remainder != 0)
            {
                Byte tail[4] = {};
                for (SizeType index = 0; index < remainder; ++index)
                {
                    tail[index] = bytes[full * 4 + index];
                }
                const UInt32 value = (static_cast<UInt32>(tail[0]) << 24) |
                                     (static_cast<UInt32>(tail[1]) << 16) |
                                     (static_cast<UInt32>(tail[2]) << 8) |
                                     static_cast<UInt32>(tail[3]);
                UInt32 remaining = value;
                char encoded[5] = {};
                for (Int32 index = 4; index >= 0; --index)
                {
                    encoded[index] = static_cast<char>(
                        BaseEncodingImplementation::Ascii85First +
                        static_cast<char>(remaining % 85u));
                    remaining /= 85u;
                }
                for (SizeType index = 0; index < remainder + 1; ++index)
                {
                    result.PushBack(encoded[index]);
                }
            }
            return result;
        }

        /// <summary>把 Ascii85 文本解码为字节。</summary>
        /// <param name="text">Ascii85 文本（不含 &lt;~ ~&gt; 包装）。</param>
        /// <param name="output">输出列表。</param>
        /// <returns>含非法字符、组长度非法或数值溢出时 false，且不修改输出。</returns>
        [[nodiscard]] static bool TryDecode(const String& text, Collections::List<Byte>& output)
        {
            Collections::List<Byte> result;
            UInt32 accumulator = 0;
            Int32 count = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char character = text[index];
                if (character == 'z' && count == 0)
                {
                    for (int zero = 0; zero < 4; ++zero)
                    {
                        result.PushBack(0);
                    }
                    continue;
                }
                if (character < BaseEncodingImplementation::Ascii85First || character > 'u')
                {
                    return false;
                }
                accumulator = accumulator * 85u +
                              static_cast<UInt32>(character - BaseEncodingImplementation::Ascii85First);
                ++count;
                if (count == 5)
                {
                    for (Int32 shift = 24; shift >= 0; shift -= 8)
                    {
                        result.PushBack(static_cast<Byte>((accumulator >> shift) & 0xFFu));
                    }
                    accumulator = 0;
                    count = 0;
                }
            }
            if (count == 1)
            {
                return false;  // 单字符尾组无法表示任何完整字节
            }
            if (count > 1)
            {
                // 尾组补 'u'（84）到 5 个字符，再按 count-1 字节截断
                const Int32 original = count;
                while (count < 5)
                {
                    accumulator = accumulator * 85u + 84u;
                    ++count;
                }
                Byte decoded[4] = {};
                for (Int32 shift = 24, offset = 0; shift >= 0; shift -= 8, ++offset)
                {
                    decoded[offset] = static_cast<Byte>((accumulator >> shift) & 0xFFu);
                }
                for (Int32 index = 0; index < original - 1; ++index)
                {
                    result.PushBack(decoded[index]);
                }
            }
            output = std::move(result);
            return true;
        }
    };

    // ========================================================================
    //  Z85
    // ========================================================================
    /// <summary>Z85（ZeroMQ）编解码，要求输入长度为 4 的倍数。</summary>
    class Z85 final
    {
    public:
        /// <summary>编码为 Z85 文本。</summary>
        /// <param name="data">数据起点，长度必须是 4 的倍数。</param>
        /// <param name="length">字节数。</param>
        /// <returns>编码结果；长度不是 4 的倍数时返回空串。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            String result;
            if (bytes == nullptr || length % 4 != 0)
            {
                return result;
            }
            result.Reserve(length / 4 * 5);
            for (SizeType group = 0; group < length / 4; ++group)
            {
                UInt32 value = (static_cast<UInt32>(bytes[group * 4]) << 24) |
                               (static_cast<UInt32>(bytes[group * 4 + 1]) << 16) |
                               (static_cast<UInt32>(bytes[group * 4 + 2]) << 8) |
                               static_cast<UInt32>(bytes[group * 4 + 3]);
                char encoded[5] = {};
                for (Int32 index = 4; index >= 0; --index)
                {
                    encoded[index] = BaseEncodingImplementation::Z85Alphabet[value % 85u];
                    value /= 85u;
                }
                for (const char character : encoded)
                {
                    result.PushBack(character);
                }
            }
            return result;
        }

        /// <summary>把 Z85 文本解码为字节。</summary>
        /// <param name="text">Z85 文本，长度必须是 5 的倍数。</param>
        /// <param name="output">输出列表。</param>
        /// <returns>长度非法、含非法字符或数值溢出时 false，且不修改输出。</returns>
        [[nodiscard]] static bool TryDecode(const String& text, Collections::List<Byte>& output)
        {
            if (text.Length() % 5 != 0)
            {
                return false;
            }
            Collections::List<Byte> result;
            result.Reserve(text.Length() / 5 * 4);
            for (SizeType group = 0; group < text.Length() / 5; ++group)
            {
                UInt64 value = 0;
                for (SizeType index = 0; index < 5; ++index)
                {
                    const Int32 digit = BaseEncodingImplementation::Z85Index(text[group * 5 + index]);
                    if (digit < 0)
                    {
                        return false;
                    }
                    value = value * 85u + static_cast<UInt64>(digit);
                }
                if (value > 0xFFFFFFFFull)
                {
                    return false;  // 超出 32 位可表示范围
                }
                for (Int32 shift = 24; shift >= 0; shift -= 8)
                {
                    result.PushBack(static_cast<Byte>((value >> shift) & 0xFFu));
                }
            }
            output = std::move(result);
            return true;
        }
    };
}  // namespace ASL::Buffers::Text
