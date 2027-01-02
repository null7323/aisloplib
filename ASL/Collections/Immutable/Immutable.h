#pragma once

// ============================================================================
//  ASL/Collections/Immutable/Immutable.h
//  不可变集合（对应 System.Collections.Immutable）
//
//    ImmutableArray<T>        —— 定长快照：Add / Remove 返回新数组
//    ImmutableList<T>         —— 序列：头尾插入、按下标插入删除都返回新列表
//    ImmutableStack<T>        —— 共享尾部的链式栈（Push / Pop 都是 O(1)）
//    ImmutableQueue<T>        —— 双栈队列（均摊 O(1)）
//    ImmutableDictionary<K,V> —— 哈希字典快照
//    ImmutableHashSet<T>      —— 哈希集合快照
//
//  所有权模型
//  --------------------------------------------------------------------------
//  * 集合本身是"只读快照 + 写时复制"：所有修改操作都返回一个新对象，
//    旧对象保持不变，因此可以安全地跨线程共享而不需要加锁；
//  * 快照之间通过引用计数的底层容器共享数据（复制只增加计数，不复制元素），
//    这就是"允许创建只读副本"的含义——副本之间互不影响，也不会重复占用内存；
//  * 本文件的集合不提供 setter：想要修改就重新绑定一个新值：
//        auto v2 = v1.Add(42);      // v1 保持不变
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * .NET 的不可变集合用平衡树/AVL 实现真正的结构共享；这里的实现以
//    "整块快照 + 写时复制"为主，改动一次的代价是 O(n) 复制一份底层容器，
//    适合"读多写少"的配置、路由表、快照类数据；
//  * ImmutableStack / ImmutableQueue 采用链式共享，Push / Pop / Enqueue /
//    Dequeue 是真正的 O(1)，没有整体复制。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Memory/Pointer.h"
#include "../../Runtime/Exceptions.h"
#include "../Dictionary.h"
#include "../HashSet.h"
#include "../List.h"

#include <utility>

namespace ASL::Collections
{
    // ========================================================================
    //  ImmutableArray<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ImmutableArray</c>：职责与用法见下列公开成员。</summary>
    class ImmutableArray
    {
    private:
        /// <summary>共享的只读快照；空句柄表示"默认数组"（与 .NET 的 default 一致）</summary>
        Memory::SharedPointer<List<T>> items;

        /// <summary>提供 <c>ImmutableArray</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ImmutableArray(Memory::SharedPointer<List<T>> source) noexcept
            : items(std::move(source))
        {}

        /// <summary>取一份可以修改的私有副本（写时复制的核心）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<T> CloneItems() const
        {
            return items == nullptr ? List<T>() : *items;
        }

    public:
        /// <summary>提供 <c>ImmutableArray</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ImmutableArray() noexcept = default;

