// ============================================================================
//  ASL/Collections/FreeIndexPool.h
//  整数索引池：预置 0..capacity-1，O(1) 分配/释放并防重复释放
// ============================================================================
#ifndef ASL_COLLECTIONS_FREEINDEXPOOL_H
#define ASL_COLLECTIONS_FREEINDEXPOOL_H

#include "../Core/Types.h"
#include "List.h"

namespace ASL::Collections
{
    /// <summary>定容整数索引分配池。</summary>
    class FreeIndexPool final
    {
    public:
        /// <summary>构造空池。</summary>
        FreeIndexPool() = default;

        /// <summary>初始化并重置全部索引为空闲。</summary>
        /// <param name="capacity">索引总数。</param>
        void Initialize(SizeType capacity)
        {
            capacity_ = capacity;
            used_.Clear();
            free_.Clear();
            for (SizeType i = 0; i < capacity; ++i)
            {
                used_.PushBack(0);
                free_.PushBack(static_cast<Int32>(capacity - 1 - i));
            }
        }

        /// <summary>分配一个空闲索引。</summary>
        /// <returns>索引；池满返回 -1。</returns>
        [[nodiscard]] Int32 Allocate()
        {
            if (free_.IsEmpty()) { return -1; }
            const Int32 index = free_[free_.Count() - 1];
            free_.RemoveAt(free_.Count() - 1);
            used_[static_cast<SizeType>(index)] = 1;
            return index;
        }

        /// <summary>释放已分配索引。</summary>
        /// <param name="index">索引。</param>
        /// <returns>成功释放返回 true；未分配或越界返回 false。</returns>
        [[nodiscard]] bool Release(Int32 index)
        {
            if (index < 0) { return false; }
            const SizeType position = static_cast<SizeType>(index);
            if (position >= capacity_ || used_[position] == 0) { return false; }
            used_[position] = 0;
            free_.PushBack(index);
            return true;
        }

        /// <summary>总容量。</summary>
        /// <returns>索引总数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>已分配数量。</summary>
        /// <returns>使用中索引数。</returns>
        [[nodiscard]] SizeType Used() const noexcept { return capacity_ - free_.Count(); }

        /// <summary>空闲数量。</summary>
        /// <returns>可分配索引数。</returns>
        [[nodiscard]] SizeType Free() const noexcept { return free_.Count(); }

    private:
        SizeType capacity_ = 0;
        List<UInt8> used_;
        List<Int32> free_;
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_FREEINDEXPOOL_H
