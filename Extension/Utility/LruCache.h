#pragma once

// ============================================================================
//  Extension/LruCache.h
//  LruCache<TKey, TValue> —— LRU（最近最少使用）缓存
//
//  语义
//  --------------------------------------------------------------------------
//    * 容量固定；Put 已存在的键 = 更新值 + 提到最新，不触发淘汰
//    * Put 新键且已满 = 先淘汰链表尾部的最旧条目（可带回调），再插入
//    * TryGet 命中会把条目提到最新；Peek 只读、不影响顺序
//    * 命中 / 未命中分别计数，便于调容量
//
//  实现
//  --------------------------------------------------------------------------
//    * 手写侵入式双向链表 + Dictionary<TKey, Node*>：
//      访问 / 插入 / 淘汰全部 O(1)，且条目被提序时 **值不会被拷贝或搬移**
//      （这点比 "LinkedList + Dictionary<迭代器>" 的组合干净）
//    * 节点由缓存自身 new/delete（经由 ASL 分配器），容量为 0 时不存任何东西
// ============================================================================

#include "../../ASL/Collections/Dictionary.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Core/Utility.h"
#include "../../ASL/Memory/Allocator.h"
#include "../../ASL/Memory/Memory.h"
#include "../../ASL/Runtime/Exceptions.h"

#include <utility>

namespace ASL::Utility
{
    template <typename TKey, typename TValue, typename THash = ASL::Hash<TKey>, typename TEqual = ASL::EqualTo<TKey>>
    /// <summary>线程不安全的 LRU 缓存：容量满时淘汰最久未使用项。</summary>
    class LruCache final
    {
    private:
        struct Node
        {
            /// <summary>更常用的相邻节点；头节点的 previous 为 nullptr。</summary>
            Node* previous;
            /// <summary>更少用的相邻节点；尾节点的 next 为 nullptr。</summary>
            Node* next;
            /// <summary>缓存的键。</summary>
            TKey key;
            /// <summary>缓存的值。</summary>
            TValue value;

            /// <summary>用键与值构造节点。</summary>
            /// <param name="k">键。</param>
            /// <param name="v">值。</param>
            Node(TKey&& k, const TValue& v)
                : previous(nullptr)
                , next(nullptr)
                , key(std::move(k))
                , value(v)
            {}

            /// <summary>用键与值构造节点（值移动版）。</summary>
            /// <param name="k">键。</param>
            /// <param name="v">值。</param>
            Node(TKey&& k, TValue&& v)
                : previous(nullptr)
                , next(nullptr)
                , key(std::move(k))
                , value(std::move(v))
            {}
        };

        using NodeAllocator = ASL::Memory::RebindAllocator<ASL::Memory::DefaultAllocator<Node>, Node>;
        using NodeTraits = ASL::Memory::AllocatorTraits<NodeAllocator>;
        using Index = ASL::Collections::Dictionary<TKey, Node*, THash, TEqual>;

        /// <summary>容量上限（条目数）。</summary>
        SizeType capacity;
        /// <summary>当前条目数。</summary>
        SizeType entryCount;
        /// <summary>最新端（链表头）。</summary>
        Node* headNode;
        /// <summary>最旧端（链表尾，淘汰从这里发生）。</summary>
        Node* tailNode;
        /// <summary>键 → 节点索引。</summary>
        Index index;
        /// <summary>命中次数。</summary>
        UInt64 hitCount;
        /// <summary>未命中次数。</summary>
        UInt64 missCount;
        /// <summary>淘汰回调（可为 nullptr）。</summary>
        void (*onEvict)(const TKey&, const TValue&);

        /// <summary>把节点摘下但不销毁。</summary>
        /// <param name="node">待摘除的节点。</param>
        void Unlink(Node* node) noexcept
        {
            if (node->previous != nullptr)
            {
                node->previous->next = node->next;
            }
            else
            {
                headNode = node->next;
            }
            if (node->next != nullptr)
            {
                node->next->previous = node->previous;
            }
            else
            {
                tailNode = node->previous;
            }
            node->previous = nullptr;
            node->next = nullptr;
        }

        /// <summary>把节点挂到链表头。</summary>
        /// <param name="node">待挂入的节点。</param>
        void LinkFront(Node* node) noexcept
        {
            node->previous = nullptr;
            node->next = headNode;
            if (headNode != nullptr)
            {
                headNode->previous = node;
            }
            headNode = node;
            if (tailNode == nullptr)
            {
                tailNode = node;
            }
        }

        /// <summary>销毁并淘汰一个节点（含回调与索引清理）。</summary>
        /// <param name="node">待淘汰的节点。</param>
        void EvictNode(Node* node)
        {
            Unlink(node);
            if (onEvict != nullptr)
            {
                onEvict(node->key, node->value);
            }
            (void)index.Remove(node->key);
            NodeTraits::Destroy(node);
            NodeTraits::Deallocate(node, 1);
            --entryCount;
        }

        /// <summary>容量收缩时把最旧条目逐出，直到条目数不超过新容量。</summary>
        /// <param name="newCapacity">新容量。</param>
        void TrimTo(SizeType newCapacity)
        {
            while (entryCount > newCapacity && tailNode != nullptr)
            {
                EvictNode(tailNode);
            }
        }

