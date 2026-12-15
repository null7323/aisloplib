#pragma once

// ============================================================================
//  ASL/Collections/SortedSet.h
//  SortedSet<T, Compare, Allocator> —— 有序集合（元素唯一）
//
//  与 SortedDictionary 共用同一套红黑树内核，只是“值即键”。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../Core/Hash.h"
#include "../Core/Utility.h"
#include "../Memory/Allocator.h"
#include "Implementation/RedBlackTree.h"
#include "IteratorAccess.h"

#include <initializer_list>
#include <iterator>
#include "IteratorAccess.h"
#include "List.h"

#include <utility>

namespace ASL::Collections
{
    template <typename T,
              typename Compare = ASL::Less<T>,
              typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>SortedSet</c>：职责与用法见下列公开成员。</summary>
    class SortedSet
    {
    private:
        /// <summary>别名 <c>TreeType</c>：等价于声明中的目标类型。</summary>
        using TreeType = Implementation::RedBlackTree<T, T, Implementation::IdentityKeyExtractor, Compare, Allocator>;
        /// <summary>保存 <c>tree</c> 的状态；类型与取值范围见声明。</summary>
        TreeType tree;

    public:
        /// <summary>别名 <c>KeyType</c>：等价于声明中的目标类型。</summary>
        using KeyType        = T;
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType      = T;
        /// <summary>别名 <c>KeyCompare</c>：等价于声明中的目标类型。</summary>
        using KeyCompare     = Compare;
        /// <summary>别名 <c>AllocatorType</c>：等价于声明中的目标类型。</summary>
        using AllocatorType  = Allocator;
        /// <summary>别名 <c>SizeType</c>：等价于声明中的目标类型。</summary>
        using SizeType       = ASL::SizeType;
        /// <summary>别名 <c>Reference</c>：等价于声明中的目标类型。</summary>
        using Reference      = const T&;
        /// <summary>别名 <c>SelfType</c>：等价于声明中的目标类型。</summary>
        using SelfType       = SortedSet<T, Compare, Allocator>;
        /// <summary>别名 <c>ConstReference</c>：等价于声明中的目标类型。</summary>
        using ConstReference = const T&;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator       = typename TreeType::Iterator;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator  = typename TreeType::ConstIterator;
        /// <summary>别名 <c>ReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ReverseIterator = std::reverse_iterator<Iterator>;
        /// <summary>别名 <c>ConstReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ConstReverseIterator = std::reverse_iterator<ConstIterator>;

        /// <summary>提供 <c>SortedSet</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SortedSet() = default;

        /// <summary>提供 <c>SortedSet</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SortedSet(const Compare& compare)
            : tree(compare)
        {}

        /// <summary>提供 <c>SortedSet</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="init">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SortedSet(std::initializer_list<T> init)
        {
            for (const T& value : init)
            {
                Insert(value);
            }
        }

        /// <summary>提供 <c>SortedSet</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SortedSet(const SortedSet& other) = default;
        /// <summary>提供 <c>SortedSet</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SortedSet(SortedSet&& other) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        SortedSet& operator=(const SortedSet& other) = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        SortedSet& operator=(SortedSet&& other) noexcept = default;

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
        // 容量 / 修改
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

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> Insert(const T& value)
        {
            return tree.InsertUnique(value);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> Insert(T&& value)
        {
            return tree.InsertUnique(value);
        }

        template <typename... Args>
        /// <summary>提供 <c>Emplace</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Pair<Iterator, bool> Emplace(Args&&... args)
        {
            return tree.EmplaceUnique(std::forward<Args>(args)...);
        }

        /// <summary>移除 <c>Erase</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SizeType Erase(const T& value)
        {
            return tree.EraseKey(value);
        }

        /// <summary>移除 <c>Erase</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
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
        void Swap(SortedSet& other) noexcept
        {
            tree.Swap(other.tree);
        }

        // --------------------------------------------------------------------
        // 查找
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Iterator Find(const T& value)
        {
            return tree.Find(value);
        }

        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ConstIterator Find(const T& value) const
        {
            return tree.Find(value);
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const T& value) const
        {
            return tree.Find(value) != tree.End();
        }

        /// <summary>提供 <c>LowerBound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator LowerBound(const T& value)
        {
            return tree.LowerBound(value);
        }

        /// <summary>提供 <c>LowerBound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator LowerBound(const T& value) const
        {
            return tree.LowerBound(value);
        }

        /// <summary>提供 <c>UpperBound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator UpperBound(const T& value)
        {
            return tree.UpperBound(value);
        }

        /// <summary>提供 <c>UpperBound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator UpperBound(const T& value) const
        {
            return tree.UpperBound(value);
        }

        /// <summary>校验红黑树性质（测试用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool VerifyIntegrity() const
        {
            return tree.VerifyIntegrity();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const SortedSet& other) const
        {
            if (Count() != other.Count())
            {
                return false;
            }
            ConstIterator it1 = Begin();
            ConstIterator it2 = other.Begin();
            for (; it1 != End(); ++it1, ++it2)
            {
                if (!(*it1 == *it2))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const SortedSet& other) const
        {
            return !(*this == other);
        }

        /// <summary>对应 SortedSet.Add：返回是否真的插入了。</summary>
        /// <param name="value">待插入元素。</param>
        /// <returns>插入成功时为 true。</returns>
        bool Add(const T& value)
        {
            return Insert(value).Second;
        }

        /// <summary>对应 SortedSet.Remove。</summary>
        /// <param name="value">待移除元素。</param>
        /// <returns>移除成功时为 true。</returns>
        bool Remove(const T& value)
        {
            return Erase(value) != 0;
        }

        // --------------------------------------------------------------------
        //  集合运算（对应 .NET HashSet<T> / SortedSet<T> 的 10 个方法）
        //    都按"先收集再改动"的方式实现：遍历期间改表会让迭代器失效，
        //    所以先把待删元素抄进临时列表，再统一删。
        // --------------------------------------------------------------------
        /// <summary>对应 UnionWith：并入 other 的全部元素。</summary>
        /// <param name="other">另一个集合。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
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
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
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
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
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
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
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

    };

    template <typename T, typename Compare, typename Allocator>
    /// <summary>执行 <c>Swap</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="lhs">其类型与用途由方法签名决定。</param>
    /// <param name="rhs">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    inline void Swap(SortedSet<T, Compare, Allocator>& lhs, SortedSet<T, Compare, Allocator>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Collections
