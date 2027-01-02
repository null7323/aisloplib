#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Collections/StaticVector.h
//  StaticVector<T, N> / SmallVector<T, InlineCapacity>
//  —— Boost.Container 的 static_vector / small_vector 风格容器
//
//  设计要点
//  --------------------------------------------------------------------------
//  * StaticVector 的 N 个元素永远在对象内部（alignas(T) 的字节缓冲 +
//    placement new），没有任何堆分配；满了继续 PushBack 会抛异常。
//  * SmallVector 先使用同样大小的内联缓冲，超限后切到堆并保留值语义；
//    这与 BasicString 的 SSO 是同一套思路，短向量完全零分配。
//  * 两者都不要求 T 可默认构造：元素只在真正插入时才构造。
//  * 与库内其他容器一致，堆分配走 Memory::AllocatorTraits<Allocator>，
//    元素构造/销毁走 MemoryOperations，支持 move-only 类型。
// ============================================================================

#include "../Core/Types.h"
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"
#include "Span.h"

#include <initializer_list>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace ASL::Collections
{
    namespace StaticVectorImplementation
    {
        /// <summary>按"两个指针减一个字节"的预算计算默认内联容量。</summary>
        template <typename T>
        inline constexpr SizeType DefaultInlineCapacity =
            ((2 * sizeof(void*) - 1) / sizeof(T)) > 0
                ? ((2 * sizeof(void*) - 1) / sizeof(T)) : 1;
    }  // namespace StaticVectorImplementation

    // ========================================================================
    //  StaticVector：固定容量、永不分配
    // ========================================================================
    template <typename T, SizeType Capacity>
    /// <summary>类型 <c>StaticVector</c>：职责与用法见下列公开成员。</summary>
    class StaticVector
    {
        static_assert(Capacity > 0, "StaticVector capacity must be positive");

    private:
        /// <summary>保存 <c>storage</c> 的状态；类型与取值范围见声明。</summary>
        alignas(T) Byte storage[sizeof(T) * Capacity];
        /// <summary>保存 <c>elementCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType elementCount = 0;

        /// <summary>把字节缓冲当作 T 数组（对象由 placement new 创建）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* DataPointer() noexcept
        {
            return std::launder(reinterpret_cast<T*>(storage));
        }

        /// <summary>把字节缓冲当作 T 数组（只读）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* DataPointer() const noexcept
        {
            return std::launder(reinterpret_cast<const T*>(storage));
        }

        /// <summary>销毁全部元素。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DestroyAll() noexcept
        {
            ASL::Memory::MemoryOperations::DestroyRange(DataPointer(), elementCount);
            elementCount = 0;
        }

    public:
        /// <summary>提供 <c>StaticVector</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StaticVector() noexcept = default;

        /// <summary>从初始化列表构造。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StaticVector(std::initializer_list<T> values)
        {
            for (const T& value : values)
            {
                EmplaceBack(value);
            }
        }

        /// <summary>深拷贝构造。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StaticVector(const StaticVector& other)
        {
            for (SizeType i = 0; i < other.elementCount; ++i)
            {
                EmplaceBack(other[i]);
            }
        }

        /// <summary>移动构造（源容器被清空）。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StaticVector(StaticVector&& other)
        {
            for (SizeType i = 0; i < other.elementCount; ++i)
            {
                EmplaceBack(std::move(other[i]));
            }
            other.DestroyAll();
        }

        /// <summary>提供 <c>~StaticVector</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~StaticVector() noexcept
        {
            DestroyAll();
        }

        /// <summary>拷贝赋值。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StaticVector& operator=(const StaticVector& other)
        {
            if (this != &other)
            {
                DestroyAll();
                for (SizeType i = 0; i < other.elementCount; ++i)
                {
                    EmplaceBack(other[i]);
                }
            }
            return *this;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StaticVector& operator=(StaticVector&& other)
        {
            if (this != &other)
            {
                DestroyAll();
                for (SizeType i = 0; i < other.elementCount; ++i)
                {
                    EmplaceBack(std::move(other[i]));
                }
                other.DestroyAll();
            }
            return *this;
        }

        /// <summary>编译期容量。</summary>
        static constexpr SizeType CapacityValue = Capacity;

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return Capacity; }

        /// <summary>当前元素个数。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return elementCount; }

        /// <summary>固定容量。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType CapacityCount() const noexcept { return Capacity; }

        /// <summary>是否为空。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return elementCount == 0; }

        /// <summary>是否已满。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] bool IsFull() const noexcept { return elementCount == Capacity; }

        /// <summary>首元素地址。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] T* Data() noexcept { return DataPointer(); }

        /// <summary>首元素地址（只读）。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] const T* Data() const noexcept { return DataPointer(); }

        /// <summary>迭代器起点。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] T* Begin() noexcept { return DataPointer(); }

        /// <summary>迭代器终点。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] T* End() noexcept { return DataPointer() + elementCount; }

        /// <summary>只读迭代器起点。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] const T* Begin() const noexcept { return DataPointer(); }

        /// <summary>只读迭代器终点。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] const T* End() const noexcept { return DataPointer() + elementCount; }

        /// <summary>按索引取元素（无边界检查）。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] T& operator[](SizeType index) noexcept { return DataPointer()[index]; }

        /// <summary>按索引取元素（只读，无边界检查）。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const noexcept { return DataPointer()[index]; }

        /// <summary>按索引取元素（越界抛 std::out_of_range）。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] T& At(SizeType index)
        {
            if (index >= elementCount) { Runtime::ThrowHelper::Throw<std::out_of_range>("StaticVector: index"); }
            return DataPointer()[index];
        }

        /// <summary>首元素。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] T& Front() noexcept { return DataPointer()[0]; }

        /// <summary>末元素。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] T& Back() noexcept { return DataPointer()[elementCount - 1]; }

        template <typename... Args>
        /// <summary>原地构造并追加；容量已满时抛 std::out_of_range。</summary>
        /// <param name="args">构造参数。</param>
        /// <returns>新元素的引用。</returns>
        T& EmplaceBack(Args&&... args)
        {
            if (elementCount == Capacity)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("StaticVector: capacity exceeded");
            }
            T* destination = DataPointer() + elementCount;
            ASL::Memory::MemoryOperations::ConstructAt(destination,
                                                       std::forward<Args>(args)...);
            ++elementCount;
            return *destination;
        }

        /// <summary>追加一个元素。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        void PushBack(const T& value) { EmplaceBack(value); }

        /// <summary>追加一个元素（移动语义）。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        void PushBack(T&& value) { EmplaceBack(std::move(value)); }

        /// <summary>追加元素（STL 风格别名，等价 <c>PushBack</c>）。</summary>
        /// <param name="value">值。</param>
        void push_back(const T& value) { PushBack(value); }

        /// <summary>追加元素（移动，STL 风格别名）。</summary>
        /// <param name="value">值。</param>
        void push_back(T&& value) { PushBack(std::move(value)); }

        /// <summary>原地构造尾元素（STL 风格别名）。</summary>
        /// <param name="args">构造参数。</param>
        /// <returns>新元素引用。</returns>
        template <typename... Args>
        T& emplace_back(Args&&... args) { return EmplaceBack(std::forward<Args>(args)...); }

        /// <summary>元素个数（STL 风格别名，等价 <c>Count()</c>）。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType size() const noexcept { return elementCount; }

        /// <summary>是否为空（STL 风格别名，等价 <c>IsEmpty()</c>）。</summary>
        /// <returns>为空时 true。</returns>
        [[nodiscard]] bool empty() const noexcept { return elementCount == 0; }

        /// <summary>移除末元素。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        void PopBack() noexcept
        {
            if (elementCount == 0) { return; }
            --elementCount;
            ASL::Memory::MemoryOperations::DestroyAt(DataPointer() + elementCount);
        }

        /// <summary>清空。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        void Clear() noexcept { DestroyAll(); }

        /// <summary>调整元素个数（新增元素要求 T 可默认构造）。</summary>
        /// <param name="newCount">新的元素个数。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        void Resize(SizeType newCount)
        {
            static_assert(std::is_default_constructible_v<T>,
                          "StaticVector::Resize requires a default-constructible T");
            if (newCount > Capacity)
            {
                Runtime::ThrowHelper::Throw<std::out_of_range>("StaticVector: capacity exceeded");
            }
            while (elementCount > newCount) { PopBack(); }
            while (elementCount < newCount) { EmplaceBack(); }
        }

        /// <summary>转成 Span 视图（不拷贝）。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Span<T> AsSpan() noexcept { return Span<T>(DataPointer(), elementCount); }

        /// <summary>转成只读 Span 视图（不拷贝）。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Span<const T> AsSpan() const noexcept
        {
            return Span<const T>(DataPointer(), elementCount);
        }
    };

    // ========================================================================
    //  SmallVector：内联缓冲 + 堆回退
    // ========================================================================
    template <typename T,
              SizeType InlineCapacity = StaticVectorImplementation::DefaultInlineCapacity<T>,
              typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>SmallVector</c>：职责与用法见下列公开成员。</summary>
    class SmallVector
    {
        static_assert(InlineCapacity > 0, "SmallVector inline capacity must be positive");

    private:
        /// <summary>别名 <c>AllocTraits</c>：等价于声明中的目标类型。</summary>
        using AllocTraits = ASL::Memory::AllocatorTraits<Allocator>;

        /// <summary>保存 <c>inlineStorage</c> 的状态；类型与取值范围见声明。</summary>
        alignas(T) Byte inlineStorage[sizeof(T) * InlineCapacity];
        /// <summary>保存 <c>dataPointer</c> 的状态；类型与取值范围见声明。</summary>
        T* dataPointer = nullptr;
        /// <summary>保存 <c>elementCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType elementCount = 0;
        /// <summary>保存 <c>capacityValue</c> 的状态；类型与取值范围见声明。</summary>
        SizeType capacityValue = 0;

        /// <summary>内联缓冲的 T* 视图。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* InlineData() noexcept
        {
            return std::launder(reinterpret_cast<T*>(inlineStorage));
        }

        /// <summary>把状态重置成"使用内联缓冲且为空"。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void InitializeInline() noexcept
        {
            dataPointer = InlineData();
            elementCount = 0;
            capacityValue = InlineCapacity;
        }

        /// <summary>是否仍在使用内联缓冲。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsInlineStorage() const noexcept
        {
            return dataPointer == std::launder(reinterpret_cast<const T*>(inlineStorage));
        }

        /// <summary>扩容并把已有元素搬到新缓冲（强异常安全）。</summary>
        /// <param name="required">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Grow(SizeType required)
        {
            if (required <= capacityValue) { return; }
            SizeType newCapacity = capacityValue * 2;
            if (newCapacity < required) { newCapacity = required; }
            T* newData = AllocTraits::Allocate(newCapacity);
            SizeType constructed = 0;
            try
            {
                for (; constructed < elementCount; ++constructed)
                {
                    ASL::Memory::MemoryOperations::ConstructAt(
                        newData + constructed, std::move_if_noexcept(dataPointer[constructed]));
                }
            }
            catch (...)
            {
                ASL::Memory::MemoryOperations::DestroyRange(newData, constructed);
                AllocTraits::Deallocate(newData, newCapacity);
                throw;
            }
            ASL::Memory::MemoryOperations::DestroyRange(dataPointer, elementCount);
            if (!IsInlineStorage())
            {
                AllocTraits::Deallocate(dataPointer, capacityValue);
            }
            dataPointer = newData;
            capacityValue = newCapacity;
        }

        /// <summary>销毁全部元素并释放堆缓冲。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Release() noexcept
        {
            ASL::Memory::MemoryOperations::DestroyRange(dataPointer, elementCount);
            if (!IsInlineStorage() && dataPointer != nullptr)
            {
                AllocTraits::Deallocate(dataPointer, capacityValue);
            }
            InitializeInline();
        }

    public:
        /// <summary>提供 <c>SmallVector</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SmallVector() noexcept { InitializeInline(); }

        /// <summary>从初始化列表构造。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SmallVector(std::initializer_list<T> values)
        {
            InitializeInline();
            Reserve(values.size());
            for (const T& value : values)
            {
                EmplaceBack(value);
            }
        }

        /// <summary>深拷贝构造。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SmallVector(const SmallVector& other)
        {
            InitializeInline();
            Reserve(other.elementCount);
            for (SizeType i = 0; i < other.elementCount; ++i)
            {
                ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount,
                                                           other.dataPointer[i]);
                ++elementCount;
            }
        }

        /// <summary>移动构造：堆缓冲直接窃取，内联元素逐个移动。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SmallVector(SmallVector&& other)
        {
            InitializeInline();
            if (!other.IsInlineStorage())
            {
                dataPointer = other.dataPointer;
                elementCount = other.elementCount;
                capacityValue = other.capacityValue;
                other.InitializeInline();
                return;
            }
            for (SizeType i = 0; i < other.elementCount; ++i)
            {
                ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount,
                                                           std::move(other.dataPointer[i]));
                ++elementCount;
            }
            other.Clear();
        }

        /// <summary>提供 <c>~SmallVector</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~SmallVector() noexcept { Release(); }

        /// <summary>拷贝赋值。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SmallVector& operator=(const SmallVector& other)
        {
            if (this != &other)
            {
                Clear();
                Reserve(other.elementCount);
                for (SizeType i = 0; i < other.elementCount; ++i)
                {
                    ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount,
                                                               other.dataPointer[i]);
                    ++elementCount;
                }
            }
            return *this;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SmallVector& operator=(SmallVector&& other)
        {
            if (this != &other)
            {
                Release();
                if (!other.IsInlineStorage())
                {
                    dataPointer = other.dataPointer;
                    elementCount = other.elementCount;
                    capacityValue = other.capacityValue;
                    other.InitializeInline();
                }
                else
                {
                    for (SizeType i = 0; i < other.elementCount; ++i)
                    {
                        ASL::Memory::MemoryOperations::ConstructAt(
                            dataPointer + elementCount, std::move(other.dataPointer[i]));
                        ++elementCount;
                    }
                    other.Clear();
                }
            }
            return *this;
        }

        /// <summary>当前元素个数。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return elementCount; }

        /// <summary>当前容量。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacityValue; }

        /// <summary>编译期内联容量。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr SizeType InlineCapacityValue() noexcept { return InlineCapacity; }

        /// <summary>是否仍在使用内联缓冲（未发生堆分配）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsInline() const noexcept { return IsInlineStorage(); }

        /// <summary>是否为空。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return elementCount == 0; }

        /// <summary>首元素地址。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Data() noexcept { return dataPointer; }

        /// <summary>首元素地址（只读）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* Data() const noexcept { return dataPointer; }

        /// <summary>迭代器起点。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Begin() noexcept { return dataPointer; }

        /// <summary>迭代器终点。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* End() noexcept { return dataPointer + elementCount; }

        /// <summary>只读迭代器起点。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* Begin() const noexcept { return dataPointer; }

        /// <summary>只读迭代器终点。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* End() const noexcept { return dataPointer + elementCount; }

        /// <summary>按索引取元素（无边界检查）。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T& operator[](SizeType index) noexcept { return dataPointer[index]; }

        /// <summary>按索引取元素（只读，无边界检查）。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const noexcept { return dataPointer[index]; }

        /// <summary>按索引取元素（越界抛 std::out_of_range）。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T& At(SizeType index)
        {
            if (index >= elementCount) { Runtime::ThrowHelper::Throw<std::out_of_range>("SmallVector: index"); }
            return dataPointer[index];
        }

        /// <summary>首元素。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T& Front() noexcept { return dataPointer[0]; }

        /// <summary>末元素。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T& Back() noexcept { return dataPointer[elementCount - 1]; }

        /// <summary>保证至少能容纳 required 个元素。</summary>
        /// <param name="required">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reserve(SizeType required)
        {
            Grow(required);
        }

        /// <summary>调整元素个数（新增元素默认构造）。</summary>
        /// <param name="newCount">新的元素个数。</param>
        /// <remarks>
        /// 缩小时逐个析构，扩大时原地默认构造；超出内联容量会自动向堆扩容。
        /// 扩容时会一次性预留到目标容量，避免逐个 <c>EmplaceBack</c> 触发多次分配与搬移。
        /// </remarks>
        void Resize(SizeType newCount)
        {
            static_assert(std::is_default_constructible_v<T>,
                          "SmallVector::Resize requires a default-constructible T");
            if (newCount > elementCount) { Reserve(newCount); }
            while (elementCount > newCount) { PopBack(); }
            while (elementCount < newCount) { EmplaceBack(); }
        }

        /// <summary>调整元素个数并用指定值填充新增部分。</summary>
        /// <param name="newCount">新的元素个数。</param>
        /// <param name="value">填充值。</param>
        /// <remarks>扩容时会一次性预留到目标容量，避免逐个追加触发多次分配与搬移。</remarks>
        void Resize(SizeType newCount, const T& value)
        {
            if (newCount > elementCount) { Reserve(newCount); }
            while (elementCount > newCount) { PopBack(); }
            while (elementCount < newCount) { EmplaceBack(value); }
        }

        /// <summary>预留容量（STL 风格别名，等价 <c>Reserve</c>）。</summary>
        /// <param name="required">需要的容量。</param>
        void reserve(SizeType required) { Reserve(required); }

        /// <summary>容量（STL 风格别名）。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType capacity() const noexcept { return capacityValue; }

        template <typename... Args>
        /// <summary>原地构造并追加。</summary>
        /// <param name="args">构造参数。</param>
        /// <returns>新元素的引用。</returns>
        T& EmplaceBack(Args&&... args)
        {
            Reserve(elementCount + 1);
            T* destination = dataPointer + elementCount;
            ASL::Memory::MemoryOperations::ConstructAt(destination,
                                                       std::forward<Args>(args)...);
            ++elementCount;
            return *destination;
        }

        /// <summary>追加一个元素。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushBack(const T& value) { EmplaceBack(value); }

        /// <summary>追加一个元素（移动语义）。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushBack(T&& value) { EmplaceBack(std::move(value)); }

        /// <summary>移除末元素。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PopBack() noexcept
        {
            if (elementCount == 0) { return; }
            --elementCount;
            ASL::Memory::MemoryOperations::DestroyAt(dataPointer + elementCount);
        }

        /// <summary>清空元素（保留当前容量）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            ASL::Memory::MemoryOperations::DestroyRange(dataPointer, elementCount);
            elementCount = 0;
        }

        /// <summary>转成 Span 视图（不拷贝）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Span<T> AsSpan() noexcept { return Span<T>(dataPointer, elementCount); }

        /// <summary>转成只读 Span 视图（不拷贝）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Span<const T> AsSpan() const noexcept
        {
            return Span<const T>(dataPointer, elementCount);
        }
    };
}  // namespace ASL::Collections
