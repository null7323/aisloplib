#pragma once

// ============================================================================
//  ASL/Collections/Frozen/FrozenSet.h
//  冻结集合（对应 System.Collections.Frozen.FrozenSet<T>）
//
//  与 FrozenDictionary 共用同一套索引：哈希低位决定桶、桶内按完整哈希升序，
//  因此 Contains 的常数开销比 HashSet 更小，代价是创建后不可修改。
//
//  用法
//  --------------------------------------------------------------------------
//      auto allowed = ToFrozenSet<String>({ String("png"), String("jpg") });
//      if (allowed.Contains(extension)) { ... }
//
//  集合运算
//  --------------------------------------------------------------------------
//  * IsSubsetOf / IsProperSubsetOf / IsSupersetOf / IsProperSupersetOf
//  * Overlaps / SetEquals
//  都是 O(n) 的（遍历较小一侧，逐个 Contains）。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Hash.h"
#include "../../Runtime/Exceptions.h"
#include "../List.h"
#include "FrozenDictionary.h"

#include <algorithm>
#include <initializer_list>
#include <utility>

namespace ASL::Collections::Frozen
{
    template <typename TElement,
              typename HashFunction = ASL::Hash<TElement>,
              typename ElementEqual = ASL::EqualTo<TElement>>
    /// <summary>类型 <c>FrozenSet</c>：职责与用法见下列公开成员。</summary>
    class FrozenSet
    {
    public:
        /// <summary>别名 <c>ElementType</c>：等价于声明中的目标类型。</summary>
        using ElementType = TElement;
        /// <summary>别名 <c>ElementList</c>：等价于声明中的目标类型。</summary>
        using ElementList = Collections::List<TElement>;

        /// <summary>提供 <c>FrozenSet</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FrozenSet() = default;

