// ASL/Algorithms/Fletcher16Fast.h
// Fletcher-16 校验
#ifndef ASL_ALGORITHMS_FLETCHER16FAST_H
#define ASL_ALGORITHMS_FLETCHER16FAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>Fletcher-16 校验和：两组模 255 累加和拼成一个 16 位值。</summary>
    /// <remarks>
    /// 低字节是字节和、高字节是"字节和的累加和"，两者都以 255 为模，
    /// 因为 255 不是 2 的幂，所以单比特错误、字节调序都必然被检出；
    /// 累加过程用"减法代替取模"，每步只需一次比较与一次减法。
    /// </remarks>
    class Fletcher16Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Fletcher16Fast() = delete;
        /// <summary>计算一段数据的 Fletcher-16 校验和。</summary>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>校验和；指针为空时返回 0。</returns>
        [[nodiscard]] static UInt32 Compute(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            return Update(0, data, count);
        }
        /// <summary>在已有校验和上继续累加。</summary>
        /// <param name="checksum">上一段的校验和，首次调用传 0。</param>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>累加后的校验和；指针为空时原值返回。</returns>
        [[nodiscard]] static UInt32 Update(UInt32 checksum, const Byte* data,
                                           SizeType count) noexcept
        {
            if (data == nullptr) { return checksum & 0xFFFFu; }
            UInt32 sum1 = checksum & 0xFFu;
            UInt32 sum2 = (checksum >> 8) & 0xFFu;
            for (SizeType index = 0; index < count; ++index)
            {
                sum1 += data[index];
                if (sum1 >= 255u) { sum1 -= 255u; }
                sum2 += sum1;
                if (sum2 >= 255u) { sum2 -= 255u; }
            }
            return (sum2 << 8) | sum1;
        }
        /// <summary>把两段连续数据的校验和合并成一个。</summary>
        /// <param name="first">前一段的校验和。</param>
        /// <param name="second">后一段的校验和。</param>
        /// <param name="secondLength">后一段的字节数。</param>
        /// <returns>两段拼接后的校验和。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 first, UInt32 second,
                                            SizeType secondLength) noexcept
        {
            const UInt64 sum1 = (first & 0xFFu) + (second & 0xFFu);
            const UInt64 term = secondLength % 255u;
            const UInt64 sum2 = ((first >> 8) & 0xFFu) + ((second >> 8) & 0xFFu) +
                                term * (first & 0xFFu);
            return static_cast<UInt32>(((sum2 % 255u) << 8) | (sum1 % 255u));
        }
    };
}
#endif  // ASL_ALGORITHMS_FLETCHER16FAST_H
