// ASL/Algorithms/XorChecksumFast.h
// 异或校验
#ifndef ASL_ALGORITHMS_XORCHECKSUMFAST_H
#define ASL_ALGORITHMS_XORCHECKSUMFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>异或校验和：所有字节逐位异或的结果。</summary>
    /// <remarks>
    /// 异或与结合顺序无关，因此可以按 64 位字先异或再折回字节，
    /// 也可以分段累加后与其他段的结果再异或；
    /// 单个字节出错必然被检出，偶数个同位置翻转则会互相抵消。
    /// </remarks>
    class XorChecksumFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorChecksumFast() = delete;
        /// <summary>计算一段数据的异或校验和。</summary>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>异或校验和；指针为空时返回 0。</returns>
        [[nodiscard]] static Byte Compute(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            return Accumulate(0, data, count);
        }
        /// <summary>按 64 位字计算异或校验和（结果与逐字节一致）。</summary>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>异或校验和；指针为空时返回 0。</returns>
        [[nodiscard]] static Byte Block(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            UInt64 accumulator = 0;
            const SizeType words = count / sizeof(UInt64);
            for (SizeType index = 0; index < words; ++index)
            {
                UInt64 word = 0;
                std::memcpy(&word, data + index * sizeof(UInt64), sizeof(UInt64));
                accumulator ^= word;
            }
            Byte result = 0;
            for (SizeType byte = 0; byte < sizeof(UInt64); ++byte)
            {
                result = static_cast<Byte>(result ^ ((accumulator >> (byte * 8)) & 0xFFu));
            }
            for (SizeType index = words * sizeof(UInt64); index < count; ++index)
            {
                result = static_cast<Byte>(result ^ data[index]);
            }
            return result;
        }
        /// <summary>在已有校验和上继续累加。</summary>
        /// <param name="seed">初始校验和，首次调用传 0。</param>
        /// <param name="data">数据缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>累加后的校验和；指针为空时原值返回。</returns>
        [[nodiscard]] static Byte Accumulate(Byte seed, const Byte* data,
                                             SizeType count) noexcept
        {
            if (data == nullptr) { return seed; }
            Byte result = seed;
            for (SizeType index = 0; index < count; ++index)
            {
                result = static_cast<Byte>(result ^ data[index]);
            }
            return result;
        }
    };
}
#endif  // ASL_ALGORITHMS_XORCHECKSUMFAST_H
