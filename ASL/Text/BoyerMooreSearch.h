// ============================================================================
//  ASL/Text/BoyerMooreSearch.h
//  Boyer–Moore–Horspool 子串搜索：坏字符跳转 + 尾部优先比较
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Text/StringAlgorithms 与 BasicString::IndexOf 都是**逐位置朴素比较**：
//  在最坏情况下每个起点都要比对整个模式，日志过滤、协议解析、批量替换这类
//  "在一个大文本里反复找固定关键字"的负载会因此变成 O(n·m)。
//  BMH 用一张 256 项的坏字符跳转表，让不匹配时平均一次跳过近 m 个字符，
//  是性价比最高的通用子串搜索优化：实现短、无需预处理文本、常数小。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 跳转表只按模式中前 m-1 个字符建立，尾部字符的跳转默认为 m；
//  * 比较从模式末尾向前，遇到不匹配立刻用**文本当前窗口最后一个字符**查表；
//  * 统计结构记录字符比较次数与窗口数，便于测试证明"确实少比了"；
//  * 空模式、模式比文本长、起点越界都返回 InvalidIndex，不抛异常。
// ============================================================================
#ifndef ASL_TEXT_BOYERMOORESEARCH_H
#define ASL_TEXT_BOYERMOORESEARCH_H

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>一次匹配的位置与长度。</summary>
    struct BoyerMooreMatch
    {
        /// <summary>匹配起始下标（字节）。</summary>
        SizeType Index = 0;
        /// <summary>匹配长度（等于模式长度）。</summary>
        SizeType Length = 0;
    };

    /// <summary>搜索过程的统计信息（用于证明跳转确实生效）。</summary>
    struct BoyerMooreStats
    {
        /// <summary>字符比较次数。</summary>
        SizeType Comparisons = 0;
        /// <summary>尝试过的窗口数。</summary>
        SizeType Windows = 0;
        /// <summary>命中次数。</summary>
        SizeType Matches = 0;
    };

    /// <summary>BMH 子串搜索。</summary>
    class BoyerMooreSearch final
    {
    public:
        /// <summary>字母表大小（按字节）。</summary>
        static constexpr SizeType AlphabetSize = 256;

        /// <summary>静态类，禁止实例化。</summary>
        BoyerMooreSearch() = delete;

        /// <summary>建立坏字符跳转表。</summary>
        /// <param name="pattern">模式。</param>
        /// <param name="shift">输出：256 项跳转距离。</param>
        static void BuildShiftTable(StringView pattern, SizeType (&shift)[AlphabetSize])
        {
            const SizeType length = pattern.Length();
            for (SizeType index = 0; index < AlphabetSize; ++index)
            {
                shift[index] = length == 0 ? 1 : length;
            }
            if (length == 0) { return; }
            // 最后一个字符不参与建表：它的默认跳转就是 length
            for (SizeType index = 0; index + 1 < length; ++index)
            {
                shift[static_cast<unsigned char>(pattern[index])] = length - 1 - index;
            }
        }

        /// <summary>查找首次出现位置。</summary>
        /// <param name="text">被搜索文本。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="start">起始下标。</param>
        /// <param name="stats">可选统计输出。</param>
        /// <returns>匹配下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Find(StringView text, StringView pattern,
                                           SizeType start = 0,
                                           BoyerMooreStats* stats = nullptr)
        {
            SizeType shift[AlphabetSize];
            BuildShiftTable(pattern, shift);
            return FindWithShift(text, pattern, shift, start, stats);
        }

        /// <summary>查找全部匹配（不重叠，按出现顺序）。</summary>
        /// <param name="text">被搜索文本。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="matches">输出列表（会先清空）。</param>
        /// <param name="start">起始下标。</param>
        /// <param name="limit">最多返回个数；InvalidIndex 表示不限。</param>
        static void FindAll(StringView text, StringView pattern,
                            Collections::List<BoyerMooreMatch>& matches,
                            SizeType start = 0, SizeType limit = InvalidIndex)
        {
            matches.Clear();
            matches.Reserve(pattern.Length());
            const SizeType patternLength = pattern.Length();
            if (patternLength == 0) { return; }
            SizeType shift[AlphabetSize];
            BuildShiftTable(pattern, shift);
            SizeType position = start;
            while (limit == InvalidIndex || matches.Count() < limit)
            {
                const SizeType found = FindWithShift(text, pattern, shift, position, nullptr);
                if (found == InvalidIndex) { break; }
                BoyerMooreMatch match;
                match.Index = found;
                match.Length = patternLength;
                matches.PushBack(match);
                position = found + patternLength;
            }
        }

        /// <summary>统计匹配次数。</summary>
        /// <param name="text">被搜索文本。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="overlapping">是否允许重叠计数。</param>
        /// <returns>匹配次数。</returns>
        [[nodiscard]] static SizeType Count(StringView text, StringView pattern,
                                            bool overlapping = false)
        {
            const SizeType patternLength = pattern.Length();
            if (patternLength == 0) { return 0; }
            SizeType shift[AlphabetSize];
            BuildShiftTable(pattern, shift);
            SizeType total = 0;
            SizeType position = 0;
            while (true)
            {
                const SizeType found = FindWithShift(text, pattern, shift, position, nullptr);
                if (found == InvalidIndex) { break; }
                ++total;
                position = found + (overlapping ? 1 : patternLength);
                if (position > text.Length()) { break; }
            }
            return total;
        }

        /// <summary>朴素搜索（仅用于对拍与基线比较）。</summary>
        /// <param name="text">被搜索文本。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="start">起始下标。</param>
        /// <param name="comparisons">可选：输出字符比较次数。</param>
        /// <returns>匹配下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindNaive(StringView text, StringView pattern,
                                                 SizeType start = 0,
                                                 SizeType* comparisons = nullptr)
        {
            const SizeType textLength = text.Length();
            const SizeType patternLength = pattern.Length();
            SizeType total = 0;
            if (patternLength == 0 || textLength < patternLength) { return InvalidIndex; }
            SizeType position = start;
            while (position + patternLength <= textLength)
            {
                SizeType index = 0;
                while (index < patternLength)
                {
                    ++total;
                    if (text[position + index] != pattern[index]) { break; }
                    ++index;
                }
                if (index == patternLength)
                {
                    if (comparisons != nullptr) { *comparisons = total; }
                    return position;
                }
                ++position;
            }
            if (comparisons != nullptr) { *comparisons = total; }
            return InvalidIndex;
        }

    private:
        /// <summary>用已建好的跳转表执行搜索。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="shift">跳转表。</param>
        /// <param name="start">起始下标。</param>
        /// <param name="stats">可选统计。</param>
        /// <returns>匹配下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindWithShift(StringView text, StringView pattern,
                                                     const SizeType (&shift)[AlphabetSize],
                                                     SizeType start,
                                                     BoyerMooreStats* stats)
        {
            const SizeType textLength = text.Length();
            const SizeType patternLength = pattern.Length();
            if (patternLength == 0 || textLength < patternLength ||
                start > textLength - patternLength)
            {
                return InvalidIndex;
            }
            SizeType position = start;
            const SizeType last = patternLength - 1;
            while (position + patternLength <= textLength)
            {
                if (stats != nullptr) { ++stats->Windows; }
                SizeType index = patternLength;
                while (index > 0)
                {
                    if (stats != nullptr) { ++stats->Comparisons; }
                    if (text[position + index - 1] != pattern[index - 1]) { break; }
                    --index;
                }
                if (index == 0)
                {
                    if (stats != nullptr) { ++stats->Matches; }
                    return position;
                }
                SizeType advance =
                    shift[static_cast<unsigned char>(text[position + last])];
                if (advance == 0) { advance = 1; }
                position += advance;
            }
            return InvalidIndex;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_BOYERMOORESEARCH_H
