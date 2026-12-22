// ASL/Collections/HeapPushPopFast.h
// 堆的替换根操作
#ifndef ASL_COLLECTIONS_HEAPPUSHPOPFAST_H
#define ASL_COLLECTIONS_HEAPPUSHPOPFAST_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>大顶堆的"替换根"与"压入即弹出"。</summary>
    /// <remarks>
    /// 先弹出再压入会做两次调整；这里把新值放在根上直接下沉一次，
    /// 对 Top-K 场景（固定容量堆）可省掉一半的调整开销。
    /// </remarks>
    class HeapPushPopFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeapPushPopFast() = delete;
        /// <summary>替换堆顶（要求已是合法大顶堆）。</summary>
        /// <param name="heap">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">新值。</param>
        /// <returns>被替换掉的旧堆顶；空堆返回传入值。</returns>
        static Int32 ReplaceRoot(Int32* heap, SizeType count, Int32 value) noexcept
        {
            if (heap == nullptr || count == 0) { return value; }
            const Int32 previous = heap[0];
            heap[0] = value;
            SizeType hole = 0;
            while (true)
            {
                const SizeType left = hole * 2 + 1;
                if (left >= count) { break; }
                SizeType larger = left;
                const SizeType right = left + 1;
                if (right < count && heap[right] > heap[left]) { larger = right; }
                if (heap[larger] <= heap[hole]) { break; }
                const Int32 temporary = heap[hole];
                heap[hole] = heap[larger];
                heap[larger] = temporary;
                hole = larger;
            }
            return previous;
        }
        /// <summary>压入新值并弹出最大者（容量固定）。</summary>
        /// <param name="heap">堆数组。</param>
        /// <param name="count">元素个数（容量）。</param>
        /// <param name="value">要压入的值。</param>
        /// <param name="popped">输出被弹出的最大值。</param>
        /// <returns>成功返回 true；堆未满时不会弹出。</returns>
        static bool PushPop(Int32* heap, SizeType count, Int32 value, Int32& popped) noexcept
        {
            popped = value;
            if (heap == nullptr || count == 0) { return false; }
            if (value >= heap[0])
            {
                popped = value;
                return false;
            }
            popped = heap[0];
            heap[0] = value;
            SizeType hole = 0;
            while (true)
            {
                const SizeType left = hole * 2 + 1;
                if (left >= count) { break; }
                SizeType larger = left;
                const SizeType right = left + 1;
                if (right < count && heap[right] > heap[left]) { larger = right; }
                if (heap[larger] <= heap[hole]) { break; }
                const Int32 temporary = heap[hole];
                heap[hole] = heap[larger];
                heap[larger] = temporary;
                hole = larger;
            }
            return true;
        }
        /// <summary>校验大顶堆性质。</summary>
        /// <param name="heap">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsHeap(const Int32* heap, SizeType count) noexcept
        {
            if (heap == nullptr) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (heap[(i - 1) / 2] < heap[i]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_COLLECTIONS_HEAPPUSHPOPFAST_H