    public:
        /// <summary>构造指定容量的缓存。</summary>
        /// <param name="maxEntries">容量上限；0 会被收成 1（容量 0 的缓存没有意义）。</param>
        explicit LruCache(SizeType maxEntries)
            : capacity(maxEntries < 1 ? 1u : maxEntries)
            , entryCount(0)
            , headNode(nullptr)
            , tailNode(nullptr)
            , index()
            , hitCount(0)
            , missCount(0)
            , onEvict(nullptr)
        {}

        /// <summary>析构并释放所有条目。</summary>
        ~LruCache() noexcept
        {
            Clear();
        }

        /// <summary>不可拷贝（节点与索引的强所有权）。</summary>
        LruCache(const LruCache&) = delete;

        /// <summary>不可拷贝赋值。</summary>
        LruCache& operator=(const LruCache&) = delete;

        /// <summary>查询当前条目数。</summary>
        /// <returns>条目数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entryCount;
        }

        /// <summary>查询是否为空。</summary>
        /// <returns>为空时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return entryCount == 0;
        }

        /// <summary>查询容量上限。</summary>
        /// <returns>容量上限。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacity;
        }

        /// <summary>调整容量上限；缩小时立刻淘汰最旧条目。</summary>
        /// <param name="maxEntries">新容量；0 会被收成 1。</param>
        void SetCapacity(SizeType maxEntries)
        {
            capacity = maxEntries < 1 ? 1u : maxEntries;
            TrimTo(capacity);
        }

        /// <summary>设置淘汰回调；淘汰（含 Clear 与析构之外的缩容路径）时触发。</summary>
        /// <param name="handler">回调函数指针；传 nullptr 表示取消。</param>
        void SetEvictionHandler(void (*handler)(const TKey&, const TValue&)) noexcept
        {
            onEvict = handler;
        }

        /// <summary>读取并提序（命中 = 最新）。</summary>
        /// <param name="key">键。</param>
        /// <param name="out">输出值（拷贝）。</param>
        /// <returns>命中时 true。</returns>
        bool TryGet(const TKey& key, TValue& out)
        {
            Node* const* slot = index.TryGetValue(key);
            if (slot == nullptr)
            {
                ++missCount;
                return false;
            }
            Node* node = *slot;
            if (node != headNode)
            {
                Unlink(node);
                LinkFront(node);
            }
            ++hitCount;
            out = node->value;
            return true;
        }

        /// <summary>只读查看，不影响顺序，也不计入命中 / 未命中。</summary>
        /// <param name="key">键。</param>
        /// <returns>指向值的指针；未命中返回 nullptr。</returns>
        [[nodiscard]] const TValue* Peek(const TKey& key) const
        {
            Node* const* slot = index.TryGetValue(key);
            return slot == nullptr ? nullptr : &((*slot)->value);
        }

        /// <summary>插入或更新；新键且已满时先淘汰最旧条目。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        void Put(const TKey& key, const TValue& value)
        {
            Node* const* slot = index.TryGetValue(key);
            if (slot != nullptr)
            {
                Node* node = *slot;
                node->value = value;
                if (node != headNode)
                {
                    Unlink(node);
                    LinkFront(node);
                }
                return;
            }
            if (entryCount >= capacity && tailNode != nullptr)
            {
                EvictNode(tailNode);
            }
            Node* node = NodeTraits::Allocate(1);
            if (node == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            NodeTraits::Construct(node, TKey(key), value);
            LinkFront(node);
            index.SetItem(key, node);
            ++entryCount;
        }

        /// <summary>插入或更新（键与值都移动版）。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        void Put(TKey&& key, TValue&& value)
        {
            Node* const* slot = index.TryGetValue(key);
            if (slot != nullptr)
            {
                Node* node = *slot;
                node->value = std::move(value);
                if (node != headNode)
                {
                    Unlink(node);
                    LinkFront(node);
                }
                return;
            }
            if (entryCount >= capacity && tailNode != nullptr)
            {
                EvictNode(tailNode);
            }
            Node* node = NodeTraits::Allocate(1);
            if (node == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            NodeTraits::Construct(node, std::move(key), std::move(value));
            LinkFront(node);
            index.SetItem(node->key, node);
            ++entryCount;
        }

        /// <summary>移除指定键。</summary>
        /// <param name="key">键。</param>
        /// <returns>键存在时 true。</returns>
        bool Remove(const TKey& key)
        {
            Node* const* slot = index.TryGetValue(key);
            if (slot == nullptr)
            {
                return false;
            }
            EvictNode(*slot);
            return true;
        }

        /// <summary>清空全部条目（逐个走淘汰回调）。</summary>
        void Clear()
        {
            Node* current = headNode;
            while (current != nullptr)
            {
                Node* next = current->next;
                if (onEvict != nullptr)
                {
                    onEvict(current->key, current->value);
                }
                NodeTraits::Destroy(current);
                NodeTraits::Deallocate(current, 1);
                current = next;
            }
            headNode = nullptr;
            tailNode = nullptr;
            entryCount = 0;
            index.Clear();
        }

        /// <summary>命中次数（自构造起累计）。</summary>
        /// <returns>命中次数。</returns>
        [[nodiscard]] UInt64 HitCount() const noexcept
        {
            return hitCount;
        }

        /// <summary>未命中次数（自构造起累计）。</summary>
        /// <returns>未命中次数。</returns>
        [[nodiscard]] UInt64 MissCount() const noexcept
        {
            return missCount;
        }
    };
}
