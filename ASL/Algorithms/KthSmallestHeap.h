// ASL/Algorithms/KthSmallestHeap.h
// 用定长堆选取第 K 小
#ifndef ASL_ALGORITHMS_KTHSMALLESTHEAP_H
#define ASL_ALGORITHMS_KTHSMALLESTHEAP_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>用容量为 K 的大顶堆选取第 K 小元素。</summary>
    /// <remarks>
    /// 扫描数组时只保留"目前见过的最小的 K 个"，用大顶堆维护，
    /// 堆顶就是这 K 个里最大的那个。遇到更小的元素就替换堆顶并下沉一次，
    /// 因此单次更新是对数代价，总体 O(n log K)，额外空间只是 K 个槽位。
    /// </remarks>
    class KthSmallestHeap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KthSmallestHeap() = delete;
        /// <summary>选取第 rank 小的元素（rank 从 1 开始）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="rank">名次，1 表示最小。</param>
        /// <param name="buffer">工作缓冲，容量不小于 rank。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>第 rank 小的值；参数非法返回 0。</returns>
        [[nodiscard]] static Int32 Select(const Int32* values, SizeType count, SizeType rank,
                                          Int32* buffer, SizeType capacity) noexcept
        {
            if (values == nullptr || buffer == nullptr || rank == 0 || capacity < rank) { return 0; }
            if (rank > count) { return 0; }
            SizeType filled = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (filled < rank)
                {
                    buffer[filled] = values[index];
                    SiftUp(buffer, filled);
                    ++filled;
                }
                else if (values[index] < buffer[0])
                {
                    buffer[0] = values[index];
                    SiftDown(buffer, rank, 0);
                }
            }
            return buffer[0];
        }
        /// <summary>选取第 rank 小的元素（无工作缓冲，原地复制）。</summary>
        /// <param name="values">输入数组，会被就地打乱。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="rank">名次，1 表示最小。</param>
        /// <returns>第 rank 小的值；参数非法返回 0。</returns>
        [[nodiscard]] static Int32 SelectInPlace(Int32* values, SizeType count,
                                                 SizeType rank) noexcept
        {
            if (values == nullptr || rank == 0 || rank > count) { return 0; }
            for (SizeType pass = 0; pass < rank; ++pass)
            {
                SizeType best = pass;
                for (SizeType index = pass + 1; index < count; ++index)
                {
                    if (values[index] < values[best]) { best = index; }
                }
                if (best != pass)
                {
                    const Int32 swap = values[pass];
                    values[pass] = values[best];
                    values[best] = swap;
                }
            }
            return values[rank - 1];
        }
    private:
        /// <summary>大顶堆下沉。</summary>
        /// <param name="values">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="root">起点。</param>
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
        /// <summary>大顶堆上浮。</summary>
        /// <param name="values">堆数组。</param>
        /// <param name="index">起点。</param>
        static void SiftUp(Int32* values, SizeType index) noexcept
        {
            const Int32 value = values[index];
            SizeType position = index;
            while (position > 0)
            {
                const SizeType parent = (position - 1) / 2;
                if (values[parent] >= value) { break; }
                values[position] = values[parent];
                position = parent;
            }
            values[position] = value;
        }
    };
}
#endif  // ASL_ALGORITHMS_KTHSMALLESTHEAP_H
