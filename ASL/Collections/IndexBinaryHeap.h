#pragma once

/// <summary>
/// ASL/Collections/IndexBinaryHeap.h —— 支持按外部整数 id 更新的索引二叉堆。
/// </summary>
/// <remarks>
/// 为什么叫 IndexBinaryHeap 而不是 BinaryHeap：本仓库的 PriorityQueue.h 已经是标准的
/// 二叉堆（Push/Pop/Top，默认最大堆），DoubleEndedPriorityQueue.h 也是基于二叉堆，
/// 再提供一个普通 BinaryHeap&lt;T&gt; 会与之语义重复。本类型补的是它们都没有的能力——
/// 用外部 id 作为稳定句柄，在 O(log n) 时间内 Update / Remove 任意元素。
/// 维护两个数组：heap 存 (id, priority) 节点并按优先级保持堆序，positions 以 id 为下标
/// 记录该节点在 heap 中的位置（不存在则为 InvalidPosition）。因此 id 最好是较小且稠密的
/// 非负整数，稀疏大 id 会让 positions 占用与最大 id 成正比的内存。
/// 比较器 TCompare(a, b) 为 true 表示 a 的优先级高于 b；默认 std::greater&lt;T&gt; 即“数值越大
/// 优先级越高”，与 PriorityQueue 默认 Greater 的朝向一致，Top() 返回最高优先级元素。
/// 重复/不存在 id 语义：Insert 遇到已存在 id、Update / Remove 遇到不存在 id 均返回 false
/// 且不改动堆；Top 在空堆上抛 ASL::Runtime::InvalidOperationException。
/// </remarks>

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <functional>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    /// <summary>
    /// 索引二叉堆：以整数 id 为句柄，支持 O(log n) 插入、改优先级与删除。
    /// </summary>
    /// <typeparam name="T">优先级类型。</typeparam>
    /// <typeparam name="TId">外部句柄类型，须可比较且适合作为数组下标。</typeparam>
    /// <typeparam name="TCompare">优先级比较器，true 表示左侧优先级更高。</typeparam>
    template <typename T, typename TId = ASL::SizeType, typename TCompare = std::greater<T>>
    class IndexBinaryHeap
    {
    private:
        /// <summary>堆节点：id 是外部句柄，priority 是参与比较的优先级。</summary>
        struct Node
        {
            /// <summary>节点的外部句柄。</summary>
            TId Id;
            /// <summary>节点的优先级值。</summary>
            T Priority;
        };

        /// <summary>positions 中表示“该 id 当前不在堆里”的哨兵值。</summary>
        static constexpr SizeType InvalidPosition = static_cast<SizeType>(-1);

        /// <summary>按堆序排列的节点数组，下标 0 为堆顶。</summary>
        std::vector<Node> heap;

        /// <summary>id 到 heap 下标的映射；容量随出现过的最大 id 增长。</summary>
        std::vector<SizeType> positions;

        /// <summary>决定堆朝向的比较器。</summary>
        ASL_NO_UNIQUE_ADDRESS TCompare comparator;

        /// <summary>判断 heap 中 left 位置的优先级是否高于 right 位置。</summary>
        /// <param name="left">左侧节点下标。</param>
        /// <param name="right">右侧节点下标。</param>
        /// <returns>左侧优先级更高返回 true。</returns>
        [[nodiscard]] bool Higher(SizeType left, SizeType right) const
        {
            return comparator(heap[left].Priority, heap[right].Priority);
        }

        /// <summary>交换两个堆节点，并同步更新它们在 positions 中的位置记录。</summary>
        /// <param name="left">第一个节点下标。</param>
        /// <param name="right">第二个节点下标。</param>
        void SwapNodes(SizeType left, SizeType right)
        {
            Node temp = heap[left];
            heap[left] = heap[right];
            heap[right] = temp;
            positions[static_cast<SizeType>(heap[left].Id)] = left;
            positions[static_cast<SizeType>(heap[right].Id)] = right;
        }

        /// <summary>上浮：把 position 处的节点按优先级向堆顶调整。</summary>
        /// <param name="position">待调整节点的下标。</param>
        void SiftUp(SizeType position)
        {
            while (position > 0u)
            {
                const SizeType parent = (position - 1u) >> 1u;
                if (!Higher(position, parent))
                {
                    break;
                }
                SwapNodes(position, parent);
                position = parent;
            }
        }

        /// <summary>下沉：把 position 处的节点与更高优先级的子节点交换，直到满足堆序。</summary>
        /// <param name="position">待调整节点的下标。</param>
        void SiftDown(SizeType position)
        {
            const SizeType count = heap.size();
            while (true)
            {
                const SizeType left = (position << 1u) + 1u;
                const SizeType right = left + 1u;
                SizeType best = position;

                if (left < count && Higher(left, best))
                {
                    best = left;
                }
                if (right < count && Higher(right, best))
                {
                    best = right;
                }
                if (best == position)
                {
                    break;
                }
                SwapNodes(position, best);
                position = best;
            }
        }

        /// <summary>按指定 id 删除节点；调用前须确认 id 存在。</summary>
        /// <param name="id">待删除节点的外部句柄。</param>
        /// <returns>删除成功返回 true。</returns>
        bool RemoveExisting(const TId& id)
        {
            const SizeType position = positions[static_cast<SizeType>(id)];
            positions[static_cast<SizeType>(id)] = InvalidPosition;

            const SizeType last = heap.size() - 1u;
            if (position != last)
            {
                heap[position] = heap[last];
                positions[static_cast<SizeType>(heap[position].Id)] = position;
            }
            heap.pop_back();

            if (position < heap.size())
            {
                if (position > 0u && Higher(position, (position - 1u) >> 1u))
                {
                    SiftUp(position);
                }
                else
                {
                    SiftDown(position);
                }
            }
            return true;
        }

    public:
        /// <summary>优先级类型别名。</summary>
        using ValueType = T;

        /// <summary>外部句柄类型别名。</summary>
        using IdType = TId;

        /// <summary>比较器类型别名。</summary>
        using CompareType = TCompare;

        /// <summary>容量与下标类型别名。</summary>
        using SizeType = ASL::SizeType;

        /// <summary>构造空堆，使用默认比较器。</summary>
        IndexBinaryHeap() = default;

        /// <summary>构造空堆，使用指定比较器。</summary>
        /// <param name="compare">比较器实例。</param>
        explicit IndexBinaryHeap(const TCompare& compare)
            : comparator(compare)
        {}

        /// <summary>
        /// 插入 (id, priority)；id 已存在时返回 false 且不改动堆。
        /// id 大于当前映射容量时会自动扩展 positions，新增槽位初始化为 InvalidPosition。
        /// </summary>
        /// <param name="id">外部句柄。</param>
        /// <param name="priority">优先级值。</param>
        /// <returns>插入成功返回 true，重复 id 返回 false。</returns>
        bool Insert(const TId& id, const T& priority)
        {
            if (Contains(id))
            {
                return false;
            }
            const SizeType slot = static_cast<SizeType>(id);
            if (slot >= positions.size())
            {
                positions.resize(slot + 1u, InvalidPosition);
            }
            heap.push_back(Node{id, priority});
            positions[static_cast<SizeType>(id)] = heap.size() - 1u;
            SiftUp(heap.size() - 1u);
            return true;
        }

        /// <summary>
        /// 修改已有 id 的优先级并重新调整堆序；id 不存在时返回 false 且不改动堆。
        /// 先写入新值，再按“是否高于父节点”决定上浮或下沉，整体 O(log n)。
        /// </summary>
        /// <param name="id">外部句柄。</param>
        /// <param name="newPriority">新的优先级值。</param>
        /// <returns>更新成功返回 true，id 不存在返回 false。</returns>
        bool Update(const TId& id, const T& newPriority)
        {
            if (!Contains(id))
            {
                return false;
            }
            const SizeType position = positions[static_cast<SizeType>(id)];
            heap[position].Priority = newPriority;
            if (position > 0u && Higher(position, (position - 1u) >> 1u))
            {
                SiftUp(position);
            }
            else
            {
                SiftDown(position);
            }
            return true;
        }

        /// <summary>按 id 删除节点；id 不存在时返回 false 且不改动堆。</summary>
        /// <param name="id">外部句柄。</param>
        /// <returns>删除成功返回 true，id 不存在返回 false。</returns>
        bool Remove(const TId& id)
        {
            if (!Contains(id))
            {
                return false;
            }
            return RemoveExisting(id);
        }

        /// <summary>读取堆顶的 (id, priority)；空堆调用会抛 ASL::Runtime::InvalidOperationException。</summary>
        /// <returns>最高优先级节点的句柄与优先级。</returns>
        [[nodiscard]] std::pair<TId, T> Top() const
        {
            if (heap.empty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("IndexBinaryHeap is empty");
            }
            return std::pair<TId, T>(heap.front().Id, heap.front().Priority);
        }

        /// <summary>弹出堆顶元素；空堆返回 false 且不改动堆。</summary>
        /// <returns>成功移除返回 true，空堆返回 false。</returns>
        bool Pop()
        {
            if (heap.empty())
            {
                return false;
            }
            return RemoveExisting(heap.front().Id);
        }

        /// <summary>判断 id 当前是否在堆中。</summary>
        /// <param name="id">外部句柄。</param>
        /// <returns>存在返回 true，否则返回 false。</returns>
        [[nodiscard]] bool Contains(const TId& id) const
        {
            const SizeType slot = static_cast<SizeType>(id);
            return slot < positions.size() && positions[slot] != InvalidPosition;
        }

        /// <summary>返回当前堆中元素个数。</summary>
        /// <returns>节点数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return heap.size();
        }

        /// <summary>清空堆与 id 映射；比较器保持不变，对象可继续使用。</summary>
        /// <remarks>positions 一并清空，下一次 Insert 会按需重新扩展到所需 id 槽位。</remarks>
        void Clear() noexcept
        {
            heap.clear();
            positions.clear();
        }
    };
}  // namespace ASL::Collections
