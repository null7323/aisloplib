// ASL/Algorithms/BuildHeapFast.h
// 线性时间建堆
#ifndef ASL_ALGORITHMS_BUILDHEAPFAST_H
#define ASL_ALGORITHMS_BUILDHEAPFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>用自底向上下沉的方式在 O(count) 内建堆。</summary>
    /// <remarks>
    /// 从最后一个内部节点往前走，每个节点最多下沉到叶子，
    /// 总的比较次数是线性的，比逐个上浮的 O(count * log count) 更省。
    /// 交换次数被返回，便于判断当前数组离堆有多远。
    /// </remarks>
    class BuildHeapFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BuildHeapFast() = delete;
        /// <summary>把数组就地整理成最大堆。</summary>
        /// <param name="heap">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>发生的交换次数；参数非法或元素不足两个时返回 0。</returns>
        static SizeType Build(Int32* heap, SizeType count) noexcept
        {
            return BuildCore(heap, count, false);
        }
        /// <summary>把数组就地整理成最小堆。</summary>
        /// <param name="heap">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>发生的交换次数；参数非法或元素不足两个时返回 0。</returns>
        static SizeType BuildMin(Int32* heap, SizeType count) noexcept
        {
            return BuildCore(heap, count, true);
        }
        /// <summary>检查数组是否已经是最大堆。</summary>
        /// <param name="heap">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>满足堆序或元素不足两个时返回 true。</returns>
        [[nodiscard]] static bool IsHeap(const Int32* heap, SizeType count) noexcept
        {
            if (heap == nullptr || count < 2) { return true; }
            for (SizeType node = 1; node < count; ++node)
            {
                if (heap[(node - 1) / 2] < heap[node]) { return false; }
            }
            return true;
        }
    private:
        /// <summary>建堆内核，wantMin 决定堆序方向。</summary>
        /// <param name="heap">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="wantMin">为 true 时建最小堆。</param>
        /// <returns>发生的交换次数。</returns>
        static SizeType BuildCore(Int32* heap, SizeType count, bool wantMin) noexcept
        {
            if (heap == nullptr || count < 2) { return 0; }
            SizeType swaps = 0;
            for (SizeType node = count / 2; node > 0; --node)
            {
                SizeType current = node - 1;
                while (true)
                {
                    const SizeType left = current * 2 + 1;
                    if (left >= count) { break; }
                    const SizeType right = left + 1;
                    SizeType chosen = left;
                    if (right < count)
                    {
                        const bool preferRight = wantMin ? heap[right] < heap[left]
                                                         : heap[right] > heap[left];
                        if (preferRight) { chosen = right; }
                    }
                    const bool childBetter = wantMin ? heap[chosen] < heap[current]
                                                     : heap[chosen] > heap[current];
                    if (!childBetter) { break; }
                    const Int32 temporary = heap[current];
                    heap[current] = heap[chosen];
                    heap[chosen] = temporary;
                    ++swaps;
                    current = chosen;
                }
            }
            return swaps;
        }
    };
}
#endif  // ASL_ALGORITHMS_BUILDHEAPFAST_H
