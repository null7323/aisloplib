#pragma once

// ============================================================================
//  Extension/Utility/LfuCache.h
//  LfuCache<TKey, TValue> —— LFU（最不经常使用）缓存
//
//  与 LruCache 的分工
//  --------------------------------------------------------------------------
//    LruCache  按「最近访问时间」淘汰，适合时间局部性强的负载；
//    LfuCache  按「累计访问次数」淘汰，能保住长期高频热点，
//              一次扫描式批量访问不会把热点全部冲掉。
//    同频次内部仍按 LRU 排序，避免同时进入的条目随机淘汰。
//
//  语义
//  --------------------------------------------------------------------------
//    * TryGet 命中 -> frequency + 1；Peek 只读、不影响频次；
//    * Put 已存在的键 = 更新值 + 提频，不触发淘汰；
//    * Put 新键且已满 = 淘汰「最小频次桶」里最久未用的那个；
//    * 频次单调递增，不衰减（需要抗历史偏置请周期性 Clear 或重建）；
//    * 命中 / 未命中 / 淘汰分别计数，Frequency(key) 可观察确定性行为。
//
//  实现
//  --------------------------------------------------------------------------
//    * Dictionary<Key, Node*> 做 O(1) 索引；
//    * Dictionary<UInt64, Bucket> 把同频次节点串成侵入式双向链表，
//      桶头是最新、桶尾是最久未用；
//    * 访问 / 插入 / 淘汰全部 O(1) 均摊，条目提频时值不拷贝也不搬移；
//    * 容量为 0 时不存任何东西；节点由缓存自身分配与释放。
// ============================================================================

#include "../../ASL/Collections/Dictionary.h"
#include "../../ASL/Core/Types.h"

#include <utility>

namespace ASL::Utility
{
    /// <summary>最不经常使用缓存（同频次内 LRU）。</summary>
    template <typename TKey, typename TValue,
              typename THash = ASL::Hash<TKey>,
              typename TEqual = ASL::EqualTo<TKey>>
    class LfuCache final
    {
    public:
        /// <summary>淘汰回调：键值被移出缓存时调用。</summary>
        using EvictionHandler = void (*)(const TKey&, const TValue&);

    private:
        struct Node final
        {
            TKey key;
            TValue value;
            UInt64 frequency;
            Node* previous;
            Node* next;

            Node(const TKey& k, const TValue& v)
                : key(k), value(v), frequency(1), previous(nullptr), next(nullptr)
            {}

            Node(TKey&& k, TValue&& v)
                : key(std::move(k)), value(std::move(v)),
                  frequency(1), previous(nullptr), next(nullptr)
            {}
        };

        struct Bucket final
        {
            Node* head = nullptr;
            Node* tail = nullptr;
            SizeType count = 0;
        };

        using Index = Collections::Dictionary<TKey, Node*, THash, TEqual>;
        using Buckets = Collections::Dictionary<UInt64, Bucket>;

        Index index;
        Buckets buckets;
        SizeType capacity = 0;
        UInt64 minimumFrequency = 0;
        UInt64 hitCount = 0;
        UInt64 missCount = 0;
        UInt64 evictionCount = 0;
        EvictionHandler evictionHandler = nullptr;

        static void LinkFront(Bucket& bucket, Node* node) noexcept
        {
            node->previous = nullptr;
            node->next = bucket.head;
            if (bucket.head != nullptr)
            {
                bucket.head->previous = node;
            }
            bucket.head = node;
            if (bucket.tail == nullptr)
            {
                bucket.tail = node;
            }
            ++bucket.count;
        }

        static void Unlink(Bucket& bucket, Node* node) noexcept
        {
            if (node->previous != nullptr)
            {
                node->previous->next = node->next;
            }
            else
            {
                bucket.head = node->next;
            }
            if (node->next != nullptr)
            {
                node->next->previous = node->previous;
            }
            else
            {
                bucket.tail = node->previous;
            }
            node->previous = nullptr;
            node->next = nullptr;
            if (bucket.count > 0)
            {
                --bucket.count;
            }
        }

        void Touch(Node* node)
        {
            const UInt64 oldFrequency = node->frequency;
            const bool wasMinimum = oldFrequency == minimumFrequency;
            bool oldBucketEmpty = true;
            Bucket* oldBucket = buckets.TryGetValue(oldFrequency);
            if (oldBucket != nullptr)
            {
                Unlink(*oldBucket, node);
                oldBucketEmpty = oldBucket->count == 0;
                if (oldBucketEmpty)
                {
                    buckets.Remove(oldFrequency);   // 此后 oldBucket 失效，不能再用
                }
            }

            node->frequency = oldFrequency + 1;
            Bucket& newBucket = buckets[node->frequency];
            LinkFront(newBucket, node);
            if (wasMinimum && oldBucketEmpty)
            {
                minimumFrequency = node->frequency;
            }
        }

