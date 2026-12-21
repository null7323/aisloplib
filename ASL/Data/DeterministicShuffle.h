// ASL/Data/DeterministicShuffle.h
// 确定性 Fisher-Yates 洗牌
#ifndef ASL_DATA_DETERMINISTICSHUFFLE_H
#define ASL_DATA_DETERMINISTICSHUFFLE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>确定性 Fisher-Yates 洗牌工具。</summary>
    class DeterministicShuffle final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DeterministicShuffle() = delete;
        /// <summary>使用 xorshift32 对数组做可复现的原地洗牌。</summary>
        /// <param name="data">待洗牌数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="seed">随机种子，0 使用默认非零种子。</param>
        /// <returns>元素个数。</returns>
        static SizeType Apply(Int32* data, SizeType count, UInt32 seed)
        {
            if (count < 2) { return count; }
            UInt32 state = seed == 0 ? 0x9E3779B9u : seed;
            for (SizeType i = count - 1; i > 0; --i)
            {
                state ^= state << 13;
                state ^= state >> 17;
                state ^= state << 5;
                const SizeType j = static_cast<SizeType>(state) % (i + 1);
                const Int32 tmp = data[i];
                data[i] = data[j];
                data[j] = tmp;
            }
            return count;
        }
    };
}
#endif  // ASL_DATA_DETERMINISTICSHUFFLE_H
