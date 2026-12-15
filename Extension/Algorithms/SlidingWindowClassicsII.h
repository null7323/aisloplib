#pragma once

// ============================================================================
//  Extension/Algorithms/SlidingWindowClassicsII.h
//  滑动窗口经典题：最长无重复子串 / 字符串排列包含 / 最多翻 k 个零的最长 1
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  三题都是固定/可变窗口的具体题面求解，不属于通用容器；按项目约定放
//  Extension，命名空间仍为 ASL::*。全部用固定 256 项计数数组，零堆分配。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * `LongestUniqueSubstring`：按字节处理（与 StringView 一致），返回长度；
//  * `ContainsPermutation`：pattern 的任一排列作为连续子串出现即返回 true；
//    空 pattern 返回 true，空 text 且非空 pattern 返回 false；
//  * `LongestOnesWithKFlips`：bits 只应为 0/1，可把至多 k 个 0 改成 1，
//    返回最长全 1 子段长度；空输入返回 0。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

namespace ASL::Algorithms
{
    /// <summary>滑动窗口经典问题求解器。</summary>
    class SlidingWindowClassicsII final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        SlidingWindowClassicsII() = delete;

        /// <summary>最长无重复字节子串长度。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长长度；空串返回 0。</returns>
        [[nodiscard]] static SizeType LongestUniqueSubstring(StringView text) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0)
            {
                return 0;
            }
            SizeType last[256];
            for (SizeType& item : last)
            {
                item = ~static_cast<SizeType>(0);
            }
            SizeType best = 0;
            SizeType start = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const UInt8 code = static_cast<UInt8>(text[i]);
                if (last[code] != ~static_cast<SizeType>(0) && last[code] >= start)
                {
                    start = last[code] + 1;
                }
                last[code] = i;
                const SizeType window = i - start + 1;
                if (window > best)
                {
                    best = window;
                }
            }
            return best;
        }

        /// <summary>pattern 的任一排列是否作为连续子串出现。</summary>
        /// <param name="text">主串。</param>
        /// <param name="pattern">模式串（按排列匹配）。</param>
        /// <returns>存在返回 true；空 pattern 返回 true。</returns>
        [[nodiscard]] static bool ContainsPermutation(StringView text,
                                                      StringView pattern) noexcept
        {
            const SizeType window = pattern.Length();
            const SizeType length = text.Length();
            if (window == 0)
            {
                return true;
            }
            if (window > length)
            {
                return false;
            }
            Int32 need[256] = {};
            Int32 have[256] = {};
            for (SizeType i = 0; i < window; ++i)
            {
                ++need[static_cast<UInt8>(pattern[i])];
                ++have[static_cast<UInt8>(text[i])];
            }
            SizeType matches = 0;
            for (SizeType code = 0; code < 256; ++code)
            {
                if (need[code] == have[code])
                {
                    ++matches;
                }
            }
            for (SizeType start = 0;; ++start)
            {
                if (matches == 256)
                {
                    return true;
                }
                if (start + window >= length)
                {
                    return false;
                }
                const UInt8 leaving = static_cast<UInt8>(text[start]);
                const UInt8 entering = static_cast<UInt8>(text[start + window]);
                if (have[leaving] == need[leaving])
                {
                    --matches;
                }
                --have[leaving];
                if (have[leaving] == need[leaving])
                {
                    ++matches;
                }
                if (have[entering] == need[entering])
                {
                    --matches;
                }
                ++have[entering];
                if (have[entering] == need[entering])
                {
                    ++matches;
                }
            }
        }

        /// <summary>至多把 k 个 0 改成 1 时的最长全 1 子段。</summary>
        /// <param name="bits">0/1 数组。</param>
        /// <param name="count">长度。</param>
        /// <param name="k">可翻转的 0 的个数。</param>
        /// <returns>最长长度；空输入返回 0。</returns>
        [[nodiscard]] static SizeType LongestOnesWithKFlips(const Int32* bits, SizeType count,
                                                            SizeType k) noexcept
        {
            if (bits == nullptr || count == 0)
            {
                return 0;
            }
            SizeType left = 0;
            SizeType zeros = 0;
            SizeType best = 0;
            for (SizeType right = 0; right < count; ++right)
            {
                if (bits[right] == 0)
                {
                    ++zeros;
                }
                while (zeros > k)
                {
                    if (bits[left] == 0)
                    {
                        --zeros;
                    }
                    ++left;
                }
                const SizeType window = right - left + 1;
                if (window > best)
                {
                    best = window;
                }
            }
            return best;
        }
    };
}  // namespace ASL::Algorithms
