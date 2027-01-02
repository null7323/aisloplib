#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Collections/SortedDictionary.h
//  SortedDictionary<Key, T, Compare, Allocator> —— 有序关联容器（键唯一）
//
//  底层是红黑树：
//    * 查找 / 插入 / 删除均为 O(log n)，且带最坏情况保证
//    * 迭代顺序由 Compare 决定（默认升序）
//    * 插入不会使已有迭代器 / 引用失效（与 unordered_map 不同）
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../Core/Hash.h"
#include "../Core/Utility.h"
#include "../Memory/Allocator.h"
#include "Implementation/RedBlackTree.h"
#include "SpecializedContainers.h"
#include "List.h"

#include <initializer_list>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace ASL::Collections
{
    template <typename Key,
              typename T,
              typename Compare = ASL::Less<Key>,
              typename Allocator = ASL::Memory::DefaultAllocator<ASL::Pair<const Key, T>>>
    /// <summary>类型 <c>SortedDictionary</c>：职责与用法见下列公开成员。</summary>
    class SortedDictionary
    {
    private:
        /// <summary>别名 <c>StoredValue</c>：等价于声明中的目标类型。</summary>
        using StoredValue = ASL::Pair<const Key, T>;
        /// <summary>别名 <c>TreeType</c>：等价于声明中的目标类型。</summary>
        using TreeType = Implementation::RedBlackTree<Key,
                                              StoredValue,
                                              Implementation::FirstKeyExtractor<Key, StoredValue>,
                                              Compare,
                                              Allocator>;
        /// <summary>保存 <c>tree</c> 的状态；类型与取值范围见声明。</summary>
        TreeType tree;

    public:
        /// <summary>别名 <c>KeyType</c>：等价于声明中的目标类型。</summary>
        using KeyType        = Key;
        /// <summary>别名 <c>MappedType</c>：等价于声明中的目标类型。</summary>
        using MappedType     = T;
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType      = StoredValue;
        /// <summary>别名 <c>KeyCompare</c>：等价于声明中的目标类型。</summary>
        using KeyCompare     = Compare;
        /// <summary>别名 <c>AllocatorType</c>：等价于声明中的目标类型。</summary>
        using AllocatorType  = Allocator;
        /// <summary>别名 <c>SizeType</c>：等价于声明中的目标类型。</summary>
        using SizeType       = ASL::SizeType;
        /// <summary>别名 <c>Reference</c>：等价于声明中的目标类型。</summary>
        using Reference      = StoredValue&;
        /// <summary>别名 <c>ConstReference</c>：等价于声明中的目标类型。</summary>
        using ConstReference = const StoredValue&;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator       = typename TreeType::Iterator;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator  = typename TreeType::ConstIterator;
        /// <summary>别名 <c>ReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ReverseIterator = std::reverse_iterator<Iterator>;
        /// <summary>别名 <c>ConstReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ConstReverseIterator = std::reverse_iterator<ConstIterator>;

        // --------------------------------------------------------------------
        // 构造
        // --------------------------------------------------------------------
        /// <summary>提供 <c>SortedDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SortedDictionary() = default;

        /// <summary>提供 <c>SortedDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SortedDictionary(const Compare& compare)
            : tree(compare)
        {}

        /// <summary>提供 <c>SortedDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="init">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SortedDictionary(std::initializer_list<StoredValue> init)
        {
            for (const StoredValue& value : init)
            {
                Insert(value);
            }
        }

        /// <summary>提供 <c>SortedDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SortedDictionary(const SortedDictionary& other) = default;
        /// <summary>提供 <c>SortedDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SortedDictionary(SortedDictionary&& other) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        SortedDictionary& operator=(const SortedDictionary& other) = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        SortedDictionary& operator=(SortedDictionary&& other) noexcept = default;

        // --------------------------------------------------------------------
        // 迭代器
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator Begin() noexcept
        {
            return tree.Begin();
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept
        {
            return tree.Begin();
        }

        /// <summary>提供 <c>CBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CBegin() const noexcept
        {
            return tree.CBegin();
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator End() noexcept
        {
            return tree.End();
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator End() const noexcept
        {
            return tree.End();
        }

        /// <summary>提供 <c>CEnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CEnd() const noexcept
        {
            return tree.CEnd();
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

        // --------------------------------------------------------------------
        // 容量
        // --------------------------------------------------------------------
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return tree.IsEmpty();
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return tree.Count();
        }

        // --------------------------------------------------------------------
        // 修改
        // --------------------------------------------------------------------

        /// <summary>插入；键已存在时不覆盖，返回 {已存在位置, false}</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        Pair<Iterator, bool> Insert(const StoredValue& value)
        {
            return tree.InsertUnique(value);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> Insert(StoredValue&& value)
        {
            Pair<Iterator, bool> result = tree.InsertUnique(value);
            return result;
        }

        template <typename... Args>
        /// <summary>就地构造键值</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> Emplace(Args&&... args)
        {
            return tree.EmplaceUnique(std::forward<Args>(args)...);
        }

        /// <summary>插入或覆盖：无论键是否存在都写入 value</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> InsertOrAssign(const Key& key, const T& value)
        {
            Iterator existing = tree.Find(key);
            if (existing != End())
            {
                existing->Second = value;
                return Pair<Iterator, bool>(existing, false);
            }
            return tree.EmplaceUnique(key, value);
        }

        /// <summary>插入或覆盖（右值版本：值被移动进树节点）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> InsertOrAssign(const Key& key, T&& value)
        {
            Iterator existing = tree.Find(key);
            if (existing != End())
            {
                existing->Second = std::move(value);
                return Pair<Iterator, bool>(existing, false);
            }
            return tree.EmplaceUnique(key, std::move(value));
        }

        template <typename... Args>
        /// <summary>就地构造值（键存在时什么都不做）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> TryEmplace(const Key& key, Args&&... args)
        {
            Iterator existing = tree.Find(key);
            if (existing != End())
            {
                return Pair<Iterator, bool>(existing, false);
            }
            return tree.EmplaceUnique(key, std::forward<Args>(args)...);
        }

        /// <summary>删除键，返回删除个数（0 或 1）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SizeType Erase(const Key& key)
        {
            return tree.EraseKey(key);
        }

        /// <summary>删除迭代器所指元素，返回后继</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Iterator Erase(Iterator position)
        {
            return tree.Erase(position);
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            tree.Clear();
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(SortedDictionary& other) noexcept
        {
            tree.Swap(other.tree);
        }

        // --------------------------------------------------------------------
        // 查找
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Iterator Find(const Key& key)
        {
            return tree.Find(key);
        }

        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ConstIterator Find(const Key& key) const
        {
            return tree.Find(key);
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const Key& key) const
        {
            return tree.Find(key) != tree.End();
        }

        /// <summary>键等于 key 的元素个数（0 或 1）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] SizeType Count(const Key& key) const
        {
            return tree.Find(key) != tree.End() ? 1 : 0;
        }

        // --------------------------------------------------------------------
        //  .NET SortedDictionary<TKey,TValue> 对齐层
        // --------------------------------------------------------------------

        /// <summary>对应 SortedDictionary.Add：键已存在时抛异常</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Add(const Key& key, const T& value)
        {
            if (!tree.EmplaceUnique(key, value).Second)
            {
                Runtime::ThrowHelper::Throw<std::invalid_argument>("SortedDictionary: an item with the same key has already been added");
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const Key& key, T&& value)
        {
            if (!tree.EmplaceUnique(key, std::move(value)).Second)
            {
                Runtime::ThrowHelper::Throw<std::invalid_argument>("SortedDictionary: an item with the same key has already been added");
            }
        }

        /// <summary>对应 SortedDictionary.TryAdd</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool TryAdd(const Key& key, const T& value)
        {
            return tree.EmplaceUnique(key, value).Second;
        }

        /// <summary>尝试完成 <c>TryAdd</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryAdd(const Key& key, T&& value)
        {
            return tree.EmplaceUnique(key, std::move(value)).Second;
        }

        /// <summary>对应 SortedDictionary 的索引器写入</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        void SetItem(const Key& key, const T& value)
        {
            (void)InsertOrAssign(key, value);
        }

        /// <summary>设置 <c>SetItem</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetItem(const Key& key, T&& value)
        {
            (void)InsertOrAssign(key, std::move(value));
        }

        /// <summary>对应 SortedDictionary.ContainsKey</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ContainsKey(const Key& key) const
        {
            return tree.Find(key) != tree.End();
        }

        /// <summary>对应 SortedDictionary.ContainsValue</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ContainsValue(const T& value) const
        {
            for (ConstIterator it = Begin(); it != End(); ++it)
            {
                if (it->Second == value)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>对应 SortedDictionary.Remove</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Remove(const Key& key)
        {
            return tree.EraseKey(key) != 0;
        }

        /// <summary>对应 SortedDictionary.TryGetValue(key, out value)</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool TryGetValue(const Key& key, T& value) const
        {
            ConstIterator found = tree.Find(key);
            if (found == tree.End())
            {
                return false;
            }
            value = found->Second;
            return true;
        }

        /// <summary>对应 SortedDictionary.GetValueOrDefault</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T GetValueOrDefault(const Key& key) const
        {
            ConstIterator found = tree.Find(key);
            return found == tree.End() ? T() : found->Second;
        }

        /// <summary>获取 <c>GetValueOrDefault</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="defaultValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T GetValueOrDefault(const Key& key, const T& defaultValue) const
        {
            ConstIterator found = tree.Find(key);
            return found == tree.End() ? defaultValue : found->Second;
        }

        /// <summary>
        /// 对应 SortedDictionary.Keys：按比较器顺序返回键的快照。
        /// </summary>
        /// <returns>新的键列表（不与字典共享存储）。</returns>
        /// <remarks>
        /// 与 .NET 的 <c>KeyCollection</c> 不同，这里返回的是**副本**而非活视图：
        /// 本库不做引用计数，返回视图无法保证字典改动后仍然有效，也不符合
        /// 「返回值语义、无共享状态」的既定取向。需要视图语义时直接用
        /// <c>Begin()</c> / <c>End()</c> 迭代即可。
        /// </remarks>
        [[nodiscard]] Collections::List<Key> Keys() const
        {
            Collections::List<Key> keys;
            keys.Reserve(Count());
            for (ConstIterator it = Begin(); it != End(); ++it)
            {
                keys.PushBack(it->First);
            }
            return keys;
        }

        /// <summary>
        /// 对应 SortedDictionary.Values：按键顺序返回值快照。
        /// </summary>
        /// <returns>新的值列表（不与字典共享存储）。</returns>
        [[nodiscard]] Collections::List<T> Values() const
        {
            Collections::List<T> values;
            values.Reserve(Count());
            for (ConstIterator it = Begin(); it != End(); ++it)
            {
                values.PushBack(it->Second);
            }
            return values;
        }

        /// <summary>提供 <c>LowerBound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator LowerBound(const Key& key)
        {
            return tree.LowerBound(key);
        }

        /// <summary>提供 <c>LowerBound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator LowerBound(const Key& key) const
        {
            return tree.LowerBound(key);
        }

        /// <summary>提供 <c>UpperBound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator UpperBound(const Key& key)
        {
            return tree.UpperBound(key);
        }

        /// <summary>提供 <c>UpperBound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator UpperBound(const Key& key) const
        {
            return tree.UpperBound(key);
        }

        /// <summary>访问（键不存在时插入默认值）</summary>
        T& operator[](const Key& key)
        {
            Iterator existing = tree.Find(key);
            if (existing != End())
            {
                return existing->Second;
            }
            return tree.EmplaceUnique(key, T()).First->Second;
        }

        /// <summary>访问（键不存在时返回 nullptr）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* TryGetValue(const Key& key)
        {
            Iterator existing = tree.Find(key);
            return existing == End() ? nullptr : &(existing->Second);
        }

        /// <summary>尝试完成 <c>TryGetValue</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] const T* TryGetValue(const Key& key) const
        {
            ConstIterator existing = tree.Find(key);
            return existing == End() ? nullptr : &(existing->Second);
        }

        /// <summary>校验红黑树性质（测试用）</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool VerifyIntegrity() const
        {
            return tree.VerifyIntegrity();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const SortedDictionary& other) const
        {
            if (Count() != other.Count())
            {
                return false;
            }
            ConstIterator it1 = Begin();
            ConstIterator it2 = other.Begin();
            for (; it1 != End(); ++it1, ++it2)
            {
                if (!(it1->First == it2->First) || !(it1->Second == it2->Second))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const SortedDictionary& other) const
        {
            return !(*this == other);
        }
    };

    template <typename Key, typename T, typename Compare, typename Allocator>
    /// <summary>执行 <c>Swap</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="lhs">其类型与用途由方法签名决定。</param>
    /// <param name="rhs">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    inline void Swap(SortedDictionary<Key, T, Compare, Allocator>& lhs, SortedDictionary<Key, T, Compare, Allocator>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Collections
