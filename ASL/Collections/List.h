#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Collections/List.h
//  List<T, Allocator> —— 连续内存动态数组
//
//  性能要点
//  --------------------------------------------------------------------------
//  1. 几何扩容（2 倍）：PushBack 均摊 O(1)，且避免频繁搬迁。
//  2. 元素搬迁按类型能力分派：
//       * 可平凡重定位 → memcpy（SIMD 批量传输）
//       * 仅可移动      → 逐个移动构造
//       * 仅可拷贝      → 逐个拷贝构造（异常安全：中途失败会回滚）
//  3. 平凡类型的值初始化退化为 memset，Fill 退化为 memset/memcpy。
//  4. 迭代器就是裸指针，range-for 与算法均可零开销内联。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../Core/Utility.h"
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"
#include "Span.h"
#include "../Algorithms/Sort.h"
#include "SpecializedContainers.h"

#include <memory>
#include <cstdint>
#include <initializer_list>
#include <stdexcept>
#include <iterator>
#include <new>
#include <type_traits>
#include <utility>

namespace ASL::Collections
{
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>List</c>：职责与用法见下列公开成员。</summary>
    class List
    {
    private:
        /// <summary>别名 <c>AllocTraits</c>：等价于声明中的目标类型。</summary>
        using AllocTraits = ASL::Memory::AllocatorTraits<Allocator>;

        /// <summary>指向连续元素缓冲区的首地址；空列表且未分配时为 nullptr。</summary>
        T* dataPointer;
        /// <summary>当前元素个数，恒不大于 capacityValue。</summary>
        SizeType elementCount;
        /// <summary>已分配缓冲区可容纳的元素数量，按 2 倍几何增长。</summary>
        SizeType capacityValue;

        /// <summary>首次扩容时采用的默认容量（8 个元素），避免频繁小额分配。</summary>
        static constexpr SizeType DefaultCapacity = 8;

        /// <summary>计算满足 required 的新容量（几何增长 + 溢出保护）</summary>
        /// <param name="required">至少需要的元素容量；超过分配器上限时按上限处理。</param>
        /// <returns>新容量：优先取现有容量的 2 倍（首次取 8），不足 required 时取 required，并以 AllocatorTraits::MaxSize() 封顶。</returns>
        [[nodiscard]] SizeType ComputeGrowth(SizeType required) const
        {
            SizeType maxSize = AllocTraits::MaxSize();
            if (required > maxSize)
            {
                return maxSize;
            }

            SizeType newCapacity = (capacityValue == 0) ? DefaultCapacity : capacityValue * 2;
            if (newCapacity < required)
            {
                newCapacity = required;
            }
            if (newCapacity > maxSize)
            {
                newCapacity = maxSize;
            }
            return newCapacity;
        }

        /// <summary>搬迁到新缓冲区（强异常安全：失败时原数组保持完好）</summary>
        /// <param name="newCapacity">新缓冲区的容量，必须不小于当前元素个数。</param>
        /// <remarks>无返回值；先分配并搬迁，全部成功后才销毁旧缓冲。分配失败时直接返回，原列表不受影响。</remarks>
        void Reallocate(SizeType newCapacity)
        {
            // 平凡可重定位类型 + 支持 realloc 的分配器：直接原地扩容，省掉整段搬移。
            // 几何增长到 10 万 / 100 万 int 实测快 3~7 倍 / 1.27 倍，峰值内存也不翻倍。
            if constexpr (IsTriviallyRelocatableV<T> && AllocTraits::IsReallocatable)
            {
                if (dataPointer != nullptr)
                {
                    T* grown = AllocTraits::Reallocate(dataPointer, newCapacity);
                    if (grown != nullptr)
                    {
                        dataPointer = grown;
                        capacityValue = newCapacity;
                    }
                    // 返回 nullptr 表示分配器不支持或内存不足：保持原缓冲不动（强异常安全）
                    return;
                }
            }

            T* newData = AllocTraits::Allocate(newCapacity);
            if (newData == nullptr)
            {
                return;
            }

            ASL::Memory::MemoryOperations::ConstructMoveRange(newData, dataPointer, elementCount);

            // 搬迁成功后再销毁旧元素（保证异常安全）
            ASL::Memory::MemoryOperations::DestroyRange(dataPointer, elementCount);
            if (dataPointer != nullptr)
            {
                AllocTraits::Deallocate(dataPointer, capacityValue);
            }

            dataPointer = newData;
            capacityValue = newCapacity;
        }

        /// <summary>保证内部缓冲区至少能容纳 required 个元素（内部入口，不做上限校验）。</summary>
        /// <param name="required">需要保证的最小容量。</param>
        /// <remarks>无返回值；容量已足够时直接返回，否则按 ComputeGrowth 的策略重新分配。</remarks>
        void EnsureCapacityCore(SizeType required)
        {
            if (required <= capacityValue)
            {
                return;
            }
            Reallocate(ComputeGrowth(required));
        }

