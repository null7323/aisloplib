#pragma once

// ============================================================================
//  ASL/Algorithms/LinkCutTree.h
//  动态森林：Link / Cut / 连通性 / 路径和（Splay 实现的 Link-Cut Tree）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  并查集只支持加边，树链剖分要求树形固定；一旦边会动态增删、还要查询任意
//  路径聚合值，就需要 Link-Cut Tree。它把每条 preferred path 放在一棵 splay
//  里，Access 均摊 O(log n)，Link/Cut/PathSum/Connected 都是 O(log n)。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 节点数组 + 惰性翻转（makeroot 通过翻转整棵辅助树实现）；
//  * IsAuxRoot 判断 splay 根（父指针不一定指向辅助树内的父亲）；
//  * Access 循环沿 path-parent 上跳，每次 splay 后把右子树替换为 last；
//  * PathSum(u,v)：makeroot(u) → access(v)，v 的 splay 子树和就是路径和；
//  * Cut 先 makeroot(u) 再 access(v)，仅当 u 是 v 的左孩子且 u 无右孩子
//    时才真正断边，避免误删结构。
//
//  边界
//  --------------------------------------------------------------------------
//  * 只维护森林；对已连通的两点调用 Link 会形成非法结构，调用方需先 Connected；
//  * 节点下标越界时所有操作安全返回（不修改结构）；
//  * 路径聚合目前只有 Int64 和；可在 Pull 处扩展为最大值/异或等。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>动态森林 Link-Cut Tree（Int64 路径和）。</summary>
    class LinkCutTree final
    {
    private:
        /// <summary>辅助树节点。</summary>
        struct Node final
        {
            /// <summary>字段 <c>Left</c>：保存所属类型的状态。</summary>
            Int32 Left = -1;
            /// <summary>字段 <c>Right</c>：保存所属类型的状态。</summary>
            Int32 Right = -1;
            /// <summary>字段 <c>Parent</c>：保存所属类型的状态。</summary>
            Int32 Parent = -1;
            /// <summary>字段 <c>Reversed</c>：保存所属类型的状态。</summary>
            bool Reversed = false;
            /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
            Int64 Value = 0;
            /// <summary>字段 <c>Sum</c>：保存所属类型的状态。</summary>
            Int64 Sum = 0;
        };

        std::vector<Node> nodes_;
        /// <summary>Splay 前推标记用的栈（避免固定深度上限）。</summary>
        std::vector<Int32> splayStack_;

        /// <summary>是否为所在辅助树的根。</summary>
        [[nodiscard]] bool IsAuxRoot(Int32 node) const noexcept
        {
            const Int32 parent = nodes_[static_cast<SizeType>(node)].Parent;
            if (parent < 0) { return true; }
            return nodes_[static_cast<SizeType>(parent)].Left != node
                && nodes_[static_cast<SizeType>(parent)].Right != node;
        }

        /// <summary>对节点打翻转标记。</summary>
        void ApplyReverse(Int32 node) noexcept
        {
            if (node < 0) { return; }
            Node& value = nodes_[static_cast<SizeType>(node)];
            std::swap(value.Left, value.Right);
            value.Reversed = !value.Reversed;
        }

        /// <summary>下推翻转标记。</summary>
        void PushDown(Int32 node) noexcept
        {
            Node& value = nodes_[static_cast<SizeType>(node)];
            if (!value.Reversed) { return; }
            ApplyReverse(value.Left);
            ApplyReverse(value.Right);
            value.Reversed = false;
        }

        /// <summary>重算子树和。</summary>
        void Pull(Int32 node) noexcept
        {
            Node& value = nodes_[static_cast<SizeType>(node)];
            Int64 sum = value.Value;
            if (value.Left >= 0) { sum += nodes_[static_cast<SizeType>(value.Left)].Sum; }
            if (value.Right >= 0) { sum += nodes_[static_cast<SizeType>(value.Right)].Sum; }
            value.Sum = sum;
        }

        /// <summary>单旋。</summary>
        void Rotate(Int32 node) noexcept
        {
            Node& current = nodes_[static_cast<SizeType>(node)];
            const Int32 parent = current.Parent;
            Node& upper = nodes_[static_cast<SizeType>(parent)];
            const Int32 grand = upper.Parent;
            if (!IsAuxRoot(parent))
            {
                if (nodes_[static_cast<SizeType>(grand)].Left == parent)
                {
                    nodes_[static_cast<SizeType>(grand)].Left = node;
                }
                else
                {
                    nodes_[static_cast<SizeType>(grand)].Right = node;
                }
            }
            current.Parent = grand;

            if (upper.Left == node)
            {
                const Int32 moved = current.Right;
                upper.Left = moved;
                if (moved >= 0) { nodes_[static_cast<SizeType>(moved)].Parent = parent; }
                current.Right = parent;
            }
            else
            {
                const Int32 moved = current.Left;
                upper.Right = moved;
                if (moved >= 0) { nodes_[static_cast<SizeType>(moved)].Parent = parent; }
                current.Left = parent;
            }
            upper.Parent = node;
            Pull(parent);
            Pull(node);
        }

        /// <summary>把节点旋到辅助树根。</summary>
        void Splay(Int32 node) noexcept
        {
            // 先自上而下推完翻转标记。
            splayStack_.clear();
            for (Int32 current = node; ; current = nodes_[static_cast<SizeType>(current)].Parent)
            {
                splayStack_.push_back(current);
                if (IsAuxRoot(current)) { break; }
            }
            while (!splayStack_.empty())
            {
                PushDown(splayStack_.back());
                splayStack_.pop_back();
            }

            while (!IsAuxRoot(node))
            {
                const Int32 parent = nodes_[static_cast<SizeType>(node)].Parent;
                const Int32 grand = nodes_[static_cast<SizeType>(parent)].Parent;
                if (!IsAuxRoot(parent))
                {
                    const bool nodeIsLeft =
                        nodes_[static_cast<SizeType>(parent)].Left == node;
                    const bool parentIsLeft =
                        nodes_[static_cast<SizeType>(grand)].Left == parent;
                    Rotate(nodeIsLeft == parentIsLeft ? parent : node);
                }
                Rotate(node);
            }
        }

        /// <summary>Access：把根到 node 的路径变成一条 preferred path。</summary>
        Int32 Access(Int32 node) noexcept
        {
            Int32 last = -1;
            for (Int32 current = node; current >= 0;
                 current = nodes_[static_cast<SizeType>(current)].Parent)
            {
                Splay(current);
                nodes_[static_cast<SizeType>(current)].Right = last;
                Pull(current);
                last = current;
            }
            Splay(node);
            return last;
        }

        /// <summary>把 node 变成所在树的根。</summary>
        void MakeRoot(Int32 node) noexcept
        {
            Access(node);
            ApplyReverse(node);
        }

        /// <summary>找所在树的根。</summary>
        [[nodiscard]] Int32 FindRoot(Int32 node) noexcept
        {
            Access(node);
            Int32 current = node;
            for (;;)
            {
                PushDown(current);
                const Int32 left = nodes_[static_cast<SizeType>(current)].Left;
                if (left < 0) { break; }
                current = left;
            }
            Splay(current);
            return current;
        }

        /// <summary>下标是否有效。</summary>
        [[nodiscard]] bool Valid(Int32 node) const noexcept
        {
            return node >= 0 && static_cast<SizeType>(node) < nodes_.size();
        }

    public:
        /// <summary>构造 count 个孤立节点。</summary>
        /// <param name="count">节点数。</param>
        explicit LinkCutTree(SizeType count) : nodes_(count) {}

        /// <summary>节点数。</summary>
        /// <returns>构造时的节点数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return nodes_.size(); }

        /// <summary>设置点权。</summary>
        /// <param name="node">节点。</param>
        /// <param name="value">新权值。</param>
        void SetValue(Int32 node, Int64 value)
        {
            if (!Valid(node)) { return; }
            Access(node);
            nodes_[static_cast<SizeType>(node)].Value = value;
            Pull(node);
        }

        /// <summary>连边（要求两点当前不连通）。</summary>
        /// <param name="left">端点。</param>
        /// <param name="right">端点。</param>
        void Link(Int32 left, Int32 right)
        {
            if (!Valid(left) || !Valid(right) || left == right) { return; }
            MakeRoot(left);
            nodes_[static_cast<SizeType>(left)].Parent = right;
        }

        /// <summary>断边（仅当边存在）。</summary>
        /// <param name="left">端点。</param>
        /// <param name="right">端点。</param>
        /// <returns>真正断开返回 true。</returns>
        [[nodiscard]] bool Cut(Int32 left, Int32 right)
        {
            if (!Valid(left) || !Valid(right) || left == right) { return false; }
            MakeRoot(left);
            Access(right);
            if (nodes_[static_cast<SizeType>(right)].Left != left
                || nodes_[static_cast<SizeType>(left)].Right != -1)
            {
                return false;
            }
            nodes_[static_cast<SizeType>(right)].Left = -1;
            nodes_[static_cast<SizeType>(left)].Parent = -1;
            Pull(right);
            return true;
        }

        /// <summary>两点是否连通。</summary>
        /// <param name="left">端点。</param>
        /// <param name="right">端点。</param>
        /// <returns>连通返回 true。</returns>
        [[nodiscard]] bool Connected(Int32 left, Int32 right)
        {
            if (!Valid(left) || !Valid(right)) { return false; }
            if (left == right) { return true; }
            MakeRoot(left);
            return FindRoot(right) == left;
        }

        /// <summary>路径点权和。</summary>
        /// <param name="left">起点。</param>
        /// <param name="right">终点。</param>
        /// <returns>路径上所有节点 Value 之和；不连通返回 0。</returns>
        [[nodiscard]] Int64 PathSum(Int32 left, Int32 right)
        {
            if (!Valid(left) || !Valid(right)) { return 0; }
            if (left == right) { return nodes_[static_cast<SizeType>(left)].Value; }
            MakeRoot(left);
            if (FindRoot(right) != left) { return 0; }
            Access(right);
            return nodes_[static_cast<SizeType>(right)].Sum;
        }
    };
}  // namespace ASL::Algorithms