        /// <summary>空数组（非默认值）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableArray<T> Empty()
        {
            return ImmutableArray<T>(Memory::MakeShared<List<T>>());
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableArray<T> Create(const List<T>& source)
        {
            return ImmutableArray<T>(Memory::MakeShared<List<T>>(source));
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableArray<T> Create(const T* values, SizeType count)
        {
            List<T> copy;
            if (values != nullptr && count > 0)
            {
                copy.PushRange(values, count);
            }
            return ImmutableArray<T>(Memory::MakeShared<List<T>>(std::move(copy)));
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableArray<T> Create(std::initializer_list<T> values)
        {
            List<T> copy;
            for (const T& value : values)
            {
                copy.PushBack(value);
            }
            return ImmutableArray<T>(Memory::MakeShared<List<T>>(std::move(copy)));
        }

        /// <summary>true 表示未初始化的默认值（不是 Empty）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsDefault() const noexcept
        {
            return items == nullptr;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return items == nullptr ? 0 : items->Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return Length() == 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const
        {
            return At(index);
        }

        /// <summary>提供 <c>At</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T& At(SizeType index) const
        {
            if (items == nullptr || index >= items->Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            return (*items)[index];
        }

        /// <summary>连续内存首地址；空数组返回 nullptr</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* Data() const noexcept
        {
            return items == nullptr || items->IsEmpty() ? nullptr : items->Data();
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* Begin() const noexcept
        {
            return Data();
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* End() const noexcept
        {
            const T* base = Data();
            return base == nullptr ? nullptr : base + Length();
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const T& value) const
        {
            if (items == nullptr)
            {
                return false;
            }
            for (SizeType i = 0; i < items->Count(); ++i)
            {
                if ((*items)[i] == value)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>提供 <c>IndexOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType IndexOf(const T& value) const
        {
            if (items != nullptr)
            {
                for (SizeType i = 0; i < items->Count(); ++i)
                {
                    if ((*items)[i] == value)
                    {
                        return i;
                    }
                }
            }
            return InvalidIndex;
        }

        // --------------------------------------------------------------------
        // 修改：一律返回新数组
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableArray<T> Add(const T& value) const
        {
            List<T> copy = CloneItems();
            copy.PushBack(value);
            return ImmutableArray<T>(Memory::MakeShared<List<T>>(std::move(copy)));
        }

        /// <summary>右值重载：值被移动进新数组</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableArray<T> Add(T&& value) const
        {
            List<T> copy = CloneItems();
            copy.PushBack(std::move(value));
            return ImmutableArray<T>(Memory::MakeShared<List<T>>(std::move(copy)));
        }

        /// <summary>右值重载：整批移动（源列表被清空）</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableArray<T> AddRange(List<T>&& values) const
        {
            List<T> copy = CloneItems();
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                copy.PushBack(std::move(values[i]));
            }
            values.Clear();
            return ImmutableArray<T>(Memory::MakeShared<List<T>>(std::move(copy)));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableArray<T> AddRange(const List<T>& values) const
        {
            List<T> copy = CloneItems();
            const SizeType valuesCount = values.Count();
            for (SizeType i = 0; i < valuesCount; ++i)
            {
                copy.PushBack(values[i]);
            }
            return ImmutableArray<T>(Memory::MakeShared<List<T>>(std::move(copy)));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableArray<T> Insert(SizeType index, const T& value) const
        {
            List<T> copy = CloneItems();
            if (index > copy.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            copy.Insert(copy.Begin() + index, value);
            return ImmutableArray<T>(Memory::MakeShared<List<T>>(std::move(copy)));
        }

        /// <summary>移除 <c>RemoveAt</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableArray<T> RemoveAt(SizeType index) const
        {
            if (items == nullptr || index >= items->Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            List<T> copy = CloneItems();
            copy.Erase(copy.Begin() + index);
            return ImmutableArray<T>(Memory::MakeShared<List<T>>(std::move(copy)));
        }

        /// <summary>删除第一个匹配项；不存在时原样返回</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableArray<T> Remove(const T& value) const
        {
            SizeType index = IndexOf(value);
            return index == InvalidIndex ? *this : RemoveAt(index);
        }

        /// <summary>设置 <c>SetItem</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableArray<T> SetItem(SizeType index, const T& value) const
        {
            if (items == nullptr || index >= items->Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            List<T> copy = CloneItems();
            copy[index] = value;
            return ImmutableArray<T>(Memory::MakeShared<List<T>>(std::move(copy)));
        }

        /// <summary>提供 <c>Replace</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="oldValue">其类型与用途由方法签名决定。</param>
        /// <param name="newValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableArray<T> Replace(const T& oldValue, const T& newValue) const
        {
            SizeType index = IndexOf(oldValue);
            return index == InvalidIndex ? *this : SetItem(index, newValue);
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableArray<T> Clear() const
        {
            return ImmutableArray<T>(Memory::MakeShared<List<T>>());
        }

        /// <summary>提供 <c>ToList</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] List<T> ToList() const
        {
            return CloneItems();
        }
    };

    // ========================================================================
    //  ImmutableList<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ImmutableList</c>：职责与用法见下列公开成员。</summary>
    class ImmutableList
    {
    private:
        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<List<T>> items;

        /// <summary>提供 <c>ImmutableList</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ImmutableList(Memory::SharedPointer<List<T>> source) noexcept
            : items(std::move(source))
        {}

        /// <summary>提供 <c>CloneItems</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<T> CloneItems() const
        {
            return items == nullptr ? List<T>() : *items;
        }

        /// <summary>提供 <c>Wrap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableList<T> Wrap(List<T>&& source) const
        {
            return ImmutableList<T>(Memory::MakeShared<List<T>>(std::move(source)));
        }

    public:
        /// <summary>提供 <c>ImmutableList</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ImmutableList() noexcept = default;

        /// <summary>提供 <c>Empty</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableList<T> Empty()
        {
            return ImmutableList<T>(Memory::MakeShared<List<T>>());
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableList<T> Create(const List<T>& source)
        {
            return ImmutableList<T>(Memory::MakeShared<List<T>>(source));
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableList<T> Create(std::initializer_list<T> values)
        {
            List<T> copy;
            for (const T& value : values)
            {
                copy.PushBack(value);
            }
            return ImmutableList<T>(Memory::MakeShared<List<T>>(std::move(copy)));
        }

        /// <summary>判断 <c>IsDefault</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDefault() const noexcept
        {
            return items == nullptr;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return items == nullptr ? 0 : items->Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return Count() == 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const
        {
            if (items == nullptr || index >= items->Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            return (*items)[index];
        }

        /// <summary>提供 <c>Front</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const T& Front() const
        {
            if (Count() == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Sequence contains no elements");
            }
            return (*items)[0];
        }

        /// <summary>提供 <c>Back</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const T& Back() const
        {
            if (Count() == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Sequence contains no elements");
            }
            return (*items)[items->Count() - 1];
        }

        /// <summary>提供 <c>IndexOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType IndexOf(const T& value) const
        {
            if (items != nullptr)
            {
                for (SizeType i = 0; i < items->Count(); ++i)
                {
                    if ((*items)[i] == value)
                    {
                        return i;
                    }
                }
            }
            return InvalidIndex;
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const T& value) const
        {
            return IndexOf(value) != InvalidIndex;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableList<T> Add(const T& value) const
        {
            List<T> copy = CloneItems();
            copy.PushBack(value);
            return Wrap(std::move(copy));
        }

        /// <summary>右值重载：值被移动进新列表</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableList<T> Add(T&& value) const
        {
            List<T> copy = CloneItems();
            copy.PushBack(std::move(value));
            return Wrap(std::move(copy));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableList<T> AddRange(List<T>&& values) const
        {
            List<T> copy = CloneItems();
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                copy.PushBack(std::move(values[i]));
            }
            values.Clear();
            return Wrap(std::move(copy));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableList<T> AddRange(const List<T>& values) const
        {
            List<T> copy = CloneItems();
            const SizeType valuesCount = values.Count();
            for (SizeType i = 0; i < valuesCount; ++i)
            {
                copy.PushBack(values[i]);
            }
            return Wrap(std::move(copy));
        }

        /// <summary>头部插入（O(n)：需要整体后移，但快照语义不变）</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableList<T> Insert(SizeType index, const T& value) const
        {
            List<T> copy = CloneItems();
            if (index > copy.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            copy.Insert(copy.Begin() + index, value);
            return Wrap(std::move(copy));
        }

        /// <summary>移除 <c>RemoveAt</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableList<T> RemoveAt(SizeType index) const
        {
            if (items == nullptr || index >= items->Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            List<T> copy = CloneItems();
            copy.Erase(copy.Begin() + index);
            return Wrap(std::move(copy));
        }

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableList<T> Remove(const T& value) const
        {
            SizeType index = IndexOf(value);
            return index == InvalidIndex ? *this : RemoveAt(index);
        }

        /// <summary>设置 <c>SetItem</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableList<T> SetItem(SizeType index, const T& value) const
        {
            if (items == nullptr || index >= items->Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            List<T> copy = CloneItems();
            copy[index] = value;
            return Wrap(std::move(copy));
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableList<T> Clear() const
        {
            return ImmutableList<T>(Memory::MakeShared<List<T>>());
        }

        /// <summary>按实现定义的顺序重排当前对象的内容。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableList<T> Reverse() const
        {
            List<T> copy = CloneItems();
            SizeType count = copy.Count();
            for (SizeType i = 0; i < count / 2; ++i)
            {
                T temporary = std::move(copy[i]);
                copy[i] = std::move(copy[count - 1 - i]);
                copy[count - 1 - i] = std::move(temporary);
            }
            return Wrap(std::move(copy));
        }

        /// <summary>提供 <c>ToList</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] List<T> ToList() const
        {
            return CloneItems();
        }
    };

    // ========================================================================
    //  ImmutableStack<T> —— 共享尾部的链式栈
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ImmutableStack</c>：职责与用法见下列公开成员。</summary>
    class ImmutableStack
    {
    private:
        /// <summary>类型 <c>Node</c>：职责与用法见下列公开成员。</summary>
        struct Node
        {
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            T Value;
            /// <summary>保存 <c>Next</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<Node> Next;

            /// <summary>提供 <c>Node</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <param name="next">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            Node(const T& value, Memory::SharedPointer<Node> next)
                : Value(value)
                , Next(std::move(next))
            {}

            /// <summary>提供 <c>Node</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <param name="next">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            Node(T&& value, Memory::SharedPointer<Node> next)
                : Value(std::move(value))
                , Next(std::move(next))
            {}
        };

        /// <summary>保存 <c>head</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<Node> head;

        /// <summary>提供 <c>ImmutableStack</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ImmutableStack(Memory::SharedPointer<Node> node) noexcept
            : head(std::move(node))
        {}

    public:
        /// <summary>提供 <c>ImmutableStack</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ImmutableStack() noexcept = default;

        /// <summary>提供 <c>Empty</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableStack<T> Empty() noexcept
        {
            return ImmutableStack<T>();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return head == nullptr;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            SizeType total = 0;
            for (Memory::SharedPointer<Node> node = head; node != nullptr; node = node->Next)
            {
                ++total;
            }
            return total;
        }

        /// <summary>提供 <c>Peek</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const T& Peek() const
        {
            if (head == nullptr)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Stack is empty");
            }
            return head->Value;
        }

        /// <summary>压栈：只新建一个节点，旧栈完全共享</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ImmutableStack<T> Push(const T& value) const
        {
            return ImmutableStack<T>(Memory::MakeShared<Node>(value, head));
        }

        /// <summary>右值重载：值被移动进新节点（旧栈不受影响）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ImmutableStack<T> Push(T&& value) const
        {
            return ImmutableStack<T>(Memory::MakeShared<Node>(std::move(value), head));
        }

        /// <summary>弹栈：value 接收栈顶，返回去掉栈顶的新栈</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ImmutableStack<T> Pop(T& value) const
        {
            if (head == nullptr)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Stack is empty");
            }
            value = head->Value;
            return ImmutableStack<T>(head->Next);
        }

        /// <summary>移除 <c>Pop</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableStack<T> Pop() const
        {
            T discarded{};
            return Pop(discarded);
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableStack<T> Clear() const noexcept
        {
            return ImmutableStack<T>();
        }

        /// <summary>自栈顶向下的快照</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<T> ToList() const
        {
            List<T> result;
            for (Memory::SharedPointer<Node> node = head; node != nullptr; node = node->Next)
            {
                result.PushBack(node->Value);
            }
            return result;
        }
    };

    // ========================================================================
    //  ImmutableQueue<T> —— 双栈队列
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ImmutableQueue</c>：职责与用法见下列公开成员。</summary>
    class ImmutableQueue
    {
    private:
        ImmutableStack<T> front;   // 出队端
        ImmutableStack<T> back;    // 入队端

        /// <summary>提供 <c>ImmutableQueue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="frontStack">其类型与用途由方法签名决定。</param>
        /// <param name="backStack">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ImmutableQueue(ImmutableStack<T> frontStack, ImmutableStack<T> backStack) noexcept
            : front(std::move(frontStack))
            , back(std::move(backStack))
        {}

        /// <summary>出队端为空时，把入队端整体翻转过来（均摊 O(1)）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableQueue<T> Normalize() const
        {
            if (!front.IsEmpty() || back.IsEmpty())
            {
                return *this;
            }
            // back.ToList() 是"新 → 旧"；按这个顺序重新压栈，栈顶就是最旧的元素
            List<T> values = back.ToList();
            ImmutableStack<T> reversed;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                reversed = reversed.Push(values[i]);
            }
            return ImmutableQueue<T>(reversed, ImmutableStack<T>());
        }

    public:
        /// <summary>提供 <c>ImmutableQueue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ImmutableQueue() noexcept = default;

        /// <summary>提供 <c>Empty</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableQueue<T> Empty() noexcept
        {
            return ImmutableQueue<T>();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return front.IsEmpty() && back.IsEmpty();
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return front.Count() + back.Count();
        }

        /// <summary>提供 <c>Peek</c> 相关的功能；具体语义见实现。</summary>
        /// <remarks>
        /// 按值返回：front 为空时 Normalize() 会构造一个临时队列，
        /// 若把临时队列内部节点的引用返回出去，表达式结束就悬垂了
        /// （ASAN 抓到过 heap-use-after-free）。
        /// </remarks>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T Peek() const
        {
            if (IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Queue is empty");
            }
            return Normalize().front.Peek();
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableQueue<T> Enqueue(const T& value) const
        {
            return ImmutableQueue<T>(front, back.Push(value));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableQueue<T> Enqueue(T&& value) const
        {
            return ImmutableQueue<T>(front, back.Push(std::move(value)));
        }

        /// <summary>移除 <c>Dequeue</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableQueue<T> Dequeue(T& value) const
        {
            if (IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Queue is empty");
            }
            ImmutableQueue<T> normalized = Normalize();
            ImmutableStack<T> remaining = normalized.front.Pop(value);
            return ImmutableQueue<T>(remaining, normalized.back);
        }

        /// <summary>移除 <c>Dequeue</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableQueue<T> Dequeue() const
        {
            T discarded{};
            return Dequeue(discarded);
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableQueue<T> Clear() const noexcept
        {
            return ImmutableQueue<T>();
        }

        /// <summary>按出队顺序输出</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<T> ToList() const
        {
            List<T> result = front.ToList();
            List<T> tail = back.ToList();
            for (SizeType i = tail.Count(); i > 0; --i)
            {
                result.PushBack(tail[i - 1]);
            }
            return result;
        }
    };

    // ========================================================================
    //  ImmutableDictionary<K, V>
    // ========================================================================
    template <typename K, typename V>
    /// <summary>类型 <c>ImmutableDictionary</c>：职责与用法见下列公开成员。</summary>
    class ImmutableDictionary
    {
    private:
        /// <summary>保存 <c>entries</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<Dictionary<K, V>> entries;

        /// <summary>提供 <c>ImmutableDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ImmutableDictionary(Memory::SharedPointer<Dictionary<K, V>> source) noexcept
            : entries(std::move(source))
        {}

        /// <summary>提供 <c>CloneEntries</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Dictionary<K, V> CloneEntries() const
        {
            return entries == nullptr ? Dictionary<K, V>() : *entries;
        }

        /// <summary>提供 <c>Wrap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableDictionary<K, V> Wrap(Dictionary<K, V>&& source) const
        {
            return ImmutableDictionary<K, V>(Memory::MakeShared<Dictionary<K, V>>(std::move(source)));
        }

    public:
        /// <summary>提供 <c>ImmutableDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ImmutableDictionary() noexcept = default;

        /// <summary>提供 <c>Empty</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableDictionary<K, V> Empty()
        {
            return ImmutableDictionary<K, V>(Memory::MakeShared<Dictionary<K, V>>());
        }

        /// <summary>判断 <c>IsDefault</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDefault() const noexcept
        {
            return entries == nullptr;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries == nullptr ? 0 : entries->Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return Count() == 0;
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool ContainsKey(const K& key) const
        {
            return entries != nullptr && entries->TryGetValue(key) != nullptr;
        }

        /// <summary>尝试完成 <c>TryGetValue</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetValue(const K& key, V& value) const
        {
            if (entries == nullptr)
            {
                return false;
            }
            const V* found = entries->TryGetValue(key);
            if (found == nullptr)
            {
                return false;
            }
            value = *found;
            return true;
        }

        /// <summary>获取 <c>GetValueOrDefault</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="fallback">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] V GetValueOrDefault(const K& key, const V& fallback = V()) const
        {
            V value{};
            return TryGetValue(key, value) ? value : fallback;
        }

        /// <summary>键已存在则抛 InvalidOperationException（与 .NET 的 Add 一致）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ImmutableDictionary<K, V> Add(const K& key, const V& value) const
        {
            if (ContainsKey(key))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("An item with the same key has already been added");
            }
            Dictionary<K, V> copy = CloneEntries();
            copy.Insert(key, value);
            return Wrap(std::move(copy));
        }

        /// <summary>右值重载：值被移动进新字典</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ImmutableDictionary<K, V> Add(const K& key, V&& value) const
        {
            if (ContainsKey(key))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("An item with the same key has already been added");
            }
            Dictionary<K, V> copy = CloneEntries();
            copy.Insert(key, std::move(value));
            return Wrap(std::move(copy));
        }

        /// <summary>插入或覆盖</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ImmutableDictionary<K, V> SetItem(const K& key, const V& value) const
        {
            Dictionary<K, V> copy = CloneEntries();
            copy.InsertOrAssign(key, value);
            return Wrap(std::move(copy));
        }

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableDictionary<K, V> Remove(const K& key) const
        {
            if (!ContainsKey(key))
            {
                return *this;
            }
            Dictionary<K, V> copy = CloneEntries();
            copy.Erase(key);
            return Wrap(std::move(copy));
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableDictionary<K, V> Clear() const
        {
            return ImmutableDictionary<K, V>(Memory::MakeShared<Dictionary<K, V>>());
        }

        /// <summary>提供 <c>ToDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Dictionary<K, V> ToDictionary() const
        {
            return CloneEntries();
        }

        template <typename TAction>
        /// <summary>遍历（只读）</summary>
        /// <param name="action">对每个元素执行的回调。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        void ForEach(TAction action) const
        {
            if (entries == nullptr)
            {
                return;
            }
            for (auto it = entries->Begin(); it != entries->End(); ++it)
            {
                action(it->First, it->Second);
            }
        }
    };

    // ========================================================================
    //  ImmutableHashSet<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ImmutableHashSet</c>：职责与用法见下列公开成员。</summary>
    class ImmutableHashSet
    {
    private:
        /// <summary>保存 <c>values</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<HashSet<T>> values;

        /// <summary>提供 <c>ImmutableHashSet</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ImmutableHashSet(Memory::SharedPointer<HashSet<T>> source) noexcept
            : values(std::move(source))
        {}

        /// <summary>提供 <c>CloneValues</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] HashSet<T> CloneValues() const
        {
            return values == nullptr ? HashSet<T>() : *values;
        }

        /// <summary>提供 <c>Wrap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableHashSet<T> Wrap(HashSet<T>&& source) const
        {
            return ImmutableHashSet<T>(Memory::MakeShared<HashSet<T>>(std::move(source)));
        }

    public:
        /// <summary>提供 <c>ImmutableHashSet</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ImmutableHashSet() noexcept = default;

        /// <summary>提供 <c>Empty</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableHashSet<T> Empty()
        {
            return ImmutableHashSet<T>(Memory::MakeShared<HashSet<T>>());
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImmutableHashSet<T> Create(const List<T>& source)
        {
            HashSet<T> set;
            const SizeType sourceCount = source.Count();
            for (SizeType i = 0; i < sourceCount; ++i)
            {
                set.Insert(source[i]);
            }
            return ImmutableHashSet<T>(Memory::MakeShared<HashSet<T>>(std::move(set)));
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return values == nullptr ? 0 : values->Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return Count() == 0;
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const T& value) const
        {
            return values != nullptr && values->Contains(value);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableHashSet<T> Add(const T& value) const
        {
            if (Contains(value))
            {
                return *this;
            }
            HashSet<T> copy = CloneValues();
            copy.Insert(value);
            return Wrap(std::move(copy));
        }

        /// <summary>右值重载：值被移动进新集合</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableHashSet<T> Add(T&& value) const
        {
            if (Contains(value))
            {
                return *this;
            }
            HashSet<T> copy = CloneValues();
            copy.Insert(std::move(value));
            return Wrap(std::move(copy));
        }

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableHashSet<T> Remove(const T& value) const
        {
            if (!Contains(value))
            {
                return *this;
            }
            HashSet<T> copy = CloneValues();
            copy.Erase(value);
            return Wrap(std::move(copy));
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ImmutableHashSet<T> Clear() const
        {
            return ImmutableHashSet<T>(Memory::MakeShared<HashSet<T>>());
        }

        /// <summary>提供 <c>ToList</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] List<T> ToList() const
        {
            List<T> result;
            if (values != nullptr)
            {
                for (auto it = values->Begin(); it != values->End(); ++it)
                {
                    result.PushBack(*it);
                }
            }
            return result;
        }
    };

    // ========================================================================
    //  扩展：从可变集合直接生成不可变快照
    // ========================================================================
    /// <summary>类型 <c>Immutable</c>：职责与用法见下列公开成员。</summary>
    class Immutable
    {
    public:
        template <typename T>
        /// <summary>提供 <c>ToImmutableArray</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static ImmutableArray<T> ToImmutableArray(const List<T>& source)
        {
            return ImmutableArray<T>::Create(source);
        }

        template <typename T>
        /// <summary>提供 <c>ToImmutableList</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static ImmutableList<T> ToImmutableList(const List<T>& source)
        {
            return ImmutableList<T>::Create(source);
        }

        template <typename K, typename V>
        /// <summary>函数 <c>ToImmutableDictionary</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static ImmutableDictionary<K, V> ToImmutableDictionary(
            const Dictionary<K, V>& source)
        {
            ImmutableDictionary<K, V> result = ImmutableDictionary<K, V>::Empty();
            for (auto it = source.Begin(); it != source.End(); ++it)
            {
                result = result.SetItem(it->First, it->Second);
            }
            return result;
        }

        template <typename T>
        /// <summary>提供 <c>ToImmutableHashSet</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static ImmutableHashSet<T> ToImmutableHashSet(const HashSet<T>& source)
        {
            ImmutableHashSet<T> result = ImmutableHashSet<T>::Empty();
            for (auto it = source.Begin(); it != source.End(); ++it)
            {
                result = result.Add(*it);
            }
            return result;
        }
    };
}  // namespace ASL::Collections
