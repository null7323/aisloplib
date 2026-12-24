// ASL/Text/ReadingTime.h
// 阅读时长估算工具
#ifndef ASL_TEXT_READINGTIME_H
#define ASL_TEXT_READINGTIME_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>阅读时长估算工具工具。</summary>
    class ReadingTime final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReadingTime() = delete;
        /// <summary>统计文本中的单词数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>单词数。</returns>
        [[nodiscard]] static SizeType WordCount(StringView text) noexcept
        {
            SizeType count = 0, index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                while (index < text.Length() && IsSpace(text[index])) { ++index; }
                if (index >= text.Length()) { break; }
                ++count;
                while (index < text.Length() && !IsSpace(text[index])) { ++index; }
            }
            return count;
        }
        /// <summary>统计字符数量（可选是否计入空白）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="includeSpaces">是否计入空白。</param>
        /// <returns>字符数。</returns>
        [[nodiscard]] static SizeType CharacterCount(StringView text, bool includeSpaces = true) noexcept
        {
            if (includeSpaces) { return text.Length(); }
            SizeType count = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (!IsSpace(text[i])) { ++count; }
            }
            return count;
        }
        /// <summary>按词速估算阅读分钟数（向上取整）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="wordsPerMinute">每分钟阅读词数。</param>
        /// <returns>分钟数；无词或词速为 0 返回 0。</returns>
        [[nodiscard]] static UInt32 EstimateMinutes(StringView text, UInt32 wordsPerMinute = 200) noexcept
        {
            if (wordsPerMinute == 0) { return 0; }
            const SizeType words = WordCount(text);
            if (words == 0) { return 0; }
            return static_cast<UInt32>((words + wordsPerMinute - 1) / wordsPerMinute);
        }
        /// <summary>把分钟数格式化为英文文本。</summary>
        /// <param name="minutes">分钟数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(UInt32 minutes, String& output)
        {
            output.Clear();
            char digits[16] = {};
            SizeType count = 0;
            UInt32 value = minutes;
            do { digits[count++] = static_cast<char>('0' + (value % 10u)); value /= 10u; }
            while (value > 0);
            while (count > 0) { output.PushBack(digits[--count]); }
            output.Append(StringView(" min"));
            if (minutes > 1) { output.PushBack('s'); }
            return output.Length();
        }
        /// <summary>按词数与耗时计算每分钟词数。</summary>
        /// <param name="words">词数。</param>
        /// <param name="elapsedMillis">耗时毫秒数。</param>
        /// <returns>每分钟词数；耗时为 0 返回 0。</returns>
        [[nodiscard]] static UInt32 WordsPerMinute(SizeType words, UInt64 elapsedMillis) noexcept
        {
            if (elapsedMillis == 0) { return 0; }
            return static_cast<UInt32>(static_cast<UInt64>(words) * 60000ull / elapsedMillis);
        }
    private:
        /// <summary>是否为 ASCII 空白。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>空白返回 true。</returns>
        [[nodiscard]] static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
        }
    };
}
#endif  // ASL_TEXT_READINGTIME_H
