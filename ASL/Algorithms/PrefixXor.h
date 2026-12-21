// ASL/Algorithms/PrefixXor.h
// 前缀异或
#ifndef ASL_ALGORITHMS_PREFIXXOR_H
#define ASL_ALGORITHMS_PREFIXXOR_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>前缀异或工具。</summary>
    class PrefixXor final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixXor() = delete;
        /// <summary>计算无符号 32 位数组的前缀异或序列。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲区，长度至少为 count。</param>
        /// <returns>输出元素个数。</returns>
        static SizeType Compute(const UInt32* data, SizeType count, UInt32* output)
        {
            UInt32 acc = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                acc ^= data[i];
                output[i] = acc;
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_PREFIXXOR_H
