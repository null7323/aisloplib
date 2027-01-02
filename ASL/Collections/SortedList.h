#pragma once

// ============================================================================
//  ASL/Collections/SortedList.h
//  有序数组字典（对应 System.Collections.Generic.SortedList<TKey, TValue>）
//
//  与 SortedDictionary 的区别
//  --------------------------------------------------------------------------
//  * SortedDictionary 是红黑树：插入 / 删除 O(log n)，内存分散；
//  * SortedList 是**有序数组**：查找 O(log n)（二分），插入 / 删除 O(n)
//    （后移元素），但遍历时内存连续、cache 友好，适合"构建一次、读取很多次"
//    的场景（配置表、查找表、字典序排名）。
//
//  用法
//  --------------------------------------------------------------------------
//      SortedList<String, int> table;
//      table.Add(String("b"), 2);
//      table.Add(String("a"), 1);
//      for (SizeType i = 0; i < table.Count(); ++i)
//      {
//          table.GetKeyAtIndex(i);      // a, b（按 key 递增）
//      }
//
//  说明
//  --------------------------------------------------------------------------
//  * 比较器是模板参数（默认 ASL::Less<TKey>），必须是严格弱序；
//  * 键唯一：Add 遇到重复键抛 InvalidOperationException，TryAdd 返回 false；
//  * Keys() / Values() 返回快照副本（与 .NET 的实时视图不同，避免悬垂引用）。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Runtime/Exceptions.h"
#include "List.h"

#include <utility>

namespace ASL::Collections
{
    template <typename TKey, typename TValue, typename Comparer = ASL::Less<TKey>>
    /// <summary>类型 <c>SortedList</c>：职责与用法见下列公开成员。</summary>
    class SortedList
    {
    private:
        /// <summary>别名 <c>Entry</c>：等价于声明中的目标类型。</summary>
        using Entry = Pair<TKey, TValue>;

        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Entry> items;
        /// <summary>保存 <c>comparer</c> 的状态；类型与取值范围见声明。</summary>
        Comparer comparer;

        /// <summary>第一个不小于 key 的位置（lower_bound）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType LowerBound(const TKey& key) const
        {
            SizeType low = 0;
            SizeType high = items.Count();
            while (low < high)
            {
                SizeType middle = low + (high - low) / 2;
                if (comparer(items[middle].First, key))
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            return low;
        }

        /// <summary>提供 <c>KeyEquals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool KeyEquals(const TKey& left, const TKey& right) const
        {
            return !comparer(left, right) && !comparer(right, left);
        }

        /// <summary>找到键对应的下标；不存在返回 InvalidIndex</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType IndexOfKeyInternal(const TKey& key) const
        {
            SizeType index = LowerBound(key);
            if (index < items.Count() && KeyEquals(items[index].First, key))
            {
                return index;
            }
            return InvalidIndex;
        }

    public:
        /// <summary>提供 <c>SortedList</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SortedList() = default;

        /// <summary>提供 <c>SortedList</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="keyComparer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SortedList(Comparer keyComparer)
            : comparer(std::move(keyComparer))
        {}

        // --------------------------------------------------------------------
        // 容量与查询
        // --------------------------------------------------------------------
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return items.Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return items.IsEmpty();
        }

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return items.Capacity();
        }

