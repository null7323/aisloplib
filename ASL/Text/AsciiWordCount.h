// ASL/Text/AsciiWordCount.h
// ASCII 单词计数
#ifndef ASL_TEXT_ASCIIWORDCOUNT_H
#define ASL_TEXT_ASCIIWORDCOUNT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 单词计数工具。</summary>
    class AsciiWordCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AsciiWordCount() = delete;
        /// <summary>统计由 ASCII 空白分隔的非空片段数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>单词数量。</returns>
        [[nodiscard]] static SizeType Count(StringView text)
        {
            SizeType words = 0;
            bool inWord = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                const bool space = ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
                if (!space && !inWord) { ++words; inWord = true; }
                else if (space) { inWord = false; }
            }
            return words;
        }

        public:
        /// <summary>统计 ASCII 空白字符个数（空格与 0x09 到 0x0D）。</summary>
        /// <param name="data">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>空白个数。</returns>
        [[nodiscard]] static SizeType AsciiWhitespaceCount(const char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const unsigned char c = static_cast<unsigned char>(data[i]);
                if (c == 0x20u || (c - 0x09u) <= 0x04u) { ++total; }
            }
            return total;
        }

        /// <summary>统计 ASCII 十进制数字个数。</summary>
        /// <param name="data">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>数字个数。</returns>
        [[nodiscard]] static SizeType AsciiDigitCount(const char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (static_cast<unsigned char>(data[i] - '0') <= 9u) { ++total; }
            }
            return total;
        }

        /// <summary>统计 ASCII 小写字母个数。</summary>
        /// <param name="data">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>小写字母个数。</returns>
        [[nodiscard]] static SizeType AsciiLowerCount(const char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const unsigned char c = static_cast<unsigned char>(data[i]);
                if (static_cast<unsigned char>(c - 'a') <= 25u) { ++total; }
            }
            return total;
        }

        /// <summary>判定字节序列是否全部为 ASCII（非 0x80 以上字节）。</summary>
        /// <param name="data">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>全部为 ASCII 返回 true。</returns>
        [[nodiscard]] static bool IsAllAscii(const char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return true; }
            SizeType index = 0;
            #if ASL_HAS_SSE2
            for (; index + 16 <= length; index += 16)
            {
                const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
                if (_mm_movemask_epi8(block) != 0) { return false; }
            }
            #endif
            for (; index < length; ++index)
            {
                if ((static_cast<unsigned char>(data[index]) & 0x80u) != 0) { return false; }
            }
            return true;
        }

        /// <summary>按 ASCII 字母数字分段统计词数（连续非字母数字视为分隔）。</summary>
        /// <param name="data">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>词数。</returns>
        [[nodiscard]] static SizeType AsciiWordCountInfra(const char* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType count = 0;
            bool inWord = false;
            for (SizeType i = 0; i < length; ++i)
            {
                const unsigned char c = static_cast<unsigned char>(data[i]);
                const bool alnum = (c - '0') <= 9u || (static_cast<unsigned char>((c | 0x20u) - 'a') <= 25u);
                if (alnum && !inWord) { ++count; }
                inWord = alnum;
            }
            return count;
        }

    };
}
#endif  // ASL_TEXT_ASCIIWORDCOUNT_H
