#pragma once

// ============================================================================
//  ASL/Collections/PriorityQueue.h
//  PriorityQueue<T, Compare, Container> —— 二叉堆优先队列
//
//  * 默认 Compare = Greater<T>，即“最大堆”：Top() 是最大的元素
//    （.NET 的 PriorityQueue 与 std::priority_queue 语义一致）
//  * 底层是 List，堆本身无额外指针开销，父子下标用移位计算
//  * Push / Pop 为 O(log n)，Top 为 O(1)
//  * 提供 Heapify：用已有区间 O(n) 建堆（比逐个 Push 的 O(n log n) 更快）
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Memory/Allocator.h"
#include "SpecializedContainers.h"
#include "List.h"

#include <utility>

namespace ASL::Collections
{
    template <typename T, typename Compare = ASL::Greater<T>, typename Container = List<T>>
    /// <summary>类型 <c>PriorityQueue</c>：职责与用法见下列公开成员。</summary>
    class PriorityQueue
    {
    private:
        /// <summary>保存 <c>elements</c> 的状态；类型与取值范围见声明。</summary>
        Container elements;
        /// <summary>保存 <c>comparator</c> 的状态；类型与取值范围见声明。</summary>
        ASL_NO_UNIQUE_ADDRESS Compare comparator;

        /// <summary>上浮：把 position 处的元素向上调整</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SiftUp(SizeType position)
        {
            while (position > 0)
            {
                SizeType parent = (position - 1) >> 1;
                if (!comparator(elements[position], elements[parent]))
                {
                    break;
                }
                T temp = std::move(elements[position]);
                elements[position] = std::move(elements[parent]);
                elements[parent] = std::move(temp);
                position = parent;
            }
        }

        /// <summary>下沉：把 position 处的元素向下调整</summary>
        /// <param name="position">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SiftDown(SizeType position)
        {
            SizeType count = elements.Count();
            while (true)
            {
                SizeType left = (position << 1) + 1;
                SizeType right = left + 1;
                SizeType best = position;

                if (left < count && comparator(elements[left], elements[best]))
                {
                    best = left;
                }
                if (right < count && comparator(elements[right], elements[best]))
                {
                    best = right;
                }
                if (best == position)
                {
                    break;
                }

                T temp = std::move(elements[position]);
                elements[position] = std::move(elements[best]);
                elements[best] = std::move(temp);
                position = best;
            }
        }

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType     = T;
        /// <summary>别名 <c>ContainerType</c>：等价于声明中的目标类型。</summary>
        using ContainerType = Container;
        /// <summary>别名 <c>CompareType</c>：等价于声明中的目标类型。</summary>
        using CompareType   = Compare;
        /// <summary>别名 <c>SizeType</c>：等价于声明中的目标类型。</summary>
        using SizeType      = ASL::SizeType;

        /// <summary>提供 <c>PriorityQueue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PriorityQueue() = default;

        /// <summary>提供 <c>PriorityQueue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PriorityQueue(const Compare& compare)
            : comparator(compare)
        {}

        /// <summary>提供 <c>PriorityQueue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="reserveCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PriorityQueue(SizeType reserveCount)
        {
            elements.Reserve(reserveCount);
        }

        template <typename InputIterator>
        /// <summary>用区间 [first, last) 建堆（O(n)）</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PriorityQueue(InputIterator first, InputIterator last)
        {
            for (InputIterator it = first; it != last; ++it)
            {
                elements.PushBack(*it);
            }
            Heapify();
        }

        /// <summary>把当前容器内容重新调整为合法堆（O(n)，自底向上 Floyd 建堆）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Heapify()
        {
            SizeType count = elements.Count();
            if (count < 2)
            {
                return;
            }
            for (SizeType index = (count >> 1); index > 0; --index)
            {
                SiftDown(index - 1);
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Push(const T& value)
        {
            elements.PushBack(value);
            SiftUp(elements.Count() - 1);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Push(T&& value)
        {
            elements.PushBack(std::move(value));
            SiftUp(elements.Count() - 1);
        }

        template <typename... Args>
        /// <summary>提供 <c>Emplace</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Emplace(Args&&... args)
        {
            elements.EmplaceBack(std::forward<Args>(args)...);
            SiftUp(elements.Count() - 1);
        }

        /// <summary>移除 <c>Pop</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Pop()
        {
            if (elements.IsEmpty())
            {
                return;
            }
            elements[0] = std::move(elements.Back());
            elements.PopBack();
            if (!elements.IsEmpty())
            {
                SiftDown(0);
            }
        }

        /// <summary>提供 <c>Top</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const T& Top() const
        {
            return elements.Front();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return elements.IsEmpty();
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return elements.Count();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            elements.Clear();
        }

        /// <summary>提供 <c>Reserve</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reserve(SizeType count)
        {
            elements.Reserve(count);
        }

        /// <summary>底层容器（只读）：用于按堆顺序遍历（非有序）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Container& GetContainer() const noexcept
        {
            return elements;
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(PriorityQueue& other) noexcept
        {
            elements.Swap(other.elements);
            using std::swap;
            swap(comparator, other.comparator);
        }
    };

}  // namespace ASL::Collections
