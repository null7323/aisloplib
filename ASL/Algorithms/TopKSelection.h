// ASL/Algorithms/TopKSelection.h
// 无全排序 Top-K 选择工具
#ifndef ASL_ALGORITHMS_TOPKSELECTION_H
#define ASL_ALGORITHMS_TOPKSELECTION_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>无全排序 Top-K 选择工具内核。</summary>
    class TopKSelection final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TopKSelection() = delete;
        /// <summary>原地部分选择前 k 大元素写入输出（降序）。</summary>
        /// <param name="data">可修改输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="k">选取数量。</param>
        /// <param name="output">输出数组（长度至少 k）。</param>
        /// <returns>实际写入数量（不超过 length）。</returns>
        static SizeType SelectLargest(Int32* data, SizeType length, SizeType k, Int32* output)
        {
            if (data == nullptr || output == nullptr || length == 0 || k == 0) { return 0; }
            const SizeType take = (k < length) ? k : length;
            for (SizeType i = 0; i < take; ++i)
            {
                SizeType best = i;
                for (SizeType j = i + 1; j < length; ++j)
                {
                    if (data[j] > data[best]) { best = j; }
                }
                const Int32 tmp = data[i]; data[i] = data[best]; data[best] = tmp;
                output[i] = data[i];
            }
            return take;
        }
        /// <summary>求第 k 大元素（k 从 1 开始，允许原地交换）。</summary>
        /// <param name="data">可修改输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="k">从 1 开始的序号。</param>
        /// <returns>第 k 大元素，参数非法返回 0。</returns>
        [[nodiscard]] static Int32 KthLargest(Int32* data, SizeType length, SizeType k) noexcept
        {
            if (data == nullptr || length == 0 || k == 0 || k > length) { return 0; }
            Int32 result = data[0];
            for (SizeType i = 0; i < k; ++i)
            {
                SizeType best = i;
                for (SizeType j = i + 1; j < length; ++j)
                {
                    if (data[j] > data[best]) { best = j; }
                }
                result = data[best];
                const Int32 tmp = data[i]; data[i] = data[best]; data[best] = tmp;
            }
            return result;
        }
    };
}
#endif  // ASL_ALGORITHMS_TOPKSELECTION_H
