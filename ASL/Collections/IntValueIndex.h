// ASL/Collections/IntValueIndex.h
// 整数键到整数值的索引（哈希加速，保持插入顺序）
#ifndef ASL_COLLECTIONS_INTVALUEINDEX_H
#define ASL_COLLECTIONS_INTVALUEINDEX_H
#include "../Core/Types.h"
#include "List.h"
#include <vector>
namespace ASL::Collections
{
    /// <summary>整数键值索引（期望 O(1) 查询，保持插入顺序）。</summary>
    class IntValueIndex final
    {
    public:
        /// <summary>设置键值（存在则覆盖）。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>新建返回 true，覆盖返回 false。</returns>
        [[nodiscard]] bool Set(Int32 key, Int32 value)
        {
            const SizeType pos = Find(key);
            if (pos != InvalidIndex) { values_[pos] = value; return false; }
            if (buckets_.empty() ||
                (keys_.Count() + 1) * 10 > buckets_.size() * 7)
            {
                Rehash(buckets_.empty() ? 16 : buckets_.size() * 2);
            }
            const SizeType mask = buckets_.size() - 1;
            SizeType slot = HashKey(key) & mask;
            while (buckets_[slot] != 0) { slot = (slot + 1) & mask; }
            keys_.PushBack(key);
            values_.PushBack(value);
            buckets_[slot] = keys_.Count();
            return true;
        }
        /// <summary>按键查询值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">输出值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Get(Int32 key, Int32& value) const noexcept
        {
            const SizeType pos = Find(key);
            if (pos == InvalidIndex) { return false; }
            value = values_[pos];
            return true;
        }
        /// <summary>按键删除。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在并删除返回 true。</returns>
        [[nodiscard]] bool Remove(Int32 key)
        {
            const SizeType pos = Find(key);
            if (pos == InvalidIndex) { return false; }
            keys_.RemoveAt(pos);
            values_.RemoveAt(pos);
            Rehash(buckets_.empty() ? 16 : buckets_.size());
            return true;
        }
        /// <summary>键值对数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return keys_.Count(); }
        /// <summary>清空索引。</summary>
        void Clear() noexcept { keys_.Clear(); values_.Clear(); buckets_.clear(); }
    private:
        /// <summary>32 位整数键的混洗哈希。</summary>
        /// <param name="key">输入键。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static SizeType HashKey(Int32 key) noexcept
        {
            UInt64 x = static_cast<UInt32>(key);
            x ^= x >> 16;
            x *= 0x7FEB352Du;
            x ^= x >> 15;
            x *= 0x846CA68Bu;
            x ^= x >> 16;
            return static_cast<SizeType>(x);
        }
        /// <summary>重建键到下标 + 1 的开放寻址表。</summary>
        /// <param name="capacity">新容量（2 的幂）。</param>
        void Rehash(SizeType capacity)
        {
            buckets_.assign(capacity, 0);
            const SizeType mask = capacity - 1;
            for (SizeType i = 0; i < keys_.Count(); ++i)
            {
                SizeType slot = HashKey(keys_[i]) & mask;
                while (buckets_[slot] != 0) { slot = (slot + 1) & mask; }
                buckets_[slot] = i + 1;
            }
        }
        /// <summary>哈希查找键下标。</summary>
        /// <param name="key">键。</param>
        /// <returns>下标或 InvalidIndex。</returns>
        [[nodiscard]] SizeType Find(Int32 key) const noexcept
        {
            if (keys_.Count() == 0 || buckets_.empty()) { return InvalidIndex; }
            const SizeType mask = buckets_.size() - 1;
            SizeType slot = HashKey(key) & mask;
            while (buckets_[slot] != 0)
            {
                const SizeType index = buckets_[slot] - 1;
                if (keys_[index] == key) { return index; }
                slot = (slot + 1) & mask;
            }
            return InvalidIndex;
        }
        List<Int32> keys_;
        List<Int32> values_;
        std::vector<SizeType> buckets_;
    };
}
#endif  // ASL_COLLECTIONS_INTVALUEINDEX_H
