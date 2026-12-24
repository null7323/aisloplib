// ASL/Formats/SqidsCodec.h
// Sqids 风格的整数序列编解码
#ifndef ASL_FORMATS_SQIDSCODEC_H
#define ASL_FORMATS_SQIDSCODEC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Sqids 编码参数。</summary>
    struct SqidsCodecInfo
    {
        /// <summary>字母表（默认 36 个字符，至少 2 个）。</summary>
        String Alphabet = "abcdefghijklmnopqrstuvwxyz0123456789";
    };

    /// <summary>Sqids 简化编解码器。</summary>
    /// <remarks>
    /// 真实 sqids 会用前一个数值洗牌字母表并插入保护字符，这里只保留"字母表进制 +
    /// 逗号分隔"的核心语义：每个整数按字母表进制写成一个块，块间以分隔符连接，
    /// 解码时逐块回读。数值 0 编码为字母表首字符。
    /// </remarks>
    class SqidsCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SqidsCodec() = delete;

        /// <summary>默认字母表。</summary>
        static constexpr const char* DefaultAlphabet = "abcdefghijklmnopqrstuvwxyz0123456789";

        /// <summary>把整数序列编码成文本（不写结尾 NUL）。</summary>
        /// <param name="values">整数数组。</param>
        /// <param name="count">整数个数。</param>
        /// <param name="alphabet">字母表。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入字符数；参数非法或容量不足返回 0。</returns>
        static SizeType Encode(const UInt64* values, SizeType count, StringView alphabet,
                               char* output, SizeType capacity) noexcept
        {
            if (values == nullptr || count == 0 || output == nullptr) { return 0; }
            const SizeType radix = alphabet.Length();
            if (radix < 2) { return 0; }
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
                    digits[length++] = alphabet.Data()[value % radix];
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

        /// <summary>把文本解码成整数序列。</summary>
        /// <param name="text">文本。</param>
        /// <param name="alphabet">字母表。</param>
        /// <param name="output">调用方数组。</param>
        /// <param name="capacity">数组容量。</param>
        /// <returns>解码出的整数个数；含越界字符返回 0。</returns>
        static SizeType Decode(StringView text, StringView alphabet, UInt64* output,
                               SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0) { return 0; }
            const SizeType radix = alphabet.Length();
            if (radix < 2) { return 0; }
            SizeType count = 0;
            SizeType index = 0;
            while (index < text.Length() && count < capacity)
            {
                UInt64 value = 0;
                SizeType digits = 0;
                while (index < text.Length() && text.Data()[index] != ',')
                {
                    const SizeType position = IndexOf(alphabet, text.Data()[index]);
                    if (position == InvalidIndex) { return 0; }
                    value = value * radix + position;
                    ++digits;
                    ++index;
                }
                if (digits == 0) { return 0; }
                output[count++] = value;
                if (index < text.Length()) { ++index; }
            }
            return count;
        }

        /// <summary>判断字符是否属于默认字母表。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>属于返回 true。</returns>
        [[nodiscard]] static bool IsDefaultAlphabetChar(char ch) noexcept
        {
            for (SizeType index = 0; DefaultAlphabet[index] != '\0'; ++index)
            {
                if (DefaultAlphabet[index] == ch) { return true; }
            }
            return false;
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
#endif  // ASL_FORMATS_SQIDSCODEC_H
