// ASL/Algorithms/StablePartitionLite.h
// 稳定划分
#ifndef ASL_ALGORITHMS_STABLEPARTITIONLITE_H
#define ASL_ALGORITHMS_STABLEPARTITIONLITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按阈值做稳定划分。</summary>
    /// <remarks>
    /// 就地划分会把相等/同侧元素的相对顺序打乱；这里改用两次描写的办法：
    /// 第一遍数出左侧个数，第二遍分别写入输出缓冲的两段。
    /// 代价是额外一块缓冲，换来相对顺序完全保持，适合后续还要按下标回填的场景。
    /// </remarks>
    class StablePartitionLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StablePartitionLite() = delete;
        /// <summary>把小于阈值的元素稳定地排到前面。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <param name="output">输出缓冲，长度不小于 count。</param>
        /// <returns>左侧（小于阈值）元素个数。</returns>
        static SizeType Partition(const Int32* values, SizeType count, Int32 threshold,
                                  Int32* output) noexcept
        {
            if (values == nullptr || output == nullptr) { return 0; }
            const SizeType leftCount = PartitionCount(values, count, threshold);
            SizeType left = 0;
            SizeType right = leftCount;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < threshold)
                {
                    output[left] = values[index];
                    ++left;
                }
                else
                {
                    output[right] = values[index];
                    ++right;
                }
            }
            return leftCount;
        }
        /// <summary>统计小于阈值的元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>左侧元素个数。</returns>
        [[nodiscard]] static SizeType PartitionCount(const Int32* values, SizeType count,
                                                     Int32 threshold) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] < threshold ? 1u : 0u;
            }
            return total;
        }
        /// <summary>按字节阈值做稳定划分。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">字节数。</param>
        /// <param name="threshold">阈值。</param>
        /// <param name="output">输出缓冲，长度不小于 count。</param>
        /// <returns>左侧（小于阈值）字节个数。</returns>
        static SizeType PartitionBytes(const Byte* values, SizeType count, Byte threshold,
                                       Byte* output) noexcept
        {
            if (values == nullptr || output == nullptr) { return 0; }
            SizeType leftCount = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                leftCount += values[index] < threshold ? 1u : 0u;
            }
            SizeType left = 0;
            SizeType right = leftCount;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < threshold)
                {
                    output[left] = values[index];
                    ++left;
                }
                else
                {
                    output[right] = values[index];
                    ++right;
                }
            }
            return leftCount;
        }
    };
}
#endif  // ASL_ALGORITHMS_STABLEPARTITIONLITE_H