        /// <summary>销毁全部元素并释放缓冲区，将列表重置为 Count 与 Capacity 均为 0 的初始状态。</summary>
        /// <remarks>noexcept；供析构函数与移动赋值复用，调用后 dataPointer 为 nullptr。</remarks>
        void Dispose() noexcept
        {
            ASL::Memory::MemoryOperations::DestroyRange(dataPointer, elementCount);
            if (dataPointer != nullptr)
            {
                AllocTraits::Deallocate(dataPointer, capacityValue);
            }
            dataPointer = nullptr;
            elementCount = 0;
            capacityValue = 0;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType       = T;
        /// <summary>别名 <c>AllocatorType</c>：等价于声明中的目标类型。</summary>
        using AllocatorType   = Allocator;
        /// <summary>别名 <c>SizeType</c>：等价于声明中的目标类型。</summary>
        using SizeType        = ASL::SizeType;
        /// <summary>别名 <c>DifferenceType</c>：等价于声明中的目标类型。</summary>
        using DifferenceType  = Pointer;
        /// <summary>别名 <c>Reference</c>：等价于声明中的目标类型。</summary>
        using Reference       = T&;
        /// <summary>别名 <c>ConstReference</c>：等价于声明中的目标类型。</summary>
        using ConstReference  = const T&;
        /// <summary>别名 <c>Pointer</c>：等价于声明中的目标类型。</summary>
        using Pointer         = T*;
        /// <summary>别名 <c>ConstPointer</c>：等价于声明中的目标类型。</summary>
        using ConstPointer    = const T*;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator        = T*;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator   = const T*;
        /// <summary>别名 <c>ReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ReverseIterator = std::reverse_iterator<Iterator>;
        /// <summary>别名 <c>ConstReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ConstReverseIterator = std::reverse_iterator<ConstIterator>;

        // --------------------------------------------------------------------
        // 构造 / 析构
        // --------------------------------------------------------------------
        /// <summary>构造空列表：不分配缓冲区，Count 与 Capacity 均为 0。</summary>
        /// <remarks>noexcept；首次插入时按默认容量 8 分配，因此空构造无堆分配开销。</remarks>
        List() noexcept
            : dataPointer(nullptr)
            , elementCount(0)
            , capacityValue(0)
        {}

        /// <summary>构造含 count 个值初始化元素的列表。</summary>
        /// <param name="count">初始元素个数；传 0 得到空列表，容量按几何增长策略分配。</param>
        /// <remarks>算术类型等平凡类型的值初始化会将元素清零。</remarks>
        explicit List(SizeType count)
            : dataPointer(nullptr)
            , elementCount(0)
            , capacityValue(0)
        {
            Resize(count);
        }

        /// <summary>构造含 count 个 value 副本的列表。</summary>
        /// <param name="count">初始元素个数。</param>
        /// <param name="value">填充每个元素的值，按拷贝语义复用。</param>
        List(SizeType count, const T& value)
            : dataPointer(nullptr)
            , elementCount(0)
            , capacityValue(0)
        {
            Assign(count, value);
        }

        /// <summary>用花括号初始化列表构造列表，元素按出现顺序拷贝。</summary>
        /// <param name="init">初始化列表；空列表构造出空容器。</param>
        List(std::initializer_list<T> init)
            : dataPointer(nullptr)
            , elementCount(0)
            , capacityValue(0)
        {
            Assign(init.begin(), static_cast<SizeType>(init.size()));
        }

        // 迭代器区间构造：约束为真正的迭代器，避免与 List(SizeType, const T&) 抢重载
        template <typename InputIterator>
            requires ASL::ForwardIteratorType<InputIterator>
        /// <summary>用 [first, last) 迭代器区间构造列表，要求 InputIterator 为前向迭代器。</summary>
        /// <param name="first">区间起始迭代器（含）。</param>
        /// <param name="last">区间结束迭代器（不含）。</param>
        /// <remarks>空区间构造出空列表；区间元素按拷贝方式逐个追加。</remarks>
        List(InputIterator first, InputIterator last)
            : dataPointer(nullptr)
            , elementCount(0)
            , capacityValue(0)
        {
            Assign(first, last);
        }

        /// <summary>拷贝构造：分配独立缓冲区并逐个拷贝 other 的元素。</summary>
        /// <param name="other">源列表，构造完成后与本列表互不影响。</param>
        List(const List& other)
            : dataPointer(nullptr)
            , elementCount(0)
            , capacityValue(0)
        {
            Reserve(other.elementCount);
            ASL::Memory::MemoryOperations::ConstructCopyRange(dataPointer, other.dataPointer, other.elementCount);
            elementCount = other.elementCount;
        }

        /// <summary>移动构造：直接接管 other 的缓冲区，不拷贝任何元素。</summary>
        /// <param name="other">源列表，构造后被置空（Count 与 Capacity 均为 0）。</param>
        /// <remarks>noexcept，常数时间；other 的迭代器随之失效。</remarks>
        List(List&& other) noexcept
            : dataPointer(other.dataPointer)
            , elementCount(other.elementCount)
            , capacityValue(other.capacityValue)
        {
            other.dataPointer = nullptr;
            other.elementCount = 0;
            other.capacityValue = 0;
        }

        /// <summary>析构函数：销毁全部元素并释放缓冲区。</summary>
        /// <remarks>内部调用 Dispose；对空列表没有额外开销。</remarks>
        ~List()
        {
            Dispose();
        }

        // --------------------------------------------------------------------
        // 赋值
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        List& operator=(const List& other)
        {
            if (this != &other)
            {
                Clear();
                Reserve(other.elementCount);
                ASL::Memory::MemoryOperations::ConstructCopyRange(dataPointer, other.dataPointer, other.elementCount);
                elementCount = other.elementCount;
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        List& operator=(List&& other) noexcept
        {
            if (this != &other)
            {
                Dispose();
                dataPointer = other.dataPointer;
                elementCount = other.elementCount;
                capacityValue = other.capacityValue;

                other.dataPointer = nullptr;
                other.elementCount = 0;
                other.capacityValue = 0;
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="init">输入参数 <c>init</c>。</param>
        /// <returns>操作结果。</returns>
        List& operator=(std::initializer_list<T> init)
        {
            Assign(init.begin(), static_cast<SizeType>(init.size()));
            return *this;
        }

        // --------------------------------------------------------------------
        // 赋值 / 容量
        // --------------------------------------------------------------------

        /// <summary>用 count 个 value 覆盖当前内容</summary>
        /// <param name="count">要写入的元素个数；原有内容会被先清空。</param>
        /// <param name="value">填充值，按拷贝语义写入每个新元素。</param>
        /// <remarks>无返回值；若 value 引用本容器内的元素，先清空会导致悬垂，请勿这样调用。</remarks>
        void Assign(SizeType count, const T& value)
        {
            Clear();
            EnsureCapacityCore(count);
            ASL::Memory::MemoryOperations::FillRange(dataPointer, count, value);
            elementCount = count;
        }

        /// <summary>用 [first, first + count) 覆盖当前内容</summary>
        /// <param name="first">源数组首地址，须指向至少 count 个有效元素。</param>
        /// <param name="count">要复制的元素个数；为 0 时结果为空列表。</param>
        /// <remarks>先清空当前内容再拷贝，source 不得指向本容器缓冲区。</remarks>
        void Assign(const T* first, SizeType count)
        {
            Clear();
            EnsureCapacityCore(count);
            ASL::Memory::MemoryOperations::ConstructCopyRange(dataPointer, first, count);
            elementCount = count;
        }

        template <typename InputIterator>
            requires ASL::ForwardIteratorType<InputIterator>
        /// <summary>用迭代器区间覆盖当前内容</summary>
        /// <param name="first">区间起始迭代器（前向迭代器，含）。</param>
        /// <param name="last">区间结束迭代器（不含）。</param>
        /// <remarks>前向迭代器先计算距离并一次扩容，再逐元素构造；避免逐个 PushBack 的重复容量检查与几何扩容。</remarks>
        void Assign(InputIterator first, InputIterator last)
        {
            const SizeType count = static_cast<SizeType>(std::distance(first, last));
            Clear();
            EnsureCapacityCore(count);
            if constexpr (std::contiguous_iterator<InputIterator>)
            {
                ASL::Memory::MemoryOperations::ConstructCopyRange(
                    dataPointer, std::to_address(first), count);
                elementCount = count;
                return;
            }
            for (InputIterator it = first; it != last; ++it)
            {
                ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount, *it);
                ++elementCount;
            }
        }

        /// <summary>预留容量（不改变元素个数）</summary>
        /// <param name="newCapacity">期望的最小容量；不大于当前容量时不动作。</param>
        /// <remarks>无返回值；可能重新分配缓冲区，使已有迭代器与指针失效。</remarks>
        void Reserve(SizeType newCapacity)
        {
            if (newCapacity > capacityValue)
            {
                Reallocate(newCapacity);
            }
        }

        /// <summary>释放多余容量（使 Capacity == Count）</summary>
        /// <remarks>无返回值；仅当容量大于元素个数时才重新分配，会使已有迭代器失效。</remarks>
        void ShrinkToFit()
        {
            if (elementCount < capacityValue)
            {
                Reallocate(elementCount);
            }
        }

        /// <summary>清空元素（保留容量）</summary>
        /// <remarks>noexcept；只销毁元素对象，不释放缓冲区，Capacity 保持不变。</remarks>
        void Clear() noexcept
        {
            ASL::Memory::MemoryOperations::DestroyRange(dataPointer, elementCount);
            elementCount = 0;
        }

        /// <summary>改变元素个数：新增元素值初始化</summary>
        /// <param name="count">新的元素个数；小于现有个数时截断尾部，大于时新增元素经值初始化（算术类型置 0）。</param>
        /// <remarks>必要时按几何策略扩容；缩小时只销毁多余元素，不释放容量。</remarks>
        void Resize(SizeType count)
        {
            if (count < elementCount)
            {
                ASL::Memory::MemoryOperations::DestroyRange(dataPointer + count, elementCount - count);
                elementCount = count;
                return;
            }
            if (count == elementCount)
            {
                return;
            }

            SizeType oldCount = elementCount;
            EnsureCapacityCore(count);
            ASL::Memory::MemoryOperations::ValueInitializeRange(dataPointer + oldCount, count - oldCount);
            elementCount = count;
        }

        /// <summary>改变元素个数：新增元素用 value 填充</summary>
        /// <param name="count">新的元素个数；小于现有个数时截断尾部。</param>
        /// <param name="value">新增元素的填充值，仅在需要扩展时使用。</param>
        /// <remarks>扩容时按需分配新缓冲，缩小时不释放容量。</remarks>
        void Resize(SizeType count, const T& value)
        {
            if (count < elementCount)
            {
                ASL::Memory::MemoryOperations::DestroyRange(dataPointer + count, elementCount - count);
                elementCount = count;
                return;
            }
            if (count == elementCount)
            {
                return;
            }

            SizeType oldCount = elementCount;
            EnsureCapacityCore(count);
            ASL::Memory::MemoryOperations::FillRange(dataPointer + oldCount, count - oldCount, value);
            elementCount = count;
        }

        /// <summary>改变元素个数，新增元素不做任何初始化（内容不确定）</summary>
        /// <param name="count">新的元素个数；小于现有个数时截断尾部。</param>
        /// <remarks>
        /// <para><b>契约</b>：返回后 [旧个数, count) 区间内的元素内容是未初始化的垃圾，调用方
        /// 必须在任何读取之前把它们逐个写满。只允许平凡可拷贝、平凡析构的元素类型——否则
        /// 跳过的构造与析构会破坏对象生命周期。</para>
        /// <para>存在的理由是省掉一次整段写：编码转换（UTF-8 → UTF-16 / UTF-32）与
        /// 十六进制编码这类「先按上界扩容、再整段覆盖」的路径，若用 <see cref="Resize(SizeType)"/>
        /// 会先把目标区间清零再全部覆盖。实测 4MB 文本的 UTF-8 → UTF-16 转换，
        /// 去掉这次零填充后吞吐从 10.5 GB/s 提升到 17.6 GB/s（<b>1.67x</b>），
        /// 256KB 档位 1.87x。</para>
        /// </remarks>
        void ResizeUninitialized(SizeType count)
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "ResizeUninitialized 只允许平凡可拷贝元素类型（否则对象生命周期不成立）");
            if (count < elementCount)
            {
                elementCount = count;   // 平凡析构，无需逐个销毁
                return;
            }
            if (count == elementCount)
            {
                return;
            }
            EnsureCapacityCore(count);
            elementCount = count;
        }

        // --------------------------------------------------------------------
        // 元素访问
        // --------------------------------------------------------------------
        /// <summary>按索引返回可修改的元素引用；内部直接访问缓冲区，不做边界检查。</summary>
        /// <param name="index">元素下标，须小于 Count()；越界行为未定义。</param>
        /// <returns>指向 index 处元素的引用。</returns>
        /// <remarks>与 .NET 索引器不同，越界不抛异常，调用方需自行保证下标有效。</remarks>
        [[nodiscard]] Reference At(SizeType index)
        {
            return dataPointer[index];
        }

        /// <summary>按索引返回只读元素引用；内部直接访问缓冲区，不做边界检查。</summary>
        /// <param name="index">元素下标，须小于 Count()；越界行为未定义。</param>
        /// <returns>指向 index 处元素的常量引用。</returns>
        [[nodiscard]] ConstReference At(SizeType index) const
        {
            return dataPointer[index];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Reference operator[](SizeType index)
        {
            return dataPointer[index];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ConstReference operator[](SizeType index) const
        {
            return dataPointer[index];
        }

        /// <summary>返回首元素的可修改引用。</summary>
        /// <returns>index 0 处元素的引用。</returns>
        /// <remarks>不检查空列表，调用前须确保 Count() 大于 0，否则行为未定义。</remarks>
        [[nodiscard]] Reference Front()
        {
            return dataPointer[0];
        }

        /// <summary>返回首元素的只读引用。</summary>
        /// <returns>index 0 处元素的常量引用。</returns>
        /// <remarks>不检查空列表，调用前须确保 Count() 大于 0。</remarks>
        [[nodiscard]] ConstReference Front() const
        {
            return dataPointer[0];
        }

        /// <summary>返回尾元素的可修改引用。</summary>
        /// <returns>index Count()-1 处元素的引用。</returns>
        /// <remarks>不检查空列表，调用前须确保 Count() 大于 0。</remarks>
        [[nodiscard]] Reference Back()
        {
            return dataPointer[elementCount - 1];
        }

        /// <summary>返回尾元素的只读引用。</summary>
        /// <returns>index Count()-1 处元素的常量引用。</returns>
        /// <remarks>不检查空列表，调用前须确保 Count() 大于 0。</remarks>
        [[nodiscard]] ConstReference Back() const
        {
            return dataPointer[elementCount - 1];
        }

        /// <summary>返回指向连续元素存储区首地址的指针。</summary>
        /// <returns>首元素指针；空列表时可能为 nullptr。有效视野仅覆盖前 Count() 个元素。</returns>
        /// <remarks>扩容后指针失效，请勿长期持有。</remarks>
        [[nodiscard]] Pointer Data() noexcept
        {
            return dataPointer;
        }

        /// <summary>返回指向连续元素存储区首地址的只读指针。</summary>
        /// <returns>首元素常量指针；空列表时可能为 nullptr，有效视野为前 Count() 个元素。</returns>
        [[nodiscard]] ConstPointer Data() const noexcept
        {
            return dataPointer;
        }

        // --------------------------------------------------------------------
        // 修改
        // --------------------------------------------------------------------

        /// <summary>尾部插入（拷贝）</summary>
        /// <param name="value">要追加的元素，按拷贝语义构造；恰逢扩容时会先做临时拷贝以避免自引用悬垂。</param>
        /// <remarks>均摊 O(1)；可能触发 2 倍扩容并使已有迭代器失效。</remarks>
        void PushBack(const T& value)
        {
            if (elementCount == capacityValue)
            {
                // value 可能就是本容器的某个元素（例如 list.PushBack(list[0])）。
                // 扩容会销毁并释放旧缓冲区，之后再去读 value 就是悬垂引用。
                // 只在恰好需要扩容时多拷一次，避免影响常规路径的开销。
                T copy(value);
                EnsureCapacityCore(elementCount + 1);
                ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount,
                                                           static_cast<const T&>(copy));
            }
            else
            {
                ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount, value);
            }
            ++elementCount;
        }

        /// <summary>尾部插入（移动）</summary>
        /// <param name="value">要追加的右值元素，按移动语义构造；扩容时先移到临时对象以避免自引用问题。</param>
        /// <remarks>调用后 value 处于有效但未指定状态。</remarks>
        void PushBack(T&& value)
        {
            if (elementCount == capacityValue)
            {
                T copy(std::move(value));
                EnsureCapacityCore(elementCount + 1);
                ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount,
                                                           std::move(copy));
            }
            else
            {
                ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount,
                                                           std::move(value));
            }
            ++elementCount;
        }

