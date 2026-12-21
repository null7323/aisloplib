// ASL/Runtime/SequenceId.h
// 单调序列 ID
#ifndef ASL_RUNTIME_SEQUENCEID_H
#define ASL_RUNTIME_SEQUENCEID_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>单调序列 ID工具。</summary>
    class SequenceId final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SequenceId() = delete;
        /// <summary>从状态字分配下一个单调递增序号。</summary>
        /// <param name="state">当前序号引用，更新为分配后的值。</param>
        /// <param name="step">步长，为 0 时按 1 处理。</param>
        /// <returns>新分配的序号。</returns>
        [[nodiscard]] static UInt64 Next(UInt64& state, UInt64 step = 1)
        {
            const UInt64 delta = step == 0 ? 1u : step;
            state += delta;
            return state;
        }
    };
}
#endif  // ASL_RUNTIME_SEQUENCEID_H
