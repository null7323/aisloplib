// ASL/Collections/PriorityRingKernels.h
// 定容双端优先堆内核
#ifndef ASL_COLLECTIONS_PRIORITYRINGKERNELS_H
#define ASL_COLLECTIONS_PRIORITYRINGKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>定容双端优先堆内核内核。</summary>
    class PriorityRingKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PriorityRingKernels() = delete;
        /// <summary>向最大堆插入元素。</summary>
        /// <param name="heap">堆数组。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="count">当前元素数。</param>
        /// <param name="value">插入值。</param>
        /// <returns>未满返回 true。</returns>
        static bool PushMax(Int32* heap, SizeType capacity, SizeType& count, Int32 value) noexcept
        {
            if (count >= capacity) { return false; }
            SizeType child = count++;
            heap[child] = value;
            while (child > 0)
            {
                const SizeType parent = (child - 1) / 2;
                if (heap[parent] >= heap[child]) { break; }
                const Int32 tmp = heap[parent]; heap[parent] = heap[child]; heap[child] = tmp;
                child = parent;
            }
            return true;
        }
        /// <summary>弹出最大元素。</summary>
        /// <param name="heap">堆数组。</param>
        /// <param name="count">当前元素数。</param>
        /// <param name="value">输出最大值。</param>
        /// <returns>非空返回 true。</returns>
        static bool PopMax(Int32* heap, SizeType& count, Int32& value) noexcept
        {
            if (count == 0) { return false; }
            value = heap[0];
            --count;
            if (count > 0)
            {
                heap[0] = heap[count];
                SizeType parent = 0;
                while (true)
                {
                    const SizeType left = parent * 2 + 1;
                    if (left >= count) { break; }
                    const SizeType right = left + 1;
                    const SizeType larger = (right < count && heap[right] > heap[left]) ? right : left;
                    if (heap[parent] >= heap[larger]) { break; }
                    const Int32 tmp = heap[parent]; heap[parent] = heap[larger]; heap[larger] = tmp;
                    parent = larger;
                }
            }
            return true;
        }
        /// <summary>向最小堆插入元素（值取反存储）。</summary>
        /// <param name="heap">堆数组。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="count">当前元素数。</param>
        /// <param name="value">插入值。</param>
        /// <returns>未满返回 true。</returns>
        static bool PushMin(Int32* heap, SizeType capacity, SizeType& count, Int32 value) noexcept
        {
            return PushMax(heap, capacity, count, -value);
        }
        /// <summary>弹出最小元素。</summary>
        /// <param name="heap">堆数组。</param>
        /// <param name="count">当前元素数。</param>
        /// <param name="value">输出最小值。</param>
        /// <returns>非空返回 true。</returns>
        static bool PopMin(Int32* heap, SizeType& count, Int32& value) noexcept
        {
            if (!PopMax(heap, count, value)) { return false; }
            value = -value;
            return true;
        }
    };
}
#endif  // ASL_COLLECTIONS_PRIORITYRINGKERNELS_H
