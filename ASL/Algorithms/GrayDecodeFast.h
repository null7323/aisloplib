// ASL/Algorithms/GrayDecodeFast.h
// 格雷码解码
#ifndef ASL_ALGORITHMS_GRAYDECODEFAST_H
#define ASL_ALGORITHMS_GRAYDECODEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>格雷码还原成二进制整数。</summary>
    /// <remarks>
    /// 反复把自身右移若干位再异或回去，位移量按 1、2、4、8… 递增，
    /// 五次（32 位）/ 六次（64 位）之后每一位都叠加了高位的影响，
    /// 即得到原始二进制值，无需查表。
    /// </remarks>
    class GrayDecodeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GrayDecodeFast() = delete;
        /// <summary>把 32 位格雷码解码成二进制数。</summary>
        /// <param name="gray">格雷码。</param>
        /// <returns>原始二进制数值。</returns>
        [[nodiscard]] static UInt32 Decode(UInt32 gray) noexcept
        {
            UInt32 value = gray;
            for (UInt32 shift = 1; shift < 32; shift <<= 1)
            {
                value ^= value >> shift;
            }
            return value;
        }
        /// <summary>批量解码。</summary>
        /// <param name="destination">输出数组，长度不小于 count。</param>
        /// <param name="source">输入的格雷码数组，长度不小于 count。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType DecodeArray(UInt32* destination, const UInt32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Decode(source[index]);
            }
            return count;
        }
        /// <summary>把 64 位格雷码解码成二进制数。</summary>
        /// <param name="gray">64 位格雷码。</param>
        /// <returns>原始二进制数值。</returns>
        [[nodiscard]] static UInt64 Decode64(UInt64 gray) noexcept
        {
            UInt64 value = gray;
            for (UInt32 shift = 1; shift < 64; shift <<= 1)
            {
                value ^= value >> shift;
            }
            return value;
        }
    };
}
#endif  // ASL_ALGORITHMS_GRAYDECODEFAST_H
