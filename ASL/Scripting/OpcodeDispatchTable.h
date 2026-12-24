// ASL/Scripting/OpcodeDispatchTable.h
// 定容操作码分派表工具
#ifndef ASL_SCRIPTING_OPCODEDISPATCHTABLE_H
#define ASL_SCRIPTING_OPCODEDISPATCHTABLE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Scripting
{
    /// <summary>定容操作码分派表工具内核。</summary>
    class OpcodeDispatchTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OpcodeDispatchTable() = delete;
        /// <summary>注册操作码对应目标地址。</summary>
        /// <param name="table">分派表。</param>
        /// <param name="size">表大小。</param>
        /// <param name="opcode">操作码。</param>
        /// <param name="target">目标地址。</param>
        /// <returns>下标合法返回 true。</returns>
        static bool Register(UInt32* table, SizeType size, UInt32 opcode, UInt32 target)
        {
            if (opcode >= size) { return false; }
            table[opcode] = target;
            return true;
        }
        /// <summary>查找操作码目标地址。</summary>
        /// <param name="table">分派表。</param>
        /// <param name="size">表大小。</param>
        /// <param name="opcode">操作码。</param>
        /// <param name="target">输出目标地址。</param>
        /// <returns>存在且已注册返回 true。</returns>
        [[nodiscard]] static bool Dispatch(const UInt32* table, SizeType size, UInt32 opcode, UInt32& target) noexcept
        {
            if (opcode >= size || table[opcode] == 0xFFFFFFFFu) { return false; }
            target = table[opcode];
            return true;
        }
        /// <summary>注销操作码。</summary>
        /// <param name="table">分派表。</param>
        /// <param name="size">表大小。</param>
        /// <param name="opcode">操作码。</param>
        /// <returns>下标合法返回 true。</returns>
        static bool Unregister(UInt32* table, SizeType size, UInt32 opcode) noexcept
        {
            if (opcode >= size) { return false; }
            table[opcode] = 0xFFFFFFFFu;
            return true;
        }
    };
}
#endif  // ASL_SCRIPTING_OPCODEDISPATCHTABLE_H
