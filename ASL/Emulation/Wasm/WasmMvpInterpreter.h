#pragma once

// ============================================================================
//  ASL/Emulation/Wasm/WasmMvpInterpreter.h
//  WebAssembly MVP 执行内核：控制流 / 函数调用 / 线性内存 / 数值指令
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  现有的 WasmModule / WasmInterpreter 只覆盖模块头与 i32.const/add/sub 三条
//  指令，用来验证解码器够用，但支撑不了真实的 Wasm 函数。本文件补一个可执行
//  的 MVP 子集：结构化控制流（block/loop/if/else/br/br_table）、局部变量、
//  函数调用与返回、线性内存读写，以及 i32/i64/f32/f64 的算术与转换指令。
//
//  和完整 Wasm 运行时的差距
//  --------------------------------------------------------------------------
//  * 不实现引用类型；已支持全局变量、memory.size/grow、符号扩展、饱和截断、
//    memory.copy/fill（均限内存 0）与单表 call_indirect（签名在调用时校验）；
//  * 校验是执行期的（栈下溢、类型不匹配、越界都返回错误），不做完整的静态
//    类型验证；未支持的操作码在构造执行引擎时就被拒绝；
//  * 块结果只跟踪“有没有值”，具体类型由消费该值的指令检查；
//  * 线性内存大小固定，由模块镜像的 Memory 向量决定。
//
//  执行模型
//  --------------------------------------------------------------------------
//  * 一次 Invoke 使用一条共享操作数栈；每次函数调用拥有独立的 locals 与
//    控制帧栈，参数从操作数栈弹出、返回值压回；
//  * 构造时对每个函数体做一次线性预扫描：记录每个 block/loop/if 的匹配 end
//    与 else 偏移，执行期跳转是 O(1)，循环体不会重复扫描字节码；
//  * 指令步数与调用深度都有上限，恶意/错误模块不会无限执行；
//  * 内存访问统一走 memcpy，避免未对齐地址的 UB。
//
//  用法
//  --------------------------------------------------------------------------
//      WasmModuleBuilder module;
//      const UInt32 type = module.AddType({}, {WasmValueType::I32});
//      WasmCodeBuilder code;
//      code.I32Const(6).I32Const(7).Op(0x6C).End();     // 6 * 7
//      module.AddFunction(type, {}, code.Code());
//      WasmExecutionEngine engine(module.Image());
//      String error;
//      const auto results = engine.Invoke(0, {}, error);
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"
#include "Leb128.h"

