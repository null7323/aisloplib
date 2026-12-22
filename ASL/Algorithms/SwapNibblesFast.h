// ASL/Algorithms/SwapNibblesFast.h
// 半字节交换
#ifndef ASL_ALGORITHMS_SWAPNIBBLESFAST_H
#define ASL_ALGORITHMS_SWAPNIBBLESFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>交换字节内高低半字节。</summary>
    /// <remarks>
    /// 交换两次必然还原，因此就地版本可以安全地重复调用；
    /// 它与 BcdEncode / BcdDecode 配合可快速处理高低位反接的数码管数据。
    /// </remarks>
    class SwapNibblesFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SwapNibblesFast() = delete;
        /// <summary>交换一个字节的高低半字节。</summary>
        /// <param name="value">输入字节。</param>
        /// <returns>高低半字节对调后的字节。</returns>
        [[nodiscard]] static ASL::Byte Byte(ASL::Byte value) noexcept
        {
            return static_cast<ASL::Byte>((value << 4) | (value >> 4));
        }
        /// <summary>批量交换，结果写入独立缓冲。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>写入的字节数；指针为空时返回 0。</returns>
        static SizeType Array(ASL::Byte* destination, const ASL::Byte* source,
                              SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Byte(source[index]);
            }
            return count;
        }
        /// <summary>就地交换。</summary>
        /// <param name="data">待处理的数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>被改写的字节数；指针为空时返回 0。</returns>
        static SizeType InPlace(ASL::Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                data[index] = Byte(data[index]);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_SWAPNIBBLESFAST_H