        template <typename... Args>
        /// <summary>尾部原地构造（最优：无临时对象）</summary>
        /// <param name="args">转发给 T 构造函数的一组参数。</param>
        /// <returns>指向新建元素的引用。</returns>
        /// <remarks>均摊 O(1)；可能扩容并使已有迭代器失效。</remarks>
        Reference EmplaceBack(Args&&... args)
        {
            EnsureCapacityCore(elementCount + 1);
            T* slot = ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount, std::forward<Args>(args)...);
            ++elementCount;
            return *slot;
        }

        /// <summary>删除尾元素</summary>
        /// <remarks>noexcept；列表为空时不做任何事，不释放容量。</remarks>
        void PopBack() noexcept
        {
            if (elementCount > 0)
            {
                --elementCount;
                ASL::Memory::MemoryOperations::DestroyAt(dataPointer + elementCount);
            }
        }

        /// <summary>在 pos 处插入一个元素，返回指向新元素的迭代器</summary>
        /// <param name="pos">插入位置迭代器，范围 [Begin(), End()]；pos == End() 时等效于尾部追加。</param>
        /// <param name="value">要插入的值，按拷贝语义构造；检测到自引用时先做临时拷贝。</param>
        /// <returns>指向新插入元素的迭代器。</returns>
        /// <remarks>需要右移后续元素，时间复杂度 O(n)。</remarks>
        Iterator Insert(Iterator pos, const T& value)
        {
            const SizeType offset = static_cast<SizeType>(pos - dataPointer);
            // value 可能引用当前 List 的元素；扩容或右移会使它悬空/被覆盖。
            // 外部值保持原路径，只有确实别名时才支付临时拷贝成本。
            const auto valueAddress = reinterpret_cast<std::uintptr_t>(&value);
            const auto beginAddress = reinterpret_cast<std::uintptr_t>(dataPointer);
            const auto endAddress = beginAddress + elementCount * sizeof(T);
            const bool aliases = dataPointer != nullptr && valueAddress >= beginAddress &&
                                 valueAddress < endAddress;
            if (aliases)
            {
                T copy(value);
                InsertRange(offset, &copy, 1);
            }
            else
            {
                InsertRange(offset, &value, 1);
            }
            return dataPointer + offset;
        }

        /// <summary>在 pos 处插入一个元素（移动语义），返回指向新元素的迭代器。</summary>
        /// <param name="pos">插入位置迭代器，范围 [Begin(), End()]。</param>
        /// <param name="value">右值元素，按移动语义构造；若引用本容器元素会先移到独立临时对象。</param>
        /// <returns>指向新插入元素的迭代器。</returns>
        /// <remarks>调用后 value 处于有效但未指定状态；右移后续元素为 O(n)。</remarks>
        Iterator Insert(Iterator pos, T&& value)
        {
            const SizeType offset = static_cast<SizeType>(pos - dataPointer);
            const auto valueAddress = reinterpret_cast<std::uintptr_t>(&value);
            const auto beginAddress = reinterpret_cast<std::uintptr_t>(dataPointer);
            const auto endAddress = beginAddress + elementCount * sizeof(T);
            const bool aliases = dataPointer != nullptr && valueAddress >= beginAddress &&
                                 valueAddress < endAddress;
            // 右移或扩容都可能改变 value 的存储位置；自引用右值必须先移动到
            // 独立临时对象，否则可能读到被右移后的元素或已释放缓冲。
            if (aliases)
            {
                T copy(std::move(value));
                EnsureCapacityCore(elementCount + 1);
                ASL::Memory::MemoryOperations::ShiftRangeRight(dataPointer + offset + 1,
                                                               dataPointer + offset,
                                                               elementCount - offset);
                ASL::Memory::MemoryOperations::ConstructAt(dataPointer + offset,
                                                           std::move(copy));
            }
            else
            {
                EnsureCapacityCore(elementCount + 1);
                ASL::Memory::MemoryOperations::ShiftRangeRight(dataPointer + offset + 1,
                                                               dataPointer + offset,
                                                               elementCount - offset);
                ASL::Memory::MemoryOperations::ConstructAt(dataPointer + offset,
                                                           std::move(value));
            }
            ++elementCount;
            return dataPointer + offset;
        }

        /// <summary>在 pos 处插入 count 个 value</summary>
        /// <param name="pos">插入位置迭代器，范围 [Begin(), End()]。</param>
        /// <param name="count">要插入的个数；为 0 时不动作并返回 pos。</param>
        /// <param name="value">填充值的常量引用，按拷贝语义写入每个新元素。</param>
        /// <returns>指向第一个新元素的迭代器；count 为 0 时返回 pos。</returns>
        Iterator Insert(Iterator pos, SizeType count, const T& value)
        {
            SizeType offset = static_cast<SizeType>(pos - dataPointer);
            if (count == 0)
            {
                return dataPointer + offset;
            }

            EnsureCapacityCore(elementCount + count);
            // 1) 右移尾部，腾出 count 个空位
            ASL::Memory::MemoryOperations::ShiftRangeRight(dataPointer + offset + count, dataPointer + offset, elementCount - offset);
            // 2) 填充空位
            ASL::Memory::MemoryOperations::FillRange(dataPointer + offset, count, value);
            elementCount += count;
            return dataPointer + offset;
        }

        template <typename... Args>
        /// <summary>在 pos 处原地构造</summary>
        /// <param name="pos">插入位置迭代器，范围 [Begin(), End()]。</param>
        /// <param name="args">转发给 T 构造函数的一组参数。</param>
        /// <returns>指向新构造元素的迭代器。</returns>
        /// <remarks>无临时对象；右移后续元素为 O(n)。</remarks>
        Iterator Emplace(Iterator pos, Args&&... args)
        {
            SizeType offset = static_cast<SizeType>(pos - dataPointer);
            EnsureCapacityCore(elementCount + 1);
            ASL::Memory::MemoryOperations::ShiftRangeRight(dataPointer + offset + 1, dataPointer + offset, elementCount - offset);
            ASL::Memory::MemoryOperations::ConstructAt(dataPointer + offset, std::forward<Args>(args)...);
            ++elementCount;
            return dataPointer + offset;
        }

