// ============================================================================
//  ASL/Text/WordMetricsFast.h
//  文本度量快速路径：词数 / 行数 / 最长行 / 最长词 / 非重叠出现次数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志摘要、源码统计与文本预览需要在一遍扫描中得到多个度量指标。拆分
//  字符串再逐项统计会产生大量子串对象；本文件直接在字节视图上维护运行
//  状态，统一识别 CRLF/LF/CR 行界与 ASCII 空白分隔的词，零分配完成统计。
// ============================================================================
#ifndef ASL_TEXT_WORDMETRICSFAST_H
#define ASL_TEXT_WORDMETRICSFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>文本词、行与模式出现次数度量工具。</summary>
    class WordMetricsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WordMetricsFast() = delete;

        /// <summary>统计以 ASCII 空白分隔的词个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>词个数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType CountWords(StringView text) noexcept
        {
            SizeType words = 0;
            bool inWord = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (IsSpace(text[i]))
                {
                    inWord = false;
                }
                else if (!inWord)
                {
                    inWord = true;
                    ++words;
                }
            }
            return words;
        }

        /// <summary>统计行数，识别 LF、CRLF 与单独 CR 行界。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>行数；空文本返回 0，结尾换行会多计一个空行。</returns>
        [[nodiscard]] static SizeType CountLines(StringView text) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            SizeType lines = 1;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == '\r')
                {
                    ++lines;
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                }
                else if (text[i] == '\n')
                {
                    ++lines;
                }
            }
            return lines;
        }

        /// <summary>计算最长行的字节长度（不含行界字符）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长行字节数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType MaxLineLength(StringView text) noexcept
        {
            SizeType current = 0;
            SizeType best = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == '\r' || ch == '\n')
                {
                    if (current > best) { best = current; }
                    current = 0;
                    if (ch == '\r' && i + 1 < text.Length() && text[i + 1] == '\n')
                    {
                        ++i;
                    }
                }
                else
                {
                    ++current;
                }
            }
            if (current > best) { best = current; }
            return best;
        }

        /// <summary>计算最长词的字节长度（词以 ASCII 空白分隔）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长词字节数；无词返回 0。</returns>
        [[nodiscard]] static SizeType LongestWordLength(StringView text) noexcept
        {
            SizeType current = 0;
            SizeType best = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (IsSpace(text[i]))
                {
                    if (current > best) { best = current; }
                    current = 0;
                }
                else
                {
                    ++current;
                }
            }
            return current > best ? current : best;
        }

        /// <summary>统计模式在文本中不重叠出现的次数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="pattern">待查找模式；空模式返回 0。</param>
        /// <returns>非重叠出现次数。</returns>
        [[nodiscard]] static SizeType CountOccurrences(StringView text,
                                                         StringView pattern) noexcept
        {
            const SizeType needleLength = pattern.Length();
            if (needleLength == 0 || needleLength > text.Length()) { return 0; }
            SizeType count = 0;
            SizeType pos = 0;
            while (pos + needleLength <= text.Length())
            {
                bool matched = true;
                for (SizeType j = 0; j < needleLength; ++j)
                {
                    if (text[pos + j] != pattern[j])
                    {
                        matched = false;
                        break;
                    }
                }
                if (matched)
                {
                    ++count;
                    pos += needleLength;
                }
                else
                {
                    ++pos;
                }
            }
            return count;
        }

    private:
        [[nodiscard]] static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' ||
                   ch == '\f' || ch == '\v';
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_WORDMETRICSFAST_H
