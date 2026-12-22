// ASL/Runtime/ByteSwapLite.h
// 字节序翻转工具
#ifndef ASL_RUNTIME_BYTESWAPLITE_H
#define ASL_RUNTIME_BYTESWAPLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>字节序翻转工具工具。</summary>
    class ByteSwapLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteSwapLite() = delete;
        /// <summary>翻转 16 位整数字节序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节交换后的值。</returns>
        [[nodiscard]] static UInt16 Swap16(UInt16 value) noexcept
        {
            return static_cast<UInt16>((value << 8) | (value >> 8));
        }
        /// <summary>翻转 32 位整数字节序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节交换后的值。</returns>
        [[nodiscard]] static UInt32 Swap32(UInt32 value) noexcept
        {
            return ((value & 0x000000FFu) << 24) | ((value & 0x0000FF00u) << 8) |
                   ((value & 0x00FF0000u) >> 8) | ((value & 0xFF000000u) >> 24);
        }
        /// <summary>翻转 64 位整数字节序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节交换后的值。</returns>
        [[nodiscard]] static UInt64 Swap64(UInt64 value) noexcept
        {
            return (static_cast<UInt64>(Swap32(static_cast<UInt32>(value))) << 32) |
                   static_cast<UInt64>(Swap32(static_cast<UInt32>(value >> 32)));
        }
    };
}
#endif  // ASL_RUNTIME_BYTESWAPLITE_H
