#pragma once

// ============================================================================
//  ASL/Collections/FixedCapacityMap.h
//  FixedCapacityMap —— 定容、零堆分配的开放寻址哈希表
//
//  与 Dictionary / SortedDictionary 的分工
//  --------------------------------------------------------------------------
//    Dictionary<K,V>        动态扩容、堆分配，适合一般场景；
//    SortedDictionary<K,V>  红黑树，有序遍历，节点逐个分配；
//    FixedCapacityMap<K,V,N> 容量编译期固定，**整个表就是一个对象**，
//                            不调用分配器、不抛内存异常，可放在栈上 / 对象内 /
//                            共享内存 / 中断上下文，适合高频小表和嵌入式场景。
//
//  性能约定
//  --------------------------------------------------------------------------
//  * 线性探测 + 开放寻址，单次探测是一次哈希 + 一次数组访问，缓存局部性好；
//  * 负载超过 3/4 时插入返回失败（不扩容、不重排），调用方可用 IsFull 预判；
//  * 删除写墓碑，墓碑占比过高时下一次插入会就地重整（rebuild），
//    避免长探测链退化；rebuild 不分配内存。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * 键与值都要求可默认构造（槽位是 std::array，未使用槽位保持默认值）；
//  * Insert 在键已存在时**覆盖**并返回 false；TryInsert 已存在时不覆盖；
//    Emplace 同 Insert；
//  * 表满时 Insert/TryInsert 返回 false 且不修改内容；
//  * At 找不到抛 ArgumentOutOfRange；TryGetValue 不抛；
//  * ForEach 的遍历顺序未定义（哈希序），且遍历期间不得修改。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <array>
#include <functional>
#include <type_traits>
#include <utility>

namespace ASL::Collections
{
    /// <summary>定容零分配哈希表（开放寻址 + 线性探测）。</summary>
    /// <typeparam name="K">键类型，需可默认构造。</typeparam>
    /// <typeparam name="V">值类型，需可默认构造。</typeparam>
    /// <typeparam name="Capacity">编译期容量。</typeparam>
    /// <typeparam name="Hash">哈希函数。</typeparam>
    /// <typeparam name="Equal">相等比较。</typeparam>
    template <typename K, typename V, SizeType Capacity,
              typename Hash = std::hash<K>, typename Equal = std::equal_to<K>>
    class FixedCapacityMap final
    {
        static_assert(Capacity > 0, "FixedCapacityMap capacity must be positive");
        static_assert(std::is_default_constructible_v<K>,
                      "FixedCapacityMap requires default-constructible keys");
        static_assert(std::is_default_constructible_v<V>,
                      "FixedCapacityMap requires default-constructible values");

    public:
        /// <summary>别名 <c>KeyType</c>：等价于声明中的目标类型。</summary>
        using KeyType = K;
        /// <summary>别名 <c>MappedType</c>：等价于声明中的目标类型。</summary>
        using MappedType = V;
        /// <summary>别名 <c>HashType</c>：等价于声明中的目标类型。</summary>
        using HashType = Hash;
        /// <summary>别名 <c>EqualType</c>：等价于声明中的目标类型。</summary>
        using EqualType = Equal;

        /// <summary>字段 <c>CapacityValue</c>：保存所属类型的状态。</summary>
        static constexpr SizeType CapacityValue = Capacity;

    private:
        /// <summary>类型 <c>SlotState</c>：职责与用法见下列公开成员。</summary>
        enum class SlotState : Byte
        {
            /// <summary>枚举值 <c>Empty</c>。</summary>
            Empty = 0,
            /// <summary>枚举值 <c>Used</c>。</summary>
            Used = 1,
            /// <summary>枚举值 <c>Tombstone</c>。</summary>
            Tombstone = 2
        };

        std::array<K, Capacity> keys{};
        std::array<V, Capacity> values{};
        std::array<SlotState, Capacity> states{};
        SizeType usedCount = 0;
        SizeType tombstoneCount = 0;
        Hash hasher{};
        Equal equaller{};

