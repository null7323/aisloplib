// ASL/Algorithms/Adler32CombineFast.h
// Adler-32 增量与合并
#ifndef ASL_ALGORITHMS_ADLER32COMBINEFAST_H
#define ASL_ALGORITHMS_ADLER32COMBINEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>Adler-32 的增量更新与分段合并。</summary>
    /// <remarks>
    /// 初始值为 1（低 16 位）而不是 0，因此 merge 时必须先减掉那个 1；
    /// 合并公式 s2' = s2a + s2b + len2 * (s1a - 1) 只在两段校验和都来自
    /// 同一套模 65521 表示时成立，跨实现拼接前请先把两值都归一化。
    /// </remarks>
    class Adler32CombineFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Adler32CombineFast() = delete;
        /// <summary>把两段连续数据的 Adler-32 合并。</summary>
        /// <param name="first">前一段的校验和。</param>
        /// <param name="second">后一段的校验和。</param>
        /// <param name="secondLength">后一段的字节数。</param>
        /// <returns>两段拼接后的校验和。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 first, UInt32 second,
                                            SizeType secondLength) noexcept
        {
            constexpr UInt64 base = 65521u;
            const UInt64 sum1First = first & 0xFFFFu;
            const UInt64 sum2First = (first >> 16) & 0xFFFFu;
            const UInt64 sum1Second = second & 0xFFFFu;
            const UInt64 sum2Second = (second >> 16) & 0xFFFFu;
            const UInt64 length = secondLength % base;
            const UInt64 sum1 = (sum1First + sum1Second + base - 1) % base;
            const UInt64 sum2 = (sum2First + sum2Second +
                                 length * ((sum1First + base - 1) % base)) % base;
            return static_cast<UInt32>((sum2 << 16) | sum1);
        }
        /// <summary>在已有校验和上继续累加。</summary>
        /// <param name="checksum">上一段的校验和，首次调用传 1。</param>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>累加后的校验和；指针为空时原值返回。</returns>
        [[nodiscard]] static UInt32 Update(UInt32 checksum, const Byte* data,
                                           SizeType count) noexcept
        {
            if (data == nullptr) { return checksum; }
            constexpr UInt32 base = 65521u;
            UInt32 sum1 = (checksum & 0xFFFFu) % base;
            UInt32 sum2 = ((checksum >> 16) & 0xFFFFu) % base;
            for (SizeType index = 0; index < count; ++index)
            {
                sum1 += data[index];
                sum1 %= base;
                sum2 += sum1;
                sum2 %= base;
            }
            return (sum2 << 16) | sum1;
        }
        /// <summary>把两个累加和打包成规范的 Adler-32 值。</summary>
        /// <param name="sum1">字节累加和。</param>
        /// <param name="sum2">字节累加和的累加和。</param>
        /// <returns>高 16 位为 sum2、低 16 位为 sum1 的校验和。</returns>
        [[nodiscard]] static UInt32 Finalize(UInt32 sum1, UInt32 sum2) noexcept
        {
            return ((sum2 % 65521u) << 16) | (sum1 % 65521u);
        }
    };
}
#endif  // ASL_ALGORITHMS_ADLER32COMBINEFAST_H
