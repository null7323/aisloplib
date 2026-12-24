#pragma once

// ============================================================================
//  ASL/Text/BaseEncoding.h
//  进制编码族：Base32（RFC 4648）/ Base58（比特币）/ Base85（Z85）/ basE91
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  这四个编码器原先各占一个头文件（Base32Encoding.h、Base58.h、
//  Base85Encoding.h、Base91.h），合计 540 余行。它们的共同点是「字节序列 ↔
//  可打印字符序列」，而且每个都在内部写了一遍「字符 → 值」的反查。
//
//  合并同时修掉了两处真实缺陷：
//
//  * Base58 / Base85 的 <c>ValueOf</c> 是<b>线性扫描</b>（58 项、85 项），
//    解码时每个字符都要比较几十次，长文本是 O(85n)。改为编译期生成的
//    256 项反查表，解码变成一次数组下标。
//  * Base91 的反查表是「运行时 static + bool 初始化」，多线程首次调用有竞态。
//    改为 constexpr 表，编译期就绪，无初始化、无竞态。
//
//  原文件名保留为转发头。
//
//  选哪种
//  --------------------------------------------------------------------------
//  * 大小写不敏感、要容忍歧义字符 → Base32（字母表 32 个，最宽松）；
//  * 要避免形近字符（0/O、I/l）→ Base58（地址、短标识）；
//  * 要和 ZeroMQ 的 Z85 互通 → Base85（4 字节 → 5 字符，开销 25%）；
//  * 要极致紧凑 → basE91（约 23% 开销，但字母表含引号与反斜杠，不适合手抄）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <array>
#include <string>
#include <vector>

namespace ASL::Text
{
    namespace BaseDetail
    {
        /// <summary>编译期生成「字符 → 值」反查表（-1 表示非法）。</summary>
        /// <param name="alphabet">字母表。</param>
        /// <param name="count">字母表长度（≤ 128）。</param>
        template <SizeType N>
        [[nodiscard]] constexpr std::array<Int8, 128> MakeDecodeTable(
            const char (&alphabet)[N], SizeType count) noexcept
        {
            std::array<Int8, 128> table{};
            for (SizeType i = 0; i < 128; ++i) { table[i] = -1; }
            for (SizeType i = 0; i < count; ++i)
            {
                table[static_cast<unsigned char>(alphabet[i])] = static_cast<Int8>(i);
            }
            return table;
        }
    }  // namespace BaseDetail

    /// <summary>Base32 编解码器（RFC 4648，含 = 填充）。</summary>
    class Base32Encoding final
    {
    private:
        /// <summary>字母表。</summary>
        static constexpr char Alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";

        /// <summary>编译期反查表。</summary>
        inline static constexpr std::array<Int8, 128> DecodeTable =
            BaseDetail::MakeDecodeTable(Alphabet, 32);

        /// <summary>字符到值（接受小写，其余按表）。</summary>
        [[nodiscard]] static Int32 ValueOf(char c) noexcept
        {
            const unsigned char code = static_cast<unsigned char>(c);
            if (code >= 128) { return -1; }
            Int32 value = DecodeTable[code];
            if (value < 0 && c >= 'a' && c <= 'z') { value = c - 'a'; }   // 宽松
            return value;
        }

    public:
        /// <summary>构造 <c>Base32Encoding</c>：按参数初始化实例。</summary>
        Base32Encoding() = delete;

        /// <summary>编码。</summary>
        [[nodiscard]] static String Encode(const std::vector<UInt8>& data)
        {
            String output;
            output.Reserve((data.size() + 4) / 5 * 8);
            SizeType i = 0;
            const SizeType dataSize = data.size();
            while (i < dataSize)
            {
                const SizeType remaining = data.size() - i;
                UInt64 buffer = 0;
                const SizeType chunk = (remaining >= 5) ? 5 : remaining;
                for (SizeType k = 0; k < chunk; ++k)
                {
                    buffer = (buffer << 8) | data[i + k];
                }
                buffer <<= (5 - chunk) * 8;   // 左对齐到 40 位
                const SizeType groups = (chunk == 1) ? 2 : (chunk == 2) ? 4
                    : (chunk == 3) ? 5 : (chunk == 4) ? 7 : 8;
                for (SizeType g = 0; g < groups; ++g)
                {
                    output.Append(Alphabet[(buffer >> (35 - g * 5)) & 0x1F]);
                }
                for (SizeType g = groups; g < 8; ++g) { output.Append('='); }
                i += chunk;
            }
            return output;
        }

