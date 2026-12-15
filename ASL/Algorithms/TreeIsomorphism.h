#pragma once

// ============================================================================
//  ASL/Algorithms/TreeIsomorphism.h
//  树同构：AHU 有根规范形、中心分解的无根规范形
//
//  背景
//  --------------------------------------------------------------------------
//  两棵树同构当且仅当存在保持边的顶点双射。AHU 算法把有根树递归编码为
//  「(子节点规范形排序后拼接)」，排序消除了子节点顺序差异；无根树先找
//  1 或 2 个中心，在每个中心上做有根编码，取字典序较小者作为规范形。
//  规范形相等 ⇔ 树同构，比较字符串即可。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 输入为邻接表（无向、节点编号 0..n-1）；要求连通且边数 = n-1，
//    否则 Canonical/Isomorphic 返回空串/false；
//  * 节点编号与标签不参与同构判断（纯拓扑）；
//  * n==0 视为非法输入；n==1 的规范形为 "()"；
//  * 规范形长度 O(n²) 最坏（深链），递归深度为树高，极深链需调用方保证
//    栈空间（与多数树算法一致）。
//
//  复杂度
//  --------------------------------------------------------------------------
//  Centers O(n)；RootedCanonical O(n²)（排序 + 字符串拼接）；Isomorphic
//  为两次规范形计算 + 字符串比较。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cstddef>
#include <queue>
#include <string>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>树同构工具。</summary>
    class TreeIsomorphism final
    {
    public:
        /// <summary>构造 <c>TreeIsomorphism</c>：按参数初始化实例。</summary>
        TreeIsomorphism() = delete;

        /// <summary>邻接表是否表示一棵树（连通、无自环、边数 n−1）。</summary>
        [[nodiscard]] static bool IsTree(
            const std::vector<std::vector<SizeType>>& adjacency)
        {
            const SizeType count = adjacency.size();
            if (count == 0)
            {
                return false;
            }
            SizeType edges = 0;
            for (SizeType node = 0; node < count; ++node)
            {
                for (const SizeType neighbor : adjacency[node])
                {
                    if (neighbor >= count || neighbor == node)
                    {
                        return false;
                    }
                    bool symmetric = false;
                    for (const SizeType back : adjacency[neighbor])
                    {
                        if (back == node)
                        {
                            symmetric = true;
                            break;
                        }
                    }
                    if (!symmetric)
                    {
                        return false;
                    }
                    ++edges;
                }
            }
            if (edges / 2 != count - 1)
            {
                return false;
            }
            // 连通性：从 0 出发的 BFS 必须覆盖全部节点。
            std::vector<UInt8> visited(count, 0);
            std::queue<SizeType> queue;
            queue.push(0);
            visited[0] = 1;
            SizeType reached = 1;
            while (!queue.empty())
            {
                const SizeType node = queue.front();
                queue.pop();
                for (const SizeType neighbor : adjacency[node])
                {
                    if (visited[neighbor] == 0)
                    {
                        visited[neighbor] = 1;
                        ++reached;
                        queue.push(neighbor);
                    }
                }
            }
            return reached == count;
        }

        /// <summary>树的中心（1 或 2 个，升序）；非法输入返回空表。</summary>
        [[nodiscard]] static std::vector<SizeType> Centers(
            const std::vector<std::vector<SizeType>>& adjacency)
        {
            std::vector<SizeType> centers;
            if (!IsTree(adjacency))
            {
                return centers;
            }
            const SizeType count = adjacency.size();
            if (count <= 2)
            {
                for (SizeType node = 0; node < count; ++node)
                {
                    centers.push_back(node);
                }
                return centers;
            }
            std::vector<SizeType> degree(count, 0);
            std::queue<SizeType> leaves;
            for (SizeType node = 0; node < count; ++node)
            {
                degree[node] = adjacency[node].size();
                if (degree[node] <= 1)
                {
                    leaves.push(node);
                }
            }
            SizeType remaining = count;
            while (remaining > 2)
            {
                const SizeType layer = leaves.size();
                remaining -= layer;
                for (SizeType index = 0; index < layer; ++index)
                {
                    const SizeType leaf = leaves.front();
                    leaves.pop();
                    for (const SizeType neighbor : adjacency[leaf])
                    {
                        if (degree[neighbor] > 0)
                        {
                            --degree[neighbor];
                            if (degree[neighbor] == 1)
                            {
                                leaves.push(neighbor);
                            }
                        }
                    }
                    degree[leaf] = 0;
                }
            }
            while (!leaves.empty())
            {
                centers.push_back(leaves.front());
                leaves.pop();
            }
            std::sort(centers.begin(), centers.end());
            return centers;
        }

        /// <summary>以 root 为根的有根树规范形；非法输入返回空串。</summary>
        [[nodiscard]] static std::string RootedCanonical(
            const std::vector<std::vector<SizeType>>& adjacency, SizeType root)
        {
            if (!IsTree(adjacency))
            {
                return std::string();
            }
            std::string result;
            AppendRooted(adjacency, root, static_cast<SizeType>(-1), result);
            return result;
        }

        /// <summary>无根树规范形；非法输入返回空串。</summary>
        [[nodiscard]] static std::string Canonical(
            const std::vector<std::vector<SizeType>>& adjacency)
        {
            const std::vector<SizeType> centers = Centers(adjacency);
            if (centers.empty())
            {
                return std::string();
            }
            std::string best;
            for (const SizeType center : centers)
            {
                std::string current;
                AppendRooted(adjacency, center, static_cast<SizeType>(-1),
                             current);
                if (best.empty() || current < best)
                {
                    best = std::move(current);
                }
            }
            return best;
        }

        /// <summary>两棵无根树是否同构。</summary>
        [[nodiscard]] static bool Isomorphic(
            const std::vector<std::vector<SizeType>>& left,
            const std::vector<std::vector<SizeType>>& right)
        {
            const std::string leftCanonical = Canonical(left);
            if (leftCanonical.empty())
            {
                return false;
            }
            return leftCanonical == Canonical(right);
        }

    private:
        /// <summary>递归生成有根规范形。</summary>
        static void AppendRooted(
            const std::vector<std::vector<SizeType>>& adjacency, SizeType node,
            SizeType parent, std::string& output)
        {
            std::vector<std::string> children;
            for (const SizeType neighbor : adjacency[node])
            {
                if (neighbor == parent)
                {
                    continue;
                }
                std::string child;
                AppendRooted(adjacency, neighbor, node, child);
                children.push_back(std::move(child));
            }
            std::sort(children.begin(), children.end());
            output.push_back('(');
            for (const std::string& child : children)
            {
                output += child;
            }
            output.push_back(')');
        }
    };
}  // namespace ASL::Algorithms
