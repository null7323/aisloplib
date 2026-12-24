// ASL/Scripting/OpcodeFoldLite.h
// 字节码指令打包与常量折叠工具
#ifndef ASL_SCRIPTING_OPCODEFOLDLITE_H
#define ASL_SCRIPTING_OPCODEFOLDLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Scripting
{
    /// <summary>字节码指令打包与常量折叠工具。</summary>
    class OpcodeFoldLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OpcodeFoldLite() = delete;
        /// <summary>把 8 位操作码与两个 12 位操作数打包为 32 位指令。</summary>
        /// <param name="op">操作码。</param>
        /// <param name="a">操作数 a。</param>
        /// <param name="b">操作数 b。</param>
        /// <returns>打包结果。</returns>
        [[nodiscard]] static UInt32 Pack(UInt32 op, UInt32 a, UInt32 b) noexcept
        {
            return ((op & 0xFFu) << 24) | ((a & 0xFFFu) << 12) | (b & 0xFFFu);
        }
        /// <summary>取操作码。</summary>
        /// <param name="instruction">指令字。</param>
        /// <returns>8 位操作码。</returns>
        [[nodiscard]] static UInt32 OpcodeOf(UInt32 instruction) noexcept
        {
            return (instruction >> 24) & 0xFFu;
        }
        /// <summary>取操作数 a 或 b。</summary>
        /// <param name="instruction">指令字。</param>
        /// <param name="second">true 取 b，false 取 a。</param>
        /// <returns>12 位操作数。</returns>
        [[nodiscard]] static UInt32 OperandOf(UInt32 instruction, bool second) noexcept
        {
            return second ? (instruction & 0xFFFu) : ((instruction >> 12) & 0xFFFu);
        }
        /// <summary>若为两常量加法指令（op=1）则折叠为常量装入（op=0）。</summary>
        /// <param name="instruction">输入指令。</param>
        /// <param name="folded">输出折叠结果。</param>
        /// <returns>可折叠返回 true。</returns>
        static bool FoldAdd(UInt32 instruction, UInt32& folded) noexcept
        {
            if (OpcodeOf(instruction) != 1u) { return false; }
            const UInt32 a = OperandOf(instruction, false);
            const UInt32 b = OperandOf(instruction, true);
            if (a + b > 0xFFFu) { return false; }
            folded = Pack(0u, a + b, 0u);
            return true;
        }
    };
}
#endif  // ASL_SCRIPTING_OPCODEFOLDLITE_H
