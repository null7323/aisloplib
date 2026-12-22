// ASL/Algorithms/BcdEncodeFast.h
// BCD 编码
#ifndef ASL_ALGORITHMS_BCDENCODEFAST_H
#define ASL_ALGORITHMS_BCDENCODEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把 0..99 的十进制数编码成压缩 BCD 字节。</summary>
    /// <remarks>
    /// 高半字节放十位、低半字节放个位，与常见 LCD / RTC 数码管寄存器一致；
    /// 大于 99 的输入按 99 处理（饱和），这样编码结果始终是合法 BCD。
    /// </remarks>
    class BcdEncodeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BcdEncodeFast() = delete;
        /// <summary>把一个十进制数编码成一个 BCD 字节。</summary>
        /// <param name="value">输入值，取值 0..99，超出按 99 处理。</param>
        /// <returns>高半字节十位、低半字节个位的字节。</returns>
        [[nodiscard]] static ASL::Byte Byte(ASL::Byte value) noexcept
        {
            const ASL::Byte clamped = value > 99 ? static_cast<ASL::Byte>(99) : value;
            return static_cast<ASL::Byte>(((clamped / 10) << 4) | (clamped % 10));
        }
        /// <summary>批量编码，每个元素写一个 BCD 字节。</summary>
        /// <param name="destination">目标缓冲，长度不小于 count。</param>
        /// <param name="values">输入数组，取值 0..99。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的字节数；指针为空时返回 0。</returns>
        static SizeType Array(ASL::Byte* destination, const ASL::Byte* values,
                              SizeType count) noexcept
        {
            if (destination == nullptr || values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Byte(values[index]);
            }
            return count;
        }
        /// <summary>统计编码后的字节数。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>所需字节数，每个元素占一个字节。</returns>
        [[nodiscard]] static SizeType ByteCount(SizeType count) noexcept
        {
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_BCDENCODEFAST_H
