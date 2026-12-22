// ASL/Algorithms/RadixSortU32Lite.h
// 32 位整数基 256 基数排序
#ifndef ASL_ALGORITHMS_RADIXSORTU32LITE_H
#define ASL_ALGORITHMS_RADIXSORTU32LITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>32 位无符号整数的基 256 基数排序。</summary>
    /// <remarks>
    /// 从最低字节开始，每轮按一个字节做稳定计数排序，四轮之后整个数组有序。
    /// 每轮都要 256 个计数桶与一次整数组拷贝，因此需要一块与输入等长的临时缓冲；
    /// 比较次数为零，代价恒定，适合元素多而取值范围宽的数据。
    /// </remarks>
    class RadixSortU32Lite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RadixSortU32Lite() = delete;
        /// <summary>升序排序 32 位无符号数组。</summary>
        /// <param name="values">待排序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scratch">临时缓冲，长度不小于 count。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Sort(UInt32* values, SizeType count, UInt32* scratch) noexcept
        {
            return SortWithDigits(values, count, scratch, 4);
        }
        /// <summary>按指定字节轮数排序（低位优先）。</summary>
        /// <param name="values">待排序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scratch">临时缓冲，长度不小于 count。</param>
        /// <param name="digits">排序的字节轮数，1..4。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType SortWithDigits(UInt32* values, SizeType count, UInt32* scratch,
                                       Int32 digits) noexcept
        {
            if (values == nullptr || scratch == nullptr) { return 0; }
            if (count < 2) { return count; }
            if (digits < 1) { digits = 1; }
            if (digits > 4) { digits = 4; }
            UInt32* source = values;
            UInt32* target = scratch;
            for (Int32 digit = 0; digit < digits; ++digit)
            {
                const Int32 shift = digit * 8;
                SizeType buckets[256] = {};
                for (SizeType index = 0; index < count; ++index)
                {
                    ++buckets[(source[index] >> shift) & 0xFFu];
                }
                SizeType running = 0;
                for (SizeType value = 0; value < 256; ++value)
                {
                    const SizeType bucket = buckets[value];
                    buckets[value] = running;
                    running += bucket;
                }
                for (SizeType index = 0; index < count; ++index)
                {
                    const SizeType value = (source[index] >> shift) & 0xFFu;
                    target[buckets[value]] = source[index];
                    ++buckets[value];
                }
                UInt32* swap = source;
                source = target;
                target = swap;
            }
            if (source != values)
            {
                for (SizeType index = 0; index < count; ++index) { values[index] = source[index]; }
            }
            return count;
        }
        /// <summary>判断数组是否已升序排列。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>已排序返回 true。</returns>
        [[nodiscard]] static bool IsSorted(const UInt32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return true; }
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < values[index - 1]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_RADIXSORTU32LITE_H