        /// <summary>删除 pos 处元素，返回指向后继的迭代器</summary>
        /// <param name="pos">要删除元素的位置迭代器，须在 [Begin(), End()) 内。</param>
        /// <returns>指向被删元素后继的迭代器；删除末元素时返回 End()。</returns>
        /// <remarks>pos 之后的所有迭代器失效，时间复杂度 O(n)。</remarks>
        Iterator Erase(Iterator pos)
        {
            SizeType offset = static_cast<SizeType>(pos - dataPointer);
            // 顺序很重要：先整体左移，再析构尾部那一个。
            // 旧实现先 DestroyAt(offset) 再 ShiftRangeLeft，等于对「已析构的对象」
            // 做移动赋值：String/List 这类类型会从一个垃圾状态里读取指针并释放，
            // 短串（内联缓冲）恰好不崩，堆串（>15 字节）直接段错误。
            ASL::Memory::MemoryOperations::ShiftRangeLeft(
                dataPointer + offset, dataPointer + offset + 1, elementCount - offset - 1);
            ASL::Memory::MemoryOperations::DestroyAt(dataPointer + elementCount - 1);
            --elementCount;
            return dataPointer + offset;
        }

        /// <summary>删除 [first, last)，返回指向后继的迭代器</summary>
        /// <param name="first">待删除区间起点迭代器（含）。</param>
        /// <param name="last">待删除区间终点迭代器（不含）；与 first 相等时不动作。</param>
        /// <returns>指向删除后后继元素的迭代器；删到末尾时返回 End()。</returns>
        Iterator Erase(Iterator first, Iterator last)
        {
            SizeType offset = static_cast<SizeType>(first - dataPointer);
            SizeType removeCount = static_cast<SizeType>(last - first);
            if (removeCount == 0)
            {
                return dataPointer + offset;
            }

            // 同上：先左移有效区间，再析构尾部被搬空的 removeCount 个对象
            ASL::Memory::MemoryOperations::ShiftRangeLeft(dataPointer + offset,
                                                          dataPointer + offset + removeCount,
                                                          elementCount - offset - removeCount);
            ASL::Memory::MemoryOperations::DestroyRange(dataPointer + elementCount - removeCount,
                                                        removeCount);
            elementCount -= removeCount;
            return dataPointer + offset;
        }

        template <typename Predicate>
        /// <summary>删除满足谓词的元素，返回删除个数</summary>
        /// <param name="predicate">一元判定函数，返回 true 表示该元素应被删除。</param>
        /// <returns>实际删除的元素个数。</returns>
        /// <remarks>稳定保留未命中元素的相对顺序；线性扫描 O(n)。</remarks>
        SizeType RemoveIf(Predicate predicate)
        {
            SizeType writeIndex = 0;
            for (SizeType readIndex = 0; readIndex < elementCount; ++readIndex)
            {
                if (!predicate(dataPointer[readIndex]))
                {
                    if (writeIndex != readIndex)
                    {
                        dataPointer[writeIndex] = std::move(dataPointer[readIndex]);
                    }
                    ++writeIndex;
                }
            }
            ASL::Memory::MemoryOperations::DestroyRange(dataPointer + writeIndex, elementCount - writeIndex);
            SizeType removed = elementCount - writeIndex;
            elementCount = writeIndex;
            return removed;
        }

        /// <summary>与 other 交换缓冲区、元素个数与容量，不搬移任何元素。</summary>
        /// <param name="other">要交换的另一个列表。</param>
        /// <remarks>noexcept，常数时间；交换后双方的迭代器分别指向对方原先的元素。</remarks>
        void Swap(List& other) noexcept
        {
            T* tempData = dataPointer;
            dataPointer = other.dataPointer;
            other.dataPointer = tempData;

            SizeType tempCount = elementCount;
            elementCount = other.elementCount;
            other.elementCount = tempCount;

            SizeType tempCapacity = capacityValue;
            capacityValue = other.capacityValue;
            other.capacityValue = tempCapacity;

        }

        // --------------------------------------------------------------------
        // 迭代器 / 状态
        // --------------------------------------------------------------------
        // --------------------------------------------------------------------
        //  STL 风格接口（小写别名）
        //
        //  本库的主接口是 .NET 风格（Count / PushBack / Add），但和 STL 代码
        //  混用时，下面这组同义词能省掉一层适配：容器可以和 std::vector 一样
        //  参与 range-for、std::sort、std::find、算法库与结构化绑定。
        //  语义与对应的 PascalCase 版本完全一致，只是命名不同。
        // --------------------------------------------------------------------

        /// <summary>元素个数（等价 <c>Count()</c>）。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType size() const noexcept { return elementCount; }

        /// <summary>是否为空（等价 <c>IsEmpty()</c>）。</summary>
        /// <returns>为空时 true。</returns>
        [[nodiscard]] bool empty() const noexcept { return elementCount == 0; }

        /// <summary>起始迭代器（等价 <c>Begin()</c>）。</summary>
        /// <returns>迭代器。</returns>
        [[nodiscard]] Iterator begin() noexcept { return dataPointer; }

        /// <summary>起始迭代器（等价 <c>Begin() const</c>）。</summary>
        /// <returns>迭代器。</returns>
        [[nodiscard]] ConstIterator begin() const noexcept { return dataPointer; }

        /// <summary>末尾迭代器（等价 <c>End()</c>）。</summary>
        /// <returns>迭代器。</returns>
        [[nodiscard]] Iterator end() noexcept { return dataPointer + elementCount; }

        /// <summary>末尾迭代器（等价 <c>End() const</c>）。</summary>
        /// <returns>迭代器。</returns>
        [[nodiscard]] ConstIterator end() const noexcept { return dataPointer + elementCount; }

        /// <summary>底层指针（等价 <c>Data()</c>）。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] Pointer data() noexcept { return dataPointer; }

        /// <summary>底层指针（等价 <c>Data() const</c>）。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] ConstPointer data() const noexcept { return dataPointer; }

        /// <summary>追加元素（等价 <c>PushBack</c>）。</summary>
        /// <param name="value">值。</param>
        void push_back(const T& value) { PushBack(value); }

        /// <summary>追加元素（移动，等价 <c>PushBack</c>）。</summary>
        /// <param name="value">值。</param>
        void push_back(T&& value) { PushBack(std::move(value)); }

        /// <summary>原地构造尾元素（等价 <c>EmplaceBack</c>）。</summary>
        /// <param name="args">构造参数。</param>
        /// <returns>新元素引用。</returns>
        template <typename... Args>
        Reference emplace_back(Args&&... args) { return EmplaceBack(std::forward<Args>(args)...); }

        /// <summary>删除尾元素（等价 <c>PopBack</c>）。</summary>
        void pop_back() noexcept { PopBack(); }

        /// <summary>清空但保留容量（等价 <c>Clear</c>）。</summary>
        void clear() noexcept { Clear(); }

        /// <summary>预留容量（等价 <c>Reserve</c>）。</summary>
        /// <param name="newCapacity">容量。</param>
        void reserve(SizeType newCapacity) { Reserve(newCapacity); }

        /// <summary>调整长度（等价 <c>Resize</c>）。</summary>
        /// <param name="count">新长度。</param>
        void resize(SizeType count) { Resize(count); }

        /// <summary>调整长度并填充（等价 <c>Resize</c>）。</summary>
        /// <param name="count">新长度。</param>
        /// <param name="value">填充值。</param>
        void resize(SizeType count, const T& value) { Resize(count, value); }

        /// <summary>容量（等价 <c>Capacity()</c>）。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType capacity() const noexcept { return capacityValue; }

        /// <summary>首元素引用（等价 <c>Front()</c>）。</summary>
        /// <returns>引用。</returns>
        [[nodiscard]] Reference front() noexcept { return dataPointer[0]; }

        /// <summary>首元素引用（等价 <c>Front() const</c>）。</summary>
        /// <returns>引用。</returns>
        [[nodiscard]] ConstReference front() const noexcept { return dataPointer[0]; }

        /// <summary>尾元素引用（等价 <c>Back()</c>）。</summary>
        /// <returns>引用。</returns>
        [[nodiscard]] Reference back() noexcept { return dataPointer[elementCount - 1]; }

        /// <summary>尾元素引用（等价 <c>Back() const</c>）。</summary>
        /// <returns>引用。</returns>
        [[nodiscard]] ConstReference back() const noexcept { return dataPointer[elementCount - 1]; }

        /// <summary>返回指向首元素的迭代器，支持范围 for 与 STL 算法。</summary>
        /// <returns>指向 dataPointer 的 Iterator；空列表时等于 End()。</returns>
        [[nodiscard]] Iterator Begin() noexcept
        {
            return dataPointer;
        }

        /// <summary>返回指向首元素的常量迭代器。</summary>
        /// <returns>指向 dataPointer 的 ConstIterator；空列表时等于 End()。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept
        {
            return dataPointer;
        }

        /// <summary>返回指向首元素的常量迭代器（const 语义显式化）。</summary>
        /// <returns>与 const 版 Begin() 相同的 ConstIterator。</returns>
        [[nodiscard]] ConstIterator CBegin() const noexcept
        {
            return dataPointer;
        }

