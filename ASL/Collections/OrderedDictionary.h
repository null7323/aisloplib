#pragma once

// ============================================================================
//  ASL/Collections/OrderedDictionary.h
//  OrderedDictionary<TKey,TValue> —— 对应 .NET 9 的泛型 OrderedDictionary
//
//  与 Collections::Specialized::OrderedDictionary（非泛型、String→String）不同：
//  这里是泛型版本，.NET 9 起才有。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 双重结构：List<KeyValuePair> 保持插入顺序，Dictionary<TKey, SizeType> 把
//     键映射到 List 下标，ContainsKey / TryGetValue / IndexOf 都是 O(1)。
//  2. 在中间插入或删除会让后续下标整体平移，所以 ReindexFrom 是 O(n)——
//     与 .NET 的 RemoveAt / Insert 开销一致。
//  3. Add 遇到重复键抛 Runtime::ArgumentException；TryAdd 返回 false；
//     At(key) 缺失抛 Runtime::KeyNotFoundException；operator[] 采用 C++
//     容器习惯（缺失则插入默认值），可以当 setter 用。
//  4. 迭代器就是 List 的裸指针，按插入顺序遍历；支持 range-for。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "List.h"
#include "Dictionary.h"

#include <utility>

namespace ASL::Collections
{
    template <typename TKey, typename TValue,
              typename Hasher = ASL::Hash<TKey>,
              typename Equal = ASL::EqualTo<TKey>>
    /// <summary>类型 <c>OrderedDictionary</c>：职责与用法见下列公开成员。</summary>
    class OrderedDictionary
    {
    public:
        /// <summary>类型 <c>KeyValuePair</c>：职责与用法见下列公开成员。</summary>
        struct KeyValuePair
        {
            TKey Key{};
            TValue Value{};

            /// <summary>提供 <c>KeyValuePair</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            KeyValuePair() = default;
            /// <summary>提供 <c>KeyValuePair</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            KeyValuePair(const TKey& key, const TValue& value)
                : Key(key)
                , Value(value)
            {}
        };

        /// <summary>别名 <c>KeyType</c>：等价于声明中的目标类型。</summary>
        using KeyType      = TKey;
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType    = TValue;
        /// <summary>别名 <c>EntryType</c>：等价于声明中的目标类型。</summary>
        using EntryType    = KeyValuePair;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator     = KeyValuePair*;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator = const KeyValuePair*;

    private:
        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        List<KeyValuePair> items;
        /// <summary>保存 <c>index</c> 的状态；类型与取值范围见声明。</summary>
        Dictionary<TKey, SizeType, Hasher, Equal> index;

