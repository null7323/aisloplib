// ASL/Buffers/CompareBytesFast.h
// 字典序比较与公共前缀
#ifndef ASL_BUFFERS_COMPAREBYTESFAST_H
#define ASL_BUFFERS_COMPAREBYTESFAST_H
#include "../Core/Types.h"
namespace ASL::Buffers
{
    /// <summary>字节序列比较（按 8 字节块跳过相同前缀）。</summary>
    /// <remarks>
    /// 相同前缀是常见情形（路径、键名、UTF-8 文本），
    /// 按机器字比较可把"逐字节相等"的判断成本降到 1/8，
    /// 命中差异后再用尾随零定位首个不同字节。
    /// </remarks>
    class CompareBytesFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CompareBytesFast() = delete;
        /// <summary>计算公共前缀长度。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="count">比较的字节数。</param>
        /// <returns>公共前缀字节数。</returns>
        [[nodiscard]] static SizeType CommonPrefix(const Byte* left, const Byte* right,
                                                   SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            SizeType index = 0;
            while (index + 8 <= count)
            {
                const UInt64 a = Read64(left + index);
                const UInt64 b = Read64(right + index);
                if (a != b)
                {
                    return index + FirstDifferingByte(a ^ b);
                }
                index += 8;
            }
            while (index < count && left[index] == right[index]) { ++index; }
            return index;
        }
        /// <summary>三值比较（字典序）。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="leftCount">左长度。</param>
        /// <param name="rightCount">右长度。</param>
        /// <returns>左小返回 -1，相等返回 0，左大返回 1。</returns>
        [[nodiscard]] static int Compare(const Byte* left, SizeType leftCount,
                                         const Byte* right, SizeType rightCount) noexcept
        {
            const SizeType shorter = leftCount < rightCount ? leftCount : rightCount;
            const SizeType prefix = CommonPrefix(left, right, shorter);
            if (prefix < shorter)
            {
                return left[prefix] < right[prefix] ? -1 : 1;
            }
            if (leftCount == rightCount) { return 0; }
            return leftCount < rightCount ? -1 : 1;
        }
        /// <summary>判断两段字节是否完全相同。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool Equal(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return false; }
            return CommonPrefix(left, right, count) == count;
        }
    private:
        /// <summary>按小端读 8 字节。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt64 Read64(const Byte* source) noexcept
        {
            UInt64 value = 0;
            for (int i = 7; i >= 0; --i)
            {
                value = (value << 8) | source[i];
            }
            return value;
        }
        /// <summary>差异值中最低置位的字节偏移。</summary>
        /// <param name="difference">异或结果（非 0）。</param>
        /// <returns>0-7。</returns>
        [[nodiscard]] static SizeType FirstDifferingByte(UInt64 difference) noexcept
        {
            SizeType index = 0;
            while (index < 8)
            {
                if (((difference >> (index * 8)) & 0xFFull) != 0) { return index; }
                ++index;
            }
            return 8;
        }
    };
}
#endif  // ASL_BUFFERS_COMPAREBYTESFAST_H
