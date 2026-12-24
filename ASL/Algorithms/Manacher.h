#pragma once

// ============================================================================
//  ASL/Algorithms/Manacher.h
//  Manacher 回文半径与最长回文子串（线性时间）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Text/StringAlgorithms.h 有通用的字符串算法，但没有"最长回文子串"：朴素中心扩展
//  是 O(n²)，对长文本（日志、DNA 片段）不可用。Manacher 用镜像对称与最右回文边界
//  把奇数/偶数长度回文统一到一次 O(n) 扫描里。
//
//  输出约定
//  --------------------------------------------------------------------------
//  * OddRadius[i] = 以 i 为中心、长度为奇数的回文半径，含中心：
//    回文覆盖 [i - r + 1, i + r - 1]，长度为 2r - 1；
//  * EvenRadius[i] = 以 i 与 i-1 之间为缝、长度为偶数的回文半径：
//    回文覆盖 [i - r, i + r - 1]，长度为 2r；
//  * Longest() 返回起点与长度；同长度时取最早出现的那个。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>最长回文查询结果。</summary>
    struct PalindromeResult final
    {
        /// <summary>回文起始下标。</summary>
        SizeType Start = 0;
        /// <summary>回文长度（字符数）。</summary>
        SizeType Length = 0;
    };

    // ========================================================================
    //  Manacher
    // ========================================================================
    /// <summary>Manacher 回文检测，无状态工具类。</summary>
    class Manacher final
    {
    private:
        /// <summary>判断闭区间是否是回文（供 oracle 式自检与调试）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="first">起点。</param>
        /// <param name="last">终点（含）。</param>
        /// <returns>是回文返回 true。</returns>
        [[nodiscard]] static bool IsPalindromeRange(const String& text, SizeType first, SizeType last)
        {
            while (first < last)
            {
                if (text[first] != text[last])
                {
                    return false;
                }
                ++first;
                --last;
            }
            return true;
        }

    public:
        /// <summary>构造 <c>Manacher</c>：按参数初始化实例。</summary>
        Manacher() = delete;

        /// <summary>在插入分隔符的统一串上计算 Manacher 半径。</summary>
        /// <param name="text">原串。</param>
        /// <param name="radii">输出统一串半径，长度为 2n+1。</param>
        /// <remarks>
        /// 统一串为 "#s0#s1#...#"，长度 2n+1。这样奇数与偶数回文都变成"奇数长度
        /// 回文"，只需一套镜像公式，避免分别处理奇偶时镜像索引 i&lt;center 取到
        /// 尚未计算的位置。分隔符 '#' 可能与原串字符相同，但因为只在统一串内部
        /// 比较位置奇偶性，不影响还原正确性。
        /// </remarks>
        static void UnifiedRadii(const String& text, Collections::List<SizeType>& radii)
        {
            String prepared;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char character = text[i];
                prepared += String("#");
                prepared += String(&character, 1);
            }
            prepared += String("#");

            radii.Clear();
            radii.Reserve(prepared.Length());
            for (SizeType i = 0; i < prepared.Length(); ++i)
            {
                radii.Add(1);
            }
            SizeType center = 0;
            SizeType right = 0;
            for (SizeType i = 0; i < prepared.Length(); ++i)
            {
                if (i < right)
                {
                    const SizeType mirror = 2 * center - i;
                    const SizeType available = right - i;
                    radii[i] = (radii[mirror] < available) ? radii[mirror] : available;
                }
                while (i + radii[i] < prepared.Length() && i >= radii[i] &&
                       prepared[i + radii[i]] == prepared[i - radii[i]])
                {
                    ++radii[i];
                }
                if (i + radii[i] > right)
                {
                    center = i;
                    right = i + radii[i];
                }
            }
        }

        /// <summary>计算奇数长度回文半径。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="radii">输出半径数组，长度等于文本长度。</param>
        /// <remarks>
        /// 统一串索引 2i+1 对应原串字符 i；统一半径 d 覆盖 d 个原串字符与
        /// d-1 个分隔符，故原串半径 (d+1)/2。
        /// </remarks>
        static void OddRadii(const String& text, Collections::List<SizeType>& radii)
        {
            radii.Clear();
            radii.Reserve(text.Length());
            if (text.IsEmpty())
            {
                return;
            }
            Collections::List<SizeType> unified;
            UnifiedRadii(text, unified);
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                radii.Add((unified[2 * i + 1] + 1) / 2);
            }
        }

        /// <summary>计算偶数长度回文半径（中心在字符缝隙）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="radii">输出半径数组，长度等于文本长度；radii[0] 恒为 0。</param>
        /// <remarks>
        /// 统一串索引 2i 对应缝隙 i（左侧字符 i-1，右侧字符 i）；统一半径 d
        /// 覆盖 d-1 个位置，其中原串字符占 (d-1)/2 对，故原串半径 (d-1)/2。
        /// </remarks>
        static void EvenRadii(const String& text, Collections::List<SizeType>& radii)
        {
            radii.Clear();
            radii.Reserve(text.Length());
            if (text.IsEmpty())
            {
                return;
            }
            Collections::List<SizeType> unified;
            UnifiedRadii(text, unified);
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                radii.Add((i == 0) ? 0 : ((unified[2 * i] - 1) / 2));
            }
        }

        /// <summary>求最长回文子串。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>起点与长度；空串返回 0/0。</returns>
        /// <remarks>
        /// 奇数与偶数扫描各做一次，取长度较大者；长度相同取起点更早的，
        /// 保证同一输入的结果确定。
        /// </remarks>
        [[nodiscard]] static PalindromeResult Longest(const String& text)
        {
            PalindromeResult result;
            const SizeType length = text.Length();
            if (length == 0)
            {
                return result;
            }

            Collections::List<SizeType> odd;
            OddRadii(text, odd);
            Collections::List<SizeType> even;
            EvenRadii(text, even);

            for (SizeType i = 0; i < length; ++i)
            {
                const SizeType oddLength = 2 * odd[i] - 1;
                const SizeType oddStart = i - odd[i] + 1;
                if (oddLength > result.Length ||
                    (oddLength == result.Length && oddStart < result.Start))
                {
                    result.Start = oddStart;
                    result.Length = oddLength;
                }

                if (even[i] == 0)
                {
                    continue;
                }
                const SizeType evenLength = 2 * even[i];
                const SizeType evenStart = i - even[i];
                if (evenLength > result.Length ||
                    (evenLength == result.Length && evenStart < result.Start))
                {
                    result.Start = evenStart;
                    result.Length = evenLength;
                }
            }
            return result;
        }

        /// <summary>判断整个字符串是否是回文。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>是回文返回 true；空串视为回文。</returns>
        [[nodiscard]] static bool IsPalindrome(const String& text)
        {
            return IsPalindromeRange(text, 0, (text.Length() == 0) ? 0 : text.Length() - 1);
        }

        /// <summary>统计所有回文子串的个数（相同内容出现在不同位置分别计数）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>回文子串总数，含单字符。</returns>
        [[nodiscard]] static UInt64 CountAll(const String& text)
        {
            UInt64 total = 0;
            Collections::List<SizeType> odd;
            OddRadii(text, odd);
            for (SizeType i = 0; i < odd.Count(); ++i)
            {
                total += odd[i];
            }
            Collections::List<SizeType> even;
            EvenRadii(text, even);
            for (SizeType i = 0; i < even.Count(); ++i)
            {
                total += even[i];
            }
            return total;
        }
    };
}  // namespace ASL::Algorithms
