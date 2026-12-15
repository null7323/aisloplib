#pragma once

// ============================================================================
//  ASL/CodeDom/IrVerifier.h
//  三地址 IR 结构校验：操作数范围 / 重复定义 / 跳转目标 / 基本块统计
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  IrBuilder 保证自己生成的 IR 合法，但 IR 也可能来自反序列化、手写测试或
//  其他优化 pass。执行或继续优化前先跑一遍只读校验，能避免越界访问与
//  “读到未定义虚拟寄存器”这类隐蔽错误。
//
//  规则
//  --------------------------------------------------------------------------
//  * 操作码必须在 Nop..Halt 范围内；
//  * Constant / 二元运算 / Negate 必须定义唯一的 Destination，重复定义报错；
//  * 所有被读取的虚拟寄存器必须小于 valueCount（不要求先定义后使用）；
//  * Jump / Branch 的 Target 必须落在 [0, 指令数]；
//  * 指令数统计、基本块数：入口 0、跳转目标、终止指令的下一条都是块入口；
//  * 校验只读，不修改输入。
// ============================================================================

#include "IrBuilder.h"

#include <vector>

namespace ASL::CodeDom
{
    /// <summary>IR 校验结果。</summary>
    struct IrVerificationReport final
    {
        /// <summary>是否通过。</summary>
        bool Ok = true;
        /// <summary>第一个非法指令下标（通过时为 0）。</summary>
        SizeType InvalidIndex = 0;
        /// <summary>错误消息（通过时为空）。</summary>
        String Message;
    };

    /// <summary>IR 校验器与基本块统计。</summary>
    class IrVerifier final
    {
    private:
        /// <summary>是否为终止指令。</summary>
        [[nodiscard]] static bool IsTerminator(IrOpCode op) noexcept
        {
            return op == IrOpCode::Jump || op == IrOpCode::BranchIfTrue
                || op == IrOpCode::BranchIfFalse || op == IrOpCode::Return
                || op == IrOpCode::Halt;
        }

        /// <summary>指令是否定义虚拟寄存器。</summary>
        [[nodiscard]] static bool DefinesValue(IrOpCode op) noexcept
        {
            return op == IrOpCode::Constant || op == IrOpCode::Add
                || op == IrOpCode::Subtract || op == IrOpCode::Multiply
                || op == IrOpCode::Divide || op == IrOpCode::Negate;
        }

        /// <summary>写入错误并返回 false。</summary>
        [[nodiscard]] static bool Fail(IrVerificationReport& report, SizeType index,
                                       const char* message)
        {
            report.Ok = false;
            report.InvalidIndex = index;
            report.Message = String(message);
            return false;
        }

    public:
        /// <summary>构造 <c>IrVerifier</c>：按参数初始化实例。</summary>
        IrVerifier() = delete;

        /// <summary>校验指令序列。</summary>
        /// <param name="instructions">指令序列。</param>
        /// <param name="valueCount">虚拟寄存器总数。</param>
        /// <param name="report">输出报告。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Verify(const std::vector<IrInstruction>& instructions,
                                         SizeType valueCount, IrVerificationReport& report)
        {
            report = IrVerificationReport{};
            std::vector<bool> defined(valueCount, false);
            const SizeType count = instructions.size();
            const auto operandValid = [valueCount](UInt32 value) -> bool
            {
                return value < valueCount;
            };
            for (SizeType i = 0; i < count; ++i)
            {
                const IrInstruction& instruction = instructions[i];
                const UInt8 op = static_cast<UInt8>(instruction.Op);
                if (op > static_cast<UInt8>(IrOpCode::Halt))
                {
                    return Fail(report, i, "未知操作码");
                }
                if (DefinesValue(instruction.Op))
                {
                    if (!operandValid(instruction.Destination))
                    {
                        return Fail(report, i, "目标虚拟寄存器越界");
                    }
                    if (defined[instruction.Destination])
                    {
                        return Fail(report, i, "虚拟寄存器重复定义");
                    }
                    defined[instruction.Destination] = true;
                }
                switch (instruction.Op)
                {
                case IrOpCode::Add:
                case IrOpCode::Subtract:
                case IrOpCode::Multiply:
                case IrOpCode::Divide:
                    if (!operandValid(instruction.Left) || !operandValid(instruction.Right))
                    {
                        return Fail(report, i, "二元操作数越界");
                    }
                    break;
                case IrOpCode::Negate:
                case IrOpCode::Return:
                    if (!operandValid(instruction.Left))
                    {
                        return Fail(report, i, "操作数越界");
                    }
                    break;
                case IrOpCode::BranchIfTrue:
                case IrOpCode::BranchIfFalse:
                    if (!operandValid(instruction.Left))
                    {
                        return Fail(report, i, "操作数越界");
                    }
                    if (instruction.Target < 0
                        || static_cast<SizeType>(instruction.Target) > count)
                    {
                        return Fail(report, i, "跳转目标越界");
                    }
                    break;
                case IrOpCode::Jump:
                    if (instruction.Target < 0
                        || static_cast<SizeType>(instruction.Target) > count)
                    {
                        return Fail(report, i, "跳转目标越界");
                    }
                    break;
                default:
                    break;
                }
            }
            return true;
        }

        /// <summary>基本块数（入口：0、跳转目标、终止指令的下一条）。</summary>
        [[nodiscard]] static SizeType CountBasicBlocks(
            const std::vector<IrInstruction>& instructions) noexcept
        {
            const SizeType count = instructions.size();
            if (count == 0)
            {
                return 0;
            }
            std::vector<bool> leaders(count, false);
            leaders[0] = true;
            for (SizeType i = 0; i < count; ++i)
            {
                const IrInstruction& instruction = instructions[i];
                if (instruction.Op == IrOpCode::Jump
                    || instruction.Op == IrOpCode::BranchIfTrue
                    || instruction.Op == IrOpCode::BranchIfFalse)
                {
                    if (instruction.Target >= 0
                        && static_cast<SizeType>(instruction.Target) < count)
                    {
                        leaders[static_cast<SizeType>(instruction.Target)] = true;
                    }
                }
                if (IsTerminator(instruction.Op) && i + 1 < count)
                {
                    leaders[i + 1] = true;
                }
            }
            SizeType blocks = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (leaders[i]) { ++blocks; }
            }
            return blocks;
        }
    };
}  // namespace ASL::CodeDom
