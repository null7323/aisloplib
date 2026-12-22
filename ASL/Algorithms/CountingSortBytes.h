// ASL/Algorithms/CountingSortBytes.h
// 字节计数排序
#ifndef ASL_ALGORITHMS_COUNTINGSORTBYTES_H
#define ASL_ALGORITHMS_COUNTINGSORTBYTES_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>单字节计数排序与直方图。</summary>
    /// <remarks>
    /// 取值范围固定为 0..255，因此不需要比较：先统计每个值出现多少次，
    /// 再前缀累加成写入位置，最后按原序回填。写入顺序与原序一致，
    /// 所以它是稳定排序；总代价与元素个数成线性，且只需一次输出拷贝。
    /// </remarks>
    class CountingSortBytes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CountingSortBytes() = delete;
        /// <summary>稳定排序字节数组。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">字节数。</param>
        /// <param name="output">输出缓冲，长度不小于 count。</param>
        /// <returns>写入的字节数。</returns>
        static SizeType Sort(const Byte* values, SizeType count, Byte* output) noexcept
        {
            if (values == nullptr || output == nullptr || count == 0) { return 0; }
            SizeType histogram[256] = {};
            CountBuckets(values, count, histogram);
            SizeType offsets[256] = {};
            SizeType running = 0;
            for (SizeType value = 0; value < 256; ++value)
            {
                offsets[value] = running;
                running += histogram[value];
            }
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType value = values[index];
                output[offsets[value]] = static_cast<Byte>(value);
                ++offsets[value];
            }
            return count;
        }
        /// <summary>统计 256 个桶的出现次数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">字节数。</param>
        /// <param name="buckets">输出数组，长度至少 256。</param>
        /// <returns>写入的桶数（256）。</returns>
        static SizeType CountBuckets(const Byte* values, SizeType count, SizeType* buckets) noexcept
        {
            if (buckets == nullptr) { return 0; }
            for (SizeType value = 0; value < 256; ++value) { buckets[value] = 0; }
            if (values == nullptr) { return 256; }
            for (SizeType index = 0; index < count; ++index) { ++buckets[values[index]]; }
            return 256;
        }
        /// <summary>取出现次数最多的字节值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>众数；空数组返回 0。</returns>
        [[nodiscard]] static Byte MostFrequent(const Byte* values, SizeType count) noexcept
        {
            SizeType histogram[256] = {};
            CountBuckets(values, count, histogram);
            Byte best = 0;
            SizeType bestCount = histogram[0];
            for (SizeType value = 1; value < 256; ++value)
            {
                if (histogram[value] > bestCount)
                {
                    bestCount = histogram[value];
                    best = static_cast<Byte>(value);
                }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_COUNTINGSORTBYTES_H
