// ASL/Algorithms/NibbleUnpackFast.h
// 半字节解包
#ifndef ASL_ALGORITHMS_NIBBLEUNPACKFAST_H
#define ASL_ALGORITHMS_NIBBLEUNPACKFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把压缩的半字节序列还原成每元素一字节。</summary>
    /// <remarks>
    /// 与 NibblePackFast 严格对称：低半字节存先出现的元素，高半字节存后出现的元素；
    /// 元素个数为奇数时最后一个高半字节被忽略，因此结果与打包时补的零无关。
    /// </remarks>
    class NibbleUnpackFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NibbleUnpackFast() = delete;
        /// <summary>解包半字节序列。</summary>
        /// <param name="destination">输出数组，长度不小于 count。</param>
        /// <param name="packed">打包数据，长度不小于 ByteCount(count)。</param>
        /// <param name="count">需要解出的元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Unpack(Byte* destination, const Byte* packed, SizeType count) noexcept
        {
            if (destination == nullptr || packed == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Get(packed, index);
            }
            return count;
        }
        /// <summary>取第 index 个半字节。</summary>
        /// <param name="packed">打包数据。</param>
        /// <param name="index">元素下标。</param>
        /// <returns>半字节值，取值 0..15；空指针返回 0。</returns>
        [[nodiscard]] static Byte Get(const Byte* packed, SizeType index) noexcept
        {
            if (packed == nullptr) { return 0; }
            const Byte value = packed[index / 2];
            return static_cast<Byte>((index & 1u) == 0 ? (value & 0x0Fu) : ((value >> 4) & 0x0Fu));
        }
        /// <summary>统计解包 count 个元素所需的字节数。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static SizeType ByteCount(SizeType count) noexcept
        {
            return (count + 1) / 2;
        }
    };
}
#endif  // ASL_ALGORITHMS_NIBBLEUNPACKFAST_H
