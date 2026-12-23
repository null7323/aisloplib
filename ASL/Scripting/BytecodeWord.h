// ASL/Scripting/BytecodeWord.h
// 字节码指令字编解码
#ifndef ASL_SCRIPTING_BYTECODEWORD_H
#define ASL_SCRIPTING_BYTECODEWORD_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Scripting
{
    /// <summary>字节码指令字编解码工具。</summary>
    class BytecodeWord final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BytecodeWord() = delete;
        /// <summary>判断操作数是否在 24 位范围内。</summary>
        /// <param name="operand">操作数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidOperand(UInt32 operand) noexcept
        {
            return operand <= 0x00FFFFFFu;
        }
        /// <summary>把操作码与操作数打包为 32 位指令字。</summary>
        /// <param name="opcode">8 位操作码。</param>
        /// <param name="operand">24 位操作数。</param>
        /// <param name="word">输出指令字。</param>
        /// <returns>操作数合法返回 true。</returns>
        [[nodiscard]] static bool Encode(UInt8 opcode, UInt32 operand, UInt32& word) noexcept
        {
            word = 0;
            if (!IsValidOperand(operand)) { return false; }
            word = static_cast<UInt32>(opcode) | (operand << 8);
            return true;
        }
        /// <summary>提取指令字中的操作码。</summary>
        /// <param name="word">指令字。</param>
        /// <returns>操作码。</returns>
        [[nodiscard]] static UInt8 Opcode(UInt32 word) noexcept
        {
            return static_cast<UInt8>(word & 0xFFu);
        }
        /// <summary>提取指令字中的操作数。</summary>
        /// <param name="word">指令字。</param>
        /// <returns>24 位操作数。</returns>
        [[nodiscard]] static UInt32 Operand(UInt32 word) noexcept
        {
            return (word >> 8) & 0x00FFFFFFu;
        }
        /// <summary>替换指令字中的操作数，保留操作码。</summary>
        /// <param name="word">原指令字。</param>
        /// <param name="operand">新操作数。</param>
        /// <param name="output">输出指令字。</param>
        /// <returns>操作数合法返回 true。</returns>
        [[nodiscard]] static bool SetOperand(UInt32 word, UInt32 operand, UInt32& output) noexcept
        {
            output = 0;
            if (!IsValidOperand(operand)) { return false; }
            output = static_cast<UInt32>(Opcode(word)) | (operand << 8);
            return true;
        }
    };
}
#endif  // ASL_SCRIPTING_BYTECODEWORD_H