        /// <summary>校验输入是否满足 <c>CheckIndex</c> 描述的约束。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CheckIndex(SizeType position) const
        {
            if (position >= items.Count())
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("OrderedDictionary: index is outside the collection."));
            }
        }

        /// <summary>提供 <c>ReindexFrom</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="start">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ReindexFrom(SizeType start) noexcept
        {
            for (SizeType i = start; i < items.Count(); ++i)
            {
                index[items[i].Key] = i;
            }
        }

    public:
        /// <summary>提供 <c>OrderedDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        OrderedDictionary() = default;

        /// <summary>提供 <c>OrderedDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit OrderedDictionary(SizeType initialCapacity)
        {
            // List(SizeType) 是"构造 count 个元素"，不是预留容量，所以这里只 Reserve
            EnsureCapacity(initialCapacity);
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return items.Count(); }
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return items.Count() == 0; }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            items.Clear();
            index.Clear();
        }

        /// <summary>提供 <c>EnsureCapacity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureCapacity(SizeType capacity)
        {
            items.Reserve(capacity);
        }

        // ---- 添加 ----
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const TKey& key, const TValue& value)
        {
            if (!TryAdd(key, value))
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("OrderedDictionary: an item with the same key already exists."));
            }
        }

        /// <summary>尝试完成 <c>TryAdd</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryAdd(const TKey& key, const TValue& value)
        {
            if (index.ContainsKey(key)) { return false; }
            items.PushBack(KeyValuePair(key, value));
            index.Add(key, items.Count() - 1);
            return true;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Insert(SizeType position, const TKey& key, const TValue& value)
        {
            if (position > items.Count())
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("OrderedDictionary.Insert: position is outside the collection."));
            }
            if (index.ContainsKey(key))
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("OrderedDictionary: an item with the same key already exists."));
            }
            items.Insert(static_cast<Int32>(position), KeyValuePair(key, value));
            ReindexFrom(position);
        }

        // ---- 删除 ----
        /// <summary>移除 <c>RemoveAt</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RemoveAt(SizeType position)
        {
            CheckIndex(position);
            const TKey key = items[position].Key;
            index.Remove(key);
            items.RemoveAt(static_cast<Int32>(position));
            ReindexFrom(position);
        }

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Remove(const TKey& key)
        {
            SizeType position = 0;
            if (!index.TryGetValue(key, position)) { return false; }
            RemoveAt(position);
            return true;
        }

        // ---- 查询 ----
        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool ContainsKey(const TKey& key) const
        {
            return index.ContainsKey(key);
        }

        /// <summary>尝试完成 <c>TryGetValue</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetValue(const TKey& key, TValue& value) const
        {
            SizeType position = 0;
            if (!index.TryGetValue(key, position)) { return false; }
            value = items[position].Value;
            return true;
        }

        /// <summary>返回插入顺序中的下标；不存在返回 InvalidIndex</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] SizeType IndexOf(const TKey& key) const
        {
            SizeType position = 0;
            return index.TryGetValue(key, position) ? position : InvalidIndex;
        }

        /// <summary>获取 <c>GetAt</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const KeyValuePair& GetAt(SizeType position) const
        {
            CheckIndex(position);
            return items[position];
        }

        /// <summary>提供 <c>KeyAt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const TKey& KeyAt(SizeType position) const { return GetAt(position).Key; }
        /// <summary>提供 <c>ValueAt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const TValue& ValueAt(SizeType position) const { return GetAt(position).Value; }

        /// <summary>设置 <c>SetAt</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAt(SizeType position, const TValue& value)
        {
            CheckIndex(position);
            items[position].Value = value;
        }

        /// <summary>只读访问；键不存在抛 KeyNotFoundException（不会插入）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const TValue& At(const TKey& key) const
        {
            SizeType position = 0;
            if (!index.TryGetValue(key, position))
            {
                Runtime::ThrowHelpers::ThrowKeyNotFound();
            }
            return items[position].Value;
        }

        /// <summary>C++ 习惯：读不存在的键时插入默认值，可直接当 setter 用</summary>
        [[nodiscard]] TValue& operator[](const TKey& key)
        {
            SizeType position = 0;
            if (!index.TryGetValue(key, position))
            {
                TryAdd(key, TValue{});
                position = items.Count() - 1;
            }
            return items[position].Value;
        }

        /// <summary>提供 <c>Keys</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<TKey> Keys() const
        {
            List<TKey> result(items.Count());
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i) { result[i] = items[i].Key; }
            return result;
        }

        /// <summary>提供 <c>Values</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<TValue> Values() const
        {
            List<TValue> result(items.Count());
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i) { result[i] = items[i].Value; }
            return result;
        }

        // ---- 迭代（按插入顺序）----
        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator Begin() noexcept { return items.Begin(); }
        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator End() noexcept { return items.End(); }
        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept { return items.Begin(); }
        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator End() const noexcept { return items.End(); }
        /// <summary>提供 <c>begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator begin() noexcept { return Begin(); }
        /// <summary>提供 <c>end</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator end() noexcept { return End(); }
        /// <summary>提供 <c>begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator begin() const noexcept { return Begin(); }
        /// <summary>提供 <c>end</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator end() const noexcept { return End(); }
    };
}  // namespace ASL::Collections

namespace ASL
{
    /// <summary>别名 <c>Collections::OrderedDictionary</c>：等价于声明中的目标类型。</summary>
    using Collections::OrderedDictionary;
}  // namespace ASL
