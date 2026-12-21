// ============================================================================
//  ASL/Algorithms/SubsequenceFast.h
//  子序列判定、计数与最长严格递增长度：一维 DP 与耐心排序
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  路径匹配、模糊筛选与序列分析常需判断模式是否为文本子序列、统计
//  匹配路径条数或求最长递增段。二维 DP 需要 O(mn) 空间；本文件把子序列
//  计数压缩成一维数组，递增长度用耐心排序 O(n log n)，均对调用方缓冲操作。
// ============================================================================
#ifndef ASL_ALGORITHMS_SUBSEQUENCEFAST_H
#define ASL_ALGORITHMS_SUBSEQUENCEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>子序列判定、计数与最长递增长度工具。</summary>
    class SubsequenceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SubsequenceFast() = delete;

        /// <summary>判断 pattern 是否为 text 的字节子序列。</summary>
        /// <param name="pattern">模式视图。</param>
        /// <param name="text">文本视图。</param>
        /// <returns>空模式恒返回 true。</returns>
        [[nodiscard]] static bool IsSubsequence(StringView pattern,
                                                  StringView text) noexcept
        {
            SizeType p = 0;
            for (SizeType i = 0; i < text.Length() && p < pattern.Length(); ++i)
            {
                if (text[i] == pattern[p]) { ++p; }
            }
            return p == pattern.Length();
        }

        /// <summary>统计 pattern 在 text 中的不同子序列索引方案数（饱和到 UInt64 上限）。</summary>
        /// <param name="pattern">模式视图。</param>
        /// <param name="text">文本视图。</param>
        /// <param name="dp">长度至少 pattern.Length()+1 的 UInt64 数组。</param>
        /// <returns>方案数；空模式返回 1，空指针返回 0。</returns>
        [[nodiscard]] static UInt64 CountSubsequence(StringView pattern,
                                                       StringView text,
                                                       UInt64* dp) noexcept
        {
            if (pattern.IsEmpty()) { return 1ull; }
            if (dp == nullptr) { return 0; }
            for (SizeType j = 0; j <= pattern.Length(); ++j) { dp[j] = 0; }
            dp[0] = 1ull;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                for (SizeType j = pattern.Length(); j > 0; --j)
                {
                    if (pattern[j - 1] != ch) { continue; }
                    const UInt64 sum = dp[j] + dp[j - 1];
                    dp[j] = sum < dp[j] ? 0xFFFFFFFFFFFFFFFFull : sum;
                }
            }
            return dp[pattern.Length()];
        }

        /// <summary>查找从 from 起最早完成模式匹配的结束下标。</summary>
        /// <param name="pattern">模式视图。</param>
        /// <param name="text">文本视图。</param>
        /// <param name="from">起始文本下标，超过长度按末尾处理。</param>
        /// <param name="end">成功时写入匹配结束下标。</param>
        /// <returns>找到返回 true；空模式在 from 处立即匹配成功。</returns>
        [[nodiscard]] static bool NextSubsequenceIndex(StringView pattern,
                                                         StringView text,
                                                         SizeType from,
                                                         SizeType& end) noexcept
        {
            if (from > text.Length()) { from = text.Length(); }
            if (pattern.IsEmpty()) { end = from; return true; }
            SizeType p = 0;
            for (SizeType i = from; i < text.Length(); ++i)
            {
                if (text[i] == pattern[p])
                {
                    ++p;
                    if (p == pattern.Length())
                    {
                        end = i;
                        return true;
                    }
                }
            }
            return false;
        }

        /// <summary>计算最长严格递增子序列长度（耐心排序）。</summary>
        /// <param name="data">Int32 数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="tails">长度至少 count 的工作数组。</param>
        /// <returns>LIS 长度；空数组返回 0。</returns>
        [[nodiscard]] static SizeType LongestIncreasingLength(const Int32* data,
                                                                SizeType count,
                                                                Int32* tails) noexcept
        {
            if (data == nullptr || tails == nullptr || count == 0) { return 0; }
            SizeType length = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                SizeType low = 0;
                SizeType high = length;
                while (low < high)
                {
                    const SizeType mid = low + (high - low) / 2;
                    if (tails[mid] < data[i]) { low = mid + 1; }
                    else { high = mid; }
                }
                tails[low] = data[i];
                if (low == length) { ++length; }
            }
            return length;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_SUBSEQUENCEFAST_H
