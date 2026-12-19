// ============================================================================
//  ASL/Algorithms/LcsFast.h
//  最长公共子序列长度：位并行（bitset）LCS，O(m*n/64)
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  通用 O(m*n) 动态规划在数百到数千字节的文本/二进制比较上耗时明显；
//  位并行 LCS 用每个字母的出现位图与按字并行更新状态位向量，每个 B 字符
//  只做 m/64 次字运算，把时间降一个数量级，且只用 O(256*m/64) 位图空间。
//  本实现按字节字母表建位图，支持任意 8 位字符与多字长串。
// ============================================================================
#ifndef ASL_ALGORITHMS_LCSFAST_H
#define ASL_ALGORITHMS_LCSFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>位并行最长公共子序列长度计算。</summary>
    class LcsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LcsFast() = delete;

        /// <summary>计算两个字符串的最长公共子序列长度。</summary>
        /// <param name="left">字符串 A（作为位图列）。</param>
        /// <param name="right">字符串 B（作为扫描行）。</param>
        /// <returns>LCS 长度；任一为空返回 0。</returns>
        [[nodiscard]] static SizeType Length(StringView left, StringView right)
        {
            if (left.IsEmpty() || right.IsEmpty()) { return 0; }
            const SizeType m = left.Length();
            const SizeType words = (m + 63) / 64;
            Collections::List<UInt64> masks;
            masks.Resize(256 * words);
            for (SizeType i = 0; i < m; ++i)
            {
                const SizeType code = static_cast<unsigned char>(left[i]);
                masks[code * words + i / 64] |= 1ull << (i % 64);
            }
            Collections::List<UInt64> state;
            state.Resize(words);
            for (SizeType i = 0; i < words; ++i) { state[i] = 0; }
            Collections::List<UInt64> shifted;
            shifted.Resize(words);
            for (SizeType k = 0; k < right.Length(); ++k)
            {
                const SizeType code = static_cast<unsigned char>(right[k]);
                const SizeType base = code * words;
                for (SizeType w = 0; w < words; ++w)
                {
                    const UInt64 s = state[w];
                    shifted[w] = (s << 1) | (w == 0 ? 1ull : (state[w - 1] >> 63));
                }
                UInt64 borrow = 0;
                for (SizeType w = 0; w < words; ++w)
                {
                    const UInt64 x = masks[base + w] | state[w];
                    const UInt64 t = shifted[w];
                    const UInt64 diff1 = x - t;
                    const UInt64 borrow1 = x < t ? 1ull : 0ull;
                    const UInt64 diff2 = diff1 - borrow;
                    const UInt64 borrow2 = diff1 < borrow ? 1ull : 0ull;
                    state[w] = x & ~diff2;
                    borrow = borrow1 | borrow2;
                }
            }
            SizeType total = 0;
            for (SizeType w = 0; w < words; ++w)
            {
                total += static_cast<SizeType>(__builtin_popcountll(state[w]));
            }
            return total;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_LCSFAST_H
