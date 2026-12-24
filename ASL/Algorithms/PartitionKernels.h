// ASL/Algorithms/PartitionKernels.h
// 原地分区与枢轴切分内核
#ifndef ASL_ALGORITHMS_PARTITIONKERNELS_H
#define ASL_ALGORITHMS_PARTITIONKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>原地分区与枢轴切分内核内核。</summary>
    class PartitionKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PartitionKernels() = delete;
        /// <summary>以末元素为枢轴执行 Lomuto 切分。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>枢轴最终下标，空数组返回 0。</returns>
        static SizeType Partition(Int32* data, SizeType length)
        {
            if (data == nullptr || length == 0) { return 0; }
            const Int32 pivot = data[length - 1];
            SizeType write = 0;
            for (SizeType i = 0; i + 1 < length; ++i)
            {
                if (data[i] <= pivot)
                {
                    const Int32 tmp = data[write]; data[write] = data[i]; data[i] = tmp;
                    ++write;
                }
            }
            const Int32 tmp = data[write]; data[write] = data[length - 1]; data[length - 1] = tmp;
            return write;
        }
        /// <summary>原地稳定地把偶数移到奇数之前。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>偶数个数。</returns>
        static SizeType PartitionEvenOdd(Int32* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType even = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if ((data[i] & 1) == 0) { ++even; }
            }
            Int32* tmp = new Int32[length];
            SizeType e = 0, o = even;
            for (SizeType i = 0; i < length; ++i)
            {
                if ((data[i] & 1) == 0) { tmp[e++] = data[i]; }
                else { tmp[o++] = data[i]; }
            }
            for (SizeType i = 0; i < length; ++i) { data[i] = tmp[i]; }
            delete[] tmp;
            return even;
        }
        /// <summary>统计负数与正数相邻逆序对（忽略零）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>逆序对数量。</returns>
        [[nodiscard]] static SizeType CountNegativeBeforePositive(const Int32* data, SizeType length) noexcept
        {
            SizeType count = 0, negatives = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] < 0) { ++negatives; }
                else if (data[i] > 0) { count += negatives; }
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_PARTITIONKERNELS_H
