#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32CodeBuilder.h
//  RV32IM 程序化代码构建器（零分配、前向引用 O(1) 回填）
//
//  定位
//  --------------------------------------------------------------------------
//  `Rv32Assembler` 走的是"文本 -> 词法 -> 两遍扫描"的路线，适合人类书写，
//  但代码生成器并不需要这些：它已经知道要发哪条指令、参数是什么，只缺一个
//  稳定的发射接口和标签回填机制。本文件就是这一层：
//
//      * `EmitRaw` 发射任意 32 位指令字（与 `Rv32Encoder` 直接配合）；
//      * `EmitJal` / `EmitBranch`（含 6 个便捷分支）带标签参数，自动维护
//        分支偏移；
//      * `CreateLabel` / `Bind` 管理标签，**前向引用**（先引后绑）走固定
//        容量的 fixup 链，绑定时刻按链遍历回填，链本身是 O(1) 头插；
//      * 已经绑定过的标签再次被引用时**立即回填**，不消耗 fixup 槽位。
//
//  因此生成一段代码的复杂度是 O(指令数 + fixup 数)，没有文本解析、没有
//  两遍扫描、没有堆分配、没有异常。适合在编译器的代码生成阶段被高频调用。
//
//  与邻近模块的分工
//  --------------------------------------------------------------------------
//  * `Rv32Encoder` 提供"位域拼装原语"，本文件在其上补标签与偏移维护；
//  * `Rv32Assembler` 面向人类可读文本，本文件面向程序化发射；
//  * `Rv32PeepholeOptimizer` 在本文件产物上做优化，二者输出格式完全一致
//    （都是 32 位指令字数组），可以无缝串联。
//
//  错误模型
//  --------------------------------------------------------------------------
//  所有变更操作返回 bool；首次失败即进入**粘滞错误**状态（`Failed()` 为真），
//  之后的任何操作都是无操作的 no-op，不会覆盖最初的错误码。这样调用方可以
//  只在一处检查错误，而不必为每一步生成都写分支。
//
//  容量与范围
//  --------------------------------------------------------------------------
//  * 三个容量（指令 / 标签 / fixup）都是模板参数，对象自身按值持有全部存储，
//    可以安全地放在栈上、线程局部或跨线程传递；
//  * 标签 id 为 1 基，`InvalidLabel`（0）表示"未创建"；
//  * B 型偏移范围 [-4096, 4094]，J 型偏移范围 [-1048576, 1048574]，两者都
//    要求 2 字节对齐；本构建器以字为单位发射，偏移天然是 4 的倍数；
//  * 超范围在**绑定时刻**报 `OffsetOutOfRange`，而不是静默截断 —— 截断会
//    把控制流悄悄引向错误地址。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32Encoder.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>代码构建器错误码（数值稳定，与向量表共用）。</summary>
    enum class Rv32CodeBuilderError : UInt8
    {
        /// <summary>尚无错误。</summary>
        None = 0,
        /// <summary>指令条数超过模板参数指定的容量。</summary>
        InstructionOverflow = 1,
        /// <summary>已创建的标签数超过模板参数指定的容量。</summary>
        TooManyLabels = 2,
        /// <summary>未绑定标签的前向引用数超过 fixup 容量。</summary>
        TooManyFixups = 3,
        /// <summary>引用了从未创建的标签 id（大于已创建数量）。</summary>
        UnknownLabel = 4,
        /// <summary>同一个标签被绑定了两次。</summary>
        DuplicateBind = 5,
        /// <summary>绑定位置与引用位置的字节距离超出 B/J 型字段范围。</summary>
        OffsetOutOfRange = 6,
        /// <summary>`Finalize` 时仍被引用但从未绑定的标签。</summary>
        UnboundLabel = 7,
        /// <summary>标签 id 为 `InvalidLabel`（0）。</summary>
        InvalidLabel = 8
    };

    /// <summary>取代码构建器错误码的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="error">错误码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32CodeBuilderErrorName(Rv32CodeBuilderError error) noexcept
    {
        switch (error)
        {
        case Rv32CodeBuilderError::None: return "None";
        case Rv32CodeBuilderError::InstructionOverflow: return "InstructionOverflow";
        case Rv32CodeBuilderError::TooManyLabels: return "TooManyLabels";
        case Rv32CodeBuilderError::TooManyFixups: return "TooManyFixups";
        case Rv32CodeBuilderError::UnknownLabel: return "UnknownLabel";
        case Rv32CodeBuilderError::DuplicateBind: return "DuplicateBind";
        case Rv32CodeBuilderError::OffsetOutOfRange: return "OffsetOutOfRange";
        case Rv32CodeBuilderError::UnboundLabel: return "UnboundLabel";
        case Rv32CodeBuilderError::InvalidLabel: return "InvalidLabel";
        }
        return "Unknown";
    }

    namespace CodeBuilderDetail
    {
        /// <summary>fixup 链的空标记（与任何合数组下标都不冲突）。</summary>
        inline constexpr UInt32 NoFixup = 0xFFFFFFFFu;

        /// <summary>前向引用的类型：决定回填时使用的立即数布局。</summary>
        enum class FixupKind : UInt8
        {
            /// <summary>B 型分支，13 位立即数。</summary>
            Branch = 0,
            /// <summary>J 型跳转，21 位立即数。</summary>
            Jump = 1
        };

        /// <summary>一条待回填记录（按标签分组，头插成单链表）。</summary>
        struct Fixup final
        {
            /// <summary>被引用指令在字数组中的下标。</summary>
            SizeType WordIndex = 0;
            /// <summary>被引用的标签 id。</summary>
            UInt32 Label = 0;
            /// <summary>引用类型。</summary>
            FixupKind Kind = FixupKind::Branch;
            /// <summary>同标签下一条 fixup 的下标；`NoFixup` 表示链尾。</summary>
            UInt32 Next = NoFixup;
        };

        /// <summary>字节偏移是否落在 B 型字段可表示范围。</summary>
        [[nodiscard]] constexpr bool BranchOffsetFits(Int64 offset) noexcept
        {
            return offset >= -4096 && offset <= 4094;
        }

        /// <summary>字节偏移是否落在 J 型字段可表示范围。</summary>
        [[nodiscard]] constexpr bool JumpOffsetFits(Int64 offset) noexcept
        {
            return offset >= -1048576 && offset <= 1048574;
        }
    }  // namespace CodeBuilderDetail

    /// <summary>RV32IM 程序化代码构建器。</summary>
    /// <typeparam name="InstructionCapacity">可发射的指令条数上限。</typeparam>
    /// <typeparam name="LabelCapacity">可创建的标签数量上限（含已绑定）。</typeparam>
    /// <typeparam name="FixupCapacity">未绑定标签的引用数上限。</typeparam>
    template <SizeType InstructionCapacity, UInt32 LabelCapacity = 64, UInt32 FixupCapacity = 256>
    class Rv32CodeBuilder final
    {
        static_assert(InstructionCapacity > 0, "指令容量必须为正");
        static_assert(LabelCapacity > 0, "标签容量必须为正");
        static_assert(FixupCapacity > 0, "fixup 容量必须为正");

    public:
        /// <summary>标签句柄；1 基，0 为无效。</summary>
        using Label = UInt32;
        /// <summary>无效标签句柄。</summary>
        static constexpr Label InvalidLabel = 0;
        /// <summary>指令容量。</summary>
        static constexpr SizeType Capacity = InstructionCapacity;
        /// <summary>标签容量。</summary>
        static constexpr UInt32 MaxLabels = LabelCapacity;
        /// <summary>fixup 容量。</summary>
        static constexpr UInt32 MaxFixups = FixupCapacity;

        /// <summary>默认构造：空缓冲区、无错误。</summary>
        Rv32CodeBuilder() noexcept = default;

        /// <summary>是否已进入粘滞错误状态。</summary>
        [[nodiscard]] bool Failed() const noexcept { return error_ != Rv32CodeBuilderError::None; }

        /// <summary>当前错误码（首次失败的错误码）。</summary>
        [[nodiscard]] Rv32CodeBuilderError Error() const noexcept { return error_; }

        /// <summary>已发射的指令条数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>当前发射位置（指令下标），等价于 `Count()`。</summary>
        [[nodiscard]] SizeType Here() const noexcept { return count_; }

        /// <summary>已创建的标签数量。</summary>
        [[nodiscard]] UInt32 CreatedLabelCount() const noexcept { return labelCount_; }

        /// <summary>当前占用的 fixup 槽位数。</summary>
        [[nodiscard]] UInt32 FixupCount() const noexcept { return fixupCount_; }

        /// <summary>指令字数组（只读）。</summary>
        /// <returns>指向首个指令字的指针；`Count()` 为其有效长度。</returns>
        [[nodiscard]] const UInt32* Data() const noexcept { return words_; }

        /// <summary>发射任意 32 位指令字（不做合法性检查）。</summary>
        /// <param name="word">指令字。</param>
        /// <returns>成功为 true；容量不足或已失败为 false。</returns>
        bool Emit(UInt32 word) noexcept
        {
            if (Failed())
            {
                return false;
            }
            if (count_ >= InstructionCapacity)
            {
                error_ = Rv32CodeBuilderError::InstructionOverflow;
                return false;
            }
            words_[count_] = word;
            ++count_;
            return true;
        }

        /// <summary>创建一个新标签（未绑定）。</summary>
        /// <returns>标签句柄；失败时返回 `InvalidLabel`。</returns>
        Label CreateLabel() noexcept
        {
            if (Failed())
            {
                return InvalidLabel;
            }
            if (labelCount_ >= LabelCapacity)
            {
                error_ = Rv32CodeBuilderError::TooManyLabels;
                return InvalidLabel;
            }
            ++labelCount_;
            heads_[labelCount_ - 1] = CodeBuilderDetail::NoFixup;
            positions_[labelCount_ - 1] = 0;
            bound_[labelCount_ - 1] = false;
            used_[labelCount_ - 1] = false;
            return labelCount_;
        }

        /// <summary>把标签绑定到当前位置，并回填它名下所有前向引用。</summary>
        /// <param name="label">`CreateLabel` 返回的句柄。</param>
        /// <returns>成功为 true；重复/未知标签、越界或已失败为 false。</returns>
        bool Bind(Label label) noexcept
        {
            if (Failed())
            {
                return false;
            }
            if (label == InvalidLabel)
            {
                error_ = Rv32CodeBuilderError::InvalidLabel;
                return false;
            }
            if (label > labelCount_)
            {
                error_ = Rv32CodeBuilderError::UnknownLabel;
                return false;
            }
            const UInt32 slot = label - 1;
            if (bound_[slot])
            {
                error_ = Rv32CodeBuilderError::DuplicateBind;
                return false;
            }
            bound_[slot] = true;
            positions_[slot] = count_;

            UInt32 cursor = heads_[slot];
            while (cursor != CodeBuilderDetail::NoFixup)
            {
                const CodeBuilderDetail::Fixup& entry = fixups_[cursor];
                if (!Patch(entry.WordIndex, count_, entry.Kind))
                {
                    return false;
                }
                cursor = entry.Next;
            }
            heads_[slot] = CodeBuilderDetail::NoFixup;
            return true;
        }

        /// <summary>发射 JAL 并链接到标签。</summary>
        /// <param name="rd">链接寄存器（通常为 x1 或 x0）。</param>
        /// <param name="label">目标标签。</param>
        /// <returns>成功为 true。</returns>
        bool EmitJal(UInt32 rd, Label label) noexcept
        {
            if (Failed() || !ValidateLabel(label))
            {
                return false;
            }
            if (!Emit(Encoder::Jal(rd, 0)))
            {
                return false;
            }
            return Link(count_ - 1, label, CodeBuilderDetail::FixupKind::Jump);
        }

        /// <summary>发射 `jal x0, 标签`（无链接无条件跳转）。</summary>
        /// <param name="label">目标标签。</param>
        /// <returns>成功为 true。</returns>
        bool EmitJ(Label label) noexcept { return EmitJal(0, label); }

        /// <summary>发射任意 B 型分支并链接到标签。</summary>
        /// <param name="funct3">3 位分支功能码（0/1/4/5/6/7）。</param>
        /// <param name="rs1">第一源寄存器。</param>
        /// <param name="rs2">第二源寄存器。</param>
        /// <param name="label">目标标签。</param>
        /// <returns>成功为 true。</returns>
        bool EmitBranch(UInt32 funct3, UInt32 rs1, UInt32 rs2, Label label) noexcept
        {
            if (Failed() || !ValidateLabel(label))
            {
                return false;
            }
            if (!Emit(Encoder::B(0, rs2, rs1, funct3, 0x63u)))
            {
                return false;
            }
            return Link(count_ - 1, label, CodeBuilderDetail::FixupKind::Branch);
        }

        /// <summary>发射 `beq rs1, rs2, 标签`。</summary>
        bool EmitBeq(UInt32 rs1, UInt32 rs2, Label label) noexcept { return EmitBranch(0u, rs1, rs2, label); }
        /// <summary>发射 `bne rs1, rs2, 标签`。</summary>
        bool EmitBne(UInt32 rs1, UInt32 rs2, Label label) noexcept { return EmitBranch(1u, rs1, rs2, label); }
        /// <summary>发射 `blt rs1, rs2, 标签`。</summary>
        bool EmitBlt(UInt32 rs1, UInt32 rs2, Label label) noexcept { return EmitBranch(4u, rs1, rs2, label); }
        /// <summary>发射 `bge rs1, rs2, 标签`。</summary>
        bool EmitBge(UInt32 rs1, UInt32 rs2, Label label) noexcept { return EmitBranch(5u, rs1, rs2, label); }
        /// <summary>发射 `bltu rs1, rs2, 标签`。</summary>
        bool EmitBltu(UInt32 rs1, UInt32 rs2, Label label) noexcept { return EmitBranch(6u, rs1, rs2, label); }
        /// <summary>发射 `bgeu rs1, rs2, 标签`。</summary>
        bool EmitBgeu(UInt32 rs1, UInt32 rs2, Label label) noexcept { return EmitBranch(7u, rs1, rs2, label); }

        /// <summary>收尾检查：所有被引用过的标签都必须已经绑定。</summary>
        /// <returns>成功为 true；存在未绑定标签或已失败为 false。</returns>
        bool Finalize() noexcept
        {
            if (Failed())
            {
                return false;
            }
            for (UInt32 slot = 0; slot < labelCount_; ++slot)
            {
                if (used_[slot] && !bound_[slot])
                {
                    error_ = Rv32CodeBuilderError::UnboundLabel;
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>校验标签句柄是否已被创建（不改变绑定状态）。</summary>
        bool ValidateLabel(Label label) noexcept
        {
            if (label == InvalidLabel)
            {
                error_ = Rv32CodeBuilderError::InvalidLabel;
                return false;
            }
            if (label > labelCount_)
            {
                error_ = Rv32CodeBuilderError::UnknownLabel;
                return false;
            }
            return true;
        }

        /// <summary>登记一次引用：已绑定则立即回填，否则压入前向 fixup 链。</summary>
        bool Link(SizeType wordIndex, Label label, CodeBuilderDetail::FixupKind kind) noexcept
        {
            const UInt32 slot = label - 1;
            used_[slot] = true;
            if (bound_[slot])
            {
                return Patch(wordIndex, positions_[slot], kind);
            }
            if (fixupCount_ >= FixupCapacity)
            {
                error_ = Rv32CodeBuilderError::TooManyFixups;
                return false;
            }
            CodeBuilderDetail::Fixup& entry = fixups_[fixupCount_];
            entry.WordIndex = wordIndex;
            entry.Label = label;
            entry.Kind = kind;
            entry.Next = heads_[slot];
            heads_[slot] = fixupCount_;
            ++fixupCount_;
            return true;
        }

        /// <summary>把 `wordIndex` 处的 B/J 指令改写成指向 `targetIndex`。</summary>
        bool Patch(SizeType wordIndex, SizeType targetIndex, CodeBuilderDetail::FixupKind kind) noexcept
        {
            const Int64 offset = (static_cast<Int64>(targetIndex) - static_cast<Int64>(wordIndex)) * 4;
            const UInt32 word = words_[wordIndex];
            if (kind == CodeBuilderDetail::FixupKind::Branch)
            {
                if (!CodeBuilderDetail::BranchOffsetFits(offset))
                {
                    error_ = Rv32CodeBuilderError::OffsetOutOfRange;
                    return false;
                }
                const UInt32 rs2 = (word >> 20) & 0x1Fu;
                const UInt32 rs1 = (word >> 15) & 0x1Fu;
                const UInt32 funct3 = (word >> 12) & 0x7u;
                words_[wordIndex] = Encoder::B(static_cast<UInt32>(offset), rs2, rs1, funct3, 0x63u);
                return true;
            }
            if (!CodeBuilderDetail::JumpOffsetFits(offset))
            {
                error_ = Rv32CodeBuilderError::OffsetOutOfRange;
                return false;
            }
            const UInt32 rd = (word >> 7) & 0x1Fu;
            words_[wordIndex] = Encoder::J(static_cast<UInt32>(offset), rd, 0x6Fu);
            return true;
        }

        /// <summary>已发射的指令字。</summary>
        UInt32 words_[InstructionCapacity] = {};
        /// <summary>已发射条数。</summary>
        SizeType count_ = 0;
        /// <summary>已创建标签数（标签 id = 下标 + 1）。</summary>
        UInt32 labelCount_ = 0;
        /// <summary>已占用 fixup 数。</summary>
        UInt32 fixupCount_ = 0;
        /// <summary>当前错误码。</summary>
        Rv32CodeBuilderError error_ = Rv32CodeBuilderError::None;
        /// <summary>每个标签的前向引用链头。</summary>
        UInt32 heads_[LabelCapacity] = {};
        /// <summary>每个标签的绑定位置（字下标）。</summary>
        SizeType positions_[LabelCapacity] = {};
        /// <summary>每个标签是否已绑定。</summary>
        bool bound_[LabelCapacity] = {};
        /// <summary>每个标签是否被引用过。</summary>
        bool used_[LabelCapacity] = {};
        /// <summary>前向引用记录池。</summary>
        CodeBuilderDetail::Fixup fixups_[FixupCapacity] = {};
    };
}  // namespace ASL::Emulation::RiscV
