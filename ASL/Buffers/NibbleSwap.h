// ASL/Buffers/NibbleSwap.h
// 半字节交换
#ifndef ASL_BUFFERS_NIBBLESWAP_H
#define ASL_BUFFERS_NIBBLESWAP_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Buffers
{
    /// <summary>半字节交换。</summary>
    class NibbleSwap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NibbleSwap() = delete;
        /// <summary>半字节交换（原地修改）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>无返回值。</returns>
        static void Apply(UInt8* data, SizeType length) noexcept
        {
                if (data == nullptr) { return; }
                for (SizeType i = 0; i < length; ++i)
                {
                    const UInt8 byte = data[i];
                    data[i] = static_cast<UInt8>((byte << 4) | (byte >> 4));
                }
        }
        /// <summary>对单字节施加同一变换。</summary>
        /// <param name="byte">输入字节。</param>
        /// <returns>变换结果。</returns>
        [[nodiscard]] static UInt8 TransformByte(UInt8 byte) noexcept
        {
                return static_cast<UInt8>((byte << 4) | (byte >> 4));
        }
        /// <summary>判定单字节变换后是否不变。</summary>
        /// <param name="byte">输入字节。</param>
        /// <returns>保持不变返回 true。</returns>
        [[nodiscard]] static bool IsInvariant(UInt8 byte) noexcept
        {
                return (byte & 0x0Fu) == (byte >> 4);
        }
        /// <summary>按字节批量施加变换到 64 位字。</summary>
        /// <param name="word">输入字。</param>
        /// <returns>变换后的字。</returns>
        [[nodiscard]] static UInt64 TransformWord(UInt64 word) noexcept
        {
                UInt64 result = 0;
                for (SizeType i = 0; i < 8; ++i)
                {
                    const UInt8 b = static_cast<UInt8>((word >> (i * 8)) & 0xFFu);
                    result |= static_cast<UInt64>(static_cast<UInt8>((b << 4) | (b >> 4))) << (i * 8);
                }
                return result;
        }
    };
}
#endif  // ASL_BUFFERS_NIBBLESWAP_H