        /// <summary>构造 <c>FrozenSet</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const FrozenSet&amp;</c>。</param>
        FrozenSet(const FrozenSet&) = default;
        /// <summary>构造 <c>FrozenSet</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>FrozenSet&amp;&amp;</c>。</param>
        FrozenSet(FrozenSet&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        FrozenSet& operator=(const FrozenSet&) = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        FrozenSet& operator=(FrozenSet&&) noexcept = default;

        // ---- 工厂 ----------------------------------------------------------
        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static FrozenSet Create(std::initializer_list<TElement> source)
        {
            FrozenSet result;
            result.Build(source.begin(), static_cast<SizeType>(source.size()));
            return result;
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static FrozenSet Create(const Collections::List<TElement>& source)
        {
            FrozenSet result;
            result.Build(source.Data(), source.Count());
            return result;
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static FrozenSet Create(const TElement* source, SizeType count)
        {
            FrozenSet result;
            result.Build(source, count);
            return result;
        }

        // ---- 查询 ----------------------------------------------------------
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return elements.Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return elements.Count() == 0;
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const TElement& value) const
        {
            return FindSlot(value) != Implementation::FrozenHashIndex::NotFound;
        }

        /// <summary>对应 FrozenSet&lt;T&gt;.TryGetValue(T value, out T actualValue)</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="actualValue">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool TryGetValue(const TElement& value, TElement& actualValue) const
        {
            const SizeType slot = FindSlot(value);
            if (slot == Implementation::FrozenHashIndex::NotFound)
            {
                return false;
            }
            actualValue = elements[slot];
            return true;
        }

        // ---- 集合运算 ------------------------------------------------------
        /// <summary>判断 <c>IsSubsetOf</c> 描述的条件是否成立。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSubsetOf(const FrozenSet& other) const
        {
            if (elements.Count() > other.Count())
            {
                return false;
            }
            const SizeType elementsCount = elements.Count();
            for (SizeType i = 0; i < elementsCount; ++i)
            {
                if (!other.Contains(elements[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>判断 <c>IsProperSubsetOf</c> 描述的条件是否成立。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsProperSubsetOf(const FrozenSet& other) const
        {
            return elements.Count() < other.Count() && IsSubsetOf(other);
        }

        /// <summary>判断 <c>IsSupersetOf</c> 描述的条件是否成立。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSupersetOf(const FrozenSet& other) const
        {
            return other.IsSubsetOf(*this);
        }

        /// <summary>判断 <c>IsProperSupersetOf</c> 描述的条件是否成立。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsProperSupersetOf(const FrozenSet& other) const
        {
            return other.IsProperSubsetOf(*this);
        }

        /// <summary>提供 <c>Overlaps</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Overlaps(const FrozenSet& other) const
        {
            const FrozenSet* smaller = this;
            const FrozenSet* larger = &other;
            if (smaller->Count() > larger->Count())
            {
                std::swap(smaller, larger);
            }
            for (SizeType i = 0; i < smaller->elements.Count(); ++i)
            {
                if (larger->Contains(smaller->elements[i]))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>设置 <c>SetEquals</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool SetEquals(const FrozenSet& other) const
        {
            return elements.Count() == other.Count() && IsSubsetOf(other);
        }

        /// <summary>对应 FrozenSet&lt;T&gt;.SetEquals(IEnumerable&lt;T&gt;)</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool SetEquals(const Collections::List<TElement>& other) const
        {
            if (other.Count() != elements.Count())
            {
                return false;
            }
            const SizeType otherCount = other.Count();
            for (SizeType i = 0; i < otherCount; ++i)
            {
                if (!Contains(other[i]))
                {
                    return false;
                }
            }
            return true;
        }

        // ---- 视图 ----------------------------------------------------------
        /// <summary>提供 <c>Items</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const ElementList& Items() const noexcept
        {
            return elements;
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] typename ElementList::ConstIterator Begin() const noexcept
        {
            return elements.Begin();
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] typename ElementList::ConstIterator End() const noexcept
        {
            return elements.End();
        }

    private:
        /// <summary>提供 <c>FindSlot</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType FindSlot(const TElement& value) const
        {
            if (elements.Count() == 0)
            {
                return Implementation::FrozenHashIndex::NotFound;
            }
            const UInt64 hashCode = static_cast<UInt64>(HashFunction{}(value));
            SizeType slot = index.Find(hashCode);
            while (slot != Implementation::FrozenHashIndex::NotFound)
            {
                if (ElementEqual{}(elements[slot], value))
                {
                    return slot;
                }
                // 哈希碰撞：同一哈希的槽位连续
                ++slot;
                if (slot >= elements.Count() || index.Hashes()[slot] != hashCode)
                {
                    return Implementation::FrozenHashIndex::NotFound;
                }
            }
            return Implementation::FrozenHashIndex::NotFound;
        }

        /// <summary>构造并返回 <c>Build</c> 描述的新实例或结果。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Build(const TElement* source, SizeType count)
        {
            Collections::List<Pair<UInt64, SizeType>> keyed;
            keyed.Reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                keyed.PushBack(Pair<UInt64, SizeType>(static_cast<UInt64>(HashFunction{}(source[i])), i));
            }

            const SizeType bucketMask = Implementation::FrozenHashIndex::ComputeBucketMask(count);
            Pair<UInt64, SizeType>* data = keyed.Data();
            std::sort(data, data + keyed.Count(),
                      [bucketMask](const Pair<UInt64, SizeType>& left, const Pair<UInt64, SizeType>& right)
            {
                const SizeType leftBucket = static_cast<SizeType>(left.First & bucketMask);
                const SizeType rightBucket = static_cast<SizeType>(right.First & bucketMask);
                if (leftBucket != rightBucket)
                {
                    return leftBucket < rightBucket;
                }
                return left.First < right.First;
            });

            elements.Clear();
            elements.Reserve(count);
            Collections::List<UInt64> hashes;
            hashes.Reserve(count);
            for (SizeType i = 0; i < keyed.Count(); ++i)
            {
                const TElement& candidate = source[keyed[i].Second];
                bool duplicate = false;
                if (!hashes.IsEmpty() && hashes[hashes.Count() - 1] == keyed[i].First &&
                    ElementEqual{}(elements[elements.Count() - 1], candidate))
                {
                    duplicate = true;
                }
                if (duplicate)
                {
                    // 与 .NET 的 ToFrozenSet 一致：重复元素直接去重（不报错）
                    continue;
                }
                elements.PushBack(candidate);
                hashes.PushBack(keyed[i].First);
            }
            index.Build(std::move(hashes), bucketMask);
        }

        /// <summary>保存 <c>elements</c> 的状态；类型与取值范围见声明。</summary>
        ElementList elements;
        /// <summary>保存 <c>index</c> 的状态；类型与取值范围见声明。</summary>
        Implementation::FrozenHashIndex index;
    };

    // ------------------------------------------------------------------------
    // 工厂函数（对应 Enumerable.ToFrozenSet）
    // ------------------------------------------------------------------------
    template <typename TElement,
              typename HashFunction = ASL::Hash<TElement>,
              typename ElementEqual = ASL::EqualTo<TElement>>
    [[nodiscard]] FrozenSet<TElement, HashFunction, ElementEqual>
    /// <summary>执行 <c>ToFrozenSet</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="source">源对象或源数据。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    ToFrozenSet(const Collections::List<TElement>& source)
    {
        return FrozenSet<TElement, HashFunction, ElementEqual>::Create(source);
    }

    template <typename TElement,
              typename HashFunction = ASL::Hash<TElement>,
              typename ElementEqual = ASL::EqualTo<TElement>>
    [[nodiscard]] FrozenSet<TElement, HashFunction, ElementEqual>
    /// <summary>执行 <c>ToFrozenSet</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="source">源对象或源数据。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    ToFrozenSet(std::initializer_list<TElement> source)
    {
        return FrozenSet<TElement, HashFunction, ElementEqual>::Create(source);
    }

}  // namespace ASL::Collections::Frozen