        void EvictLeastFrequent()
        {
            if (index.Count() == 0)
            {
                return;
            }
            // 跳过空频次桶；频次单调，minimumFrequency 只会前进
            for (;;)
            {
                if (buckets.Count() == 0)
                {
                    return;   // 防御：索引与桶不一致时不死循环
                }
                Bucket* bucket = buckets.TryGetValue(minimumFrequency);
                if (bucket != nullptr && bucket->count != 0)
                {
                    break;
                }
                if (bucket != nullptr)
                {
                    buckets.Remove(minimumFrequency);
                }
                ++minimumFrequency;
                if (minimumFrequency == 0)
                {
                    return;
                }
            }

            Bucket& bucket = buckets[minimumFrequency];
            Node* victim = bucket.tail;
            if (victim == nullptr)
            {
                return;
            }
            if (evictionHandler != nullptr)
            {
                evictionHandler(victim->key, victim->value);
            }
            Unlink(bucket, victim);
            index.Remove(victim->key);
            delete victim;
            ++evictionCount;
        }

        void DestroyAll() noexcept
        {
            // 桶里的节点与 index 完全对应，遍历 index 逐个释放
            for (auto it = index.Begin(); it != index.End(); ++it)
            {
                delete it->Second;
            }
            index.Clear();
            buckets.Clear();
            minimumFrequency = 0;
        }

    public:
        /// <summary>构造 LFU 缓存；maxEntries 为 0 表示不限制容量。</summary>
        explicit LfuCache(SizeType maxEntries = 0) : capacity(maxEntries) {}

        /// <summary>拷贝构造（禁止）。</summary>
        LfuCache(const LfuCache&) = delete;
        /// <summary>拷贝赋值（禁止）。</summary>
        LfuCache& operator=(const LfuCache&) = delete;

        /// <summary>析构：释放全部节点。</summary>
        ~LfuCache()
        {
            DestroyAll();
        }

        /// <summary>当前条目数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return index.Count(); }
        /// <summary>是否为空。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept { return index.Count() == 0; }
        /// <summary>容量上限。</summary>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity; }
        /// <summary>命中次数。</summary>
        [[nodiscard]] UInt64 HitCount() const noexcept { return hitCount; }
        /// <summary>未命中次数。</summary>
        [[nodiscard]] UInt64 MissCount() const noexcept { return missCount; }
        /// <summary>淘汰次数。</summary>
        [[nodiscard]] UInt64 EvictionCount() const noexcept { return evictionCount; }

        /// <summary>设置淘汰回调。</summary>
        void SetEvictionHandler(EvictionHandler handler) noexcept
        {
            evictionHandler = handler;
        }

        /// <summary>调整容量；缩小时立即淘汰多余条目。</summary>
        void SetCapacity(SizeType maxEntries)
        {
            capacity = maxEntries;
            while (index.Count() > capacity)
            {
                EvictLeastFrequent();
            }
        }

        /// <summary>命中则写回并提频。</summary>
        bool TryGet(const TKey& key, TValue& out)
        {
            Node** slot = index.TryGetValue(key);
            if (slot == nullptr || *slot == nullptr)
            {
                ++missCount;
                return false;
            }
            ++hitCount;
            Touch(*slot);
            out = (*slot)->value;
            return true;
        }

        /// <summary>只读访问，不影响频次与计数。</summary>
        [[nodiscard]] const TValue* Peek(const TKey& key) const
        {
            Node* const* slot = index.TryGetValue(key);
            return (slot == nullptr || *slot == nullptr) ? nullptr : &(*slot)->value;
        }

        /// <summary>键的当前访问频次；不存在返回 0。</summary>
        [[nodiscard]] UInt64 Frequency(const TKey& key) const noexcept
        {
            Node* const* slot = index.TryGetValue(key);
            return (slot == nullptr || *slot == nullptr) ? 0 : (*slot)->frequency;
        }

        /// <summary>插入或更新键值（拷贝版本）。</summary>
        void Put(const TKey& key, const TValue& value)
        {
            if (capacity == 0)
            {
                return;
            }
            Node** slot = index.TryGetValue(key);
            if (slot != nullptr && *slot != nullptr)
            {
                (*slot)->value = value;
                Touch(*slot);
                return;
            }
            if (index.Count() >= capacity)
            {
                EvictLeastFrequent();
            }
            Node* node = new Node(key, value);
            index.SetItem(key, node);
            Bucket& bucket = buckets[1];
            LinkFront(bucket, node);
            minimumFrequency = 1;
        }

        /// <summary>插入或更新键值（移动版本）。</summary>
        void Put(TKey&& key, TValue&& value)
        {
            if (capacity == 0)
            {
                return;
            }
            Node** slot = index.TryGetValue(key);
            if (slot != nullptr && *slot != nullptr)
            {
                (*slot)->value = std::move(value);
                Touch(*slot);
                return;
            }
            if (index.Count() >= capacity)
            {
                EvictLeastFrequent();
            }
            Node* node = new Node(std::move(key), std::move(value));
            index.SetItem(node->key, node);
            Bucket& bucket = buckets[1];
            LinkFront(bucket, node);
            minimumFrequency = 1;
        }

        /// <summary>删除键并返回是否存在。</summary>
        bool Remove(const TKey& key)
        {
            Node** slot = index.TryGetValue(key);
            if (slot == nullptr || *slot == nullptr)
            {
                return false;
            }
            Node* node = *slot;
            Bucket* bucket = buckets.TryGetValue(node->frequency);
            if (bucket != nullptr)
            {
                Unlink(*bucket, node);
                if (bucket->count == 0)
                {
                    buckets.Remove(node->frequency);
                }
            }
            index.Remove(key);
            delete node;
            return true;
        }

        /// <summary>清空全部条目并重置统计。</summary>
        void Clear() noexcept
        {
            DestroyAll();
        }
    };
}
