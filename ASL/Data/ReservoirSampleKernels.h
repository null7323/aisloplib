// ASL/Data/ReservoirSampleKernels.h
// 蓄水池抽样与确定性洗牌
#ifndef ASL_DATA_RESERVOIRSAMPLER_H
#define ASL_DATA_RESERVOIRSAMPLER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>蓄水池抽样与确定性洗牌工具。</summary>
    class ReservoirSampleKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReservoirSampleKernels() = delete;
        /// <summary>推进 xorshift32 随机状态。</summary>
        /// <param name="state">非零状态引用。</param>
        /// <returns>随机值。</returns>
        [[nodiscard]] static UInt32 NextRandom(UInt32& state) noexcept
        {
            UInt32 value = state == 0 ? 0x9E3779B9u : state;
            value ^= value << 13;
            value ^= value >> 17;
            value ^= value << 5;
            state = value;
            return value;
        }
        /// <summary>按确定性蓄水池算法抽取 k 个元素。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">抽样数量。</param>
        /// <param name="seed">随机种子。</param>
        /// <param name="output">输出缓冲区，容量至少 k。</param>
        /// <returns>实际抽样数量。</returns>
        static SizeType Sample(const Int32* data, SizeType count, SizeType k, UInt32 seed,
                               Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || count == 0 || k == 0) { return 0; }
            const SizeType target = k < count ? k : count;
            for (SizeType i = 0; i < target; ++i) { output[i] = data[i]; }
            UInt32 state = seed == 0 ? 1u : seed;
            for (SizeType i = target; i < count; ++i)
            {
                const SizeType slot = NextRandom(state) % (i + 1);
                if (slot < target) { output[slot] = data[i]; }
            }
            return target;
        }
        /// <summary>按确定性蓄水池算法抽取 k 个下标。</summary>
        /// <param name="count">总体个数。</param>
        /// <param name="k">抽样数量。</param>
        /// <param name="seed">随机种子。</param>
        /// <param name="indices">输出下标数组。</param>
        /// <returns>实际抽样数量。</returns>
        static SizeType SelectIndices(SizeType count, SizeType k, UInt32 seed, SizeType* indices) noexcept
        {
            if (indices == nullptr || count == 0 || k == 0) { return 0; }
            const SizeType target = k < count ? k : count;
            for (SizeType i = 0; i < target; ++i) { indices[i] = i; }
            UInt32 state = seed == 0 ? 1u : seed;
            for (SizeType i = target; i < count; ++i)
            {
                const SizeType slot = NextRandom(state) % (i + 1);
                if (slot < target) { indices[slot] = i; }
            }
            return target;
        }
        /// <summary>对数组做确定性 Fisher-Yates 洗牌。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="seed">随机种子。</param>
        /// <returns>处理元素个数。</returns>
        static SizeType Shuffle(Int32* data, SizeType count, UInt32 seed) noexcept
        {
            if (data == nullptr || count < 2) { return count; }
            UInt32 state = seed == 0 ? 1u : seed;
            for (SizeType i = count - 1; i > 0; --i)
            {
                const SizeType j = NextRandom(state) % (i + 1);
                const Int32 temporary = data[i];
                data[i] = data[j];
                data[j] = temporary;
            }
            return count;
        }
    };
}
#endif  // ASL_DATA_RESERVOIRSAMPLER_H
