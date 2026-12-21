// ============================================================================
//  ASL/Collections/LruIndexFast.h
//  整数键 LRU 索引：外部数组双向链表，O(1) 命中提升与容量淘汰
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  缓存索引、页表与句柄池常用固定容量 LRU 策略。标准实现需要哈希表加
//  链表节点分配；本文件面向 UInt32 键，在调用方提供的键与前驱/后继数组
//  中维护 MRU→LRU 链表，命中即移到表头，满容量时直接复用表尾槽位，
//  全部零动态分配。
// ============================================================================
#ifndef ASL_COLLECTIONS_LRUINDEXFAST_H
#define ASL_COLLECTIONS_LRUINDEXFAST_H

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>绑定外部数组的定长 UInt32 键 LRU 索引。</summary>
    class LruIndexFast final
    {
    public:
        /// <summary>无效键/无淘汰哨兵值。</summary>
        /// <returns>0xFFFFFFFF。</returns>
        [[nodiscard]] static constexpr UInt32 NoKey() noexcept
        {
            return 0xFFFFFFFFu;
        }

        /// <summary>构造未绑定的空索引。</summary>
        LruIndexFast() noexcept = default;

        /// <summary>绑定键与链表数组并清空。</summary>
        /// <param name="keys">UInt32 键数组。</param>
        /// <param name="prev">前驱下标数组。</param>
        /// <param name="next">后继下标数组。</param>
        /// <param name="capacity">最大缓存槽数。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt32* keys, Int32* prev, Int32* next,
                                  SizeType capacity) noexcept
        {
            if (keys == nullptr || prev == nullptr || next == nullptr ||
                capacity == 0)
            {
                return false;
            }
            keys_ = keys;
            prev_ = prev;
            next_ = next;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空索引并标记所有槽位空闲。</summary>
        void Clear() noexcept
        {
            if (keys_ == nullptr) { return; }
            for (SizeType i = 0; i < capacity_; ++i)
            {
                keys_[i] = NoKey();
                prev_[i] = -2;
                next_[i] = -2;
            }
            head_ = -1;
            tail_ = -1;
            count_ = 0;
        }

        /// <summary>当前缓存条目数。</summary>
        /// <returns>活动条目数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>缓存容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>查询键是否存在且不改变顺序。</summary>
        /// <param name="key">目标键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(UInt32 key) const noexcept
        {
            return FindNode(key) >= 0;
        }

        /// <summary>命中键时将其提升到 MRU。</summary>
        /// <param name="key">目标键。</param>
        /// <returns>存在并提升返回 true；未命中返回 false。</returns>
        [[nodiscard]] bool Touch(UInt32 key) noexcept
        {
            const Int32 node = FindNode(key);
            if (node < 0) { return false; }
            MoveToFront(node);
            return true;
        }

        /// <summary>插入或提升键，必要时淘汰 LRU 条目。</summary>
        /// <param name="key">目标键。</param>
        /// <param name="evicted">成功时写入被淘汰键；无淘汰为 NoKey()。</param>
        /// <returns>写入或提升的槽位下标；未绑定返回 -1。</returns>
        [[nodiscard]] Int32 InsertOrTouch(UInt32 key, UInt32& evicted) noexcept
        {
            evicted = NoKey();
            if (keys_ == nullptr) { return -1; }
            const Int32 existing = FindNode(key);
            if (existing >= 0)
            {
                MoveToFront(existing);
                return existing;
            }
            Int32 slot = -1;
            for (SizeType i = 0; i < capacity_; ++i)
            {
                if (prev_[i] == -2) { slot = static_cast<Int32>(i); break; }
            }
            if (slot < 0)
            {
                slot = tail_;
                if (slot < 0) { return -1; }
                evicted = keys_[slot];
                Detach(slot);
                --count_;
            }
            keys_[slot] = key;
            LinkFront(slot);
            ++count_;
            return slot;
        }

        /// <summary>读取最久未使用键。</summary>
        /// <param name="key">成功时写入键。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool LeastRecentKey(UInt32& key) const noexcept
        {
            if (tail_ < 0) { return false; }
            key = keys_[tail_];
            return true;
        }

        /// <summary>读取最近使用键。</summary>
        /// <param name="key">成功时写入键。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool MostRecentKey(UInt32& key) const noexcept
        {
            if (head_ < 0) { return false; }
            key = keys_[head_];
            return true;
        }

        /// <summary>按键删除条目。</summary>
        /// <param name="key">目标键。</param>
        /// <returns>找到并删除返回 true。</returns>
        [[nodiscard]] bool Remove(UInt32 key) noexcept
        {
            const Int32 node = FindNode(key);
            if (node < 0) { return false; }
            Detach(node);
            keys_[node] = NoKey();
            prev_[node] = -2;
            next_[node] = -2;
            --count_;
            return true;
        }

    private:
        [[nodiscard]] Int32 FindNode(UInt32 key) const noexcept
        {
            for (Int32 node = head_; node >= 0; node = next_[node])
            {
                if (keys_[node] == key) { return node; }
            }
            return -1;
        }

        void Detach(Int32 node) noexcept
        {
            const Int32 older = next_[node];
            const Int32 newer = prev_[node];
            if (newer >= 0) { next_[newer] = older; }
            else { head_ = older; }
            if (older >= 0) { prev_[older] = newer; }
            else { tail_ = newer; }
            prev_[node] = -1;
            next_[node] = -1;
        }

        void LinkFront(Int32 node) noexcept
        {
            prev_[node] = -1;
            next_[node] = head_;
            if (head_ >= 0) { prev_[head_] = node; }
            head_ = node;
            if (tail_ < 0) { tail_ = node; }
        }

        void MoveToFront(Int32 node) noexcept
        {
            if (node == head_) { return; }
            Detach(node);
            LinkFront(node);
        }

        UInt32* keys_ = nullptr;
        Int32* prev_ = nullptr;
        Int32* next_ = nullptr;
        SizeType capacity_ = 0;
        Int32 head_ = -1;
        Int32 tail_ = -1;
        SizeType count_ = 0;
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_LRUINDEXFAST_H
