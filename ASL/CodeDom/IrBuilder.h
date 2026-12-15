#pragma once

// ============================================================================
//  ASL/CodeDom/IrBuilder.h
//  三地址中间表示构建器：虚拟寄存器 / 常量折叠 / 死代码删除 / 控制流
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  ExpressionCompiler 直接生成栈式指令，适合立即执行；但做优化与代码审查时，
//  线性三地址 IR 更直观：每个值一个虚拟寄存器，二元运算显式写出左右操作数，
//  跳转目标是稳定的指令下标。本文件提供最小可用的 IR 骨架：
//
//    * EmitConstant / EmitBinary / EmitNegate / EmitCopy 构建数据流；
//    * 常量运算在构建期折叠（除以零保留到运行期，不改变语义）；
//    * EmitJump / EmitBranchIfTrue / EmitBranchIfFalse + PatchJump 构建控制流；
//    * EliminateDeadCode 把无人使用且无副作用的定义改成 Nop（保持指令下标
//      稳定，跳转目标无需重映射）；
//    * Dump 输出逐条文本，便于测试与调试。
//
//  约定
//  --------------------------------------------------------------------------
//  * 虚拟寄存器编号从 0 开始，只增不减；
//  * Nop 是默认操作码，不参与执行，只占位；
//  * Return / Jump / Branch / Halt 视为有副作用，永远不被死代码删除；
//  * PatchJump 只接受跳转/分支指令，目标范围是 [0, 指令数]。
// ============================================================================

#include "../String.h"

#include <cstdio>
#include <vector>

namespace ASL::CodeDom
{
    /// <summary>IR 操作码。</summary>
    enum class IrOpCode : UInt8
    {
        /// <summary>占位，不执行。</summary>
        Nop = 0,
        /// <summary>vDst = 立即数。</summary>
        Constant = 1,
        /// <summary>vDst = vLeft + vRight。</summary>
        Add = 2,
        /// <summary>vDst = vLeft - vRight。</summary>
        Subtract = 3,
        /// <summary>vDst = vLeft × vRight。</summary>
        Multiply = 4,
        /// <summary>vDst = vLeft ÷ vRight。</summary>
        Divide = 5,
        /// <summary>vDst = -vLeft。</summary>
        Negate = 6,
        /// <summary>返回 vLeft。</summary>
        Return = 7,
        /// <summary>无条件跳转到 Target。</summary>
        Jump = 8,
        /// <summary>vLeft 为真时跳转，否则顺序执行。</summary>
        BranchIfTrue = 9,
        /// <summary>vLeft 为假时跳转，否则顺序执行。</summary>
        BranchIfFalse = 10,
        /// <summary>停机。</summary>
        Halt = 11
    };

    /// <summary>一条三地址指令。</summary>
    struct IrInstruction final
    {
        /// <summary>操作码。</summary>
        IrOpCode Op = IrOpCode::Nop;
        /// <summary>目标虚拟寄存器。</summary>
        UInt32 Destination = 0;
        /// <summary>左操作数。</summary>
        UInt32 Left = 0;
        /// <summary>右操作数。</summary>
        UInt32 Right = 0;
        /// <summary>立即数（Constant 使用）。</summary>
        Float64 Immediate = 0.0;
        /// <summary>跳转目标（-1 表示未回填）。</summary>
        Int32 Target = -1;
    };

    /// <summary>三地址 IR 构建器。</summary>
    class IrBuilder final
    {
    public:
        /// <summary>无效虚拟寄存器。</summary>
        static constexpr UInt32 InvalidValue = 0xFFFFFFFFu;

        /// <summary>发射常量定义。</summary>
        [[nodiscard]] UInt32 EmitConstant(Float64 value)
        {
            const UInt32 destination = NewValue(true, value);
            IrInstruction instruction;
            instruction.Op = IrOpCode::Constant;
            instruction.Destination = destination;
            instruction.Immediate = value;
            instructions_.push_back(instruction);
            return destination;
        }

        /// <summary>发射二元运算（常量操作数在构建期折叠）。</summary>
        [[nodiscard]] UInt32 EmitBinary(IrOpCode op, UInt32 left, UInt32 right)
        {
            if (!IsBinary(op) || !Valid(left) || !Valid(right))
            {
                return InvalidValue;
            }
            if (constant_[left] && constant_[right])
            {
                const Float64 a = constants_[left];
                const Float64 b = constants_[right];
                if (op == IrOpCode::Divide && b == 0.0)
                {
                    // 除以零保留到运行期，避免改变错误出现的位置。
                }
                else
                {
                    Float64 folded = 0.0;
                    switch (op)
                    {
                    case IrOpCode::Add: folded = a + b; break;
                    case IrOpCode::Subtract: folded = a - b; break;
                    case IrOpCode::Multiply: folded = a * b; break;
                    case IrOpCode::Divide: folded = a / b; break;
                    default: break;
                    }
                    return EmitConstant(folded);
                }
            }
            const UInt32 destination = NewValue(false, 0.0);
            IrInstruction instruction;
            instruction.Op = op;
            instruction.Destination = destination;
            instruction.Left = left;
            instruction.Right = right;
            instructions_.push_back(instruction);
            return destination;
        }

