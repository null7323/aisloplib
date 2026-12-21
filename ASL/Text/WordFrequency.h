// ============================================================================
//  ASL/Text/WordFrequency.h
//  ASCII 词频统计与 Top-K 排序（按次数降序、单词字典序升序）
// ============================================================================
#ifndef ASL_TEXT_WORDFREQUENCY_H
#define ASL_TEXT_WORDFREQUENCY_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <algorithm>
#include <vector>

namespace ASL::Text
{
    /// <summary>词频条目。</summary>
    struct WordFrequencyEntry
    {
        /// <summary>小写单词。</summary>
        String Word;
        /// <summary>出现次数。</summary>
        SizeType Count = 0;
    };

    /// <summary>词频统计工具（ASCII 字母数字连续串为词）。</summary>
    class WordFrequency final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WordFrequency() = delete;

        /// <summary>统计词频并按次数降序、单词升序排列。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="result">输出条目列表（先清空）。</param>
        /// <returns>不同单词数量。</returns>
        static SizeType Count(StringView text, Collections::List<WordFrequencyEntry>& result)
        {
            result.Clear();
            std::vector<WordFrequencyEntry> entries;
            SizeType index = 0;
            while (index < text.Length())
            {
                const char ch = text[index];
                if (!IsWordChar(ch))
                {
                    ++index;
                    continue;
                }
                String word;
                while (index < text.Length() && IsWordChar(text[index]))
                {
                    char lower = text[index++];
                    if (lower >= 'A' && lower <= 'Z')
                    {
                        lower = static_cast<char>(lower - 'A' + 'a');
                    }
                    word.PushBack(lower);
                }
                bool found = false;
                for (SizeType i = 0; i < entries.size(); ++i)
                {
                    if (entries[i].Word == word)
                    {
                        ++entries[i].Count;
                        found = true;
                        break;
                    }
                }
                if (!found)
                {
                    WordFrequencyEntry entry;
                    entry.Word = word;
                    entry.Count = 1;
                    entries.push_back(std::move(entry));
                }
            }
            std::sort(entries.begin(), entries.end(),
                      [](const WordFrequencyEntry& left, const WordFrequencyEntry& right)
            {
                if (left.Count != right.Count) { return left.Count > right.Count; }
                return left.Word < right.Word;
            });
            for (SizeType i = 0; i < entries.size(); ++i)
            {
                result.PushBack(std::move(entries[i]));
            }
            return result.Count();
        }

        /// <summary>统计并取前 k 个高频词。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="k">最大返回数量。</param>
        /// <param name="result">输出条目列表（先清空）。</param>
        /// <returns>实际返回数量。</returns>
        static SizeType TopK(StringView text, SizeType k,
                             Collections::List<WordFrequencyEntry>& result)
        {
            Collections::List<WordFrequencyEntry> all;
            (void)Count(text, all);
            result.Clear();
            SizeType limit = k < all.Count() ? k : all.Count();
            for (SizeType i = 0; i < limit; ++i)
            {
                result.PushBack(std::move(all[i]));
            }
            return result.Count();
        }

    private:
        /// <summary>是否为 ASCII 字母数字。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>是返回 true。</returns>
        [[nodiscard]] static bool IsWordChar(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                   (ch >= '0' && ch <= '9');
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_WORDFREQUENCY_H
