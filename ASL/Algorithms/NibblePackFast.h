// ASL/Algorithms/NibblePackFast.h
// 半字节打包
#ifndef ASL_ALGORITHMS_NIBBLEPACKFAST_H
#define ASL_ALGORITHMS_NIBBLEPACKFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把每元素 4 位的序列压进字节。</summary>
    /// <remarks>
    /// 两个半字节拼一个字节，低半字节存先出现的元素，因此
    /// "先写低位再写高位"的顺序与阅读顺序一致；奇数个元素时最后一个字节
    /// 的高半字节补 0，解包时按已知长度忽略即可。
    /// </remarks>
    class NibblePackFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NibblePackFast() = delete;
        /// <summary>打包半字节数组。</summary>
        /// <param name="packed">输出缓冲，长度不小于 (count + 1) / 2。</param>
        /// <param name="values">输入数组，取值须在 0..15。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的字节数。</returns>
        static SizeType Pack(Byte* packed, const Byte* values, SizeType count) noexcept
        {
            if (packed == nullptr || values == nullptr) { return 0; }
            const SizeType bytes = (count + 1) / 2;
            for (SizeType index = 0; index < bytes; ++index) { packed[index] = 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Byte value = static_cast<Byte>(values[index] & 0x0Fu);
                if ((index & 1u) == 0)
                {
                    packed[index / 2] = static_cast<Byte>(packed[index / 2] | value);
                }
                else
                {
                    packed[index / 2] =
                        static_cast<Byte>(packed[index / 2] | static_cast<Byte>(value << 4));
                }
            }
            return bytes;
        }
        /// <summary>统计打包后字节数。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static SizeType ByteCount(SizeType count) noexcept
        {
            return (count + 1) / 2;
        }
        /// <summary>取第 index 个半字节。</summary>
        /// <param name="packed">打包数据。</param>
        /// <param name="index">元素下标。</param>
        /// <returns>半字节值。</returns>
        [[nodiscard]] static Byte Get(const Byte* packed, SizeType index) noexcept
        {
            if (packed == nullptr) { return 0; }
            const Byte byte = packed[index / 2];
            return static_cast<Byte>((index & 1u) == 0 ? (byte & 0x0Fu) : ((byte >> 4) & 0x0Fu));
        }
    };
}
#endif  // ASL_ALGORITHMS_NIBBLEPACKFAST_H
