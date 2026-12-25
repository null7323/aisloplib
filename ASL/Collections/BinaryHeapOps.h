// ASL/Collections/BinaryHeapOps.h
// 二叉堆下沉与建堆
#ifndef ASL_COLLECTIONS_BINARYHEAPOPS_H
#define ASL_COLLECTIONS_BINARYHEAPOPS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>二叉堆下沉与建堆工具。</summary>
    class BinaryHeapOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinaryHeapOps() = delete;
        /// <summary>在二叉堆中对指定下标执行下沉调整（原地）。</summary>
        /// <param name="data">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="index">起始下标。</param>
        /// <param name="maxHeap">true 为大根堆，false 为小根堆。</param>
        /// <returns>元素最终停留的下标；参数非法返回原下标。</returns>
        [[nodiscard]] static SizeType SiftDown(Int32* data, SizeType count, SizeType index,
                                              bool maxHeap = true)
        {
            if (data == nullptr || index >= count) { return index; }
            while (true)
            {
                SizeType best = index;
                const SizeType left = index * 2 + 1;
                const SizeType right = left + 1;
                if (left < count && Better(data[left], data[best], maxHeap)) { best = left; }
                if (right < count && Better(data[right], data[best], maxHeap)) { best = right; }
                if (best == index) { break; }
                const Int32 temporary = data[index];
                data[index] = data[best];
                data[best] = temporary;
                index = best;
            }
            return index;
        }
        /// <summary>原地把数组整理为二叉堆。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="maxHeap">true 为大根堆，false 为小根堆。</param>
        /// <returns>堆元素个数；空数组返回 0。</returns>
        static SizeType Heapify(Int32* data, SizeType count, bool maxHeap = true)
        {
            if (data == nullptr || count == 0) { return 0; }
            for (SizeType i = count / 2; i > 0; --i)
            {
                (void)SiftDown(data, count, i - 1, maxHeap);
            }
            return count;
        }
    private:
        /// <summary>比较候选子节点是否应优先上浮。</summary>
        /// <param name="candidate">候选值。</param>
        /// <param name="current">当前值。</param>
        /// <param name="maxHeap">是否大根堆。</param>
        /// <returns>应交换返回 true。</returns>
        [[nodiscard]] static bool Better(Int32 candidate, Int32 current, bool maxHeap) noexcept
        {
            return maxHeap ? candidate > current : candidate < current;
        }

        public:
        /// <summary>无分支最小值（算术选择，适合不可预测数据）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>较小者。</returns>
        [[nodiscard]] static Int32 BlMin(Int32 left, Int32 right) noexcept
        {
            const Int32 d = left - right; return right + (d & (d >> 31));
        }

        /// <summary>无分支最大值（算术选择）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>较大者。</returns>
        [[nodiscard]] static Int32 BlMax(Int32 left, Int32 right) noexcept
        {
            const Int32 d = left - right; return left - (d & (d >> 31));
        }

        /// <summary>无分支区间钳位（lower 不大于 upper）。</summary>
        /// <param name="value">待钳位值。</param>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界。</param>
        /// <returns>钳位结果。</returns>
        [[nodiscard]] static Int32 BlClamp(Int32 value, Int32 lower, Int32 upper) noexcept
        {
            return BlMin(BlMax(value, lower), upper);
        }

        /// <summary>无分支绝对值（INT32_MIN 按位返回其本身）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static Int32 BlAbs(Int32 value) noexcept
        {
            const Int32 mask = value >> 31; return (value ^ mask) - mask;
        }

        /// <summary>无分支符号函数：负数 -1，零 0，正数 1。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>符号值。</returns>
        [[nodiscard]] static Int32 BlSign(Int32 value) noexcept
        {
            return (value > 0) - (value < 0);
        }

    };
}
#endif  // ASL_COLLECTIONS_BINARYHEAPOPS_H
