#pragma once

// ============================================================================
//  ASL/Bioinformatics/Phylogenetics.h
//  距离矩阵建树：UPGMA（平均连接）与 Neighbor-Joining（邻接法）
//
//  背景
//  --------------------------------------------------------------------------
//  Bioinformatics/ 已有序列比对与序列算法，但没有「由距离矩阵恢复系统树」。
//  本模块提供两种经典方法：
//    * UPGMA：反复合并平均距离最近的簇，合并高度 = 距离/2，输出超度量树；
//    * NJ   ：每一步最小化 Q(i,j)=(m−2)d(i,j)−r(i)−r(j)，输出无根加性树，
//              对严格加性距离可精确恢复枝长。
//  两者都返回同一 PhyloTree 结构，可导出 Newick、计算叶间共表型距离。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 距离矩阵为 n×n 行主序，要求对称、对角线为 0、非负、有限；
//  * n < 2、尺寸不符或校验失败时返回空树（Nodes 为空）；
//  * 叶节点固定为 0..n−1（与 labels 一一对应），内部节点从 n 开始编号；
//  * NJ 在噪声数据上可能给出负枝长，本模块不截断（保留数学结果）；
//  * Newick 输出使用默认浮点格式（约 6 位有效数字），labels 不应包含
//    Newick 保留字符（括号、逗号、冒号、分号）。
//
//  复杂度
//  --------------------------------------------------------------------------
//  UPGMA O(n³)；NJ O(n³)；共表型矩阵 O(n²·深度)；Newick O(节点数)。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace ASL::Bioinformatics
{
    /// <summary>系统树节点。</summary>
    struct PhyloNode final
    {
        /// <summary>子节点编号（叶节点为空）。</summary>
        std::vector<SizeType> Children;
        /// <summary>到父节点的枝长（根为 0）。</summary>
        Float64 BranchLength = 0.0;
        /// <summary>父节点编号；根为无效值。</summary>
        SizeType Parent = static_cast<SizeType>(-1);
        /// <summary>叶节点标签（内部节点为空）。</summary>
        std::string Label;
    };

    /// <summary>系统树。</summary>
    struct PhyloTree final
    {
        /// <summary>节点表；叶节点在前。</summary>
        std::vector<PhyloNode> Nodes;
        /// <summary>根节点编号。</summary>
        SizeType Root = 0;

        /// <summary>是否为空树。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept { return Nodes.empty(); }

        /// <summary>叶节点数。</summary>
        [[nodiscard]] SizeType LeafCount() const noexcept
        {
            SizeType count = 0;
            for (const PhyloNode& node : Nodes)
            {
                if (node.Children.empty())
                {
                    ++count;
                }
            }
            return count;
        }

        /// <summary>全部枝长之和。</summary>
        [[nodiscard]] Float64 TotalBranchLength() const noexcept
        {
            Float64 total = 0.0;
            for (const PhyloNode& node : Nodes)
            {
                total += node.BranchLength;
            }
            return total;
        }

        /// <summary>导出 Newick（含末尾分号）。</summary>
        [[nodiscard]] std::string ToNewick() const
        {
            std::string text;
            if (Nodes.empty())
            {
                return text;
            }
            AppendNewick(Root, text);
            text.push_back(';');
            return text;
        }

        /// <summary>
        /// 叶间共表型距离矩阵（按叶编号 0..n−1 排列，行主序）。
        /// 空树返回空表。
        /// </summary>
        [[nodiscard]] std::vector<std::vector<Float64>> CopheneticMatrix() const
        {
            const SizeType leafCount = LeafCount();
            std::vector<std::vector<Float64>> matrix(
                leafCount, std::vector<Float64>(leafCount, 0.0));
            if (leafCount == 0)
            {
                return matrix;
            }
            std::vector<SizeType> depth(Nodes.size(), 0);
            const SizeType NodesSize = Nodes.size();
            for (SizeType node = 0; node < NodesSize; ++node)
            {
                SizeType current = node;
                SizeType steps = 0;
                while (Nodes[current].Parent != static_cast<SizeType>(-1))
                {
                    current = Nodes[current].Parent;
                    ++steps;
                }
                depth[node] = steps;
            }
            for (SizeType left = 0; left < leafCount; ++left)
            {
                for (SizeType right = left + 1; right < leafCount; ++right)
                {
                    const Float64 distance = LeafDistance(left, right, depth);
                    matrix[left][right] = distance;
                    matrix[right][left] = distance;
                }
            }
            return matrix;
        }

    private:
        /// <summary>递归追加 Newick 子树。</summary>
        void AppendNewick(SizeType node, std::string& text) const
        {
            const PhyloNode& current = Nodes[node];
            if (current.Children.empty())
            {
                text += current.Label;
                return;
            }
            text.push_back('(');
            for (SizeType index = 0; index < current.Children.size(); ++index)
            {
                if (index != 0)
                {
                    text.push_back(',');
                }
                const SizeType child = current.Children[index];
                AppendNewick(child, text);
                text.push_back(':');
                text += FormatLength(Nodes[child].BranchLength);
            }
            text.push_back(')');
        }

        /// <summary>格式化枝长。</summary>
        [[nodiscard]] static std::string FormatLength(Float64 value)
        {
            std::ostringstream stream;
            stream << std::setprecision(6) << std::defaultfloat << value;
            return stream.str();
        }

        /// <summary>两个叶节点的路径距离。</summary>
        [[nodiscard]] Float64 LeafDistance(SizeType left, SizeType right,
                                           const std::vector<SizeType>& depth) const
        {
            SizeType a = left;
            SizeType b = right;
            Float64 distance = 0.0;
            while (depth[a] > depth[b])
            {
                distance += Nodes[a].BranchLength;
                a = Nodes[a].Parent;
            }
            while (depth[b] > depth[a])
            {
                distance += Nodes[b].BranchLength;
                b = Nodes[b].Parent;
            }
            while (a != b)
            {
                distance += Nodes[a].BranchLength + Nodes[b].BranchLength;
                a = Nodes[a].Parent;
                b = Nodes[b].Parent;
            }
            return distance;
        }
    };

    /// <summary>距离矩阵建树工具。</summary>
    class Phylogenetics final
    {
    public:
        /// <summary>构造 <c>Phylogenetics</c>：按参数初始化实例。</summary>
        Phylogenetics() = delete;

        /// <summary>校验 n×n 距离矩阵。</summary>
        [[nodiscard]] static bool ValidateMatrix(
            SizeType count, const std::vector<Float64>& distances)
        {
            if (count < 2 || distances.size() != count * count)
            {
                return false;
            }
            for (SizeType row = 0; row < count; ++row)
            {
                if (!std::isfinite(distances[row * count + row])
                    || std::fabs(distances[row * count + row]) > 1e-9)
                {
                    return false;
                }
                for (SizeType column = row + 1; column < count; ++column)
                {
                    const Float64 forward = distances[row * count + column];
                    const Float64 backward = distances[column * count + row];
                    if (!std::isfinite(forward) || !std::isfinite(backward)
                        || forward < 0.0 || std::fabs(forward - backward) > 1e-9)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>UPGMA：平均连接层次聚类。</summary>
        [[nodiscard]] static PhyloTree UPGMA(
            const std::vector<std::string>& labels,
            const std::vector<Float64>& distances)
        {
            const SizeType count = labels.size();
            if (!ValidateMatrix(count, distances))
            {
                return PhyloTree{};
            }
            PhyloTree tree;
            tree.Nodes.resize(count);
            for (SizeType index = 0; index < count; ++index)
            {
                tree.Nodes[index].Label = labels[index];
            }

            std::vector<std::vector<Float64>> matrix(
                count, std::vector<Float64>(count, 0.0));
            for (SizeType row = 0; row < count; ++row)
            {
                for (SizeType column = 0; column < count; ++column)
                {
                    matrix[row][column] = distances[row * count + column];
                }
            }
            std::vector<SizeType> active(count);
            std::vector<SizeType> sizes(count, 1);
            std::vector<Float64> height(count, 0.0);
            for (SizeType index = 0; index < count; ++index)
            {
                active[index] = index;
            }

            const Float64 infinity = std::numeric_limits<Float64>::infinity();
            while (active.size() > 1)
            {
                SizeType bestLeft = 0;
                SizeType bestRight = 1;
                Float64 best = infinity;
                for (SizeType left = 0; left < active.size(); ++left)
                {
                    for (SizeType right = left + 1; right < active.size(); ++right)
                    {
                        const Float64 distance =
                            matrix[active[left]][active[right]];
                        if (distance < best)
                        {
                            best = distance;
                            bestLeft = left;
                            bestRight = right;
                        }
                    }
                }
                const SizeType leftNode = active[bestLeft];
                const SizeType rightNode = active[bestRight];
                const Float64 mergeHeight = best * 0.5;
                const SizeType parent = tree.Nodes.size();
                tree.Nodes.emplace_back();
                tree.Nodes[parent].Children = {leftNode, rightNode};
                tree.Nodes[leftNode].Parent = parent;
                tree.Nodes[rightNode].Parent = parent;
                tree.Nodes[leftNode].BranchLength = mergeHeight - height[leftNode];
                tree.Nodes[rightNode].BranchLength = mergeHeight - height[rightNode];
                for (auto& row : matrix)
                {
                    row.push_back(0.0);
                }
                matrix.emplace_back(tree.Nodes.size(), 0.0);
                const SizeType leftSize = sizes[leftNode];
                const SizeType rightSize = sizes[rightNode];
                const Float64 totalSize =
                    static_cast<Float64>(leftSize + rightSize);
                for (const SizeType other : active)
                {
                    if (other == leftNode || other == rightNode)
                    {
                        continue;
                    }
                    const Float64 merged =
                        (matrix[leftNode][other]
                         * static_cast<Float64>(leftSize)
                         + matrix[rightNode][other]
                               * static_cast<Float64>(rightSize))
                        / totalSize;
                    matrix[parent][other] = merged;
                    matrix[other][parent] = merged;
                }
                sizes.push_back(leftSize + rightSize);
                height.push_back(mergeHeight);
                active[bestLeft] = parent;
                active.erase(active.begin()
                             + static_cast<std::ptrdiff_t>(bestRight));
            }
            tree.Root = active.front();
            tree.Nodes[tree.Root].BranchLength = 0.0;
            return tree;
        }

        /// <summary>Neighbor-Joining：无根加性树。</summary>
        [[nodiscard]] static PhyloTree NeighborJoining(
            const std::vector<std::string>& labels,
            const std::vector<Float64>& distances)
        {
            const SizeType count = labels.size();
            if (!ValidateMatrix(count, distances))
            {
                return PhyloTree{};
            }
            PhyloTree tree;
            tree.Nodes.resize(count);
            for (SizeType index = 0; index < count; ++index)
            {
                tree.Nodes[index].Label = labels[index];
            }

            std::vector<SizeType> active(count);
            for (SizeType index = 0; index < count; ++index)
            {
                active[index] = index;
            }
            std::vector<std::vector<Float64>> matrix(
                count, std::vector<Float64>(count, 0.0));
            for (SizeType row = 0; row < count; ++row)
            {
                for (SizeType column = 0; column < count; ++column)
                {
                    matrix[row][column] = distances[row * count + column];
                }
            }

            while (active.size() > 2)
            {
                const SizeType size = active.size();
                std::vector<Float64> rowSums(size, 0.0);
                for (SizeType left = 0; left < size; ++left)
                {
                    for (SizeType right = 0; right < size; ++right)
                    {
                        rowSums[left] += matrix[active[left]][active[right]];
                    }
                }
                SizeType bestLeft = 0;
                SizeType bestRight = 1;
                Float64 best = std::numeric_limits<Float64>::infinity();
                const Float64 scale = static_cast<Float64>(size) - 2.0;
                for (SizeType left = 0; left < size; ++left)
                {
                    for (SizeType right = left + 1; right < size; ++right)
                    {
                        const Float64 q = scale
                                              * matrix[active[left]][active[right]]
                                          - rowSums[left] - rowSums[right];
                        if (q < best)
                        {
                            best = q;
                            bestLeft = left;
                            bestRight = right;
                        }
                    }
                }
                const SizeType leftNode = active[bestLeft];
                const SizeType rightNode = active[bestRight];
                const Float64 delta = matrix[leftNode][rightNode];
                const Float64 leftLength = 0.5 * delta
                                           + (rowSums[bestLeft]
                                              - rowSums[bestRight])
                                                 / (2.0 * scale);
                const Float64 rightLength = delta - leftLength;
                const SizeType parent = tree.Nodes.size();
                tree.Nodes.emplace_back();
                tree.Nodes[parent].Children = {leftNode, rightNode};
                tree.Nodes[leftNode].Parent = parent;
                tree.Nodes[rightNode].Parent = parent;
                tree.Nodes[leftNode].BranchLength = leftLength;
                tree.Nodes[rightNode].BranchLength = rightLength;
                for (auto& row : matrix)
                {
                    row.push_back(0.0);
                }
                matrix.emplace_back(tree.Nodes.size(), 0.0);
                for (const SizeType other : active)
                {
                    if (other == leftNode || other == rightNode)
                    {
                        continue;
                    }
                    const Float64 merged =
                        0.5 * (matrix[leftNode][other] + matrix[rightNode][other]
                               - delta);
                    matrix[parent][other] = merged;
                    matrix[other][parent] = merged;
                }
                active[bestLeft] = parent;
                active.erase(active.begin()
                             + static_cast<std::ptrdiff_t>(bestRight));
            }

            const SizeType leftNode = active[0];
            const SizeType rightNode = active[1];
            const SizeType parent = tree.Nodes.size();
            tree.Nodes.emplace_back();
            tree.Nodes[parent].Children = {leftNode, rightNode};
            tree.Nodes[leftNode].Parent = parent;
            tree.Nodes[rightNode].Parent = parent;
            const Float64 delta = matrix[leftNode][rightNode];
            tree.Nodes[leftNode].BranchLength = 0.5 * delta;
            tree.Nodes[rightNode].BranchLength = 0.5 * delta;
            tree.Root = parent;
            tree.Nodes[tree.Root].BranchLength = 0.0;
            return tree;
        }
    };
}  // namespace ASL::Bioinformatics
