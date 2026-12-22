// ASL/Algorithms/SiftDownArrayFast.h
// 最大堆的下沉维护
#ifndef ASL_ALGORITHMS_SIFTDOWNARRAYFAST_H
#define ASL_ALGORITHMS_SIFTDOWNARRAYFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>在定长数组内完成最大堆的下沉与局部修复。</summary>
    /// <remarks>
    /// 下沉总是与较大的那个子节点交换，这样一次交换就把待修元素推进到
    /// 仍然是堆的一侧。count 是硬边界：越过后不读不写，
    /// 所以可以直接在"有效长度"小于容量时原地修复。
    /// </remarks>
    class SiftDownArrayFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SiftDownArrayFast() = delete;
        /// <summary>在 [0, count) 上对 root 下沉。</summary>
        /// <param name="heap">最大堆数组。</param>
        /// <param name="root">开始下沉的下标。</param>
        /// <param name="count">堆的元素个数。</param>
        /// <returns>下沉结束后的下标；参数非法时返回 0 或 count。</returns>
        static SizeType Apply(Int32* heap, SizeType root, SizeType count) noexcept
        {
            if (heap == nullptr || count == 0) { return 0; }
            if (root >= count) { return count; }
            SizeType current = root;
            while (true)
            {
                const SizeType left = current * 2 + 1;
                if (left >= count) { break; }
                SizeType chosen = left;
                const SizeType right = left + 1;
                if (right < count && heap[right] > heap[left]) { chosen = right; }
                if (!(heap[chosen] > heap[current])) { break; }
                const Int32 temporary = heap[current];
                heap[current] = heap[chosen];
                heap[chosen] = temporary;
                current = chosen;
            }
            return current;
        }
        /// <summary>从 startRoot 起向上依次下沉，把数组修成最大堆。</summary>
        /// <param name="heap">最大堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="startRoot">起始内部节点下标，小于叶子起点才有效。</param>
        /// <returns>实际处理的内部节点个数。</returns>
        static SizeType BuildPartially(Int32* heap, SizeType count,
                                       SizeType startRoot) noexcept
        {
            const SizeType leaves = LeafIndex(count);
            if (heap == nullptr || leaves == 0) { return 0; }
            const SizeType start = startRoot < leaves ? startRoot : leaves - 1;
            SizeType processed = 0;
            for (SizeType node = start + 1; node > 0; --node)
            {
                Apply(heap, node - 1, count);
                ++processed;
            }
            return processed;
        }
        /// <summary>求第一个叶子节点的下标。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>叶子起点下标；count 为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType LeafIndex(SizeType count) noexcept
        {
            return count / 2;
        }
    };
}
#endif  // ASL_ALGORITHMS_SIFTDOWNARRAYFAST_H
