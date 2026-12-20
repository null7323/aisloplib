// ============================================================================
//  ASL/Buffers/ByteSwapFast.h
//  字节序翻转快速路径：16/32/64 位纯移位实现与数组批量翻转
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  解析大端网络字段、读取小端文件头以及跨平台哈希时需要在两种字节序间
//  转换。编译器内建函数在不同工具链名称不一；本文件用常量移位与掩码
//  实现无分支翻转，并给出数组批量版本，避免逐元素函数调用开销。
// ============================================================================
#ifndef ASL_BUFFERS_BYTESWAPFAST_H
#define ASL_BUFFERS_BYTESWAPFAST_H

#include "../Core/Types.h"

namespace ASL::Buffers
{
    /// <summary>16/32/64 位整数字节序翻转工具。</summary>
    class ByteSwapFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteSwapFast() = delete;

        /// <summary>翻转 16 位整数的高低字节。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节序翻转后的值。</returns>
        [[nodiscard]] static UInt16 Swap16(UInt16 value) noexcept
        {
            return static_cast<UInt16>((value >> 8) | (value << 8));
        }

        /// <summary>翻转 32 位整数的四个字节。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节序翻转后的值。</returns>
        [[nodiscard]] static UInt32 Swap32(UInt32 value) noexcept
        {
            return ((value & 0x000000FFu) << 24) |
                   ((value & 0x0000FF00u) << 8) |
                   ((value & 0x00FF0000u) >> 8) |
                   ((value & 0xFF000000u) >> 24);
        }

        /// <summary>翻转 64 位整数的八个字节。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节序翻转后的值。</returns>
        [[nodiscard]] static UInt64 Swap64(UInt64 value) noexcept
        {
            value = ((value & 0x00FF00FF00FF00FFull) << 8) |
                    ((value & 0xFF00FF00FF00FF00ull) >> 8);
            value = ((value & 0x0000FFFF0000FFFFull) << 16) |
                    ((value & 0xFFFF0000FFFF0000ull) >> 16);
            return (value << 32) | (value >> 32);
        }

        /// <summary>原地翻转 16 位整型数组的每个元素。</summary>
        /// <param name="values">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Swap16Array(UInt16* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { values[i] = Swap16(values[i]); }
            return count;
        }

        /// <summary>原地翻转 32 位整型数组的每个元素。</summary>
        /// <param name="values">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Swap32Array(UInt32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { values[i] = Swap32(values[i]); }
            return count;
        }

        /// <summary>原地翻转 64 位整型数组的每个元素。</summary>
        /// <param name="values">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Swap64Array(UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { values[i] = Swap64(values[i]); }
            return count;
        }
    };
}  // namespace ASL::Buffers

#endif  // ASL_BUFFERS_BYTESWAPFAST_H