        [[nodiscard]] SizeType HomeIndex(const K& key) const noexcept
        {
            return static_cast<SizeType>(hasher(key)) % Capacity;
        }

        /// <summary>找到 key 所在槽位；不存在时返回 Capacity。</summary>
        [[nodiscard]] SizeType FindSlot(const K& key) const noexcept
        {
            const SizeType home = HomeIndex(key);
            for (SizeType step = 0; step < Capacity; ++step)
            {
                const SizeType index = (home + step) % Capacity;
                const SlotState state = states[index];
                if (state == SlotState::Empty)
                {
                    return Capacity;
                }
                if (state == SlotState::Used && equaller(keys[index], key))
                {
                    return index;
                }
            }
            return Capacity;
        }

        /// <summary>为 key 找可写槽位（首个空位或墓碑）；表满返回 Capacity。</summary>
        [[nodiscard]] SizeType FindWritableSlot(const K& key) noexcept
        {
            const SizeType home = HomeIndex(key);
            SizeType firstTombstone = Capacity;
            for (SizeType step = 0; step < Capacity; ++step)
            {
                const SizeType index = (home + step) % Capacity;
                const SlotState state = states[index];
                if (state == SlotState::Empty)
                {
                    return (firstTombstone != Capacity) ? firstTombstone : index;
                }
                if (state == SlotState::Tombstone)
                {
                    if (firstTombstone == Capacity) { firstTombstone = index; }
                }
                else if (state == SlotState::Used && equaller(keys[index], key))
                {
                    return index;
                }
            }
            return firstTombstone;
        }

        /// <summary>清掉墓碑、把有效条目重新聚拢（顺序无关，不分配内存）。</summary>
        /// <remarks>
        /// 不标 noexcept：内部需要默认构造两块临时数组，值类型可能抛异常；
        /// 若在此终止进程会让调用方无法处理，因此让异常正常传播。
        /// </remarks>
        void Rebuild()
        {
            constexpr SizeType Limit = Capacity;
            std::array<K, Limit> savedKeys{};
            std::array<V, Limit> savedValues{};
            SizeType savedCount = 0;
            for (SizeType i = 0; i < Limit; ++i)
            {
                if (states[i] == SlotState::Used)
                {
                    savedKeys[savedCount] = std::move(keys[i]);
                    savedValues[savedCount] = std::move(values[i]);
                    ++savedCount;
                }
                states[i] = SlotState::Empty;
            }
            usedCount = 0;
            tombstoneCount = 0;
            for (SizeType i = 0; i < savedCount; ++i)
            {
                const SizeType slot = FindWritableSlot(savedKeys[i]);
                keys[slot] = std::move(savedKeys[i]);
                values[slot] = std::move(savedValues[i]);
                states[slot] = SlotState::Used;
                ++usedCount;
            }
        }

    public:
        /// <summary>构造 <c>FixedCapacityMap</c>：按参数初始化实例。</summary>
        FixedCapacityMap() = default;

        /// <summary>构造 <c>FixedCapacityMap</c>：按参数初始化实例。</summary>
        /// <param name="hash">输入参数 <c>hash</c>。</param>
        /// <param name="equal">输入参数 <c>equal</c>。</param>
        explicit FixedCapacityMap(const Hash& hash, const Equal& equal = Equal())
            : hasher(hash), equaller(equal)
        {}