#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace ASL::Emulation::Wasm
{
    /// <summary>Wasm 值类型（字节值与二进制编码一致）。</summary>
    enum class WasmValueType : UInt8
    {
        /// <summary>32 位整数。</summary>
        I32 = 0x7F,
        /// <summary>64 位整数。</summary>
        I64 = 0x7E,
        /// <summary>32 位浮点。</summary>
        F32 = 0x7D,
        /// <summary>64 位浮点。</summary>
        F64 = 0x7C
    };

    /// <summary>一个运行期值：类型 + 原始位模式。</summary>
    struct WasmValue final
    {
        /// <summary>值类型。</summary>
        WasmValueType Type = WasmValueType::I32;
        /// <summary>原始位模式（i32/f32 只用低 32 位）。</summary>
        UInt64 Bits = 0;

        /// <summary>构造 i32 值。</summary>
        /// <param name="value">无符号 32 位值。</param>
        /// <returns>类型为 I32 的值。</returns>
        [[nodiscard]] static WasmValue FromI32(UInt32 value) noexcept
        {
            WasmValue result;
            result.Type = WasmValueType::I32;
            result.Bits = value;
            return result;
        }

        /// <summary>构造 i64 值。</summary>
        /// <param name="value">无符号 64 位值。</param>
        /// <returns>类型为 I64 的值。</returns>
        [[nodiscard]] static WasmValue FromI64(UInt64 value) noexcept
        {
            WasmValue result;
            result.Type = WasmValueType::I64;
            result.Bits = value;
            return result;
        }

        /// <summary>构造 f32 值。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>类型为 F32 的值。</returns>
        [[nodiscard]] static WasmValue FromF32(Float32 value) noexcept
        {
            WasmValue result;
            result.Type = WasmValueType::F32;
            result.Bits = std::bit_cast<UInt32>(value);
            return result;
        }

        /// <summary>构造 f64 值。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>类型为 F64 的值。</returns>
        [[nodiscard]] static WasmValue FromF64(Float64 value) noexcept
        {
            WasmValue result;
            result.Type = WasmValueType::F64;
            result.Bits = std::bit_cast<UInt64>(value);
            return result;
        }

        /// <summary>按 i32 读取（调用方保证类型正确）。</summary>
        /// <returns>低 32 位。</returns>
        [[nodiscard]] UInt32 I32() const noexcept { return static_cast<UInt32>(Bits); }
        /// <summary>按有符号 i32 读取。</summary>
        /// <returns>符号扩展后的值。</returns>
        [[nodiscard]] Int32 I32Signed() const noexcept
        {
            return static_cast<Int32>(static_cast<UInt32>(Bits));
        }
        /// <summary>按 i64 读取。</summary>
        /// <returns>64 位原值。</returns>
        [[nodiscard]] UInt64 I64() const noexcept { return Bits; }
        /// <summary>按有符号 i64 读取。</summary>
        /// <returns>符号解释后的值。</returns>
        [[nodiscard]] Int64 I64Signed() const noexcept { return static_cast<Int64>(Bits); }
        /// <summary>按 f32 读取。</summary>
        /// <returns>位模式还原的浮点。</returns>
        [[nodiscard]] Float32 F32() const noexcept
        {
            return std::bit_cast<Float32>(static_cast<UInt32>(Bits));
        }
        /// <summary>按 f64 读取。</summary>
        /// <returns>位模式还原的浮点。</returns>
        [[nodiscard]] Float64 F64() const noexcept { return std::bit_cast<Float64>(Bits); }

        /// <summary>同类型相等（位模式比较）。</summary>
        /// <param name="other">另一个值。</param>
        /// <returns>类型与位模式都相同返回 true。</returns>
        [[nodiscard]] bool operator==(const WasmValue& other) const noexcept
        {
            return Type == other.Type && Bits == other.Bits;
        }
    };

    /// <summary>函数签名：参数与结果类型。</summary>
    struct WasmFunctionSignature final
    {
        /// <summary>参数类型。</summary>
        std::vector<WasmValueType> Parameters;
        /// <summary>结果类型（MVP 最多一个）。</summary>
        std::vector<WasmValueType> Results;
    };

    /// <summary>函数体：签名索引、局部变量声明与字节码。</summary>
    struct WasmFunctionBody final
    {
        /// <summary>类型段索引。</summary>
        UInt32 TypeIndex = 0;
        /// <summary>局部变量类型（不含参数）。</summary>
        std::vector<WasmValueType> Locals;
        /// <summary>函数体字节码（以 0x0B end 收尾）。</summary>
        std::vector<UInt8> Code;
    };

    /// <summary>全局变量：类型、初值与可变性。</summary>
    struct WasmGlobal final
    {
        /// <summary>值类型。</summary>
        WasmValueType Type = WasmValueType::I32;
        /// <summary>当前值。</summary>
        WasmValue Value;
        /// <summary>是否可变（immutable 全局拒绝 global.set）。</summary>
        bool Mutable = false;
    };

    /// <summary>导出项：名字、种类（0=函数 1=表 2=内存 3=全局）与索引。</summary>
    struct WasmExport final
    {
        /// <summary>导出名。</summary>
        String Name;
        /// <summary>导出种类。</summary>
        UInt32 Kind = 0;
        /// <summary>种类内的索引。</summary>
        UInt32 Index = 0;
    };

    /// <summary>模块镜像：类型、函数、全局与一块线性内存。</summary>
    struct WasmModuleImage final
    {
        /// <summary>类型段。</summary>
        std::vector<WasmFunctionSignature> Types;
        /// <summary>函数段。</summary>
        std::vector<WasmFunctionBody> Functions;
        /// <summary>表（函数索引数组；<c>InvalidTableElement</c> 表示空槽）。</summary>
        std::vector<UInt32> Table;
        /// <summary>表空槽标记。</summary>
        static constexpr UInt32 InvalidTableElement = 0xFFFFFFFFu;
        /// <summary>全局段。</summary>
        std::vector<WasmGlobal> Globals;
        /// <summary>导出段。</summary>
        std::vector<WasmExport> Exports;
        /// <summary>启动函数索引；<c>InvalidStart</c> 表示没有。</summary>
        UInt32 StartFunction = InvalidStart;
        /// <summary>无启动函数的标记。</summary>
        static constexpr UInt32 InvalidStart = 0xFFFFFFFFu;
        /// <summary>线性内存（初始内容即全部可寻址字节）。</summary>
        std::vector<UInt8> Memory;
    };

    /// <summary>Wasm 指令编码器：让测试与基准不必手写字节。</summary>
    class WasmCodeBuilder final
    {
    private:
        std::vector<UInt8> code_;

        /// <summary>无符号 LEB128 编码。</summary>
        /// <param name="value">待编码值。</param>
        void AppendUnsigned(UInt64 value)
        {
            do
            {
                UInt8 byte = static_cast<UInt8>(value & 0x7Fu);
                value >>= 7;
                if (value != 0) { byte |= 0x80u; }
                code_.push_back(byte);
            } while (value != 0);
        }

        /// <summary>有符号 LEB128 编码。</summary>
        /// <param name="value">待编码值。</param>
        void AppendSigned(Int64 value)
        {
            bool more = true;
            while (more)
            {
                UInt8 byte = static_cast<UInt8>(value & 0x7F);
                value >>= 7;
                const bool signBit = (byte & 0x40) != 0;
                if ((value == 0 && !signBit) || (value == -1 && signBit)) { more = false; }
                else { byte |= 0x80; }
                code_.push_back(byte);
            }
        }

        /// <summary>追加小端原始字节。</summary>
        /// <param name="value">源数据。</param>
        /// <param name="size">字节数。</param>
        void AppendLittleEndian(UInt64 value, SizeType size)
        {
            for (SizeType i = 0; i < size; ++i)
            {
                code_.push_back(static_cast<UInt8>((value >> (8 * i)) & 0xFFu));
            }
        }

    public:
        /// <summary>追加一个原始操作码。</summary>
        /// <param name="opcode">操作码字节。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        WasmCodeBuilder& Op(UInt8 opcode)
        {
            code_.push_back(opcode);
            return *this;
        }

        /// <summary>追加无符号 LEB128 立即数。</summary>
        /// <param name="value">立即数。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& U32(UInt32 value)
        {
            AppendUnsigned(value);
            return *this;
        }

        /// <summary>追加 i32.const。</summary>
        /// <param name="value">常量。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& I32Const(Int32 value)
        {
            code_.push_back(0x41);
            AppendSigned(value);
            return *this;
        }

        /// <summary>追加 i64.const。</summary>
        /// <param name="value">常量。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& I64Const(Int64 value)
        {
            code_.push_back(0x42);
            AppendSigned(value);
            return *this;
        }

        /// <summary>追加 f32.const。</summary>
        /// <param name="value">常量。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& F32Const(Float32 value)
        {
            code_.push_back(0x43);
            AppendLittleEndian(std::bit_cast<UInt32>(value), 4);
            return *this;
        }

        /// <summary>追加 f64.const。</summary>
        /// <param name="value">常量。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& F64Const(Float64 value)
        {
            code_.push_back(0x44);
            AppendLittleEndian(std::bit_cast<UInt64>(value), 8);
            return *this;
        }

        /// <summary>追加 i32.extend8_s。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& I32Extend8S()
        {
            code_.push_back(0xC0);
            return *this;
        }

        /// <summary>追加 i32.extend16_s。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& I32Extend16S()
        {
            code_.push_back(0xC1);
            return *this;
        }

        /// <summary>追加 i64.extend8_s。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& I64Extend8S()
        {
            code_.push_back(0xC2);
            return *this;
        }

        /// <summary>追加 i64.extend16_s。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& I64Extend16S()
        {
            code_.push_back(0xC3);
            return *this;
        }

        /// <summary>追加 i64.extend32_s。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& I64Extend32S()
        {
            code_.push_back(0xC4);
            return *this;
        }

        /// <summary>追加 0xFC 前缀的饱和截断（0..7）。</summary>
        /// <param name="subOpcode">子操作码。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& SaturatingTrunc(UInt32 subOpcode)
        {
            code_.push_back(0xFC);
            AppendUnsigned(subOpcode);
            return *this;
        }

        /// <summary>追加 memory.copy（目标/源内存均为 0）。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& MemoryCopy()
        {
            code_.push_back(0xFC);
            AppendUnsigned(10);
            AppendUnsigned(0);
            AppendUnsigned(0);
            return *this;
        }

        /// <summary>追加 memory.fill（内存 0）。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& MemoryFill()
        {
            code_.push_back(0xFC);
            AppendUnsigned(11);
            AppendUnsigned(0);
            return *this;
        }

        /// <summary>追加 block。</summary>
        /// <param name="blockType">块类型字节，默认 0x40（无结果）。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& Block(UInt8 blockType = 0x40)
        {
            code_.push_back(0x02);
            code_.push_back(blockType);
            return *this;
        }

        /// <summary>追加 loop。</summary>
        /// <param name="blockType">块类型字节。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& Loop(UInt8 blockType = 0x40)
        {
            code_.push_back(0x03);
            code_.push_back(blockType);
            return *this;
        }

        /// <summary>追加 if。</summary>
        /// <param name="blockType">块类型字节。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& If(UInt8 blockType = 0x40)
        {
            code_.push_back(0x04);
            code_.push_back(blockType);
            return *this;
        }

        /// <summary>追加 else。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& Else()
        {
            code_.push_back(0x05);
            return *this;
        }

        /// <summary>追加 end。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& End()
        {
            code_.push_back(0x0B);
            return *this;
        }

        /// <summary>追加 br。</summary>
        /// <param name="depth">相对控制深度。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& Br(UInt32 depth)
        {
            code_.push_back(0x0C);
            AppendUnsigned(depth);
            return *this;
        }

        /// <summary>追加 br_if。</summary>
        /// <param name="depth">相对控制深度。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& BrIf(UInt32 depth)
        {
            code_.push_back(0x0D);
            AppendUnsigned(depth);
            return *this;
        }

        /// <summary>追加 br_table。</summary>
        /// <param name="labels">跳转表。</param>
        /// <param name="defaultLabel">默认标签。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& BrTable(const std::vector<UInt32>& labels, UInt32 defaultLabel)
        {
            code_.push_back(0x0E);
            AppendUnsigned(labels.size());
            for (UInt32 label : labels) { AppendUnsigned(label); }
            AppendUnsigned(defaultLabel);
            return *this;
        }

        /// <summary>追加 return。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& Return()
        {
            code_.push_back(0x0F);
            return *this;
        }

        /// <summary>追加 call_indirect。</summary>
        /// <param name="typeIndex">期望的函数类型索引。</param>
        /// <param name="tableIndex">表索引（MVP 只支持 0）。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& CallIndirect(UInt32 typeIndex, UInt32 tableIndex = 0)
        {
            code_.push_back(0x11);
            AppendUnsigned(typeIndex);
            AppendUnsigned(tableIndex);
            return *this;
        }

        /// <summary>追加 call。</summary>
        /// <param name="functionIndex">函数索引。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& Call(UInt32 functionIndex)
        {
            code_.push_back(0x10);
            AppendUnsigned(functionIndex);
            return *this;
        }

        /// <summary>追加 drop。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& Drop()
        {
            code_.push_back(0x1A);
            return *this;
        }

        /// <summary>追加 select。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& Select()
        {
            code_.push_back(0x1B);
            return *this;
        }

        /// <summary>追加 local.get。</summary>
        /// <param name="index">局部变量索引。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& LocalGet(UInt32 index)
        {
            code_.push_back(0x20);
            AppendUnsigned(index);
            return *this;
        }

        /// <summary>追加 local.set。</summary>
        /// <param name="index">局部变量索引。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& LocalSet(UInt32 index)
        {
            code_.push_back(0x21);
            AppendUnsigned(index);
            return *this;
        }

        /// <summary>追加 local.tee。</summary>
        /// <param name="index">局部变量索引。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& LocalTee(UInt32 index)
        {
            code_.push_back(0x22);
            AppendUnsigned(index);
            return *this;
        }

        /// <summary>追加 global.get。</summary>
        /// <param name="index">全局索引。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& GlobalGet(UInt32 index)
        {
            code_.push_back(0x23);
            AppendUnsigned(index);
            return *this;
        }

        /// <summary>追加 global.set。</summary>
        /// <param name="index">全局索引。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& GlobalSet(UInt32 index)
        {
            code_.push_back(0x24);
            AppendUnsigned(index);
            return *this;
        }

        /// <summary>追加 memory.size（页数）。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& MemorySize()
        {
            code_.push_back(0x3F);
            code_.push_back(0x00);
            return *this;
        }

        /// <summary>追加 memory.grow（增量页数；失败压 -1）。</summary>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& MemoryGrow()
        {
            code_.push_back(0x40);
            code_.push_back(0x00);
            return *this;
        }

        /// <summary>追加一条带 memarg 的内存指令。</summary>
        /// <param name="opcode">内存操作码。</param>
        /// <param name="align">对齐指数。</param>
        /// <param name="offset">静态偏移。</param>
        /// <returns>自身引用。</returns>
        WasmCodeBuilder& Memory(UInt8 opcode, UInt32 align, UInt32 offset)
        {
            code_.push_back(opcode);
            AppendUnsigned(align);
            AppendUnsigned(offset);
            return *this;
        }

        /// <summary>当前字节码。</summary>
        /// <returns>只读字节序列。</returns>
        [[nodiscard]] const std::vector<UInt8>& Code() const noexcept { return code_; }
    };

    /// <summary>模块构造器：类型、函数与内存。</summary>
    class WasmModuleBuilder final
    {
    private:
        WasmModuleImage image_;

    public:
        /// <summary>添加函数类型。</summary>
        /// <param name="parameters">参数类型。</param>
        /// <param name="results">结果类型（最多一个）。</param>
        /// <returns>类型索引。</returns>
        UInt32 AddType(std::vector<WasmValueType> parameters,
                       std::vector<WasmValueType> results)
        {
            WasmFunctionSignature signature;
            signature.Parameters = std::move(parameters);
            signature.Results = std::move(results);
            image_.Types.push_back(std::move(signature));
            return static_cast<UInt32>(image_.Types.size() - 1);
        }

        /// <summary>添加函数。</summary>
        /// <param name="typeIndex">类型索引。</param>
        /// <param name="locals">局部变量类型。</param>
        /// <param name="code">函数体字节码。</param>
        /// <returns>函数索引。</returns>
        UInt32 AddFunction(UInt32 typeIndex, std::vector<WasmValueType> locals,
                           std::vector<UInt8> code)
        {
            WasmFunctionBody function;
            function.TypeIndex = typeIndex;
            function.Locals = std::move(locals);
            function.Code = std::move(code);
            image_.Functions.push_back(std::move(function));
            return static_cast<UInt32>(image_.Functions.size() - 1);
        }

        /// <summary>添加全局变量。</summary>
        /// <param name="type">值类型。</param>
        /// <param name="value">初值。</param>
        /// <param name="mutable_">是否可变。</param>
        /// <returns>全局索引。</returns>
        UInt32 AddGlobal(WasmValueType type, WasmValue value, bool mutable_ = false)
        {
            WasmGlobal global;
            global.Type = type;
            global.Value = value;
            global.Mutable = mutable_;
            image_.Globals.push_back(global);
            return static_cast<UInt32>(image_.Globals.size() - 1);
        }

        /// <summary>设置线性内存。</summary>
        /// <param name="memory">初始内存内容。</param>
        void SetMemory(std::vector<UInt8> memory)
        {
            image_.Memory = std::move(memory);
        }

        /// <summary>追加一个表项（函数索引），返回表下标。</summary>
        /// <param name="functionIndex">函数索引。</param>
        /// <returns>表下标。</returns>
        UInt32 AddTableElement(UInt32 functionIndex)
        {
            image_.Table.push_back(functionIndex);
            return static_cast<UInt32>(image_.Table.size() - 1);
        }

        /// <summary>追加一个空表项（调用时陷阱）。</summary>
        /// <returns>表下标。</returns>
        UInt32 AddNullTableElement()
        {
            image_.Table.push_back(WasmModuleImage::InvalidTableElement);
            return static_cast<UInt32>(image_.Table.size() - 1);
        }

        /// <summary>整体设置表内容。</summary>
        /// <param name="table">函数索引数组。</param>
        void SetTable(std::vector<UInt32> table) { image_.Table = std::move(table); }

        /// <summary>追加导出项。</summary>
        /// <param name="name">导出名。</param>
        /// <param name="kind">种类（0=函数 1=表 2=内存 3=全局）。</param>
        /// <param name="index">种类内索引。</param>
        /// <returns>导出项下标。</returns>
        UInt32 AddExport(const String& name, UInt32 kind, UInt32 index)
        {
            WasmExport item;
            item.Name = name;
            item.Kind = kind;
            item.Index = index;
            image_.Exports.push_back(std::move(item));
            return static_cast<UInt32>(image_.Exports.size() - 1);
        }

        /// <summary>追加函数导出。</summary>
        /// <param name="name">导出名。</param>
        /// <param name="functionIndex">函数索引。</param>
        /// <returns>导出项下标。</returns>
        UInt32 AddFunctionExport(const String& name, UInt32 functionIndex)
        {
            return AddExport(name, 0, functionIndex);
        }

        /// <summary>设置启动函数。</summary>
        /// <param name="functionIndex">函数索引。</param>
        void SetStart(UInt32 functionIndex) { image_.StartFunction = functionIndex; }

        /// <summary>取模块镜像。</summary>
        /// <returns>模块镜像引用。</returns>
        [[nodiscard]] const WasmModuleImage& Image() const noexcept { return image_; }
        /// <summary>取可移动的模块镜像。</summary>
        /// <returns>模块镜像（移出构造器）。</returns>
        [[nodiscard]] WasmModuleImage TakeImage() noexcept { return std::move(image_); }
    };

    /// <summary>执行选项。</summary>
    struct WasmRunOptions final
    {
        /// <summary>指令步数上限。</summary>
        SizeType MaxSteps = 10000000;
        /// <summary>调用深度上限。</summary>
        UInt32 MaxCallDepth = 256;
        /// <summary>操作数栈元素上限。</summary>
        SizeType MaxStack = 1u << 20;
    };

    /// <summary>Wasm MVP 执行引擎：一次建索引，可反复调用。</summary>
    class WasmExecutionEngine final
    {
    private:
        /// <summary>无效偏移。</summary>
        static constexpr SizeType NoOffset = static_cast<SizeType>(-1);
        /// <summary>控制帧种类：函数。</summary>
        static constexpr UInt8 FrameFunction = 0xFF;
        /// <summary>控制帧种类：block。</summary>
        static constexpr UInt8 FrameBlock = 0x02;
        /// <summary>控制帧种类：loop。</summary>
        static constexpr UInt8 FrameLoop = 0x03;
        /// <summary>控制帧种类：if。</summary>
        static constexpr UInt8 FrameIf = 0x04;

        /// <summary>控制帧。</summary>
        struct ControlFrame final
        {
            /// <summary>字段 <c>Kind</c>：保存所属类型的状态。</summary>
            UInt8 Kind = FrameBlock;
            /// <summary>字段 <c>BodyStart</c>：保存所属类型的状态。</summary>
            SizeType BodyStart = 0;
            /// <summary>字段 <c>EndPc</c>：保存所属类型的状态。</summary>
            SizeType EndPc = 0;
            /// <summary>字段 <c>StackHeight</c>：保存所属类型的状态。</summary>
            SizeType StackHeight = 0;
            /// <summary>字段 <c>Arity</c>：保存所属类型的状态。</summary>
            UInt8 Arity = 0;
        };

        /// <summary>预解码后的立即数：执行期不再读 LEB128。</summary>
        struct CachedOperands final
        {
            /// <summary>下一条指令的字节偏移。</summary>
            SizeType NextPc = 0;
            /// <summary>第一个立即数（局部变量索引/分支深度/常量位模式/块类型）。</summary>
            UInt32 A = 0;
            /// <summary>第二个立即数（内存偏移/标签表偏移）。</summary>
            UInt32 B = 0;
            /// <summary>64 位常量位模式。</summary>
            UInt64 Bits = 0;
        };

        /// <summary>函数体的控制流索引。</summary>
        struct CodeLayout final
        {
            /// <summary>字段 <c>EndOf</c>：保存所属类型的状态。</summary>
            std::vector<SizeType> EndOf;
            /// <summary>字段 <c>ElseOf</c>：保存所属类型的状态。</summary>
            std::vector<SizeType> ElseOf;
            /// <summary>字段 <c>Operands</c>：保存所属类型的状态。</summary>
            std::vector<CachedOperands> Operands;
            /// <summary>字段 <c>BranchLabels</c>：保存所属类型的状态。</summary>
            std::vector<UInt32> BranchLabels;
            /// <summary>字段 <c>FunctionEnd</c>：保存所属类型的状态。</summary>
            SizeType FunctionEnd = NoOffset;
        };

        /// <summary>一个调用深度上的可复用执行现场。</summary>
        struct FrameScratch final
        {
            /// <summary>字段 <c>Locals</c>：保存所属类型的状态。</summary>
            std::vector<WasmValue> Locals;
            /// <summary>字段 <c>Control</c>：保存所属类型的状态。</summary>
            std::vector<ControlFrame> Control;
        };

        WasmModuleImage module_;
        std::vector<CodeLayout> layouts_;
        std::vector<std::unique_ptr<FrameScratch>> scratch_;
        bool valid_ = false;
        String error_;

        // 执行统计：步数只累计成功返回的 host Invoke（失败的半途调用不折算成本）；
        // 峰值栈深由执行循环逐指令观测，因此构造期 start 函数也计入。
        SizeType invokeCount_ = 0;
        SizeType totalSteps_ = 0;
        SizeType maxStackDepth_ = 0;

        /// <summary>追加错误并返回 false。</summary>
        static bool Fail(String& error, const char* message)
        {
            error = String(message);
            return false;
        }

        /// <summary>构造零值。</summary>
        static WasmValue ZeroOf(WasmValueType type) noexcept
        {
            WasmValue value;
            value.Type = type;
            value.Bits = 0;
            return value;
        }

        /// <summary>块类型字节是否合法，并给出结果个数。</summary>
        static bool BlockArity(UInt8 blockType, UInt8& arity) noexcept
        {
            switch (blockType)
            {
            case 0x40: arity = 0; return true;
            case 0x7F: case 0x7E: case 0x7D: case 0x7C: arity = 1; return true;
            default: return false;
            }
        }

        /// <summary>读无符号 LEB128（带边界检查）。</summary>
        static bool ReadUnsigned(const std::vector<UInt8>& code, SizeType& pc,
                                 UInt64& value) noexcept
        {
            value = 0;
            for (SizeType i = 0; i < 10; ++i)
            {
                if (pc >= code.size()) { return false; }
                const UInt8 byte = code[pc++];
                value |= (static_cast<UInt64>(byte & 0x7Fu) << (7 * i));
                if ((byte & 0x80u) == 0) { return true; }
            }
            return false;
        }

        /// <summary>读 UInt32 立即数。</summary>
        static bool ReadU32(const std::vector<UInt8>& code, SizeType& pc,
                            UInt32& value) noexcept
        {
            UInt64 wide = 0;
            if (!ReadUnsigned(code, pc, wide) || wide > 0xFFFFFFFFull) { return false; }
            value = static_cast<UInt32>(wide);
            return true;
        }

        /// <summary>读有符号 LEB128（最多 64 位）。</summary>
        static bool ReadSigned(const std::vector<UInt8>& code, SizeType& pc,
                               Int64& value) noexcept
        {
            UInt64 result = 0;
            SizeType shift = 0;
            UInt8 byte = 0;
            for (;;)
            {
                if (pc >= code.size() || shift >= 64) { return false; }
                byte = code[pc++];
                result |= (static_cast<UInt64>(byte & 0x7Fu) << shift);
                shift += 7;
                if ((byte & 0x80u) == 0) { break; }
            }
            if (shift < 64 && (byte & 0x40u) != 0)
            {
                result |= (~static_cast<UInt64>(0) << shift);
            }
            value = static_cast<Int64>(result);
            return true;
        }

        /// <summary>读 f32 立即数。</summary>
        static bool ReadF32(const std::vector<UInt8>& code, SizeType& pc,
                            Float32& value) noexcept
        {
            if (pc + 4 > code.size()) { return false; }
            UInt32 bits = 0;
            for (SizeType i = 0; i < 4; ++i)
            {
                bits |= (static_cast<UInt32>(code[pc + i]) << (8 * i));
            }
            pc += 4;
            value = std::bit_cast<Float32>(bits);
            return true;
        }

        /// <summary>读 f64 立即数。</summary>
        static bool ReadF64(const std::vector<UInt8>& code, SizeType& pc,
                            Float64& value) noexcept
        {
            if (pc + 8 > code.size()) { return false; }
            UInt64 bits = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                bits |= (static_cast<UInt64>(code[pc + i]) << (8 * i));
            }
            pc += 8;
            value = std::bit_cast<Float64>(bits);
            return true;
        }

        /// <summary>操作码的立即数分类。</summary>
        enum class ImmediateKind : UInt8
        {
            /// <summary>枚举值 <c>None</c>。</summary>
            None,
            /// <summary>枚举值 <c>BlockType</c>。</summary>
            BlockType,
            /// <summary>枚举值 <c>U32</c>。</summary>
            U32,
            /// <summary>枚举值 <c>S32</c>。</summary>
            S32,
            /// <summary>枚举值 <c>S64</c>。</summary>
            S64,
            /// <summary>枚举值 <c>F32</c>。</summary>
            F32,
            /// <summary>枚举值 <c>F64</c>。</summary>
            F64,
            /// <summary>枚举值 <c>MemArg</c>。</summary>
            MemArg,
            /// <summary>枚举值 <c>BrTable</c>。</summary>
            BrTable,
            /// <summary>枚举值 <c>PrefixedU32</c>。</summary>
            PrefixedU32,
            /// <summary>枚举值 <c>CallIndirect</c>。</summary>
            CallIndirect
        };

        /// <summary>判断操作码是否受支持并给出立即数类别。</summary>
        static bool ClassifyImmediate(UInt8 opcode, ImmediateKind& kind) noexcept
        {
            if (opcode >= 0x45 && opcode <= 0xC4) { kind = ImmediateKind::None; return true; }
            if (opcode >= 0x28 && opcode <= 0x3E) { kind = ImmediateKind::MemArg; return true; }
            switch (opcode)
            {
            case 0x00: case 0x01: case 0x05: case 0x0B: case 0x0F:
            case 0x1A: case 0x1B:
                kind = ImmediateKind::None;
                return true;
            case 0x02: case 0x03: case 0x04:
                kind = ImmediateKind::BlockType;
                return true;
            case 0x0C: case 0x0D: case 0x10:
            case 0x20: case 0x21: case 0x22:
                kind = ImmediateKind::U32;
                return true;
            case 0x0E:
                kind = ImmediateKind::BrTable;
                return true;
            case 0x11:
                kind = ImmediateKind::CallIndirect;
                return true;
            case 0x23: case 0x24:
            case 0x3F: case 0x40:
                kind = ImmediateKind::U32;
                return true;
            case 0x41:
                kind = ImmediateKind::S32;
                return true;
            case 0x42:
                kind = ImmediateKind::S64;
                return true;
            case 0x43:
                kind = ImmediateKind::F32;
                return true;
            case 0x44:
                kind = ImmediateKind::F64;
                return true;
            case 0xFC:
                kind = ImmediateKind::PrefixedU32;
                return true;
            default:
                return false;
            }
        }

        /// <summary>线性预扫描：匹配控制块并拒绝不支持的操作码。</summary>
        static bool IndexCode(const std::vector<UInt8>& code, CodeLayout& layout,
                              String& error)
        {
            layout.EndOf.assign(code.size(), NoOffset);
            layout.ElseOf.assign(code.size(), NoOffset);
            layout.Operands.assign(code.size(), CachedOperands{});
            layout.BranchLabels.clear();
            layout.FunctionEnd = NoOffset;

            struct OpenBlock final
            {
                UInt8 Opcode = 0;
                SizeType Start = 0;
                bool HasElse = false;
            };
            std::vector<OpenBlock> open;
            open.reserve(8);

            SizeType pc = 0;
            const SizeType codeSize = code.size();
            while (pc < codeSize)
            {
                const SizeType opPc = pc;
                const UInt8 opcode = code[pc++];
                ImmediateKind kind = ImmediateKind::None;
                if (!ClassifyImmediate(opcode, kind))
                {
                    return Fail(error, "unsupported Wasm opcode");
                }
                CachedOperands cached;
                switch (kind)
                {
                case ImmediateKind::None:
                    break;
                case ImmediateKind::BlockType:
                {
                    if (pc >= code.size()) { return Fail(error, "truncated block type"); }
                    UInt8 arity = 0;
                    if (!BlockArity(code[pc], arity))
                    {
                        return Fail(error, "invalid Wasm block type");
                    }
                    cached.A = code[pc];
                    ++pc;
                    break;
                }
                case ImmediateKind::U32:
                {
                    UInt32 value = 0;
                    if (!ReadU32(code, pc, value))
                    {
                        return Fail(error, "truncated immediate");
                    }
                    cached.A = value;
                    break;
                }
                case ImmediateKind::S32:
                {
                    Int64 value = 0;
                    if (!ReadSigned(code, pc, value))
                    {
                        return Fail(error, "truncated s32");
                    }
                    cached.A = static_cast<UInt32>(value);
                    break;
                }
                case ImmediateKind::S64:
                {
                    Int64 value = 0;
                    if (!ReadSigned(code, pc, value))
                    {
                        return Fail(error, "truncated s64");
                    }
                    cached.Bits = static_cast<UInt64>(value);
                    break;
                }
                case ImmediateKind::F32:
                {
                    Float32 value = 0.0f;
                    if (!ReadF32(code, pc, value))
                    {
                        return Fail(error, "truncated f32");
                    }
                    cached.Bits = std::bit_cast<UInt32>(value);
                    break;
                }
                case ImmediateKind::F64:
                {
                    Float64 value = 0.0;
                    if (!ReadF64(code, pc, value))
                    {
                        return Fail(error, "truncated f64");
                    }
                    cached.Bits = std::bit_cast<UInt64>(value);
                    break;
                }
                case ImmediateKind::MemArg:
                {
                    UInt32 align = 0;
                    UInt32 offset = 0;
                    if (!ReadU32(code, pc, align) || !ReadU32(code, pc, offset))
                    {
                        return Fail(error, "truncated memarg");
                    }
                    cached.A = align;
                    cached.B = offset;
                    break;
                }
                case ImmediateKind::CallIndirect:
                {
                    UInt32 typeIndex = 0;
                    UInt32 tableIndex = 0;
                    if (!ReadU32(code, pc, typeIndex) || !ReadU32(code, pc, tableIndex))
                    {
                        return Fail(error, "truncated call_indirect immediate");
                    }
                    // MVP 只有一张表，非 0 表索引在构造期拒绝
                    if (tableIndex != 0)
                    {
                        return Fail(error, "unsupported table index in call_indirect");
                    }
                    cached.A = typeIndex;
                    cached.B = tableIndex;
                    break;
                }
                case ImmediateKind::PrefixedU32:
                {
                    UInt32 subOpcode = 0;
                    if (!ReadU32(code, pc, subOpcode))
                    {
                        return Fail(error, "truncated prefixed opcode");
                    }
                    // 0xFC 前缀：0..7 饱和截断，10/11 批量内存（只支持内存 0）
                    if (subOpcode == 10)
                    {
                        UInt32 destinationMemory = 0;
                        UInt32 sourceMemory = 0;
                        if (!ReadU32(code, pc, destinationMemory) ||
                            !ReadU32(code, pc, sourceMemory))
                        {
                            return Fail(error, "truncated memory.copy immediate");
                        }
                        if (destinationMemory != 0 || sourceMemory != 0)
                        {
                            return Fail(error, "only memory 0 is supported");
                        }
                    }
                    else if (subOpcode == 11)
                    {
                        UInt32 memoryIndex = 0;
                        if (!ReadU32(code, pc, memoryIndex))
                        {
                            return Fail(error, "truncated memory.fill immediate");
                        }
                        if (memoryIndex != 0)
                        {
                            return Fail(error, "only memory 0 is supported");
                        }
                    }
                    else if (subOpcode > 7)
                    {
                        return Fail(error, "unsupported prefixed Wasm opcode");
                    }
                    cached.A = subOpcode;
                    break;
                }
                case ImmediateKind::BrTable:
                {
                    UInt64 count = 0;
                    if (!ReadUnsigned(code, pc, count) || count > 1000000ull)
                    {
                        return Fail(error, "invalid br_table");
                    }
                    if (layout.BranchLabels.size() + count + 1 > 0xFFFFFFFFull)
                    {
                        return Fail(error, "br_table labels overflow");
                    }
                    cached.A = static_cast<UInt32>(count);
                    cached.B = static_cast<UInt32>(layout.BranchLabels.size());
                    for (UInt64 i = 0; i <= count; ++i)
                    {
                        UInt32 label = 0;
                        if (!ReadU32(code, pc, label))
                        {
                            return Fail(error, "truncated br_table");
                        }
                        layout.BranchLabels.push_back(label);
                    }
                    break;
                }
                }
                cached.NextPc = pc;
                layout.Operands[opPc] = cached;

                if (opcode == 0x02 || opcode == 0x03 || opcode == 0x04)
                {
                    open.push_back({opcode, opPc, false});
                }
                else if (opcode == 0x05)
                {
                    if (open.empty() || open.back().Opcode != 0x04 || open.back().HasElse)
                    {
                        return Fail(error, "unexpected else");
                    }
                    open.back().HasElse = true;
                    layout.ElseOf[open.back().Start] = opPc;
                }
                else if (opcode == 0x0B)
                {
                    if (open.empty())
                    {
                        if (layout.FunctionEnd != NoOffset)
                        {
                            return Fail(error, "extra end after function end");
                        }
                        layout.FunctionEnd = opPc;
                        if (pc != code.size())
                        {
                            return Fail(error, "bytes after function end");
                        }
                    }
                    else
                    {
                        const OpenBlock block = open.back();
                        open.pop_back();
                        layout.EndOf[block.Start] = opPc;
                    }
                }
            }
            if (!open.empty()) { return Fail(error, "missing end"); }
            if (layout.FunctionEnd == NoOffset) { return Fail(error, "missing function end"); }
            return true;
        }

        /// <summary>弹出指定类型的值。</summary>
        static bool PopTyped(std::vector<WasmValue>& stack, WasmValueType type,
                             WasmValue& out, String& error)
        {
            if (stack.empty() || stack.back().Type != type)
            {
                return Fail(error, "operand type mismatch or stack underflow");
            }
            out = stack.back();
            stack.pop_back();
            return true;
        }

        /// <summary>弹出 i32。</summary>
        static bool PopI32(std::vector<WasmValue>& stack, UInt32& out, String& error)
        {
            WasmValue value;
            if (!PopTyped(stack, WasmValueType::I32, value, error)) { return false; }
            out = value.I32();
            return true;
        }

        /// <summary>两个函数签名是否完全一致（call_indirect 的类型校验）。</summary>
        static bool SameSignature(const WasmFunctionSignature& left,
                                  const WasmFunctionSignature& right) noexcept
        {
            return left.Parameters == right.Parameters && left.Results == right.Results;
        }

        /// <summary>弹出 i64。</summary>
        static bool PopI64(std::vector<WasmValue>& stack, UInt64& out, String& error)
        {
            WasmValue value;
            if (!PopTyped(stack, WasmValueType::I64, value, error)) { return false; }
            out = value.I64();
            return true;
        }

        /// <summary>弹出 f32。</summary>
        static bool PopF32(std::vector<WasmValue>& stack, Float32& out, String& error)
        {
            WasmValue value;
            if (!PopTyped(stack, WasmValueType::F32, value, error)) { return false; }
            out = value.F32();
            return true;
        }

        /// <summary>弹出 f64。</summary>
        static bool PopF64(std::vector<WasmValue>& stack, Float64& out, String& error)
        {
            WasmValue value;
            if (!PopTyped(stack, WasmValueType::F64, value, error)) { return false; }
            out = value.F64();
            return true;
        }

        /// <summary>Wasm min：任一 NaN 传播 NaN。</summary>
        static Float32 Min32(Float32 a, Float32 b) noexcept
        {
            if (std::isnan(a) || std::isnan(b)) { return std::numeric_limits<Float32>::quiet_NaN(); }
            return (a < b) ? a : b;
        }
        /// <summary>Wasm max：任一 NaN 传播 NaN。</summary>
        static Float32 Max32(Float32 a, Float32 b) noexcept
        {
            if (std::isnan(a) || std::isnan(b)) { return std::numeric_limits<Float32>::quiet_NaN(); }
            return (a > b) ? a : b;
        }
        /// <summary>Wasm min（f64）。</summary>
        static Float64 Min64(Float64 a, Float64 b) noexcept
        {
            if (std::isnan(a) || std::isnan(b)) { return std::numeric_limits<Float64>::quiet_NaN(); }
            return (a < b) ? a : b;
        }
        /// <summary>Wasm max（f64）。</summary>
        static Float64 Max64(Float64 a, Float64 b) noexcept
        {
            if (std::isnan(a) || std::isnan(b)) { return std::numeric_limits<Float64>::quiet_NaN(); }
            return (a > b) ? a : b;
        }

        /// <summary>浮点截断转换的公共范围检查。</summary>
        static bool TruncToInt(Float64 value, Float64 minimum, Float64 maximumExclusive,
                               Int64& out, String& error)
        {
            if (std::isnan(value))
            {
                return Fail(error, "trunc of NaN");
            }
            const Float64 truncated = std::trunc(value);
            if (!(truncated >= minimum && truncated < maximumExclusive))
            {
                return Fail(error, "trunc out of range");
            }
            out = static_cast<Int64>(truncated);
            return true;
        }

        /// <summary>浮点截断转换（无符号）。</summary>
        static bool TruncToUInt(Float64 value, Float64 maximumExclusive,
                                UInt64& out, String& error)
        {
            if (std::isnan(value))
            {
                return Fail(error, "trunc of NaN");
            }
            const Float64 truncated = std::trunc(value);
            if (!(truncated > -1.0 && truncated < maximumExclusive))
            {
                return Fail(error, "trunc out of range");
            }
            out = static_cast<UInt64>(truncated);
            return true;
        }

        /// <summary>执行数值指令。</summary>
        static bool ExecuteNumeric(UInt8 opcode, std::vector<WasmValue>& stack,
                                   String& error)
        {
            switch (opcode)
            {
            // ---- i32 比较 ----
            case 0x45: { UInt32 a = 0; if (!PopI32(stack, a, error)) return false; stack.push_back(WasmValue::FromI32(a == 0 ? 1u : 0u)); return true; }
            case 0x46: case 0x47: case 0x48: case 0x49: case 0x4A:
            case 0x4B: case 0x4C: case 0x4D: case 0x4E: case 0x4F:
            {
                UInt32 b = 0, a = 0;
                if (!PopI32(stack, b, error) || !PopI32(stack, a, error)) { return false; }
                bool result = false;
                switch (opcode)
                {
                case 0x46: result = a == b; break;
                case 0x47: result = a != b; break;
                case 0x48: result = static_cast<Int32>(a) < static_cast<Int32>(b); break;
                case 0x49: result = a < b; break;
                case 0x4A: result = static_cast<Int32>(a) > static_cast<Int32>(b); break;
                case 0x4B: result = a > b; break;
                case 0x4C: result = static_cast<Int32>(a) <= static_cast<Int32>(b); break;
                case 0x4D: result = a <= b; break;
                case 0x4E: result = static_cast<Int32>(a) >= static_cast<Int32>(b); break;
                default: result = a >= b; break;
                }
                stack.push_back(WasmValue::FromI32(result ? 1u : 0u));
                return true;
            }
            // ---- i32 位/算术 ----
            case 0x67: { UInt32 a = 0; if (!PopI32(stack, a, error)) return false; stack.push_back(WasmValue::FromI32(static_cast<UInt32>(std::countl_zero(a)))); return true; }
            case 0x68: { UInt32 a = 0; if (!PopI32(stack, a, error)) return false; stack.push_back(WasmValue::FromI32(static_cast<UInt32>(std::countr_zero(a)))); return true; }
            case 0x69: { UInt32 a = 0; if (!PopI32(stack, a, error)) return false; stack.push_back(WasmValue::FromI32(static_cast<UInt32>(std::popcount(a)))); return true; }
            case 0x6A: case 0x6B: case 0x6C:
            case 0x6D: case 0x6E: case 0x6F: case 0x70:
            case 0x71: case 0x72: case 0x73:
            case 0x74: case 0x75: case 0x76: case 0x77: case 0x78:
            {
                UInt32 b = 0, a = 0;
                if (!PopI32(stack, b, error) || !PopI32(stack, a, error)) { return false; }
                UInt32 result = 0;
                switch (opcode)
                {
                case 0x6A: result = a + b; break;
                case 0x6B: result = a - b; break;
                case 0x6C: result = a * b; break;
                case 0x6D:
                    if (b == 0) { return Fail(error, "i32 division by zero"); }
                    if (a == 0x80000000u && b == 0xFFFFFFFFu)
                    {
                        return Fail(error, "i32 division overflow");
                    }
                    result = static_cast<UInt32>(static_cast<Int32>(a) / static_cast<Int32>(b));
                    break;
                case 0x6E:
                    if (b == 0) { return Fail(error, "i32 division by zero"); }
                    result = a / b;
                    break;
                case 0x6F:
                    if (b == 0) { return Fail(error, "i32 remainder by zero"); }
                    if (a == 0x80000000u && b == 0xFFFFFFFFu) { result = 0; }
                    else { result = static_cast<UInt32>(static_cast<Int32>(a) % static_cast<Int32>(b)); }
                    break;
                case 0x70:
                    if (b == 0) { return Fail(error, "i32 remainder by zero"); }
                    result = a % b;
                    break;
                case 0x71: result = a & b; break;
                case 0x72: result = a | b; break;
                case 0x73: result = a ^ b; break;
                case 0x74: result = a << (b & 31u); break;
                case 0x75: result = static_cast<UInt32>(static_cast<Int32>(a) >> (b & 31u)); break;
                case 0x76: result = a >> (b & 31u); break;
                case 0x77: result = (a << (b & 31u)) | (a >> ((32u - (b & 31u)) & 31u)); break;
                default: result = (a >> (b & 31u)) | (a << ((32u - (b & 31u)) & 31u)); break;
                }
                stack.push_back(WasmValue::FromI32(result));
                return true;
            }
            // ---- i64 比较 ----
            case 0x50: { UInt64 a = 0; if (!PopI64(stack, a, error)) return false; stack.push_back(WasmValue::FromI32(a == 0 ? 1u : 0u)); return true; }
            case 0x51: case 0x52: case 0x53: case 0x54: case 0x55:
            case 0x56: case 0x57: case 0x58: case 0x59: case 0x5A:
            {
                UInt64 b = 0, a = 0;
                if (!PopI64(stack, b, error) || !PopI64(stack, a, error)) { return false; }
                bool result = false;
                switch (opcode)
                {
                case 0x51: result = a == b; break;
                case 0x52: result = a != b; break;
                case 0x53: result = static_cast<Int64>(a) < static_cast<Int64>(b); break;
                case 0x54: result = a < b; break;
                case 0x55: result = static_cast<Int64>(a) > static_cast<Int64>(b); break;
                case 0x56: result = a > b; break;
                case 0x57: result = static_cast<Int64>(a) <= static_cast<Int64>(b); break;
                case 0x58: result = a <= b; break;
                case 0x59: result = static_cast<Int64>(a) >= static_cast<Int64>(b); break;
                default: result = a >= b; break;
                }
                stack.push_back(WasmValue::FromI32(result ? 1u : 0u));
                return true;
            }
            // ---- i64 位/算术 ----
            case 0x79: { UInt64 a = 0; if (!PopI64(stack, a, error)) return false; stack.push_back(WasmValue::FromI64(static_cast<UInt64>(std::countl_zero(a)))); return true; }
            case 0x7A: { UInt64 a = 0; if (!PopI64(stack, a, error)) return false; stack.push_back(WasmValue::FromI64(static_cast<UInt64>(std::countr_zero(a)))); return true; }
            case 0x7B: { UInt64 a = 0; if (!PopI64(stack, a, error)) return false; stack.push_back(WasmValue::FromI64(static_cast<UInt64>(std::popcount(a)))); return true; }
            case 0x7C: case 0x7D: case 0x7E:
            case 0x7F: case 0x80: case 0x81: case 0x82:
            case 0x83: case 0x84: case 0x85:
            case 0x86: case 0x87: case 0x88: case 0x89: case 0x8A:
            {
                UInt64 b = 0, a = 0;
                if (!PopI64(stack, b, error) || !PopI64(stack, a, error)) { return false; }
                UInt64 result = 0;
                switch (opcode)
                {
                case 0x7C: result = a + b; break;
                case 0x7D: result = a - b; break;
                case 0x7E: result = a * b; break;
                case 0x7F:
                    if (b == 0) { return Fail(error, "i64 division by zero"); }
                    if (a == 0x8000000000000000ull && b == 0xFFFFFFFFFFFFFFFFull)
                    {
                        return Fail(error, "i64 division overflow");
                    }
                    result = static_cast<UInt64>(static_cast<Int64>(a) / static_cast<Int64>(b));
                    break;
                case 0x80:
                    if (b == 0) { return Fail(error, "i64 division by zero"); }
                    result = a / b;
                    break;
                case 0x81:
                    if (b == 0) { return Fail(error, "i64 remainder by zero"); }
                    if (a == 0x8000000000000000ull && b == 0xFFFFFFFFFFFFFFFFull) { result = 0; }
                    else { result = static_cast<UInt64>(static_cast<Int64>(a) % static_cast<Int64>(b)); }
                    break;
                case 0x82:
                    if (b == 0) { return Fail(error, "i64 remainder by zero"); }
                    result = a % b;
                    break;
                case 0x83: result = a & b; break;
                case 0x84: result = a | b; break;
                case 0x85: result = a ^ b; break;
                case 0x86: result = a << (b & 63u); break;
                case 0x87: result = static_cast<UInt64>(static_cast<Int64>(a) >> (b & 63u)); break;
                case 0x88: result = a >> (b & 63u); break;
                case 0x89: result = (a << (b & 63u)) | (a >> ((64u - (b & 63u)) & 63u)); break;
                default: result = (a >> (b & 63u)) | (a << ((64u - (b & 63u)) & 63u)); break;
                }
                stack.push_back(WasmValue::FromI64(result));
                return true;
            }
            // ---- f32 比较 ----
            case 0x5B: case 0x5C: case 0x5D: case 0x5E: case 0x5F: case 0x60:
            {
                Float32 b = 0.0f, a = 0.0f;
                if (!PopF32(stack, b, error) || !PopF32(stack, a, error)) { return false; }
                bool result = false;
                switch (opcode)
                {
                case 0x5B: result = a == b; break;
                case 0x5C: result = a != b; break;
                case 0x5D: result = a < b; break;
                case 0x5E: result = a > b; break;
                case 0x5F: result = a <= b; break;
                default: result = a >= b; break;
                }
                stack.push_back(WasmValue::FromI32(result ? 1u : 0u));
                return true;
            }
            // ---- f32 一元/二元 ----
            case 0x8B: case 0x8C: case 0x8D: case 0x8E:
            case 0x8F: case 0x90: case 0x91:
            {
                Float32 a = 0.0f;
                if (!PopF32(stack, a, error)) { return false; }
                Float32 result = 0.0f;
                switch (opcode)
                {
                case 0x8B: result = std::fabs(a); break;
                case 0x8C: result = -a; break;
                case 0x8D: result = std::ceil(a); break;
                case 0x8E: result = std::floor(a); break;
                case 0x8F: result = std::trunc(a); break;
                case 0x90: result = std::nearbyint(a); break;
                default: result = std::sqrt(a); break;
                }
                stack.push_back(WasmValue::FromF32(result));
                return true;
            }
            case 0x92: case 0x93: case 0x94: case 0x95:
            case 0x96: case 0x97: case 0x98:
            {
                Float32 b = 0.0f, a = 0.0f;
                if (!PopF32(stack, b, error) || !PopF32(stack, a, error)) { return false; }
                Float32 result = 0.0f;
                switch (opcode)
                {
                case 0x92: result = a + b; break;
                case 0x93: result = a - b; break;
                case 0x94: result = a * b; break;
                case 0x95: result = a / b; break;
                case 0x96: result = Min32(a, b); break;
                case 0x97: result = Max32(a, b); break;
                default: result = std::copysign(a, b); break;
                }
                stack.push_back(WasmValue::FromF32(result));
                return true;
            }
            // ---- f64 比较 ----
            case 0x61: case 0x62: case 0x63: case 0x64: case 0x65: case 0x66:
            {
                Float64 b = 0.0, a = 0.0;
                if (!PopF64(stack, b, error) || !PopF64(stack, a, error)) { return false; }
                bool result = false;
                switch (opcode)
                {
                case 0x61: result = a == b; break;
                case 0x62: result = a != b; break;
                case 0x63: result = a < b; break;
                case 0x64: result = a > b; break;
                case 0x65: result = a <= b; break;
                default: result = a >= b; break;
                }
                stack.push_back(WasmValue::FromI32(result ? 1u : 0u));
                return true;
            }
            // ---- f64 一元/二元 ----
            case 0x99: case 0x9A: case 0x9B: case 0x9C:
            case 0x9D: case 0x9E: case 0x9F:
            {
                Float64 a = 0.0;
                if (!PopF64(stack, a, error)) { return false; }
                Float64 result = 0.0;
                switch (opcode)
                {
                case 0x99: result = std::fabs(a); break;
                case 0x9A: result = -a; break;
                case 0x9B: result = std::ceil(a); break;
                case 0x9C: result = std::floor(a); break;
                case 0x9D: result = std::trunc(a); break;
                case 0x9E: result = std::nearbyint(a); break;
                default: result = std::sqrt(a); break;
                }
                stack.push_back(WasmValue::FromF64(result));
                return true;
            }
            case 0xA0: case 0xA1: case 0xA2: case 0xA3:
            case 0xA4: case 0xA5: case 0xA6:
            {
                Float64 b = 0.0, a = 0.0;
                if (!PopF64(stack, b, error) || !PopF64(stack, a, error)) { return false; }
                Float64 result = 0.0;
                switch (opcode)
                {
                case 0xA0: result = a + b; break;
                case 0xA1: result = a - b; break;
                case 0xA2: result = a * b; break;
                case 0xA3: result = a / b; break;
                case 0xA4: result = Min64(a, b); break;
                case 0xA5: result = Max64(a, b); break;
                default: result = std::copysign(a, b); break;
                }
                stack.push_back(WasmValue::FromF64(result));
                return true;
            }
            // ---- 转换 ----
            case 0xA7:
            {
                UInt64 a = 0;
                if (!PopI64(stack, a, error)) { return false; }
                stack.push_back(WasmValue::FromI32(static_cast<UInt32>(a)));
                return true;
            }
            case 0xA8: case 0xA9:
            {
                Float32 a = 0.0f;
                if (!PopF32(stack, a, error)) { return false; }
                if (opcode == 0xA8)
                {
                    Int64 value = 0;
                    if (!TruncToInt(a, -2147483648.0, 2147483648.0, value, error)) { return false; }
                    stack.push_back(WasmValue::FromI32(static_cast<UInt32>(value)));
                }
                else
                {
                    UInt64 value = 0;
                    if (!TruncToUInt(a, 4294967296.0, value, error)) { return false; }
                    stack.push_back(WasmValue::FromI32(static_cast<UInt32>(value)));
                }
                return true;
            }
            case 0xAA: case 0xAB:
            {
                Float64 a = 0.0;
                if (!PopF64(stack, a, error)) { return false; }
                if (opcode == 0xAA)
                {
                    Int64 value = 0;
                    if (!TruncToInt(a, -2147483648.0, 2147483648.0, value, error)) { return false; }
                    stack.push_back(WasmValue::FromI32(static_cast<UInt32>(value)));
                }
                else
                {
                    UInt64 value = 0;
                    if (!TruncToUInt(a, 4294967296.0, value, error)) { return false; }
                    stack.push_back(WasmValue::FromI32(static_cast<UInt32>(value)));
                }
                return true;
            }
            case 0xAC: case 0xAD:
            {
                UInt32 a = 0;
                if (!PopI32(stack, a, error)) { return false; }
                if (opcode == 0xAC)
                {
                    stack.push_back(WasmValue::FromI64(static_cast<UInt64>(
                        static_cast<Int64>(static_cast<Int32>(a)))));
                }
                else
                {
                    stack.push_back(WasmValue::FromI64(a));
                }
                return true;
            }
            case 0xAE: case 0xAF:
            {
                Float32 a = 0.0f;
                if (!PopF32(stack, a, error)) { return false; }
                if (opcode == 0xAE)
                {
                    Int64 value = 0;
                    if (!TruncToInt(a, -9223372036854775808.0, 9223372036854775808.0,
                                    value, error))
                    {
                        return false;
                    }
                    stack.push_back(WasmValue::FromI64(static_cast<UInt64>(value)));
                }
                else
                {
                    UInt64 value = 0;
                    if (!TruncToUInt(a, 18446744073709551616.0, value, error)) { return false; }
                    stack.push_back(WasmValue::FromI64(value));
                }
                return true;
            }
            case 0xB0: case 0xB1:
            {
                Float64 a = 0.0;
                if (!PopF64(stack, a, error)) { return false; }
                if (opcode == 0xB0)
                {
                    Int64 value = 0;
                    if (!TruncToInt(a, -9223372036854775808.0, 9223372036854775808.0,
                                    value, error))
                    {
                        return false;
                    }
                    stack.push_back(WasmValue::FromI64(static_cast<UInt64>(value)));
                }
                else
                {
                    UInt64 value = 0;
                    if (!TruncToUInt(a, 18446744073709551616.0, value, error)) { return false; }
                    stack.push_back(WasmValue::FromI64(value));
                }
                return true;
            }
            case 0xB2: case 0xB3:
            {
                UInt32 a = 0;
                if (!PopI32(stack, a, error)) { return false; }
                const Float32 value = (opcode == 0xB2)
                    ? static_cast<Float32>(static_cast<Int32>(a))
                    : static_cast<Float32>(a);
                stack.push_back(WasmValue::FromF32(value));
                return true;
            }
            case 0xB4: case 0xB5:
            {
                UInt64 a = 0;
                if (!PopI64(stack, a, error)) { return false; }
                const Float32 value = (opcode == 0xB4)
                    ? static_cast<Float32>(static_cast<Int64>(a))
                    : static_cast<Float32>(a);
                stack.push_back(WasmValue::FromF32(value));
                return true;
            }
            case 0xB6:
            {
                Float64 a = 0.0;
                if (!PopF64(stack, a, error)) { return false; }
                stack.push_back(WasmValue::FromF32(static_cast<Float32>(a)));
                return true;
            }
            case 0xB7: case 0xB8:
            {
                UInt32 a = 0;
                if (!PopI32(stack, a, error)) { return false; }
                const Float64 value = (opcode == 0xB7)
                    ? static_cast<Float64>(static_cast<Int32>(a))
                    : static_cast<Float64>(a);
                stack.push_back(WasmValue::FromF64(value));
                return true;
            }
            case 0xB9: case 0xBA:
            {
                UInt64 a = 0;
                if (!PopI64(stack, a, error)) { return false; }
                const Float64 value = (opcode == 0xB9)
                    ? static_cast<Float64>(static_cast<Int64>(a))
                    : static_cast<Float64>(a);
                stack.push_back(WasmValue::FromF64(value));
                return true;
            }
            case 0xBB:
            {
                Float32 a = 0.0f;
                if (!PopF32(stack, a, error)) { return false; }
                stack.push_back(WasmValue::FromF64(static_cast<Float64>(a)));
                return true;
            }
            case 0xBC:
            {
                Float32 a = 0.0f;
                if (!PopF32(stack, a, error)) { return false; }
                stack.push_back(WasmValue::FromI32(std::bit_cast<UInt32>(a)));
                return true;
            }
            case 0xBD:
            {
                Float64 a = 0.0;
                if (!PopF64(stack, a, error)) { return false; }
                stack.push_back(WasmValue::FromI64(std::bit_cast<UInt64>(a)));
                return true;
            }
            case 0xBE:
            {
                UInt32 a = 0;
                if (!PopI32(stack, a, error)) { return false; }
                stack.push_back(WasmValue::FromF32(std::bit_cast<Float32>(a)));
                return true;
            }
            case 0xBF:
            {
                UInt64 a = 0;
                if (!PopI64(stack, a, error)) { return false; }
                stack.push_back(WasmValue::FromF64(std::bit_cast<Float64>(a)));
                return true;
            }
            // ---- 符号扩展（sign-extension operators） ----
            case 0xC0:
            {
                UInt32 a = 0;
                if (!PopI32(stack, a, error)) { return false; }
                const Int32 extended = static_cast<Int32>(static_cast<Int8>(a & 0xFFu));
                stack.push_back(WasmValue::FromI32(static_cast<UInt32>(extended)));
                return true;
            }
            case 0xC1:
            {
                UInt32 a = 0;
                if (!PopI32(stack, a, error)) { return false; }
                const Int32 extended = static_cast<Int32>(static_cast<Int16>(a & 0xFFFFu));
                stack.push_back(WasmValue::FromI32(static_cast<UInt32>(extended)));
                return true;
            }
            case 0xC2:
            {
                UInt64 a = 0;
                if (!PopI64(stack, a, error)) { return false; }
                const Int64 extended = static_cast<Int64>(static_cast<Int8>(a & 0xFFu));
                stack.push_back(WasmValue::FromI64(static_cast<UInt64>(extended)));
                return true;
            }
            case 0xC3:
            {
                UInt64 a = 0;
                if (!PopI64(stack, a, error)) { return false; }
                const Int64 extended = static_cast<Int64>(static_cast<Int16>(a & 0xFFFFu));
                stack.push_back(WasmValue::FromI64(static_cast<UInt64>(extended)));
                return true;
            }
            case 0xC4:
            {
                UInt64 a = 0;
                if (!PopI64(stack, a, error)) { return false; }
                const Int64 extended = static_cast<Int64>(static_cast<Int32>(a & 0xFFFFFFFFu));
                stack.push_back(WasmValue::FromI64(static_cast<UInt64>(extended)));
                return true;
            }
            default:
                return Fail(error, "unsupported numeric opcode");
            }
        }

        /// <summary>饱和截断为有符号 32 位（NaN → 0，越界钳制到端点）。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>i32 位模式。</returns>
        static UInt32 TruncSatI32(Float64 value) noexcept
        {
            if (std::isnan(value)) { return 0; }
            if (value <= -2147483648.0) { return 0x80000000u; }
            if (value >= 2147483648.0) { return 0x7FFFFFFFu; }
            return static_cast<UInt32>(static_cast<Int32>(std::trunc(value)));
        }

        /// <summary>饱和截断为无符号 32 位。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>i32 位模式。</returns>
        static UInt32 TruncSatU32(Float64 value) noexcept
        {
            if (std::isnan(value) || value <= 0.0) { return 0; }
            if (value >= 4294967296.0) { return 0xFFFFFFFFu; }
            return static_cast<UInt32>(std::trunc(value));
        }

        /// <summary>饱和截断为有符号 64 位。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>i64 位模式。</returns>
        static UInt64 TruncSatI64(Float64 value) noexcept
        {
            if (std::isnan(value)) { return 0; }
            if (value <= -9223372036854775808.0) { return 0x8000000000000000ull; }
            if (value >= 9223372036854775808.0) { return 0x7FFFFFFFFFFFFFFFull; }
            return static_cast<UInt64>(static_cast<Int64>(std::trunc(value)));
        }

        /// <summary>饱和截断为无符号 64 位。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>i64 位模式。</returns>
        static UInt64 TruncSatU64(Float64 value) noexcept
        {
            if (std::isnan(value) || value <= 0.0) { return 0; }
            if (value >= 18446744073709551616.0) { return 0xFFFFFFFFFFFFFFFFull; }
            return static_cast<UInt64>(std::trunc(value));
        }

        /// <summary>执行 0xFC 前缀指令：饱和截断 0..7 与批量内存 10/11。</summary>
        /// <param name="subOpcode">子操作码。</param>
        /// <param name="stack">操作数栈。</param>
        /// <param name="memory">线性内存（memory.copy / memory.fill 可写）。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>执行成功返回 true。</returns>
        static bool ExecuteSaturating(UInt32 subOpcode, std::vector<WasmValue>& stack,
                                      std::vector<UInt8>& memory, String& error)
        {
            switch (subOpcode)
            {
            case 0:
            case 1:
            {
                Float32 a = 0.0f;
                if (!PopF32(stack, a, error)) { return false; }
                stack.push_back(WasmValue::FromI32(
                    subOpcode == 0 ? TruncSatI32(a) : TruncSatU32(a)));
                return true;
            }
            case 2:
            case 3:
            {
                Float64 a = 0.0;
                if (!PopF64(stack, a, error)) { return false; }
                stack.push_back(WasmValue::FromI32(
                    subOpcode == 2 ? TruncSatI32(a) : TruncSatU32(a)));
                return true;
            }
            case 4:
            case 5:
            {
                Float32 a = 0.0f;
                if (!PopF32(stack, a, error)) { return false; }
                stack.push_back(WasmValue::FromI64(
                    subOpcode == 4 ? TruncSatI64(a) : TruncSatU64(a)));
                return true;
            }
            case 6:
            case 7:
            {
                Float64 a = 0.0;
                if (!PopF64(stack, a, error)) { return false; }
                stack.push_back(WasmValue::FromI64(
                    subOpcode == 6 ? TruncSatI64(a) : TruncSatU64(a)));
                return true;
            }
            case 10:
            {
                UInt32 length = 0;
                UInt32 source = 0;
                UInt32 destination = 0;
                if (!PopI32(stack, length, error) || !PopI32(stack, source, error) ||
                    !PopI32(stack, destination, error))
                {
                    return false;
                }
                if (static_cast<UInt64>(destination) + length > memory.size() ||
                    static_cast<UInt64>(source) + length > memory.size())
                {
                    return Fail(error, "out-of-bounds memory.copy");
                }
                if (length > 0)
                {
                    std::memmove(memory.data() + destination,
                                 memory.data() + source, length);
                }
                return true;
            }
            case 11:
            {
                UInt32 length = 0;
                UInt32 value = 0;
                UInt32 destination = 0;
                if (!PopI32(stack, length, error) || !PopI32(stack, value, error) ||
                    !PopI32(stack, destination, error))
                {
                    return false;
                }
                if (static_cast<UInt64>(destination) + length > memory.size())
                {
                    return Fail(error, "out-of-bounds memory.fill");
                }
                if (length > 0)
                {
                    std::memset(memory.data() + destination,
                                static_cast<int>(value & 0xFFu), length);
                }
                return true;
            }
            default:
                return Fail(error, "unsupported prefixed opcode");
            }
        }

        /// <summary>执行内存指令。</summary>
        static bool ExecuteMemory(UInt8 opcode, std::vector<WasmValue>& stack,
                                  std::vector<UInt8>& memory, UInt32 offset,
                                  String& error)
        {
            const auto checkRange = [&](UInt64 address, UInt64 size) -> bool
            {
                if (address + size > memory.size())
                {
                    return Fail(error, "out-of-bounds memory access");
                }
                return true;
            };
            const auto loadUnsigned = [&](UInt64 address, SizeType size) -> UInt64
            {
                UInt64 value = 0;
                for (SizeType i = 0; i < size; ++i)
                {
                    value |= (static_cast<UInt64>(memory[static_cast<SizeType>(address) + i])
                              << (8 * i));
                }
                return value;
            };
            const auto storeUnsigned = [&](UInt64 address, UInt64 value, SizeType size)
            {
                for (SizeType i = 0; i < size; ++i)
                {
                    memory[static_cast<SizeType>(address) + i] =
                        static_cast<UInt8>((value >> (8 * i)) & 0xFFu);
                }
            };
            const auto popAddress = [&](UInt64& address) -> bool
            {
                UInt32 base = 0;
                if (!PopI32(stack, base, error)) { return false; }
                address = static_cast<UInt64>(base) + offset;
                return true;
            };

            switch (opcode)
            {
            case 0x28: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 4)) return false; stack.push_back(WasmValue::FromI32(static_cast<UInt32>(loadUnsigned(address, 4)))); return true; }
            case 0x29: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 8)) return false; stack.push_back(WasmValue::FromI64(loadUnsigned(address, 8))); return true; }
            case 0x2A: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 4)) return false; stack.push_back(WasmValue::FromF32(std::bit_cast<Float32>(static_cast<UInt32>(loadUnsigned(address, 4))))); return true; }
            case 0x2B: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 8)) return false; stack.push_back(WasmValue::FromF64(std::bit_cast<Float64>(loadUnsigned(address, 8)))); return true; }
            case 0x2C: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 1)) return false; stack.push_back(WasmValue::FromI32(static_cast<UInt32>(static_cast<Int32>(static_cast<Int8>(loadUnsigned(address, 1)))))); return true; }
            case 0x2D: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 1)) return false; stack.push_back(WasmValue::FromI32(static_cast<UInt32>(loadUnsigned(address, 1)))); return true; }
            case 0x2E: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 2)) return false; stack.push_back(WasmValue::FromI32(static_cast<UInt32>(static_cast<Int32>(static_cast<Int16>(loadUnsigned(address, 2)))))); return true; }
            case 0x2F: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 2)) return false; stack.push_back(WasmValue::FromI32(static_cast<UInt32>(loadUnsigned(address, 2)))); return true; }
            case 0x30: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 1)) return false; stack.push_back(WasmValue::FromI64(static_cast<UInt64>(static_cast<Int64>(static_cast<Int8>(loadUnsigned(address, 1)))))); return true; }
            case 0x31: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 1)) return false; stack.push_back(WasmValue::FromI64(loadUnsigned(address, 1))); return true; }
            case 0x32: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 2)) return false; stack.push_back(WasmValue::FromI64(static_cast<UInt64>(static_cast<Int64>(static_cast<Int16>(loadUnsigned(address, 2)))))); return true; }
            case 0x33: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 2)) return false; stack.push_back(WasmValue::FromI64(loadUnsigned(address, 2))); return true; }
            case 0x34: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 4)) return false; stack.push_back(WasmValue::FromI64(static_cast<UInt64>(static_cast<Int64>(static_cast<Int32>(loadUnsigned(address, 4)))))); return true; }
            case 0x35: { UInt64 address = 0; if (!popAddress(address) || !checkRange(address, 4)) return false; stack.push_back(WasmValue::FromI64(loadUnsigned(address, 4))); return true; }
            case 0x36:
            {
                UInt32 value = 0;
                if (!PopI32(stack, value, error)) { return false; }
                UInt64 address = 0;
                if (!popAddress(address) || !checkRange(address, 4)) { return false; }
                storeUnsigned(address, value, 4);
                return true;
            }
            case 0x37:
            {
                UInt64 value = 0;
                if (!PopI64(stack, value, error)) { return false; }
                UInt64 address = 0;
                if (!popAddress(address) || !checkRange(address, 8)) { return false; }
                storeUnsigned(address, value, 8);
                return true;
            }
            case 0x38:
            {
                Float32 value = 0.0f;
                if (!PopF32(stack, value, error)) { return false; }
                UInt64 address = 0;
                if (!popAddress(address) || !checkRange(address, 4)) { return false; }
                storeUnsigned(address, std::bit_cast<UInt32>(value), 4);
                return true;
            }
            case 0x39:
            {
                Float64 value = 0.0;
                if (!PopF64(stack, value, error)) { return false; }
                UInt64 address = 0;
                if (!popAddress(address) || !checkRange(address, 8)) { return false; }
                storeUnsigned(address, std::bit_cast<UInt64>(value), 8);
                return true;
            }
            case 0x3A:
            {
                UInt32 value = 0;
                if (!PopI32(stack, value, error)) { return false; }
                UInt64 address = 0;
                if (!popAddress(address) || !checkRange(address, 1)) { return false; }
                storeUnsigned(address, value, 1);
                return true;
            }
            case 0x3B:
            {
                UInt32 value = 0;
                if (!PopI32(stack, value, error)) { return false; }
                UInt64 address = 0;
                if (!popAddress(address) || !checkRange(address, 2)) { return false; }
                storeUnsigned(address, value, 2);
                return true;
            }
            case 0x3C:
            {
                UInt64 value = 0;
                if (!PopI64(stack, value, error)) { return false; }
                UInt64 address = 0;
                if (!popAddress(address) || !checkRange(address, 1)) { return false; }
                storeUnsigned(address, value, 1);
                return true;
            }
            case 0x3D:
            {
                UInt64 value = 0;
                if (!PopI64(stack, value, error)) { return false; }
                UInt64 address = 0;
                if (!popAddress(address) || !checkRange(address, 2)) { return false; }
                storeUnsigned(address, value, 2);
                return true;
            }
            case 0x3E:
            {
                UInt64 value = 0;
                if (!PopI64(stack, value, error)) { return false; }
                UInt64 address = 0;
                if (!popAddress(address) || !checkRange(address, 4)) { return false; }
                storeUnsigned(address, value, 4);
                return true;
            }
            default:
                return Fail(error, "unsupported memory opcode");
            }
        }

        /// <summary>分支到指定深度的控制帧。</summary>
        static bool Branch(std::vector<WasmValue>& stack,
                           std::vector<ControlFrame>& control, UInt32 depth,
                           SizeType& pc, String& error)
        {
            if (depth >= control.size())
            {
                return Fail(error, "branch depth out of range");
            }
            const ControlFrame target = control[control.size() - 1 - depth];
            if (target.Kind == FrameLoop)
            {
                stack.resize(target.StackHeight);
                control.resize(control.size() - depth);
                pc = target.BodyStart;
                return true;
            }
            WasmValue carried;
            if (target.Arity > 0)
            {
                if (stack.size() <= target.StackHeight)
                {
                    return Fail(error, "branch is missing its result value");
                }
                carried = stack.back();
            }
            stack.resize(target.StackHeight);
            if (target.Arity > 0) { stack.push_back(carried); }
            control.resize(control.size() - depth);
            pc = target.EndPc;
            return true;
        }

        /// <summary>准备调用深度对应的现场池（只扩容，不分配具体现场）。</summary>
        void EnsureScratch(const WasmRunOptions& options)
        {
            // 上限防止把 MaxCallDepth 设成天文数字时一次性分配过多槽位。
            constexpr UInt32 MaximumScratchDepth = 1u << 20;
            const UInt32 limit = (options.MaxCallDepth < MaximumScratchDepth)
                ? options.MaxCallDepth : MaximumScratchDepth;
            const SizeType needed = static_cast<SizeType>(limit) + 2;
            if (scratch_.size() < needed) { scratch_.resize(needed); }
        }

        /// <summary>执行一个函数；栈上已有按顺序压入的实参，成功时结果留在栈顶。</summary>
        bool InvokeFunction(UInt32 functionIndex, std::vector<WasmValue>& stack,
                            const WasmRunOptions& options, SizeType& steps, UInt32 depth,
                            String& error)
        {
            if (depth > options.MaxCallDepth)
            {
                return Fail(error, "call depth limit exceeded");
            }
            if (depth >= scratch_.size())
            {
                return Fail(error, "call depth limit exceeded");
            }
            if (!scratch_[depth]) { scratch_[depth] = std::make_unique<FrameScratch>(); }
            FrameScratch& scratch = *scratch_[depth];
            if (functionIndex >= module_.Functions.size())
            {
                return Fail(error, "function index out of range");
            }
            const WasmFunctionBody& function = module_.Functions[functionIndex];
            if (function.TypeIndex >= module_.Types.size())
            {
                return Fail(error, "function type index out of range");
            }
            const WasmFunctionSignature& signature = module_.Types[function.TypeIndex];
            if (signature.Results.size() > 1)
            {
                return Fail(error, "multi-value results are not supported");
            }
            if (stack.size() < signature.Parameters.size())
            {
                return Fail(error, "not enough arguments");
            }

            std::vector<WasmValue>& locals = scratch.Locals;
            locals.clear();
            locals.resize(signature.Parameters.size() + function.Locals.size());
            for (SizeType i = signature.Parameters.size(); i-- > 0; )
            {
                if (stack.back().Type != signature.Parameters[i])
                {
                    return Fail(error, "argument type mismatch");
                }
                locals[i] = stack.back();
                stack.pop_back();
            }
            for (SizeType i = 0; i < function.Locals.size(); ++i)
            {
                locals[signature.Parameters.size() + i] = ZeroOf(function.Locals[i]);
            }

            const SizeType frameBase = stack.size();
            std::vector<ControlFrame>& control = scratch.Control;
            control.clear();
            const CodeLayout& layout = layouts_[functionIndex];
            control.push_back(ControlFrame{FrameFunction, 0, layout.FunctionEnd,
                                           frameBase,
                                           static_cast<UInt8>(signature.Results.size())});

            const std::vector<UInt8>& code = function.Code;
            SizeType pc = 0;
            while (pc < code.size())
            {
                if (++steps > options.MaxSteps)
                {
                    return Fail(error, "instruction step limit exceeded");
                }
                if (stack.size() > options.MaxStack)
                {
                    return Fail(error, "operand stack limit exceeded");
                }
                if (stack.size() > maxStackDepth_) { maxStackDepth_ = stack.size(); }
                const SizeType opPc = pc;
                const UInt8 opcode = code[pc++];
                const CachedOperands& cached = layout.Operands[opPc];
                pc = cached.NextPc;
                switch (opcode)
                {
                case 0x00:
                    return Fail(error, "unreachable instruction executed");
                case 0x01:
                    break;
                case 0x02: case 0x03: case 0x04:
                {
                    UInt8 arity = 0;
                    if (!BlockArity(static_cast<UInt8>(cached.A), arity))
                    {
                        return Fail(error, "invalid block type");
                    }
                    bool condition = true;
                    if (opcode == 0x04)
                    {
                        UInt32 value = 0;
                        if (!PopI32(stack, value, error)) { return false; }
                        condition = value != 0;
                    }
                    ControlFrame frame;
                    frame.Kind = opcode;
                    frame.BodyStart = pc;
                    frame.EndPc = layout.EndOf[opPc];
                    frame.StackHeight = stack.size();
                    frame.Arity = arity;
                    control.push_back(frame);
                    if (opcode == 0x04 && !condition)
                    {
                        const SizeType elsePc = layout.ElseOf[opPc];
                        pc = (elsePc != NoOffset) ? elsePc + 1 : frame.EndPc;
                    }
                    break;
                }
                case 0x05:
                    pc = control.back().EndPc;
                    break;
                case 0x0B:
                {
                    const ControlFrame frame = control.back();
                    control.pop_back();
                    if (frame.Kind == FrameFunction)
                    {
                        if (stack.size() != frameBase + signature.Results.size())
                        {
                            return Fail(error, "result count mismatch");
                        }
                        for (SizeType i = 0; i < signature.Results.size(); ++i)
                        {
                            if (stack[frameBase + i].Type != signature.Results[i])
                            {
                                return Fail(error, "result type mismatch");
                            }
                        }
                        // 结果留在栈上：调用方直接继续使用，省掉一次临时 vector。
                        return true;
                    }
                    break;
                }
                case 0x0C:
                {
                    const UInt32 depthLabel = cached.A;
                    if (!Branch(stack, control, depthLabel, pc, error)) { return false; }
                    break;
                }
                case 0x0D:
                {
                    const UInt32 depthLabel = cached.A;
                    UInt32 condition = 0;
                    if (!PopI32(stack, condition, error)) { return false; }
                    if (condition != 0 && !Branch(stack, control, depthLabel, pc, error))
                    {
                        return false;
                    }
                    break;
                }
                case 0x0E:
                {
                    const UInt32 count = cached.A;
                    const UInt32* labels = layout.BranchLabels.data() + cached.B;
                    UInt32 selector = 0;
                    if (!PopI32(stack, selector, error)) { return false; }
                    const UInt32 label = (selector < count) ? labels[selector]
                                                            : labels[count];
                    if (!Branch(stack, control, label, pc, error)) { return false; }
                    break;
                }
                case 0x0F:
                    if (!Branch(stack, control,
                                static_cast<UInt32>(control.size() - 1), pc, error))
                    {
                        return false;
                    }
                    break;
                case 0x10:
                {
                    const UInt32 target = cached.A;
                    if (!InvokeFunction(target, stack, options, steps, depth + 1, error))
                    {
                        return false;
                    }
                    break;
                }
                case 0x11:
                {
                    const UInt32 typeIndex = cached.A;
                    if (cached.B != 0)
                    {
                        return Fail(error, "unsupported table index in call_indirect");
                    }
                    UInt32 element = 0;
                    if (!PopI32(stack, element, error)) { return false; }
                    if (element >= module_.Table.size())
                    {
                        return Fail(error, "call_indirect table index out of range");
                    }
                    const UInt32 callee = module_.Table[element];
                    if (callee == WasmModuleImage::InvalidTableElement)
                    {
                        return Fail(error, "call_indirect null table element");
                    }
                    if (callee >= module_.Functions.size() ||
                        typeIndex >= module_.Types.size())
                    {
                        return Fail(error, "call_indirect index out of range");
                    }
                    const WasmFunctionBody& target = module_.Functions[callee];
                    if (target.TypeIndex >= module_.Types.size() ||
                        !SameSignature(module_.Types[target.TypeIndex],
                                       module_.Types[typeIndex]))
                    {
                        return Fail(error, "call_indirect signature mismatch");
                    }
                    if (!InvokeFunction(callee, stack, options, steps, depth + 1, error))
                    {
                        return false;
                    }
                    break;
                }
                case 0x1A:
                    if (stack.empty()) { return Fail(error, "drop on empty stack"); }
                    stack.pop_back();
                    break;
                case 0x1B:
                {
                    UInt32 condition = 0;
                    if (!PopI32(stack, condition, error)) { return false; }
                    if (stack.size() < 2) { return Fail(error, "select stack underflow"); }
                    const WasmValue second = stack.back();
                    stack.pop_back();
                    const WasmValue first = stack.back();
                    stack.pop_back();
                    if (first.Type != second.Type)
                    {
                        return Fail(error, "select type mismatch");
                    }
                    stack.push_back(condition != 0 ? first : second);
                    break;
                }
                case 0x20: case 0x21: case 0x22:
                {
                    const UInt32 index = cached.A;
                    if (index >= locals.size())
                    {
                        return Fail(error, "local index out of range");
                    }
                    if (opcode == 0x20)
                    {
                        stack.push_back(locals[index]);
                    }
                    else if (opcode == 0x21)
                    {
                        if (stack.empty()) { return Fail(error, "local.set stack underflow"); }
                        locals[index] = stack.back();
                        stack.pop_back();
                    }
                    else
                    {
                        if (stack.empty()) { return Fail(error, "local.tee stack underflow"); }
                        locals[index] = stack.back();
                    }
                    break;
                }
                case 0x23:
                {
                    if (cached.A >= module_.Globals.size())
                    {
                        return Fail(error, "global index out of range");
                    }
                    stack.push_back(module_.Globals[cached.A].Value);
                    break;
                }
                case 0x24:
                {
                    if (cached.A >= module_.Globals.size())
                    {
                        return Fail(error, "global index out of range");
                    }
                    WasmGlobal& global = module_.Globals[cached.A];
                    if (!global.Mutable)
                    {
                        return Fail(error, "global is immutable");
                    }
                    if (stack.empty()) { return Fail(error, "global.set stack underflow"); }
                    global.Value = stack.back();
                    stack.pop_back();
                    break;
                }
                case 0x3F:
                    stack.push_back(WasmValue::FromI32(
                        static_cast<UInt32>(module_.Memory.size() / 65536u)));
                    break;
                case 0x40:
                {
                    UInt32 delta = 0;
                    if (!PopI32(stack, delta, error)) { return false; }
                    const SizeType pageSize = 65536;
                    const SizeType oldPages = module_.Memory.size() / pageSize;
                    const SizeType limit = 64u * 1024u * 1024u;   // 内存上限 64 MiB
                    if (delta > (limit / pageSize) ||
                        oldPages + delta > limit / pageSize)
                    {
                        stack.push_back(WasmValue::FromI32(0xFFFFFFFFu));
                        break;
                    }
                    module_.Memory.resize((oldPages + delta) * pageSize, 0);
                    stack.push_back(WasmValue::FromI32(static_cast<UInt32>(oldPages)));
                    break;
                }
                case 0x41:
                    stack.push_back(WasmValue::FromI32(cached.A));
                    break;
                case 0x42:
                    stack.push_back(WasmValue::FromI64(cached.Bits));
                    break;
                case 0x43:
                    stack.push_back(WasmValue::FromF32(
                        std::bit_cast<Float32>(static_cast<UInt32>(cached.Bits))));
                    break;
                case 0x44:
                    stack.push_back(WasmValue::FromF64(std::bit_cast<Float64>(cached.Bits)));
                    break;
                case 0xFC:
                    if (!ExecuteSaturating(cached.A, stack, module_.Memory, error))
                    {
                        return false;
                    }
                    break;
                default:
                    if (opcode >= 0x28 && opcode <= 0x3E)
                    {
                        if (!ExecuteMemory(opcode, stack, module_.Memory, cached.B, error))
                        {
                            return false;
                        }
                    }
                    else if (opcode >= 0x45 && opcode <= 0xC4)
                    {
                        if (!ExecuteNumeric(opcode, stack, error)) { return false; }
                    }
                    else
                    {
                        return Fail(error, "unsupported opcode at runtime");
                    }
                    break;
                }
            }
            return Fail(error, "function ended without end");
        }

    public:
        /// <summary>构造执行引擎并预扫描全部函数。</summary>
        /// <param name="module">模块镜像（移动进引擎，内存可被写指令修改）。</param>
        explicit WasmExecutionEngine(WasmModuleImage module)
            : module_(std::move(module))
        {
            layouts_.resize(module_.Functions.size());
            for (SizeType i = 0; i < module_.Functions.size(); ++i)
            {
                const WasmFunctionBody& function = module_.Functions[i];
                if (function.TypeIndex >= module_.Types.size())
                {
                    valid_ = false;
                    error_ = String("function type index out of range");
                    return;
                }
                if (!IndexCode(function.Code, layouts_[i], error_))
                {
                    valid_ = false;
                    return;
                }
            }
            for (const WasmExport& item : module_.Exports)
            {
                if (item.Kind == 0 && item.Index >= module_.Functions.size())
                {
                    valid_ = false;
                    error_ = String("export function index out of range");
                    return;
                }
                if (item.Kind == 3 && item.Index >= module_.Globals.size())
                {
                    valid_ = false;
                    error_ = String("export global index out of range");
                    return;
                }
                if (item.Kind > 3)
                {
                    valid_ = false;
                    error_ = String("export kind out of range");
                    return;
                }
            }
            if (module_.StartFunction != WasmModuleImage::InvalidStart)
            {
                if (module_.StartFunction >= module_.Functions.size())
                {
                    valid_ = false;
                    error_ = String("start function index out of range");
                    return;
                }
                const WasmFunctionBody& start = module_.Functions[module_.StartFunction];
                const WasmFunctionSignature& signature = module_.Types[start.TypeIndex];
                if (!signature.Parameters.empty() || !signature.Results.empty())
                {
                    valid_ = false;
                    error_ = String("start function must have no parameters or results");
                    return;
                }
                valid_ = true;
                std::vector<WasmValue> stack;
                SizeType steps = 0;
                const WasmRunOptions options;
                EnsureScratch(options);
                if (!InvokeFunction(module_.StartFunction, stack, options, steps, 0, error_))
                {
                    valid_ = false;
                    return;
                }
            }
            valid_ = true;
        }

        /// <summary>模块是否通过构造期检查。</summary>
        /// <returns>全部函数体可执行返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return valid_; }
        /// <summary>构造期错误。</summary>
        /// <returns>错误文本；成功时为空。</returns>
        [[nodiscard]] const String& Error() const noexcept { return error_; }

        /// <summary>调用一个函数。</summary>
        /// <param name="functionIndex">函数索引。</param>
        /// <param name="arguments">实参（顺序与签名一致）。</param>
        /// <param name="error">失败原因。</param>
        /// <param name="options">执行上限。</param>
        /// <returns>返回值列表；失败时为空。</returns>
        [[nodiscard]] std::vector<WasmValue> Invoke(
            UInt32 functionIndex, const std::vector<WasmValue>& arguments, String& error,
            WasmRunOptions options = WasmRunOptions())
        {
            error = String();
            std::vector<WasmValue> results;
            if (!valid_)
            {
                error = error_;
                return results;
            }
            if (functionIndex >= module_.Functions.size())
            {
                error = String("function index out of range");
                return results;
            }
            const WasmFunctionSignature& signature =
                module_.Types[module_.Functions[functionIndex].TypeIndex];
            if (arguments.size() != signature.Parameters.size())
            {
                error = String("argument count mismatch");
                return results;
            }
            const SizeType argumentsSize = arguments.size();
            for (SizeType i = 0; i < argumentsSize; ++i)
            {
                if (arguments[i].Type != signature.Parameters[i])
                {
                    error = String("argument type mismatch");
                    return results;
                }
            }
            std::vector<WasmValue> stack = arguments;
            SizeType steps = 0;
            EnsureScratch(options);
            if (!InvokeFunction(functionIndex, stack, options, steps, 0, error))
            {
                results.clear();
                return results;
            }
            ++invokeCount_;
            totalSteps_ += steps;
            results.assign(stack.begin(), stack.end());
            return results;
        }

        /// <summary>读取线性内存的一段字节（越界返回空，不做部分读取）。</summary>
        /// <param name="offset">起始字节偏移。</param>
        /// <param name="size">字节数。</param>
        /// <returns>拷贝出的字节；范围非法时为空。</returns>
        [[nodiscard]] std::vector<UInt8> ReadMemory(UInt32 offset, SizeType size) const
        {
            std::vector<UInt8> bytes;
            if (offset > module_.Memory.size()) { return bytes; }
            if (size > module_.Memory.size() - offset) { return bytes; }
            bytes.assign(module_.Memory.begin() + offset,
                         module_.Memory.begin() + offset + size);
            return bytes;
        }

        /// <summary>向线性内存写一段字节（越界时不写入任何字节）。</summary>
        /// <param name="offset">起始字节偏移。</param>
        /// <param name="bytes">源字节。</param>
        /// <returns>全部写入返回 true。</returns>
        bool WriteMemory(UInt32 offset, const std::vector<UInt8>& bytes)
        {
            if (offset > module_.Memory.size()) { return false; }
            if (bytes.size() > module_.Memory.size() - offset) { return false; }
            if (!bytes.empty())
            {
                std::memcpy(module_.Memory.data() + offset, bytes.data(),
                            bytes.size());
            }
            return true;
        }

        /// <summary>按小端读 32 位整数。</summary>
        /// <param name="offset">字节偏移。</param>
        /// <param name="value">输出值。</param>
        /// <returns>范围合法返回 true。</returns>
        [[nodiscard]] bool TryReadU32(UInt32 offset, UInt32& value) const noexcept
        {
            if (offset > module_.Memory.size() ||
                module_.Memory.size() - offset < 4)
            {
                return false;
            }
            const UInt8* source = module_.Memory.data() + offset;
            value = static_cast<UInt32>(source[0]) |
                    (static_cast<UInt32>(source[1]) << 8) |
                    (static_cast<UInt32>(source[2]) << 16) |
                    (static_cast<UInt32>(source[3]) << 24);
            return true;
        }

        /// <summary>按小端读 64 位整数。</summary>
        /// <param name="offset">字节偏移。</param>
        /// <param name="value">输出值。</param>
        /// <returns>范围合法返回 true。</returns>
        [[nodiscard]] bool TryReadU64(UInt32 offset, UInt64& value) const noexcept
        {
            UInt32 low = 0;
            UInt32 high = 0;
            if (!TryReadU32(offset, low)) { return false; }
            if (!TryReadU32(offset + 4, high)) { return false; }
            value = static_cast<UInt64>(low) | (static_cast<UInt64>(high) << 32);
            return true;
        }

        /// <summary>按小端写 32 位整数。</summary>
        /// <param name="offset">字节偏移。</param>
        /// <param name="value">待写入值。</param>
        /// <returns>范围合法返回 true。</returns>
        bool TryWriteU32(UInt32 offset, UInt32 value) noexcept
        {
            if (offset > module_.Memory.size() ||
                module_.Memory.size() - offset < 4)
            {
                return false;
            }
            UInt8* target = module_.Memory.data() + offset;
            target[0] = static_cast<UInt8>(value & 0xFFu);
            target[1] = static_cast<UInt8>((value >> 8) & 0xFFu);
            target[2] = static_cast<UInt8>((value >> 16) & 0xFFu);
            target[3] = static_cast<UInt8>((value >> 24) & 0xFFu);
            return true;
        }

        /// <summary>按小端写 64 位整数。</summary>
        /// <param name="offset">字节偏移。</param>
        /// <param name="value">待写入值。</param>
        /// <returns>范围合法返回 true。</returns>
        bool TryWriteU64(UInt32 offset, UInt64 value) noexcept
        {
            if (offset > module_.Memory.size() ||
                module_.Memory.size() - offset < 8)
            {
                return false;
            }
            return TryWriteU32(offset, static_cast<UInt32>(value & 0xFFFFFFFFu)) &&
                   TryWriteU32(offset + 4, static_cast<UInt32>(value >> 32));
        }

        /// <summary>按导出名查找导出项。</summary>
        /// <param name="name">导出名。</param>
        /// <returns>导出项指针；不存在为 nullptr。</returns>
        [[nodiscard]] const WasmExport* FindExport(const String& name) const noexcept
        {
            for (const WasmExport& item : module_.Exports)
            {
                if (item.Name == name) { return &item; }
            }
            return nullptr;
        }

        /// <summary>函数数量。</summary>
        /// <returns>函数段条目数。</returns>
        [[nodiscard]] SizeType FunctionCount() const noexcept
        {
            return module_.Functions.size();
        }

        /// <summary>全局变量数量。</summary>
        /// <returns>全局段条目数。</returns>
        [[nodiscard]] SizeType GlobalCount() const noexcept
        {
            return module_.Globals.size();
        }

        /// <summary>导出项数量。</summary>
        /// <returns>导出段条目数。</returns>
        [[nodiscard]] SizeType ExportCount() const noexcept
        {
            return module_.Exports.size();
        }

        /// <summary>函数表大小。</summary>
        /// <returns>表条目数。</returns>
        [[nodiscard]] SizeType TableSize() const noexcept
        {
            return module_.Table.size();
        }

        /// <summary>线性内存页数（每页 64 KiB）。</summary>
        /// <returns>页数。</returns>
        [[nodiscard]] SizeType MemoryPages() const noexcept
        {
            return module_.Memory.size() / 65536u;
        }

        /// <summary>按导出顺序返回全部导出名。</summary>
        /// <returns>名字列表。</returns>
        [[nodiscard]] std::vector<String> ExportNames() const
        {
            std::vector<String> names;
            names.reserve(module_.Exports.size());
            for (const WasmExport& item : module_.Exports)
            {
                names.push_back(item.Name);
            }
            return names;
        }

        /// <summary>是否存在指定导出名。</summary>
        /// <param name="name">导出名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool HasExport(const String& name) const noexcept
        {
            return FindExport(name) != nullptr;
        }

        /// <summary>取函数签名。</summary>
        /// <param name="functionIndex">函数索引。</param>
        /// <returns>签名指针；越界为 nullptr。</returns>
        [[nodiscard]] const WasmFunctionSignature* SignatureOf(
            UInt32 functionIndex) const noexcept
        {
            if (functionIndex >= module_.Functions.size()) { return nullptr; }
            const UInt32 typeIndex = module_.Functions[functionIndex].TypeIndex;
            return typeIndex < module_.Types.size() ? &module_.Types[typeIndex]
                                                    : nullptr;
        }

        /// <summary>读取全局变量当前值。</summary>
        /// <param name="index">全局索引。</param>
        /// <param name="value">输出值。</param>
        /// <returns>索引有效返回 true。</returns>
        [[nodiscard]] bool TryGetGlobal(UInt32 index, WasmValue& value) const noexcept
        {
            if (index >= module_.Globals.size()) { return false; }
            value = module_.Globals[index].Value;
            return true;
        }

        /// <summary>全局变量是否可变。</summary>
        /// <param name="index">全局索引。</param>
        /// <returns>可变返回 true；越界为 false。</returns>
        [[nodiscard]] bool IsGlobalMutable(UInt32 index) const noexcept
        {
            return index < module_.Globals.size() && module_.Globals[index].Mutable;
        }

        /// <summary>写入可变全局变量（类型必须完全一致）。</summary>
        /// <param name="index">全局索引。</param>
        /// <param name="value">新值。</param>
        /// <returns>可写且类型匹配返回 true；不可变 / 越界 / 类型不符返回 false。</returns>
        bool TrySetGlobal(UInt32 index, const WasmValue& value) noexcept
        {
            if (index >= module_.Globals.size()) { return false; }
            WasmGlobal& global = module_.Globals[index];
            if (!global.Mutable || global.Type != value.Type) { return false; }
            global.Value = value;
            return true;
        }

        /// <summary>读取函数表条目。</summary>
        /// <param name="index">表下标。</param>
        /// <param name="functionIndex">输出函数索引。</param>
        /// <returns>表项有效返回 true；空槽或越界为 false。</returns>
        [[nodiscard]] bool TryGetTableElement(UInt32 index,
                                              UInt32& functionIndex) const noexcept
        {
            if (index >= module_.Table.size() ||
                module_.Table[index] == WasmModuleImage::InvalidTableElement)
            {
                return false;
            }
            functionIndex = module_.Table[index];
            return true;
        }

        /// <summary>成功返回的 host Invoke 调用次数。</summary>
        /// <returns>计数（构造期 start 函数不计入）。</returns>
        [[nodiscard]] SizeType InvokeCount() const noexcept { return invokeCount_; }

        /// <summary>成功调用累计执行的指令步数。</summary>
        /// <returns>步数；嵌套调用一并计入。</returns>
        [[nodiscard]] SizeType TotalSteps() const noexcept { return totalSteps_; }

        /// <summary>观测到的操作数栈峰值深度。</summary>
        /// <returns>深度（含构造期 start 函数的执行）。</returns>
        [[nodiscard]] SizeType MaxStackDepth() const noexcept { return maxStackDepth_; }

        /// <summary>清零执行统计。</summary>
        void ResetStatistics() noexcept
        {
            invokeCount_ = 0;
            totalSteps_ = 0;
            maxStackDepth_ = 0;
        }

        /// <summary>按导出名调用函数导出。</summary>
        /// <param name="name">导出名。</param>
        /// <param name="arguments">实参。</param>
        /// <param name="error">失败原因。</param>
        /// <param name="options">执行上限。</param>
        /// <returns>返回值列表；失败时为空。</returns>
        [[nodiscard]] std::vector<WasmValue> Invoke(
            const String& name, const std::vector<WasmValue>& arguments, String& error,
            WasmRunOptions options = WasmRunOptions())
        {
            error = String();
            const WasmExport* item = FindExport(name);
            if (item == nullptr)
            {
                error = String("export not found: ");
                error.Append(name);
                return {};
            }
            if (item->Kind != 0)
            {
                error = String("export is not a function: ");
                error.Append(name);
                return {};
            }
            return Invoke(item->Index, arguments, error, options);
        }

        /// <summary>线性内存（写指令会修改它）。</summary>
        /// <returns>可写内存字节。</returns>
        [[nodiscard]] std::vector<UInt8>& Memory() noexcept { return module_.Memory; }
        /// <summary>只读模块镜像。</summary>
        /// <returns>模块引用。</returns>
        [[nodiscard]] const WasmModuleImage& Module() const noexcept { return module_; }
    };
}  // namespace ASL::Emulation::Wasm
