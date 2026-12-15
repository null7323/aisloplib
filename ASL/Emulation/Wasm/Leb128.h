#pragma once

// ============================================================================
//  ASL/Emulation/Wasm/Leb128.h
//  LEB128 变长整数编解码（WASM/DWARF 通用格式）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Emulation/Wasm 的模块解码、DWARF 调试信息都依赖 LEB128 变长编码。手写时
//  容易出现高位截断、终止位判断错误。本文件提供无状态编解码，可用 Python
//  独立实现逐值对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 无符号 LEB128：每次取 7 位，bit7 表示继续；
//  * 编码循环右移 7 位直到值为 0；
//  * 解码用 UInt64 累加防止 32 位溢出。
//
//  边界
//  --------------------------------------------------------------------------
//  输入超过 10 字节或值溢出 32 位返回 false。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Emulation::Wasm
{
    /// <summary>LEB128 编解码器。</summary>
    class Leb128 final
    {
    public:
        /// <summary>构造 <c>Leb128</c>：按参数初始化实例。</summary>
        Leb128() = delete;

        /// <summary>编码无符号整数。</summary>
        /// <param name="value">值。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        [[nodiscard]] static SizeType EncodeUInt32(UInt32 value, UInt8* output, SizeType capacity)
        {
            if (output == nullptr || capacity == 0) { return 0; }
            SizeType count = 0;
            do
            {
                if (count >= capacity) { return 0; }
                UInt8 byte = static_cast<UInt8>(value & 0x7fu);
                value >>= 7;
                if (value != 0) { byte |= 0x80u; }
                output[count++] = byte;
            } while (value != 0);
            return count;
        }

        /// <summary>解码无符号整数。</summary>
        /// <param name="bytes">字节起始。</param>
        /// <param name="size">可用字节数。</param>
        /// <param name="consumed">实际消费字节数。</param>
        /// <param name="output">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool DecodeUInt32(const UInt8* bytes, SizeType size,
                                               SizeType& consumed, UInt32& output) noexcept
        {
            consumed = 0;
            output = 0;
            if (bytes == nullptr || size == 0) { return false; }
            UInt64 result = 0;
            for (SizeType i = 0; i < size && i < 10; ++i)
            {
                const UInt8 byte = bytes[i];
                result |= (static_cast<UInt64>(byte & 0x7fu) << (7 * i));
                consumed = i + 1;
                if ((byte & 0x80u) == 0)
                {
                    if (result > 0xFFFFFFFFull) { return false; }
                    output = static_cast<UInt32>(result);
                    return true;
                }
            }
            return false;
        }
    };
}  // namespace ASL::Emulation::Wasm
