#pragma once

// ============================================================================
//  ASL/Emulation/Cisc/MicrocodeRom.h
//  微码 ROM：CISC 指令到微操作序列的映射（教学模型）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  CISC 处理器把一条复杂指令拆成一串微操作（micro-ops）执行。理解 x86 的
//  fetch/decode/execute/writeback 流程、微码 ROM 的组织方式，是学习 CISC
//  微架构的关键。本文件提供一个可查询的微码 ROM 模型，指令到微操作的映射
//  可用 Python 独立表对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 微操作用 UInt8 编号：1=FETCH、2=DECODE、3=EXEC、4=WRITEBACK、
//    5=IMM_EXT、6=PUSH、7=POP、8=RET；
//  * 用静态表存每条 opcode 的微操作序列，最多 8 条；
//  * Lookup 返回序列指针与长度，未知指令返回空。
//
//  边界
//  --------------------------------------------------------------------------
//  只建模上表中的 8 个 opcode；其他指令返回长度 0。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Emulation::Cisc
{
    /// <summary>微操作类型。</summary>
    enum class MicroOp : UInt8
    {
        /// <summary>取指。</summary>
        Fetch = 1,
        /// <summary>译码。</summary>
        Decode = 2,
        /// <summary>执行。</summary>
        Execute = 3,
        /// <summary>写回。</summary>
        WriteBack = 4,
        /// <summary>立即数扩展。</summary>
        ImmediateExtend = 5,
        /// <summary>压栈。</summary>
        Push = 6,
        /// <summary>出栈。</summary>
        Pop = 7,
        /// <summary>返回。</summary>
        Return = 8
    };

    /// <summary>微码 ROM（只读）。</summary>
    class MicrocodeRom final
    {
    private:
        /// <summary>单条微码项。</summary>
        struct Entry
        {
            /// <summary>x86 opcode。</summary>
            UInt8 Opcode = 0;
            /// <summary>微操作序列。</summary>
            const MicroOp* Ops = nullptr;
            /// <summary>序列长度。</summary>
            SizeType Count = 0;
        };

        static constexpr MicroOp MovStoreOps[] = {
            MicroOp::Fetch, MicroOp::Decode, MicroOp::WriteBack};
        static constexpr MicroOp MovLoadOps[] = {
            MicroOp::Fetch, MicroOp::Decode, MicroOp::Execute, MicroOp::WriteBack};
        static constexpr MicroOp AluOps[] = {
            MicroOp::Fetch, MicroOp::Decode, MicroOp::Execute, MicroOp::WriteBack};
        static constexpr MicroOp AluImmOps[] = {
            MicroOp::Fetch, MicroOp::Decode, MicroOp::Execute,
            MicroOp::ImmediateExtend, MicroOp::WriteBack};
        static constexpr MicroOp PushOps[] = {
            MicroOp::Fetch, MicroOp::Decode, MicroOp::Push};
        static constexpr MicroOp PopOps[] = {
            MicroOp::Fetch, MicroOp::Decode, MicroOp::Pop};
        static constexpr MicroOp RetOps[] = {
            MicroOp::Fetch, MicroOp::Return};

        /// <summary>微码表。</summary>
        static constexpr Entry Table[] = {
            {0x89, MovStoreOps, 3},
            {0x8B, MovLoadOps, 4},
            {0x03, AluOps, 4},
            {0x2B, AluOps, 4},
            {0x83, AluImmOps, 5},
            {0x50, PushOps, 3},
            {0x58, PopOps, 3},
            {0xC3, RetOps, 2}
        };

    public:
        /// <summary>构造 <c>MicrocodeRom</c>：按参数初始化实例。</summary>
        MicrocodeRom() = delete;

        /// <summary>查询一条指令的微码。</summary>
        /// <param name="opcode">x86 opcode。</param>
        /// <param name="output">输出序列起始。</param>
        /// <returns>微操作数量；未知指令返回 0。</returns>
        [[nodiscard]] static SizeType Lookup(UInt8 opcode, const MicroOp*& output) noexcept
        {
            for (const Entry& entry : Table)
            {
                if (entry.Opcode == opcode)
                {
                    output = entry.Ops;
                    return entry.Count;
                }
            }
            output = nullptr;
            return 0;
        }

        /// <summary>微码项数量。</summary>
        [[nodiscard]] static constexpr SizeType EntryCount() noexcept
        {
            return sizeof(Table) / sizeof(Table[0]);
        }
    };
}  // namespace ASL::Emulation::Cisc
