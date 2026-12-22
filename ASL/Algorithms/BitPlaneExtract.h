// ASL/Algorithms/BitPlaneExtract.h
// 位平面抽取
#ifndef ASL_ALGORITHMS_BITPLANEEXTRACT_H
#define ASL_ALGORITHMS_BITPLANEEXTRACT_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把一组元素的同一位抽出来拼成一个位平面。</summary>
    /// <remarks>
    /// 每个输出字节承载 8 个源元素，输出第 j 位对应第 j 个源元素的第 bit 位，
    /// 这样逐位比较（如透明掩码、抖动矩阵）可以整字节操作；
    /// 源元素个数不是 8 的倍数时，尾部空位的补 0。
    /// </remarks>
    class BitPlaneExtract final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitPlaneExtract() = delete;
        /// <summary>从字节数组中抽取一个位平面。</summary>
        /// <param name="destination">输出缓冲，长度不小于 (count + 7) / 8。</param>
        /// <param name="bytes">源字节数组。</param>
        /// <param name="count">源字节数。</param>
        /// <param name="bit">要抽取的位下标，取值 0..7。</param>
        /// <returns>写入的字节数；参数非法或指针为空时返回 0。</returns>
        static SizeType Extract(Byte* destination, const Byte* bytes, SizeType count,
                                int bit) noexcept
        {
            if (destination == nullptr || bytes == nullptr) { return 0; }
            if (bit < 0 || bit > 7) { return 0; }
            const SizeType planes = (count + 7) / 8;
            for (SizeType plane = 0; plane < planes; ++plane)
            {
                Byte packed = 0;
                for (SizeType slot = 0; slot < 8; ++slot)
                {
                    const SizeType index = plane * 8 + slot;
                    if (index >= count) { break; }
                    if (((bytes[index] >> bit) & 1u) != 0)
                    {
                        packed = static_cast<Byte>(packed | (1u << slot));
                    }
                }
                destination[plane] = packed;
            }
            return planes;
        }
        /// <summary>从 32 位字数组中抽取一个位平面。</summary>
        /// <param name="destination">输出缓冲，长度不小于 (count + 31) / 32。</param>
        /// <param name="words">源字数组。</param>
        /// <param name="count">源字个数。</param>
        /// <param name="bit">要抽取的位下标，取值 0..31。</param>
        /// <returns>写入的字数；参数非法或指针为空时返回 0。</returns>
        static SizeType Extract32(UInt32* destination, const UInt32* words, SizeType count,
                                  int bit) noexcept
        {
            if (destination == nullptr || words == nullptr) { return 0; }
            if (bit < 0 || bit > 31) { return 0; }
            const SizeType planes = (count + 31) / 32;
            for (SizeType plane = 0; plane < planes; ++plane)
            {
                UInt32 packed = 0;
                for (SizeType slot = 0; slot < 32; ++slot)
                {
                    const SizeType index = plane * 32 + slot;
                    if (index >= count) { break; }
                    if (((words[index] >> bit) & 1u) != 0) { packed |= (1u << slot); }
                }
                destination[plane] = packed;
            }
            return planes;
        }
        /// <summary>统计一个位平面上置位的个数。</summary>
        /// <param name="bytes">源字节数组。</param>
        /// <param name="count">源字节数。</param>
        /// <param name="bit">要统计的位下标，取值 0..7。</param>
        /// <returns>该位上为 1 的元素个数；参数非法或指针为空时返回 0。</returns>
        [[nodiscard]] static SizeType Count(const Byte* bytes, SizeType count, int bit) noexcept
        {
            if (bytes == nullptr) { return 0; }
            if (bit < 0 || bit > 7) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (((bytes[index] >> bit) & 1u) != 0) { ++total; }
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_BITPLANEEXTRACT_H
