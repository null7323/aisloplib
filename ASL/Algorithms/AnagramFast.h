// ============================================================================
//  ASL/Algorithms/AnagramFast.h
//  变位词判定与滑动窗口计数：定长计数差分 + 失配数 O(1) 更新
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  拼写检查、词典分组与协议噪声分析常比较两个短串是否字符重排相同，
//  或在长文本中统计模式串的变位词出现次数。每次排序窗口是 O(n log n)；
//  本文件用 256 项计数差分表维护"模式计数减去窗口计数"，并记录非零项
//  个数，窗口每次滑动只更新进出两个字节，O(n + 256) 完成全部统计。
// ============================================================================
#ifndef ASL_ALGORITHMS_ANAGRAMFAST_H
#define ASL_ALGORITHMS_ANAGRAMFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>ASCII 字节变位词判定与滑动匹配工具。</summary>
    class AnagramFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AnagramFast() = delete;

        /// <summary>判断两个字节串是否互为变位词（长度相同且各字节计数相同）。</summary>
        /// <param name="left">第一个串。</param>
        /// <param name="right">第二个串。</param>
        /// <returns>互为变位词返回 true；两个空串返回 true。</returns>
        [[nodiscard]] static bool IsAnagram(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            if (left.Length() == 0) { return true; }
            SizeType difference[256] = {};
            for (SizeType i = 0; i < left.Length(); ++i)
            {
                ++difference[static_cast<unsigned char>(left[i])];
                --difference[static_cast<unsigned char>(right[i])];
            }
            for (SizeType i = 0; i < 256; ++i)
            {
                if (difference[i] != 0) { return false; }
            }
            return true;
        }

        /// <summary>统计模式串的变位词在文本中出现的次数（含重叠）。</summary>
        /// <param name="text">待搜索文本。</param>
        /// <param name="pattern">模式串；空模式返回 0。</param>
        /// <returns>变位词窗口数量；窗口不足时返回 0。</returns>
        [[nodiscard]] static SizeType CountAnagramOccurrences(StringView text,
                                                                StringView pattern) noexcept
        {
            const SizeType window = pattern.Length();
            if (window == 0 || window > text.Length()) { return 0; }
            Int32 difference[256] = {};
            SizeType bad = 0;
            for (SizeType i = 0; i < window; ++i)
            {
                Adjust(difference, bad, static_cast<unsigned char>(pattern[i]), 1);
                Adjust(difference, bad, static_cast<unsigned char>(text[i]), -1);
            }
            SizeType matches = 0;
            if (bad == 0) { ++matches; }
            for (SizeType i = window; i < text.Length(); ++i)
            {
                Adjust(difference, bad,
                       static_cast<unsigned char>(text[i - window]), 1);
                Adjust(difference, bad, static_cast<unsigned char>(text[i]), -1);
                if (bad == 0) { ++matches; }
            }
            return matches;
        }

        /// <summary>判断字节串的字符能否重排成回文（至多一个字节出现奇数次）。</summary>
        /// <param name="text">输入字节串。</param>
        /// <returns>可以重排为回文返回 true。</returns>
        [[nodiscard]] static bool IsPalindromePermutation(StringView text) noexcept
        {
            SizeType counts[256] = {};
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                ++counts[static_cast<unsigned char>(text[i])];
            }
            SizeType odd = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                if ((counts[i] & 1u) != 0) { ++odd; }
            }
            return odd <= 1;
        }

    private:
        static void Adjust(Int32* difference, SizeType& bad, unsigned char value,
                           Int32 delta) noexcept
        {
            const bool wasBad = difference[value] != 0;
            difference[value] += delta;
            const bool isBad = difference[value] != 0;
            if (wasBad != isBad) { bad = isBad ? bad + 1 : bad - 1; }
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_ANAGRAMFAST_H
