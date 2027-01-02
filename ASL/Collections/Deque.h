#pragma once

// ============================================================================
//  ASL/Collections/Deque.h
//  Deque<T, Allocator> —— 分段连续双端队列
//
//  实现：指针表（map）+ 固定大小内存块
//  --------------------------------------------------------------------------
//   * 两端 Push / Pop 均为 O(1)，且不会像 List 那样触发整体搬迁
//     （已构造元素的地址永久稳定，指针 / 引用不会失效）
//   * 随机访问 O(1)：全局下标 → (块号, 块内偏移)，两次除法可优化为移位
//   * 块大小按元素大小自适应（默认约 4KB，即一个内存页），
//     使每个块恰好落在少数几条 cache line 上
//
//  与 std::deque 的差异：迭代器的块大小在运行时保存，因此可作为
//  独立类型传递；整体接口遵循 ASL 的 PascalCase 约定。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../Core/Utility.h"
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"
#include "../Runtime/Exceptions.h"
#include "SpecializedContainers.h"

#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <utility>

namespace ASL::Collections
{
    /// <summary>分块几何：根据元素大小计算每块应容纳的元素数（内部使用）</summary>
    class DequeGeometry
    {
    public:
        /// <summary>执行计算并返回结果；复杂度与边界条件见实现。</summary>
        /// <param name="elementSize">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType ComputeBlockSize(SizeType elementSize) noexcept
        {
            constexpr SizeType TargetBlockBytes = 4096;
            SizeType elements = TargetBlockBytes / (elementSize == 0 ? 1 : elementSize);
            return elements < 8 ? 8 : elements;
        }
    };

    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>Deque</c>：职责与用法见下列公开成员。</summary>
    class Deque
    {
    private:
        /// <summary>别名 <c>AllocTraits</c>：等价于声明中的目标类型。</summary>
        using AllocTraits = ASL::Memory::AllocatorTraits<Allocator>;
        /// <summary>别名 <c>PointerAllocator</c>：等价于声明中的目标类型。</summary>
        using PointerAllocator = ASL::Memory::RebindAllocator<Allocator, T*>;

        T** blockMap;          // 块指针表
        SizeType mapCapacity;      // 表中槽位数（块数）
        SizeType blockElements;    // 每块元素数
        SizeType firstIndex;       // 首元素在“虚拟数组”中的全局下标
        /// <summary>保存 <c>elementCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType elementCount;

        /// <summary>块指针表自身的分配器（由 Allocator 重绑定到 T*，独立实例）</summary>
        ASL_NO_UNIQUE_ADDRESS PointerAllocator mapAllocator;

        /// <summary>保存 <c>InitialMapCapacity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType InitialMapCapacity = 8;

        /// <summary>提供 <c>BlockIndexOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="globalIndex">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType BlockIndexOf(SizeType globalIndex) const noexcept
        {
            return globalIndex / blockElements;
        }

        /// <summary>提供 <c>OffsetInBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="globalIndex">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType OffsetInBlock(SizeType globalIndex) const noexcept
        {
            return globalIndex % blockElements;
        }

        /// <summary>确保指定块已分配</summary>
        /// <param name="blockIndex">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureBlock(SizeType blockIndex)
        {
            if (blockMap[blockIndex] == nullptr)
            {
                blockMap[blockIndex] = AllocTraits::Allocate(blockElements);
            }
        }

