#pragma once

// ============================================================================
//  ASL/Collections/Stack.h
//  Stack<T, Allocator> —— 基于连续缓冲的后进先出栈
//
//  何时使用：
//    * 表达式求值、深度优先搜索、括号匹配
//    * 需要"最后写入的最先取出"且访问集中在顶部
//
//  实现要点：
//    * 与 List 同构的连续存储：Push / Pop 都是 O(1) 且只有一次自增；
//    * 不做收缩，只在容量不足时翻倍；ShrinkToFit 可手动归还内存；
//    * 迭代器暴露为自底向顶的顺序（与 std::stack 的底层容器一致）。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"

#include <cstring>
#include <initializer_list>
#include <utility>

namespace ASL::Collections
{
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>Stack</c>：职责与用法见下列公开成员。</summary>
    class Stack
    {
    private:
        /// <summary>别名 <c>AllocTraits</c>：等价于声明中的目标类型。</summary>
        using AllocTraits = ASL::Memory::AllocatorTraits<Allocator>;

        /// <summary>保存 <c>dataPointer</c> 的状态；类型与取值范围见声明。</summary>
        T* dataPointer;
        /// <summary>保存 <c>elementCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType elementCount;
        /// <summary>保存 <c>capacityValue</c> 的状态；类型与取值范围见声明。</summary>
        SizeType capacityValue;

        /// <summary>保存 <c>MinimumCapacity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType MinimumCapacity = 8;

        /// <summary>执行计算并返回结果；复杂度与边界条件见实现。</summary>
        /// <param name="required">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ComputeGrowth(SizeType required) const noexcept
        {
            SizeType grown = (capacityValue == 0) ? MinimumCapacity : capacityValue;
            while (grown < required)
            {
                grown *= 2;
            }
            return grown;
        }

        /// <summary>提供 <c>Reallocate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="newCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reallocate(SizeType newCapacity)
        {
            // 原地扩容：栈的元素永远从缓冲区首地址起连续存放，realloc 语义完全成立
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
                    return;
                }
            }

            T* newData = AllocTraits::Allocate(newCapacity);
            if (newData == nullptr)
            {
                return;
            }

            if constexpr (IsTriviallyRelocatableV<T>)
            {
                if (dataPointer != nullptr && elementCount > 0)
                {
                    std::memcpy(static_cast<void*>(newData),
                                static_cast<const void*>(dataPointer),
                                elementCount * sizeof(T));
                }
            }
            else
            {
                for (SizeType i = 0; i < elementCount; ++i)
                {
                    ASL::Memory::MemoryOperations::ConstructAt(newData + i, std::move(dataPointer[i]));
                    ASL::Memory::MemoryOperations::DestroyAt(dataPointer + i);
                }
            }