        /// <summary>发射取负（常量折叠）。</summary>
        [[nodiscard]] UInt32 EmitNegate(UInt32 value)
        {
            if (!Valid(value))
            {
                return InvalidValue;
            }
            if (constant_[value])
            {
                return EmitConstant(-constants_[value]);
            }
            const UInt32 destination = NewValue(false, 0.0);
            IrInstruction instruction;
            instruction.Op = IrOpCode::Negate;
            instruction.Destination = destination;
            instruction.Left = value;
            instructions_.push_back(instruction);
            return destination;
        }

        /// <summary>复制一个值（IR 中直接复用源寄存器）。</summary>
        [[nodiscard]] UInt32 EmitCopy(UInt32 value) noexcept
        {
            return Valid(value) ? value : InvalidValue;
        }

        /// <summary>发射返回。</summary>
        void EmitReturn(UInt32 value)
        {
            if (!Valid(value))
            {
                return;
            }
            IrInstruction instruction;
            instruction.Op = IrOpCode::Return;
            instruction.Left = value;
            instructions_.push_back(instruction);
        }

        /// <summary>发射停机。</summary>
        void EmitHalt()
        {
            IrInstruction instruction;
            instruction.Op = IrOpCode::Halt;
            instructions_.push_back(instruction);
        }

        /// <summary>发射无条件跳转（目标待回填）。</summary>
        [[nodiscard]] SizeType EmitJump()
        {
            IrInstruction instruction;
            instruction.Op = IrOpCode::Jump;
            instructions_.push_back(instruction);
            return instructions_.size() - 1;
        }

        /// <summary>发射“为真跳转”（目标待回填）。</summary>
        [[nodiscard]] SizeType EmitBranchIfTrue(UInt32 condition)
        {
            return EmitBranch(IrOpCode::BranchIfTrue, condition);
        }

        /// <summary>发射“为假跳转”（目标待回填）。</summary>
        [[nodiscard]] SizeType EmitBranchIfFalse(UInt32 condition)
        {
            return EmitBranch(IrOpCode::BranchIfFalse, condition);
        }

        /// <summary>回填跳转目标。</summary>
        /// <returns>下标或目标非法返回 false。</returns>
        [[nodiscard]] bool PatchJump(SizeType index, SizeType target) noexcept
        {
            if (index >= instructions_.size() || target > instructions_.size())
            {
                return false;
            }
            IrInstruction& instruction = instructions_[index];
            if (instruction.Op != IrOpCode::Jump && instruction.Op != IrOpCode::BranchIfTrue
                && instruction.Op != IrOpCode::BranchIfFalse)
            {
                return false;
            }
            instruction.Target = static_cast<Int32>(target);
            return true;
        }

        /// <summary>指令数。</summary>
        [[nodiscard]] SizeType EmitCount() const noexcept { return instructions_.size(); }

        /// <summary>虚拟寄存器总数。</summary>
        [[nodiscard]] SizeType ValueCount() const noexcept { return nextValue_; }

        /// <summary>查询某个虚拟寄存器是否为编译期常量。</summary>
        [[nodiscard]] bool TryGetConstant(UInt32 value, Float64& result) const noexcept
        {
            if (!Valid(value) || !constant_[value])
            {
                return false;
            }
            result = constants_[value];
            return true;
        }

        /// <summary>只读指令序列。</summary>
        [[nodiscard]] const std::vector<IrInstruction>& Instructions() const noexcept
        {
            return instructions_;
        }