        /// <summary>扩大块指针表：把已有块重新居中，两端各留出余量</summary>
        /// <param name="requiredSlots">其类型与用途由方法签名决定。</param>
        /// <param name="addFront">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void GrowMap(SizeType requiredSlots, bool addFront)
        {
            SizeType usedSlots = (elementCount == 0)
                ? 0
                : (BlockIndexOf(firstIndex + elementCount - 1) - BlockIndexOf(firstIndex) + 1);

            SizeType newCapacity = mapCapacity * 2 + 2;
            while (newCapacity < usedSlots + requiredSlots + 2)
            {
                newCapacity *= 2;
            }

            T** newMap = ASL::Memory::AllocatorTraits<PointerAllocator>::Allocate(mapAllocator, newCapacity);
            if (newMap == nullptr)
            {
                return;
            }
            for (SizeType i = 0; i < newCapacity; ++i)
            {
                newMap[i] = nullptr;
            }

            // 旧块居中放置
            SizeType frontPad = addFront ? ((newCapacity - usedSlots) / 2 + requiredSlots) : ((newCapacity - usedSlots) / 2);
            SizeType oldStartBlock = (elementCount == 0) ? 0 : BlockIndexOf(firstIndex);
            SizeType offsetInFirst = (elementCount == 0) ? 0 : OffsetInBlock(firstIndex);

            for (SizeType i = 0; i < usedSlots; ++i)
            {
                newMap[frontPad + i] = blockMap[oldStartBlock + i];
            }

            ASL::Memory::AllocatorTraits<PointerAllocator>::Deallocate(mapAllocator, blockMap, mapCapacity);

            blockMap = newMap;
            mapCapacity = newCapacity;
            firstIndex = (frontPad * blockElements) + offsetInFirst;
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() noexcept
        {
            if (blockMap == nullptr)
            {
                return;
            }

            // 析构所有元素
            for (SizeType i = 0; i < elementCount; ++i)
            {
                SizeType globalIndex = firstIndex + i;
                if (blockMap[BlockIndexOf(globalIndex)] != nullptr)
                {
                    ASL::Memory::MemoryOperations::DestroyAt(blockMap[BlockIndexOf(globalIndex)] + OffsetInBlock(globalIndex));
                }
            }

            // 释放所有块
            for (SizeType i = 0; i < mapCapacity; ++i)
            {
                if (blockMap[i] != nullptr)
                {
                    AllocTraits::Deallocate(blockMap[i], blockElements);
                    blockMap[i] = nullptr;
                }
            }

            ASL::Memory::AllocatorTraits<PointerAllocator>::Deallocate(mapAllocator, blockMap, mapCapacity);

            blockMap = nullptr;
            mapCapacity = 0;
            elementCount = 0;
            firstIndex = 0;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType      = T;
        /// <summary>别名 <c>AllocatorType</c>：等价于声明中的目标类型。</summary>
        using AllocatorType  = Allocator;
        /// <summary>别名 <c>SizeType</c>：等价于声明中的目标类型。</summary>
        using SizeType       = ASL::SizeType;
        /// <summary>别名 <c>DifferenceType</c>：等价于声明中的目标类型。</summary>
        using DifferenceType = Pointer;
        /// <summary>别名 <c>Reference</c>：等价于声明中的目标类型。</summary>
        using Reference      = T&;
        /// <summary>别名 <c>ConstReference</c>：等价于声明中的目标类型。</summary>
        using ConstReference = const T&;
        /// <summary>别名 <c>PointerType</c>：等价于声明中的目标类型。</summary>
        using PointerType    = T*;
        /// <summary>别名 <c>ConstPointer</c>：等价于声明中的目标类型。</summary>
        using ConstPointer   = const T*;

        // --------------------------------------------------------------------
        // 迭代器
        // --------------------------------------------------------------------
        template <bool IsConst>
        /// <summary>类型 <c>DequeIterator</c>：职责与用法见下列公开成员。</summary>
        class DequeIterator
        {
        public:
            /// <summary>别名 <c>iterator_category</c>：等价于声明中的目标类型。</summary>
            using iterator_category = std::random_access_iterator_tag;
            /// <summary>别名 <c>value_type</c>：等价于声明中的目标类型。</summary>
            using value_type        = T;
            /// <summary>别名 <c>difference_type</c>：等价于声明中的目标类型。</summary>
            using difference_type   = Pointer;
            /// <summary>别名 <c>pointer</c>：等价于声明中的目标类型。</summary>
            using pointer           = typename std::conditional_t<IsConst, const T*, T*>;
            /// <summary>别名 <c>reference</c>：等价于声明中的目标类型。</summary>
            using reference         = typename std::conditional_t<IsConst, const T&, T&>;

        private:
            friend class Deque;

            /// <summary>保存 <c>current</c> 的状态；类型与取值范围见声明。</summary>
            pointer current;
            /// <summary>保存 <c>blockFirst</c> 的状态；类型与取值范围见声明。</summary>
            pointer blockFirst;
            /// <summary>保存 <c>blockLast</c> 的状态；类型与取值范围见声明。</summary>
            pointer blockLast;
            /// <summary>保存 <c>mapNode</c> 的状态；类型与取值范围见声明。</summary>
            T** mapNode;
            /// <summary>保存 <c>elementsPerBlock</c> 的状态；类型与取值范围见声明。</summary>
            SizeType elementsPerBlock;

            /// <summary>设置 <c>SetNode</c> 对应的值；校验与副作用见实现。</summary>
            /// <param name="newNode">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void SetNode(T** newNode) noexcept
            {
                mapNode = newNode;
                blockFirst = *newNode;
                blockLast = blockFirst + elementsPerBlock;
            }

            /// <summary>提供 <c>DequeIterator</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="cur">其类型与用途由方法签名决定。</param>
            /// <param name="node">其类型与用途由方法签名决定。</param>
            /// <param name="perBlock">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            DequeIterator(pointer cur, T** node, SizeType perBlock) noexcept
                : current(cur)
                , blockFirst(*node)
                , blockLast(*node + perBlock)
                , mapNode(node)
                , elementsPerBlock(perBlock)
            {}

        public:
            /// <summary>提供 <c>DequeIterator</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            DequeIterator() noexcept
                : current(nullptr)
                , blockFirst(nullptr)
                , blockLast(nullptr)
                , mapNode(nullptr)
                , elementsPerBlock(1)
            {}

            // 非 const → const 的隐式转换
            template <bool OtherConst>
                /// <summary>提供 <c>requires</c> 相关的功能；具体语义见实现。</summary>
                /// <param name="OtherConst">其类型与用途由方法签名决定。</param>
                /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
                requires (IsConst && !OtherConst)
            /// <summary>提供 <c>DequeIterator</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="other">参与比较或合并的另一个对象。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            DequeIterator(const DequeIterator<OtherConst>& other) noexcept
                : current(other.current)
                , blockFirst(other.blockFirst)
                , blockLast(other.blockLast)
                , mapNode(other.mapNode)
                , elementsPerBlock(other.elementsPerBlock)
            {}

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] reference operator*() const noexcept
            {
                return *current;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] pointer operator->() const noexcept
            {
                return current;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            DequeIterator& operator++() noexcept
            {
                ++current;
                if (current == blockLast)
                {
                    SetNode(mapNode + 1);
                    current = blockFirst;
                }
                return *this;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="int">输入参数 <c>int</c>。</param>
            /// <returns>操作结果。</returns>
            DequeIterator operator++(int) noexcept
            {
                DequeIterator temp = *this;
                ++(*this);
                return temp;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            DequeIterator& operator--() noexcept
            {
                if (current == blockFirst)
                {
                    SetNode(mapNode - 1);
                    current = blockLast;
                }
                --current;
                return *this;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="int">输入参数 <c>int</c>。</param>
            /// <returns>操作结果。</returns>
            DequeIterator operator--(int) noexcept
            {
                DequeIterator temp = *this;
                --(*this);
                return temp;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="offset">输入参数 <c>offset</c>。</param>
            /// <returns>操作结果。</returns>
            DequeIterator& operator+=(DifferenceType offset) noexcept
            {
                DifferenceType position = offset + static_cast<DifferenceType>(current - blockFirst);
                DifferenceType blockSize = static_cast<DifferenceType>(elementsPerBlock);

                if (position >= 0 && position < blockSize)
                {
                    current += offset;
                    return *this;
                }

                DifferenceType nodeOffset = position > 0
                    ? position / blockSize
                    : -((-position - 1) / blockSize) - 1;

                SetNode(mapNode + nodeOffset);
                current = blockFirst + (position - nodeOffset * blockSize);
                return *this;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="offset">输入参数 <c>offset</c>。</param>
            /// <returns>操作结果。</returns>
            DequeIterator& operator-=(DifferenceType offset) noexcept
            {
                return (*this) += (-offset);
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="offset">输入参数 <c>offset</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] DequeIterator operator+(DifferenceType offset) const noexcept
            {
                DequeIterator temp = *this;
                temp += offset;
                return temp;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="offset">输入参数 <c>offset</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] DequeIterator operator-(DifferenceType offset) const noexcept
            {
                DequeIterator temp = *this;
                temp -= offset;
                return temp;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] DifferenceType operator-(const DequeIterator& other) const noexcept
            {
                return static_cast<DifferenceType>(elementsPerBlock) * (mapNode - other.mapNode - 1)
                    + (current - blockFirst)
                    + (other.blockLast - other.current);
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="index">输入参数 <c>index</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] reference operator[](DifferenceType index) const noexcept
            {
                return *(*this + index);
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool operator==(const DequeIterator& other) const noexcept
            {
                return current == other.current;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool operator!=(const DequeIterator& other) const noexcept
            {
                return current != other.current;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool operator<(const DequeIterator& other) const noexcept
            {
                return (mapNode == other.mapNode) ? (current < other.current) : (mapNode < other.mapNode);
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool operator<=(const DequeIterator& other) const noexcept
            {
                return !(other < *this);
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool operator>(const DequeIterator& other) const noexcept
            {
                return other < *this;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool operator>=(const DequeIterator& other) const noexcept
            {
                return !(*this < other);
            }
        };

        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator = DequeIterator<false>;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator = DequeIterator<true>;
        /// <summary>别名 <c>ReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ReverseIterator = std::reverse_iterator<Iterator>;
        /// <summary>别名 <c>ConstReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ConstReverseIterator = std::reverse_iterator<ConstIterator>;

        // --------------------------------------------------------------------
        // 构造 / 析构
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Deque</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Deque()
            : blockMap(nullptr)
            , mapCapacity(0)
            , blockElements(DequeGeometry::ComputeBlockSize(sizeof(T)))
            , firstIndex(0)
            , elementCount(0)
        {
            InitializeMap(InitialMapCapacity);
        }

        /// <summary>提供 <c>Deque</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Deque(SizeType count)
            : blockMap(nullptr)
            , mapCapacity(0)
            , blockElements(DequeGeometry::ComputeBlockSize(sizeof(T)))
            , firstIndex(0)
            , elementCount(0)
        {
            InitializeMap(InitialMapCapacity);
            Resize(count);
        }

        /// <summary>提供 <c>Deque</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Deque(SizeType count, const T& value)
            : blockMap(nullptr)
            , mapCapacity(0)
            , blockElements(DequeGeometry::ComputeBlockSize(sizeof(T)))
            , firstIndex(0)
            , elementCount(0)
        {
            InitializeMap(InitialMapCapacity);
            Assign(count, value);
        }

        /// <summary>提供 <c>Deque</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="init">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Deque(std::initializer_list<T> init)
            : blockMap(nullptr)
            , mapCapacity(0)
            , blockElements(DequeGeometry::ComputeBlockSize(sizeof(T)))
            , firstIndex(0)
            , elementCount(0)
        {
            InitializeMap(InitialMapCapacity);
            for (const T& value : init)
            {
                PushBack(value);
            }
        }

        /// <summary>提供 <c>Deque</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Deque(const Deque& other)
            : blockMap(nullptr)
            , mapCapacity(0)
            , blockElements(other.blockElements)
            , firstIndex(0)
            , elementCount(0)
        {
            InitializeMap(other.mapCapacity);
            for (SizeType i = 0; i < other.elementCount; ++i)
            {
                PushBack(other[i]);
            }
        }

        /// <summary>提供 <c>Deque</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Deque(Deque&& other) noexcept
            : blockMap(other.blockMap)
            , mapCapacity(other.mapCapacity)
            , blockElements(other.blockElements)
            , firstIndex(other.firstIndex)
            , elementCount(other.elementCount)
        {
            other.blockMap = nullptr;
            other.mapCapacity = 0;
            other.elementCount = 0;
            other.firstIndex = 0;
        }

        /// <summary>提供 <c>~Deque</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Deque()
        {
            Dispose();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Deque& operator=(const Deque& other)
        {
            if (this != &other)
            {
                Clear();
                for (SizeType i = 0; i < other.elementCount; ++i)
                {
                    PushBack(other[i]);
                }
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Deque& operator=(Deque&& other) noexcept
        {
            if (this != &other)
            {
                Dispose();
                blockMap = other.blockMap;
                mapCapacity = other.mapCapacity;
                blockElements = other.blockElements;
                firstIndex = other.firstIndex;
                elementCount = other.elementCount;

                other.blockMap = nullptr;
                other.mapCapacity = 0;
                other.elementCount = 0;
                other.firstIndex = 0;
            }
            return *this;
        }

        // --------------------------------------------------------------------
        // 元素访问
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Reference operator[](SizeType index)
        {
            SizeType globalIndex = firstIndex + index;
            return blockMap[BlockIndexOf(globalIndex)][OffsetInBlock(globalIndex)];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ConstReference operator[](SizeType index) const
        {
            SizeType globalIndex = firstIndex + index;
            return blockMap[BlockIndexOf(globalIndex)][OffsetInBlock(globalIndex)];
        }

        /// <summary>提供 <c>At</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Reference At(SizeType index)
        {
            return (*this)[index];
        }

        /// <summary>提供 <c>At</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstReference At(SizeType index) const
        {
            return (*this)[index];
        }

        /// <summary>提供 <c>Front</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Reference Front()
        {
            return (*this)[0];
        }

        /// <summary>提供 <c>Front</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ConstReference Front() const
        {
            return (*this)[0];
        }

        /// <summary>提供 <c>Back</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Reference Back()
        {
            return (*this)[elementCount - 1];
        }

        /// <summary>提供 <c>Back</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ConstReference Back() const
        {
            return (*this)[elementCount - 1];
        }

        // --------------------------------------------------------------------
        // 修改
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushBack(const T& value)
        {
            if (firstIndex + elementCount + 1 > mapCapacity * blockElements)
            {
                GrowMap(1, false);
            }
            SizeType globalIndex = firstIndex + elementCount;
            EnsureBlock(BlockIndexOf(globalIndex));
            ASL::Memory::MemoryOperations::ConstructAt(blockMap[BlockIndexOf(globalIndex)] + OffsetInBlock(globalIndex), value);
            ++elementCount;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushBack(T&& value)
        {
            if (firstIndex + elementCount + 1 > mapCapacity * blockElements)
            {
                GrowMap(1, false);
            }
            SizeType globalIndex = firstIndex + elementCount;
            EnsureBlock(BlockIndexOf(globalIndex));
            ASL::Memory::MemoryOperations::ConstructAt(blockMap[BlockIndexOf(globalIndex)] + OffsetInBlock(globalIndex), std::move(value));
            ++elementCount;
        }

        template <typename... Args>
        /// <summary>提供 <c>EmplaceBack</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Reference EmplaceBack(Args&&... args)
        {
            if (firstIndex + elementCount + 1 > mapCapacity * blockElements)
            {
                GrowMap(1, false);
            }
            SizeType globalIndex = firstIndex + elementCount;
            EnsureBlock(BlockIndexOf(globalIndex));
            T* slot = ASL::Memory::MemoryOperations::ConstructAt(
                blockMap[BlockIndexOf(globalIndex)] + OffsetInBlock(globalIndex), std::forward<Args>(args)...);
            ++elementCount;
            return *slot;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushFront(const T& value)
        {
            if (firstIndex == 0)
            {
                GrowMap(1, true);
            }
            --firstIndex;
            EnsureBlock(BlockIndexOf(firstIndex));
            ASL::Memory::MemoryOperations::ConstructAt(blockMap[BlockIndexOf(firstIndex)] + OffsetInBlock(firstIndex), value);
            ++elementCount;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushFront(T&& value)
        {
            if (firstIndex == 0)
            {
                GrowMap(1, true);
            }
            --firstIndex;
            EnsureBlock(BlockIndexOf(firstIndex));
            ASL::Memory::MemoryOperations::ConstructAt(blockMap[BlockIndexOf(firstIndex)] + OffsetInBlock(firstIndex), std::move(value));
            ++elementCount;
        }

        template <typename... Args>
        /// <summary>提供 <c>EmplaceFront</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Reference EmplaceFront(Args&&... args)
        {
            if (firstIndex == 0)
            {
                GrowMap(1, true);
            }
            --firstIndex;
            EnsureBlock(BlockIndexOf(firstIndex));
            T* slot = ASL::Memory::MemoryOperations::ConstructAt(
                blockMap[BlockIndexOf(firstIndex)] + OffsetInBlock(firstIndex), std::forward<Args>(args)...);
            ++elementCount;
            return *slot;
        }

        /// <summary>移除 <c>PopBack</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PopBack() noexcept
        {
            if (elementCount == 0)
            {
                return;
            }
            SizeType globalIndex = firstIndex + elementCount - 1;
            ASL::Memory::MemoryOperations::DestroyAt(blockMap[BlockIndexOf(globalIndex)] + OffsetInBlock(globalIndex));
            --elementCount;
        }

        /// <summary>移除 <c>PopFront</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PopFront() noexcept
        {
            if (elementCount == 0)
            {
                return;
            }
            ASL::Memory::MemoryOperations::DestroyAt(blockMap[BlockIndexOf(firstIndex)] + OffsetInBlock(firstIndex));
            ++firstIndex;
            --elementCount;
        }

        /// <summary>用 count 个 value 覆盖当前内容</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Assign(SizeType count, const T& value)
        {
            Clear();
            for (SizeType i = 0; i < count; ++i)
            {
                PushBack(value);
            }
        }

        /// <summary>改变元素个数</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Resize(SizeType count)
        {
            while (elementCount > count)
            {
                PopBack();
            }
            while (elementCount < count)
            {
                PushBack(T());
            }
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            while (elementCount > 0)
            {
                PopBack();
            }
        }

        // ---- 下标版与迭代器版共用的插入 / 删除实现 --------------------------
    private:
        /// <summary>在指定下标处插入；自动选择搬动元素较少的一端。</summary>
        /// <param name="offset">插入位置（0..Count()）。</param>
        /// <param name="value">待插入的值。</param>
        /// <returns>指向新元素的迭代器。</returns>
        template <typename TValue>
        Iterator InsertAt(SizeType offset, TValue&& value)
        {
            if (offset > elementCount)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            if (elementCount == 0)
            {
                // 旧实现在这里会调 Back() / Front()，空容器必然越界
                PushBack(std::forward<TValue>(value));
                return Begin();
            }
            if (offset == 0)
            {
                // 两端插入直接 Push，不需要占位元素（也保证右值零拷贝）
                PushFront(std::forward<TValue>(value));
                return Begin();
            }
            if (offset == elementCount)
            {
                PushBack(std::forward<TValue>(value));
                return Begin() + static_cast<Pointer>(offset);
            }
            if (offset < elementCount / 2)
            {
                // 先在前端复制一个首元素腾出空间，再把 [1, offset] 整体左移一格。
                // 循环条件必须是 i < offset：写成 i + 1 < offset 会少搬一个元素，
                // 在前半段插入时丢数据（旧实现的 off-by-one）。
                PushFront(Front());
                for (SizeType i = 0; i < offset; ++i)
                {
                    (*this)[i] = std::move((*this)[i + 1]);
                }
                (*this)[offset] = std::forward<TValue>(value);
            }
            else
            {
                PushBack(Back());
                for (SizeType i = elementCount - 1; i > offset; --i)
                {
                    (*this)[i] = std::move((*this)[i - 1]);
                }
                (*this)[offset] = std::forward<TValue>(value);
            }
            return Begin() + static_cast<Pointer>(offset);
        }

        /// <summary>删除指定下标的元素；自动选择搬动元素较少的一端。</summary>
        /// <param name="offset">元素下标。</param>
        /// <returns>指向删除位置后继元素的迭代器。</returns>
        Iterator EraseAt(SizeType offset)
        {
            if (offset >= elementCount)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            if (offset < elementCount / 2)
            {
                for (SizeType i = offset; i > 0; --i)
                {
                    (*this)[i] = std::move((*this)[i - 1]);
                }
                PopFront();
            }
            else
            {
                for (SizeType i = offset; i + 1 < elementCount; ++i)
                {
                    (*this)[i] = std::move((*this)[i + 1]);
                }
                PopBack();
            }
            return Begin() + static_cast<Pointer>(offset);
        }

    public:
        /// <summary>在迭代器 pos 处插入（右值版本：元素被移动进来）。</summary>
        /// <param name="pos">插入位置。</param>
        /// <param name="value">待插入的值。</param>
        /// <returns>指向新元素的迭代器。</returns>
        Iterator Insert(ConstIterator pos, T&& value)
        {
            return InsertAt(static_cast<SizeType>(pos - Begin()), std::move(value));
        }

        /// <summary>在迭代器 pos 处插入（拷贝版本）。</summary>
        /// <param name="pos">插入位置。</param>
        /// <param name="value">待插入的值。</param>
        /// <returns>指向新元素的迭代器。</returns>
        Iterator Insert(ConstIterator pos, const T& value)
        {
            return InsertAt(static_cast<SizeType>(pos - Begin()), value);
        }

        /// <summary>在下标 index 处插入（右值版本）。</summary>
        /// <param name="index">插入位置（0..Count()）。</param>
        /// <param name="value">待插入的值。</param>
        /// <returns>指向新元素的迭代器。</returns>
        Iterator Insert(SizeType index, T&& value)
        {
            return InsertAt(index, std::move(value));
        }

        /// <summary>在下标 index 处插入（拷贝版本）。</summary>
        /// <param name="index">插入位置（0..Count()）。</param>
        /// <param name="value">待插入的值。</param>
        /// <returns>指向新元素的迭代器。</returns>
        Iterator Insert(SizeType index, const T& value)
        {
            return InsertAt(index, value);
        }

        /// <summary>从下标 index 起连续插入 count 个元素。</summary>
        /// <param name="index">起始插入位置。</param>
        /// <param name="values">元素数组。</param>
        /// <param name="count">元素个数。</param>
        void InsertRange(SizeType index, const T* values, SizeType count)
        {
            if (index > elementCount)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            for (SizeType i = 0; i < count; ++i)
            {
                (void)InsertAt(index + i, values[i]);
            }
        }

        /// <summary>删除迭代器 pos 处的元素。</summary>
        /// <param name="pos">元素位置。</param>
        /// <returns>指向后继元素的迭代器。</returns>
        Iterator Erase(ConstIterator pos)
        {
            return EraseAt(static_cast<SizeType>(pos - Begin()));
        }

        /// <summary>删除下标 index 处的元素。</summary>
        /// <param name="index">元素下标。</param>
        /// <returns>指向后继元素的迭代器。</returns>
        Iterator Erase(SizeType index)
        {
            return EraseAt(index);
        }

        /// <summary>删除 [index, index + count) 范围内的元素。</summary>
        /// <param name="index">起始下标。</param>
        /// <param name="count">最多删除的元素个数；超出末尾时自动截断。</param>
        /// <returns>指向范围后继元素的迭代器。</returns>
        Iterator EraseRange(SizeType index, SizeType count)
        {
            if (index > elementCount)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            const SizeType available = elementCount - index;
            if (count > available)
            {
                count = available;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                (void)EraseAt(index);
            }
            return Begin() + static_cast<Pointer>(index);
        }

        /// <summary>删除下标 index 处的元素（.NET 风格，无返回值）。</summary>
        /// <param name="index">元素下标。</param>
        void RemoveAt(SizeType index)
        {
            (void)EraseAt(index);
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(Deque& other) noexcept
        {
            T** tempMap = blockMap;
            blockMap = other.blockMap;
            other.blockMap = tempMap;

            SizeType tempValue = mapCapacity;
            mapCapacity = other.mapCapacity;
            other.mapCapacity = tempValue;

            tempValue = blockElements;
            blockElements = other.blockElements;
            other.blockElements = tempValue;

            tempValue = firstIndex;
            firstIndex = other.firstIndex;
            other.firstIndex = tempValue;

            tempValue = elementCount;
            elementCount = other.elementCount;
            other.elementCount = tempValue;
        }

        // --------------------------------------------------------------------
        // 迭代器 / 状态
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator Begin() noexcept
        {
            if (blockMap == nullptr)
            {
                return Iterator();
            }
            return Iterator(blockMap[BlockIndexOf(firstIndex)] + OffsetInBlock(firstIndex),
                            blockMap + BlockIndexOf(firstIndex),
                            blockElements);
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept
        {
            if (blockMap == nullptr)
            {
                return ConstIterator();
            }
            return ConstIterator(blockMap[BlockIndexOf(firstIndex)] + OffsetInBlock(firstIndex),
                                 blockMap + BlockIndexOf(firstIndex),
                                 blockElements);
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
            if (blockMap == nullptr)
            {
                return Iterator();
            }
            SizeType globalIndex = firstIndex + elementCount;
            return Iterator(blockMap[BlockIndexOf(globalIndex)] + OffsetInBlock(globalIndex),
                            blockMap + BlockIndexOf(globalIndex),
                            blockElements);
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator End() const noexcept
        {
            if (blockMap == nullptr)
            {
                return ConstIterator();
            }
            SizeType globalIndex = firstIndex + elementCount;
            return ConstIterator(blockMap[BlockIndexOf(globalIndex)] + OffsetInBlock(globalIndex),
                                 blockMap + BlockIndexOf(globalIndex),
                                 blockElements);
        }

        /// <summary>提供 <c>CEnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CEnd() const noexcept
        {
            return End();
        }

        /// <summary>提供 <c>RBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ReverseIterator RBegin() noexcept
        {
            return ReverseIterator(End());
        }

        /// <summary>提供 <c>RBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstReverseIterator RBegin() const noexcept
        {
            return ConstReverseIterator(End());
        }

        /// <summary>提供 <c>REnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ReverseIterator REnd() noexcept
        {
            return ReverseIterator(Begin());
        }

        /// <summary>提供 <c>REnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstReverseIterator REnd() const noexcept
        {
            return ConstReverseIterator(Begin());
        }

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

        /// <summary>提供 <c>BlockCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType BlockCount() const noexcept
        {
            return mapCapacity;
        }

        /// <summary>提供 <c>ElementsPerBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ElementsPerBlock() const noexcept
        {
            return blockElements;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Deque& other) const
        {
            if (elementCount != other.elementCount)
            {
                return false;
            }
            for (SizeType i = 0; i < elementCount; ++i)
            {
                if (!((*this)[i] == other[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const Deque& other) const
        {
            return !(*this == other);
        }

    private:
        /// <summary>提供 <c>InitializeMap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="slots">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void InitializeMap(SizeType slots)
        {
            blockMap = ASL::Memory::AllocatorTraits<PointerAllocator>::Allocate(mapAllocator, slots);
            if (blockMap == nullptr)
            {
                mapCapacity = 0;
                return;
            }
            for (SizeType i = 0; i < slots; ++i)
            {
                blockMap[i] = nullptr;
            }
            mapCapacity = slots;
            // 起始位置放在表的中部，使两端都有扩张空间
            firstIndex = (slots / 2) * blockElements;
        }
    };

    template <typename T, typename Allocator>
    /// <summary>执行 <c>Swap</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="lhs">其类型与用途由方法签名决定。</param>
    /// <param name="rhs">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    inline void Swap(Deque<T, Allocator>& lhs, Deque<T, Allocator>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Collections
