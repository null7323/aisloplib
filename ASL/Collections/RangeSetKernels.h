// ASL/Collections/RangeSetKernels.h
// 位图区间置位/清零/计数内核
#ifndef ASL_COLLECTIONS_RANGESETKERNELS_H
#define ASL_COLLECTIONS_RANGESETKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>位图区间置位/清零/计数内核工具。</summary>
    class RangeSetKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeSetKernels() = delete;
        /// <summary>置位位图区间 [from, to)，返回新置位个数。</summary>
        /// <param name="bits">位图字节数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="from">起点。</param>
        /// <param name="to">终点（不含）。</param>
        /// <returns>新置位个数。</returns>
        static SizeType SetRange(UInt8* bits, SizeType bitCount, SizeType from, SizeType to) noexcept
        {
            if (bits == nullptr || from >= to) { return 0; }
            if (from >= bitCount) { return 0; }
            if (to > bitCount) { to = bitCount; }
            SizeType changed = 0;
            for (SizeType i = from; i < to; ++i)
            {
                const UInt8 mask = static_cast<UInt8>(1u << (i & 7u));
                if ((bits[i >> 3] & mask) == 0)
                {
                    bits[i >> 3] = static_cast<UInt8>(bits[i >> 3] | mask);
                    ++changed;
                }
            }
            return changed;
        }
        /// <summary>清零位图区间 [from, to)，返回新清零个数。</summary>
        /// <param name="bits">位图字节数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="from">起点。</param>
        /// <param name="to">终点（不含）。</param>
        /// <returns>新清零个数。</returns>
        static SizeType ClearRange(UInt8* bits, SizeType bitCount, SizeType from, SizeType to) noexcept
        {
            if (bits == nullptr || from >= to || from >= bitCount) { return 0; }
            if (to > bitCount) { to = bitCount; }
            SizeType changed = 0;
            for (SizeType i = from; i < to; ++i)
            {
                const UInt8 mask = static_cast<UInt8>(1u << (i & 7u));
                if ((bits[i >> 3] & mask) != 0)
                {
                    bits[i >> 3] = static_cast<UInt8>(bits[i >> 3] & static_cast<UInt8>(~mask));
                    ++changed;
                }
            }
            return changed;
        }
        /// <summary>统计位图区间 [from, to) 的置位个数。</summary>
        /// <param name="bits">位图字节数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="from">起点。</param>
        /// <param name="to">终点（不含）。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static SizeType CountRange(const UInt8* bits, SizeType bitCount,
                                                  SizeType from, SizeType to) noexcept
        {
            if (bits == nullptr || from >= to || from >= bitCount) { return 0; }
            if (to > bitCount) { to = bitCount; }
            SizeType total = 0;
            for (SizeType i = from; i < to; ++i)
            {
                if ((bits[i >> 3] & static_cast<UInt8>(1u << (i & 7u))) != 0) { ++total; }
            }
            return total;
        }
        /// <summary>判断区间是否全部置位。</summary>
        /// <param name="bits">位图字节数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="from">起点。</param>
        /// <param name="to">终点（不含）。</param>
        /// <returns>全部置位或空区间返回 true。</returns>
        [[nodiscard]] static bool AllSet(const UInt8* bits, SizeType bitCount,
                                         SizeType from, SizeType to) noexcept
        {
            if (from >= to) { return true; }
            if (to > bitCount) { to = bitCount; }
            if (from >= to) { return true; }
            return CountRange(bits, bitCount, from, to) == to - from;
        }
        /// <summary>判断区间是否存在置位。</summary>
        /// <param name="bits">位图字节数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="from">起点。</param>
        /// <param name="to">终点（不含）。</param>
        /// <returns>存在置位返回 true。</returns>
        [[nodiscard]] static bool AnySet(const UInt8* bits, SizeType bitCount,
                                         SizeType from, SizeType to) noexcept
        {
            return CountRange(bits, bitCount, from, to) > 0;
        }
    };
}
#endif  // ASL_COLLECTIONS_RANGESETKERNELS_H
