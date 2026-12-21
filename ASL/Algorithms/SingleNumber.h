// ASL/Algorithms/SingleNumber.h
// 出现奇数次的唯一元素 XOR 查找
#ifndef ASL_ALGORITHMS_SINGLENUMBER_H
#define ASL_ALGORITHMS_SINGLENUMBER_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>唯一奇数次元素查找。</summary>
    class SingleNumber final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SingleNumber() = delete;
        /// <summary>在其余元素成对出现的数组里找唯一元素。</summary>
        /// <param name="data">元素数组。</param>
        /// <param name="count">元素个数（应为奇数）。</param>
        /// <param name="result">输出唯一元素。</param>
        /// <returns>参数合法且 count 为奇数返回 true。</returns>
        [[nodiscard]] static bool Find(const UInt32* data, SizeType count, UInt32& result) noexcept
        {
            result = 0;
            if (data == nullptr || count == 0 || (count & 1u) == 0) { return false; }
            UInt32 value = 0;
            for (SizeType i = 0; i < count; ++i) { value ^= data[i]; }
            result = value;
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_SINGLENUMBER_H
