// ASL/Algorithms/Fletcher32Fast.h
// Fletcher-32 校验
#ifndef ASL_ALGORITHMS_FLETCHER32FAST_H
#define ASL_ALGORITHMS_FLETCHER32FAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>Fletcher-32 校验和：两组模 65535 累加和拼成一个 32 位值。</summary>
    /// <remarks>
    /// 结构与 Fletcher-16 相同，只是模数换成 65535、半字宽度换成 16 位；
    /// 单步被加数最多 65534 + 255，仍在 32 位范围内，因此不必升到 64 位，
    /// 只有 Combine 里乘长度时用 64 位接一下。
    /// </remarks>
    class Fletcher32Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Fletcher32Fast() = delete;
        /// <summary>计算一段数据的 Fletcher-32 校验和。</summary>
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
            if (data == nullptr) { return checksum; }
            UInt32 sum1 = checksum & 0xFFFFu;
            UInt32 sum2 = (checksum >> 16) & 0xFFFFu;
            sum1 %= 65535u;
            sum2 %= 65535u;
            for (SizeType index = 0; index < count; ++index)
            {
                sum1 += data[index];
                if (sum1 >= 65535u) { sum1 -= 65535u; }
                sum2 += sum1;
                if (sum2 >= 65535u) { sum2 -= 65535u; }
            }
            return (sum2 << 16) | sum1;
        }
        /// <summary>把两段连续数据的校验和合并成一个。</summary>
        /// <param name="first">前一段的校验和。</param>
        /// <param name="second">后一段的校验和。</param>
        /// <param name="secondLength">后一段的字节数。</param>
        /// <returns>两段拼接后的校验和。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 first, UInt32 second,
                                            SizeType secondLength) noexcept
        {
            const UInt64 sum1 = (first & 0xFFFFu) + (second & 0xFFFFu);
            const UInt64 term = secondLength % 65535u;
            const UInt64 sum2 = ((first >> 16) & 0xFFFFu) + ((second >> 16) & 0xFFFFu) +
                                term * (first & 0xFFFFu);
            return static_cast<UInt32>(((sum2 % 65535u) << 16) | (sum1 % 65535u));
        }
    };
}
#endif  // ASL_ALGORITHMS_FLETCHER32FAST_H
