#pragma once

// ============================================================================
//  ASL/Algorithms/ZAlgorithm.h
//  Z-function（Z 算法）与由此派生的线性模式查找、最长公共前缀与周期判定
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Algorithms/Search.h 已有 KMP / Boyer-Moore-Horspool / Rabin-Karp，但它们都只回答
//  "模式在哪出现"。Z-function 是另一类基础原语：一次 O(n) 扫描就得到"文本每个后缀
//  与文本开头的公共前缀长度"，模式查找、LCP、周期判定都可以从同一份 Z 数组推出，
//  不必为每个问题重写一遍自动机。
//
//  定义与约定
//  --------------------------------------------------------------------------
//  Z[i] = max k，使得 s[0..k-1] == s[i..i+k-1]，且 i + k <= n。
//  Z[0] 定义为 0（不是 n）：这样 Z 数组能直接按"从每个位置开始的匹配长度"使用，
//  不需要在每个调用点特判起点。
//
//  复杂度
//  --------------------------------------------------------------------------
//  构建 O(n)；查找 O(n + m)；内存 O(n)。按字节处理，UTF-8 多字节串不会被误认为
//  ASCII 字符——需要码点级语义时请先转换。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Algorithms
{
    // ========================================================================
    //  ZAlgorithm
    // ========================================================================
    /// <summary>Z-function 与派生查询，无状态工具类。</summary>
    class ZAlgorithm final
    {
    public:
        /// <summary>构造 <c>ZAlgorithm</c>：按参数初始化实例。</summary>
        ZAlgorithm() = delete;

        /// <summary>计算 Z 数组。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="z">输出容器，长度等于 <paramref name="text"/>。</param>
        /// <remarks>
        /// 维护当前最右 Z-box [left, right)：当 i 在框内时，Z[i] 至少是
        /// min(Z[i-left], right-i)，之后从框右端继续暴力扩展，因此每个字符
        /// 至多被比较一次。
        /// </remarks>
        static void Compute(const String& text, Collections::List<SizeType>& z)
        {
            z.Clear();
            const SizeType length = text.Length();
            if (length == 0)
            {
                return;
            }
            z.Reserve(length);
            for (SizeType i = 0; i < length; ++i)
            {
                z.Add(0);
            }

            SizeType left = 0;
            SizeType right = 0;
            for (SizeType i = 1; i < length; ++i)
            {
                if (i < right)
                {
                    const SizeType mirrored = i - left;
                    const SizeType remaining = right - i;
                    z[i] = (z[mirrored] < remaining) ? z[mirrored] : remaining;
                }
                while (i + z[i] < length && text[z[i]] == text[i + z[i]])
                {
                    ++z[i];
                }
                if (i + z[i] > right)
                {
                    left = i;
                    right = i + z[i];
                }
            }
        }

        /// <summary>查找模式在文本中的全部出现位置。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式，不能为空。</param>
        /// <param name="positions">输出起始位置容器。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>命中数量。</returns>
        /// <remarks>
        /// 构造 "pattern + 分隔符 + text" 的 Z 数组，分隔符必须是输入中不会出现的字节；
        /// 这里动态选择一个不在两个串中出现的字节，避免把 ASCII 控制字符写死成哨兵。
        /// </remarks>
        static SizeType FindAll(const String& text, const String& pattern,
                                Collections::List<SizeType>& positions, String& error)
        {
            error = String();
            positions.Clear();
            positions.Reserve(pattern.Length());
            if (pattern.IsEmpty())
            {
                error = String("ZAlgorithm::FindAll: pattern is empty");
                return 0;
            }

            UInt8 separator = 1;
            bool found = false;
            for (UInt32 candidate = 1; candidate < 256; ++candidate)
            {
                const char byte = static_cast<char>(candidate);
                if (text.IndexOf(byte) == static_cast<SizeType>(-1) &&
                    pattern.IndexOf(byte) == static_cast<SizeType>(-1))
                {
                    separator = static_cast<UInt8>(candidate);
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                error = String("ZAlgorithm::FindAll: no unused byte is available as separator");
                return 0;
            }

            String combined = pattern;
            const char separatorChar = static_cast<char>(separator);
            combined += String(&separatorChar, 1);
            combined += text;
            Collections::List<SizeType> z;
            Compute(combined, z);
            const SizeType prefixLength = pattern.Length() + 1;
            for (SizeType index = prefixLength; index < z.Count(); ++index)
            {
                if (z[index] >= pattern.Length())
                {
                    positions.Add(index - prefixLength);
                }
            }
            return positions.Count();
        }

        /// <summary>求两个字符串的最长公共前缀长度。</summary>
        /// <param name="first">第一个串。</param>
        /// <param name="second">第二个串。</param>
        /// <returns>公共前缀长度。</returns>
        [[nodiscard]] static SizeType LongestCommonPrefix(const String& first, const String& second)
        {
            const SizeType limit = (first.Length() < second.Length()) ? first.Length() : second.Length();
            SizeType length = 0;
            while (length < limit && first[length] == second[length])
            {
                ++length;
            }
            return length;
        }

        /// <summary>求字符串的所有周期长度（正整数 p 使 s[i] == s[i+p]）。</summary>
        /// <param name="text">输入串。</param>
        /// <param name="periods">输出周期长度，升序。</param>
        /// <remarks>
        /// 由 Z 数组可判定 p 是周期当且仅当 Z[p] >= n-p：即 s[0..n-p-1] 与
        /// s[p..n-1] 完全重合。错误写法 Z[n-p] >= p 只比较首尾两小段——
        /// "bbbcdcdddad" 的 Z[1] = 2 会误判周期 10，而 s[0] != s[10]。
        /// </remarks>
        static void FindPeriods(const String& text, Collections::List<SizeType>& periods)
        {
            periods.Clear();
            periods.Reserve(text.Length());
            const SizeType length = text.Length();
            if (length == 0)
            {
                return;
            }
            Collections::List<SizeType> z;
            Compute(text, z);
            // z 只有 length 个元素（下标 0..length-1），循环到 length 会访问 z[length]
            // 越界。period == length 是平凡周期（s[i]==s[i+n] 的空条件恒真），
            // 单独加入即可，不必也不该读 z[length]。
            for (SizeType period = 1; period < length; ++period)
            {
                if (z[period] >= length - period)
                {
                    periods.Add(period);
                }
            }
            periods.Add(length);
        }

        /// <summary>判断字符串是否是某个更短串的重复。</summary>
        /// <param name="text">输入串。</param>
        /// <returns>存在小于长度的周期返回 true。</returns>
        [[nodiscard]] static bool IsPeriodic(const String& text)
        {
            const SizeType length = text.Length();
            if (length <= 1)
            {
                return false;
            }
            Collections::List<SizeType> z;
            Compute(text, z);
            for (SizeType period = 1; period < length; ++period)
            {
                if (length % period == 0 && z[length - period] >= period)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>求最短周期长度。</summary>
        /// <param name="text">输入串。</param>
        /// <returns>最短周期；无周期时返回串长。</returns>
        [[nodiscard]] static SizeType ShortestPeriod(const String& text)
        {
            const SizeType length = text.Length();
            if (length <= 1)
            {
                return length;
            }
            Collections::List<SizeType> z;
            Compute(text, z);
            for (SizeType period = 1; period < length; ++period)
            {
                if (length % period == 0 && z[length - period] >= period)
                {
                    return period;
                }
            }
            return length;
        }
    };
}  // namespace ASL::Algorithms
