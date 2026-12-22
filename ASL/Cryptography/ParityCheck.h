// ASL/Cryptography/ParityCheck.h
// 奇偶校验位计算
#ifndef ASL_CRYPTOGRAPHY_PARITYCHECK_H
#define ASL_CRYPTOGRAPHY_PARITYCHECK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>奇偶校验位计算工具。</summary>
    class ParityCheck final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ParityCheck() = delete;
        /// <summary>计算 32 位值的奇偶校验位（1 的个数为奇数时返回 1）。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>0 或 1。</returns>
        [[nodiscard]] static UInt8 ParityBit(UInt32 value) noexcept
        {
            UInt32 x = value;
            x ^= x >> 16;
            x ^= x >> 8;
            x ^= x >> 4;
            x ^= x >> 2;
            x ^= x >> 1;
            return static_cast<UInt8>(x & 1u);
        }
        /// <summary>判断 32 位值是否具有偶数个 1。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>偶校验成立返回 true。</returns>
        [[nodiscard]] static bool IsEven(UInt32 value) noexcept
        {
            return ParityBit(value) == 0;
        }
        /// <summary>计算 64 位值全部字节合并后的奇偶校验位。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>0 或 1。</returns>
        [[nodiscard]] static UInt8 FoldParity(UInt64 value) noexcept
        {
            UInt8 parity = 0;
            for (int i = 0; i < 8; ++i)
            {
                parity = static_cast<UInt8>(parity ^
                    ParityBit(static_cast<UInt32>((value >> (i * 8)) & 0xFFu)));
            }
            return parity;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_PARITYCHECK_H
