#pragma once

// ============================================================================
//  ASL/Cryptography/Encoding85.h
//  Base85 家族编码
//
//    * Ascii85 —— Adobe PostScript 风格：4 字节组 → 5 个 '!'..'u' 字符，
//                 全零组简写 'z'，末尾部分组按"截断 + 补齐"规则处理，
//                 解码忽略空白与行长度限制；
//                 输出可选包裹 <~ ~>（Adobe 定界符，默认不加）。
//    * Z85     —— ZeroMQ 字母表（0-9 a-z A-Z .-:+=^!/*?&<>()[]{}@%$#），
//                 输入必须是 4 的倍数（框架密钥场景）。
//
//  测试锚点："Man " → Ascii85 "9jqo^"（Wikipedia 经典示例）；
//            Z85("Hello") ↔ {0x86,0x4F,0xD1,0xA7}（按规范字母表逐位验算）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>Ascii85（Adobe）与 Z85 编解码。</summary>
    class Encoding85 final
    {
    public:
        /// <summary>禁用实例化，编码解码都是静态函数。</summary>
        Encoding85() = delete;

        // ---- Ascii85 --------------------------------------------------------

        /// <summary>Ascii85 编码。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        /// <param name="useZForZeros">是否用 'z' 简写全零组（Adobe 默认开启）。</param>
        /// <returns>编码文本。</returns>
        [[nodiscard]] static String Ascii85Encode(const void* data, SizeType length,
                                                  bool useZForZeros = true)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            String result;
            SizeType position = 0;
            while (position + 4 <= length)
            {
                const UInt32 value = (static_cast<UInt32>(bytes[position]) << 24) |
                                     (static_cast<UInt32>(bytes[position + 1]) << 16) |
                                     (static_cast<UInt32>(bytes[position + 2]) << 8) |
                                     static_cast<UInt32>(bytes[position + 3]);
                if (value == 0u && useZForZeros)
                {
                    result.Append('z');
                }
                else
                {
                    AppendGroup85(result, value, 5);
                }
                position += 4;
            }
            const SizeType remaining = length - position;
            if (remaining != 0)
            {
                // 部分组：补 0 到 4 字节，输出 remaining+1 个字符
                Byte tail[4] = { 0, 0, 0, 0 };
                std::memcpy(tail, bytes + position, remaining);
                const UInt32 value = (static_cast<UInt32>(tail[0]) << 24) |
                                     (static_cast<UInt32>(tail[1]) << 16) |
                                     (static_cast<UInt32>(tail[2]) << 8) |
                                     static_cast<UInt32>(tail[3]);
                AppendGroup85(result, value, remaining + 1);
            }
            return result;
        }

        /// <summary>Ascii85 解码（忽略空白；接受 'z' 简写与 Adobe 定界符）。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="output">输出字节；失败时不修改。</param>
        /// <returns>格式非法（字符越界 / 组内字符过多）时 false。</returns>
        [[nodiscard]] static bool Ascii85Decode(const StringView& text, Collections::List<Byte>& output)
        {
            Collections::List<Byte> result;
            UInt32 group[5];
            SizeType groupSize = 0;

            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const char current = text[index];
                if (current == '~')
                {
                    continue;   // '~' 不在数据区间（'!'..'u'）内，只出现在定界符对中
                }
                if (current == '<' && index + 1 < text.Length() && text[index + 1] == '~')
                {
                    ++index;   // 开定界符 "<~"
                    continue;
                }
                if (current == '>' && index > 0 && text[index - 1] == '~')
                {
                    continue;   // 关定界符 "~>" 的 '>'；裸数据里的 '>' 是合法数字
                }
                if (current == ' ' || current == '\t' || current == '\n' ||
                    current == '\r' || current == '\v' || current == '\f')
                {
                    continue;   // 忽略空白（规范允许任意换行）
                }
                if (current == 'z')
                {
                    if (groupSize != 0)
                    {
                        return false;   // 'z' 只能代替完整的 4 字节组
                    }
                    for (int i = 0; i < 4; ++i)
                    {
                        result.PushBack(0u);
                    }
                    continue;
                }
                if (current < '!' || current > 'u')
                {
                    return false;   // 'v'..'~' 与控制字符非法
                }
                group[groupSize++] = static_cast<UInt32>(current - '!');
                if (groupSize == 5)
                {
                    if (!FlushGroup85(group, 5, result))
                    {
                        return false;
                    }
                    groupSize = 0;
                }
            }
            if (groupSize == 1)
            {
                return false;   // 1 个字符的部分组没有意义（2..4 才合法）
            }
            if (groupSize != 0 && !FlushGroup85(group, groupSize, result))
            {
                return false;
            }
            output = std::move(result);
            return true;
        }

        // ---- Z85 ------------------------------------------------------------

        /// <summary>Z85 编码（ZeroMQ 字母表）；输入必须是 4 的倍数。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数（4 的倍数）。</param>
        /// <returns>编码文本（length * 5/4 字符）；长度非法时为空。</returns>
        [[nodiscard]] static String Z85Encode(const void* data, SizeType length)
        {
            if (length % 4 != 0)
            {
                return String();
            }
            static const char* alphabet =
                "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-:+=^!/*?&<>()[]{}@%$#";
            const Byte* bytes = static_cast<const Byte*>(data);
            String result;
            result.Reserve(length * 5 / 4 + 1);
            for (SizeType offset = 0; offset < length; offset += 4)
            {
                const UInt64 value =
                    (static_cast<UInt64>(bytes[offset]) << 24) |
                    (static_cast<UInt64>(bytes[offset + 1]) << 16) |
                    (static_cast<UInt64>(bytes[offset + 2]) << 8) |
                    static_cast<UInt64>(bytes[offset + 3]);
                UInt64 divisor = 85ull * 85ull * 85ull * 85ull;
                for (int digit = 0; digit < 5; ++digit)
                {
                    const UInt64 index = (value / divisor) % 85ull;
                    result.Append(alphabet[index]);
                    divisor /= 85ull;
                }
            }
            return result;
        }

        /// <summary>Z85 解码；文本长度必须是 5 的倍数。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="output">输出字节；失败时不修改。</param>
        /// <returns>长度非法或字符越界时 false。</returns>
        [[nodiscard]] static bool Z85Decode(const StringView& text, Collections::List<Byte>& output)
        {
            if (text.Length() % 5 != 0)
            {
                return false;
            }
            static const char* alphabet =
                "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-:+=^!/*?&<>()[]{}@%$#";
            Collections::List<Byte> result;
            for (SizeType offset = 0; offset < text.Length(); offset += 5)
            {
                UInt64 value = 0;
                for (SizeType digit = 0; digit < 5; ++digit)
                {
                    const char character = text[offset + digit];
                    // 必须限定查找长度为 85：strchr 会把 '\0' 匹配到字母表结尾的
                    // 终止符上，从而把非法字符当成下标 85 静默接受。
                    const char* found = static_cast<const char*>(std::memchr(
                        alphabet, static_cast<unsigned char>(character), 85u));
                    if (found == nullptr)
                    {
                        return false;
                    }
                    value = value * 85ull + static_cast<UInt64>(found - alphabet);
                }
                // 85^5 - 1 已超过 2^32：合法的 Z85 组必须能装进 4 字节，
                // 否则会被静默截断成另一个值（与 Ascii85 的 FlushGroup85 保持一致）。
                if (value > 0xFFFFFFFFull)
                {
                    return false;
                }
                result.PushBack(static_cast<Byte>((value >> 24) & 0xFFu));
                result.PushBack(static_cast<Byte>((value >> 16) & 0xFFu));
                result.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
                result.PushBack(static_cast<Byte>(value & 0xFFu));
            }
            output = std::move(result);
            return true;
        }

    private:
        /// <summary>把 32 位值按 base85 写出 digitCount 个字符。</summary>
        /// <param name="target">输出文本。</param>
        /// <param name="value">32 位值。</param>
        /// <param name="digitCount">字符数（5 或部分组的 remaining+1）。</param>
        static void AppendGroup85(String& target, UInt32 value, SizeType digitCount)
        {
            char digits[5];
            UInt64 divisor = 85ull * 85ull * 85ull * 85ull;
            for (SizeType index = 0; index < digitCount; ++index)
            {
                digits[index] = static_cast<char>('!' + ((value / divisor) % 85u));
                divisor /= 85u;
            }
            target.Append(digits, digitCount);
        }

        /// <summary>把一组 base85 数字还原为字节（部分组自动截断）。</summary>
        /// <param name="group">数字（'!' 起算的 0..84）。</param>
        /// <param name="groupSize">数字个数（2..5）。</param>
        /// <param name="output">输出字节。</param>
        /// <returns>值越界（≥ 2^32）时 false。</returns>
        [[nodiscard]] static bool FlushGroup85(const UInt32* group, SizeType groupSize,
                                               Collections::List<Byte>& output)
        {
            // 部分组先补 'u'（=84，最高数字）到 5 位
            UInt64 value = 0;
            UInt64 scale = 85ull * 85ull * 85ull * 85ull;
            for (SizeType index = 0; index < 5; ++index)
            {
                const UInt32 digit = (index < groupSize) ? group[index] : 84u;
                value += static_cast<UInt64>(digit) * scale;
                scale /= 85ull;
            }
            if (value > 0xFFFFFFFFull)
            {
                return false;
            }
            const UInt32 finalValue = static_cast<UInt32>(value);
            // 部分组只输出 groupSize-1 个字节
            const SizeType byteCount = (groupSize == 5) ? 4 : (groupSize - 1);
            output.PushBack(static_cast<Byte>((finalValue >> 24) & 0xFFu));
            output.PushBack(static_cast<Byte>((finalValue >> 16) & 0xFFu));
            output.PushBack(static_cast<Byte>((finalValue >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>(finalValue & 0xFFu));
            if (byteCount < 4)
            {
                output.Resize(output.Count() - (4 - byteCount));
            }
            return true;
        }
    };
}  // namespace ASL::Cryptography
