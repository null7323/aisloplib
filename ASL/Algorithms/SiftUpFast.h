// ASL/Algorithms/SiftUpFast.h
// 最大堆的上浮维护
#ifndef ASL_ALGORITHMS_SIFTUPFAST_H
#define ASL_ALGORITHMS_SIFTUPFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把最大堆中某下标处的元素上浮到合适位置。</summary>
    /// <remarks>
    /// 下标 index 的父节点是 (index - 1) / 2，上浮路径完全由除法给出，
    /// 不需要辅助栈。方法返回最终落点，调用方据此记录元素被提到了哪里。
    /// 越界下标原样返回，空指针返回 0，因此可以无条件调用。
    /// </remarks>
    class SiftUpFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SiftUpFast() = delete;
        /// <summary>上浮 [0, count) 堆中 index 处的元素。</summary>
        /// <param name="heap">最大堆数组。</param>
        /// <param name="index">待上浮元素的下标。</param>
        /// <param name="count">堆的元素个数。</param>
        /// <returns>上浮结束后的下标；参数非法时返回 0 或 count。</returns>
        static SizeType Apply(Int32* heap, SizeType index, SizeType count) noexcept
        {
            if (heap == nullptr || count == 0) { return 0; }
            if (index >= count) { return count; }
            SizeType current = index;
            while (current > 0)
            {
                const SizeType parent = (current - 1) / 2;
                if (!CompareAndSwap(heap, parent, current)) { break; }
                current = parent;
            }
            return current;
        }
        /// <summary>父小于子时交换两者。</summary>
        /// <param name="heap">最大堆数组。</param>
        /// <param name="parent">父节点下标。</param>
        /// <param name="child">子节点下标。</param>
        /// <returns>发生交换返回 true，否则返回 false。</returns>
        static bool CompareAndSwap(Int32* heap, SizeType parent, SizeType child) noexcept
        {
            if (heap == nullptr) { return false; }
            if (!(heap[parent] < heap[child])) { return false; }
            const Int32 temporary = heap[parent];
            heap[parent] = heap[child];
            heap[child] = temporary;
            return true;
        }
        /// <summary>求下标在完全二叉树中的层号。</summary>
        /// <param name="index">节点下标。</param>
        /// <returns>层号，根节点为 0。</returns>
        [[nodiscard]] static SizeType Depth(SizeType index) noexcept
        {
            SizeType depth = 0;
            SizeType cursor = index;
            while (cursor > 0)
            {
                cursor = (cursor - 1) / 2;
                ++depth;
            }
            return depth;
        }
    };
}
#endif  // ASL_ALGORITHMS_SIFTUPFAST_H
