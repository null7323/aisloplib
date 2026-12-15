#pragma once

// ============================================================================
//  ASL/Algorithms/SuffixArray.h
//  后缀数组（倍增构造）+ Kasai LCP + 子串检索
//
//  用途
//  --------------------------------------------------------------------------
//  对同一段文本做大量子串查询时，后缀数组把每次查询从 O(n·m) 降到
//  O(m log n)，且索引本身 O(n)，比为每个模式建 KMP 表更划算。典型场景：
//  日志关键字检索、DNA 序列重复片段、文本去重、最长公共子串。
//
//      SuffixArrayIndex index(StringView("banana"));
//      index.Find(StringView("ana"));        // 1
//      index.FindAll(StringView("ana"));     // {3, 1}
//
//  算法与复杂度
//  --------------------------------------------------------------------------
//  * 构造：倍增法 + std::sort 比较 rank 对，O(n log² n)；rank 用 Int64
//    以便用 -1 表示「越界后缀」（空后缀必须排在任意字符之前，不能用
//    SizeType 的最大值，否则顺序会反）；
//  * LCP：Kasai，O(n)。lcp[i] = LCP(sa[i], sa[i+1])，最后一项为 0；
//  * 查询：两次二分，O(m log n)；FindAll 返回按**文本位置**升序无关的
//    后缀数组顺序（即字典序），调用方可自行排序。
//
//  约定
//  --------------------------------------------------------------------------
//  * 文本按字节处理（UTF-8 多字节序列视为普通字节），比较用 unsigned char
//    避免 char 为有符号时的负字节排序错误；
//  * Index 拥有文本副本，不会因为外部缓冲区释放而悬垂；
//  * 空模式串 Find 返回 0，FindAll 返回全部后缀位置；
//  * 找不到返回 InvalidIndex。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <algorithm>
#include <utility>

namespace ASL::Algorithms
{
    /// <summary>后缀数组与最长公共前缀索引。</summary>
    class SuffixArrayIndex final
    {
    public:
        /// <summary>构造 <c>SuffixArrayIndex</c>：按参数初始化实例。</summary>
        SuffixArrayIndex() = default;

        /// <summary>为一段文本建立索引。</summary>
        /// <param name="text">文本（按字节处理，内部保存副本）。</param>
        explicit SuffixArrayIndex(StringView text)
            : content(text.Data(), text.Length())
        {
            Build();
        }

        /// <summary>为一段文本建立索引（String 重载）。</summary>
        explicit SuffixArrayIndex(const String& text)
            : content(text)
        {
            Build();
        }

        /// <summary>后缀数组：sa[i] 是第 i 小后缀的起始下标。</summary>
        [[nodiscard]] const Collections::List<SizeType>& Suffixes() const noexcept
        {
            return suffixes;
        }

        /// <summary>lcp[i] = LCP(sa[i], sa[i+1])；最后一项恒为 0。</summary>
        [[nodiscard]] const Collections::List<SizeType>& Lcp() const noexcept
        {
            return lcp;
        }

        /// <summary>文本长度。</summary>
        [[nodiscard]] SizeType Length() const noexcept { return content.Length(); }

        /// <summary>最左匹配位置（与 std::string::find 语义一致）；找不到返回 InvalidIndex。</summary>
        /// <remarks>后缀数组中匹配构成一个连续区间，这里在区间内取最小文本下标。</remarks>
        [[nodiscard]] SizeType Find(StringView pattern) const
        {
            const SizeType count = suffixes.Count();
            if (pattern.Length() == 0)
            {
                return count == 0 ? InvalidIndex : 0;
            }
            const SizeType low = LowerBound(pattern);
            SizeType best = InvalidIndex;
            for (SizeType i = low;
                 i < count && StartsWith(suffixes[i], pattern); ++i)
            {
                if (best == InvalidIndex || suffixes[i] < best)
                {
                    best = suffixes[i];
                }
            }
            return best;
        }

        /// <summary>全部匹配位置（按后缀数组顺序，即字典序）。</summary>
        [[nodiscard]] Collections::List<SizeType> FindAll(StringView pattern) const
        {
            Collections::List<SizeType> result;
            const SizeType count = suffixes.Count();
            if (pattern.Length() == 0)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    result.PushBack(suffixes[i]);
                }
                return result;
            }

