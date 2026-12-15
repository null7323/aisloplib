#pragma once

// ============================================================================
//  ASL/Emulation/Wasm/WasmInterpreter.h
//  WASM 迷你解释器：i32.const / i32.add / i32.sub / end
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Emulation/RiscV 有完整 RV32 解释器；WASM 作为另一主流字节码，需要最小
//  执行核心来验证解码与栈语义。本文件只实现三条整数指令，配合 WASM 模块
//  解码器可构成最小可运行链，可用 Python 独立解释器对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 跳过 locals 声明（简化为 0 个局部变量组）；
//  * i32.const 后跟 LEB128 立即数；add/sub 弹 2 压 1；end 结束；
//  * 栈用 UInt32 数组，结果取栈顶。
//
//  边界
//  --------------------------------------------------------------------------
//  栈溢出/下溢返回 false；字节截断返回 false。
// ============================================================================

#include "../../Core/Types.h"
#include "Leb128.h"

namespace ASL::Emulation::Wasm
{
    /// <summary>WASM 迷你执行结果。</summary>
    struct WasmExecutionResult
    {
        /// <summary>是否成功。</summary>
        bool Success = false;
        /// <summary>栈顶结果。</summary>
        UInt32 Value = 0;
    };

    /// <summary>WASM 迷你解释器。</summary>
    class WasmInterpreter final
    {
    public:
        /// <summary>构造 <c>WasmInterpreter</c>：按参数初始化实例。</summary>
        WasmInterpreter() = delete;

        /// <summary>执行一段函数体字节码。</summary>
        /// <param name="bytes">字节起始（含 locals 声明）。</param>
        /// <param name="size">字节数。</param>
        /// <returns>执行结果。</returns>
        [[nodiscard]] static WasmExecutionResult Run(const UInt8* bytes, SizeType size) noexcept
        {
            WasmExecutionResult result;
            if (bytes == nullptr || size == 0) { return result; }
            SizeType cursor = 0;
            // 跳过 locals 声明（0 组）
            SizeType consumed = 0;
            UInt32 localGroups = 0;
            if (!Leb128::DecodeUInt32(bytes, size, consumed, localGroups)) { return result; }
            cursor = consumed;
            for (UInt32 group = 0; group < localGroups; ++group)
            {
                UInt32 count = 0;
                if (!Leb128::DecodeUInt32(bytes + cursor, size - cursor, consumed, count)) { return result; }
                cursor += consumed;
                if (cursor >= size) { return result; }
                ++cursor;   // 跳过 value type
            }

            UInt32 stack[64] = {0};
            SizeType depth = 0;
            while (cursor < size)
            {
                const UInt8 opcode = bytes[cursor++];
                if (opcode == 0x0b)   // end
                {
                    break;
                }
                if (opcode == 0x41)   // i32.const
                {
                    UInt32 value = 0;
                    if (!Leb128::DecodeUInt32(bytes + cursor, size - cursor, consumed, value))
                    {
                        return result;
                    }
                    cursor += consumed;
                    if (depth >= 64) { return result; }
                    stack[depth++] = value;
                }
                else if (opcode == 0x6a || opcode == 0x6b)   // add / sub
                {
                    if (depth < 2) { return result; }
                    const UInt32 rhs = stack[--depth];
                    const UInt32 lhs = stack[--depth];
                    stack[depth++] = (opcode == 0x6a) ? (lhs + rhs) : (lhs - rhs);
                }
                else
                {
                    return result;   // 不支持的操作码
                }
            }
            if (depth == 0) { return result; }
            result.Success = true;
            result.Value = stack[depth - 1];
            return result;
        }
    };
}  // namespace ASL::Emulation::Wasm
