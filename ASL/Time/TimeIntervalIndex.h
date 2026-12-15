#pragma once

// ============================================================================
//  ASL/Time/TimeIntervalIndex.h
//  有序、稳定 ID 的模板时间区间索引
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

#include <cstdint>
#include <memory>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>

namespace ASL::Time
{
    template <typename Time, typename Value = std::monostate>
    /// <summary>类型 <c>TimeIntervalIndex</c>：职责与用法见下列公开成员。</summary>
    class TimeIntervalIndex final
    {
    public:
        /// <summary>别名 <c>TimeType</c>：等价于声明中的目标类型。</summary>
        using TimeType = Time;
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = Value;
        /// <summary>别名 <c>Id</c>：等价于声明中的目标类型。</summary>
        using Id = UInt64;

        /// <summary>类型 <c>Interval</c>：职责与用法见下列公开成员。</summary>
        struct Interval
        {
            /// <summary>字段 <c>IdValue</c>：保存所属类型的状态。</summary>
            Id IdValue = 0;
            Time Start{};
            Time End{};
            /// <summary>字段 <c>ValueData</c>：保存所属类型的状态。</summary>
            Value ValueData;

            /// <summary>函数 <c>GetId</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] constexpr Id GetId() const noexcept { return IdValue; }
        };

        /// <summary>别名 <c>Entry</c>：等价于声明中的目标类型。</summary>
        using Entry = Interval;

    private:
        /// <summary>类型 <c>Node</c>：职责与用法见下列公开成员。</summary>
        struct Node
        {
            /// <summary>字段 <c>interval</c>：保存所属类型的状态。</summary>
            Interval interval;
            /// <summary>字段 <c>priority</c>：保存所属类型的状态。</summary>
            UInt64 priority = 0;
            /// <summary>字段 <c>left</c>：保存所属类型的状态。</summary>
            std::unique_ptr<Node> left;
            /// <summary>字段 <c>right</c>：保存所属类型的状态。</summary>
            std::unique_ptr<Node> right;
            /// <summary>字段 <c>maxEnd</c>：保存所属类型的状态。</summary>
            Time maxEnd;

            /// <summary>函数 <c>Node</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <param name="nodePriority">输入参数 <c>nodePriority</c>。</param>
            /// <returns>操作结果。</returns>
            explicit Node(Interval value, UInt64 nodePriority)
                : interval(std::move(value))
                , priority(nodePriority)
                , maxEnd(interval.End)
            {}
        };

        std::unique_ptr<Node> root_;
        std::unordered_map<Id, Node*> byId_;
        Id nextId_ = 1;

        [[nodiscard]] static bool IsBefore(const Time& left, const Time& right)
        {
            return left < right;
        }

        [[nodiscard]] static bool KeyBefore(const Interval& left, const Interval& right)
        {
            return IsBefore(left.Start, right.Start) ||
                   (!IsBefore(right.Start, left.Start) && left.IdValue < right.IdValue);
        }

        [[nodiscard]] static bool ContainsPoint(const Interval& interval, const Time& point)
        {
            return !IsBefore(point, interval.Start) && IsBefore(point, interval.End);
        }

        [[nodiscard]] static bool Overlaps(const Interval& interval,
                                           const Time& start, const Time& end)
        {
            return IsBefore(interval.Start, end) && IsBefore(start, interval.End);
        }

        [[nodiscard]] static UInt64 Priority(Id id) noexcept
        {
            UInt64 value = id + 0x9E3779B97F4A7C15ull;
            value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
            value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
            return value ^ (value >> 31);
        }

        static void Recompute(Node& node)
        {
            node.maxEnd = node.interval.End;
            if (node.left && IsBefore(node.maxEnd, node.left->maxEnd))
            {
                node.maxEnd = node.left->maxEnd;
            }
            if (node.right && IsBefore(node.maxEnd, node.right->maxEnd))
            {
                node.maxEnd = node.right->maxEnd;
            }
        }

        [[nodiscard]] static std::unique_ptr<Node> RotateRight(std::unique_ptr<Node> node)
        {
            std::unique_ptr<Node> promoted = std::move(node->left);
            node->left = std::move(promoted->right);
            Recompute(*node);
            promoted->right = std::move(node);
            Recompute(*promoted);
            return promoted;
        }

        [[nodiscard]] static std::unique_ptr<Node> RotateLeft(std::unique_ptr<Node> node)
        {
            std::unique_ptr<Node> promoted = std::move(node->right);
            node->right = std::move(promoted->left);
            Recompute(*node);
            promoted->left = std::move(node);
            Recompute(*promoted);
            return promoted;
        }

        [[nodiscard]] static std::unique_ptr<Node> Insert(std::unique_ptr<Node> root,
                                                          std::unique_ptr<Node> node)
        {
            if (!root) { return node; }
            if (KeyBefore(node->interval, root->interval))
            {
                root->left = Insert(std::move(root->left), std::move(node));
                if (root->left->priority > root->priority)
                {
                    root = RotateRight(std::move(root));
                }
            }
            else
            {
                root->right = Insert(std::move(root->right), std::move(node));
                if (root->right->priority > root->priority)
                {
                    root = RotateLeft(std::move(root));
                }
            }
            Recompute(*root);
            return root;
        }

        [[nodiscard]] static std::unique_ptr<Node> Merge(std::unique_ptr<Node> left,
                                                         std::unique_ptr<Node> right)
        {
            if (!left) { return right; }
            if (!right) { return left; }
            if (left->priority > right->priority)
            {
                left->right = Merge(std::move(left->right), std::move(right));
                Recompute(*left);
                return left;
            }
            right->left = Merge(std::move(left), std::move(right->left));
            Recompute(*right);
            return right;
        }

