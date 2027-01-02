#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Collections/Dictionary.h
//  Dictionary<Key, T, Hasher, Equal, Allocator> —— 哈希关联容器
//
//  均摊 O(1) 的查找 / 插入 / 删除。底层为开放寻址 + 分离元数据数组
//  （详见 Implementation/OpenAddressTable.h）。
//
//  与 SortedDictionary 的取舍：
//    * Dictionary 查找更快（无比较树高开销，且 cache 友好），但不保证顺序；
//    * 插入可能触发 rehash，届时所有迭代器失效；
//    * 需要有序遍历或稳定的元素地址时请用 SortedDictionary。
// ============================================================================

#include "../Core/Hash.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Memory/Allocator.h"
#include "Implementation/OpenAddressTable.h"
#include "SpecializedContainers.h"
#include "List.h"

#include <initializer_list>
#include <stdexcept>
#include <iterator>
#include <utility>

namespace ASL::Collections
{
    /// <summary>
    /// 键值字典（开放寻址 + 指纹 + 自适应负载因子）。
    /// </summary>
    /// <remarks>
    /// 默认哈希器是 <see cref="ASL::TableHash"/> 而不是 <see cref="ASL::Hash"/>：
    /// 哈希表只按低位掩码取桶，算术/枚举键因此可以走「一次乘法 + 一次右移」的
    /// 乘法-移位混合（比通用混合器少一半串行延迟），字符串等类型自动回退到 `Hash&lt;Key&gt;`。
    /// 需要统计型强混合（或自定义分布）时显式传第三个模板参数即可。
    /// </remarks>
    template <typename Key,
              typename T,
              typename Hasher = ASL::TableHash<Key>,
              typename Equal = ASL::EqualTo<Key>,
              typename Allocator = ASL::Memory::DefaultAllocator<ASL::Pair<Key, T>>>
    /// <summary>类型 <c>Dictionary</c>：职责与用法见下列公开成员。</summary>
    class Dictionary
    {
    private:
        /// <summary>别名 <c>StoredValue</c>：等价于声明中的目标类型。</summary>
        using StoredValue = ASL::Pair<Key, T>;
        /// <summary>别名 <c>TableType</c>：等价于声明中的目标类型。</summary>
        using TableType = Implementation::OpenAddressTable<StoredValue,
                                                   Implementation::FirstKeyExtractor<Key, StoredValue>,
                                                   Hasher,
                                                   Equal,
                                                   Allocator>;
        /// <summary>保存 <c>table</c> 的状态；类型与取值范围见声明。</summary>
        TableType table;

    public:
        /// <summary>别名 <c>KeyType</c>：等价于声明中的目标类型。</summary>
        using KeyType        = Key;
        /// <summary>别名 <c>MappedType</c>：等价于声明中的目标类型。</summary>
        using MappedType     = T;
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType      = StoredValue;
        /// <summary>别名 <c>HasherType</c>：等价于声明中的目标类型。</summary>
        using HasherType     = Hasher;
        /// <summary>别名 <c>EqualType</c>：等价于声明中的目标类型。</summary>
        using EqualType      = Equal;
        /// <summary>别名 <c>AllocatorType</c>：等价于声明中的目标类型。</summary>
        using AllocatorType  = Allocator;
        /// <summary>别名 <c>SizeType</c>：等价于声明中的目标类型。</summary>
        using SizeType       = ASL::SizeType;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator       = typename TableType::Iterator;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator  = typename TableType::ConstIterator;

        /// <summary>提供 <c>Dictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Dictionary() = default;

        /// <summary>提供 <c>Dictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Dictionary(SizeType initialCapacity)
            : table(initialCapacity)
        {}

        /// <summary>提供 <c>Dictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="init">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Dictionary(std::initializer_list<StoredValue> init)
        {
            table.Reserve(init.size());
            for (const StoredValue& value : init)
            {
                Insert(value.First, value.Second);
            }
        }

