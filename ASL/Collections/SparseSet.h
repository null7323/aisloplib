#pragma once

// ============================================================================
//  ASL/Collections/SparseSet.h
//  SparseSet —— 紧凑整数域上的 O(1) 集合（稀疏集 / packed array）
//
//  结构
//  --------------------------------------------------------------------------
//    dense  : List<T>        —— 只存当前存在的元素，紧密排列，可整段 SIMD 遍历
//    sparse : List<SizeType> —— 值 → dense 下标（不存在时为 InvalidIndex）
//
//  插入 = dense.PushBack + sparse[value] = 下标；
//  删除 = 把 dense 末尾元素搬到被删位置（swap-and-pop），同步改它的 sparse；
//  查找 = 一次数组下标；
//  遍历 = 直接扫 dense，没有空洞、没有哈希探测、没有树旋转。
//
//  与现有容器的分工
//  --------------------------------------------------------------------------
//    HashSet        通用键、任意稀疏度，但需要哈希与探测；
//    SkipList       有序、支持前驱/后继/范围，O(log n)；
//    RoaringBitmap  位图压缩、超大规模整数集合，按块存储；
//    SparseSet      值域紧凑（0..N）时的最快选择：全部操作 O(1)，
//                   且 dense 天然适合批量遍历（ECS 组件、图顶点编号、
//                   编译器临时编号、活跃 ID 池）。
//
//  约定
//  --------------------------------------------------------------------------
//  * T 必须是整数或枚举；负数先转 SizeType 会变成巨大值，因此 Insert 对
//    负值返回 false，不做隐式环绕；
//  * sparse 按最大出现过的 value 自动扩展，空间 O(maxValue)。值域稀疏到
//    1e9 这种量级请改用 HashSet / RoaringBitmap；
//  * 删除不保持插入顺序（swap-and-pop），需要稳定顺序请使用 OrderedDictionary；
//  * 遍历期间不得修改集合。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "List.h"

#include <type_traits>
#include <utility>

namespace ASL::Collections
{
    /// <summary>紧凑整数域上的 O(1) 集合。</summary>
    /// <typeparam name="T">元素类型（整数或枚举）。</typeparam>
    template <typename T>
    class SparseSet final
    {
        static_assert(std::is_integral_v<T> || std::is_enum_v<T>,
                      "SparseSet requires an integral or enum key type");
        static_assert(sizeof(T) <= sizeof(SizeType),
                      "SparseSet key must fit into SizeType");

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;

        /// <summary>构造 <c>SparseSet</c>：按参数初始化实例。</summary>
        SparseSet() = default;

        /// <summary>预分配值域与元素容量。</summary>
        /// <param name="capacity">预期最大键值 + 1。</param>
        explicit SparseSet(SizeType capacity)
        {
            Reserve(capacity);
        }

        /// <summary>预分配值域（不影响已有元素）。</summary>
        void Reserve(SizeType capacity)
        {
            sparse.Reserve(capacity);
            dense.Reserve(capacity);
            while (sparse.Count() < capacity)
            {
                sparse.PushBack(InvalidIndex);
            }
        }

        /// <summary>值域宽度（sparse 数组长度）。</summary>
        [[nodiscard]] SizeType Capacity() const noexcept { return sparse.Count(); }

        /// <summary>元素个数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return dense.Count(); }

        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return dense.Count() == 0; }

        /// <summary>是否存在。</summary>
        [[nodiscard]] bool Contains(T value) const noexcept
        {
            const SizeType index = ToIndex(value);
            return index != InvalidIndex && index < sparse.Count() &&
                   sparse[index] != InvalidIndex;
        }

        /// <summary>插入；已存在或键为负时返回 false。</summary>
        bool Insert(T value)
        {
            const SizeType index = ToIndex(value);
            if (index == InvalidIndex || Contains(value))
            {
                return false;
            }
            if (index >= sparse.Count())
            {
                Reserve(index + 1);
            }
            sparse[index] = dense.Count();
            dense.PushBack(value);
            return true;
        }

        /// <summary>删除；不存在或键为负时返回 false。</summary>
        bool Remove(T value)
        {
            const SizeType index = ToIndex(value);
            if (index == InvalidIndex || index >= sparse.Count())
            {
                return false;
            }
            const SizeType position = sparse[index];
            if (position == InvalidIndex)
            {
                return false;
            }

            const T last = dense[dense.Count() - 1];
            dense[position] = last;
            sparse[ToIndex(last)] = position;
            dense.PopBack();
            sparse[index] = InvalidIndex;
            return true;
        }

        /// <summary>清空（保持值域分配，便于复用）。</summary>
        void Clear() noexcept
        {
            for (const T value : dense)
            {
                const SizeType index = ToIndex(value);
                if (index != InvalidIndex && index < sparse.Count())
                {
                    sparse[index] = InvalidIndex;
                }
            }
            dense.Clear();
        }

        /// <summary>释放值域与元素存储。</summary>
        void ShrinkToFit()
        {
            Clear();
            sparse.Clear();
            dense.Clear();
        }

        /// <summary>紧密元素数组（只读，遍历顺序不保证稳定）。</summary>
        [[nodiscard]] const List<T>& Values() const noexcept { return dense; }

        /// <summary>按 dense 顺序访问每个元素。</summary>
        template <typename Visitor>
        void ForEach(Visitor visitor) const
        {
            for (const T value : dense)
            {
                visitor(value);
            }
        }

        /// <summary>两个集合的并（就地）。</summary>
        void UnionWith(const SparseSet& other)
        {
            for (const T value : other.dense)
            {
                Insert(value);
            }
        }

        /// <summary>两个集合的交（就地，只保留 other 中也存在的元素）。</summary>
        void IntersectWith(const SparseSet& other)
        {
            if (&other == this)
            {
                return;
            }
            SizeType write = 0;
            for (SizeType read = 0; read < dense.Count(); ++read)
            {
                const T value = dense[read];
                if (other.Contains(value))
                {
                    dense[write] = value;
                    sparse[ToIndex(value)] = write;
                    ++write;
                }
                else
                {
                    sparse[ToIndex(value)] = InvalidIndex;
                }
            }
            while (dense.Count() > write)
            {
                dense.PopBack();
            }
        }

    private:
        [[nodiscard]] static SizeType ToIndex(T value) noexcept
        {
            if constexpr (std::is_enum_v<T>)
            {
                using Underlying = std::underlying_type_t<T>;
                if constexpr (std::is_signed_v<Underlying>)
                {
                    if (static_cast<Underlying>(value) < static_cast<Underlying>(0))
                    {
                        return InvalidIndex;
                    }
                }
            }
            else if constexpr (std::is_signed_v<T>)
            {
                if (value < static_cast<T>(0))
                {
                    return InvalidIndex;
                }
            }
            return static_cast<SizeType>(value);
        }

        List<SizeType> sparse;
        List<T> dense;
    };
}
