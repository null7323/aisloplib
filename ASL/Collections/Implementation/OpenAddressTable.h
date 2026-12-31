#pragma once

// ============================================================================
//  ASL/Collections/Implementation/OpenAddressTable.h
//  开放寻址哈希表 —— Dictionary 与 HashSet 的公共实现
//
//  为什么不用链地址法：
//    * 链地址法每个节点一次分配、指针追逐严重，cache miss 率高；
//    * 开放寻址把所有元素放在一块连续内存里，探测过程天然命中 cache line。
//
//  本实现的三个关键设计：
//   1. 分离元数据数组（每个槽 1 字节）
//        bit7    = 占用标记
//        bit6..0 = 哈希值的高 7 位指纹
//      探测时只读元数据数组，只有指纹命中才去读真正的元素，
//      这对“键很大”的场景（如长字符串）收益极大。
//   2. 线性探测 + 向后移位删除（backward shift deletion）
//      删除不留墓碑，避免长生命周期容器因墓碑堆积而退化。
//   3. 容量恒为 2 的幂 → 取模变成一次按位与；装载因子上限 7/8。
// ============================================================================

#include "../../Core/Hash.h"
#include "../../Core/Types.h"
#include "../../Core/Utility.h"
#include "../../Memory/Allocator.h"
#include "../../Memory/Memory.h"
#include "KeyExtractor.h"

#include <cstring>
#include <iterator>
#include <utility>

namespace ASL::Collections::Implementation
{
    /// <summary>元数据常量</summary>
    inline constexpr Byte SlotEmpty = 0x00;          // 空槽
    /// <summary>字段 <c>SlotOccupiedBit</c>：保存所属类型的状态。</summary>
    inline constexpr Byte SlotOccupiedBit = 0x80;    // 占用标记位
    /// <summary>字段 <c>SlotHashMask</c>：保存所属类型的状态。</summary>
    inline constexpr Byte SlotHashMask = 0x7F;       // 哈希指纹掩码

    template <typename Element, typename KeyExtractor, typename Hasher, typename Equal, typename Allocator>
    /// <summary>类型 <c>OpenAddressTable</c>：职责与用法见下列公开成员。</summary>
    class OpenAddressTable
    {
    private:
        /// <summary>别名 <c>ElementTraits</c>：等价于声明中的目标类型。</summary>
        using ElementTraits = ASL::Memory::AllocatorTraits<Allocator>;
        /// <summary>别名 <c>MetadataAllocator</c>：等价于声明中的目标类型。</summary>
        using MetadataAllocator = ASL::Memory::FreeAllocator<Byte>;
        /// <summary>别名 <c>MetadataTraits</c>：等价于声明中的目标类型。</summary>
        using MetadataTraits = ASL::Memory::AllocatorTraits<MetadataAllocator>;

        /// <summary>保存 <c>slots</c> 的状态；类型与取值范围见声明。</summary>
        Element* slots;
        /// <summary>保存 <c>metadata</c> 的状态；类型与取值范围见声明。</summary>
        Byte* metadata;
        SizeType capacityValue;     // 恒为 2 的幂
        /// <summary>保存 <c>elementCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType elementCount;
        /// <summary>保存 <c>hasher</c> 的状态；类型与取值范围见声明。</summary>
        ASL_NO_UNIQUE_ADDRESS Hasher hasher;
        /// <summary>保存 <c>equal</c> 的状态；类型与取值范围见声明。</summary>
        ASL_NO_UNIQUE_ADDRESS Equal equal;
        /// <summary>保存 <c>keyExtractor</c> 的状态；类型与取值范围见声明。</summary>
        ASL_NO_UNIQUE_ADDRESS KeyExtractor keyExtractor;
        /// <summary>保存 <c>metadataAllocator</c> 的状态；类型与取值范围见声明。</summary>
        ASL_NO_UNIQUE_ADDRESS MetadataAllocator metadataAllocator;

