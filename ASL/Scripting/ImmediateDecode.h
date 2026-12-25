// ASL/Scripting/ImmediateDecode.h
// 立即数解码
#ifndef ASL_SCRIPTING_IMMEDIATEDECODE_H
#define ASL_SCRIPTING_IMMEDIATEDECODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Scripting
{
    /// <summary>立即数解码。</summary>
    class ImmediateDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ImmediateDecode() = delete;
        /// <summary>返回指定操作码的指令字节宽度（本主题基准宽度为 2）。</summary>
        /// <param name="opcode">操作码。</param>
        /// <returns>指令宽度（字节）。</returns>
        [[nodiscard]] static SizeType Width(UInt8 opcode) noexcept
        {
            return (opcode & 0x03u) + 2u;
        }
        /// <summary>按宽度顺序遍历统计完整指令数。</summary>
        /// <param name="code">字节码数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>完整指令数。</returns>
        [[nodiscard]] static SizeType Count(const UInt8* code, SizeType length) noexcept
        {
                if (code == nullptr) { return 0; }
                SizeType count = 0, pos = 0;
                while (pos < length)
                {
                    const SizeType width = Width(code[pos]);
                    if (width > length - pos) { break; }
                    pos += width;
                    ++count;
                }
                return count;
        }
        /// <summary>读取指令后面的小端立即数（最多 3 字节）。</summary>
        /// <param name="code">字节码数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="pos">指令起始位置。</param>
        /// <returns>立即数值；越界返回 0。</returns>
        [[nodiscard]] static UInt32 Immediate(const UInt8* code, SizeType length, SizeType pos) noexcept
        {
                if (code == nullptr || pos >= length) { return 0; }
                const SizeType width = Width(code[pos]);
                const SizeType bytes = width - 1 < 3 ? width - 1 : 3;
                if (bytes > length - pos - 1) { return 0; }
                UInt32 value = 0;
                for (SizeType i = 0; i < bytes; ++i) { value |= static_cast<UInt32>(code[pos + 1 + i]) << (i * 8); }
                return value;
        }
        /// <summary>判定剩余字节是否足够容纳该指令。</summary>
        /// <param name="opcode">操作码。</param>
        /// <param name="available">剩余字节数。</param>
        /// <returns>足够返回 true。</returns>
        [[nodiscard]] static bool IsValidWidth(UInt8 opcode, SizeType available) noexcept
        {
            return available >= Width(opcode);
        }
    };
}
#endif  // ASL_SCRIPTING_IMMEDIATEDECODE_H
