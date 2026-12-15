#pragma once

/// <summary>
/// ASL/Collections/DoubleEndedPriorityQueue.h
/// DoubleEndedPriorityQueue&lt;T, TCompare&gt; —— 双端优先队列（min-max heap）。
/// </summary>
/// <remarks>
/// 使用单个 min-max heap：比较器意义下较优元素位于偶数层，较差元素位于奇数层。
/// Insert（Push）、PopMin 和 PopMax 均为 O(log n)，TryMin/TryMax 为 O(1)。
/// TCompare 只定义堆的优先级顺序；std::less&lt;T&gt; 将较小端映射为 Min，
/// std::greater&lt;T&gt; 将较大端映射为 Max，其它比较器保持原有“比较器最优端映射为 Max”的约定。
/// 空容器行为：TryMin/TryMax 返回 false 并把 out 置为 T{}；PopMin/PopMax 返回 T{}。
/// 调用 PopMin/PopMax 之前应先用 IsEmpty() 做前置检查。
/// 本头文件为自包含单元，不依赖 __gnu_pbds 等第三方实现。
/// </remarks>

#include "../Core/Types.h"

#include <functional>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    namespace Detail
    {
        /// <summary>识别比较器朝向：Value 为 true 表示较小者优先。</summary>
        template <typename TCompare>
        struct IsMinFirstCompare
        {
            /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
            static constexpr bool Value = false;
        };

        /// <summary>std::less 特化：较小者优先，堆顶为最小值。</summary>
        template <typename T>
        struct IsMinFirstCompare<std::less<T>>
        {
            /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
            static constexpr bool Value = true;
        };

        /// <summary>std::greater 特化：较大者优先，堆顶为最大值。</summary>
        template <typename T>
        struct IsMinFirstCompare<std::greater<T>>
        {
            /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
            static constexpr bool Value = false;
        };
    }  // namespace Detail

    /// <summary>双端优先队列：支持 O(log n) 插入、弹出两端及 O(1) 查看两端。</summary>
    /// <typeparam name="T">队列元素类型。</typeparam>
    /// <typeparam name="TCompare">定义队列优先级顺序的严格弱序比较器。</typeparam>
    template <typename T, typename TCompare = std::less<T>>
    class DoubleEndedPriorityQueue final
    {
    public:
        /// <summary>元素类型别名。</summary>
        using ValueType = T;
        /// <summary>比较器类型别名。</summary>
        using CompareType = TCompare;
        /// <summary>容量与下标类型别名。</summary>
        using SizeType = ASL::SizeType;

    private:
        /// <summary>按比较器优先级维护的 min-max heap 数组。</summary>
        std::vector<T> heap;

        /// <summary>定义 min-max heap 优先级顺序的比较器。</summary>
        ASL_NO_UNIQUE_ADDRESS TCompare comparator;

        /// <summary>判断比较器意义下 left 是否优先于 right。</summary>
        /// <param name="left">第一个元素。</param>
        /// <param name="right">第二个元素。</param>
        /// <returns>left 优先于 right 时返回 true。</returns>
        [[nodiscard]] bool IsBetter(const T& left, const T& right) const
        {
            return comparator(left, right);
        }

        /// <summary>判断下标所在层是否为优先端层。</summary>
        /// <param name="position">堆内下标。</param>
        /// <returns>根所在的偶数层返回 true。</returns>
        [[nodiscard]] static bool IsMinLevel(SizeType position) noexcept
        {
            SizeType level = 0;
            while (position > 0)
            {
                position = (position - 1) >> 1;
                ++level;
            }
            return (level & 1) == 0;
        }

        /// <summary>以移动操作交换两个堆元素，避免复制大型元素。</summary>
        /// <param name="left">第一个下标。</param>
        /// <param name="right">第二个下标。</param>
        void SwapAt(SizeType left, SizeType right)
        {
            T temp = std::move(heap[left]);
            heap[left] = std::move(heap[right]);
            heap[right] = std::move(temp);
        }

        /// <summary>在优先端层沿祖父链上浮。</summary>
        /// <param name="position">待调整元素的下标。</param>
        void BubbleUpMin(SizeType position)
        {
            while (position >= 3)
            {
                const SizeType grandparent = (position - 3) >> 2;
                if (!IsBetter(heap[position], heap[grandparent]))
                {
                    break;
                }
                SwapAt(position, grandparent);
                position = grandparent;
            }
        }

        /// <summary>在较差端层沿祖父链上浮。</summary>
        /// <param name="position">待调整元素的下标。</param>
        void BubbleUpMax(SizeType position)
        {
            while (position >= 3)
            {
                const SizeType grandparent = (position - 3) >> 2;
                if (!IsBetter(heap[grandparent], heap[position]))
                {
                    break;
                }
                SwapAt(position, grandparent);
                position = grandparent;
            }
        }

        /// <summary>根据新元素所在层及其父节点调整堆序。</summary>
        /// <param name="position">新元素的下标。</param>
        void BubbleUp(SizeType position)
        {
            if (position == 0)
            {
                return;
            }

            const SizeType parent = (position - 1) >> 1;
            if (IsMinLevel(position))
            {
                if (IsBetter(heap[parent], heap[position]))
                {
                    SwapAt(parent, position);
                    BubbleUpMax(parent);
                }
                else
                {
                    BubbleUpMin(position);
                }
            }
            else if (IsBetter(heap[position], heap[parent]))
            {
                SwapAt(parent, position);
                BubbleUpMin(parent);
            }
            else
            {
                BubbleUpMax(position);
            }
        }

        /// <summary>在优先端方向向下调整，检查至多六个子孙候选。</summary>
        /// <param name="position">待调整元素的下标。</param>
        void TrickleDownMin(SizeType position)
        {
            const SizeType count = heap.size();
            while (true)
            {
                const SizeType firstChild = (position << 1) + 1;
                if (firstChild >= count)
                {
                    return;
                }

                SizeType best = firstChild;
                const SizeType secondChild = firstChild + 1;
                if (secondChild < count && IsBetter(heap[secondChild], heap[best]))
                {
                    best = secondChild;
                }

                const SizeType firstGrandchild = (firstChild << 1) + 1;
                for (SizeType candidate = firstGrandchild;
                     candidate < count && candidate - firstGrandchild < 4;
                     ++candidate)
                {
                    if (IsBetter(heap[candidate], heap[best]))
                    {
                        best = candidate;
                    }
                }

                if (best < firstGrandchild)
                {
                    if (IsBetter(heap[best], heap[position]))
                    {
                        SwapAt(best, position);
                    }
                    return;
                }
                if (!IsBetter(heap[best], heap[position]))
                {
                    return;
                }

                SwapAt(best, position);
                const SizeType parent = (best - 1) >> 1;
                if (IsBetter(heap[parent], heap[best]))
                {
                    SwapAt(parent, best);
                }
                position = best;
            }
        }

        /// <summary>在较差端方向向下调整，检查至多六个子孙候选。</summary>
        /// <param name="position">待调整元素的下标。</param>
        void TrickleDownMax(SizeType position)
        {
            const SizeType count = heap.size();
            while (true)
            {
                const SizeType firstChild = (position << 1) + 1;
                if (firstChild >= count)
                {
                    return;
                }

                SizeType worst = firstChild;
                const SizeType secondChild = firstChild + 1;
                if (secondChild < count && IsBetter(heap[worst], heap[secondChild]))
                {
                    worst = secondChild;
                }

                const SizeType firstGrandchild = (firstChild << 1) + 1;
                for (SizeType candidate = firstGrandchild;
                     candidate < count && candidate - firstGrandchild < 4;
                     ++candidate)
                {
                    if (IsBetter(heap[worst], heap[candidate]))
                    {
                        worst = candidate;
                    }
                }

                if (worst < firstGrandchild)
                {
                    if (IsBetter(heap[position], heap[worst]))
                    {
                        SwapAt(worst, position);
                    }
                    return;
                }
                if (!IsBetter(heap[position], heap[worst]))
                {
                    return;
                }

                SwapAt(worst, position);
                const SizeType parent = (worst - 1) >> 1;
                if (IsBetter(heap[worst], heap[parent]))
                {
                    SwapAt(parent, worst);
                }
                position = worst;
            }
        }

        /// <summary>返回比较器意义下最差元素所在的根子节点下标。</summary>
        /// <returns>最差端的下标；空堆时调用方不得调用。</returns>
        [[nodiscard]] SizeType FindWorstIndex() const noexcept
        {
            if (heap.size() < 2)
            {
                return 0;
            }
            if (heap.size() == 2 || !IsBetter(heap[1], heap[2]))
            {
                return 1;
            }
            return 2;
        }

        /// <summary>以比较器最优端为根读取元素。</summary>
        /// <param name="out">接收结果的引用。</param>
        /// <returns>非空返回 true，空容器返回 false 并置 out 为 T{}。</returns>
        [[nodiscard]] bool TryBest(T& out) const noexcept
        {
            if (heap.empty())
            {
                out = T{};
                return false;
            }
            out = heap.front();
            return true;
        }

        /// <summary>读取比较器意义下最差端。</summary>
        /// <param name="out">接收结果的引用。</param>
        /// <returns>非空返回 true，空容器返回 false 并置 out 为 T{}。</returns>
        [[nodiscard]] bool TryWorst(T& out) const noexcept
        {
            if (heap.empty())
            {
                out = T{};
                return false;
            }
            out = heap[FindWorstIndex()];
            return true;
        }

        /// <summary>删除指定端点并保持 min-max heap 性质。</summary>
        /// <param name="index">端点元素下标。</param>
        /// <returns>被移除的元素。</returns>
        T PopAt(SizeType index)
        {
            T result = std::move(heap[index]);
            if (index + 1 == heap.size())
            {
                heap.pop_back();
                return result;
            }

            heap[index] = std::move(heap.back());
            heap.pop_back();
            if (index == 0)
            {
                TrickleDownMin(0);
            }
            else
            {
                const SizeType parent = (index - 1) >> 1;
                if (IsBetter(heap[index], heap[parent]))
                {
                    SwapAt(index, parent);
                    BubbleUpMin(parent);
                }
                TrickleDownMax(index);
            }
            return result;
        }

    public:
        /// <summary>默认构造空队列。</summary>
        DoubleEndedPriorityQueue() = default;

        /// <summary>用指定比较器构造空队列。</summary>
        /// <param name="compare">比较器实例。</param>
        explicit DoubleEndedPriorityQueue(const TCompare& compare)
            : comparator(compare)
        {}

        /// <summary>把 value 入队，时间复杂度为 O(log n)。</summary>
        /// <param name="value">待入队的值。</param>
        void Push(const T& value)
        {
            heap.push_back(value);
            BubbleUp(heap.size() - 1);
        }

        /// <summary>移动 value 入队，时间复杂度为 O(log n)。</summary>
        /// <param name="value">待入队的值。</param>
        void Push(T&& value)
        {
            heap.push_back(std::move(value));
            BubbleUp(heap.size() - 1);
        }

        /// <summary>尝试读取最小值：非空写入 out 并返回 true；空容器置 out 为 T{} 并返回 false。</summary>
        /// <param name="out">接收最小值的引用。</param>
        /// <returns>队列非空返回 true，否则返回 false。</returns>
        [[nodiscard]] bool TryMin(T& out) const noexcept
        {
            if constexpr (Detail::IsMinFirstCompare<TCompare>::Value)
            {
                return TryBest(out);
            }
            else
            {
                return TryWorst(out);
            }
        }

        /// <summary>尝试读取最大值：非空写入 out 并返回 true；空容器置 out 为 T{} 并返回 false。</summary>
        /// <param name="out">接收最大值的引用。</param>
        /// <returns>队列非空返回 true，否则返回 false。</returns>
        [[nodiscard]] bool TryMax(T& out) const noexcept
        {
            if constexpr (Detail::IsMinFirstCompare<TCompare>::Value)
            {
                return TryWorst(out);
            }
            else
            {
                return TryBest(out);
            }
        }

        /// <summary>弹出并返回最小值；调用前应以 IsEmpty() 做前置检查，空容器返回 T{}。</summary>
        /// <returns>被弹出的最小值，空容器返回 T{}。</returns>
        T PopMin()
        {
            if (heap.empty())
            {
                return T{};
            }
            if constexpr (Detail::IsMinFirstCompare<TCompare>::Value)
            {
                return PopAt(0);
            }
            else
            {
                return PopAt(FindWorstIndex());
            }
        }

        /// <summary>弹出并返回最大值；调用前应以 IsEmpty() 做前置检查，空容器返回 T{}。</summary>
        /// <returns>被弹出的最大值，空容器返回 T{}。</returns>
        T PopMax()
        {
            if (heap.empty())
            {
                return T{};
            }
            if constexpr (Detail::IsMinFirstCompare<TCompare>::Value)
            {
                return PopAt(FindWorstIndex());
            }
            else
            {
                return PopAt(0);
            }
        }

        /// <summary>返回当前元素个数。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return heap.size();
        }

        /// <summary>队列是否为空。</summary>
        /// <returns>为空返回 true，否则返回 false。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return heap.empty();
        }

        /// <summary>清空队列。</summary>
        void Clear() noexcept
        {
            heap.clear();
        }
    };
}  // namespace ASL::Collections
