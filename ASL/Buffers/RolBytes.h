// ASL/Buffers/RolBytes.h
// 字节循环左移
#ifndef ASL_BUFFERS_ROLBYTES_H
#define ASL_BUFFERS_ROLBYTES_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Buffers
{
    /// <summary>字节循环左移。</summary>
    class RolBytes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RolBytes() = delete;
        /// <summary>字节循环左移（原地修改）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="shift">左移位宽。</param>
        /// <returns>无返回值。</returns>
        static void Apply(UInt8* data, SizeType length, UInt32 shift) noexcept
        {
                if (data == nullptr) { return; }
                if (shift == 0) { return; } if (shift >= 8) { shift %= 8; } for (SizeType i = 0; i < length; ++i)
                {
                    const UInt8 byte = data[i];
                    data[i] = static_cast<UInt8>((byte << shift) | (byte >> (8 - shift)));
                }
        }
        /// <summary>对单字节施加同一变换。</summary>
        /// <param name="byte">输入字节。</param>
        /// <param name="shift">左移位宽。</param>
        /// <returns>变换结果。</returns>
        [[nodiscard]] static UInt8 TransformByte(UInt8 byte, UInt32 shift) noexcept
        {
                const UInt32 k = shift & 7u; return static_cast<UInt8>((byte << k) | (byte >> ((8u - k) & 7u)));
        }
        /// <summary>判定单字节变换后是否不变。</summary>
        /// <param name="byte">输入字节。</param>
        /// <param name="mask">变换参数。</param>
        /// <returns>保持不变返回 true。</returns>
        [[nodiscard]] static bool IsInvariant(UInt8 byte, UInt32 shift) noexcept
        {
                return (shift & 7u) == 0;
        }
        /// <summary>按字节批量施加变换到 64 位字。</summary>
        /// <param name="word">输入字。</param>
        /// <param name="mask">变换参数。</param>
        /// <returns>变换后的字。</returns>
        [[nodiscard]] static UInt64 TransformWord(UInt64 word, UInt32 shift) noexcept
        {
                UInt64 result = 0;
                for (SizeType i = 0; i < 8; ++i)
                {
                    const UInt32 k = shift & 7u;
                    const UInt8 b = static_cast<UInt8>((word >> (i * 8)) & 0xFFu);
                    result |= static_cast<UInt64>(static_cast<UInt8>((b << k) | (b >> ((8u - k) & 7u)))) << (i * 8);
                }
                return result;
        }
    };
}
#endif  // ASL_BUFFERS_ROLBYTES_H