        /// <summary>保存 <c>MinimumCapacity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType MinimumCapacity = 16;
        /// <summary>
        /// 负载因子上界（分子）：小元素 5/8，大元素 7/8。
        /// </summary>
        /// <remarks>
        /// 线性探测的期望探测次数随 α 上升，但元数据指纹（1 字节）让未命中
        /// 指纹的探测只读 1 字节、不会去碰真正的槽位。于是槽位尺寸决定取舍：
        ///   * 小元素（如 int 键，8 字节槽）：探测次数是主成本，5/8 时平均
        ///     ~1.6 次探测，200k get 约 6.8 ns；
        ///   * 大元素（如 String 键，48 字节槽）：槽位数组占 12.6~25 MB，探测
        ///     主要吃内存延迟/TLB，7/8 把容量从 524288 降到 262144 使工作集
        ///     减半：200k lookup 94.6 → 83.0 ns，insert 132.8 → 99.8 ns。
        /// 两者按 sizeof(Element) 在编译期选择，互不影响。
        /// </remarks>
        static constexpr bool LargeElementSlot = sizeof(Element) >= 24;
        /// <summary>负载因子上界（分子）。</summary>
        static constexpr SizeType LoadFactorNumerator = LargeElementSlot ? 7 : 5;
        /// <summary>保存 <c>LoadFactorDenominator</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType LoadFactorDenominator = 8;

        /// <summary>提供 <c>NormalizeCapacity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="requested">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType NormalizeCapacity(SizeType requested) noexcept
        {
            SizeType target = requested < MinimumCapacity ? MinimumCapacity : requested;
            return BitOperations::RoundUpToPowerOfTwo(target);
        }

        /// <summary>由哈希值得到槽位下标</summary>
        /// <param name="hash">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType IndexFor(UInt64 hash) const noexcept
        {
            return static_cast<SizeType>(hash) & (capacityValue - 1);
        }

        /// <summary>由哈希值得到 1 字节指纹（占用位 + 高 7 位）</summary>
        /// <param name="hash">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Byte FingerprintFor(UInt64 hash) noexcept
        {
            return static_cast<Byte>(SlotOccupiedBit | static_cast<Byte>((hash >> 57) & SlotHashMask));
        }

        /// <summary>提供 <c>AllocateTables</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="newCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool AllocateTables(SizeType newCapacity)
        {
            Element* newSlots = ElementTraits::Allocate(newCapacity);
            if (newSlots == nullptr)
            {
                return false;
            }
            Byte* newMetadata = MetadataTraits::Allocate(metadataAllocator, newCapacity);
            if (newMetadata == nullptr)
            {
                ElementTraits::Deallocate(newSlots, newCapacity);
                return false;
            }
            std::memset(static_cast<void*>(newMetadata), 0, newCapacity);

            slots = newSlots;
            metadata = newMetadata;
            capacityValue = newCapacity;
            return true;
        }

        /// <summary>提供 <c>FreeTables</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void FreeTables() noexcept
        {
            if (slots != nullptr)
            {
                ElementTraits::Deallocate(slots, capacityValue);
            }
            if (metadata != nullptr)
            {
                MetadataTraits::Deallocate(metadataAllocator, metadata, capacityValue);
            }
            slots = nullptr;
            metadata = nullptr;
            capacityValue = 0;
        }

