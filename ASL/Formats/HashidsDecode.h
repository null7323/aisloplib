// ASL/Formats/HashidsDecode.h
// Hashids 风格的整数序列解码
#ifndef ASL_FORMATS_HASHIDSDECODE_H
#define ASL_FORMATS_HASHIDSDECODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Hashids 编码参数。</summary>
    struct HashidsDecodeInfo
    {
        /// <summary>自定义字母表（至少 16 个互不相同的字符，不能含逗号）。</summary>
        String Alphabet = "abcdefghijklmnopqrstuvwxyz012345";
        /// <summary>盐；其长度用于旋转字母表索引，为空表示不旋转。</summary>
        String Salt;
    };

    /// <summary>Hashids 简化编解码器。</summary>
    /// <remarks>
    /// 真实 hashids 还包含抽签、保护字符与拆分洗牌，这里只保留"自定义字母表 + 盐"
    /// 的核心语义：哈希按分隔符切成若干块，每块是字母表进制的大整数，取位时索引按
    /// 盐长度旋转（digit = (字母表下标 + 基数 - 盐长度 % 基数) % 基数）。
    /// </remarks>
    class HashidsDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HashidsDecode() = delete;

        /// <summary>把哈希解码成整数序列。</summary>
        /// <param name="hash">哈希文本。</param>
        /// <param name="alphabet">自定义字母表。</param>
        /// <param name="salt">盐。</param>
        /// <param name="output">调用方数组。</param>
        /// <param name="capacity">数组容量。</param>
        /// <returns>解码出的整数个数；参数非法或含越界字符返回 0。</returns>
        static SizeType Decode(StringView hash, StringView alphabet, StringView salt,
                               UInt64* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0 || !IsValidAlphabet(alphabet)) { return 0; }
            const SizeType radix = alphabet.Length();
            const SizeType rotation = salt.Length() % radix;
            SizeType count = 0;
            SizeType index = 0;
            while (index < hash.Length() && count < capacity)
            {
                UInt64 value = 0;
                SizeType digits = 0;
                while (index < hash.Length() && hash.Data()[index] != ',')
                {
                    const SizeType position = IndexOf(alphabet, hash.Data()[index]);
                    if (position == InvalidIndex) { return 0; }
                    value = value * radix + (position + radix - rotation) % radix;
                    ++digits;
                    ++index;
                }
                if (digits == 0) { return 0; }
                output[count++] = value;
                if (index < hash.Length()) { ++index; }
            }
            return count;
        }

        /// <summary>把整数序列编码成哈希文本（不写结尾 NUL）。</summary>
        /// <param name="values">整数数组。</param>
        /// <param name="count">整数个数。</param>
        /// <param name="alphabet">自定义字母表。</param>
        /// <param name="salt">盐。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入字符数；参数非法或容量不足返回 0。</returns>
        static SizeType Encode(const UInt64* values, SizeType count, StringView alphabet,
                               StringView salt, char* output, SizeType capacity) noexcept
        {
            if (values == nullptr || count == 0 || output == nullptr) { return 0; }
            if (!IsValidAlphabet(alphabet)) { return 0; }
            const SizeType radix = alphabet.Length();
            const SizeType rotation = salt.Length() % radix;
            SizeType written = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (index > 0)
                {
                    if (written >= capacity) { return 0; }
                    output[written++] = ',';
                }
                UInt64 value = values[index];
                char digits[24] = {};
                SizeType length = 0;
                do
                {
                    digits[length++] = alphabet.Data()[(value % radix + rotation) % radix];
                    value /= radix;
                } while (value != 0 && length < 24);
                if (written + length > capacity) { return 0; }
                for (SizeType digit = 0; digit < length; ++digit)
                {
                    output[written++] = digits[length - 1 - digit];
                }
            }
            return written;
        }

        /// <summary>判断字母表是否可用。</summary>
        /// <param name="alphabet">字母表。</param>
        /// <returns>长度不小于 16、字符互不相同且不含逗号返回 true。</returns>
        [[nodiscard]] static bool IsValidAlphabet(StringView alphabet) noexcept
        {
            if (alphabet.Length() < 16) { return false; }
            const SizeType alphabetLength = alphabet.Length();
            for (SizeType index = 0; index < alphabetLength; ++index)
            {
                if (alphabet.Data()[index] == ',') { return false; }
                for (SizeType other = index + 1; other < alphabet.Length(); ++other)
                {
                    if (alphabet.Data()[other] == alphabet.Data()[index]) { return false; }
                }
            }
            return true;
        }

    private:
        /// <summary>在字母表中查找字符，返回下标或 InvalidIndex。</summary>
        /// <param name="alphabet">字母表。</param>
        /// <param name="ch">字符。</param>
        /// <returns>下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType IndexOf(StringView alphabet, char ch) noexcept
        {
            const SizeType alphabetLength = alphabet.Length();
            for (SizeType index = 0; index < alphabetLength; ++index)
            {
                if (alphabet.Data()[index] == ch) { return index; }
            }
            return InvalidIndex;
        }
    };
}
#endif  // ASL_FORMATS_HASHIDSDECODE_H
