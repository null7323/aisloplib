// ============================================================================
//  ASL/Collections/HashIndexFast.h
//  UInt64 → UInt32 开放寻址哈希索引：splitmix64 + 线性探测 + 墓碑重哈希
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  倒排索引、字符串驻留与对象 ID 映射经常需要把 64 位键映射到紧凑 32 位
//  编号，而通用字典的节点式分配缓存局部性较差。本文件使用连续槽数组、
//  2 的幂容量与位掩码取模，混合函数采用 splitmix64 最终器，查找/插入/删除
//  都在单条探测序列上完成；装载率超过 0.7 时自动扩容重哈希，墓碑在
//  重哈希时清除，避免探测链退化。
// ============================================================================
#ifndef ASL_COLLECTIONS_HASHINDEXFAST_H
#define ASL_COLLECTIONS_HASHINDEXFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Collections
{
    /// <summary>64 位键到 32 位值的开放寻址哈希索引。</summary>
    class HashIndexFast final
    {
    public:
        /// <summary>哈希槽：键、值与使用状态。</summary>
        struct Slot
        {
            /// <summary>键值（State 为 0 时无意义）。</summary>
            UInt64 Key = 0;
            /// <summary>映射到的 32 位值。</summary>
            UInt32 Value = 0;
            /// <summary>槽状态：0 空，1 占用，2 墓碑。</summary>
            UInt8 State = 0;
        };

        /// <summary>构造空索引。</summary>
        HashIndexFast() = default;

        /// <summary>splitmix64 混合函数。</summary>
        /// <param name="key">原始 64 位键。</param>
        /// <returns>雪崩混合后的 64 位哈希值。</returns>
        [[nodiscard]] static UInt64 Mix(UInt64 key) noexcept
        {
            key += 0x9E3779B97F4A7C15ull;
            key = (key ^ (key >> 30)) * 0xBF58476D1CE4E5B9ull;
            key = (key ^ (key >> 27)) * 0x94D049BB133111EBull;
            return key ^ (key >> 31);
        }

        /// <summary>当前映射条目数。</summary>
        /// <returns>有效键值对个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return size_; }

        /// <summary>当前槽数组容量（2 的幂）。</summary>
        /// <returns>槽个数；未分配时为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return slots_.Count(); }

        /// <summary>清空所有映射但保留容量。</summary>
        void Clear()
        {
            for (SizeType i = 0; i < slots_.Count(); ++i)
            {
                slots_[i].State = 0;
                slots_[i].Key = 0;
                slots_[i].Value = 0;
            }
            size_ = 0;
            tombstones_ = 0;
        }

        /// <summary>预留容量以容纳期望条目数，必要时原地重哈希。</summary>
        /// <param name="expectedCount">期望下界。</param>
        /// <returns>成功（含已足够）返回 true。</returns>
        bool Reserve(SizeType expectedCount)
        {
            SizeType capacity = 8;
            while (capacity * 7 / 10 < expectedCount) { capacity *= 2; }
            if (capacity <= slots_.Count()) { return true; }
            return Rehash(capacity);
        }

        /// <summary>插入新键；键已存在时失败且不覆盖。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">关联值。</param>
        /// <returns>插入成功返回 true；键已存在返回 false。</returns>
        bool Insert(UInt64 key, UInt32 value)
        {
            if (!EnsureCapacity()) { return false; }
            const SizeType mask = slots_.Count() - 1;
            SizeType index = static_cast<SizeType>(Mix(key)) & mask;
            SizeType firstTombstone = InvalidIndex;
            for (;;)
            {
                Slot& slot = slots_[index];
                if (slot.State == 0)
                {
                    if (firstTombstone != InvalidIndex)
                    {
                        --tombstones_;
                        Slot& target = slots_[firstTombstone];
                        target.Key = key;
                        target.Value = value;
                        target.State = 1;
                    }
                    else
                    {
                        slot.Key = key;
                        slot.Value = value;
                        slot.State = 1;
                    }
                    ++size_;
                    return true;
                }
                if (slot.State == 2)
                {
                    if (firstTombstone == InvalidIndex) { firstTombstone = index; }
                }
                else if (slot.Key == key)
                {
                    return false;
                }
                index = (index + 1) & mask;
            }
        }

        /// <summary>写入键值：键存在时覆盖值，不存在时插入。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">新值。</param>
        /// <returns>创建了新条目返回 true，覆盖已有条目返回 false。</returns>
        bool Set(UInt64 key, UInt32 value)
        {
            if (!EnsureCapacity()) { return false; }
            const SizeType mask = slots_.Count() - 1;
            SizeType index = static_cast<SizeType>(Mix(key)) & mask;
            SizeType firstTombstone = InvalidIndex;
            for (;;)
            {
                Slot& slot = slots_[index];
                if (slot.State == 0)
                {
                    if (firstTombstone != InvalidIndex)
                    {
                        --tombstones_;
                        Slot& target = slots_[firstTombstone];
                        target.Key = key;
                        target.Value = value;
                        target.State = 1;
                    }
                    else
                    {
                        slot.Key = key;
                        slot.Value = value;
                        slot.State = 1;
                    }
                    ++size_;
                    return true;
                }
                if (slot.State == 2)
                {
                    if (firstTombstone == InvalidIndex) { firstTombstone = index; }
                }
                else if (slot.Key == key)
                {
                    slot.Value = value;
                    return false;
                }
                index = (index + 1) & mask;
            }
        }

        /// <summary>按键查找关联值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">命中时写入关联值，未命中保持不变。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool Find(UInt64 key, UInt32& value) const noexcept
        {
            if (slots_.IsEmpty()) { return false; }
            const SizeType mask = slots_.Count() - 1;
            SizeType index = static_cast<SizeType>(Mix(key)) & mask;
            for (SizeType probe = 0; probe < slots_.Count(); ++probe)
            {
                const Slot& slot = slots_[index];
                if (slot.State == 0) { return false; }
                if (slot.State == 1 && slot.Key == key)
                {
                    value = slot.Value;
                    return true;
                }
                index = (index + 1) & mask;
            }
            return false;
        }

        /// <summary>按键删除条目（写入墓碑）。</summary>
        /// <param name="key">键。</param>
        /// <returns>键存在并删除返回 true；不存在返回 false。</returns>
        bool Erase(UInt64 key) noexcept
        {
            if (slots_.IsEmpty()) { return false; }
            const SizeType mask = slots_.Count() - 1;
            SizeType index = static_cast<SizeType>(Mix(key)) & mask;
            for (SizeType probe = 0; probe < slots_.Count(); ++probe)
            {
                Slot& slot = slots_[index];
                if (slot.State == 0) { return false; }
                if (slot.State == 1 && slot.Key == key)
                {
                    slot.State = 2;
                    --size_;
                    ++tombstones_;
                    return true;
                }
                index = (index + 1) & mask;
            }
            return false;
        }

        /// <summary>只读访问槽数组（用于遍历或诊断）。</summary>
        /// <returns>槽列表常量引用。</returns>
        [[nodiscard]] const List<Slot>& Slots() const noexcept { return slots_; }

    private:
        bool EnsureCapacity()
        {
            const SizeType capacity = slots_.Count();
            if (capacity == 0) { return Rehash(8); }
            if ((size_ + tombstones_ + 1) * 10 >= capacity * 7)
            {
                SizeType next = capacity;
                if (size_ * 10 >= capacity * 5 || tombstones_ > size_)
                {
                    next = capacity < 8 ? 8 : capacity * 2;
                    if (size_ * 10 < capacity * 5 && next == capacity)
                    {
                        next = capacity * 2;
                    }
                }
                else
                {
                    next = capacity * 2;
                }
                return Rehash(next);
            }
            return true;
        }

        bool Rehash(SizeType newCapacity)
        {
            List<Slot> fresh;
            fresh.Resize(newCapacity);
            for (SizeType i = 0; i < slots_.Count(); ++i)
            {
                const Slot& old = slots_[i];
                if (old.State != 1) { continue; }
                const SizeType mask = newCapacity - 1;
                SizeType index = static_cast<SizeType>(Mix(old.Key)) & mask;
                while (fresh[index].State == 1)
                {
                    index = (index + 1) & mask;
                }
                fresh[index] = old;
            }
            slots_ = std::move(fresh);
            tombstones_ = 0;
            return true;
        }

        List<Slot> slots_;
        SizeType size_ = 0;
        SizeType tombstones_ = 0;
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_HASHINDEXFAST_H
