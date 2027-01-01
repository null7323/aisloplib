#pragma once

// ============================================================================
//  ASL/Collections/HashSet.h
//  HashSet<T, Hasher, Equal, Allocator> —— 哈希集合
//
//  底层与 Dictionary 共用开放寻址表，只是“值即键”。
// ============================================================================

#include "../Core/Hash.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Memory/Allocator.h"
#include "Implementation/OpenAddressTable.h"
#include "SpecializedContainers.h"
#include "List.h"

#include <initializer_list>
#include <iterator>
#include <utility>

namespace ASL::Collections
{
    /// <summary>
    /// 哈希集合（开放寻址 + 指纹 + 自适应负载因子）。
    /// </summary>
    /// <remarks>
    /// 默认哈希器是 <see cref="ASL::TableHash"/>：集合只按低位掩码取桶，
    /// 算术/枚举元素因此走「一次乘法 + 一次右移」，字符串等类型自动回退到 `Hash&lt;T&gt;`。
    /// </remarks>
    template <typename T,
              typename Hasher = ASL::TableHash<T>,
              typename Equal = ASL::EqualTo<T>,
              typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>HashSet</c>：职责与用法见下列公开成员。</summary>
    class HashSet
    {
    private:
        /// <summary>别名 <c>TableType</c>：等价于声明中的目标类型。</summary>
        using TableType = Implementation::OpenAddressTable<T,
                                                   Implementation::IdentityKeyExtractor,
                                                   Hasher,
                                                   Equal,
                                                   Allocator>;
        /// <summary>保存 <c>table</c> 的状态；类型与取值范围见声明。</summary>
        TableType table;

    public:
        /// <summary>别名 <c>KeyType</c>：等价于声明中的目标类型。</summary>
        using KeyType       = T;
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType     = T;
        /// <summary>别名 <c>HasherType</c>：等价于声明中的目标类型。</summary>
        using HasherType    = Hasher;
        /// <summary>别名 <c>EqualType</c>：等价于声明中的目标类型。</summary>
        using EqualType     = Equal;
        /// <summary>别名 <c>AllocatorType</c>：等价于声明中的目标类型。</summary>
        using AllocatorType = Allocator;
        /// <summary>别名 <c>SizeType</c>：等价于声明中的目标类型。</summary>
        using SizeType      = ASL::SizeType;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator      = typename TableType::Iterator;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator = typename TableType::ConstIterator;
        /// <summary>别名 <c>SelfType</c>：等价于声明中的目标类型。</summary>
        using SelfType      = HashSet<T, Hasher, Equal, Allocator>;

        /// <summary>提供 <c>HashSet</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        HashSet() = default;

        /// <summary>提供 <c>HashSet</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        explicit HashSet(SizeType initialCapacity)
            : table(initialCapacity)
        {}

