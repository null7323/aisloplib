#pragma once

// ============================================================================
//  ASL/Algorithms/Search.h
//  子串搜索
//
//  三种策略，按场景选择：
//    * KmpSearch               —— 最坏 O(n+m)，无回退，适合流式 / 重复搜索
//    * BoyerMooreHorspoolSearch —— 平均 O(n/m)，实践中最快，适合长模式串
//    * RabinKarpSearch         —— 滚动哈希，适合“多模式同时匹配”的场景
//
//  默认入口 Search 会根据模式长度自动挑选：
//    模式 < 4 用朴素（启动开销最小），否则用 Horspool。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Hash.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"

namespace ASL::Algorithms
{
    // ========================================================================
    //  KMP：前缀表（failure function）
    // ========================================================================

    /// <summary>类型 <c>Searching</c>：职责与用法见下列公开成员。</summary>
    class Searching
    {
    public:

        template <typename Iterator>
        /// <summary>构建 KMP 的部分匹配表：table[i] = pattern[0..i] 的最长真前后缀长度</summary>
        /// <param name="patternFirst">其类型与用途由方法签名决定。</param>
        /// <param name="patternLength">其类型与用途由方法签名决定。</param>
        /// <param name="table">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void BuildPrefixTable(Iterator patternFirst, SizeType patternLength, Collections::List<SizeType>& table)
        {
            table.Clear();
            table.Resize(patternLength);
            if (patternLength == 0)
            {
                return;
            }

            table[0] = 0;
            SizeType matched = 0;
            for (SizeType i = 1; i < patternLength; ++i)
            {
                while (matched > 0 && *(patternFirst + static_cast<Pointer>(i)) != *(patternFirst + static_cast<Pointer>(matched)))
                {
                    matched = table[matched - 1];
                }
                if (*(patternFirst + static_cast<Pointer>(i)) == *(patternFirst + static_cast<Pointer>(matched)))
                {
                    ++matched;
                }
                table[i] = matched;
            }
        }

        /// <summary>KMP 搜索：返回首个匹配的起始下标，未找到返回 InvalidIndex</summary>
        template <typename Iterator>
        [[nodiscard]] static inline SizeType KmpSearch(Iterator textFirst, SizeType textLength,
                                            Iterator patternFirst, SizeType patternLength)
        {
            if (patternLength == 0)
            {
                return 0;
            }
            if (patternLength > textLength)
            {
                return InvalidIndex;
            }

            // 短模式前缀表走栈缓冲，避免每次搜索分配 List 与堆内存
            SizeType stackTable[256];
            Collections::List<SizeType> heapTable;
            SizeType* prefixTable = nullptr;
            if (patternLength <= 256)
            {
                prefixTable = stackTable;
            }
            else
            {
                heapTable.Resize(patternLength);
                prefixTable = heapTable.Data();
            }
            prefixTable[0] = 0;
            SizeType matched = 0;
            for (SizeType i = 1; i < patternLength; ++i)
            {
                while (matched > 0 && *(patternFirst + static_cast<Pointer>(i)) != *(patternFirst + static_cast<Pointer>(matched)))
                {
                    matched = prefixTable[matched - 1];
                }
                if (*(patternFirst + static_cast<Pointer>(i)) == *(patternFirst + static_cast<Pointer>(matched)))
                {
                    ++matched;
                }
                prefixTable[i] = matched;
            }

            matched = 0;
            for (SizeType i = 0; i < textLength; ++i)
            {
                while (matched > 0 && *(textFirst + static_cast<Pointer>(i)) != *(patternFirst + static_cast<Pointer>(matched)))
                {
                    matched = prefixTable[matched - 1];
                }
                if (*(textFirst + static_cast<Pointer>(i)) == *(patternFirst + static_cast<Pointer>(matched)))
                {
                    ++matched;
                    if (matched == patternLength)
                    {
                        return i + 1 - patternLength;
                    }
                }
            }
            return InvalidIndex;
        }

        // ========================================================================
        //  Boyer-Moore-Horspool：坏字符规则的简化版，只需一张 256 项的跳转表
        // ========================================================================

        template <typename Iterator>
        /// <summary>构建跳转表：对字节 / 字符值域 [0, 256) 记录“可安全跳过的距离”</summary>
        /// <param name="patternFirst">其类型与用途由方法签名决定。</param>
        /// <param name="patternLength">其类型与用途由方法签名决定。</param>
        /// <param name="shiftTable">其类型与用途由方法签名决定。</param>
        /// <param name="alphabetSize">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void BuildShiftTable(Iterator patternFirst, SizeType patternLength, SizeType* shiftTable, SizeType alphabetSize = 256)
        {
            for (SizeType i = 0; i < alphabetSize; ++i)
            {
                shiftTable[i] = patternLength;
            }
            if (patternLength == 0)
            {
                return;
            }
            // 除最后一个字符外，记录每个字符到末尾的距离
            for (SizeType i = 0; i + 1 < patternLength; ++i)
            {
                SizeType value = static_cast<SizeType>(*(patternFirst + static_cast<Pointer>(i)));
                if (value >= alphabetSize)
                {
                    continue;
                }
                shiftTable[value] = patternLength - 1 - i;
            }
        }

