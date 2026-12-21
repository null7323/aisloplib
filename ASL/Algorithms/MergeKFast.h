// ============================================================================
//  ASL/Algorithms/MergeKFast.h
//  多路有序数组归并：外部三数组最小堆，O(total log k) 零内部分配
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  倒排索引、日志归并与外部排序常需要把 k 条已升序数组合成一条。两两
//  合并会产生多轮中间缓冲；本文件用调用方提供的堆数组维护每条流的当前
//  元素，每次取最小并推进对应流，堆大小恒为 k，输出稳定且可在容量耗尽
//  时安全截断。
// ============================================================================
#ifndef ASL_ALGORITHMS_MERGEKFAST_H
#define ASL_ALGORITHMS_MERGEKFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>k 路有序 UInt32 数组归并工具。</summary>
    class MergeKFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MergeKFast() = delete;

        /// <summary>统计 k 条输入数组的元素总数。</summary>
        /// <param name="lengths">长度数组。</param>
        /// <param name="streamCount">流个数。</param>
        /// <returns>元素总数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType TotalLength(const SizeType* lengths,
                                                    SizeType streamCount) noexcept
        {
            if (lengths == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < streamCount; ++i) { total += lengths[i]; }
            return total;
        }

        /// <summary>把 k 条升序 UInt32 数组归并到输出缓冲。</summary>
        /// <param name="streams">升序数组指针数组。</param>
        /// <param name="lengths">每条流的长度。</param>
        /// <param name="streamCount">流个数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="outputCapacity">输出容量。</param>
        /// <param name="heapValues">堆值数组，容量至少 streamCount。</param>
        /// <param name="heapStreams">堆元素所属流下标数组。</param>
        /// <param name="heapPositions">堆元素在流内的下标数组。</param>
        /// <param name="heapCapacity">三个堆数组的长度。</param>
        /// <returns>实际写出元素数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType Merge(
            const UInt32* const* streams, const SizeType* lengths,
            SizeType streamCount, UInt32* output, SizeType outputCapacity,
            UInt32* heapValues, SizeType* heapStreams,
            SizeType* heapPositions, SizeType heapCapacity) noexcept
        {
            if (streams == nullptr || lengths == nullptr ||
                output == nullptr || heapValues == nullptr ||
                heapStreams == nullptr || heapPositions == nullptr ||
                streamCount == 0 || outputCapacity == 0 ||
                heapCapacity < streamCount)
            {
                return 0;
            }
            SizeType heapSize = 0;
            for (SizeType s = 0; s < streamCount; ++s)
            {
                if (streams[s] == nullptr || lengths[s] == 0) { continue; }
                if (heapSize >= heapCapacity) { return 0; }
                heapValues[heapSize] = streams[s][0];
                heapStreams[heapSize] = s;
                heapPositions[heapSize] = 0;
                SiftUp(heapValues, heapStreams, heapPositions, heapSize);
                ++heapSize;
            }
            SizeType written = 0;
            while (heapSize > 0 && written < outputCapacity)
            {
                output[written++] = heapValues[0];
                const SizeType s = heapStreams[0];
                SizeType pos = heapPositions[0] + 1;
                if (pos < lengths[s])
                {
                    heapValues[0] = streams[s][pos];
                    heapPositions[0] = pos;
                    SiftDown(heapValues, heapStreams, heapPositions,
                             heapSize, 0);
                }
                else
                {
                    --heapSize;
                    if (heapSize > 0)
                    {
                        heapValues[0] = heapValues[heapSize];
                        heapStreams[0] = heapStreams[heapSize];
                        heapPositions[0] = heapPositions[heapSize];
                        SiftDown(heapValues, heapStreams, heapPositions,
                                 heapSize, 0);
                    }
                }
            }
            return written;
        }

    private:
        [[nodiscard]] static bool Less(UInt32 valueA, SizeType streamA,
                                         UInt32 valueB, SizeType streamB) noexcept
        {
            return valueA < valueB || (valueA == valueB && streamA < streamB);
        }

        static void Swap(UInt32* values, SizeType* streams,
                           SizeType* positions, SizeType a, SizeType b) noexcept
        {
            const UInt32 tv = values[a]; values[a] = values[b]; values[b] = tv;
            const SizeType ts = streams[a]; streams[a] = streams[b]; streams[b] = ts;
            const SizeType tp = positions[a]; positions[a] = positions[b];
            positions[b] = tp;
        }

        static void SiftUp(UInt32* values, SizeType* streams,
                             SizeType* positions, SizeType index) noexcept
        {
            while (index > 0)
            {
                const SizeType parent = (index - 1) / 2;
                if (!Less(values[index], streams[index],
                          values[parent], streams[parent]))
                {
                    break;
                }
                Swap(values, streams, positions, index, parent);
                index = parent;
            }
        }

        static void SiftDown(UInt32* values, SizeType* streams,
                               SizeType* positions, SizeType size,
                               SizeType index) noexcept
        {
            while (true)
            {
                const SizeType left = index * 2 + 1;
                if (left >= size) { break; }
                SizeType best = left;
                const SizeType right = left + 1;
                if (right < size &&
                    Less(values[right], streams[right],
                         values[left], streams[left]))
                {
                    best = right;
                }
                if (!Less(values[best], streams[best],
                          values[index], streams[index]))
                {
                    break;
                }
                Swap(values, streams, positions, index, best);
                index = best;
            }
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_MERGEKFAST_H
