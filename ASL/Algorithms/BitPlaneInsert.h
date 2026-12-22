// ASL/Algorithms/BitPlaneInsert.h
// 位平面写入
#ifndef ASL_ALGORITHMS_BITPLANEINSERT_H
#define ASL_ALGORITHMS_BITPLANEINSERT_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把一个位平面写回每个元素的同一位。</summary>
    /// <remarks>
    /// 与 BitPlaneExtract 互逆：写入只改动目标的那一位，其余位保持原样，
    /// 因此可以先清位再写位（Clear + Insert），也可以直接覆盖；
    /// 平面数据用完后多出来的元素不受影响。
    /// </remarks>
    class BitPlaneInsert final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitPlaneInsert() = delete;
        /// <summary>把位平面写入字节数组的指定位。</summary>
        /// <param name="bytes">目标字节数组，会被改写。</param>
        /// <param name="plane">平面数据，每个字节提供 8 个元素的值。</param>
        /// <param name="count">要写入的元素个数。</param>
        /// <param name="bit">要写入的位下标，取值 0..7。</param>
        /// <returns>被改写的元素个数；参数非法或指针为空时返回 0。</returns>
        static SizeType Insert(Byte* bytes, const Byte* plane, SizeType count, int bit) noexcept
        {
            if (bytes == nullptr || plane == nullptr) { return 0; }
            if (bit < 0 || bit > 7) { return 0; }
            const Byte mask = static_cast<Byte>(1u << bit);
            for (SizeType index = 0; index < count; ++index)
            {
                const Byte source = plane[index / 8];
                if (((source >> (index % 8)) & 1u) != 0)
                {
                    bytes[index] = static_cast<Byte>(bytes[index] | mask);
                }
                else
                {
                    bytes[index] = static_cast<Byte>(bytes[index] & static_cast<Byte>(~mask));
                }
            }
            return count;
        }
        /// <summary>把位平面写入 32 位字数组的指定位。</summary>
        /// <param name="words">目标字数组，会被改写。</param>
        /// <param name="plane">平面数据，每个字提供 32 个元素的值。</param>
        /// <param name="count">要写入的元素个数。</param>
        /// <param name="bit">要写入的位下标，取值 0..31。</param>
        /// <returns>被改写的元素个数；参数非法或指针为空时返回 0。</returns>
        static SizeType Insert32(UInt32* words, const UInt32* plane, SizeType count,
                                 int bit) noexcept
        {
            if (words == nullptr || plane == nullptr) { return 0; }
            if (bit < 0 || bit > 31) { return 0; }
            const UInt32 mask = 1u << bit;
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt32 source = plane[index / 32];
                if (((source >> (index % 32)) & 1u) != 0) { words[index] |= mask; }
                else { words[index] &= ~mask; }
            }
            return count;
        }
        /// <summary>把字节数组中指定位清零。</summary>
        /// <param name="bytes">目标字节数组，会被改写。</param>
        /// <param name="count">字节数。</param>
        /// <param name="bit">要清零的位下标，取值 0..7。</param>
        /// <returns>被改写的字节数；参数非法或指针为空时返回 0。</returns>
        static SizeType Clear(Byte* bytes, SizeType count, int bit) noexcept
        {
            if (bytes == nullptr) { return 0; }
            if (bit < 0 || bit > 7) { return 0; }
            const Byte mask = static_cast<Byte>(~(1u << bit));
            for (SizeType index = 0; index < count; ++index)
            {
                bytes[index] = static_cast<Byte>(bytes[index] & mask);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_BITPLANEINSERT_H
