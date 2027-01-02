#pragma once

// ============================================================================
//  ASL/Collections/ObjectModel/KeyedCollection.h
//  带键索引的集合（对应 System.Collections.ObjectModel.KeyedCollection<TKey,TItem>）
//
//  特点
//  --------------------------------------------------------------------------
//  * 元素按插入顺序保存（可按下标访问），同时维护"键 → 下标"的字典；
//  * 键由调用方提供的选择器计算，添加时检查唯一性（重复键抛异常）；
//  * 删除元素后重建索引（O(n)），换来的是实现极简——适合"读多写少"的配置类集合。
// ============================================================================

#include "../../Core/Delegate.h"
#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../Dictionary.h"
#include "../List.h"

#include <functional>
#include <utility>

namespace ASL::Collections::ObjectModel
{
    template <typename TKey, typename TItem>
    /// <summary>类型 <c>KeyedCollection</c>：职责与用法见下列公开成员。</summary>
    class KeyedCollection
    {
    public:
        /// <summary>别名 <c>KeySelector</c>：等价于声明中的目标类型。</summary>
        using KeySelector = Delegate<TKey(const TItem&)>;

    private:
        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        List<TItem> items;
        /// <summary>保存 <c>index</c> 的状态；类型与取值范围见声明。</summary>
        Dictionary<TKey, SizeType> index;
        /// <summary>保存 <c>selector</c> 的状态；类型与取值范围见声明。</summary>
        KeySelector selector;

        /// <summary>提供 <c>RebuildIndex</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RebuildIndex()
        {
            index.Clear();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                index.InsertOrAssign(selector(items[i]), i);
            }
        }

    public:
        /// <summary>提供 <c>KeyedCollection</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="keySelector">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit KeyedCollection(KeySelector keySelector)
            : selector(std::move(keySelector))
        {
            if (!selector)
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("keySelector");
            }
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return items.Count();
        }

        /// <summary>提供 <c>Items</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const List<TItem>& Items() const noexcept
        {
            return items;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="position">输入参数 <c>position</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const TItem& operator[](SizeType position) const
        {
            return items[position];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const TItem& operator[](const TKey& key) const
        {
            const SizeType* position = index.TryGetValue(key);
            if (position == nullptr)
            {
                Runtime::ThrowHelpers::ThrowKeyNotFound();
            }
            return items[*position];
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const TKey& key) const
        {
            return index.Contains(key);
        }

        /// <summary>按键取值；不存在返回 nullptr</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] const TItem* TryGet(const TKey& key) const
        {
            const SizeType* position = index.TryGetValue(key);
            return position == nullptr ? nullptr : &items[*position];
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const TItem& item)
        {
            if (!TryAdd(item))
            {
                Runtime::ThrowHelpers::ThrowArgument("Duplicate key", "item");
            }
        }

        /// <summary>尝试完成 <c>TryAdd</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryAdd(const TItem& item)
        {
            TKey key = selector(item);
            if (index.Contains(key))
            {
                return false;
            }
            items.PushBack(item);
            index.InsertOrAssign(std::move(key), items.Count() - 1);
            return true;
        }

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Remove(const TKey& key)
        {
            const SizeType* position = index.TryGetValue(key);
            if (position == nullptr)
            {
                return false;
            }
            items.Erase(items.Begin() + *position);
            RebuildIndex();
            return true;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear()
        {
            items.Clear();
            index.Clear();
        }
    };
}  // namespace ASL::Collections::ObjectModel