        // --------------------------------------------------------------------
        // 迭代器
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator Begin() noexcept
        {
            return table.Begin();
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept
        {
            return table.Begin();
        }

        /// <summary>提供 <c>CBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CBegin() const noexcept
        {
            return table.CBegin();
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator End() noexcept
        {
            return table.End();
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator End() const noexcept
        {
            return table.End();
        }

        /// <summary>提供 <c>CEnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CEnd() const noexcept
        {
            return table.CEnd();
        }

        // --------------------------------------------------------------------
        // 容量
        // --------------------------------------------------------------------
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return table.IsEmpty();
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return table.Count();
        }

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return table.Capacity();
        }

        /// <summary>执行 <c>LoadFactor</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double LoadFactor() const noexcept
        {
            return table.LoadFactor();
        }

        /// <summary>提供 <c>Reserve</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reserve(SizeType count)
        {
            table.Reserve(count);
        }

        /// <summary>提供 <c>Rehash</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="newCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Rehash(SizeType newCapacity)
        {
            table.RehashTo(newCapacity);
        }

        // --------------------------------------------------------------------
        // 修改
        // --------------------------------------------------------------------

        /// <summary>插入；键已存在时不覆盖</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> Insert(const Key& key, const T& value)
        {
            Pair<StoredValue*, bool> result = table.EmplaceKey(key, key, value);
            return Pair<Iterator, bool>(IteratorOf(result.First), result.Second);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> Insert(const Key& key, T&& value)
        {
            Pair<StoredValue*, bool> result = table.EmplaceKey(key, key, std::move(value));
            return Pair<Iterator, bool>(IteratorOf(result.First), result.Second);
        }

        /// <summary>插入或覆盖</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> InsertOrAssign(const Key& key, const T& value)
        {
            StoredValue* existing = table.FindBy(key);
            if (existing != nullptr)
            {
                existing->Second = value;
                return Pair<Iterator, bool>(IteratorOf(existing), false);
            }
            Pair<StoredValue*, bool> result = table.EmplaceKey(key, key, value);
            return Pair<Iterator, bool>(IteratorOf(result.First), result.Second);
        }

        /// <summary>插入或覆盖（右值版本：值被移动进字典）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> InsertOrAssign(const Key& key, T&& value)
        {
            StoredValue* existing = table.FindBy(key);
            if (existing != nullptr)
            {
                existing->Second = std::move(value);
                return Pair<Iterator, bool>(IteratorOf(existing), false);
            }
            Pair<StoredValue*, bool> result = table.EmplaceKey(key, key, std::move(value));
            return Pair<Iterator, bool>(IteratorOf(result.First), result.Second);
        }

        template <typename... Args>
        /// <summary>就地构造值（键存在时什么都不做）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> TryEmplace(const Key& key, Args&&... args)
        {
            if (table.FindBy(key) != nullptr)
            {
                return Pair<Iterator, bool>(Find(key), false);
            }
            Pair<StoredValue*, bool> result = table.EmplaceKey(key, key, std::forward<Args>(args)...);
            return Pair<Iterator, bool>(IteratorOf(result.First), result.Second);
        }

        /// <summary>删除键，返回删除个数（0 或 1）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SizeType Erase(const Key& key)
        {
            return table.Erase(key) ? 1 : 0;
        }

        /// <summary>删除迭代器所指元素，返回后继</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Iterator Erase(Iterator position)
        {
            Iterator next = position;
            ++next;
            table.Erase(position->First);
            return next;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            table.Clear();
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(Dictionary& other) noexcept
        {
            table.Swap(other.table);
        }

        // --------------------------------------------------------------------
        // 查找 / 访问
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Iterator Find(const Key& key)
        {
            return table.FindIterator(key);
        }

        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ConstIterator Find(const Key& key) const
        {
            return table.FindIterator(key);
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const Key& key) const
        {
            return table.FindBy(key) != nullptr;
        }

        /// <summary>异构包含判断（视图键，零分配）。</summary>
        template <typename KeyArg>
            requires (!std::is_same_v<std::remove_cvref_t<KeyArg>, Key>
                && requires (const Hasher& hasher, const Equal& equal,
                             const KeyArg& candidate, const Key& key)
                {
                    { hasher(candidate) } -> std::convertible_to<SizeType>;
                    { equal(candidate, key) } -> std::convertible_to<bool>;
                })
        /// <summary>函数 <c>Contains</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Contains(const KeyArg& key) const
        {
            return table.FindBy(key) != nullptr;
        }

        /// <summary>访问（键不存在时插入默认值）</summary>
        T& operator[](const Key& key)
        {
            StoredValue* existing = table.FindBy(key);
            if (existing != nullptr)
            {
                return existing->Second;
            }
            Pair<StoredValue*, bool> result = table.EmplaceKey(key, key, T());
            return result.First->Second;
        }

        /// <summary>异构查找（接受可哈希/可比较的键视图，零分配）。</summary>
        /// <remarks>
        /// 主接口只接受 <c>const Key&amp;</c>，用 <c>U8StringView</c> 查
        /// <c>Dictionary&lt;U8String, T&gt;</c> 时必须先构造一个 U8String——
        /// 每次查找一次分配。此重载把键原样交给哈希表，由哈希器/比较器的
        /// 视图重载处理；不满足约束时不会参与重载。
        /// </remarks>
        template <typename KeyArg>
            requires (!std::is_same_v<std::remove_cvref_t<KeyArg>, Key>
                && requires (const Hasher& hasher, const Equal& equal,
                             const KeyArg& candidate, const Key& key)
                {
                    { hasher(candidate) } -> std::convertible_to<SizeType>;
                    { equal(candidate, key) } -> std::convertible_to<bool>;
                })
        /// <summary>函数 <c>TryGetValue</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] T* TryGetValue(const KeyArg& key)
        {
            StoredValue* existing = table.FindBy(key);
            return existing == nullptr ? nullptr : &(existing->Second);
        }

        /// <summary>异构查找（const 版本）。</summary>
        template <typename KeyArg>
            requires (!std::is_same_v<std::remove_cvref_t<KeyArg>, Key>
                && requires (const Hasher& hasher, const Equal& equal,
                             const KeyArg& candidate, const Key& key)
                {
                    { hasher(candidate) } -> std::convertible_to<SizeType>;
                    { equal(candidate, key) } -> std::convertible_to<bool>;
                })
        /// <summary>函数 <c>TryGetValue</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const T* TryGetValue(const KeyArg& key) const
        {
            const StoredValue* existing = table.FindBy(key);
            return existing == nullptr ? nullptr : &(existing->Second);
        }

        /// <summary>访问（键不存在时返回 nullptr）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] T* TryGetValue(const Key& key)
        {
            StoredValue* existing = table.FindBy(key);
            return existing == nullptr ? nullptr : &(existing->Second);
        }

        /// <summary>尝试完成 <c>TryGetValue</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] const T* TryGetValue(const Key& key) const
        {
            const StoredValue* existing = table.FindBy(key);
            return existing == nullptr ? nullptr : &(existing->Second);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Dictionary& other) const
        {
            if (Count() != other.Count())
            {
                return false;
            }
            for (ConstIterator it = Begin(); it != End(); ++it)
            {
                const T* otherValue = other.TryGetValue(it->First);
                if (otherValue == nullptr || !(*otherValue == it->Second))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const Dictionary& other) const
        {
            return !(*this == other);
        }

        // --------------------------------------------------------------------
        //  .NET Dictionary<TKey,TValue> 对齐层
        //
        //  本库惯用 Insert / InsertOrAssign / Erase / Contains / TryGetValue(指针)；
        //  下面这组同名方法与 .NET 一一对应（TryGetValue 的 out 参数重载一起提供）。
        // --------------------------------------------------------------------

        /// <summary>对应 Dictionary.Add：键已存在时抛 ArgumentException</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        void Add(const Key& key, const T& value)
        {
            if (!table.EmplaceKey(key, key, value).Second)
            {
                Runtime::ThrowHelper::Throw<std::invalid_argument>("Dictionary: an item with the same key has already been added");
            }
        }

        /// <summary>Add 的右值重载：值被移动进字典</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        void Add(const Key& key, T&& value)
        {
            if (!table.EmplaceKey(key, key, std::move(value)).Second)
            {
                Runtime::ThrowHelper::Throw<std::invalid_argument>("Dictionary: an item with the same key has already been added");
            }
        }

        /// <summary>对应 Dictionary.TryAdd</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryAdd(const Key& key, const T& value)
        {
            return table.EmplaceKey(key, key, value).Second;
        }

        /// <summary>尝试完成 <c>TryAdd</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryAdd(const Key& key, T&& value)
        {
            return table.EmplaceKey(key, key, std::move(value)).Second;
        }

        /// <summary>对应 Dictionary.Remove：键存在返回 true</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool Remove(const Key& key)
        {
            return table.Erase(key);
        }

        /// <summary>对应 Dictionary.ContainsKey</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool ContainsKey(const Key& key) const
        {
            return table.FindBy(key) != nullptr;
        }

        /// <summary>对应 Dictionary.ContainsValue</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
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

        /// <summary>对应 Dictionary.TryGetValue(key, out value)</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetValue(const Key& key, T& value) const
        {
            const T* found = TryGetValue(key);
            if (found == nullptr)
            {
                return false;
            }
            value = *found;
            return true;
        }

        /// <summary>对应 Dictionary.GetValueOrDefault(key)</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] T GetValueOrDefault(const Key& key) const
        {
            const T* found = TryGetValue(key);
            return found == nullptr ? T() : *found;
        }

        /// <summary>对应 Dictionary.GetValueOrDefault(key, defaultValue)</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="defaultValue">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] T GetValueOrDefault(const Key& key, const T& defaultValue) const
        {
            const T* found = TryGetValue(key);
            return found == nullptr ? defaultValue : *found;
        }

        /// <summary>对应 Dictionary 的索引器写入（等价于 InsertOrAssign）</summary>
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

        /// <summary>对应 Dictionary.Keys</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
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

        /// <summary>对应 Dictionary.Values</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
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

        /// <summary>对应 Dictionary.TrimExcess：收缩到"刚好装下现有元素"的容量</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TrimExcess()
        {
            SizeType target = 4;
            while (target < Count() * 2)
            {
                target *= 2;
            }
            table.RehashTo(target);
        }

    private:
        /// <summary>提供 <c>IteratorOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator IteratorOf(StoredValue* pointer) noexcept
        {
            if (pointer == nullptr)
            {
                return End();
            }
            // 插入/查找已经得到槽位元素；直接按地址构造迭代器，
            // 避免再次哈希和线性探测。指针必须来自 table 的槽数组。
            return table.IteratorFromPointer(pointer);
        }
    };

    template <typename Key, typename T, typename Hasher, typename Equal, typename Allocator>
    /// <summary>函数 <c>Swap</c>：按参数完成对应操作。</summary>
    /// <param name="lhs">输入参数 <c>lhs</c>。</param>
    /// <param name="rhs">输入参数 <c>rhs</c>。</param>
    /// <returns>操作结果。</returns>
    inline void Swap(Dictionary<Key, T, Hasher, Equal, Allocator>& lhs,
                     Dictionary<Key, T, Hasher, Equal, Allocator>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Collections