        /// <summary>删除无人使用且无副作用的定义（改为 Nop）。</summary>
        /// <returns>删除的指令数。</returns>
        [[nodiscard]] SizeType EliminateDeadCode()
        {
            std::vector<UInt32> uses(nextValue_, 0);
            const auto addUse = [&uses](UInt32 value)
            {
                if (value < uses.size()) { ++uses[value]; }
            };
            for (const IrInstruction& instruction : instructions_)
            {
                switch (instruction.Op)
                {
                case IrOpCode::Add:
                case IrOpCode::Subtract:
                case IrOpCode::Multiply:
                case IrOpCode::Divide:
                    addUse(instruction.Left);
                    addUse(instruction.Right);
                    break;
                case IrOpCode::Negate:
                case IrOpCode::Return:
                case IrOpCode::BranchIfTrue:
                case IrOpCode::BranchIfFalse:
                    addUse(instruction.Left);
                    break;
                default:
                    break;
                }
            }

            SizeType removed = 0;
            for (SizeType i = instructions_.size(); i-- > 0; )
            {
                IrInstruction& instruction = instructions_[i];
                const bool pure = instruction.Op == IrOpCode::Constant
                    || instruction.Op == IrOpCode::Add || instruction.Op == IrOpCode::Subtract
                    || instruction.Op == IrOpCode::Multiply || instruction.Op == IrOpCode::Divide
                    || instruction.Op == IrOpCode::Negate;
                if (!pure || uses[instruction.Destination] != 0)
                {
                    continue;
                }
                switch (instruction.Op)
                {
                case IrOpCode::Add:
                case IrOpCode::Subtract:
                case IrOpCode::Multiply:
                case IrOpCode::Divide:
                    if (uses[instruction.Right] > 0) { --uses[instruction.Right]; }
                    [[fallthrough]];
                case IrOpCode::Negate:
                    if (uses[instruction.Left] > 0) { --uses[instruction.Left]; }
                    break;
                default:
                    break;
                }
                instruction.Op = IrOpCode::Nop;
                ++removed;
            }
            return removed;
        }

        /// <summary>文本化 IR（每条指令一行）。</summary>
        [[nodiscard]] String Dump() const
        {
            StringBuilder builder;
            char buffer[96];
            for (const IrInstruction& instruction : instructions_)
            {
                switch (instruction.Op)
                {
                case IrOpCode::Constant:
                    std::snprintf(buffer, sizeof(buffer), "v%u = const %g\n",
                                  instruction.Destination, instruction.Immediate);
                    break;
                case IrOpCode::Add:
                case IrOpCode::Subtract:
                case IrOpCode::Multiply:
                case IrOpCode::Divide:
                {
                    const char* name = "add";
                    if (instruction.Op == IrOpCode::Subtract) { name = "sub"; }
                    else if (instruction.Op == IrOpCode::Multiply) { name = "mul"; }
                    else if (instruction.Op == IrOpCode::Divide) { name = "div"; }
                    std::snprintf(buffer, sizeof(buffer), "v%u = %s v%u, v%u\n",
                                  instruction.Destination, name, instruction.Left,
                                  instruction.Right);
                    break;
                }
                case IrOpCode::Negate:
                    std::snprintf(buffer, sizeof(buffer), "v%u = neg v%u\n",
                                  instruction.Destination, instruction.Left);
                    break;
                case IrOpCode::Return:
                    std::snprintf(buffer, sizeof(buffer), "ret v%u\n", instruction.Left);
                    break;
                case IrOpCode::Jump:
                    std::snprintf(buffer, sizeof(buffer), "jmp %d\n", instruction.Target);
                    break;
                case IrOpCode::BranchIfTrue:
                    std::snprintf(buffer, sizeof(buffer), "btrue v%u, %d\n",
                                  instruction.Left, instruction.Target);
                    break;
                case IrOpCode::BranchIfFalse:
                    std::snprintf(buffer, sizeof(buffer), "bfalse v%u, %d\n",
                                  instruction.Left, instruction.Target);
                    break;
                case IrOpCode::Halt:
                    std::snprintf(buffer, sizeof(buffer), "halt\n");
                    break;
                default:
                    std::snprintf(buffer, sizeof(buffer), "nop\n");
                    break;
                }
                builder.Append(buffer);
            }
            return builder.ToString();
        }

    private:
        /// <summary>是否二元算术操作码。</summary>
        [[nodiscard]] static bool IsBinary(IrOpCode op) noexcept
        {
            return op == IrOpCode::Add || op == IrOpCode::Subtract
                || op == IrOpCode::Multiply || op == IrOpCode::Divide;
        }

        /// <summary>虚拟寄存器是否已定义。</summary>
        [[nodiscard]] bool Valid(UInt32 value) const noexcept { return value < nextValue_; }

        /// <summary>分配新虚拟寄存器。</summary>
        [[nodiscard]] UInt32 NewValue(bool constant, Float64 value)
        {
            constant_.push_back(constant);
            constants_.push_back(value);
            return nextValue_++;
        }

        /// <summary>发射条件跳转。</summary>
        [[nodiscard]] SizeType EmitBranch(IrOpCode op, UInt32 condition)
        {
            if (!Valid(condition))
            {
                return static_cast<SizeType>(-1);
            }
            IrInstruction instruction;
            instruction.Op = op;
            instruction.Left = condition;
            instructions_.push_back(instruction);
            return instructions_.size() - 1;
        }

        std::vector<IrInstruction> instructions_;
        std::vector<bool> constant_;
        std::vector<Float64> constants_;
        UInt32 nextValue_ = 0;
    };
}  // namespace ASL::CodeDom
