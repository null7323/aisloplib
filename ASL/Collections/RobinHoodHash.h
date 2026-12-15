#pragma once

// ============================================================================
//  ASL/Collections/RobinHoodHash.h
//  罗宾汉开放地址哈希表：线性探测 + 探测距离均衡，O(1) 均摊查找
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Dictionary / HashSet 用开放地址或链地址；Collections/LinkedHashMap.h 用
//  std::unordered_map。罗宾汉哈希是开放地址的一种变体：插入时若当前位置元素
//  的探测距离更短，就把它"换出去"继续探测，使各元素的探测距离趋于均衡，
//  从而降低最坏查找长度、提高缓存局部性。它不需要额外指针或桶链，适合
//  内存敏感、查找密集的场景。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 容量取 2 的幂，用掩码取模；每个槽记录 (键, 值, 探测距离)；
//  * 插入：探测中若当前槽的探测距离小于新元素的探测距离，则交换二者继续；
//  * 查找：探测距离一旦小于当前查询距离即可提前判定"不存在"（罗宾汉性质）；
//  * 删除：用"向后移位"（backshift）填补空洞，保持探测链完整，无需墓碑。
//  * 负载因子超过 3/4 时扩容并整体重插。
//
//  边界
//  --------------------------------------------------------------------------
//  键需可哈希、可相等比较；空表查找返回 false；Remove 不存在的键返回 false。
// ============================================================================

#include "../Core/Hash.h"
#include "../Core/Types.h"

