// ASL/Buffers/XorMaskBytes.h
// 字节异或掩码
#ifndef ASL_BUFFERS_XORMASKBYTES_H
#define ASL_BUFFERS_XORMASKBYTES_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Buffers
{
    /// <summary>字节异或掩码。</summary>
    class XorMaskBytes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorMaskBytes() = delete;
        /// <summary>字节异或掩码（原地修改）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="mask">异或掩码。</param>
        /// <returns>无返回值。</returns>
        static void Apply(UInt8* data, SizeType length, UInt8 mask) noexcept
        {
                if (data == nullptr) { return; }
                for (SizeType i = 0; i < length; ++i)
                {
                    const UInt8 byte = data[i];
                    data[i] = (byte ^ mask);
                }
        }
        /// <summary>对单字节施加同一变换。</summary>
        /// <param name="byte">输入字节。</param>
        /// <param name="mask">异或掩码。</param>
        /// <returns>变换结果。</returns>
        [[nodiscard]] static UInt8 TransformByte(UInt8 byte , UInt8 mask) noexcept
        {
                return static_cast<UInt8>(byte ^ mask);
        }
        /// <summary>判定单字节变换后是否不变。</summary>
        /// <param name="byte">输入字节。</param>
        /// <param name="mask">变换参数。</param>
        /// <returns>保持不变返回 true。</returns>
        [[nodiscard]] static bool IsInvariant(UInt8 byte , UInt8 mask) noexcept
        {
                return mask == 0;
        }
        /// <summary>按字节批量施加变换到 64 位字。</summary>
        /// <param name="word">输入字。</param>
        /// <param name="mask">变换参数。</param>
        /// <returns>变换后的字。</returns>
        [[nodiscard]] static UInt64 TransformWord(UInt64 word , UInt8 mask) noexcept
        {
                UInt64 expanded = 0x0101010101010101ull * static_cast<UInt64>(mask); return word ^ expanded;
        }
    };
}
#endif  // ASL_BUFFERS_XORMASKBYTES_H
