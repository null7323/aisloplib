// ASL/Algorithms/GrayEncodeFast.h
// 格雷码编码
#ifndef ASL_ALGORITHMS_GRAYENCODEFAST_H
#define ASL_ALGORITHMS_GRAYENCODEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>二进制整数转格雷码。</summary>
    /// <remarks>
    /// 格雷码等于"原值异或其右移一位"，相邻整数只差一位，
    /// 便于跨时钟域采样与旋转编码器读数，全程单条表达式无分支。
    /// 结果与 GrayDecodeFast 互为逆运算，往返变换可以无损还原原值；
    /// 64 位版本使用同样的位移量，只是把宽度换成 64。
    /// </remarks>
    class GrayEncodeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GrayEncodeFast() = delete;
        /// <summary>把 32 位二进制数编码成格雷码。</summary>
        /// <param name="value">二进制数值。</param>
        /// <returns>对应的格雷码。</returns>
        [[nodiscard]] static UInt32 Encode(UInt32 value) noexcept
        {
            return value ^ (value >> 1);
        }
        /// <summary>批量编码成格雷码。</summary>
        /// <param name="destination">输出数组，长度不小于 count。</param>
        /// <param name="source">输入数组，长度不小于 count。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType EncodeArray(UInt32* destination, const UInt32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Encode(source[index]);
            }
            return count;
        }
        /// <summary>把 64 位二进制数编码成格雷码。</summary>
        /// <param name="value">二进制数值。</param>
        /// <returns>对应的 64 位格雷码。</returns>
        [[nodiscard]] static UInt64 Encode64(UInt64 value) noexcept
        {
            return value ^ (value >> 1);
        }
    };
}
#endif  // ASL_ALGORITHMS_GRAYENCODEFAST_H