        template <typename KeyArg>
        /// <summary>按“键 + 哈希”查找槽位；不存在返回 InvalidIndex</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="hash">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        /// <remarks>
        /// 逐槽线性探测。曾试过"一次读 8 字节元数据 + SWAR 批量比对"，
        /// 实测反而更慢（200k 条目 get：7.0 → 12.4 ms）。原因是每轮都按
        /// 8 字节对齐重读，跨组时会把已扫过的槽再扫一遍，加上 memcpy 与移位，
        /// 抵消了批量比较的收益。在 5/8 负载因子下平均只需 ~5 次探测，
        /// 逐槽推进反而是最优的。
        /// </remarks>
        [[nodiscard]] SizeType FindByKey(const KeyArg& key, UInt64 hash) const
        {
            if (capacityValue == 0)
            {
                return InvalidIndex;
            }

            const SizeType mask = capacityValue - 1;
            SizeType index = static_cast<SizeType>(hash) & mask;
            const Byte fingerprint = FingerprintFor(hash);
            // 理想槽通常就是目标槽：先把它的缓存行请求发出去，与元数据探测并行，
            // 把「元数据 → 元素」两次串行随机访问压成一次（哈希表查找的主导成本）。
            // 小表（元数据 + 元素合计在 L2 以内）已经在缓存里，预取只剩指令开销，
            // 因此按容量分档：容量不超过 8K 槽时跳过两条 prefetch（实测小表查找快约 12%）。
            if (capacityValue > 8192)
            {
                ::ASL::Detail::PrefetchRead(&slots[index]);
                ::ASL::Detail::PrefetchRead(&metadata[index]);
            }

            while (true)
            {
                const Byte meta = metadata[index];
                if (meta == SlotEmpty)
                {
                    return InvalidIndex;
                }
                if (meta == fingerprint && equal(key, keyExtractor(slots[index])))
                {
                    return index;
                }
                index = (index + 1) & mask;
            }
        }

        /// <summary>向后移位删除：把后续“本可以更靠前”的元素依次前移，避免留下墓碑</summary>
        /// <param name="startIndex">起始位置（从 0 开始）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EraseSlot(SizeType startIndex)
        {
            SizeType mask = capacityValue - 1;
            SizeType hole = startIndex;

            while (true)
            {
                SizeType candidate = hole;
                while (true)
                {
                    candidate = (candidate + 1) & mask;
                    if (metadata[candidate] == SlotEmpty)
                    {
                        metadata[hole] = SlotEmpty;
                        return;
                    }

                    // 该元素的“理想位置”
                    UInt64 candidateHash = hasher(keyExtractor(slots[candidate]));
                    SizeType ideal = IndexFor(candidateHash);

                    // 若 hole 落在 [ideal, candidate] 环形区间内，则可以前移
                    if (((hole - ideal) & mask) <= ((candidate - ideal) & mask))
                    {
                        ASL::Memory::MemoryOperations::ConstructAt(slots + hole, std::move(slots[candidate]));
                        ASL::Memory::MemoryOperations::DestroyAt(slots + candidate);
                        metadata[hole] = metadata[candidate];
                        hole = candidate;
                        break;
                    }
                }
            }
        }

        /// <summary>提供 <c>Rehash</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="newCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Rehash(SizeType newCapacity)
        {
            SizeType oldCapacity = capacityValue;
            Element* oldSlots = slots;
            Byte* oldMetadata = metadata;

            if (!AllocateTables(NormalizeCapacity(newCapacity)))
            {
                slots = oldSlots;
                metadata = oldMetadata;
                capacityValue = oldCapacity;
                return;
            }

            SizeType mask = capacityValue - 1;
            for (SizeType i = 0; i < oldCapacity; ++i)
            {
                if (oldMetadata[i] == SlotEmpty)
                {
                    continue;
                }
                UInt64 hash = hasher(keyExtractor(oldSlots[i]));
                SizeType index = static_cast<SizeType>(hash) & mask;
                while (metadata[index] != SlotEmpty)
                {
                    index = (index + 1) & mask;
                }
                ASL::Memory::MemoryOperations::ConstructAt(slots + index, std::move(oldSlots[i]));
                ASL::Memory::MemoryOperations::DestroyAt(oldSlots + i);
                metadata[index] = FingerprintFor(hash);
            }

            if (oldSlots != nullptr)
            {
                ElementTraits::Deallocate(oldSlots, oldCapacity);
            }
            if (oldMetadata != nullptr)
            {
                MetadataTraits::Deallocate(metadataAllocator, oldMetadata, oldCapacity);
            }
        }

