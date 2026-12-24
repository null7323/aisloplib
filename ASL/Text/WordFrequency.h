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
#include <cstddef>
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
            result.Reserve(text.Length());
            std::vector<WordFrequencyEntry> entries;
            Collect(text, entries);
            std::sort(entries.begin(), entries.end(), EntryLess);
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
            result.Clear();
            result.Reserve(text.Length());
            if (k == 0) { return 0; }
            std::vector<WordFrequencyEntry> entries;
            Collect(text, entries);
            const SizeType count = entries.size() < k ? entries.size() : k;
            std::partial_sort(entries.begin(),
                              entries.begin() + static_cast<std::ptrdiff_t>(count),
                              entries.end(), EntryLess);
            for (SizeType i = 0; i < count; ++i)
            {
                result.PushBack(std::move(entries[i]));
            }
            return result.Count();
        }

    private:
        /// <summary>词频排序规则：次数降序、单词字典序升序。</summary>
        /// <param name="left">左条目。</param>
        /// <param name="right">右条目。</param>
        /// <returns>左条目排在前面返回 true。</returns>
        [[nodiscard]] static bool EntryLess(const WordFrequencyEntry& left,
                                            const WordFrequencyEntry& right)
        {
            if (left.Count != right.Count) { return left.Count > right.Count; }
            return left.Word < right.Word;
        }

        /// <summary>提取单词并用开放寻址哈希表累计频次（期望线性时间）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="entries">输出条目数组（先清空）。</param>
        static void Collect(StringView text, std::vector<WordFrequencyEntry>& entries)
        {
            entries.clear();
            std::vector<SizeType> slots;
            String word;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text[index];
                if (!IsWordChar(ch))
                {
                    ++index;
                    continue;
                }
                word.Clear();
                while (index < text.Length() && IsWordChar(text[index]))
                {
                    char lower = text[index++];
                    if (lower >= 'A' && lower <= 'Z')
                    {
                        lower = static_cast<char>(lower - 'A' + 'a');
                    }
                    word.PushBack(lower);
                }
                if ((entries.size() + 1) * 2 > slots.size())
                {
                    Rehash(entries, slots, slots.empty() ? 16 : slots.size() * 2);
                }
                const SizeType mask = slots.size() - 1;
                SizeType slot = static_cast<SizeType>(HashWord(word)) & mask;
                bool found = false;
                while (slots[slot] != 0)
                {
                    const SizeType at = slots[slot] - 1;
                    if (entries[at].Word == word)
                    {
                        ++entries[at].Count;
                        found = true;
                        break;
                    }
                    slot = (slot + 1) & mask;
                }
                if (!found)
                {
                    WordFrequencyEntry entry;
                    entry.Word = word;
                    entry.Count = 1;
                    entries.push_back(std::move(entry));
                    slots[slot] = entries.size();
                }
            }
        }

        /// <summary>重建单词到条目下标的开放寻址表。</summary>
        /// <param name="entries">已有条目数组。</param>
        /// <param name="slots">槽位数组（存下标 + 1，0 表示空）。</param>
        /// <param name="capacity">新容量（2 的幂）。</param>
        static void Rehash(const std::vector<WordFrequencyEntry>& entries,
                           std::vector<SizeType>& slots, SizeType capacity)
        {
            slots.assign(capacity, 0);
            const SizeType mask = capacity - 1;
            const SizeType entriesSize = entries.size();
            for (SizeType i = 0; i < entriesSize; ++i)
            {
                SizeType slot = static_cast<SizeType>(HashWord(entries[i].Word)) & mask;
                while (slots[slot] != 0) { slot = (slot + 1) & mask; }
                slots[slot] = i + 1;
            }
        }

        /// <summary>计算单词的 FNV-1a 64 位哈希。</summary>
        /// <param name="word">单词文本。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt64 HashWord(const String& word) noexcept
        {
            UInt64 hash = 1469598103934665603ull;
            const SizeType wordLength = word.Length();
            for (SizeType i = 0; i < wordLength; ++i)
            {
                hash ^= static_cast<UInt8>(word[i]);
                hash *= 1099511628211ull;
            }
            return hash;
        }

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