        [[nodiscard]] static std::unique_ptr<Node> Erase(std::unique_ptr<Node> root,
                                                         const Interval& key)
        {
            if (!root) { return nullptr; }
            if (root->interval.IdValue == key.IdValue)
            {
                return Merge(std::move(root->left), std::move(root->right));
            }
            if (KeyBefore(key, root->interval))
            {
                root->left = Erase(std::move(root->left), key);
            }
            else
            {
                root->right = Erase(std::move(root->right), key);
            }
            Recompute(*root);
            return root;
        }

        static void QueryPoint(const Node* node, const Time& point,
                               Collections::List<Interval>& result)
        {
            if (!node) { return; }
            if (node->left && IsBefore(point, node->left->maxEnd))
            {
                QueryPoint(node->left.get(), point, result);
            }
            if (ContainsPoint(node->interval, point))
            {
                result.Add(node->interval);
            }
            if (node->right && !IsBefore(point, node->interval.Start) &&
                IsBefore(point, node->right->maxEnd))
            {
                QueryPoint(node->right.get(), point, result);
            }
        }

        static void QueryRange(const Node* node, const Time& start, const Time& end,
                               Collections::List<Interval>& result)
        {
            if (!node) { return; }
            if (node->left && IsBefore(start, node->left->maxEnd))
            {
                QueryRange(node->left.get(), start, end, result);
            }
            if (Overlaps(node->interval, start, end))
            {
                result.Add(node->interval);
            }
            if (node->right && IsBefore(node->interval.Start, end) &&
                IsBefore(start, node->right->maxEnd))
            {
                QueryRange(node->right.get(), start, end, result);
            }
        }

    public:
        /// <summary>构造 <c>TimeIntervalIndex</c>：按参数初始化实例。</summary>
        TimeIntervalIndex() = default;
        /// <summary>构造 <c>TimeIntervalIndex</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const TimeIntervalIndex&amp;</c>。</param>
        TimeIntervalIndex(const TimeIntervalIndex&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const TimeIntervalIndex&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        TimeIntervalIndex& operator=(const TimeIntervalIndex&) = delete;
        /// <summary>构造 <c>TimeIntervalIndex</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>TimeIntervalIndex&amp;&amp;</c>。</param>
        TimeIntervalIndex(TimeIntervalIndex&&) noexcept = default;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>TimeIntervalIndex&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        TimeIntervalIndex& operator=(TimeIntervalIndex&&) noexcept = default;

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="start">输入参数 <c>start</c>。</param>
        /// <param name="end">输入参数 <c>end</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Id Add(const Time& start, const Time& end, const Value& value)
        {
            if (!IsBefore(start, end)) { return 0; }
            const Id id = nextId_++;
            auto node = std::make_unique<Node>(Interval{id, start, end, value}, Priority(id));
            Node* address = node.get();
            root_ = Insert(std::move(root_), std::move(node));
            byId_.emplace(id, address);
            return id;
        }

        /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
        /// <param name="start">输入参数 <c>start</c>。</param>
        /// <param name="end">输入参数 <c>end</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Id Add(const Time& start, const Time& end, Value&& value)
        {
            if (!IsBefore(start, end)) { return 0; }
            const Id id = nextId_++;
            auto node = std::make_unique<Node>(Interval{id, start, end, std::move(value)}, Priority(id));
            Node* address = node.get();
            root_ = Insert(std::move(root_), std::move(node));
            byId_.emplace(id, address);
            return id;
        }

        /// <summary>插入区间并用默认构造的 Value 作为负载（仅当 Value 可默认构造）。</summary>
        /// <param name="start">区间起点（含）。</param>
        /// <param name="end">区间终点（不含）；不满足 start &lt; end 时返回 0。</param>
        /// <returns>新区间 Id；非法区间返回 0。</returns>
        template <typename V = Value>
        [[nodiscard]] std::enable_if_t<std::is_default_constructible_v<V>, Id>
        Add(const Time& start, const Time& end)
        {
            return Add(start, end, Value{});
        }

        /// <summary>函数 <c>Remove</c>：按参数完成对应操作。</summary>
        /// <param name="id">输入参数 <c>id</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Remove(Id id)
        {
            const auto found = byId_.find(id);
            if (found == byId_.end()) { return false; }
            const Interval key = found->second->interval;
            root_ = Erase(std::move(root_), key);
            byId_.erase(found);
            return true;
        }

        /// <summary>函数 <c>QueryPoint</c>：按参数完成对应操作。</summary>
        /// <param name="point">输入参数 <c>point</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Collections::List<Interval> QueryPoint(const Time& point) const
        {
            Collections::List<Interval> result;
            QueryPoint(root_.get(), point, result);
            return result;
        }

        /// <summary>函数 <c>QueryRange</c>：按参数完成对应操作。</summary>
        /// <param name="start">输入参数 <c>start</c>。</param>
        /// <param name="end">输入参数 <c>end</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Collections::List<Interval> QueryRange(const Time& start,
                                                             const Time& end) const
        {
            if (!IsBefore(start, end)) { return {}; }
            Collections::List<Interval> result;
            QueryRange(root_.get(), start, end, result);
            return result;
        }

        /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Clear() noexcept
        {
            root_.reset();
            byId_.clear();
        }

        /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return byId_.size();
        }

        /// <summary>函数 <c>Contains</c>：按参数完成对应操作。</summary>
        /// <param name="id">输入参数 <c>id</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Contains(Id id) const noexcept
        {
            return byId_.find(id) != byId_.end();
        }
    };
}