            if (dataPointer != nullptr)
            {
                AllocTraits::Deallocate(dataPointer, capacityValue);
            }
            dataPointer = newData;
            capacityValue = newCapacity;
        }

        /// <summary>提供 <c>EnsureCapacity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="required">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureCapacity(SizeType required)
        {
            if (required > capacityValue)
            {
                Reallocate(ComputeGrowth(required));
            }
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() noexcept
        {
            if (dataPointer == nullptr)
            {
                return;
            }
            ASL::Memory::MemoryOperations::DestroyRange(dataPointer, elementCount);
            AllocTraits::Deallocate(dataPointer, capacityValue);
            dataPointer = nullptr;
            elementCount = 0;
            capacityValue = 0;
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator = T*;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator = const T*;

        // --------------------------------------------------------------------
        // 构造与析构
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Stack</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Stack() noexcept
            : dataPointer(nullptr)
            , elementCount(0)
            , capacityValue(0)
        {}

        /// <summary>提供 <c>Stack</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Stack(SizeType initialCapacity)
            : Stack()
        {
            Reserve(initialCapacity);
        }

        /// <summary>提供 <c>Stack</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="init">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Stack(std::initializer_list<T> init)
            : Stack(init.size())
        {
            for (const T& value : init)
            {
                Push(value);
            }
        }

        /// <summary>提供 <c>Stack</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Stack(const Stack& other)
            : Stack(other.elementCount)
        {
            for (SizeType i = 0; i < other.elementCount; ++i)
            {
                Push(other.dataPointer[i]);
            }
        }

        /// <summary>提供 <c>Stack</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Stack(Stack&& other) noexcept
            : dataPointer(other.dataPointer)
            , elementCount(other.elementCount)
            , capacityValue(other.capacityValue)
        {
            other.dataPointer = nullptr;
            other.elementCount = 0;
            other.capacityValue = 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Stack& operator=(const Stack& other)
        {
            if (this != &other)
            {
                Stack temporary(other);
                Swap(temporary);
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Stack& operator=(Stack&& other) noexcept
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

        /// <summary>提供 <c>~Stack</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Stack()
        {
            Dispose();
        }

        // --------------------------------------------------------------------
        // 状态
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

        // --------------------------------------------------------------------
        // 入栈 / 出栈
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Push(const T& value)
        {
            EnsureCapacity(elementCount + 1);
            ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount, value);
            ++elementCount;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Push(T&& value)
        {
            EnsureCapacity(elementCount + 1);
            ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount, std::move(value));
            ++elementCount;
        }

        template <typename... Args>
        /// <summary>提供 <c>Emplace</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        T& Emplace(Args&&... args)
        {
            EnsureCapacity(elementCount + 1);
            T* slot = ASL::Memory::MemoryOperations::ConstructAt(dataPointer + elementCount,
                                               std::forward<Args>(args)...);
            ++elementCount;
            return *slot;
        }

        /// <summary>弹出栈顶（调用方应保证非空）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        T Pop()
        {
            T value = std::move(dataPointer[elementCount - 1]);
            --elementCount;
            ASL::Memory::MemoryOperations::DestroyAt(dataPointer + elementCount);
            return value;
        }

        /// <summary>尝试完成 <c>TryPop</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryPop(T& value)
        {
            if (elementCount == 0)
            {
                return false;
            }
            value = std::move(dataPointer[elementCount - 1]);
            --elementCount;
            ASL::Memory::MemoryOperations::DestroyAt(dataPointer + elementCount);
            return true;
        }

        /// <summary>提供 <c>Peek</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T& Peek() noexcept
        {
            return dataPointer[elementCount - 1];
        }

        /// <summary>提供 <c>Peek</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const T& Peek() const noexcept
        {
            return dataPointer[elementCount - 1];
        }

        /// <summary>尝试完成 <c>TryPeek</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryPeek(T& value) const
        {
            if (elementCount == 0)
            {
                return false;
            }
            value = dataPointer[elementCount - 1];
            return true;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            ASL::Memory::MemoryOperations::DestroyRange(dataPointer, elementCount);
            elementCount = 0;
        }

        /// <summary>提供 <c>Reserve</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reserve(SizeType capacity)
        {
            if (capacity > capacityValue)
            {
                Reallocate(capacity);
            }
        }

        /// <summary>提供 <c>ShrinkToFit</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ShrinkToFit()
        {
            if (elementCount == 0)
            {
                Dispose();
                return;
            }
            if (elementCount < capacityValue)
            {
                Reallocate(elementCount);
            }
        }

        // --------------------------------------------------------------------
        // 顺序访问：下标 0 为栈底
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] T& operator[](SizeType index) noexcept
        {
            return dataPointer[index];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const noexcept
        {
            return dataPointer[index];
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator Begin() noexcept
        {
            return dataPointer;
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept
        {
            return dataPointer;
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator End() noexcept
        {
            return dataPointer + elementCount;
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator End() const noexcept
        {
            return dataPointer + elementCount;
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(Stack& other) noexcept
        {
            T* temporaryData = dataPointer;
            dataPointer = other.dataPointer;
            other.dataPointer = temporaryData;

            SizeType temporaryValue = elementCount;
            elementCount = other.elementCount;
            other.elementCount = temporaryValue;

            temporaryValue = capacityValue;
            capacityValue = other.capacityValue;
            other.capacityValue = temporaryValue;
        }
    };

    template <typename T, typename Allocator>
    /// <summary>执行 <c>Swap</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="lhs">其类型与用途由方法签名决定。</param>
    /// <param name="rhs">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    inline void Swap(Stack<T, Allocator>& lhs, Stack<T, Allocator>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }
}  // namespace ASL::Collections