        /// <summary>提供 <c>Reserve</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reserve(SizeType count)
        {
            items.Reserve(count);
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            items.Clear();
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool ContainsKey(const TKey& key) const
        {
            return IndexOfKeyInternal(key) != InvalidIndex;
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool ContainsValue(const TValue& value) const
        {
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                if (items[i].Second == value)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>尝试完成 <c>TryGetValue</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetValue(const TKey& key, TValue& value) const
        {
            SizeType index = IndexOfKeyInternal(key);
            if (index == InvalidIndex)
            {
                return false;
            }
            value = items[index].Second;
            return true;
        }

        /// <summary>取不到时返回 fallback</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="fallback">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] TValue GetValueOrDefault(const TKey& key, const TValue& fallback = TValue()) const
        {
            TValue value{};
            return TryGetValue(key, value) ? value : fallback;
        }

        // --------------------------------------------------------------------
        // 修改
        // --------------------------------------------------------------------
        /// <summary>插入；键已存在时抛异常（与 .NET 的 Add 一致）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        void Add(const TKey& key, const TValue& value)
        {
            SizeType index = LowerBound(key);
            if (index < items.Count() && KeyEquals(items[index].First, key))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "An item with the same key has already been added");
            }
            items.Insert(items.Begin() + index, Entry(key, value));
        }

        /// <summary>Add 的右值重载</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        void Add(const TKey& key, TValue&& value)
        {
            SizeType index = LowerBound(key);
            if (index < items.Count() && KeyEquals(items[index].First, key))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "An item with the same key has already been added");
            }
            items.Insert(items.Begin() + index, Entry(key, std::move(value)));
        }

        /// <summary>键已存在时返回 false</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryAdd(const TKey& key, const TValue& value)
        {
            SizeType index = LowerBound(key);
            if (index < items.Count() && KeyEquals(items[index].First, key))
            {
                return false;
            }
            items.Insert(items.Begin() + index, Entry(key, value));
            return true;
        }

        /// <summary>尝试完成 <c>TryAdd</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryAdd(const TKey& key, TValue&& value)
        {
            SizeType index = LowerBound(key);
            if (index < items.Count() && KeyEquals(items[index].First, key))
            {
                return false;
            }
            items.Insert(items.Begin() + index, Entry(key, std::move(value)));
            return true;
        }

        /// <summary>插入或覆盖（等价于索引器赋值）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        void SetItem(const TKey& key, const TValue& value)
        {
            SizeType index = LowerBound(key);
            if (index < items.Count() && KeyEquals(items[index].First, key))
            {
                items[index].Second = value;
                return;
            }
            items.Insert(items.Begin() + index, Entry(key, value));
        }

        /// <summary>SetItem 的右值重载</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        void SetItem(const TKey& key, TValue&& value)
        {
            SizeType index = LowerBound(key);
            if (index < items.Count() && KeyEquals(items[index].First, key))
            {
                items[index].Second = std::move(value);
                return;
            }
            items.Insert(items.Begin() + index, Entry(key, std::move(value)));
        }

        /// <summary>按键取值；不存在时抛异常（.NET 索引器语义）</summary>
        [[nodiscard]] TValue& operator[](const TKey& key)
        {
            SizeType index = IndexOfKeyInternal(key);
            if (index == InvalidIndex)
            {
                Runtime::ThrowHelper::Throw<Runtime::KeyNotFoundException>(
                    String("The given key was not present in the dictionary"));
            }
            return items[index].Second;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const TValue& operator[](const TKey& key) const
        {
            SizeType index = IndexOfKeyInternal(key);
            if (index == InvalidIndex)
            {
                Runtime::ThrowHelper::Throw<Runtime::KeyNotFoundException>(
                    String("The given key was not present in the dictionary"));
            }
            return items[index].Second;
        }

        /// <summary>按键取值；不存在时插入默认值并返回引用（Dictionary 的 [] 语义）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] TValue& GetOrAdd(const TKey& key)
        {
            SizeType index = LowerBound(key);
            if (index < items.Count() && KeyEquals(items[index].First, key))
            {
                return items[index].Second;
            }
            items.Insert(items.Begin() + index, Entry(key, TValue()));
            return items[index].Second;
        }

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Remove(const TKey& key)
        {
            SizeType index = IndexOfKeyInternal(key);
            if (index == InvalidIndex)
            {
                return false;
            }
            items.Erase(items.Begin() + index);
            return true;
        }

        /// <summary>按位置删除（.NET 的 RemoveAt）</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool RemoveAt(SizeType index)
        {
            if (index >= items.Count())
            {
                return false;
            }
            items.Erase(items.Begin() + index);
            return true;
        }

        // --------------------------------------------------------------------
        // 按位置访问（有序数组的独特优势）
        // --------------------------------------------------------------------
        /// <summary>提供 <c>IndexOfKey</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType IndexOfKey(const TKey& key) const
        {
            return IndexOfKeyInternal(key);
        }

        /// <summary>提供 <c>IndexOfValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType IndexOfValue(const TValue& value) const
        {
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                if (items[i].Second == value)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        /// <summary>获取 <c>GetKeyAtIndex</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const TKey& GetKeyAtIndex(SizeType index) const
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            return items[index].First;
        }

        /// <summary>获取 <c>GetValueAtIndex</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] TValue& GetValueAtIndex(SizeType index)
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            return items[index].Second;
        }

        /// <summary>获取 <c>GetValueAtIndex</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const TValue& GetValueAtIndex(SizeType index) const
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            return items[index].Second;
        }

        /// <summary>设置 <c>SetValueAtIndex</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetValueAtIndex(SizeType index, const TValue& value)
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            items[index].Second = value;
        }

        // --------------------------------------------------------------------
        // 快照视图
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Keys</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<TKey> Keys() const
        {
            Collections::List<TKey> keys;
            keys.Reserve(items.Count());
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                keys.PushBack(items[i].First);
            }
            return keys;
        }

        /// <summary>提供 <c>Values</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<TValue> Values() const
        {
            Collections::List<TValue> values;
            values.Reserve(items.Count());
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                values.PushBack(items[i].Second);
            }
            return values;
        }

        /// <summary>提供 <c>Entries</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Entry>& Entries() const noexcept
        {
            return items;
        }

        /// <summary>键是否按升序排列（调试 / 自检用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsSorted() const
        {
            for (SizeType i = 1; i < items.Count(); ++i)
            {
                if (comparer(items[i].First, items[i - 1].First))
                {
                    return false;
                }
            }
            return true;
        }
    };
}  // namespace ASL::Collections
