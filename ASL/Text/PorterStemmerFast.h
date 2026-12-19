// ============================================================================
//  ASL/Text/PorterStemmerFast.h
//  带缓存的 Porter 词干提取：结果与 PorterStemmer 完全一致
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  TextRank、BM25、搜索建议都会对**同一批词**反复取词干：一篇文章里 "running"
//  可能出现几十次，每次都重跑一遍 Porter 状态机（多轮后缀判定 + 字符串改写）
//  是纯浪费。本文件在 PorterStemmer 之上加一层小型 LRU 风格缓存（线性表 +
//  容量上限），并保持**输出逐字节一致**；非 ASCII 词直接原样返回，避免把
//  UTF-8 多字节序列当拉丁字母处理而破坏文本。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * 缓存用线性表而非哈希表：词表通常几十到几百项，避免额外哈希开销；
//  * 容量上限 4096，超出后清空重建（实现简单、避免链表维护）；
//  * 只缓存 ASCII 词；非 ASCII 词不进缓存（避免占用容量）；
//  * CacheHits/CacheSize 暴露给测试与监控，不参与语义。
// ============================================================================
#ifndef ASL_TEXT_PORTERSTEMMERFAST_H
#define ASL_TEXT_PORTERSTEMMERFAST_H

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "PorterStemmer.h"

#include <string>

namespace ASL::Text
{
    /// <summary>带缓存的 Porter 词干提取器。</summary>
    class PorterStemmerFast final
    {
    public:
        /// <summary>缓存容量上限。</summary>
        static constexpr SizeType MaxCacheEntries = 4096;

        /// <summary>清空缓存与计数。</summary>
        void Clear() noexcept
        {
            cache.Clear();
            hits = 0;
            misses = 0;
        }

        /// <summary>命中次数。</summary>
        /// <returns>缓存命中数。</returns>
        [[nodiscard]] SizeType CacheHits() const noexcept { return hits; }

        /// <summary>未命中次数。</summary>
        /// <returns>缓存未命中数。</returns>
        [[nodiscard]] SizeType CacheMisses() const noexcept { return misses; }

        /// <summary>当前缓存条目数。</summary>
        /// <returns>条目数。</returns>
        [[nodiscard]] SizeType CacheSize() const noexcept { return cache.Count(); }

        /// <summary>取词干（带缓存）。</summary>
        /// <param name="word">单词。</param>
        /// <returns>词干；非 ASCII 词原样返回。</returns>
        [[nodiscard]] String Stem(StringView word)
        {
            if (!IsAsciiWord(word))
            {
                return String(word);
            }
            const String key(word);
            for (SizeType index = 0; index < cache.Count(); ++index)
            {
                if (cache[index].Word == key)
                {
                    ++hits;
                    return cache[index].Stem;
                }
            }
            ++misses;
            if (cache.Count() >= MaxCacheEntries) { cache.Clear(); }
            Entry entry;
            entry.Word = key;
            entry.Stem = StemUncached(word);
            cache.PushBack(std::move(entry));
            return cache[cache.Count() - 1].Stem;
        }

        /// <summary>取词干（不走缓存，直接调用 PorterStemmer）。</summary>
        /// <param name="word">单词。</param>
        /// <returns>词干；非 ASCII 词原样返回。</returns>
        [[nodiscard]] static String StemUncached(StringView word)
        {
            if (!IsAsciiWord(word))
            {
                return String(word);
            }
            const std::string source(word.Data(), word.Length());
            const std::string stemmed = PorterStemmer::Stem(source);
            return String(stemmed.c_str());
        }

        /// <summary>是否只含 ASCII 字母（允许结尾撇号与内部连字符由调用方过滤）。</summary>
        /// <param name="word">单词。</param>
        /// <returns>全是 ASCII 字符返回 true（空词返回 false）。</returns>
        [[nodiscard]] static bool IsAsciiWord(StringView word) noexcept
        {
            if (word.IsEmpty()) { return false; }
            for (SizeType index = 0; index < word.Length(); ++index)
            {
                if (static_cast<unsigned char>(word[index]) >= 0x80) { return false; }
            }
            return true;
        }

    private:
        /// <summary>缓存条目。</summary>
        struct Entry
        {
            /// <summary>原词。</summary>
            String Word;
            /// <summary>词干。</summary>
            String Stem;
        };

        /// <summary>缓存表。</summary>
        Collections::List<Entry> cache;
        /// <summary>命中计数。</summary>
        SizeType hits = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses = 0;
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_PORTERSTEMMERFAST_H