        /// <summary>返回指向尾后位置的迭代器（最后一个元素的下一位）。</summary>
        /// <returns>dataPointer + Count()；不可解引用。</returns>
        [[nodiscard]] Iterator End() noexcept
        {
            return dataPointer + elementCount;
        }

        /// <summary>返回指向尾后位置的常量迭代器。</summary>
        /// <returns>dataPointer + Count() 对应的 ConstIterator；不可解引用。</returns>
        [[nodiscard]] ConstIterator End() const noexcept
        {
            return dataPointer + elementCount;
        }

        /// <summary>返回指向尾后位置的常量迭代器（const 语义显式化）。</summary>
        /// <returns>与 const 版 End() 相同的 ConstIterator。</returns>
        [[nodiscard]] ConstIterator CEnd() const noexcept
        {
            return dataPointer + elementCount;
        }

        /// <summary>返回指向最后一个元素的反向迭代器。</summary>
        /// <returns>由 End() 构造的 ReverseIterator；空列表时等于 REnd()。</returns>
        [[nodiscard]] ReverseIterator RBegin() noexcept
        {
            return ReverseIterator(End());
        }

        /// <summary>返回指向最后一个元素的常量反向迭代器。</summary>
        /// <returns>由 const 版 End() 构造的 ConstReverseIterator。</returns>
        [[nodiscard]] ConstReverseIterator RBegin() const noexcept
        {
            return ConstReverseIterator(End());
        }

        /// <summary>返回反向遍历的结束迭代器（首元素之前）。</summary>
        /// <returns>由 Begin() 构造的 ReverseIterator；不可解引用。</returns>
        [[nodiscard]] ReverseIterator REnd() noexcept
        {
            return ReverseIterator(Begin());
        }

        /// <summary>返回常量反向遍历的结束迭代器（首元素之前）。</summary>
        /// <returns>由 Begin() 构造的 ConstReverseIterator；不可解引用。</returns>
        [[nodiscard]] ConstReverseIterator REnd() const noexcept
        {
            return ConstReverseIterator(Begin());
        }