        /// <summary>Horspool 搜索：返回首个匹配的起始下标</summary>
        template <typename Iterator>
        [[nodiscard]] static inline SizeType BoyerMooreHorspoolSearch(Iterator textFirst, SizeType textLength,
                                                           Iterator patternFirst, SizeType patternLength)
        {
            if (patternLength == 0)
            {
                return 0;
            }
            if (patternLength > textLength)
            {
                return InvalidIndex;
            }

            SizeType shiftTable[256];
            BuildShiftTable(patternFirst, patternLength, shiftTable);

            SizeType position = 0;
            SizeType limit = textLength - patternLength;

            while (position <= limit)
            {
                // 从模式串末尾向前比较
                SizeType matched = patternLength;
                while (matched > 0 &&
                       *(textFirst + static_cast<Pointer>(position + matched - 1)) ==
                       *(patternFirst + static_cast<Pointer>(matched - 1)))
                {
                    --matched;
                }
                if (matched == 0)
                {
                    return position;
                }

                SizeType lastValue = static_cast<SizeType>(
                    *(textFirst + static_cast<Pointer>(position + patternLength - 1)));
                SizeType skip = (lastValue < 256) ? shiftTable[lastValue] : patternLength;
                position += (skip == 0) ? 1 : skip;
            }
            return InvalidIndex;
        }

        // ========================================================================
        //  Rabin-Karp：滚动哈希
        // ========================================================================

        /// <summary>滚动哈希搜索：命中后仍会做一次完整比对，避免哈希碰撞导致误报</summary>
        template <typename Iterator>
        [[nodiscard]] static inline SizeType RabinKarpSearch(Iterator textFirst, SizeType textLength,
                                                  Iterator patternFirst, SizeType patternLength,
                                                  SizeType base = 257)
        {
            if (patternLength == 0)
            {
                return 0;
            }
            if (patternLength > textLength)
            {
                return InvalidIndex;
            }

            // 预计算 base^(patternLength-1)（按 2^64 自动回绕）
            UInt64 highestPower = 1;
            for (SizeType i = 0; i + 1 < patternLength; ++i)
            {
                highestPower *= base;
            }

            UInt64 patternHash = 0;
            for (SizeType i = 0; i < patternLength; ++i)
            {
                patternHash = patternHash * base + static_cast<UInt64>(*(patternFirst + static_cast<Pointer>(i)));
            }

            UInt64 windowHash = 0;
            for (SizeType i = 0; i < patternLength; ++i)
            {
                windowHash = windowHash * base + static_cast<UInt64>(*(textFirst + static_cast<Pointer>(i)));
            }

            if (windowHash == patternHash)
            {
                bool reallyEqual = true;
                for (SizeType j = 0; j < patternLength; ++j)
                {
                    if (*(textFirst + static_cast<Pointer>(j)) !=
                        *(patternFirst + static_cast<Pointer>(j)))
                    {
                        reallyEqual = false;
                        break;
                    }
                }
                if (reallyEqual)
                {
                    return 0;
                }
            }

            for (SizeType i = patternLength; i < textLength; ++i)
            {
                UInt64 outgoing = static_cast<UInt64>(*(textFirst + static_cast<Pointer>(i - patternLength)));
                UInt64 incoming = static_cast<UInt64>(*(textFirst + static_cast<Pointer>(i)));
                windowHash = (windowHash - outgoing * highestPower) * base + incoming;

                if (windowHash == patternHash)
                {
                    SizeType start = i + 1 - patternLength;
                    // 哈希相等不代表真相等，逐字符确认
                    bool reallyEqual = true;
                    for (SizeType j = 0; j < patternLength; ++j)
                    {
                        if (*(textFirst + static_cast<Pointer>(start + j)) != *(patternFirst + static_cast<Pointer>(j)))
                        {
                            reallyEqual = false;
                            break;
                        }
                    }
                    if (reallyEqual)
                    {
                        return start;
                    }
                }
            }
            return InvalidIndex;
        }

        /// <summary>朴素搜索：模式很短时启动开销最小</summary>
        template <typename Iterator>
        [[nodiscard]] static inline SizeType NaiveSearch(Iterator textFirst, SizeType textLength,
                                              Iterator patternFirst, SizeType patternLength)
        {
            if (patternLength == 0)
            {
                return 0;
            }
            if (patternLength > textLength)
            {
                return InvalidIndex;
            }

            SizeType limit = textLength - patternLength;
            for (SizeType start = 0; start <= limit; ++start)
            {
                SizeType j = 0;
                while (j < patternLength &&
                       *(textFirst + static_cast<Pointer>(start + j)) == *(patternFirst + static_cast<Pointer>(j)))
                {
                    ++j;
                }
                if (j == patternLength)
                {
                    return start;
                }
            }
            return InvalidIndex;
        }

        /// <summary>默认搜索入口：短模式用朴素，长模式用 Horspool</summary>
        template <typename Iterator>
        [[nodiscard]] static inline SizeType Search(Iterator textFirst, SizeType textLength,
                                         Iterator patternFirst, SizeType patternLength)
        {
            if (patternLength < 4)
            {
                return NaiveSearch(textFirst, textLength, patternFirst, patternLength);
            }
            return BoyerMooreHorspoolSearch(textFirst, textLength, patternFirst, patternLength);
        }

        /// <summary>统计模式串出现次数（允许重叠）</summary>
        template <typename Iterator>
        [[nodiscard]] static inline SizeType CountOccurrences(Iterator textFirst, SizeType textLength,
                                                   Iterator patternFirst, SizeType patternLength)
        {
            if (patternLength == 0 || patternLength > textLength)
            {
                return 0;
            }

            SizeType count = 0;
            SizeType offset = 0;
            while (offset + patternLength <= textLength)
            {
                SizeType found = Search(textFirst + static_cast<Pointer>(offset),
                                    textLength - offset, patternFirst, patternLength);
                if (found == InvalidIndex)
                {
                    break;
                }
                ++count;
                offset += found + 1;   // +1 保证允许重叠匹配
            }
            return count;
        }


    };

}  // namespace ASL::Algorithms
