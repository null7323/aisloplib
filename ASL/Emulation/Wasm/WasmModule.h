#pragma once

// ============================================================================
//  ASL/Emulation/Wasm/WasmModule.h
//  WebAssembly 二进制模块头/段解码：magic + version + type/func/code 段
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Emulation/RiscV 覆盖了 RV32 工具链，但 WASM 这一主流字节码格式完全空缺。
//  WASM 二进制以 LEB128 长度前缀分段，手写解析器易在段边界上出错。本文件
//  实现最小模块头与段计数解码，可用 Python 独立构造模块对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 校验 magic `00 61 73 6d` 与 version `01 00 00 00`；
//  * 顺序遍历段：读 1 字节段 id + LEB128 长度，跳过 payload；
//  * 统计 type 段（id=1）与 func 段（id=3）中的条目数。
//
//  边界
//  --------------------------------------------------------------------------
//  截断、非法 magic、段越界均返回 Valid=false。
// ============================================================================

#include "../../Core/Types.h"
#include "Leb128.h"

namespace ASL::Emulation::Wasm
{
    /// <summary>WASM 模块头解码结果。</summary>
    struct WasmModuleInfo
    {
        /// <summary>是否合法。</summary>
        bool Valid = false;
        /// <summary>函数类型数。</summary>
        UInt32 TypeCount = 0;
        /// <summary>函数数。</summary>
        UInt32 FunctionCount = 0;
        /// <summary>段数量。</summary>
        UInt32 SectionCount = 0;
        /// <summary>消费字节数。</summary>
        SizeType Consumed = 0;
    };

    /// <summary>WASM 模块头解码器。</summary>
    class WasmModule final
    {
    public:
        /// <summary>构造 <c>WasmModule</c>：按参数初始化实例。</summary>
        WasmModule() = delete;

        /// <summary>解析模块字节。</summary>
        /// <param name="bytes">字节起始。</param>
        /// <param name="size">字节数。</param>
        /// <returns>模块信息。</returns>
        [[nodiscard]] static WasmModuleInfo Decode(const UInt8* bytes, SizeType size) noexcept
        {
            WasmModuleInfo result;
            if (bytes == nullptr || size < 8)
            {
                return result;
            }
            const UInt8 magic[4] = {0x00, 0x61, 0x73, 0x6d};
            const UInt8 version[4] = {0x01, 0x00, 0x00, 0x00};
            for (SizeType i = 0; i < 4; ++i)
            {
                if (bytes[i] != magic[i] || bytes[4 + i] != version[i])
                {
                    return result;
                }
            }
            SizeType cursor = 8;
            while (cursor < size)
            {
                const UInt8 sectionId = bytes[cursor++];
                SizeType lengthConsumed = 0;
                UInt32 payloadLength = 0;
                if (!Leb128::DecodeUInt32(bytes + cursor, size - cursor,
                                          lengthConsumed, payloadLength))
                {
                    return result;
                }
                cursor += lengthConsumed;
                if (cursor + payloadLength > size)
                {
                    return result;
                }
                ++result.SectionCount;
                if (sectionId == 1 && payloadLength >= 1)
                {
                    result.TypeCount = bytes[cursor];   // 简化：payload 首字节即计数
                }
                else if (sectionId == 3 && payloadLength >= 1)
                {
                    result.FunctionCount = bytes[cursor];
                }
                cursor += payloadLength;
            }
            result.Consumed = cursor;
            result.Valid = true;
            return result;
        }
    };
}  // namespace ASL::Emulation::Wasm