        /// <summary>提供 <c>EnsureCapacityForOne</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureCapacityForOne()
        {
            if (capacityValue == 0)
            {
                AllocateTables(MinimumCapacity);
                return;
            }
            if ((elementCount + 1) * LoadFactorDenominator > capacityValue * LoadFactorNumerator)
            {
                // 目标容量按"刚好能放下当前元素数 × 负载因子倒数"算，再归一化，
                // 而不是直接翻倍：翻倍后 NormalizeCapacity 还会向上取到 2 的幂，
                // 两者叠加会让容量实际翻两番（200k 元素最终占 524288 槽），
                // 既浪费内存又破坏缓存局部性，查找反而变慢。
                const SizeType needed =
                    ((elementCount + 1) * LoadFactorDenominator) / LoadFactorNumerator + 1;
                const SizeType target = NormalizeCapacity(needed);
                Rehash(target > capacityValue ? target : capacityValue * 2);
            }
        }

    public:
        // --------------------------------------------------------------------
        // 迭代器（自动跳过空槽）
        // --------------------------------------------------------------------
        template <bool IsConst>
        /// <summary>类型 <c>TableIterator</c>：职责与用法见下列公开成员。</summary>
        class TableIterator
        {
        public:
            /// <summary>别名 <c>iterator_category</c>：等价于声明中的目标类型。</summary>
            using iterator_category = std::forward_iterator_tag;
            /// <summary>别名 <c>value_type</c>：等价于声明中的目标类型。</summary>
            using value_type        = Element;
            /// <summary>别名 <c>difference_type</c>：等价于声明中的目标类型。</summary>
            using difference_type   = Pointer;
            /// <summary>别名 <c>pointer</c>：等价于声明中的目标类型。</summary>
            using pointer           = typename std::conditional_t<IsConst, const Element*, Element*>;
            /// <summary>别名 <c>reference</c>：等价于声明中的目标类型。</summary>
            using reference         = typename std::conditional_t<IsConst, const Element&, Element&>;

        private:
            /// <summary>保存 <c>slotPointer</c> 的状态；类型与取值范围见声明。</summary>
            pointer slotPointer;
            /// <summary>保存 <c>metaPointer</c> 的状态；类型与取值范围见声明。</summary>
            const Byte* metaPointer;
            /// <summary>保存 <c>metaEnd</c> 的状态；类型与取值范围见声明。</summary>
            const Byte* metaEnd;

            /// <summary>提供 <c>TableIterator</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="slot">其类型与用途由方法签名决定。</param>
            /// <param name="meta">其类型与用途由方法签名决定。</param>
            /// <param name="end">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            TableIterator(pointer slot, const Byte* meta, const Byte* end) noexcept
                : slotPointer(slot)
                , metaPointer(meta)
                , metaEnd(end)
            {}

            /// <summary>提供 <c>SkipEmpty</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void SkipEmpty() noexcept
            {
                while (metaPointer != metaEnd && *metaPointer == SlotEmpty)
                {
                    ++slotPointer;
                    ++metaPointer;
                }
            }

            template <typename, typename, typename, typename, typename>
            friend class OpenAddressTable;

            template <bool>
            friend class TableIterator;

        public:
            /// <summary>提供 <c>TableIterator</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            TableIterator() noexcept
                : slotPointer(nullptr)
                , metaPointer(nullptr)
                , metaEnd(nullptr)
            {}

