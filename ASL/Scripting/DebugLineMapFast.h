// ============================================================================
//  ASL/Scripting/DebugLineMapFast.h
//  调试行号映射表：按程序计数器二分查找源码行/列与行段范围
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  断点命中与异常堆栈需要把字节码 PC 映射回源码行号。行映射表按 PC
//  升序保存，线性查找在长脚本上代价高；本文件对外部条目数组执行二分
//  查找得到最近的前驱行记录，并支持查询同一源码行对应的 PC 区间。
// ============================================================================
#ifndef ASL_SCRIPTING_DEBUGLINEMAPFAST_H
#define ASL_SCRIPTING_DEBUGLINEMAPFAST_H

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>一条 PC 到源码位置的映射记录。</summary>
    struct DebugLineEntry
    {
        /// <summary>字节码程序计数器。</summary>
        UInt32 Pc = 0;
        /// <summary>1 基源码行号。</summary>
        UInt32 Line = 0;
        /// <summary>0 基列号。</summary>
        UInt16 Column = 0;
    };

    /// <summary>PC/源码行映射表的二分查询工具。</summary>
    class DebugLineMapFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DebugLineMapFast() = delete;

        /// <summary>判断行映射表是否按 PC 升序。</summary>
        /// <param name="entries">映射数组。</param>
        /// <param name="count">条目数。</param>
        /// <returns>升序或空表返回 true。</returns>
        [[nodiscard]] static bool IsSorted(const DebugLineEntry* entries,
                                             SizeType count) noexcept
        {
            if (entries == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (entries[i].Pc < entries[i - 1].Pc) { return false; }
            }
            return true;
        }

        /// <summary>查找不超过 pc 的最后一条映射记录。</summary>
        /// <param name="entries">升序映射数组。</param>
        /// <param name="count">条目数。</param>
        /// <param name="pc">字节码程序计数器。</param>
        /// <param name="entry">成功时写入匹配记录。</param>
        /// <returns>存在前驱记录返回 true；空表或 pc 小于首条返回 false。</returns>
        [[nodiscard]] static bool Lookup(const DebugLineEntry* entries,
                                           SizeType count, UInt32 pc,
                                           DebugLineEntry& entry) noexcept
        {
            if (entries == nullptr || count == 0 || pc < entries[0].Pc)
            {
                return false;
            }
            SizeType low = 0;
            SizeType high = count;
            while (low + 1 < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (entries[mid].Pc <= pc) { low = mid; }
                else { high = mid; }
            }
            entry = entries[low];
            return true;
        }

        /// <summary>查询 pc 对应的源码行列。</summary>
        /// <param name="entries">升序映射数组。</param>
        /// <param name="count">条目数。</param>
        /// <param name="pc">字节码程序计数器。</param>
        /// <param name="line">成功时写入 1 基行号。</param>
        /// <param name="column">成功时写入 0 基列号。</param>
        /// <returns>存在前驱记录返回 true。</returns>
        [[nodiscard]] static bool LineForPc(const DebugLineEntry* entries,
                                              SizeType count, UInt32 pc,
                                              UInt32& line,
                                              UInt16& column) noexcept
        {
            DebugLineEntry entry;
            if (!Lookup(entries, count, pc, entry)) { return false; }
            line = entry.Line;
            column = entry.Column;
            return true;
        }

        /// <summary>计算指定源码行在映射表中覆盖的 PC 区间。</summary>
        /// <param name="entries">升序映射数组。</param>
        /// <param name="count">条目数。</param>
        /// <param name="line">目标 1 基行号。</param>
        /// <param name="beginPc">成功时写入最小 PC。</param>
        /// <param name="endPc">成功时写入下一条映射 PC 或最后一条 PC+1。</param>
        /// <returns>该行存在映射记录返回 true。</returns>
        [[nodiscard]] static bool SpanForLine(const DebugLineEntry* entries,
                                                SizeType count, UInt32 line,
                                                UInt32& beginPc,
                                                UInt32& endPc) noexcept
        {
            if (entries == nullptr || count == 0) { return false; }
            SizeType first = count;
            for (SizeType i = 0; i < count; ++i)
            {
                if (entries[i].Line == line)
                {
                    first = i;
                    break;
                }
            }
            if (first == count) { return false; }
            beginPc = entries[first].Pc;
            SizeType last = first;
            while (last + 1 < count && entries[last + 1].Line == line) { ++last; }
            if (last + 1 < count) { endPc = entries[last + 1].Pc; }
            else { endPc = entries[last].Pc + 1u; }
            return true;
        }
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_DEBUGLINEMAPFAST_H
