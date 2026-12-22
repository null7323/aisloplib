// ASL/Collections/BitsetRangeOps.h
// 位图区间置位/清零/计数
#ifndef ASL_COLLECTIONS_BITSETRANGEOPS_H
#define ASL_COLLECTIONS_BITSETRANGEOPS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>位图区间置位/清零/计数工具。</summary>
    class BitsetRangeOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitsetRangeOps() = delete;
        /// <summary>把位图中 [from, to) 区间内置位，返回新置位数量。</summary>
        /// <param name="bits">位图字节数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="from">区间起点（含）。</param>
        /// <param name="to">区间终点（不含），超出 bitCount 时截断。</param>
        /// <returns>本次从 0 变为 1 的位数。</returns>
        static SizeType SetRange(UInt8* bits, SizeType bitCount, SizeType from, SizeType to)
        {
            if (bits == nullptr || from >= to) { return 0; }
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
        /// <summary>把位图中 [from, to) 区间内清位，返回新清零数量。</summary>
        /// <param name="bits">位图字节数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="from">区间起点（含）。</param>
        /// <param name="to">区间终点（不含），超出 bitCount 时截断。</param>
        /// <returns>本次从 1 变为 0 的位数。</returns>
        static SizeType ClearRange(UInt8* bits, SizeType bitCount, SizeType from, SizeType to)
        {
            if (bits == nullptr || from >= to) { return 0; }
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
        /// <summary>统计位图 [from, to) 区间内置位数量。</summary>
        /// <param name="bits">位图字节数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="from">区间起点（含）。</param>
        /// <param name="to">区间终点（不含），超出 bitCount 时截断。</param>
        /// <returns>置位数量。</returns>
        [[nodiscard]] static SizeType CountRange(const UInt8* bits, SizeType bitCount,
                                                  SizeType from, SizeType to)
        {
            if (bits == nullptr || from >= to) { return 0; }
            if (to > bitCount) { to = bitCount; }
            SizeType total = 0;
            for (SizeType i = from; i < to; ++i)
            {
                if ((bits[i >> 3] & static_cast<UInt8>(1u << (i & 7u))) != 0) { ++total; }
            }
            return total;
        }
    };
}
#endif  // ASL_COLLECTIONS_BITSETRANGEOPS_H