        /// <summary>解码。</summary>
        [[nodiscard]] static bool Decode(StringView text, std::vector<UInt8>& output)
        {
            output.clear();
            output.reserve(text.Length() * 5 / 8);
            UInt64 buffer = 0;
            Int32 bits = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char c = text[i];
                if (c == '=') { break; }
                const Int32 value = ValueOf(c);
                if (value < 0) { return false; }
                buffer = (buffer << 5) | static_cast<UInt64>(value);
                bits += 5;
                if (bits >= 8)
                {
                    bits -= 8;
                    output.push_back(static_cast<UInt8>((buffer >> bits) & 0xFF));
                }
            }
            return true;
        }
    };

    /// <summary>Base58 编解码器（比特币字母表）。</summary>
    class Base58 final
    {
    private:
        /// <summary>比特币字母表（去掉 0OIl）。</summary>
        static constexpr char Alphabet[] =
            "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";

        /// <summary>编译期反查表。</summary>
        inline static constexpr std::array<Int8, 128> DecodeTable =
            BaseDetail::MakeDecodeTable(Alphabet, 58);

        /// <summary>字符到值。</summary>
        [[nodiscard]] static Int32 ValueOf(char c) noexcept
        {
            const unsigned char code = static_cast<unsigned char>(c);
            return (code >= 128) ? -1 : DecodeTable[code];
        }

    public:
        /// <summary>构造 <c>Base58</c>：按参数初始化实例。</summary>
        Base58() = delete;

        /// <summary>编码（256 进制 → 58 进制反复除法）。</summary>
        [[nodiscard]] static String Encode(const std::vector<UInt8>& data)
        {
            std::vector<UInt8> digits;   // 低位在前，值 0..57
            digits.reserve(data.size() * 138 / 100 + 1);
            for (const UInt8 byte : data)
            {
                UInt32 carry = byte;
                for (SizeType i = 0; i < digits.size(); ++i)
                {
                    const UInt32 value = digits[i] * 256u + carry;
                    digits[i] = static_cast<UInt8>(value % 58u);
                    carry = value / 58u;
                }
                while (carry > 0)
                {
                    digits.push_back(static_cast<UInt8>(carry % 58u));
                    carry /= 58u;
                }
            }
            String result;
            result.Reserve(data.size() + digits.size());
            for (const UInt8 byte : data)
            {
                if (byte == 0) { result.Append('1'); }
                else { break; }
            }
            for (auto it = digits.rbegin(); it != digits.rend(); ++it)
            {
                result.Append(Alphabet[*it]);
            }
            if (result.IsEmpty()) { result = String("1"); }
            return result;
        }

        /// <summary>解码。</summary>
        [[nodiscard]] static bool Decode(StringView text, std::vector<UInt8>& output)
        {
            output.clear();
            if (text.Length() == 0) { return true; }
            std::vector<UInt8> bytes;   // 低位在前（256 进制）
            bytes.reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const Int32 digit = ValueOf(text[i]);
                if (digit < 0) { return false; }
                UInt32 carry = static_cast<UInt32>(digit);
                for (SizeType k = 0; k < bytes.size(); ++k)
                {
                    const UInt32 value = bytes[k] * 58u + carry;
                    bytes[k] = static_cast<UInt8>(value & 0xFFu);
                    carry = value >> 8;
                }
                while (carry > 0)
                {
                    bytes.push_back(static_cast<UInt8>(carry & 0xFFu));
                    carry >>= 8;
                }
            }
            SizeType leading = 0;
            while (leading < text.Length() && text[leading] == '1') { ++leading; }
            output.assign(leading, 0);
            output.reserve(leading + bytes.size());
            for (auto it = bytes.rbegin(); it != bytes.rend(); ++it)
            {
                output.push_back(*it);
            }
            return true;
        }
    };

    /// <summary>Base85（Z85）编解码器。</summary>
    class Base85Encoding final
    {
    private:
        /// <summary>Z85 字母表。</summary>
        static constexpr char Alphabet[] =
            "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
            ".-:+=^!/*?&<>()[]{}@%$#";

        /// <summary>编译期反查表（原实现是 85 项线性扫描）。</summary>
        inline static constexpr std::array<Int8, 128> DecodeTable =
            BaseDetail::MakeDecodeTable(Alphabet, 85);

        /// <summary>字符到值。</summary>
        [[nodiscard]] static Int32 ValueOf(char c) noexcept
        {
            const unsigned char code = static_cast<unsigned char>(c);
            return (code >= 128) ? -1 : DecodeTable[code];
        }

    public:
        /// <summary>构造 <c>Base85Encoding</c>：按参数初始化实例。</summary>
        Base85Encoding() = delete;

        /// <summary>编码（4 字节 → 5 字符）。</summary>
        [[nodiscard]] static String Encode(const std::vector<UInt8>& data)
        {
            String output;
            output.Reserve((data.size() + 3) / 4 * 5);
            const SizeType dataSize = data.size();
            for (SizeType i = 0; i < dataSize; i += 4)
            {
                UInt32 value = 0;
                for (SizeType k = 0; k < 4; ++k)
                {
                    value <<= 8;
                    if (i + k < data.size()) { value |= data[i + k]; }
                }
                char digits[5];
                for (Int32 d = 4; d >= 0; --d)
                {
                    digits[d] = Alphabet[value % 85];
                    value /= 85;
                }
                for (Int32 d = 0; d < 5; ++d) { output.Append(digits[d]); }
            }
            return output;
        }

        /// <summary>解码（长度必须是 5 的倍数）。</summary>
        [[nodiscard]] static bool Decode(StringView text, std::vector<UInt8>& output)
        {
            output.clear();
            if (text.Length() % 5 != 0) { return false; }
            output.reserve(text.Length() / 5 * 4);
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; i += 5)
            {
                UInt64 value = 0;
                for (SizeType k = 0; k < 5; ++k)
                {
                    const Int32 digit = ValueOf(text[i + k]);
                    if (digit < 0) { return false; }
                    value = value * 85 + static_cast<UInt64>(digit);
                }
                for (Int32 shift = 24; shift >= 0; shift -= 8)
                {
                    output.push_back(static_cast<UInt8>((value >> shift) & 0xFF));
                }
            }
            return true;
        }
    };

    /// <summary>basE91 编解码器。</summary>
    class Base91 final
    {
    public:
        /// <summary>构造 <c>Base91</c>：按参数初始化实例。</summary>
        Base91() = delete;

        /// <summary>编码二进制数据。</summary>
        [[nodiscard]] static bool Encode(const UInt8* data, SizeType size,
                                          std::string& output)
        {
            output.clear();
            if (data == nullptr && size != 0) { return false; }
            output.reserve(size * 9 / 8 + 4);
            const char* alphabet = Alphabet();
            UInt32 accumulator = 0;
            UInt32 bits = 0;
            for (SizeType index = 0; index < size; ++index)
            {
                accumulator |= static_cast<UInt32>(data[index]) << bits;
                bits += 8;
                if (bits > 13)
                {
                    UInt32 value = accumulator & 8191u;
                    if (value > 88u)
                    {
                        accumulator >>= 13;
                        bits -= 13;
                    }
                    else
                    {
                        value = accumulator & 16383u;
                        accumulator >>= 14;
                        bits -= 14;
                    }
                    output += alphabet[value % 91u];
                    output += alphabet[value / 91u];
                }
            }
            if (bits != 0)
            {
                output += alphabet[accumulator % 91u];
                if (bits > 7 || accumulator > 90u)
                {
                    output += alphabet[accumulator / 91u];
                }
            }
            return true;
        }

        /// <summary>编码二进制数据（vector 版本）。</summary>
        [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                          std::string& output)
        {
            return Encode(data.data(), data.size(), output);
        }

        /// <summary>解码文本。</summary>
        [[nodiscard]] static bool Decode(const char* text, SizeType size,
                                          std::vector<UInt8>& output)
        {
            output.clear();
            if (text == nullptr && size != 0) { return false; }
            output.reserve(size * 3 / 4 + 4);
            const std::array<Int8, 128>& table = DecodeTable;
            Int32 value = -1;
            UInt32 accumulator = 0;
            UInt32 bits = 0;
            for (SizeType index = 0; index < size; ++index)
            {
                const unsigned char character =
                    static_cast<unsigned char>(text[index]);
                if (character >= 128 || table[character] < 0)
                {
                    output.clear();
                    return false;
                }
                const UInt32 digit = static_cast<UInt32>(table[character]);
                if (value < 0)
                {
                    value = static_cast<Int32>(digit);
                    continue;
                }
                value += static_cast<Int32>(digit * 91u);
                accumulator |= static_cast<UInt32>(value) << bits;
                bits += (static_cast<UInt32>(value) & 8191u) > 88u ? 13u : 14u;
                while (bits > 7)
                {
                    output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                    accumulator >>= 8;
                    bits -= 8;
                }
                value = -1;
            }
            if (value >= 0)
            {
                accumulator |= static_cast<UInt32>(value) << bits;
                output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
            }
            return true;
        }

        /// <summary>解码字符串。</summary>
        [[nodiscard]] static bool Decode(const std::string& text,
                                          std::vector<UInt8>& output)
        {
            return Decode(text.data(), text.size(), output);
        }

        /// <summary>91 字符编码表。</summary>
        [[nodiscard]] static const char* Alphabet() noexcept
        {
            return "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
                   "0123456789!#$%&()*+,./:;<=>?@[]^_`{|}~\"";
        }

    private:
        /// <summary>编译期反查表（避免运行时 static 初始化的线程竞态）。</summary>
        inline static constexpr std::array<Int8, 128> DecodeTable =
            BaseDetail::MakeDecodeTable(
                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
                "0123456789!#$%&()*+,./:;<=>?@[]^_`{|}~\"",
                91);
    };
}  // namespace ASL::Text
