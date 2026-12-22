// ASL/Algorithms/SiftDownRange.h
// 区间内的堆下沉与上浮
#ifndef ASL_ALGORITHMS_SIFTDOWNRANGE_H
#define ASL_ALGORITHMS_SIFTDOWNRANGE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>限定区间内的堆下沉与上浮。</summary>
    /// <remarks>
    /// 堆排序的每一轮都要在"已缩小"的区间里下沉，区间右端点不断左移。
    /// 把区间端点显式传进来，下沉就不会越过已排好序的尾部；
    /// 上浮用于入堆与减小键值后的修复，两分定位后再一次搬移。
    /// </remarks>
    class SiftDownRange final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SiftDownRange() = delete;
        /// <summary>在区间 [begin, end) 内从 root 下沉。</summary>
        /// <param name="values">数组。</param>
        /// <param name="begin">区间起点。</param>
        /// <param name="end">区间终点（不含）。</param>
        /// <param name="root">下沉起点（相对下标）。</param>
        /// <returns>元素最终落点（相对下标）。</returns>
        static SizeType SiftDown(Int32* values, SizeType begin, SizeType end, SizeType root) noexcept
        {
            if (values == nullptr || begin >= end) { return root; }
            const SizeType count = end - begin;
            if (root >= count) { return root; }
            Int32* base = values + begin;
            const Int32 value = base[root];
            SizeType position = root;
            while (true)
            {
                SizeType child = position * 2 + 1;
                if (child >= count) { break; }
                if (child + 1 < count && base[child + 1] > base[child]) { ++child; }
                if (base[child] <= value) { break; }
                base[position] = base[child];
                position = child;
            }
            base[position] = value;
            return position;
        }
        /// <summary>在区间 [begin, end) 内从 index 上浮。</summary>
        /// <param name="values">数组。</param>
        /// <param name="begin">区间起点。</param>
        /// <param name="end">区间终点（不含）。</param>
        /// <param name="index">上浮起点（相对下标）。</param>
        /// <returns>元素最终落点（相对下标）。</returns>
        static SizeType SiftUp(Int32* values, SizeType begin, SizeType end, SizeType index) noexcept
        {
            if (values == nullptr || begin >= end) { return index; }
            const SizeType count = end - begin;
            if (index >= count) { return index; }
            Int32* base = values + begin;
            const Int32 value = base[index];
            SizeType position = index;
            while (position > 0)
            {
                const SizeType parent = (position - 1) / 2;
                if (base[parent] >= value) { break; }
                base[position] = base[parent];
                position = parent;
            }
            base[position] = value;
            return position;
        }
        /// <summary>用下沉完成堆排序的后半段（数组须已是大顶堆）。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType SortFromHeap(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return count; }
            for (SizeType end = count; end > 1; --end)
            {
                const Int32 swap = values[0];
                values[0] = values[end - 1];
                values[end - 1] = swap;
                SiftDown(values, 0, end - 1, 0);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_SIFTDOWNRANGE_H
