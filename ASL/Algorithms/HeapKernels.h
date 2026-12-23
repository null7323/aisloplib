// ASL/Algorithms/HeapKernels.h
// 二叉堆操作内核
#ifndef ASL_ALGORITHMS_HEAPKERNELS_H
#define ASL_ALGORITHMS_HEAPKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>二叉堆操作内核工具。</summary>
    class HeapKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeapKernels() = delete;
        /// <summary>判断数组是否满足大根堆性质。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>是大根堆返回 true。</returns>
        [[nodiscard]] static bool IsMaxHeap(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[(i - 1) / 2] < data[i]) { return false; }
            }
            return true;
        }
        /// <summary>原地构建大根堆。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>元素个数。</returns>
        static SizeType HeapifyMax(Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            for (SizeType i = count / 2; i > 0; --i) { SiftDown(data, count, i - 1); }
            return count;
        }
        /// <summary>向大根堆尾部压入元素。</summary>
        /// <param name="data">堆数组。</param>
        /// <param name="count">元素个数引用。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="value">新元素。</param>
        /// <returns>容量足够返回 true。</returns>
        [[nodiscard]] static bool Push(Int32* data, SizeType& count, SizeType capacity,
                                       Int32 value) noexcept
        {
            if (data == nullptr || count >= capacity) { return false; }
            SizeType index = count++;
            data[index] = value;
            while (index > 0)
            {
                const SizeType parent = (index - 1) / 2;
                if (data[parent] >= data[index]) { break; }
                const Int32 temporary = data[parent];
                data[parent] = data[index];
                data[index] = temporary;
                index = parent;
            }
            return true;
        }
        /// <summary>弹出大根堆堆顶元素。</summary>
        /// <param name="data">堆数组。</param>
        /// <param name="count">元素个数引用。</param>
        /// <param name="value">输出堆顶值。</param>
        /// <returns>堆非空返回 true。</returns>
        [[nodiscard]] static bool Pop(Int32* data, SizeType& count, Int32& value) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
            value = data[0];
            --count;
            if (count > 0)
            {
                data[0] = data[count];
                SiftDown(data, count, 0);
            }
            return true;
        }
        /// <summary>反复弹出前 k 大元素到输出数组。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="k">需要的元素个数上限。</param>
        /// <returns>实际输出个数。</returns>
        static SizeType TopKMax(const Int32* data, SizeType count, Int32* output, SizeType k)
        {
            if (data == nullptr || output == nullptr || count == 0 || k == 0) { return 0; }
            Int32* heap = new Int32[count];
            for (SizeType i = 0; i < count; ++i) { heap[i] = data[i]; }
            HeapifyMax(heap, count);
            SizeType heapCount = count;
            SizeType produced = 0;
            while (produced < k && Pop(heap, heapCount, output[produced]))
            {
                ++produced;
            }
            delete[] heap;
            return produced;
        }
    private:
        /// <summary>大根堆下沉。</summary>
        /// <param name="data">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="index">起始下标。</param>
        /// <returns>无返回值。</returns>
        static void SiftDown(Int32* data, SizeType count, SizeType index) noexcept
        {
            while (true)
            {
                SizeType best = index;
                const SizeType left = index * 2 + 1;
                const SizeType right = left + 1;
                if (left < count && data[left] > data[best]) { best = left; }
                if (right < count && data[right] > data[best]) { best = right; }
                if (best == index) { break; }
                const Int32 temporary = data[index];
                data[index] = data[best];
                data[best] = temporary;
                index = best;
            }
        }
    };
}
#endif  // ASL_ALGORITHMS_HEAPKERNELS_H