        /// <summary>提供 <c>HashSet</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="init">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        HashSet(std::initializer_list<T> init)
        {
            table.Reserve(init.size());
            for (const T& value : init)
            {
                Insert(value);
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

        // --------------------------------------------------------------------
        // 修改
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> Insert(const T& value)
        {
            Pair<T*, bool> result = table.EmplaceKey(value, value);
            return Pair<Iterator, bool>(IteratorOf(result.First), result.Second);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> Insert(T&& value)
        {
            Pair<T*, bool> result = table.EmplaceKey(value, std::move(value));
            return Pair<Iterator, bool>(IteratorOf(result.First), result.Second);
        }

        // ----------------------------------------------------------------
        //  .NET HashSet<T> 对齐层
        // ----------------------------------------------------------------
        /// <summary>对应 HashSet.Add：返回是否真的插入了</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Add(const T& value)
        {
            return Insert(value).Second;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Add(T&& value)
        {
            return Insert(std::move(value)).Second;
        }

        /// <summary>对应 HashSet.Remove</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Remove(const T& value)
        {
            return Erase(value) != 0;
        }

        template <typename... Args>
        /// <summary>提供 <c>Emplace</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> Emplace(Args&&... args)
        {
            // 先构造出元素以便取键，再交给表做去重判断
            T temporary(std::forward<Args>(args)...);
            Pair<T*, bool> result = table.EmplaceKey(temporary, std::move(temporary));
            return Pair<Iterator, bool>(IteratorOf(result.First), result.Second);
        }

        /// <summary>移除 <c>Erase</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SizeType Erase(const T& value)
        {
            return table.Erase(value) ? 1 : 0;
        }

        /// <summary>移除 <c>Erase</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Iterator Erase(Iterator position)
        {
            Iterator next = position;
            ++next;
            table.Erase(*position);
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
        void Swap(HashSet& other) noexcept
        {
            table.Swap(other.table);
        }

        // --------------------------------------------------------------------
        // 查找
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Iterator Find(const T& value)
        {
            return table.FindIterator(value);
        }

        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ConstIterator Find(const T& value) const
        {
            return table.FindIterator(value);
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const T& value) const
        {
            return table.FindBy(value) != nullptr;
        }

        /// <summary>异构包含判断（字符串视图/字面量，零分配）。</summary>
        template <typename Arg>
            requires (!std::is_same_v<std::remove_cvref_t<Arg>, T>
                && requires (const Hasher& hasher, const Equal& equal,
                             const Arg& candidate, const T& value)
                {
                    { hasher(candidate) } -> std::convertible_to<SizeType>;
                    { equal(candidate, value) } -> std::convertible_to<bool>;
                })
        /// <summary>函数 <c>Contains</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Contains(const Arg& value) const
        {
            return table.FindBy(value) != nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const HashSet& other) const
        {
            if (Count() != other.Count())
            {
                return false;
            }
            for (ConstIterator it = Begin(); it != End(); ++it)
            {
                if (!other.Contains(*it))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const HashSet& other) const
        {
            return !(*this == other);
        }

        // --------------------------------------------------------------------
        //  集合运算（对应 .NET HashSet<T> / SortedSet<T> 的 10 个方法）
        //    都按"先收集再改动"的方式实现：遍历期间改表会让迭代器失效，
        //    所以先把待删元素抄进临时列表，再统一删。
        // --------------------------------------------------------------------
        /// <summary>对应 UnionWith：并入 other 的全部元素。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void UnionWith(const SelfType& other)
        {
            if (&other == this)
            {
                return;
            }
            for (ConstIterator it = other.Begin(); it != other.End(); ++it)
            {
                Insert(*it);
            }
        }

        /// <summary>对应 IntersectWith：只保留同时出现在 other 里的元素。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void IntersectWith(const SelfType& other)
        {
            if (&other == this)
            {
                return;
            }
            if (other.Count() == 0)
            {
                Clear();
                return;
            }
            List<T> doomed;
            for (ConstIterator it = Begin(); it != End(); ++it)
            {
                if (!other.Contains(*it))
                {
                    doomed.PushBack(*it);
                }
            }
            for (SizeType i = 0; i < doomed.Count(); ++i)
            {
                Erase(doomed[i]);
            }
        }

        /// <summary>对应 ExceptWith：移除出现在 other 里的元素。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void ExceptWith(const SelfType& other)
        {
            if (&other == this)
            {
                Clear();
                return;
            }
            if (other.Count() == 0)
            {
                return;
            }
            List<T> doomed;
            for (ConstIterator it = other.Begin(); it != other.End(); ++it)
            {
                if (Contains(*it))
                {
                    doomed.PushBack(*it);
                }
            }
            for (SizeType i = 0; i < doomed.Count(); ++i)
            {
                Erase(doomed[i]);
            }
        }

        /// <summary>对应 SymmetricExceptWith：只保留恰好出现在一边的元素。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void SymmetricExceptWith(const SelfType& other)
        {
            if (&other == this)
            {
                Clear();
                return;
            }
            // 先抄下"other 里有、我没有"的元素，再删交集，最后补进去
            List<T> toAdd;
            for (ConstIterator it = other.Begin(); it != other.End(); ++it)
            {
                if (!Contains(*it))
                {
                    toAdd.PushBack(*it);
                }
            }
            ExceptWith(other);
            for (SizeType i = 0; i < toAdd.Count(); ++i)
            {
                Insert(toAdd[i]);
            }
        }

        /// <summary>对应 IsSubsetOf：本集合的每个元素都在 other 里。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>是子集时为 true。</returns>
        [[nodiscard]] bool IsSubsetOf(const SelfType& other) const
        {
            if (Count() > other.Count())
            {
                return false;
            }
            for (ConstIterator it = Begin(); it != End(); ++it)
            {
                if (!other.Contains(*it))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>对应 IsProperSubsetOf：真子集（是子集且元素更少）。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>是真子集时为 true。</returns>
        [[nodiscard]] bool IsProperSubsetOf(const SelfType& other) const
        {
            return Count() < other.Count() && IsSubsetOf(other);
        }

        /// <summary>对应 IsSupersetOf：other 的每个元素都在本集合里。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>是超集时为 true。</returns>
        [[nodiscard]] bool IsSupersetOf(const SelfType& other) const
        {
            if (Count() < other.Count())
            {
                return false;
            }
            for (ConstIterator it = other.Begin(); it != other.End(); ++it)
            {
                if (!Contains(*it))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>对应 IsProperSupersetOf：真超集（是超集且元素更多）。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>是真超集时为 true。</returns>
        [[nodiscard]] bool IsProperSupersetOf(const SelfType& other) const
        {
            return Count() > other.Count() && IsSupersetOf(other);
        }

        /// <summary>对应 Overlaps：两个集合有公共元素。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>有交集时为 true。</returns>
        [[nodiscard]] bool Overlaps(const SelfType& other) const
        {
            if (Count() == 0 || other.Count() == 0)
            {
                return false;
            }
            // 从元素少的一边扫，减少查找次数
            if (Count() <= other.Count())
            {
                for (ConstIterator it = Begin(); it != End(); ++it)
                {
                    if (other.Contains(*it))
                    {
                        return true;
                    }
                }
                return false;
            }
            for (ConstIterator it = other.Begin(); it != other.End(); ++it)
            {
                if (Contains(*it))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>对应 SetEquals：两个集合元素完全相同。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] bool SetEquals(const SelfType& other) const
        {
            return *this == other;
        }

    private:
        /// <summary>提供 <c>IteratorOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator IteratorOf(T* pointer) noexcept
        {
            return pointer == nullptr ? End() : table.FindIterator(*pointer);
        }
    };

    template <typename T, typename Hasher, typename Equal, typename Allocator>
    /// <summary>函数 <c>Swap</c>：按参数完成对应操作。</summary>
    /// <param name="lhs">输入参数 <c>lhs</c>。</param>
    /// <param name="rhs">输入参数 <c>rhs</c>。</param>
    /// <returns>操作结果。</returns>
    inline void Swap(HashSet<T, Hasher, Equal, Allocator>& lhs,
                     HashSet<T, Hasher, Equal, Allocator>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Collections
