// ASL/Cryptography/RotateBits.h
// 整数位循环旋转
#ifndef ASL_CRYPTOGRAPHY_ROTATEBITS_H
#define ASL_CRYPTOGRAPHY_ROTATEBITS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>整数位循环旋转工具。</summary>
    class RotateBits final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RotateBits() = delete;
        /// <summary>32 位值循环左移，移位量按 32 取模。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="shift">左移位数。</param>
        /// <returns>旋转结果。</returns>
        [[nodiscard]] static UInt32 Rotl32(UInt32 value, UInt32 shift) noexcept
        {
            const UInt32 s = shift & 31u;
            return s == 0 ? value : ((value << s) | (value >> (32u - s)));
        }
        /// <summary>32 位值循环右移，移位量按 32 取模。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="shift">右移位数。</param>
        /// <returns>旋转结果。</returns>
        [[nodiscard]] static UInt32 Rotr32(UInt32 value, UInt32 shift) noexcept
        {
            const UInt32 s = shift & 31u;
            return s == 0 ? value : ((value >> s) | (value << (32u - s)));
        }
        /// <summary>64 位值循环左移，移位量按 64 取模。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="shift">左移位数。</param>
        /// <returns>旋转结果。</returns>
        [[nodiscard]] static UInt64 Rotl64(UInt64 value, UInt32 shift) noexcept
        {
            const UInt32 s = shift & 63u;
            return s == 0 ? value : ((value << s) | (value >> (64u - s)));
        }
        /// <summary>64 位值循环右移，移位量按 64 取模。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="shift">右移位数。</param>
        /// <returns>旋转结果。</returns>
        [[nodiscard]] static UInt64 Rotr64(UInt64 value, UInt32 shift) noexcept
        {
            const UInt32 s = shift & 63u;
            return s == 0 ? value : ((value >> s) | (value << (64u - s)));
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_ROTATEBITS_H
