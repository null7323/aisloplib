#pragma once

// ============================================================================
//  ASL/Collections/FlatSet.h
//  FlatSet<T, Compare> —— Boost.Container flat_set 风格的排序向量集合
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 元素保存在一段连续内存里并保持有序、去重：查询是二分 O(log n)，
//    遍历的缓存命中率明显好于红黑树；代价是插入/删除 O(n)。
//  * 与 SortedSet（红黑树）形成互补：读多写少用 FlatSet，写多读少用 SortedSet。
//  * 集合运算（并/交/差/对称差）走两个有序序列的线性归并，不建临时哈希。
// ============================================================================

#include "../Core/Types.h"
#include "List.h"
#include "Span.h"

#include <functional>
#include <initializer_list>

namespace ASL::Collections
{
    template <typename T, typename Compare = std::less<T>>
    /// <summary>类型 <c>FlatSet</c>：职责与用法见下列公开成员。</summary>
    class FlatSet
    {
    private:
        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        List<T> items;
        /// <summary>保存 <c>compare</c> 的状态；类型与取值范围见声明。</summary>
        Compare compare;

        /// <summary>第一个不小于 value 的下标。</summary>
        /// <param name="value">待定位的值。</param>
        /// <returns>下界下标。</returns>
        [[nodiscard]] SizeType LowerBoundCore(const T& value) const
        {
            SizeType low = 0;
            SizeType high = items.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (compare(items[middle], value))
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

        /// <summary>第一个大于 value 的下标。</summary>
        /// <param name="value">待定位的值。</param>
        /// <returns>上界下标。</returns>
        [[nodiscard]] SizeType UpperBoundCore(const T& value) const
        {
            SizeType low = 0;
            SizeType high = items.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (compare(value, items[middle]))
                {
                    high = middle;
                }
                else
                {
                    low = middle + 1;
                }
            }
            return low;
        }

        /// <summary>判断两个元素在 Compare 下等价。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>等价时返回 true。</returns>
        [[nodiscard]] bool Equivalent(const T& left, const T& right) const
        {
            return !compare(left, right) && !compare(right, left);
        }

        /// <summary>把已排好序且去重的列表安装为内部存储。</summary>
        /// <param name="sorted">排序去重后的元素。</param>
        void Adopt(List<T> sorted)
        {
            items = std::move(sorted);
        }

    public:
        /// <summary>构造空集合。</summary>
        FlatSet() = default;

        /// <summary>用比较器构造空集合。</summary>
        /// <param name="comparer">排序比较器。</param>
        explicit FlatSet(Compare comparer)
            : compare(comparer)
        {}

        /// <summary>从初始化列表构造（自动排序去重）。</summary>
        /// <param name="values">初始元素。</param>
        FlatSet(std::initializer_list<T> values)
        {
            for (const T& value : values)
            {
                Add(value);
            }
        }

        /// <summary>元素个数。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return items.Count();
        }