        /// <summary>函数 <c>CapacitySize</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static constexpr SizeType CapacitySize() noexcept { return Capacity; }
        /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return usedCount; }
        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return usedCount == 0; }
        /// <summary>函数 <c>IsFull</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsFull() const noexcept { return usedCount == Capacity; }

        /// <summary>有效负载率（0..1）。</summary>
        [[nodiscard]] Float64 LoadFactor() const noexcept
        {
            return static_cast<Float64>(usedCount) / static_cast<Float64>(Capacity);
        }

        /// <summary>函数 <c>TombstoneCount</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType TombstoneCount() const noexcept { return tombstoneCount; }

        /// <summary>插入或覆盖；返回 true 表示新插入，false 表示覆盖或失败。</summary>
        [[nodiscard]] bool Insert(const K& key, const V& value)
        {
            return InsertCore(key, value, true);
        }

        /// <summary>函数 <c>Insert</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Insert(K&& key, V&& value)
        {
            return InsertCore(std::move(key), std::move(value), true);
        }

        /// <summary>仅在新键时插入；键已存在返回 false 且不覆盖。</summary>
        [[nodiscard]] bool TryInsert(const K& key, const V& value)
        {
            return InsertCore(key, value, false);
        }

        /// <summary>函数 <c>Contains</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Contains(const K& key) const noexcept
        {
            return FindSlot(key) != Capacity;
        }

        /// <summary>函数 <c>TryGetValue</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TryGetValue(const K& key, V& output) const
        {
            const SizeType slot = FindSlot(key);
            if (slot == Capacity) { return false; }
            output = values[slot];
            return true;
        }

        /// <summary>函数 <c>TryGetValue</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] V* TryGetValue(const K& key)
        {
            const SizeType slot = FindSlot(key);
            return (slot == Capacity) ? nullptr : &values[slot];
        }

        /// <summary>函数 <c>TryGetValue</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const V* TryGetValue(const K& key) const
        {
            const SizeType slot = FindSlot(key);
            return (slot == Capacity) ? nullptr : &values[slot];
        }

        /// <summary>带边界通道的读取：找不到抛 ArgumentOutOfRange。</summary>
        [[nodiscard]] V& At(const K& key)
        {
            V* found = TryGetValue(key);
            if (found == nullptr)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("key");
            }
            return *found;
        }

        /// <summary>函数 <c>At</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const V& At(const K& key) const
        {
            const V* found = TryGetValue(key);
            if (found == nullptr)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("key");
            }
            return *found;
        }

        /// <summary>删除键；不存在返回 false。</summary>
        bool Remove(const K& key)
        {
            const SizeType slot = FindSlot(key);
            if (slot == Capacity) { return false; }
            states[slot] = SlotState::Tombstone;
            ++tombstoneCount;
            --usedCount;
            if (usedCount == 0)
            {
                // 全空时直接清空状态，避免墓碑把后续插入的探测链拖长
                for (SizeType i = 0; i < Capacity; ++i) { states[i] = SlotState::Empty; }
                tombstoneCount = 0;
            }
            return true;
        }

        /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Clear() noexcept
        {
            for (SizeType i = 0; i < Capacity; ++i) { states[i] = SlotState::Empty; }
            usedCount = 0;
            tombstoneCount = 0;
        }

        /// <summary>按槽位顺序遍历有效条目（顺序未定义）。</summary>
        template <typename Visitor>
        void ForEach(Visitor&& visitor) const
        {
            for (SizeType i = 0; i < Capacity; ++i)
            {
                if (states[i] == SlotState::Used)
                {
                    visitor(static_cast<const K&>(keys[i]), static_cast<const V&>(values[i]));
                }
            }
        }

    private:
        template <typename KeyArg, typename ValueArg>
        [[nodiscard]] bool InsertCore(KeyArg&& key, ValueArg&& value, bool overwrite)
        {
            // 墓碑过多（超过容量的 1/4）且表未满时先重整，保证探测链长度可控
            if (tombstoneCount > Capacity / 4 && usedCount < Capacity)
            {
                Rebuild();
            }

            const SizeType existing = FindSlot(key);
            if (existing != Capacity)
            {
                if (overwrite)
                {
                    values[existing] = std::forward<ValueArg>(value);
                }
                return false;
            }
            if (usedCount == Capacity) { return false; }

            const SizeType slot = FindWritableSlot(key);
            if (slot == Capacity) { return false; }
            if (states[slot] == SlotState::Tombstone) { --tombstoneCount; }
            keys[slot] = std::forward<KeyArg>(key);
            values[slot] = std::forward<ValueArg>(value);
            states[slot] = SlotState::Used;
            ++usedCount;
            return true;
        }
    };
}  // namespace ASL::Collections