#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    /// <summary>罗宾汉哈希的默认哈希器：优先 GetHashCode，否则退回 ASL::Hash。</summary>
    /// <typeparam name="TKey">键类型。</typeparam>
    template <typename TKey>
    struct RobinHoodKeyHash
    {
        /// <summary>计算键的哈希值。</summary>
        /// <param name="key">键。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] SizeType operator()(const TKey& key) const noexcept
        {
            if constexpr (requires { { key.GetHashCode() } -> std::convertible_to<SizeType>; })
            {
                return static_cast<SizeType>(key.GetHashCode());
            }
            else
            {
                return static_cast<SizeType>(ASL::Hash<TKey>()(key));
            }
        }
    };

    /// <summary>罗宾汉开放地址哈希表。</summary>
    /// <typeparam name="TKey">键类型。</typeparam>
    /// <typeparam name="TValue">值类型。</typeparam>
    /// <typeparam name="THash">哈希器，默认自动适配 GetHashCode / ASL::Hash。</typeparam>
    template <typename TKey, typename TValue, typename THash = RobinHoodKeyHash<TKey>>
    class RobinHoodHash final
    {
    private:
        /// <summary>哈希槽。</summary>
        struct Slot
        {
            /// <summary>键。</summary>
            TKey Key{};
            /// <summary>值。</summary>
            TValue Value{};
            /// <summary>是否被占用。</summary>
            bool Occupied = false;
            /// <summary>探测距离（理想槽到当前槽的步数）。</summary>
            SizeType ProbeDistance = 0;
        };

        /// <summary>槽数组，容量为 2 的幂。</summary>
        std::vector<Slot> slots_;
        /// <summary>已存键值对数量。</summary>
        SizeType count_ = 0;
        /// <summary>哈希器。</summary>
        THash hash_{};

        /// <summary>取掩码（容量-1）。</summary>
        /// <returns>掩码。</returns>
        [[nodiscard]] SizeType Mask() const noexcept
        {
            return slots_.size() - 1;
        }

        /// <summary>扩容到指定容量并重插全部元素。</summary>
        /// <param name="newCapacity">新容量（2 的幂）。</param>
        void Rehash(SizeType newCapacity)
        {
            std::vector<Slot> old = std::move(slots_);
            slots_.assign(newCapacity, Slot());
            count_ = 0;
            for (Slot& slot : old)
            {
                if (slot.Occupied)
                {
                    InsertRaw(std::move(slot));
                }
            }
        }

        /// <summary>把已存在的槽插入当前表（内部使用，不检查键重复）。</summary>
        /// <param name="incoming">待插入槽。</param>
        void InsertRaw(Slot incoming)
        {
            SizeType index = hash_(incoming.Key) & Mask();
            incoming.ProbeDistance = 0;
            while (true)
            {
                Slot& current = slots_[index];
                if (!current.Occupied)
                {
                    current = std::move(incoming);
                    ++count_;
                    return;
                }
                if (current.ProbeDistance < incoming.ProbeDistance)
                {
                    std::swap(current, incoming);
                }
                index = (index + 1) & Mask();
                ++incoming.ProbeDistance;
            }
        }

        /// <summary>定位键所在槽。</summary>
        /// <param name="key">键。</param>
        /// <returns>槽下标；不存在返回 npos。</returns>
        [[nodiscard]] SizeType FindSlot(const TKey& key) const
        {
            if (slots_.empty())
            {
                return npos;
            }
            SizeType index = hash_(key) & Mask();
            SizeType distance = 0;
            while (true)
            {
                const Slot& current = slots_[index];
                if (!current.Occupied)
                {
                    return npos;
                }
                if (current.Key == key)
                {
                    return index;
                }
                if (current.ProbeDistance < distance)
                {
                    return npos;   // 罗宾汉性质：后面不可能再有该键
                }
                index = (index + 1) & Mask();
                ++distance;
            }
        }

        /// <summary>删除指定槽并向后移位填补空洞。</summary>
        /// <param name="index">槽下标。</param>
        void EraseSlot(SizeType index)
        {
            SizeType hole = index;
            SizeType next = (hole + 1) & Mask();
            while (slots_[next].Occupied && slots_[next].ProbeDistance > 0)
            {
                slots_[hole] = std::move(slots_[next]);
                --slots_[hole].ProbeDistance;
                hole = next;
                next = (next + 1) & Mask();
            }
            slots_[hole].Occupied = false;
            slots_[hole].ProbeDistance = 0;
        }

    public:
        /// <summary>不存在下标哨兵。</summary>
        static constexpr SizeType npos = static_cast<SizeType>(-1);

        /// <summary>构造空表。</summary>
        RobinHoodHash()
        {
            slots_.assign(8, Slot());
        }

        /// <summary>插入或覆盖键值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>新增返回 true；覆盖已有键返回 false。</returns>
        bool Put(const TKey& key, const TValue& value)
        {
            if ((count_ + 1) * 4 > slots_.size() * 3)
            {
                Rehash(slots_.size() * 2);
            }
            SizeType index = hash_(key) & Mask();
            SizeType distance = 0;
            Slot incoming;
            incoming.Key = key;
            incoming.Value = value;
            incoming.Occupied = true;
            incoming.ProbeDistance = 0;
            while (true)
            {
                Slot& current = slots_[index];
                if (!current.Occupied)
                {
                    current = std::move(incoming);
                    ++count_;
                    return true;
                }
                if (current.Key == key)
                {
                    current.Value = value;
                    return false;   // 覆盖，不新增
                }
                if (current.ProbeDistance < incoming.ProbeDistance)
                {
                    std::swap(current, incoming);
                }
                index = (index + 1) & Mask();
                ++incoming.ProbeDistance;
                ++distance;
            }
        }

        /// <summary>查找键。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">输出值；未找到时保持原值。</param>
        /// <returns>找到返回 true。</returns>
        bool Get(const TKey& key, TValue& value) const
        {
            const SizeType index = FindSlot(key);
            if (index == npos)
            {
                return false;
            }
            value = slots_[index].Value;
            return true;
        }

        /// <summary>查询键是否存在。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const TKey& key) const
        {
            return FindSlot(key) != npos;
        }

        /// <summary>删除键。</summary>
        /// <param name="key">键。</param>
        /// <returns>删除成功返回 true；不存在返回 false。</returns>
        bool Remove(const TKey& key)
        {
            const SizeType index = FindSlot(key);
            if (index == npos)
            {
                return false;
            }
            EraseSlot(index);
            --count_;
            return true;
        }

        /// <summary>条目数量。</summary>
        /// <returns>键值对个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return count_;
        }

        /// <summary>是否为空。</summary>
        /// <returns>无条目返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return count_ == 0;
        }

        /// <summary>清空表。</summary>
        void Clear()
        {
            slots_.assign(8, Slot());
            count_ = 0;
        }
    };
}  // namespace ASL::Collections
