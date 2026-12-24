// ASL/Collections/IndexPoolKernels.h
// 空闲索引池复用内核
#ifndef ASL_COLLECTIONS_INDEXPOOLKERNELS_H
#define ASL_COLLECTIONS_INDEXPOOLKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>空闲索引池复用内核内核。</summary>
    class IndexPoolKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IndexPoolKernels() = delete;
        /// <summary>优先复用回收槽位，否则分配新索引。</summary>
        /// <param name="freeList">空闲栈数组。</param>
        /// <param name="freeCount">空闲数量。</param>
        /// <param name="nextFresh">下一个新索引。</param>
        /// <param name="index">输出索引。</param>
        /// <returns>有可用索引返回 true。</returns>
        [[nodiscard]] static bool Acquire(UInt32* freeList, SizeType& freeCount, UInt32& nextFresh, UInt32& index) noexcept
        {
            if (freeCount > 0)
            {
                index = freeList[--freeCount];
                return true;
            }
            if (nextFresh == 0xFFFFFFFFu) { return false; }
            index = nextFresh++;
            return true;
        }
        /// <summary>回收索引到空闲栈。</summary>
        /// <param name="freeList">空闲栈数组。</param>
        /// <param name="freeCount">空闲数量。</param>
        /// <param name="capacity">空闲栈容量。</param>
        /// <param name="index">待回收索引。</param>
        /// <returns>空闲栈未满返回 true。</returns>
        static bool Release(UInt32* freeList, SizeType& freeCount, SizeType capacity, UInt32 index) noexcept
        {
            if (freeCount >= capacity) { return false; }
            freeList[freeCount++] = index;
            return true;
        }
        /// <summary>计算当前存活索引数。</summary>
        /// <param name="nextFresh">下一个新索引。</param>
        /// <param name="freeCount">空闲数量。</param>
        /// <returns>存活数量。</returns>
        [[nodiscard]] static SizeType LiveCount(UInt32 nextFresh, SizeType freeCount) noexcept
        {
            return (nextFresh > freeCount) ? static_cast<SizeType>(nextFresh - freeCount) : 0;
        }
    };
}
#endif  // ASL_COLLECTIONS_INDEXPOOLKERNELS_H
