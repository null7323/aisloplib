#pragma once

// ============================================================================
//  ASL/Collections/ObjectModel/ObservableCollection.h
//  可观察集合（对应 System.Collections.ObjectModel.ObservableCollection<T>）
//
//  用途
//  --------------------------------------------------------------------------
//  数据绑定 / UI 列表 / 缓存失效通知：集合发生变化时调用注册的回调，
//  回调参数说明"发生了什么"（新增 / 删除 / 替换 / 移动 / 重置）。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 变化通知在修改完成、锁释放之后触发，回调里可以安全地再次读集合；
//  * 回调抛出的异常被吞掉：一个订阅者出错不应该破坏集合状态；
//  * 与 .NET 不同，这里没有 INotifyPropertyChanged，事件用 Delegate 列表。
// ============================================================================

#include "../../Core/Delegate.h"
#include "../../Core/Types.h"
#include "../../Core/Utility.h"
#include "../../Runtime/Exceptions.h"
#include "../List.h"

#include <functional>
#include <utility>

namespace ASL::Collections::ObjectModel
{
    /// <summary>类型 <c>NotifyCollectionChangedAction</c>：职责与用法见下列公开成员。</summary>
    enum class NotifyCollectionChangedAction : UInt8
    {
        /// <summary>枚举值 <c>Add</c>。</summary>
        Add = 0,
        /// <summary>枚举值 <c>Remove</c>。</summary>
        Remove = 1,
        /// <summary>枚举值 <c>Replace</c>。</summary>
        Replace = 2,
        /// <summary>枚举值 <c>Move</c>。</summary>
        Move = 3,
        /// <summary>枚举值 <c>Reset</c>。</summary>
        Reset = 4
    };

    template <typename T>
    /// <summary>类型 <c>NotifyCollectionChangedEventArgs</c>：职责与用法见下列公开成员。</summary>
    struct NotifyCollectionChangedEventArgs
    {
        /// <summary>保存 <c>Action</c> 的状态；类型与取值范围见声明。</summary>
        NotifyCollectionChangedAction Action;
        /// <summary>保存 <c>NewItem</c> 的状态；类型与取值范围见声明。</summary>
        Optional<T> NewItem;
        /// <summary>保存 <c>OldItem</c> 的状态；类型与取值范围见声明。</summary>
        Optional<T> OldItem;
        /// <summary>保存 <c>NewIndex</c> 的状态；类型与取值范围见声明。</summary>
        SizeType NewIndex;
        /// <summary>保存 <c>OldIndex</c> 的状态；类型与取值范围见声明。</summary>
        SizeType OldIndex;

        /// <summary>提供 <c>NotifyCollectionChangedEventArgs</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NotifyCollectionChangedEventArgs() noexcept
            : Action(NotifyCollectionChangedAction::Reset)
            , NewIndex(InvalidIndex)
            , OldIndex(InvalidIndex)
        {}
    };

    template <typename T>
    /// <summary>类型 <c>ObservableCollection</c>：职责与用法见下列公开成员。</summary>
    class ObservableCollection
    {
    public:
        /// <summary>别名 <c>Handler</c>：等价于声明中的目标类型。</summary>
        using Handler = Delegate<void(const NotifyCollectionChangedEventArgs<T>&)>;

    private:
        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        List<T> items;
        /// <summary>保存 <c>handlers</c> 的状态；类型与取值范围见声明。</summary>
        List<Handler> handlers;

        /// <summary>提供 <c>Raise</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="arguments">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Raise(const NotifyCollectionChangedEventArgs<T>& arguments) noexcept
        {
            for (const Handler& handler : handlers)
            {
                try
                {
                    if (handler)
                    {
                        handler(arguments);
                    }
                }
                catch (...)
                {
                }
            }
        }

    public:
        /// <summary>提供 <c>ObservableCollection</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ObservableCollection() = default;

        /// <summary>提供 <c>ObservableCollection</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ObservableCollection(const List<T>& source)
            : items(source)
        {}

        // --------------------------------------------------------------------
        // 订阅
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Subscribe</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="handler">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Subscribe(Handler handler)
        {
            if (handler)
            {
                handlers.PushBack(std::move(handler));
            }
        }

        /// <summary>提供 <c>UnsubscribeAll</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void UnsubscribeAll()
        {
            handlers.Clear();
        }

