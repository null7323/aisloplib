// ASL/Algorithms/HeapifyFast.h
// 大顶堆建堆与出入堆
#ifndef ASL_ALGORITHMS_HEAPIFYFAST_H
#define ASL_ALGORITHMS_HEAPIFYFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>大顶堆的建堆、入堆与出堆。</summary>
    /// <remarks>
    /// 建堆从最后一个非叶结点往前做下沉，总代价是 O(n) 而不是逐个入堆的 O(n log n)；
    /// 下沉时先比较两个子结点再决定是否交换，每层最多一次数据搬移。
    /// 入堆自上而下两分找位置，再一次性上移，避免逐层交换。
    /// </remarks>
    class HeapifyFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeapifyFast() = delete;
        /// <summary>就地建大顶堆。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>堆中元素个数。</returns>
        static SizeType Build(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return count; }
            for (SizeType root = count / 2; root > 0; --root)
            {
                SiftDown(values, count, root - 1);
            }
            return count;
        }
        /// <summary>向大顶堆中压入一个元素。</summary>
        /// <param name="values">堆数组。</param>
        /// <param name="count">当前元素个数，成功时加一。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="value">待压入值。</param>
        /// <returns>压入成功返回 true。</returns>
        static bool Push(Int32* values, SizeType& count, SizeType capacity,
                         Int32 value) noexcept
        {
            if (values == nullptr || count >= capacity) { return false; }
            SizeType position = count;
            while (position > 0)
            {
                const SizeType parent = (position - 1) / 2;
                if (values[parent] >= value) { break; }
                values[position] = values[parent];
                position = parent;
            }
            values[position] = value;
            ++count;
            return true;
        }
        /// <summary>弹出堆顶元素。</summary>
        /// <param name="values">堆数组。</param>
        /// <param name="count">当前元素个数，成功时减一。</param>
        /// <param name="result">输出堆顶值。</param>
        /// <returns>堆非空返回 true。</returns>
        static bool Pop(Int32* values, SizeType& count, Int32& result) noexcept
        {
            if (values == nullptr || count == 0) { return false; }
            result = values[0];
            --count;
            if (count > 0)
            {
                values[0] = values[count];
                SiftDown(values, count, 0);
            }
            return true;
        }
        /// <summary>检查数组是否满足大顶堆性质。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>满足返回 true。</returns>
        [[nodiscard]] static bool IsHeap(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return true; }
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[(index - 1) / 2] < values[index]) { return false; }
            }
            return true;
        }
    private:
        /// <summary>把 root 处元素下沉到合适位置。</summary>
        /// <param name="values">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="root">下沉起点。</param>
        static void SiftDown(Int32* values, SizeType count, SizeType root) noexcept
        {
            const Int32 value = values[root];
            SizeType position = root;
            while (true)
            {
                SizeType child = position * 2 + 1;
                if (child >= count) { break; }
                if (child + 1 < count && values[child + 1] > values[child]) { ++child; }
                if (values[child] <= value) { break; }
                values[position] = values[child];
                position = child;
            }
            values[position] = value;
        }
    };
}
#endif  // ASL_ALGORITHMS_HEAPIFYFAST_H