        /// <summary>是否为空。</summary>
        /// <returns>为空时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return items.IsEmpty();
        }

        /// <summary>当前容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return items.Capacity();
        }

        /// <summary>预留容量。</summary>
        /// <param name="capacity">期望容量。</param>
        void Reserve(SizeType capacity)
        {
            items.Reserve(capacity);
        }

        /// <summary>清空集合。</summary>
        void Clear() noexcept
        {
            items.Clear();
        }

        /// <summary>第一个不小于 value 的下标。</summary>
        /// <param name="value">待定位的值。</param>
        /// <returns>下界下标。</returns>
        [[nodiscard]] SizeType LowerBound(const T& value) const
        {
            return LowerBoundCore(value);
        }

        /// <summary>第一个大于 value 的下标。</summary>
        /// <param name="value">待定位的值。</param>
        /// <returns>上界下标。</returns>
        [[nodiscard]] SizeType UpperBound(const T& value) const
        {
            return UpperBoundCore(value);
        }

        /// <summary>是否包含 value。</summary>
        /// <param name="value">待查值。</param>
        /// <returns>存在时为 true。</returns>
        [[nodiscard]] bool Contains(const T& value) const
        {
            const SizeType index = LowerBoundCore(value);
            return index < items.Count() && Equivalent(items[index], value);
        }

        /// <summary>查找 value。</summary>
        /// <param name="value">待查值。</param>
        /// <returns>元素指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const T* Find(const T& value) const
        {
            const SizeType index = LowerBoundCore(value);
            return (index < items.Count() && Equivalent(items[index], value))
                       ? &items[index]
                       : nullptr;
        }

        /// <summary>查找 value（可写版）。</summary>
        /// <param name="value">待查值。</param>
        /// <returns>元素指针；不存在返回 nullptr。</returns>
        [[nodiscard]] T* Find(const T& value)
        {
            const SizeType index = LowerBoundCore(value);
            return (index < items.Count() && Equivalent(items[index], value))
                       ? &items[index]
                       : nullptr;
        }

        /// <summary>插入元素；已存在时不插入。</summary>
        /// <param name="value">待插入值。</param>
        /// <returns>确实插入时返回 true。</returns>
        bool Add(const T& value)
        {
            const SizeType index = LowerBoundCore(value);
            if (index < items.Count() && Equivalent(items[index], value))
            {
                return false;
            }
            items.Insert(static_cast<Int32>(index), value);
            return true;
        }

        /// <summary>Insert 是 Add 的 Boost 命名别名。</summary>
        /// <param name="value">待插入值。</param>
        /// <returns>确实插入时返回 true。</returns>
        bool Insert(const T& value)
        {
            return Add(value);
        }

        /// <summary>删除元素。</summary>
        /// <param name="value">待删除值。</param>
        /// <returns>确实删除时返回 true。</returns>
        bool Remove(const T& value)
        {
            const SizeType index = LowerBoundCore(value);
            if (index >= items.Count() || !Equivalent(items[index], value))
            {
                return false;
            }
            items.RemoveAt(static_cast<Int32>(index));
            return true;
        }

        /// <summary>只读连续视图。</summary>
        /// <returns>元素视图。</returns>
        [[nodiscard]] Span<const T> AsSpan() const noexcept
        {
            return items.AsSpan();
        }

        /// <summary>可写连续视图（注意不要破坏排序）。</summary>
        /// <returns>元素视图。</returns>
        [[nodiscard]] Span<T> AsSpan() noexcept
        {
            return items.AsSpan();
        }

        /// <summary>起始迭代器。</summary>
        /// <returns>起始指针。</returns>
        [[nodiscard]] const T* Begin() const noexcept
        {
            return items.Begin();
        }

        /// <summary>结束迭代器。</summary>
        /// <returns>尾后指针。</returns>
        [[nodiscard]] const T* End() const noexcept
        {
            return items.End();
        }

        /// <summary>按有序下标访问。</summary>
        /// <param name="index">下标。</param>
        /// <returns>元素引用。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const
        {
            return items[index];
        }

        /// <summary>并集赋值（线性归并）。</summary>
        /// <param name="other">另一个集合。</param>
        void UnionWith(const FlatSet& other)
        {
            List<T> merged;
            merged.Reserve(items.Count() + other.items.Count());
            SizeType left = 0;
            SizeType right = 0;
            while (left < items.Count() || right < other.items.Count())
            {
                if (right >= other.items.Count() ||
                    (left < items.Count() && compare(items[left], other.items[right])))
                {
                    merged.PushBack(items[left++]);
                }
                else if (left >= items.Count() ||
                         compare(other.items[right], items[left]))
                {
                    merged.PushBack(other.items[right++]);
                }
                else
                {
                    merged.PushBack(items[left++]);
                    ++right;
                }
            }
            Adopt(std::move(merged));
        }

        /// <summary>交集赋值（线性归并）。</summary>
        /// <param name="other">另一个集合。</param>
        void IntersectWith(const FlatSet& other)
        {
            List<T> merged;
            SizeType left = 0;
            SizeType right = 0;
            while (left < items.Count() && right < other.items.Count())
            {
                if (compare(items[left], other.items[right]))
                {
                    ++left;
                }
                else if (compare(other.items[right], items[left]))
                {
                    ++right;
                }
                else
                {
                    merged.PushBack(items[left]);
                    ++left;
                    ++right;
                }
            }
            Adopt(std::move(merged));
        }

        /// <summary>差集赋值（线性归并）。</summary>
        /// <param name="other">另一个集合。</param>
        void ExceptWith(const FlatSet& other)
        {
            List<T> merged;
            SizeType left = 0;
            SizeType right = 0;
            while (left < items.Count())
            {
                while (right < other.items.Count() &&
                       compare(other.items[right], items[left]))
                {
                    ++right;
                }
                if (right >= other.items.Count() ||
                    compare(items[left], other.items[right]))
                {
                    merged.PushBack(items[left]);
                }
                ++left;
            }
            Adopt(std::move(merged));
        }

        /// <summary>对称差集赋值（线性归并）。</summary>
        /// <param name="other">另一个集合。</param>
        void SymmetricExceptWith(const FlatSet& other)
        {
            List<T> merged;
            SizeType left = 0;
            SizeType right = 0;
            while (left < items.Count() || right < other.items.Count())
            {
                if (right >= other.items.Count() ||
                    (left < items.Count() && compare(items[left], other.items[right])))
                {
                    merged.PushBack(items[left++]);
                }
                else if (left >= items.Count() ||
                         compare(other.items[right], items[left]))
                {
                    merged.PushBack(other.items[right++]);
                }
                else
                {
                    ++left;
                    ++right;
                }
            }
            Adopt(std::move(merged));
        }

        /// <summary>是否为 other 的子集。</summary>
        /// <param name="other">被比较集合。</param>
        /// <returns>是子集时返回 true。</returns>
        [[nodiscard]] bool IsSubsetOf(const FlatSet& other) const
        {
            if (items.Count() > other.items.Count())
            {
                return false;
            }
            SizeType right = 0;
            const SizeType itemsCount = items.Count();
            for (SizeType left = 0; left < itemsCount; ++left)
            {
                while (right < other.items.Count() &&
                       compare(other.items[right], items[left]))
                {
                    ++right;
                }
                if (right >= other.items.Count() ||
                    compare(items[left], other.items[right]))
                {
                    return false;
                }
                ++right;
            }
            return true;
        }

        /// <summary>是否为 other 的超集。</summary>
        /// <param name="other">被比较集合。</param>
        /// <returns>是超集时返回 true。</returns>
        [[nodiscard]] bool IsSupersetOf(const FlatSet& other) const
        {
            return other.IsSubsetOf(*this);
        }

        /// <summary>是否与 other 至少有一个公共元素。</summary>
        /// <param name="other">被比较集合。</param>
        /// <returns>有交集时返回 true。</returns>
        [[nodiscard]] bool Overlaps(const FlatSet& other) const
        {
            SizeType left = 0;
            SizeType right = 0;
            while (left < items.Count() && right < other.items.Count())
            {
                if (compare(items[left], other.items[right])) { ++left; }
                else if (compare(other.items[right], items[left])) { ++right; }
                else { return true; }
            }
            return false;
        }

        /// <summary>元素序列相等比较。</summary>
        /// <param name="other">被比较集合。</param>
        /// <returns>相等时返回 true。</returns>
        [[nodiscard]] bool operator==(const FlatSet& other) const
        {
            if (items.Count() != other.items.Count())
            {
                return false;
            }
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                if (!Equivalent(items[i], other.items[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>元素序列不等比较。</summary>
        /// <param name="other">被比较集合。</param>
        /// <returns>不等时返回 true。</returns>
        [[nodiscard]] bool operator!=(const FlatSet& other) const
        {
            return !(*this == other);
        }
    };
}  // namespace ASL::Collections
