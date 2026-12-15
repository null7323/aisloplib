#pragma once

// ============================================================================
//  ASL/Emulation/Cisc/Scoreboard.h
//  记分板：乱序执行中的结构冒险/数据冒险检测（RAW/WAW/WAR）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Hardware/PipelineSimulator.h 模拟的是顺序流水线 + 固定延迟；但真正的
//  乱序执行用记分板跟踪寄存器的写pending状态，检测 WAW（写写冲突）与
//  RAW（读等待）。这是 Tomasulo 算法的前置概念。本文件提供确定性的记分板
//  模型，可用 Python 独立状态机对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 每寄存器有 busy 标志（是否有未完成写）；
//  * Issue(dest, src1, src2)：统计 src 的 busy（RAW）与 dest 的 busy（WAW），
//    返回停顿数，并把 dest 置 busy；
//  * Complete(reg)：清除 busy；IsBusy(reg) 查询。
//
//  边界
//  --------------------------------------------------------------------------
//  寄存器数构造时固定；源/目的下标 -1 表示不用；越界返回保守值。
// ============================================================================

#include "../../Core/Types.h"

#include <vector>

namespace ASL::Emulation::Cisc
{
    /// <summary>乱序执行记分板。</summary>
    class Scoreboard final
    {
    private:
        /// <summary>寄存器 busy 标志。</summary>
        std::vector<bool> busy_;

    public:
        /// <summary>构造记分板。</summary>
        /// <param name="registerCount">寄存器数。</param>
        explicit Scoreboard(SizeType registerCount)
            : busy_(registerCount < 1 ? 1 : registerCount, false)
        {
        }

        /// <summary>发射一条指令，返回冒险停顿数。</summary>
        /// <param name="dest">目的寄存器（-1 表示无）。</param>
        /// <param name="source1">源寄存器 1（-1 表示无）。</param>
        /// <param name="source2">源寄存器 2（-1 表示无）。</param>
        /// <returns>停顿周期数。</returns>
        Int32 Issue(Int32 dest, Int32 source1, Int32 source2)
        {
            Int32 stalls = 0;
            const SizeType count = static_cast<SizeType>(busy_.size());
            if (source1 >= 0 && static_cast<SizeType>(source1) < count && busy_[static_cast<SizeType>(source1)])
            {
                ++stalls;   // RAW
            }
            if (source2 >= 0 && static_cast<SizeType>(source2) < count && busy_[static_cast<SizeType>(source2)])
            {
                ++stalls;
            }
            if (dest >= 0 && static_cast<SizeType>(dest) < count)
            {
                if (busy_[static_cast<SizeType>(dest)])
                {
                    ++stalls;   // WAW
                }
                busy_[static_cast<SizeType>(dest)] = true;
            }
            return stalls;
        }

        /// <summary>完成一个寄存器写。</summary>
        /// <param name="reg">寄存器下标。</param>
        void Complete(Int32 reg)
        {
            if (reg >= 0 && static_cast<SizeType>(reg) < busy_.size())
            {
                busy_[static_cast<SizeType>(reg)] = false;
            }
        }

        /// <summary>查询寄存器 busy。</summary>
        /// <param name="reg">寄存器下标。</param>
        /// <returns>busy 返回 true。</returns>
        [[nodiscard]] bool IsBusy(Int32 reg) const
        {
            if (reg < 0 || static_cast<SizeType>(reg) >= busy_.size())
            {
                return false;
            }
            return busy_[static_cast<SizeType>(reg)];
        }

        /// <summary>清空记分板。</summary>
        void Clear()
        {
            for (SizeType i = 0; i < busy_.size(); ++i)
            {
                busy_[i] = false;
            }
        }
    };
}  // namespace ASL::Emulation::Cisc
