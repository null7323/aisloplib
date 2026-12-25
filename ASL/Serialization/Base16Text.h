// ASL/Serialization/Base16Text.h
// 16 进制整数文本编解码
#ifndef ASL_SERIALIZATION_BASE16TEXT_H
#define ASL_SERIALIZATION_BASE16TEXT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>16 进制整数文本编解码。</summary>
    class Base16Text final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base16Text() = delete;
        /// <summary>把无符号整数写成 16 进制小写文本。</summary>
        /// <param name="value">输入整数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入字符数；容量不足返回 0。</returns>
        [[nodiscard]] static SizeType Encode(UInt64 value, char* output, SizeType capacity) noexcept
        {
                if (output == nullptr || capacity == 0) { return 0; }
                static const char kAlphabet[] = "0123456789abcdef";
                char reversed[64];
                SizeType count = 0;
                do { reversed[count++] = kAlphabet[value % 16u]; value /= 16u; } while (value != 0);
                if (count > capacity) { return 0; }
                for (SizeType i = 0; i < count; ++i) { output[i] = reversed[count - 1 - i]; }
                return count;
        }
        /// <summary>解析 16 进制文本；空串或非法字符返回 false。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="value">输出整数。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, UInt64& value) noexcept
        {
                value = 0;
                if (text.IsEmpty()) { return false; }
                static const char kAlphabet[] = "0123456789abcdef";
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    SizeType digit = 255;
                    for (SizeType k = 0; k < 16u; ++k) { if (text[i] == kAlphabet[k]) { digit = k; break; } }
                    if (digit >= 16u) { value = 0; return false; }
                    if (value > (0xFFFFFFFFFFFFFFFFull - digit) / 16u) { value = 0; return false; }
                    value = value * 16u + digit;
                }
                return true;
        }
        /// <summary>求 16 进制表示所需字符数（0 返回 1）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>字符数。</returns>
        [[nodiscard]] static SizeType Digits(UInt64 value) noexcept
        {
                SizeType count = 1;
                do { ++count; value /= 16u; } while (value != 0);
                return count - 1;
        }
        /// <summary>判定文本是否全为合法 16 进制数字。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
                UInt64 ignored = 0; return Decode(text, ignored);
        }
    };
}
#endif  // ASL_SERIALIZATION_BASE16TEXT_H
