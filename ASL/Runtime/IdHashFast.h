// ASL/Runtime/IdHashFast.h
// 整数 ID 混合与桶映射
#ifndef ASL_RUNTIME_IDHASHFAST_H
#define ASL_RUNTIME_IDHASHFAST_H
#include "../Core/Types.h"
namespace ASL::Runtime
{
    /// <summary>顺序 ID 的打散与桶分配。</summary>
    /// <remarks>
    /// 自增 ID 的低位规律性强，直接取模会严重偏斜；
    /// 先做一次乘法混合再取模，可让连续 ID 均匀落到各个桶。
    /// </remarks>
    class IdHashFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IdHashFast() = delete;
        /// <summary>混合单个 ID。</summary>
        /// <param name="id">输入 ID。</param>
        /// <returns>混合后的值。</returns>
        [[nodiscard]] static UInt64 Hash(UInt64 id) noexcept
        {
            UInt64 value = id * 0x9E3779B97F4A7C15ull;
            value ^= value >> 29;
            value *= 0xBF58476D1CE4E5B9ull;
            value ^= value >> 32;
            return value;
        }
        /// <summary>映射到桶下标。</summary>
        /// <param name="id">输入 ID。</param>
        /// <param name="bucketCount">桶数。</param>
        /// <returns>桶下标；桶数为 0 返回 0。</returns>
        [[nodiscard]] static SizeType Bucket(UInt64 id, SizeType bucketCount) noexcept
        {
            if (bucketCount == 0) { return 0; }
            if ((bucketCount & (bucketCount - 1)) == 0)
            {
                return static_cast<SizeType>(Hash(id) & static_cast<UInt64>(bucketCount - 1));
            }
            return static_cast<SizeType>(Hash(id) % static_cast<UInt64>(bucketCount));
        }
        /// <summary>生成连续的伪随机序列（同一种子可复现）。</summary>
        /// <param name="seed">种子。</param>
        /// <param name="count">个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>写入个数。</returns>
        static SizeType Sequence(UInt64 seed, SizeType count, UInt64* output) noexcept
        {
            if (output == nullptr) { return 0; }
            UInt64 state = seed;
            for (SizeType i = 0; i < count; ++i)
            {
                state += 0x9E3779B97F4A7C15ull;
                output[i] = Hash(state);
            }
            return count;
        }
        /// <summary>把 64 位 ID 折成 32 位（保持低位分布）。</summary>
        /// <param name="id">输入 ID。</param>
        /// <returns>32 位值。</returns>
        [[nodiscard]] static UInt32 Fold(UInt64 id) noexcept
        {
            const UInt64 mixed = Hash(id);
            return static_cast<UInt32>(mixed ^ (mixed >> 32));
        }
    };
}
#endif  // ASL_RUNTIME_IDHASHFAST_H
