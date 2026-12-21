// ============================================================================
//  ASL/Scripting/BytecodeWalkFast.h
//  字节码宽度表遍历：单遍指令计数、对齐检查与操作码统计
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  反汇编、校验器与热点扫描都需要按操作码宽度表从字节码流逐条推进。
//  每次手写 switch 解析宽度会重复边界判断且容易漏掉截断指令；本文件
//  接受调用方提供的 256 项宽度表，单遍推进 pc，提供指令数、完整性、
//  指定操作码计数与下一条定位，全部无分配且不依赖具体 VM 指令枚举。
// ============================================================================
#ifndef ASL_SCRIPTING_BYTECODEWALKFAST_H
#define ASL_SCRIPTING_BYTECODEWALKFAST_H

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>按外部宽度表遍历字节码的工具。</summary>
    class BytecodeWalkFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BytecodeWalkFast() = delete;

        /// <summary>检查宽度表中每项是否在 1..8 字节范围内。</summary>
        /// <param name="widths">宽度表。</param>
        /// <param name="count">表长度。</param>
        /// <returns>全部有效返回 true；空指针或零长度返回 false。</returns>
        [[nodiscard]] static bool IsValidWidthTable(const UInt8* widths,
                                                      SizeType count) noexcept
        {
            if (widths == nullptr || count == 0) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (widths[i] == 0 || widths[i] > 8) { return false; }
            }
            return true;
        }

        /// <summary>从字节码缓冲读取下一条指令。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节码长度。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <param name="pc">读写程序计数器，成功时推进到下一条。</param>
        /// <param name="start">成功时写入本条指令起始偏移。</param>
        /// <param name="opcode">成功时写入操作码。</param>
        /// <returns>指令完整且操作码有效返回 true；越界返回 false。</returns>
        [[nodiscard]] static bool Next(const UInt8* code, SizeType length,
                                         const UInt8* widths, SizeType widthCount,
                                         SizeType& pc, SizeType& start,
                                         UInt8& opcode) noexcept
        {
            if (code == nullptr || widths == nullptr || pc >= length)
            {
                return false;
            }
            const UInt8 op = code[pc];
            if (static_cast<SizeType>(op) >= widthCount) { return false; }
            const SizeType width = widths[op];
            if (width == 0 || width > 8 || width > length - pc) { return false; }
            start = pc;
            opcode = op;
            pc += width;
            return true;
        }

        /// <summary>统计字节码中完整指令的条数。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <returns>指令条数；尾部截断或非法操作码时返回已解析条数。</returns>
        [[nodiscard]] static SizeType Count(const UInt8* code, SizeType length,
                                              const UInt8* widths,
                                              SizeType widthCount) noexcept
        {
            SizeType pc = 0;
            SizeType start = 0;
            UInt8 op = 0;
            SizeType instructions = 0;
            while (Next(code, length, widths, widthCount, pc, start, op))
            {
                ++instructions;
            }
            return instructions;
        }

        /// <summary>判断字节码能否被宽度表正好完整覆盖。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <returns>无截断且无非法操作码返回 true；空字节码返回 true。</returns>
        [[nodiscard]] static bool IsAligned(const UInt8* code, SizeType length,
                                              const UInt8* widths,
                                              SizeType widthCount) noexcept
        {
            SizeType pc = 0;
            SizeType start = 0;
            UInt8 op = 0;
            while (pc < length)
            {
                if (!Next(code, length, widths, widthCount, pc, start, op))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>统计指定操作码出现次数。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <param name="target">目标操作码。</param>
        /// <returns>完整指令中目标操作码出现次数。</returns>
        [[nodiscard]] static SizeType CountOpcode(const UInt8* code,
                                                    SizeType length,
                                                    const UInt8* widths,
                                                    SizeType widthCount,
                                                    UInt8 target) noexcept
        {
            SizeType pc = 0;
            SizeType start = 0;
            UInt8 op = 0;
            SizeType total = 0;
            while (Next(code, length, widths, widthCount, pc, start, op))
            {
                if (op == target) { ++total; }
            }
            return total;
        }
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_BYTECODEWALKFAST_H
