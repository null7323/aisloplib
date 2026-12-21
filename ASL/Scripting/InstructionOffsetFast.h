// ============================================================================
//  ASL/Scripting/InstructionOffsetFast.h
//  指令起点偏移表：一次宽度遍历建表并支持 PC/下标双向定位
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  调试器、反汇编器与热点分析常需要在 PC 字节偏移与"第几条指令"之间
//  反复转换。每次从零遍历字节码是 O(n)；本文件按宽度表一次建立升序
//  起点数组，之后精确查找、最近前驱与顺序读取均为 O(1) 或 O(log n)，
//  不允许非法/截断字节码进入结果表。
// ============================================================================
#ifndef ASL_SCRIPTING_INSTRUCTIONOFFSETFAST_H
#define ASL_SCRIPTING_INSTRUCTIONOFFSETFAST_H

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>字节码指令起点偏移表构建与查询工具。</summary>
    class InstructionOffsetFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InstructionOffsetFast() = delete;

        /// <summary>按宽度表构建每条指令的起始偏移。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <param name="offsets">输出起点数组，最多写 capacity 项。</param>
        /// <param name="capacity">输出数组容量。</param>
        /// <returns>总指令数；字节码非法或截断返回 0。</returns>
        [[nodiscard]] static SizeType Build(const UInt8* code, SizeType length,
                                              const UInt8* widths,
                                              SizeType widthCount,
                                              UInt32* offsets,
                                              SizeType capacity) noexcept
        {
            if (length != 0 && (code == nullptr || widths == nullptr))
            {
                return 0;
            }
            SizeType count = 0;
            SizeType pc = 0;
            while (pc < length)
            {
                const UInt8 op = code[pc];
                if (static_cast<SizeType>(op) >= widthCount) { return 0; }
                const SizeType width = widths[op];
                if (width == 0 || width > 8 || width > length - pc) { return 0; }
                if (count < capacity) { offsets[count] = static_cast<UInt32>(pc); }
                ++count;
                pc += width;
            }
            return count;
        }

        /// <summary>查找指令起点正好等于 pc 的指令下标。</summary>
        /// <param name="offsets">升序起点数组。</param>
        /// <param name="count">指令条数。</param>
        /// <param name="pc">目标字节偏移。</param>
        /// <returns>找到返回下标；未找到返回 count。</returns>
        [[nodiscard]] static SizeType IndexOfPc(const UInt32* offsets,
                                                  SizeType count,
                                                  UInt32 pc) noexcept
        {
            if (offsets == nullptr || count == 0) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (offsets[mid] < pc) { low = mid + 1; }
                else { high = mid; }
            }
            return (low < count && offsets[low] == pc) ? low : count;
        }

        /// <summary>按下标读取指令起始偏移。</summary>
        /// <param name="offsets">起点数组。</param>
        /// <param name="count">指令条数。</param>
        /// <param name="index">指令下标。</param>
        /// <param name="pc">成功时写入起始偏移。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] static bool PcAt(const UInt32* offsets, SizeType count,
                                         SizeType index, UInt32& pc) noexcept
        {
            if (offsets == nullptr || index >= count) { return false; }
            pc = offsets[index];
            return true;
        }

        /// <summary>查找起点不超过 pc 的最后一条指令。</summary>
        /// <param name="offsets">升序起点数组。</param>
        /// <param name="count">指令条数。</param>
        /// <param name="pc">目标字节偏移。</param>
        /// <param name="pcOut">成功时写入该指令起点。</param>
        /// <param name="index">成功时写入该指令下标。</param>
        /// <returns>存在前驱指令返回 true。</returns>
        [[nodiscard]] static bool NearestBefore(const UInt32* offsets,
                                                  SizeType count, UInt32 pc,
                                                  UInt32& pcOut,
                                                  SizeType& index) noexcept
        {
            if (offsets == nullptr || count == 0 || pc < offsets[0])
            {
                return false;
            }
            SizeType low = 0;
            SizeType high = count;
            while (low + 1 < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (offsets[mid] <= pc) { low = mid; }
                else { high = mid; }
            }
            pcOut = offsets[low];
            index = low;
            return true;
        }
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_INSTRUCTIONOFFSETFAST_H
