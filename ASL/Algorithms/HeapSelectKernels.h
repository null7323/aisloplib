// ASL/Algorithms/HeapSelectKernels.h
// 快速选择与分位数计算内核
#ifndef ASL_ALGORITHMS_HEAPSELECTKERNELS_H
#define ASL_ALGORITHMS_HEAPSELECTKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>快速选择与分位数计算内核内核。</summary>
    class HeapSelectKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeapSelectKernels() = delete;
        /// <summary>在可修改副本中就地选择零基第 k 小元素（最大堆维护前 k+1 小）。</summary>
        /// <param name="scratch">可修改输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="k">零基序号。</param>
        /// <returns>第 k 小元素。</returns>
        static Int32 Select(Int32* scratch, SizeType length, SizeType k)
        {
            for (SizeType i = 1; i <= k; ++i)
            {
                SizeType child = i;
                while (child > 0)
                {
                    const SizeType parent = (child - 1) / 2;
                    if (scratch[parent] >= scratch[child]) { break; }
                    const Int32 tmp = scratch[parent]; scratch[parent] = scratch[child]; scratch[child] = tmp;
                    child = parent;
                }
            }
            for (SizeType i = k + 1; i < length; ++i)
            {
                if (scratch[i] >= scratch[0]) { continue; }
                scratch[0] = scratch[i];
                SizeType parent = 0;
                while (true)
                {
                    const SizeType left = parent * 2 + 1;
                    if (left > k) { break; }
                    const SizeType right = left + 1;
                    const SizeType larger = (right <= k && scratch[right] > scratch[left]) ? right : left;
                    if (scratch[parent] >= scratch[larger]) { break; }
                    const Int32 tmp = scratch[parent]; scratch[parent] = scratch[larger]; scratch[larger] = tmp;
                    parent = larger;
                }
            }
            return scratch[0];
        }
        /// <summary>求第 k 大元素（k 从 1 开始）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="k">从 1 开始的序号。</param>
        /// <param name="scratch">长度至少为 length 的临时缓冲。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool KthLargest(const Int32* data, SizeType length, SizeType k, Int32* scratch, Int32& result) noexcept
        {
            if (data == nullptr || scratch == nullptr || length == 0 || k == 0 || k > length) { return false; }
            for (SizeType i = 0; i < length; ++i) { scratch[i] = data[i]; }
            result = Select(scratch, length, length - k);
            return true;
        }
        /// <summary>求中位数（偶数长度取较小中位）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="scratch">临时缓冲。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool Median(const Int32* data, SizeType length, Int32* scratch, Int32& result) noexcept
        {
            return KthLargest(data, length, (length + 1) / 2, scratch, result);
        }
    };
}
#endif  // ASL_ALGORITHMS_HEAPSELECTKERNELS_H
