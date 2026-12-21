// ============================================================================
//  ASL/Scripting/ScriptOperandFast.h
//  虚拟机操作数字压缩与变长流：标签+56 位负载打包及紧凑读写
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  字节码常量索引、寄存器号与小立即数通常远小于 64 位，但固定宽度存储
//  会放大指令体积；类型标签又常与负载一起传递。本文件提供高 8 位标签
//  加低 56 位负载的单字打包，以及"标签 + 宽度 + 小端负载"的紧凑字节流
//  读写，按负载实际位数写 1..8 字节，失败不改游标。
// ============================================================================
#ifndef ASL_SCRIPTING_SCRIPTOPERANDFAST_H
#define ASL_SCRIPTING_SCRIPTOPERANDFAST_H

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>带类型标签的紧凑操作数打包与流读写工具。</summary>
    class ScriptOperandFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ScriptOperandFast() = delete;

        /// <summary>把 8 位标签与低 56 位负载打包为 UInt64。</summary>
        /// <param name="tag">操作类型标签。</param>
        /// <param name="payload">负载，仅低 56 位有效。</param>
        /// <returns>打包结果。</returns>
        [[nodiscard]] static UInt64 Pack(UInt8 tag, UInt64 payload) noexcept
        {
            return (static_cast<UInt64>(tag) << 56) | (payload & 0x00FFFFFFFFFFFFFFull);
        }

        /// <summary>提取打包操作数的标签。</summary>
        /// <param name="operand">打包值。</param>
        /// <returns>高 8 位标签。</returns>
        [[nodiscard]] static UInt8 Tag(UInt64 operand) noexcept
        {
            return static_cast<UInt8>(operand >> 56);
        }

        /// <summary>提取打包操作数的 56 位负载。</summary>
        /// <param name="operand">打包值。</param>
        /// <returns>低 56 位负载。</returns>
        [[nodiscard]] static UInt64 Payload(UInt64 operand) noexcept
        {
            return operand & 0x00FFFFFFFFFFFFFFull;
        }

        /// <summary>把三个 16 位寄存器号打包到一个 UInt64。</summary>
        /// <param name="first">第一操作数寄存器。</param>
        /// <param name="second">第二操作数寄存器。</param>
        /// <param name="third">目标寄存器。</param>
        /// <returns>每 16 位一槽的打包值。</returns>
        [[nodiscard]] static UInt64 PackRegisters(UInt16 first, UInt16 second,
                                                    UInt16 third) noexcept
        {
            return static_cast<UInt64>(first) |
                   (static_cast<UInt64>(second) << 16) |
                   (static_cast<UInt64>(third) << 32);
        }

        /// <summary>读取三寄存器打包值中的指定槽。</summary>
        /// <param name="packed">打包值。</param>
        /// <param name="index">槽序号 0..2。</param>
        /// <returns>对应 16 位寄存器号；越界返回 0。</returns>
        [[nodiscard]] static UInt16 RegisterAt(UInt64 packed,
                                                 SizeType index) noexcept
        {
            if (index >= 3) { return 0; }
            return static_cast<UInt16>((packed >> (index * 16)) & 0xFFFFu);
        }

        /// <summary>把标签与负载以最短小端形式写入字节流。</summary>
        /// <param name="buffer">输出缓冲。</param>
        /// <param name="capacity">输出缓冲容量。</param>
        /// <param name="tag">标签字节。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>写入字节数（2..9）；空指针或容量不足返回 0 且不写缓冲。</returns>
        [[nodiscard]] static SizeType Write(UInt8* buffer, SizeType capacity,
                                              UInt8 tag, UInt64 payload) noexcept
        {
            if (buffer == nullptr) { return 0; }
            SizeType width = 1;
            while (width < 8 && (payload >> (width * 8)) != 0) { ++width; }
            const SizeType total = width + 2;
            if (total > capacity) { return 0; }
            buffer[0] = tag;
            buffer[1] = static_cast<UInt8>(width);
            for (SizeType i = 0; i < width; ++i)
            {
                buffer[2 + i] = static_cast<UInt8>((payload >> (i * 8)) & 0xFFu);
            }
            return total;
        }

        /// <summary>从字节流读取一个紧凑操作数。</summary>
        /// <param name="buffer">字节流。</param>
        /// <param name="length">可用字节数。</param>
        /// <param name="offset">读写偏移，成功时推进。</param>
        /// <param name="tag">成功时写入标签。</param>
        /// <param name="payload">成功时写入负载。</param>
        /// <returns>读取成功返回 true；宽度非法或截断返回 false 且偏移不变。</returns>
        [[nodiscard]] static bool Read(const UInt8* buffer, SizeType length,
                                         SizeType& offset, UInt8& tag,
                                         UInt64& payload) noexcept
        {
            if (buffer == nullptr || offset + 2 > length ||
                offset + 2 < offset)
            {
                return false;
            }
            const UInt8 width = buffer[offset + 1];
            if (width == 0 || width > 8 || offset + 2 + width > length)
            {
                return false;
            }
            UInt64 value = 0;
            for (SizeType i = 0; i < width; ++i)
            {
                value |= static_cast<UInt64>(buffer[offset + 2 + i]) << (i * 8);
            }
            tag = buffer[offset];
            payload = value;
            offset += 2 + width;
            return true;
        }
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_SCRIPTOPERANDFAST_H
