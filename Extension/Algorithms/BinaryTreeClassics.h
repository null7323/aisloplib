#pragma once

// ============================================================================
//  Extension/Algorithms/BinaryTreeClassics.h
//  二叉树八件套：相同/对称/BST 验证/LCA/第K小/路径和/层序/最大深度
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  二叉树是面试与工程中最高频的结构之一。本文件用**层序扁平数组**表示树
//  （子节点下标 2i+1 与 2i+2，空节点用哨兵值），把八种常见递归/迭代算法
//  集中实现，便于复用与对拍；不涉及指针所有权，纯算法语义。
//
//  实现要点
//  * IsSameTree / IsSymmetric：递归结构比较；
//  * IsValidBst：带上下界的递归；
//  * LowestCommonAncestor：递归回溯；
//  * KthSmallest：中序遍历取第 k 个；
//  * HasPathSum：自顶向下扣减目标；
//  * LevelOrder：队列 BFS；
//  * MaxDepth：递归高度。
//
//  边界
//  --------------------------------------------------------------------------
//  空节点用 NullValue = -999999 表示；越界下标视为空。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <queue>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>二叉树算法集（层序扁平数组表示）。</summary>
    class BinaryTreeClassics final
    {
    public:
        /// <summary>空节点哨兵值。</summary>
        static constexpr Int32 NullValue = -999999;

        /// <summary>静态工具类：禁止构造。</summary>
        BinaryTreeClassics() = delete;

        /// <summary>取左孩子值（越界/空返回哨兵）。</summary>
        [[nodiscard]] static Int32 Left(const Int32* tree, SizeType size, SizeType index) noexcept
        {
            const SizeType child = 2 * index + 1;
            return (tree != nullptr && child < size) ? tree[child] : NullValue;
        }

        /// <summary>取右孩子值。</summary>
        [[nodiscard]] static Int32 Right(const Int32* tree, SizeType size, SizeType index) noexcept
        {
            const SizeType child = 2 * index + 2;
            return (tree != nullptr && child < size) ? tree[child] : NullValue;
        }

        /// <summary>两棵树是否相同。</summary>
        [[nodiscard]] static bool IsSameTree(const Int32* first, SizeType firstSize,
                                             const Int32* second, SizeType secondSize,
                                             SizeType index = 0) noexcept
        {
            if (first == nullptr || second == nullptr) { return first == second; }
            if (index >= firstSize || index >= secondSize)
            {
                return index >= firstSize && index >= secondSize;
            }
            if (first[index] == NullValue || second[index] == NullValue)
            {
                return first[index] == second[index];
            }
            if (first[index] != second[index]) { return false; }
            return IsSameTree(first, firstSize, second, secondSize, 2 * index + 1)
                && IsSameTree(first, firstSize, second, secondSize, 2 * index + 2);
        }

        /// <summary>树是否镜像对称。</summary>
        [[nodiscard]] static bool IsSymmetric(const Int32* tree, SizeType size) noexcept
        {
            if (tree == nullptr || size == 0) { return true; }
            return MirrorPair(tree, size, 1, 2);
        }

        /// <summary>是否为合法 BST（严格不等，无重复）。</summary>
        [[nodiscard]] static bool IsValidBst(const Int32* tree, SizeType size) noexcept
        {
            if (tree == nullptr || size == 0) { return true; }
            return BstCheck(tree, size, 0, -9223372036854775807ll - 1,
                            9223372036854775807ll);
        }

        /// <summary>最近公共祖先的值；不存在返回 NullValue。</summary>
        [[nodiscard]] static Int32 LowestCommonAncestor(const Int32* tree, SizeType size,
                                                        Int32 first, Int32 second) noexcept
        {
            if (tree == nullptr || size == 0) { return NullValue; }
            const SizeType index = LcaIndex(tree, size, 0, first, second);
            return (index < size && tree[index] != NullValue) ? tree[index] : NullValue;
        }

        /// <summary>中序第 k 小（k 从 1 起）；越界返回 NullValue。</summary>
        [[nodiscard]] static Int32 KthSmallest(const Int32* tree, SizeType size, SizeType k) noexcept
        {
            if (tree == nullptr || size == 0 || k == 0) { return NullValue; }
            std::vector<Int32> sorted;
            InOrder(tree, size, 0, sorted);
            return (k <= sorted.size()) ? sorted[k - 1] : NullValue;
        }

        /// <summary>是否存在根到叶路径其和等于 target。</summary>
        [[nodiscard]] static bool HasPathSum(const Int32* tree, SizeType size, Int32 target) noexcept
        {
            if (tree == nullptr || size == 0) { return false; }
            return PathSum(tree, size, 0, static_cast<Int64>(target));
        }

        /// <summary>层序遍历（跳过空节点）。</summary>
        /// <param name="tree">树。</param>
        /// <param name="size">数组长度。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>输出节点数。</returns>
        [[nodiscard]] static SizeType LevelOrder(const Int32* tree, SizeType size,
                                                 Int32* output, SizeType capacity) noexcept
        {
            if (tree == nullptr || size == 0 || output == nullptr || capacity == 0) { return 0; }
            std::queue<SizeType> queue;
            if (tree[0] != NullValue) { queue.push(0); }
            SizeType produced = 0;
            while (!queue.empty() && produced < capacity)
            {
                const SizeType index = queue.front();
                queue.pop();
                output[produced++] = tree[index];
                const SizeType left = 2 * index + 1;
                const SizeType right = 2 * index + 2;
                if (left < size && tree[left] != NullValue) { queue.push(left); }
                if (right < size && tree[right] != NullValue) { queue.push(right); }
            }
            return produced;
        }

        /// <summary>最大深度（空树 0）。</summary>
        [[nodiscard]] static SizeType MaxDepth(const Int32* tree, SizeType size) noexcept
        {
            if (tree == nullptr || size == 0 || tree[0] == NullValue) { return 0; }
            return 1 + (std::max)(DepthOf(tree, size, 2), DepthOf(tree, size, 1));
        }

    private:
        /// <summary>镜像对比较。</summary>
        static bool MirrorPair(const Int32* tree, SizeType size, SizeType left, SizeType right) noexcept
        {
            const bool leftValid = (left < size && tree[left] != NullValue);
            const bool rightValid = (right < size && tree[right] != NullValue);
            if (!leftValid || !rightValid) { return leftValid == rightValid; }
            if (tree[left] != tree[right]) { return false; }
            return MirrorPair(tree, size, 2 * left + 1, 2 * right + 2)
                && MirrorPair(tree, size, 2 * left + 2, 2 * right + 1);
        }

        /// <summary>BST 上下界检查（hasLower/hasUpper 决定是否启用边界）。</summary>
        static bool BstCheck(const Int32* tree, SizeType size, SizeType index,
                             Int64 lower, Int64 upper) noexcept
        {
            if (index >= size || tree[index] == NullValue) { return true; }
            const Int64 value = tree[index];
            if (value <= lower || value >= upper) { return false; }
            return BstCheck(tree, size, 2 * index + 1, lower, value)
                && BstCheck(tree, size, 2 * index + 2, value, upper);
        }

        /// <summary>LCA 辅助：返回子树中匹配到的下标。</summary>
        static SizeType LcaIndex(const Int32* tree, SizeType size, SizeType index,
                                 Int32 first, Int32 second) noexcept
        {
            if (index >= size || tree[index] == NullValue) { return size; }
            if (tree[index] == first || tree[index] == second) { return index; }
            const SizeType left = LcaIndex(tree, size, 2 * index + 1, first, second);
            const SizeType right = LcaIndex(tree, size, 2 * index + 2, first, second);
            if (left < size && right < size) { return index; }
            return (left < size) ? left : right;
        }

        /// <summary>中序遍历。</summary>
        static void InOrder(const Int32* tree, SizeType size, SizeType index,
                            std::vector<Int32>& output) noexcept
        {
            if (index >= size || tree[index] == NullValue) { return; }
            InOrder(tree, size, 2 * index + 1, output);
            output.push_back(tree[index]);
            InOrder(tree, size, 2 * index + 2, output);
        }

        /// <summary>路径和检查：remaining 为还需凑出的和。</summary>
        static bool PathSum(const Int32* tree, SizeType size, SizeType index, Int64 remaining) noexcept
        {
            if (index >= size || tree[index] == NullValue) { return false; }
            const Int64 value = tree[index];
            const bool leaf = !(index * 2 + 1 < size && tree[index * 2 + 1] != NullValue)
                && !(index * 2 + 2 < size && tree[index * 2 + 2] != NullValue);
            if (leaf) { return value == remaining; }
            return PathSum(tree, size, 2 * index + 1, remaining - value)
                || PathSum(tree, size, 2 * index + 2, remaining - value);
        }

        /// <summary>子树高度（从给定下标起）。</summary>
        static SizeType DepthOf(const Int32* tree, SizeType size, SizeType index) noexcept
        {
            if (index >= size || tree[index] == NullValue) { return 0; }
            return 1 + (std::max)(DepthOf(tree, size, 2 * index + 1),
                                  DepthOf(tree, size, 2 * index + 2));
        }
    };
}  // namespace ASL::Algorithms
