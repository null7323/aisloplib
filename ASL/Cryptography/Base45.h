#pragma once

// ============================================================================
//  ASL/Cryptography/Base45.h
//  Base45（RFC 9285）—— EU 数码健康码使用的紧凑编码
//
//    * 2 字节 → 3 字符（按小端 45 进制：c0 = n % 45, c1, c2）
//    * 末尾 1 字节 → 2 字符
//    * 字符集 0..9 A..Z 空格 $ % * + - . / :
//
//  测试向量：RFC 9285 第 4 节（"AB" ↔ "BB8"）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Cryptography
{
    /// <summary>Base45 编解码（RFC 9285）。</summary>
    class Base45 final
    {
    public:
        /// <summary>禁用实例化，编码解码都是静态函数。</summary>
        Base45() = delete;

        /// <summary>编码字节序列。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        /// <returns>Base45 文本。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length)
        {
            static const char* alphabet =
                "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:";
            const Byte* bytes = static_cast<const Byte*>(data);
            String result;
            SizeType position = 0;
            while (position + 2 <= length)
            {
                // RFC 9285 §4：首字节为高位 —— n = b0 * 256 + b1
                const UInt32 value = (static_cast<UInt32>(bytes[position]) << 8) |
                                     static_cast<UInt32>(bytes[position + 1]);
                const UInt32 c0 = value % 45u;
                const UInt32 c1 = (value / 45u) % 45u;
                const UInt32 c2 = value / (45u * 45u);
                result.Append(alphabet[c0]);
                result.Append(alphabet[c1]);
                result.Append(alphabet[c2]);
                position += 2;
            }
            if (position < length)
            {
                const UInt32 value = bytes[position];
                const UInt32 c0 = value % 45u;
                const UInt32 c1 = value / 45u;
                result.Append(alphabet[c0]);
                result.Append(alphabet[c1]);
            }
            return result;
        }

        /// <summary>编码字节列表。</summary>
        /// <param name="data">数据列表。</param>
        /// <returns>Base45 文本。</returns>
        [[nodiscard]] static String Encode(const Collections::List<Byte>& data)
        {
            return Encode(data.Data(), data.Count());
        }

        /// <summary>解码 Base45 文本。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="output">输出字节；失败时不修改。</param>
        /// <returns>长度非法 / 字符越界时 false。</returns>
        [[nodiscard]] static bool Decode(const StringView& text, Collections::List<Byte>& output)
        {
            Collections::List<Byte> result;
            const SizeType length = text.Length();
            if (length % 3 == 1)
            {
                return false;   // RFC：合法长度是 3k 或 3k+2 个字符
            }
            SizeType position = 0;
            while (position + 3 <= length)
            {
                Int32 value = 0;
                for (Int32 digit = 2; digit >= 0; --digit)
                {
                    const Int32 index = AlphabetIndex(text[position + static_cast<SizeType>(digit)]);
                    if (index < 0)
                    {
                        return false;
                    }
                    value = value * 45 + index;
                }
                if (value > 0xFFFF)
                {
                    return false;
                }
                result.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
                result.PushBack(static_cast<Byte>(value & 0xFFu));
                position += 3;
            }
            if (position < length)
            {
                // 末尾 2 字符 → 1 字节
                Int32 value = 0;
                for (Int32 digit = 1; digit >= 0; --digit)
                {
                    const Int32 index = AlphabetIndex(text[position + static_cast<SizeType>(digit)]);
                    if (index < 0)
                    {
                        return false;
                    }
                    value = value * 45 + index;
                }
                if (value > 0xFF)
                {
                    return false;
                }
                result.PushBack(static_cast<Byte>(value & 0xFFu));
            }
            output = std::move(result);
            return true;
        }

    private:
        /// <summary>字符 → 字母表下标；非法字符返回 -1。</summary>
        /// <param name="character">输入字符。</param>
        /// <returns>0..44 或 -1。</returns>
        [[nodiscard]] static Int32 AlphabetIndex(char character) noexcept
        {
            if (character >= '0' && character <= '9')
            {
                return character - '0';
            }
            if (character >= 'A' && character <= 'Z')
            {
                return character - 'A' + 10;
            }
            switch (character)
            {
            case ' ': return 36;
            case '$': return 37;
            case '%': return 38;
            case '*': return 39;
            case '+': return 40;
            case '-': return 41;
            case '.': return 42;
            case '/': return 43;
            case ':': return 44;
            default: return -1;
            }
        }
    };
}  // namespace ASL::Cryptography
