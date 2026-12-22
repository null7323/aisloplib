// ASL/Algorithms/SparseIndexOfFast.h
// 稀疏数组下标收集与压缩
#ifndef ASL_ALGORITHMS_SPARSEINDEXOFFAST_H
#define ASL_ALGORITHMS_SPARSEINDEXOFFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>稀疏数组的下标收集与就地压缩。</summary>
    /// <remarks>
    /// 稀疏数组（大部分为零）遍历时最贵的不是比较而是把零也读进缓存行；
    /// 这里把"收集非零下标"与"压缩掉零元素"分成两个入口，
    /// 前者输出下标数组供后续按需访问，后者只做一次顺序搬移，零额外空间。
    /// </remarks>
    class SparseIndexOfFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SparseIndexOfFast() = delete;
        /// <summary>收集所有非零元素的下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="indices">输出下标数组。</param>
        /// <param name="capacity">下标数组容量。</param>
        /// <returns>实际写入的下标个数。</returns>
        static SizeType CollectNonZero(const UInt64* values, SizeType count, SizeType* indices,
                                       SizeType capacity) noexcept
        {
            if (values == nullptr || indices == nullptr || capacity == 0) { return 0; }
            SizeType written = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] == 0) { continue; }
                if (written >= capacity) { break; }
                indices[written] = index;
                ++written;
            }
            return written;
        }
        /// <summary>就地压缩，把非零元素前移。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>压缩后的元素个数。</returns>
        static SizeType CompactNonZero(UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType written = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] == 0) { continue; }
                if (written != index) { values[written] = values[index]; }
                ++written;
            }
            return written;
        }
        /// <summary>把非零元素及其下标分别写出。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出值数组。</param>
        /// <param name="indices">输出下标数组。</param>
        /// <param name="capacity">两个输出数组的容量。</param>
        /// <returns>实际写入的个数。</returns>
        static SizeType ExtractSparse(const UInt64* values, SizeType count, UInt64* output,
                                      SizeType* indices, SizeType capacity) noexcept
        {
            if (values == nullptr || output == nullptr || indices == nullptr || capacity == 0)
            {
                return 0;
            }
            SizeType written = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] == 0) { continue; }
                if (written >= capacity) { break; }
                output[written] = values[index];
                indices[written] = index;
                ++written;
            }
            return written;
        }
        /// <summary>统计非零元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>非零元素个数。</returns>
        [[nodiscard]] static SizeType CountNonZero(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] != 0 ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_SPARSEINDEXOFFAST_H