            template <bool OtherConst>
                /// <summary>提供 <c>requires</c> 相关的功能；具体语义见实现。</summary>
                /// <param name="OtherConst">其类型与用途由方法签名决定。</param>
                /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
                requires (IsConst && !OtherConst)
            /// <summary>提供 <c>TableIterator</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="other">参与比较或合并的另一个对象。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            TableIterator(const TableIterator<OtherConst>& other) noexcept
                : slotPointer(other.slotPointer)
                , metaPointer(other.metaPointer)
                , metaEnd(other.metaEnd)
            {}

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] reference operator*() const noexcept
            {
                return *slotPointer;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] pointer operator->() const noexcept
            {
                return slotPointer;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            TableIterator& operator++() noexcept
            {
                ++slotPointer;
                ++metaPointer;
                SkipEmpty();
                return *this;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="int">输入参数 <c>int</c>。</param>
            /// <returns>操作结果。</returns>
            TableIterator operator++(int) noexcept
            {
                TableIterator temp = *this;
                ++(*this);
                return temp;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool operator==(const TableIterator& other) const noexcept
            {
                return slotPointer == other.slotPointer;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool operator!=(const TableIterator& other) const noexcept
            {
                return slotPointer != other.slotPointer;
            }
        };

        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator = TableIterator<false>;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator = TableIterator<true>;

        // --------------------------------------------------------------------
        // 构造 / 析构
        // --------------------------------------------------------------------
        /// <summary>执行 <c>OpenAddressTable</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        OpenAddressTable()
            : slots(nullptr)
            , metadata(nullptr)
            , capacityValue(0)
            , elementCount(0)
            , hasher()
            , equal()
            , keyExtractor()
            , metadataAllocator()
        {}

        /// <summary>执行 <c>OpenAddressTable</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="initialCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit OpenAddressTable(SizeType initialCapacity)
            : slots(nullptr)
            , metadata(nullptr)
            , capacityValue(0)
            , elementCount(0)
            , hasher()
            , equal()
            , keyExtractor()
            , metadataAllocator()
        {
            AllocateTables(NormalizeCapacity(initialCapacity));
        }

        /// <summary>提供 <c>~OpenAddressTable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~OpenAddressTable()
        {
            Clear();
            FreeTables();
        }

        /// <summary>执行 <c>OpenAddressTable</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        OpenAddressTable(const OpenAddressTable& other)
            : slots(nullptr)
            , metadata(nullptr)
            , capacityValue(0)
            , elementCount(0)
            , hasher(other.hasher)
            , equal(other.equal)
            , keyExtractor(other.keyExtractor)
            , metadataAllocator()
        {
            CopyFrom(other);
        }

        /// <summary>执行 <c>OpenAddressTable</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        OpenAddressTable(OpenAddressTable&& other) noexcept
            : slots(other.slots)
            , metadata(other.metadata)
            , capacityValue(other.capacityValue)
            , elementCount(other.elementCount)
            , hasher(std::move(other.hasher))
            , equal(std::move(other.equal))
            , keyExtractor(std::move(other.keyExtractor))
            , metadataAllocator()
        {
            other.slots = nullptr;
            other.metadata = nullptr;
            other.capacityValue = 0;
            other.elementCount = 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        OpenAddressTable& operator=(const OpenAddressTable& other)
        {
            if (this != &other)
            {
                Clear();
                FreeTables();
                hasher = other.hasher;
                equal = other.equal;
                CopyFrom(other);
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        OpenAddressTable& operator=(OpenAddressTable&& other) noexcept
        {
            if (this != &other)
            {
                Clear();
                FreeTables();
                slots = other.slots;
                metadata = other.metadata;
                capacityValue = other.capacityValue;
                elementCount = other.elementCount;
                hasher = std::move(other.hasher);
                equal = std::move(other.equal);

                other.slots = nullptr;
                other.metadata = nullptr;
                other.capacityValue = 0;
                other.elementCount = 0;
            }
            return *this;
        }

        // --------------------------------------------------------------------
        // 迭代器
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator Begin() noexcept
        {
            Iterator result(slots, metadata, metadata + capacityValue);
            result.SkipEmpty();
            return result;
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept
        {
            ConstIterator result(slots, metadata, metadata + capacityValue);
            result.SkipEmpty();
            return result;
        }

        /// <summary>提供 <c>CBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CBegin() const noexcept
        {
            return Begin();
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator End() noexcept
        {
            return Iterator(slots + capacityValue, metadata + capacityValue, metadata + capacityValue);
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator End() const noexcept
        {
            return ConstIterator(slots + capacityValue, metadata + capacityValue, metadata + capacityValue);
        }

        /// <summary>提供 <c>CEnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CEnd() const noexcept
        {
            return End();
        }

        // --------------------------------------------------------------------
        // 容量
        // --------------------------------------------------------------------
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return elementCount == 0;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return elementCount;
        }

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacityValue;
        }

        /// <summary>执行 <c>LoadFactor</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double LoadFactor() const noexcept
        {
            return capacityValue == 0 ? 0.0
                : static_cast<double>(elementCount) / static_cast<double>(capacityValue);
        }

        /// <summary>预留空间：保证在不扩容的前提下至少容纳 count 个元素</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reserve(SizeType count)
        {
            // 需要的槽数 = 元素数 / 负载因子；向上取整后再归一化到 2 的幂。
            // 注意 (count * 8 + 4) / 5 与 count * 8 / 5 + 1 等价但少一次分支，
            // 且避免 count 很大时 count*8 溢出的中间结果被截断。
            const SizeType required =
                (count > 0) ? ((count * LoadFactorDenominator) / LoadFactorNumerator + 1) : 0;
            if (NormalizeCapacity(required) > capacityValue)
            {
                Rehash(required);
            }
        }

        /// <summary>提供 <c>RehashTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="newCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RehashTo(SizeType newCapacity)
        {
            Rehash(newCapacity);
        }

        // --------------------------------------------------------------------
        // 查找 / 修改
        // --------------------------------------------------------------------
        template <typename KeyArg>
        /// <summary>提供 <c>FindBy</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Element* FindBy(const KeyArg& key)
        {
            if (elementCount == 0)
            {
                return nullptr;
            }
            SizeType index = FindByKey(key, hasher(key));
            return index == InvalidIndex ? nullptr : (slots + index);
        }

        template <typename KeyArg>
        /// <summary>提供 <c>FindBy</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const Element* FindBy(const KeyArg& key) const
        {
            if (elementCount == 0)
            {
                return nullptr;
            }
            SizeType index = FindByKey(key, hasher(key));
            return index == InvalidIndex ? nullptr : (slots + index);
        }

        template <typename KeyArg>
        /// <summary>提供 <c>FindIterator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Iterator FindIterator(const KeyArg& key)
        {
            Element* found = FindBy(key);
            if (found == nullptr)
            {
                return End();
            }
            SizeType offset = static_cast<SizeType>(found - slots);
            return Iterator(found, metadata + offset, metadata + capacityValue);
        }

        template <typename KeyArg>
        /// <summary>提供 <c>FindIterator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ConstIterator FindIterator(const KeyArg& key) const
        {
            const Element* found = FindBy(key);
            if (found == nullptr)
            {
                return End();
            }
            SizeType offset = static_cast<SizeType>(found - slots);
            return ConstIterator(found, metadata + offset, metadata + capacityValue);
        }

        /// <summary>从已知槽位元素构造迭代器，不重新哈希键。</summary>
        /// <param name="pointer">表内元素指针。</param>
        /// <returns>指向该元素的迭代器；空指针返回 End。</returns>
        [[nodiscard]] Iterator IteratorFromPointer(Element* pointer) noexcept
        {
            if (pointer == nullptr || slots == nullptr)
            {
                return End();
            }
            const SizeType offset = static_cast<SizeType>(pointer - slots);
            if (offset >= capacityValue || metadata[offset] == SlotEmpty)
            {
                return End();
            }
            return Iterator(pointer, metadata + offset, metadata + capacityValue);
        }

        /// <summary>插入（键存在时不覆盖），返回 {元素指针, 是否新插入}</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        Pair<Element*, bool> Insert(const Element& value)
        {
            EnsureCapacityForOne();
            if (capacityValue == 0)
            {
                return Pair<Element*, bool>(nullptr, false);
            }

            const auto& key = keyExtractor(value);
            UInt64 hash = hasher(key);
            const SizeType existing = FindByKey(key, hash);
            if (existing != InvalidIndex)
            {
                return Pair<Element*, bool>(slots + existing, false);
            }
            return PlaceAt(hash, [&](SizeType target) {
                ASL::Memory::MemoryOperations::ConstructAt(slots + target, value);
            });
        }

        template <typename KeyArg, typename... Args>
        /// <summary>就地构造：键由第一个参数给出，其余参数用于构造元素</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        Pair<Element*, bool> EmplaceKey(const KeyArg& key, Args&&... args)
        {
            EnsureCapacityForOne();
            if (capacityValue == 0)
            {
                return Pair<Element*, bool>(nullptr, false);
            }

            UInt64 hash = hasher(key);
            SizeType existing = FindByKey(key, hash);
            if (existing != InvalidIndex)
            {
                return Pair<Element*, bool>(slots + existing, false);
            }
            return PlaceAt(hash, [&](SizeType target) {
                ASL::Memory::MemoryOperations::ConstructAt(slots + target, std::forward<Args>(args)...);
            });
        }

        template <typename KeyArg>
        /// <summary>删除键，返回是否删除成功</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        bool Erase(const KeyArg& key)
        {
            if (elementCount == 0)
            {
                return false;
            }
            SizeType index = FindByKey(key, hasher(key));
            if (index == InvalidIndex)
            {
                return false;
            }
            ASL::Memory::MemoryOperations::DestroyAt(slots + index);
            EraseSlot(index);
            --elementCount;
            return true;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            if (metadata == nullptr)
            {
                return;
            }
            for (SizeType i = 0; i < capacityValue; ++i)
            {
                if (metadata[i] != SlotEmpty)
                {
                    ASL::Memory::MemoryOperations::DestroyAt(slots + i);
                }
            }
            std::memset(static_cast<void*>(metadata), 0, capacityValue);
            elementCount = 0;
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(OpenAddressTable& other) noexcept
        {
            Element* tempSlots = slots;
            slots = other.slots;
            other.slots = tempSlots;

            Byte* tempMetadata = metadata;
            metadata = other.metadata;
            other.metadata = tempMetadata;

            SizeType tempValue = capacityValue;
            capacityValue = other.capacityValue;
            other.capacityValue = tempValue;

            tempValue = elementCount;
            elementCount = other.elementCount;
            other.elementCount = tempValue;

            using std::swap;
            swap(hasher, other.hasher);
            swap(equal, other.equal);
        }

    private:
        template <typename Constructor>
        /// <summary>在 hash 对应的探测链末端放置新元素</summary>
        /// <param name="hash">其类型与用途由方法签名决定。</param>
        /// <param name="construct">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Element*, bool> PlaceAt(UInt64 hash, Constructor&& construct)
        {
            SizeType mask = capacityValue - 1;
            SizeType target = static_cast<SizeType>(hash) & mask;
            while (metadata[target] != SlotEmpty)
            {
                target = (target + 1) & mask;
            }
            construct(target);
            metadata[target] = FingerprintFor(hash);
            ++elementCount;
            return Pair<Element*, bool>(slots + target, true);
        }

        /// <summary>提供 <c>CopyFrom</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CopyFrom(const OpenAddressTable& other)
        {
            if (other.elementCount == 0)
            {
                return;
            }
            AllocateTables(other.capacityValue);
            SizeType mask = capacityValue - 1;
            for (SizeType i = 0; i < other.capacityValue; ++i)
            {
                if (other.metadata[i] == SlotEmpty)
                {
                    continue;
                }
                UInt64 hash = hasher(keyExtractor(other.slots[i]));
                SizeType index = static_cast<SizeType>(hash) & mask;
                while (metadata[index] != SlotEmpty)
                {
                    index = (index + 1) & mask;
                }
                ASL::Memory::MemoryOperations::ConstructAt(slots + index, other.slots[i]);
                metadata[index] = FingerprintFor(hash);
            }
            elementCount = other.elementCount;
        }
    };

}  // namespace ASL::Collections::Implementation
