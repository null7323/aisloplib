// ============================================================================
//  ASL/Buffers/BufferDiffFast.h
//  字节缓冲差异定位快速路径：公共前后缀、首个不同位置与重叠长度
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  增量同步、快照比较与文本补丁常先求出两个缓冲的公共前缀/后缀，再从
//  中间比较差异区间。逐字节构造临时切片并无必要；本文件直接以指针比较，
//  并额外提供"A 的后缀等于 B 的前缀"的最大重叠长度，供分块拼接去重使用。
// ============================================================================
#ifndef ASL_BUFFERS_BUFFERDIFFFAST_H
#define ASL_BUFFERS_BUFFERDIFFFAST_H

#include "../Core/Types.h"

namespace ASL::Buffers
{
    /// <summary>字节缓冲差异与重叠长度计算工具。</summary>
    class BufferDiffFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BufferDiffFast() = delete;

        /// <summary>计算两个缓冲的公共前缀字节数。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="leftLength">左字节数。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="rightLength">右字节数。</param>
        /// <returns>公共前缀长度；空指针按长度 0 处理。</returns>
        [[nodiscard]] static SizeType CommonPrefix(const UInt8* left, SizeType leftLength,
                                                    const UInt8* right,
                                                    SizeType rightLength) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            const SizeType limit = leftLength < rightLength ? leftLength : rightLength;
            SizeType i = 0;
            while (i < limit && left[i] == right[i]) { ++i; }
            return i;
        }

        /// <summary>计算两个缓冲的公共后缀字节数。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="leftLength">左字节数。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="rightLength">右字节数。</param>
        /// <returns>公共后缀长度；空指针按长度 0 处理。</returns>
        [[nodiscard]] static SizeType CommonSuffix(const UInt8* left, SizeType leftLength,
                                                    const UInt8* right,
                                                    SizeType rightLength) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            const SizeType limit = leftLength < rightLength ? leftLength : rightLength;
            SizeType i = 0;
            while (i < limit && left[leftLength - 1 - i] == right[rightLength - 1 - i])
            {
                ++i;
            }
            return i;
        }

        /// <summary>返回两个缓冲首个不同字节的位置。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="leftLength">左字节数。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="rightLength">右字节数。</param>
        /// <returns>首个不同下标；一方为另一方前缀时返回较短长度。</returns>
        [[nodiscard]] static SizeType FirstDifference(const UInt8* left,
                                                       SizeType leftLength,
                                                       const UInt8* right,
                                                       SizeType rightLength) noexcept
        {
            return CommonPrefix(left, leftLength, right, rightLength);
        }

        /// <summary>判断两个缓冲长度与内容是否完全相等。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="leftLength">左字节数。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="rightLength">右字节数。</param>
        /// <returns>完全相等返回 true；两个空缓冲视为相等。</returns>
        [[nodiscard]] static bool Equal(const UInt8* left, SizeType leftLength,
                                         const UInt8* right, SizeType rightLength) noexcept
        {
            if (leftLength != rightLength) { return false; }
            if (leftLength == 0) { return true; }
            if (left == nullptr || right == nullptr) { return false; }
            return CommonPrefix(left, leftLength, right, rightLength) == leftLength;
        }

        /// <summary>计算左缓冲后缀与右缓冲前缀的最大重叠长度。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="leftLength">左字节数。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="rightLength">右字节数。</param>
        /// <returns>最大重叠字节数；无重叠或空指针返回 0。</returns>
        [[nodiscard]] static SizeType SuffixPrefixOverlap(const UInt8* left,
                                                            SizeType leftLength,
                                                            const UInt8* right,
                                                            SizeType rightLength) noexcept
        {
            if (left == nullptr || right == nullptr || leftLength == 0 ||
                rightLength == 0)
            {
                return 0;
            }
            const SizeType limit = leftLength < rightLength ? leftLength : rightLength;
            for (SizeType candidate = limit; candidate > 0; --candidate)
            {
                bool matched = true;
                const SizeType start = leftLength - candidate;
                for (SizeType i = 0; i < candidate; ++i)
                {
                    if (left[start + i] != right[i])
                    {
                        matched = false;
                        break;
                    }
                }
                if (matched) { return candidate; }
            }
            return 0;
        }
    };
}  // namespace ASL::Buffers

#endif  // ASL_BUFFERS_BUFFERDIFFFAST_H