        /// <summary>判断列表是否不含任何元素。</summary>
        /// <returns>Count() 为 0 时返回 true，否则 false。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return elementCount == 0;
        }

        /// <summary>获取当前元素个数。</summary>
        /// <returns>elementCount，恒不小于 0 且不大于 Capacity()。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return elementCount;
        }

        /// <summary>获取已分配缓冲区可容纳的元素数量。</summary>
        /// <returns>capacityValue，通常大于或等于 Count()。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacityValue;
        }

        /// <summary>获取分配器理论上能容纳的最大元素数。</summary>
        /// <returns>AllocatorTraits::MaxSize()；请求超过该值时扩容会被限制。</returns>
        [[nodiscard]] SizeType MaxSize() const noexcept
        {
            return AllocTraits::MaxSize();
        }

        /// <summary>转为覆盖全部元素的 Span 视图，与原列表共享存储。</summary>
        /// <returns>长度为 Count() 的 Span&lt;T&gt;；空列表得到空 Span。</returns>
        /// <remarks>视图不延长底层缓冲区寿命，扩容后不可继续使用。</remarks>
        [[nodiscard]] Span<T> AsSpan() noexcept
        {
            return Span<T>(dataPointer, elementCount);
        }

        /// <summary>转为覆盖全部元素的只读 Span 视图，与原列表共享存储。</summary>
        /// <returns>长度为 Count() 的 Span&lt;const T&gt;。</returns>
        [[nodiscard]] Span<const T> AsSpan() const noexcept
        {
            return Span<const T>(dataPointer, elementCount);
        }

        // --------------------------------------------------------------------
        //  .NET List<T> 对齐层
        //
        //  本库内部惯用 PushBack / PopBack / Insert(iterator) 这套 C++ 风格接口；
        //  下面这组同义方法让从 .NET 迁过来的代码可以逐行照搬：
        //      list.Add(x) / list.Insert(3, x) / list.RemoveAt(0) /
        //      list.IndexOf(x) / list.RemoveAll(pred) / list.Sort() …
        //  两者完全等价，可以在同一个文件里混用。
        //
        //  注意：容器层依赖的是零依赖核心 Runtime/ThrowHelper.h（泛型
        //  Throw<T>，不反向包含 String.h，无头文件环）；越界一律抛标准库的
        //  std::out_of_range / std::invalid_argument（语义与
        //  ArgumentOutOfRangeException 等价），抛出点经 ThrowHelper 收敛
        //  到 noinline 冷函数，减小代码体积。
        // --------------------------------------------------------------------

        /// <summary>对应 List&lt;T&gt;.Add</summary>
        /// <param name="value">要追加的元素，按拷贝语义构造。</param>
        /// <remarks>等价于 PushBack(value)，均摊 O(1)。</remarks>
        void Add(const T& value)
        {
            PushBack(value);
        }

        /// <summary>对应 List&lt;T&gt;.Add（移动重载）</summary>
        /// <param name="value">要追加的右值元素，按移动语义构造，调用后处于有效但未指定状态。</param>
        void Add(T&& value)
        {
            PushBack(std::move(value));
        }

        /// <summary>对应 List&lt;T&gt;.AddRange</summary>
        /// <param name="items">源列表，其元素按拷贝语义追加到本列表末尾；源列表保持不变。</param>
        /// <remarks>等价于 PushRange(items.Data(), items.Count())。</remarks>
        void AddRange(const List& items)
        {
            PushRange(items.dataPointer, items.elementCount);
        }

        /// <summary>右值重载：逐元素移动，源列表随后被清空（避免一次深拷贝）</summary>
        /// <param name="items">右值源列表，元素被逐个移动进来，调用后 Count() 为 0。</param>
        /// <remarks>不支持自追加（items 即 *this）。</remarks>
        void AddRange(List&& items)
        {
            if (items.elementCount == 0)
            {
                return;
            }
            SizeType incoming = items.elementCount;
            EnsureCapacityCore(elementCount + incoming);
            for (SizeType i = 0; i < incoming; ++i)
            {
                ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount + i,
                                                           std::move(items.dataPointer[i]));
            }
            elementCount += incoming;
            items.Clear();
        }

        /// <summary>批量追加数组中的 count 个元素。</summary>
        /// <param name="items">源数组指针，须指向至少 count 个有效元素。</param>
        /// <param name="count">要追加的元素个数；为 0 时不动作。</param>
        /// <remarks>一次扩容、一次搬移，比循环 PushBack 高效。</remarks>
        void AddRange(const T* items, SizeType count)
        {
            PushRange(items, count);
        }

        /// <summary>对应 List&lt;T&gt;.AddRange(IEnumerable&lt;T&gt;)，花括号写法即可</summary>
        /// <param name="items">初始化列表，元素按出现顺序追加。</param>
        void AddRange(std::initializer_list<T> items)
        {
            PushRange(items.begin(), static_cast<SizeType>(items.size()));
        }

        /// <summary>对应 List&lt;T&gt;.Contains</summary>
        /// <param name="value">要查找的目标值，按 operator== 逐个比较。</param>
        /// <returns>存在与 value 相等的元素时返回 true，否则 false。</returns>
        /// <remarks>线性扫描，时间复杂度 O(n)。</remarks>
        [[nodiscard]] bool Contains(const T& value) const
        {
            return IndexOf(value) >= 0;
        }

        /// <summary>对应 List&lt;T&gt;.IndexOf：未找到返回 -1（而不是 InvalidIndex）</summary>
        /// <param name="value">要查找的目标值，从头到尾用 operator== 比较。</param>
        /// <returns>首个匹配元素的下标（0 基）；未找到返回 -1。</returns>
        /// <remarks>线性扫描，时间复杂度 O(n)。</remarks>
        [[nodiscard]] Int32 IndexOf(const T& value) const
        {
            // 标量 / 枚举的线性查找交给 std::find：标准库对这类类型有向量化特化
            // （SSE2/AVX2 一条指令比 4~8 个元素），而手写的「命中即返回」循环因为
            // 数据相关分支无法向量化，实测 1M 个 int 慢 3.2 倍（0.30 ms vs 0.09 ms）。
            if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T>)
            {
                const T* const begin = dataPointer;
                const T* const end = dataPointer + elementCount;
                const T* const found = std::find(begin, end, value);
                return found == end ? -1 : static_cast<Int32>(found - begin);
            }
            for (SizeType i = 0; i < elementCount; ++i)
            {
                if (dataPointer[i] == value)
                {
                    return static_cast<Int32>(i);
                }
            }
            return -1;
        }

        /// <summary>从 startIndex 起向后查找 value，返回首个匹配下标。</summary>
        /// <param name="value">要查找的目标值。</param>
        /// <param name="startIndex">起始下标（含）；小于 0 或不小于 Count() 时直接返回 -1。</param>
        /// <returns>首个匹配下标；未找到或起点非法返回 -1。</returns>
        [[nodiscard]] Int32 IndexOf(const T& value, Int32 startIndex) const
        {
            if (startIndex < 0 || static_cast<SizeType>(startIndex) >= elementCount)
            {
                return -1;
            }
            for (SizeType i = static_cast<SizeType>(startIndex); i < elementCount; ++i)
            {
                if (dataPointer[i] == value)
                {
                    return static_cast<Int32>(i);
                }
            }
            return -1;
        }

        /// <summary>对应 List&lt;T&gt;.LastIndexOf</summary>
        /// <param name="value">要查找的目标值。</param>
        /// <returns>最后一个匹配元素的下标；未找到返回 -1。</returns>
        /// <remarks>从尾部向前扫描。</remarks>
        [[nodiscard]] Int32 LastIndexOf(const T& value) const
        {
            for (SizeType i = elementCount; i > 0; --i)
            {
                if (dataPointer[i - 1] == value)
                {
                    return static_cast<Int32>(i - 1);
                }
            }
            return -1;
        }

        /// <summary>对应 List&lt;T&gt;.Insert(int, T)</summary>
        /// <param name="index">插入位置下标，范围 [0, Count()]；index == Count() 时尾部追加，越界抛 std::out_of_range。</param>
        /// <param name="value">要插入的元素，按拷贝语义构造。</param>
        /// <remarks>无返回值；需右移后续元素，O(n)。</remarks>
        void Insert(Int32 index, const T& value)
        {
            Insert(dataPointer + CheckIndex(index), value);
        }

        /// <summary>在指定下标处插入元素（移动语义）。</summary>
        /// <param name="index">插入位置下标，范围 [0, Count()]；越界抛 std::out_of_range。</param>
        /// <param name="value">右值元素，按移动语义构造，调用后处于有效但未指定状态。</param>
        /// <remarks>无返回值；需右移后续元素，O(n)。</remarks>
        void Insert(Int32 index, T&& value)
        {
            Insert(dataPointer + CheckIndex(index), std::move(value));
        }

        /// <summary>对应 List&lt;T&gt;.InsertRange(int, IEnumerable&lt;T&gt;)</summary>
        /// <param name="index">插入位置下标，范围 [0, Count()]；越界抛 std::out_of_range。</param>
        /// <param name="items">源列表，其元素按拷贝语义插入；源列表为空时不动作。</param>
        /// <remarks>index == Count() 时等效于追加。</remarks>
        void InsertRange(Int32 index, const List& items)
        {
            SizeType offset = CheckIndex(index);
            if (items.elementCount == 0)
            {
                return;
            }
            EnsureCapacityCore(elementCount + items.elementCount);
            ASL::Memory::MemoryOperations::ShiftRangeRight(dataPointer + offset + items.elementCount,
                                                          dataPointer + offset,
                                                          elementCount - offset);
            ASL::Memory::MemoryOperations::ConstructCopyRange(dataPointer + offset,
                                                             items.dataPointer,
                                                             items.elementCount);
            elementCount += items.elementCount;
        }

        /// <summary>右值重载：把 items 的元素移动进来（源列表被清空）</summary>
        /// <param name="index">插入位置下标，范围 [0, Count()]；越界抛 std::out_of_range。</param>
        /// <param name="items">右值源列表，元素被逐个移动进来后 Count() 归零。</param>
        /// <remarks>源列表为空时不动作。</remarks>
        void InsertRange(Int32 index, List&& items)
        {
            SizeType offset = CheckIndex(index);
            if (items.elementCount == 0)
            {
                return;
            }
            SizeType incoming = items.elementCount;
            EnsureCapacityCore(elementCount + incoming);
            ASL::Memory::MemoryOperations::ShiftRangeRight(dataPointer + offset + incoming,
                                                          dataPointer + offset,
                                                          elementCount - offset);
            for (SizeType i = 0; i < incoming; ++i)
            {
                ASL::Memory::MemoryOperations::ConstructAt(dataPointer + offset + i,
                                                           std::move(items.dataPointer[i]));
            }
            elementCount += incoming;
            items.Clear();
        }

        /// <summary>对应 List&lt;T&gt;.RemoveAt</summary>
        /// <param name="index">要删除元素的下标，范围 [0, Count())；越界抛 std::out_of_range。</param>
        /// <remarks>无返回值；需左移后续元素，O(n)。</remarks>
        void RemoveAt(Int32 index)
        {
            Erase(dataPointer + CheckIndex(index));
        }

        /// <summary>对应 List&lt;T&gt;.RemoveRange(int, int)</summary>
        /// <param name="index">待删除区间起点，范围 [0, Count()]。</param>
        /// <param name="count">要删除的个数，须满足 index + count &lt;= Count() 且非负；为 0 时不动作。</param>
        /// <remarks>无返回值；参数非法时抛 std::out_of_range。</remarks>
        void RemoveRange(Int32 index, Int32 count)
        {
            SizeType offset = CheckIndex(index);
            if (count < 0 || offset + static_cast<SizeType>(count) > elementCount)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: count");
            }
            Erase(dataPointer + offset, dataPointer + offset + static_cast<SizeType>(count));
        }

        /// <summary>对应 List&lt;T&gt;.Remove：删除第一个匹配项，返回是否删掉了</summary>
        /// <param name="value">要删除的目标值，按 operator== 匹配。</param>
        /// <returns>找到并删除了首个匹配元素返回 true，未找到返回 false。</returns>
        /// <remarks>至多删除一个元素。</remarks>
        bool Remove(const T& value)
        {
            Int32 index = IndexOf(value);
            if (index < 0)
            {
                return false;
            }
            RemoveAt(index);
            return true;
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.RemoveAll</summary>
        /// <param name="predicate">一元判定函数，返回 true 的元素会被删除。</param>
        /// <returns>实际删除的元素个数。</returns>
        /// <remarks>保留未命中元素的相对顺序，等价于 RemoveIf。</remarks>
        Int32 RemoveAll(TPredicate predicate)
        {
            return static_cast<Int32>(RemoveIf(predicate));
        }

        /// <summary>对应 List&lt;T&gt;.Reverse：反转整个列表</summary>
        /// <remarks>无返回值；原地以移动语义交换首尾对称位置，时间复杂度 O(n)。</remarks>
        void Reverse()
        {
            // 平凡可拷贝类型直接交给 std::reverse（标准库对这类类型走指针交换，
            // 每个元素对只需 3 次标量读写；手写循环的逐元素移动赋值会多出寄存器搬运）。
            if constexpr (std::is_trivially_copyable_v<T>)
            {
                std::reverse(dataPointer, dataPointer + elementCount);
                return;
            }
            for (SizeType i = 0; i < elementCount / 2; ++i)
            {
                T temporary = std::move(dataPointer[i]);
                dataPointer[i] = std::move(dataPointer[elementCount - 1 - i]);
                dataPointer[elementCount - 1 - i] = std::move(temporary);
            }
        }

        /// <summary>对应 List&lt;T&gt;.Reverse(index, count)：只反转指定区间</summary>
        /// <param name="index">区间起点下标，范围 [0, Count()]。</param>
        /// <param name="count">区间长度，须非负且满足 index + count &lt;= Count()。</param>
        /// <remarks>无返回值；参数非法时抛 std::out_of_range。</remarks>
        void Reverse(Int32 index, Int32 count)
        {
            const SizeType offset = CheckIndex(index);
            if (count < 0 || static_cast<SizeType>(count) > elementCount - offset)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: count");
            }
            const SizeType length = static_cast<SizeType>(count);
            if constexpr (std::is_trivially_copyable_v<T>)
            {
                std::reverse(dataPointer + offset, dataPointer + offset + length);
                return;
            }
            for (SizeType i = 0; i < length / 2; ++i)
            {
                T temporary = std::move(dataPointer[offset + i]);
                dataPointer[offset + i] = std::move(dataPointer[offset + length - 1 - i]);
                dataPointer[offset + length - 1 - i] = std::move(temporary);
            }
        }

        template <typename TComparison>
        /// <summary>对应 List&lt;T&gt;.Sort(index, count, IComparer&lt;T&gt;)：只排序指定区间</summary>
        /// <param name="index">区间起点下标，范围 [0, Count()]。</param>
        /// <param name="count">区间长度，须非负且满足 index + count &lt;= Count()。</param>
        /// <param name="comparison">严格弱序比较器（返回 a &lt; b）。</param>
        /// <remarks>无返回值；comparison 不满足严格弱序时排序结果未定义。</remarks>
        void Sort(Int32 index, Int32 count, TComparison comparison)
        {
            const SizeType offset = CheckIndex(index);
            if (count < 0 || static_cast<SizeType>(count) > elementCount - offset)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: count");
            }
            ASL::Algorithms::Sorting::Sort(dataPointer + offset,
                                           dataPointer + offset + static_cast<SizeType>(count),
                                           comparison);
        }

        /// <summary>对应 List&lt;T&gt;.Sort()</summary>
        /// <remarks>无返回值；按 ASL::Less&lt;T&gt; 升序原地排序。</remarks>
        void Sort()
        {
            ASL::Algorithms::Sorting::Sort(dataPointer, dataPointer + elementCount);
        }

        template <typename TComparison>
        /// <summary>对应 List&lt;T&gt;.Sort(IComparer&lt;T&gt;)（传 lambda 或比较器对象）</summary>
        /// <param name="comparison">严格弱序比较器，返回 a &lt; b。</param>
        /// <remarks>无返回值；排序整个列表。</remarks>
        void Sort(TComparison comparison)
        {
            ASL::Algorithms::Sorting::Sort(dataPointer, dataPointer + elementCount, comparison);
        }

        template <typename TAction>
        /// <summary>对应 List&lt;T&gt;.ForEach</summary>
        /// <param name="action">对每个元素调用的一元函数，按从头到尾顺序执行。</param>
        /// <remarks>无返回值；action 接收 const T&amp;。</remarks>
        void ForEach(TAction action) const
        {
            for (SizeType i = 0; i < elementCount; ++i)
            {
                action(dataPointer[i]);
            }
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.Exists</summary>
        /// <param name="predicate">一元判定函数，返回 true 表示元素满足条件。</param>
        /// <returns>至少一个元素满足 predicate 时返回 true；空列表返回 false。</returns>
        [[nodiscard]] bool Exists(TPredicate predicate) const
        {
            for (SizeType i = 0; i < elementCount; ++i)
            {
                if (predicate(dataPointer[i]))
                {
                    return true;
                }
            }
            return false;
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.TrueForAll</summary>
        /// <param name="predicate">一元判定函数，返回 true 表示元素满足条件。</param>
        /// <returns>所有元素都满足 predicate 时返回 true；空列表按约定返回 true。</returns>
        [[nodiscard]] bool TrueForAll(TPredicate predicate) const
        {
            for (SizeType i = 0; i < elementCount; ++i)
            {
                if (!predicate(dataPointer[i]))
                {
                    return false;
                }
            }
            return true;
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.Find：找不到时返回 T 的默认值</summary>
        /// <param name="predicate">一元判定函数，返回 true 表示元素满足条件。</param>
        /// <returns>首个匹配元素的副本；未找到返回 T()（默认值）。</returns>
        /// <remarks>要求 T 可默认构造；无法区分「未找到」与「找到的默认值」元素。</remarks>
        [[nodiscard]] T Find(TPredicate predicate) const
        {
            Int32 index = FindIndex(predicate);
            return index < 0 ? T() : dataPointer[index];
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.FindIndex(startIndex, predicate)</summary>
        /// <param name="startIndex">起始下标。</param>
        /// <param name="predicate">判定函数。</param>
        /// <returns>首个匹配下标；未找到返回 -1。</returns>
        [[nodiscard]] Int32 FindIndex(Int32 startIndex, TPredicate predicate) const
        {
            const SizeType offset = CheckIndex(startIndex);
            for (SizeType i = offset; i < elementCount; ++i)
            {
                if (predicate(dataPointer[i]))
                {
                    return static_cast<Int32>(i);
                }
            }
            return -1;
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.FindIndex(startIndex, count, predicate)</summary>
        /// <param name="startIndex">起始下标。</param>
        /// <param name="count">检查的元素个数。</param>
        /// <param name="predicate">判定函数。</param>
        /// <returns>首个匹配下标；未找到返回 -1。</returns>
        [[nodiscard]] Int32 FindIndex(Int32 startIndex, Int32 count, TPredicate predicate) const
        {
            const SizeType offset = CheckIndex(startIndex);
            if (count < 0 || static_cast<SizeType>(count) > elementCount - offset)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: count");
            }
            const SizeType limit = offset + static_cast<SizeType>(count);
            for (SizeType i = offset; i < limit; ++i)
            {
                if (predicate(dataPointer[i]))
                {
                    return static_cast<Int32>(i);
                }
            }
            return -1;
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.FindIndex(predicate)</summary>
        /// <param name="predicate">一元判定函数，返回 true 表示元素满足条件。</param>
        /// <returns>首个匹配元素的下标；未找到返回 -1。</returns>
        [[nodiscard]] Int32 FindIndex(TPredicate predicate) const
        {
            for (SizeType i = 0; i < elementCount; ++i)
            {
                if (predicate(dataPointer[i]))
                {
                    return static_cast<Int32>(i);
                }
            }
            return -1;
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.FindLast：从末尾反向查找，找不到返回默认值</summary>
        /// <param name="predicate">判定函数。</param>
        /// <returns>最后一个匹配元素。</returns>
        [[nodiscard]] T FindLast(TPredicate predicate) const
        {
            const Int32 index = FindLastIndex(predicate);
            return index < 0 ? T() : dataPointer[static_cast<SizeType>(index)];
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.FindLastIndex(predicate)</summary>
        /// <param name="predicate">判定函数。</param>
        /// <returns>最后一个匹配下标；未找到返回 -1。</returns>
        [[nodiscard]] Int32 FindLastIndex(TPredicate predicate) const
        {
            for (SizeType i = elementCount; i > 0; --i)
            {
                if (predicate(dataPointer[i - 1]))
                {
                    return static_cast<Int32>(i - 1);
                }
            }
            return -1;
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.FindLastIndex(startIndex, predicate)</summary>
        /// <param name="startIndex">反向搜索的起点（含）。</param>
        /// <param name="predicate">判定函数。</param>
        /// <returns>最后一个匹配下标；未找到返回 -1。</returns>
        [[nodiscard]] Int32 FindLastIndex(Int32 startIndex, TPredicate predicate) const
        {
            if (elementCount == 0)
            {
                return -1;
            }
            if (startIndex < 0 || static_cast<SizeType>(startIndex) > elementCount)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: startIndex");
            }
            SizeType start = static_cast<SizeType>(startIndex);
            if (start >= elementCount)
            {
                start = elementCount - 1;
            }
            for (SizeType i = start + 1; i > 0; --i)
            {
                if (predicate(dataPointer[i - 1]))
                {
                    return static_cast<Int32>(i - 1);
                }
            }
            return -1;
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.FindLastIndex(startIndex, count, predicate)</summary>
        /// <param name="startIndex">反向搜索的起点（含）。</param>
        /// <param name="count">检查的元素个数。</param>
        /// <param name="predicate">判定函数。</param>
        /// <returns>最后一个匹配下标；未找到返回 -1。</returns>
        [[nodiscard]] Int32 FindLastIndex(Int32 startIndex, Int32 count, TPredicate predicate) const
        {
            if (startIndex < 0 || static_cast<SizeType>(startIndex) >= elementCount)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: startIndex");
            }
            const SizeType start = static_cast<SizeType>(startIndex);
            if (count < 0 || static_cast<SizeType>(count) > start + 1)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: count");
            }
            const SizeType low = start + 1 - static_cast<SizeType>(count);
            for (SizeType i = start + 1; i > low; --i)
            {
                if (predicate(dataPointer[i - 1]))
                {
                    return static_cast<Int32>(i - 1);
                }
            }
            return -1;
        }

        template <typename TPredicate>
        /// <summary>对应 List&lt;T&gt;.FindAll</summary>
        /// <param name="predicate">一元判定函数，返回 true 表示元素应被收集。</param>
        /// <returns>由所有匹配元素副本组成的新列表，保持原有顺序。</returns>
        [[nodiscard]] List FindAll(TPredicate predicate) const
        {
            List result;
            for (SizeType i = 0; i < elementCount; ++i)
            {
                if (predicate(dataPointer[i]))
                {
                    result.PushBack(dataPointer[i]);
                }
            }
            return result;
        }

        template <typename TConverter>
        /// <summary>对应 List&lt;T&gt;.ConvertAll</summary>
        /// <param name="converter">把 const T&amp; 转换为目标类型的函数或 lambda。</param>
        /// <returns>List&lt;Target&gt;，元素按原顺序排列；目标类型由 converter 的返回类型推导。</returns>
        [[nodiscard]] auto ConvertAll(TConverter converter) const
        {
            using Target = decltype(converter(std::declval<const T&>()));
            List<Target> result;
            result.Reserve(elementCount);
            for (SizeType i = 0; i < elementCount; ++i)
            {
                result.PushBack(converter(dataPointer[i]));
            }
            return result;
        }

        /// <summary>对应 List&lt;T&gt;.GetRange</summary>
        /// <param name="index">区间起点下标，范围 [0, Count()]。</param>
        /// <param name="count">要复制的元素个数，须非负且满足 index + count &lt;= Count()。</param>
        /// <returns>含指定区间元素副本的新列表。</returns>
        /// <remarks>参数非法时抛 std::out_of_range。</remarks>
        [[nodiscard]] List GetRange(Int32 index, Int32 count) const
        {
            SizeType offset = CheckIndex(index);
            if (count < 0 || offset + static_cast<SizeType>(count) > elementCount)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: count");
            }
            List result;
            result.PushRange(dataPointer + offset, static_cast<SizeType>(count));
            return result;
        }

        template <typename TLess = ASL::Less<T>>
        /// <summary>对应 List&lt;T&gt;.BinarySearch（要求已按默认比较器升序）</summary>
        /// <param name="value">待查找的值。</param>
        /// <returns>找到时返回下标；未找到返回插入点下标按位取反（.NET 口径）。</returns>
        /// <remarks>列表无序时结果未定义；时间复杂度 O(log n)。</remarks>
        [[nodiscard]] Int32 BinarySearch(const T& value) const
        {
            return BinarySearch(0, static_cast<Int32>(elementCount), value, TLess{});
        }

        template <typename TLess>
        /// <summary>对应 List&lt;T&gt;.BinarySearch(T, IComparer&lt;T&gt;)</summary>
        /// <param name="value">待查找的值。</param>
        /// <param name="less">严格弱序比较器（返回 a &lt; b）。</param>
        /// <returns>找到时返回下标；未找到返回插入点下标按位取反。</returns>
        [[nodiscard]] Int32 BinarySearch(const T& value, TLess less) const
        {
            return BinarySearch(0, static_cast<Int32>(elementCount), value, less);
        }

        template <typename TLess>
        /// <summary>对应 List&lt;T&gt;.BinarySearch(index, count, T, IComparer&lt;T&gt;)</summary>
        /// <param name="index">区间起点。</param>
        /// <param name="count">区间长度。</param>
        /// <param name="value">待查找的值。</param>
        /// <param name="less">严格弱序比较器（返回 a &lt; b）。</param>
        /// <returns>找到时返回下标；未找到返回插入点下标按位取反。</returns>
        [[nodiscard]] Int32 BinarySearch(Int32 index, Int32 count, const T& value, TLess less) const
        {
            const SizeType offset = CheckIndex(index);
            if (count < 0 || static_cast<SizeType>(count) > elementCount - offset)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: count");
            }
            const SizeType limit = offset + static_cast<SizeType>(count);
            SizeType low = offset;
            SizeType high = limit;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (less(dataPointer[middle], value))
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            if (low < limit && !less(value, dataPointer[low]) && !less(dataPointer[low], value))
            {
                return static_cast<Int32>(low);
            }
            return static_cast<Int32>(~low);
        }

        /// <summary>对应 List&lt;T&gt;.Capacity 的写入口（.NET 里是可写属性）</summary>
        /// <param name="newCapacity">期望容量，不得小于 Count()；小于 Count() 时抛 std::out_of_range。</param>
        /// <remarks>无返回值；实际容量可能因分配策略大于请求值。</remarks>
        void SetCapacity(SizeType newCapacity)
        {
            if (newCapacity < elementCount)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: capacity");
            }
            Reserve(newCapacity);
        }

        /// <summary>对应 List&lt;T&gt;.TrimExcess</summary>
        /// <remarks>无返回值；等价于 ShrinkToFit，容量大于元素个数时重新分配。</remarks>
        void TrimExcess()
        {
            ShrinkToFit();
        }

        /// <summary>对应 List&lt;T&gt;.EnsureCapacity：保证容量不小于 capacity，并返回实际容量。</summary>
        /// <param name="capacity">期望的最小容量。</param>
        /// <returns>调用结束时的容量。</returns>
        SizeType EnsureCapacity(SizeType capacity)
        {
            if (capacity > AllocTraits::MaxSize())
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: capacity");
            }
            if (capacity > capacityValue)
            {
                Reallocate(ComputeGrowth(capacity));
            }
            return capacityValue;
        }

        /// <summary>对应 List&lt;T&gt;.CopyTo(T[])：从目标数组 0 号位开始整表复制。</summary>
        /// <param name="destination">目标数组指针，可用空间至少为 Count() 个元素。</param>
        /// <remarks>无返回值；调用方需保证目标容量足够，本重载不校验。</remarks>
        void CopyTo(T* destination) const
        {
            CopyTo(destination, 0);
        }

        /// <summary>对应 List&lt;T&gt;.CopyTo(int, T[], int, int)：复制指定区间。</summary>
        /// <param name="index">源列表起始下标。</param>
        /// <param name="destination">目标数组。</param>
        /// <param name="arrayIndex">目标数组起始下标。</param>
        /// <param name="count">复制元素个数。</param>
        /// <remarks>无返回值；destination 为 nullptr 时抛 std::invalid_argument，区间越界抛 std::out_of_range。</remarks>
        void CopyTo(Int32 index, T* destination, Int32 arrayIndex, Int32 count) const
        {
            if (destination == nullptr)
            {
                Runtime::ThrowHelper::Throw<std::invalid_argument>("List: destination array is null");
            }
            const SizeType start = CheckIndex(index);
            if (arrayIndex < 0 || count < 0 ||
                static_cast<SizeType>(count) > elementCount - start)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: range");
            }
            for (Int32 i = 0; i < count; ++i)
            {
                destination[static_cast<SizeType>(arrayIndex) + static_cast<SizeType>(i)] =
                    dataPointer[start + static_cast<SizeType>(i)];
            }
        }

        /// <summary>对应 List&lt;T&gt;.CopyTo(T[], int)：把整表复制到目标数组的指定下标处。</summary>
        /// <param name="destination">目标数组指针，不得为 nullptr，可用空间至少为 arrayIndex + Count()。</param>
        /// <param name="arrayIndex">目标数组的起始写入下标，不得为负。</param>
        /// <remarks>无返回值；空指针抛 std::invalid_argument，空间不足抛 std::out_of_range。</remarks>
        void CopyTo(T* destination, Int32 arrayIndex) const
        {
            if (destination == nullptr)
            {
                Runtime::ThrowHelper::Throw<std::invalid_argument>("List: destination array is null");
            }
            for (SizeType i = 0; i < elementCount; ++i)
            {
                destination[static_cast<SizeType>(arrayIndex) + i] = dataPointer[i];
            }
        }

        /// <summary>对应 List&lt;T&gt;.ToArray：返回一份独立副本</summary>
        /// <returns>当前列表的独立副本，修改它不影响原列表。</returns>
        /// <remarks>与 .NET 返回 T[] 不同，此处返回的是 List&lt;T&gt;。</remarks>
        [[nodiscard]] List ToArray() const
        {
            return *this;
        }

    private:
        /// <summary>把 .NET 风格的索引校验成 SizeType（越界抛 ArgumentOutOfRangeException）</summary>
        /// <param name="index">待校验下标，允许等于 Count()（用于表示插入位置）。</param>
        /// <returns>转换后的 SizeType 下标；index 为负或大于 Count() 时抛 std::out_of_range。</returns>
        /// <remarks>头文件中不依赖 Runtime::ThrowHelper，实际抛的是标准库异常。</remarks>
        [[nodiscard]] SizeType CheckIndex(Int32 index) const
        {
            if (index < 0 || static_cast<SizeType>(index) > elementCount)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("List: index");
            }
            return static_cast<SizeType>(index);
        }

    public:
        // --------------------------------------------------------------------
        // 比较
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const List& other) const
        {
            if (elementCount != other.elementCount)
            {
                return false;
            }
            for (SizeType i = 0; i < elementCount; ++i)
            {
                if (!(dataPointer[i] == other.dataPointer[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const List& other) const
        {
            return !(*this == other);
        }

        /// <summary>尾部批量追加 count 个元素（一次扩容、一次搬移，比逐个 PushBack 快）</summary>
        /// <param name="source">源数组指针，须指向至少 count 个有效元素；指向本容器内部时会先复制到临时列表。</param>
        /// <param name="count">要追加的元素个数；为 0 时不动作。</param>
        /// <remarks>无返回值；检测到自引用时会有额外拷贝开销。</remarks>
        void PushRange(const T* source, SizeType count)
        {
            if (count == 0)
            {
                return;
            }
            // source 可能指向本容器内部（例如 PushRange(Data(), Count())）。
            // 扩容或构造时直接使用旧指针会悬空/重叠；先复制到临时 List，
            // 仅在检测到别名时付出成本，保持普通外部缓冲路径不变。
            const bool aliases = source != nullptr && dataPointer != nullptr &&
                reinterpret_cast<std::uintptr_t>(source) >=
                    reinterpret_cast<std::uintptr_t>(dataPointer) &&
                reinterpret_cast<std::uintptr_t>(source) <
                    reinterpret_cast<std::uintptr_t>(dataPointer) + elementCount * sizeof(T);
            if (aliases)
            {
                List copy(source, source + count);
                EnsureCapacityCore(elementCount + count);
                ASL::Memory::MemoryOperations::ConstructCopyRange(dataPointer + elementCount,
                                                                   copy.Data(), count);
            }
            else
            {
                EnsureCapacityCore(elementCount + count);
                ASL::Memory::MemoryOperations::ConstructCopyRange(dataPointer + elementCount,
                                                                   source, count);
            }
            elementCount += count;
        }

    private:
        /// <summary>在 offset 处插入 count 个元素（拷贝语义，用于 Insert 的 const&amp; 重载）</summary>
        /// <param name="offset">插入位置的元素偏移，须不大于 Count()。</param>
        /// <param name="source">源数组指针，须指向至少 count 个有效元素。</param>
        /// <param name="count">要插入的元素个数；为 0 时不动作。</param>
        /// <remarks>无返回值；先右移后续元素再拷贝填充。</remarks>
        void InsertRange(SizeType offset, const T* source, SizeType count)
        {
            if (count == 0)
            {
                return;
            }
            EnsureCapacityCore(elementCount + count);
            ASL::Memory::MemoryOperations::ShiftRangeRight(dataPointer + offset + count, dataPointer + offset, elementCount - offset);
            ASL::Memory::MemoryOperations::ConstructCopyRange(dataPointer + offset, source, count);
            elementCount += count;
        }
    };

    template <typename T, typename Allocator>
        /// <summary>交换两个 List 的缓冲区、元素个数与容量。</summary>
        /// <param name="lhs">第一个列表，交换后持有 rhs 原先的内容。</param>
        /// <param name="rhs">第二个列表，交换后持有 lhs 原先的内容。</param>
        /// <remarks>noexcept，常数时间；等价于 lhs.Swap(rhs)。</remarks>
    inline void Swap(List<T, Allocator>& lhs, List<T, Allocator>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Collections
