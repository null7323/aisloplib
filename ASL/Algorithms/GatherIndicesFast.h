// ASL/Algorithms/GatherIndicesFast.h
// 按索引表收集元素
#ifndef ASL_ALGORITHMS_GATHERINDICESFAST_H
#define ASL_ALGORITHMS_GATHERINDICESFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按索引表把源数组的元素收集到目标数组。</summary>
    /// <remarks>
    /// 越界索引被跳过而不是钳位，返回值告诉调用方实际写入多少个元素，
    /// 因此目标数组不会出现来源不明的猜测值。收集过程只读源数组，
    /// 目标可以与源重叠（写指针不超过读指针的用法下最安全）。
    /// </remarks>
    class GatherIndicesFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GatherIndicesFast() = delete;
        /// <summary>按索引表收集元素。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="sourceCount">源数组元素个数，用于越界检查。</param>
        /// <param name="indices">索引表。</param>
        /// <param name="count">索引个数。</param>
        /// <returns>实际写入的元素个数。</returns>
        static SizeType Gather(Int32* destination, const Int32* source, SizeType sourceCount,
                               const SizeType* indices, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || indices == nullptr) { return 0; }
            SizeType write = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType position = indices[index];
                if (position >= sourceCount) { continue; }
                destination[write] = source[position];
                ++write;
            }
            return write;
        }
        /// <summary>按固定步长收集元素。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="sourceCount">源数组元素个数，用于越界检查。</param>
        /// <param name="stride">步长，必须大于 0。</param>
        /// <param name="count">要收集的个数。</param>
        /// <returns>实际写入的元素个数。</returns>
        static SizeType GatherStrided(Int32* destination, const Int32* source, SizeType sourceCount,
                                      SizeType stride, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || stride == 0) { return 0; }
            SizeType write = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType position = index * stride;
                if (position >= sourceCount) { break; }
                destination[write] = source[position];
                ++write;
            }
            return write;
        }
        /// <summary>取索引表中的最大下标，顺带做越界检查。</summary>
        /// <param name="indices">索引表。</param>
        /// <param name="count">索引个数。</param>
        /// <param name="limit">合法下标的开区间上界，即源数组长度。</param>
        /// <returns>最大下标；空表或存在越界下标时返回 limit 作为哨兵。</returns>
        [[nodiscard]] static SizeType MaxIndexChecked(const SizeType* indices, SizeType count,
                                                      SizeType limit) noexcept
        {
            if (indices == nullptr || count == 0) { return limit; }
            SizeType largest = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (indices[index] >= limit) { return limit; }
                if (indices[index] > largest) { largest = indices[index]; }
            }
            return largest;
        }
    };
}
#endif  // ASL_ALGORITHMS_GATHERINDICESFAST_H
