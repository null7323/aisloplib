// ASL/Algorithms/TopKSelect.h
// 前 K 大/小的有界收集
#ifndef ASL_ALGORITHMS_TOPKSELECT_H
#define ASL_ALGORITHMS_TOPKSELECT_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>收集前 K 大或前 K 小的元素。</summary>
    /// <remarks>
    /// 结果缓冲始终有序（降序或升序），新元素只要能挤进缓冲区才做一次插入，
    /// 插入从缓冲区尾部往前搬移。K 远小于 n 时绝大多数元素只需一次比较就被丢弃，
    /// 总代价接近 n 次比较，且全程复用调用方提供的固定容量缓冲，不做动态分配。
    /// </remarks>
    class TopKSelect final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TopKSelect() = delete;
        /// <summary>收集最大的 K 个元素（按降序写入）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲，容量不小于 capacity。</param>
        /// <param name="capacity">K，期望收集的个数。</param>
        /// <returns>实际写入的个数（min(count, capacity)）。</returns>
        static SizeType SelectMax(const Int32* values, SizeType count, Int32* output,
                                  SizeType capacity) noexcept
        {
            if (values == nullptr || output == nullptr || capacity == 0) { return 0; }
            SizeType filled = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 value = values[index];
                if (filled == capacity && value <= output[filled - 1]) { continue; }
                SizeType position = filled < capacity ? filled : capacity - 1;
                while (position > 0 && output[position - 1] < value)
                {
                    output[position] = output[position - 1];
                    --position;
                }
                output[position] = value;
                if (filled < capacity) { ++filled; }
            }
            return filled;
        }
        /// <summary>收集最小的 K 个元素（按升序写入）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲，容量不小于 capacity。</param>
        /// <param name="capacity">K，期望收集的个数。</param>
        /// <returns>实际写入的个数（min(count, capacity)）。</returns>
        static SizeType SelectMin(const Int32* values, SizeType count, Int32* output,
                                  SizeType capacity) noexcept
        {
            if (values == nullptr || output == nullptr || capacity == 0) { return 0; }
            SizeType filled = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 value = values[index];
                if (filled == capacity && value >= output[filled - 1]) { continue; }
                SizeType position = filled < capacity ? filled : capacity - 1;
                while (position > 0 && output[position - 1] > value)
                {
                    output[position] = output[position - 1];
                    --position;
                }
                output[position] = value;
                if (filled < capacity) { ++filled; }
            }
            return filled;
        }
        /// <summary>取已收集结果的门槛值（末尾元素）。</summary>
        /// <param name="output">SelectMax/SelectMin 的输出缓冲。</param>
        /// <param name="filled">实际写入的个数。</param>
        /// <returns>门槛值；空结果返回 0。</returns>
        [[nodiscard]] static Int32 Threshold(const Int32* output, SizeType filled) noexcept
        {
            if (output == nullptr || filled == 0) { return 0; }
            return output[filled - 1];
        }
        /// <summary>判断某个值是否落在已收集结果中。</summary>
        /// <param name="output">已排序的结果缓冲。</param>
        /// <param name="filled">实际写入的个数。</param>
        /// <param name="value">待查值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* output, SizeType filled,
                                           Int32 value) noexcept
        {
            if (output == nullptr) { return false; }
            for (SizeType index = 0; index < filled; ++index)
            {
                if (output[index] == value) { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_ALGORITHMS_TOPKSELECT_H