            const SizeType low = LowerBound(pattern);
            for (SizeType i = low; i < count && StartsWith(suffixes[i], pattern); ++i)
            {
                result.PushBack(suffixes[i]);
            }
            return result;
        }

        /// <summary>是否包含该模式串（只做一次二分，不扫描全部匹配）。</summary>
        [[nodiscard]] bool Contains(StringView pattern) const
        {
            if (pattern.Length() == 0)
            {
                return suffixes.Count() != 0;
            }
            const SizeType low = LowerBound(pattern);
            return low < suffixes.Count() && StartsWith(suffixes[low], pattern);
        }

        /// <summary>两个相邻后缀的最长公共前缀长度（越界返回 0）。</summary>
        [[nodiscard]] SizeType AdjacentLcp(SizeType suffixRank) const noexcept
        {
            return suffixRank < lcp.Count() ? lcp[suffixRank] : 0;
        }

        /// <summary>清空索引。</summary>
        void Clear() noexcept
        {
            content.Clear();
            suffixes.Clear();
            lcp.Clear();
        }

        /// <summary>仅构造后缀数组（不需要索引对象时使用）。</summary>
        [[nodiscard]] static Collections::List<SizeType> BuildSuffixes(StringView text)
        {
            SuffixArrayIndex index(text);
            return std::move(index.suffixes);
        }

    private:
        String content;
        Collections::List<SizeType> suffixes;
        Collections::List<SizeType> lcp;

        void Build()
        {
            const SizeType n = content.Length();
            suffixes.Clear();
            suffixes.Resize(n);
            lcp.Clear();
            if (n == 0)
            {
                return;
            }
            for (SizeType i = 0; i < n; ++i)
            {
                suffixes[i] = i;
            }

            Collections::List<Int64> rank(n);
            Collections::List<Int64> nextRank(n);
            for (SizeType i = 0; i < n; ++i)
            {
                rank[i] = static_cast<Int64>(
                    static_cast<unsigned char>(content[i]));
            }

            for (SizeType width = 1; width < n;)
            {
                std::sort(suffixes.Begin(), suffixes.End(),
                          [&](SizeType left, SizeType right)
                          {
                              if (rank[left] != rank[right])
                              {
                                  return rank[left] < rank[right];
                              }
                              const Int64 leftSecond =
                                  left + width < n ? rank[left + width] : -1;
                              const Int64 rightSecond =
                                  right + width < n ? rank[right + width] : -1;
                              return leftSecond < rightSecond;
                          });

                nextRank[suffixes[0]] = 0;
                for (SizeType i = 1; i < n; ++i)
                {
                    const SizeType previous = suffixes[i - 1];
                    const SizeType current = suffixes[i];
                    const Int64 previousSecond =
                        previous + width < n ? rank[previous + width] : -1;
                    const Int64 currentSecond =
                        current + width < n ? rank[current + width] : -1;
                    nextRank[current] = nextRank[previous] +
                                        ((rank[previous] != rank[current] ||
                                          previousSecond != currentSecond)
                                             ? 1
                                             : 0);
                }
                for (SizeType i = 0; i < n; ++i)
                {
                    rank[i] = nextRank[i];
                }
                if (rank[suffixes[n - 1]] == static_cast<Int64>(n - 1))
                {
                    break;
                }
                if (width > n / 2)
                {
                    break;
                }
                width <<= 1;
            }

            BuildLcp(n);
        }

        void BuildLcp(SizeType n)
        {
            lcp.Resize(n);
            if (n == 0)
            {
                return;
            }
            for (SizeType i = 0; i < n; ++i)
            {
                lcp[i] = 0;
            }

            Collections::List<SizeType> inverseRank(n);
            for (SizeType i = 0; i < n; ++i)
            {
                inverseRank[suffixes[i]] = i;
            }

            SizeType height = 0;
            for (SizeType i = 0; i < n; ++i)
            {
                const SizeType rankIndex = inverseRank[i];
                if (rankIndex + 1 >= n)
                {
                    height = 0;
                    continue;
                }
                const SizeType other = suffixes[rankIndex + 1];
                while (i + height < n && other + height < n &&
                       content[i + height] == content[other + height])
                {
                    ++height;
                }
                lcp[rankIndex] = height;
                if (height > 0)
                {
                    --height;
                }
            }
        }

        /// <summary>后缀 s[position..] 与 pattern 的前 pattern.Length() 个字符比较。</summary>
        [[nodiscard]] int ComparePrefix(SizeType position, StringView pattern) const noexcept
        {
            const SizeType n = content.Length();
            const SizeType length = std::min(pattern.Length(), n - position);
            for (SizeType i = 0; i < length; ++i)
            {
                const auto left = static_cast<unsigned char>(content[position + i]);
                const auto right = static_cast<unsigned char>(pattern[i]);
                if (left != right)
                {
                    return left < right ? -1 : 1;
                }
            }
            if (length < pattern.Length())
            {
                return -1;   // 后缀比模式串短，字典序更小
            }
            return 0;
        }

        [[nodiscard]] bool StartsWith(SizeType position, StringView pattern) const noexcept
        {
            return ComparePrefix(position, pattern) == 0;
        }

        [[nodiscard]] SizeType LowerBound(StringView pattern) const noexcept
        {
            SizeType low = 0;
            SizeType high = suffixes.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (ComparePrefix(suffixes[middle], pattern) < 0)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            return low;
        }
    };
}
