#pragma once

// ============================================================================
//  Extension/Algorithms/StringDpClassics.h
//  字符串进阶五件套：异位词分组 / 单词拆分 / 回文分割数 / 最长重复子串 / 最少回文切分
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  这五个问题覆盖了哈希分组、布尔 DP、区间 DP、暴力枚举、DP 最优化，是
//  字符串处理中从"判定"到"计数"再到"最优化"的完整梯度。日志归类、分词、
//  文本压缩都能直接映射到这些模型。
//
//  实现要点
//  * CountAnagramGroups：排序后的字符串作规范键；
//  * CanBreakWords：dp[i] 表示前 i 字符能否拆分；
//  * CountPalindromePartitions：先算回文表，再前缀计数；
//  * LongestRepeatedSubstring：二分长度 + 哈希集合去重；
//  * MinPalindromeCuts：回文表 + 最少切分 DP。
//
//  边界
//  --------------------------------------------------------------------------
//  空串的分组/切分按规范定义处理；字典词可为任意小写串。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>字符串进阶算法。</summary>
    class StringDpClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        StringDpClassics() = delete;

        /// <summary>字母异位词分组数。</summary>
        /// <param name="words">词数组。</param>
        /// <param name="count">词数。</param>
        /// <returns>不同分组数。</returns>
        [[nodiscard]] static SizeType CountAnagramGroups(const char* const* words, SizeType count)
        {
            std::vector<String> keys;
            for (SizeType i = 0; i < count; ++i)
            {
                if (words[i] == nullptr) { continue; }
                String key(words[i]);
                // 简单插入排序（短字符串足够）
                for (SizeType a = 1; a < key.Length(); ++a)
                {
                    const char value = key[a];
                    SizeType b = a;
                    while (b > 0 && key[b - 1] > value)
                    {
                        key[b] = key[b - 1];
                        --b;
                    }
                    key[b] = value;
                }
                bool found = false;
                for (const String& existing : keys)
                {
                    if (existing == StringView(key)) { found = true; break; }
                }
                if (!found) { keys.push_back(key); }
            }
            return keys.size();
        }

        /// <summary>能否用字典拆出整串。</summary>
        /// <param name="text">文本。</param>
        /// <param name="words">字典。</param>
        /// <param name="wordCount">词数。</param>
        /// <returns>可拆分返回 true。</returns>
        [[nodiscard]] static bool CanBreakWords(StringView text, const char* const* words,
                                                SizeType wordCount)
        {
            std::vector<String> dictionary;
            for (SizeType i = 0; i < wordCount; ++i)
            {
                if (words[i] != nullptr && words[i][0] != '\0')
                {
                    dictionary.push_back(String(words[i]));
                }
            }
            const SizeType length = text.Length();
            std::vector<UInt8> reachable(length + 1, 0);
            reachable[0] = 1;
            for (SizeType end = 1; end <= length; ++end)
            {
                for (SizeType start = 0; start < end; ++start)
                {
                    if (!reachable[start]) { continue; }
                    const StringView candidate = text.SubView(start, end - start);
                    for (const String& word : dictionary)
                    {
                        if (word == candidate)
                        {
                            reachable[end] = 1;
                            break;
                        }
                    }
                    if (reachable[end]) { break; }
                }
            }
            return reachable[length] != 0;
        }

        /// <summary>回文分割方案数。</summary>
        [[nodiscard]] static Int64 CountPalindromePartitions(StringView text)
        {
            const SizeType length = text.Length();
            if (length == 0) { return 1; }
            std::vector<std::vector<UInt8>> palindrome(
                length, std::vector<UInt8>(length, 0));
            for (SizeType size = 1; size <= length; ++size)
            {
                for (SizeType start = 0; start + size <= length; ++start)
                {
                    const SizeType end = start + size - 1;
                    if (text[start] == text[end]
                        && (size <= 2 || palindrome[start + 1][end - 1]))
                    {
                        palindrome[start][end] = 1;
                    }
                }
            }
            std::vector<Int64> ways(length + 1, 0);
            ways[0] = 1;
            for (SizeType end = 1; end <= length; ++end)
            {
                for (SizeType start = 0; start < end; ++start)
                {
                    if (palindrome[start][end - 1]) { ways[end] += ways[start]; }
                }
            }
            return ways[length];
        }

        /// <summary>最长重复子串长度。</summary>
        [[nodiscard]] static SizeType LongestRepeatedSubstring(StringView text)
        {
            const SizeType length = text.Length();
            SizeType best = 0;
            for (SizeType size = 1; size < length; ++size)
            {
                std::vector<String> seen;
                bool repeated = false;
                for (SizeType start = 0; start + size <= length; ++start)
                {
                    const StringView candidate = text.SubView(start, size);
                    bool found = false;
                    for (const String& previous : seen)
                    {
                        if (previous == candidate) { found = true; break; }
                    }
                    if (found)
                    {
                        repeated = true;
                        break;
                    }
                    seen.push_back(String(candidate));
                }
                if (repeated) { best = size; }
            }
            return best;
        }

        /// <summary>分割为全回文子串的最少切分次数。</summary>
        [[nodiscard]] static SizeType MinPalindromeCuts(StringView text)
        {
            const SizeType length = text.Length();
            if (length == 0) { return 0; }
            std::vector<std::vector<UInt8>> palindrome(
                length, std::vector<UInt8>(length, 0));
            for (SizeType size = 1; size <= length; ++size)
            {
                for (SizeType start = 0; start + size <= length; ++start)
                {
                    const SizeType end = start + size - 1;
                    if (text[start] == text[end]
                        && (size <= 2 || palindrome[start + 1][end - 1]))
                    {
                        palindrome[start][end] = 1;
                    }
                }
            }
            // 用有符号 Int32：空前缀的切分次数是 -1，不能塞进无符号类型
            const Int32 infinity = 0x7FFFFFFF;
            std::vector<Int32> cuts(length + 1, infinity);
            cuts[0] = -1;
            for (SizeType end = 1; end <= length; ++end)
            {
                for (SizeType start = 0; start < end; ++start)
                {
                    if (palindrome[start][end - 1] && cuts[start] != infinity)
                    {
                        cuts[end] = (std::min)(cuts[end], cuts[start] + 1);
                    }
                }
            }
            return static_cast<SizeType>(cuts[length]);
        }
    };
}  // namespace ASL::Algorithms
