// ASL/Algorithms/CombinationNext.h
// 等势组合位掩码递增
#ifndef ASL_ALGORITHMS_COMBINATIONNEXT_H
#define ASL_ALGORITHMS_COMBINATIONNEXT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>等势组合位掩码递增工具。</summary>
    class CombinationNext final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CombinationNext() = delete;
        /// <summary>用 Gosper 掩码求具有相同置位个数的下一个组合。</summary>
        /// <param name="mask">当前位掩码。</param>
        /// <param name="next">输出下一个组合掩码。</param>
        /// <returns>存在更高位的同势组合返回 true，否则返回 false。</returns>
        [[nodiscard]] static bool Next(UInt32 mask, UInt32& next)
        {
            if (mask == 0) { next = 0; return false; }
            const UInt32 lowest = mask & (~mask + 1u);
            const UInt32 ripple = mask + lowest;
            if (ripple == 0) { next = 0; return false; }
            next = ripple | (((mask ^ ripple) >> 2) / lowest);
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_COMBINATIONNEXT_H