        /// <summary>提供 <c>SubscriberCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType SubscriberCount() const noexcept
        {
            return handlers.Count();
        }

        // --------------------------------------------------------------------
        // 读取
        // --------------------------------------------------------------------
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return items.Count();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const
        {
            return items[index];
        }

        /// <summary>提供 <c>Items</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const List<T>& Items() const noexcept
        {
            return items;
        }

        /// <summary>提供 <c>IndexOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType IndexOf(const T& value) const
        {
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                if (items[i] == value)
                {
                    return i;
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

        // --------------------------------------------------------------------
        // 修改
        // --------------------------------------------------------------------
        /// <summary>右值重载：元素被移动进来（省一次拷贝 + 一次析构）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Add(T&& value)
        {
            items.PushBack(std::move(value));
            NotifyCollectionChangedEventArgs<T> arguments;
            arguments.Action = NotifyCollectionChangedAction::Add;
            arguments.NewItem = items.Back();
            arguments.NewIndex = items.Count() - 1;
            Raise(arguments);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const T& value)
        {
            items.PushBack(value);
            NotifyCollectionChangedEventArgs<T> arguments;
            arguments.Action = NotifyCollectionChangedAction::Add;
            arguments.NewItem = value;
            arguments.NewIndex = items.Count() - 1;
            Raise(arguments);
        }

        /// <summary>右值重载</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Insert(SizeType index, T&& value)
        {
            if (index > items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            items.Insert(items.Begin() + index, std::move(value));
            NotifyCollectionChangedEventArgs<T> arguments;
            arguments.Action = NotifyCollectionChangedAction::Add;
            arguments.NewItem = items[index];
            arguments.NewIndex = index;
            Raise(arguments);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Insert(SizeType index, const T& value)
        {
            if (index > items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            items.Insert(items.Begin() + index, value);
            NotifyCollectionChangedEventArgs<T> arguments;
            arguments.Action = NotifyCollectionChangedAction::Add;
            arguments.NewItem = value;
            arguments.NewIndex = index;
            Raise(arguments);
        }

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Remove(const T& value)
        {
            SizeType index = IndexOf(value);
            if (index == InvalidIndex)
            {
                return false;
            }
            T removed = items[index];
            items.Erase(items.Begin() + index);
            NotifyCollectionChangedEventArgs<T> arguments;
            arguments.Action = NotifyCollectionChangedAction::Remove;
            arguments.OldItem = removed;
            arguments.OldIndex = index;
            Raise(arguments);
            return true;
        }

        /// <summary>移除 <c>RemoveAt</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RemoveAt(SizeType index)
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            T removed = items[index];
            items.Erase(items.Begin() + index);
            NotifyCollectionChangedEventArgs<T> arguments;
            arguments.Action = NotifyCollectionChangedAction::Remove;
            arguments.OldItem = removed;
            arguments.OldIndex = index;
            Raise(arguments);
        }

        /// <summary>设置 <c>SetItem</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetItem(SizeType index, const T& value)
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            T previous = items[index];
            items[index] = value;
            NotifyCollectionChangedEventArgs<T> arguments;
            arguments.Action = NotifyCollectionChangedAction::Replace;
            arguments.NewItem = value;
            arguments.OldItem = previous;
            arguments.NewIndex = index;
            arguments.OldIndex = index;
            Raise(arguments);
        }

        /// <summary>提供 <c>Move</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="from">其类型与用途由方法签名决定。</param>
        /// <param name="to">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Move(SizeType from, SizeType to)
        {
            if (from >= items.Count() || to >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("from");
            }
            T moved = items[from];
            items.Erase(items.Begin() + from);
            items.Insert(items.Begin() + to, moved);
            NotifyCollectionChangedEventArgs<T> arguments;
            arguments.Action = NotifyCollectionChangedAction::Move;
            arguments.NewIndex = to;
            arguments.OldIndex = from;
            arguments.NewItem = moved;
            Raise(arguments);
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear()
        {
            items.Clear();
            NotifyCollectionChangedEventArgs<T> arguments;
            arguments.Action = NotifyCollectionChangedAction::Reset;
            Raise(arguments);
        }
    };
}  // namespace ASL::Collections::ObjectModel
