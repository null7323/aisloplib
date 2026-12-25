// ASL/Algorithms/BitRunCompress.h
// 64 位零位游程编解码工具
#ifndef ASL_ALGORITHMS_BITRUNCOMPRESS_H
#define ASL_ALGORITHMS_BITRUNCOMPRESS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>64 位零位游程编解码工具。</summary>
    class BitRunCompress final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitRunCompress() = delete;
        /// <summary>统计最高位开始的连续零位个数。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>连续零位个数（0 到 64）。</returns>
        [[nodiscard]] static SizeType LeadingRun(UInt64 value) noexcept
        {
                SizeType count = 0;
                for (SizeType i = 64; i > 0; --i)
                {
                    const bool match = ((value >> (i - 1)) & 1ull) == 0u;
                    if (!match) { break; }
                    ++count;
                }
                return count;
        }
        /// <summary>统计最低位开始的连续零位个数。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>连续零位个数（0 到 64）。</returns>
        [[nodiscard]] static SizeType TrailingRun(UInt64 value) noexcept
        {
                SizeType count = 0;
                while (count < 64 && ((value >> count) & 1ull) == 0u) { ++count; }
                return count;
        }
        /// <summary>求 64 位字中最长的连续零位长度。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>最长连续长度。</returns>
        [[nodiscard]] static SizeType MaxRun(UInt64 value) noexcept
        {
                SizeType best = 0, current = 0;
                for (SizeType i = 0; i < 64; ++i)
                {
                    if (((value >> i) & 1ull) == 0u) { ++current; if (current > best) { best = current; } }
                    else { current = 0; }
                }
                return best;
        }
        /// <summary>生成从 start 起 count 位为 零位 的掩码（其余位相反）。</summary>
        /// <param name="start">起始位。</param>
        /// <param name="count">位数。</param>
        /// <returns>生成的 64 位掩码。</returns>
        [[nodiscard]] static UInt64 MaskRun(SizeType start, SizeType count) noexcept
        {
                if (start >= 64 || count == 0) { return 0; }
                if (count > 64 - start) { count = 64 - start; }
                UInt64 mask = count >= 64 ? ~0ull : ((1ull << count) - 1ull);
                mask <<= start;
                return ~mask;
        }
    };
}
#endif  // ASL_ALGORITHMS_BITRUNCOMPRESS_H
