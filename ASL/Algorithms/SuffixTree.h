// ============================================================================
//  ASL/Algorithms/SuffixTree.h
//  后缀树（压缩后缀 Trie）：模式查找、出现次数、最长重复子串与不同子串计数。
//
//  构建方式：逐后缀插入并在线分裂边（朴素 Ukkonen 等价结果），
//  时间复杂度 O(n^2) 最坏、空间 O(n)；适合中小文本与教学/索引场景。
//  文本不追加终止符：后缀可以终止在内部节点上，查找逻辑已按此处理。
// ============================================================================
#ifndef ASL_ALGORITHMS_SUFFIXTREE_H
#define ASL_ALGORITHMS_SUFFIXTREE_H

#include "../Core/Types.h"
#include "../String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>压缩后缀树：支持子串查找、出现次数、最长重复子串与不同子串计数。</summary>
    class SuffixTree
    {
    public:
        /// <summary>构造空树。</summary>
        SuffixTree() = default;

        /// <summary>构造并立即构建指定文本的后缀树。</summary>
        /// <param name="text">文本（长度 0 时得到空树）。</param>
        explicit SuffixTree(StringView text) { Build(text); }

        /// <summary>清空并重建后缀树。</summary>
        /// <param name="text">文本。</param>
        void Build(StringView text)
        {
            Clear();
            text_.Append(text);
            if (text_.IsEmpty()) { return; }
            nodes_.push_back(Node());
            nodes_[0].depth = 0;
            const Int32 n = static_cast<Int32>(text_.Length());
            suffixNodes_.assign(static_cast<SizeType>(n), -1);
            for (Int32 start = 0; start < n; ++start)
            {
                InsertSuffix(start);
            }
            // 每个后缀沿父链上溯累加一次：叶子数即该路径代表子串的出现次数。
            // （分裂节点的索引大于被分裂的子节点，不能用索引逆序累加。）
            for (Int32 start = 0; start < n; ++start)
            {
                Int32 node = suffixNodes_[static_cast<SizeType>(start)];
                while (node >= 0)
                {
                    nodes_[static_cast<SizeType>(node)].leafCount += 1;
                    node = nodes_[static_cast<SizeType>(node)].parent;
                }
            }
        }

        /// <summary>清空文本与节点。</summary>
        void Clear()
        {
            text_ = String();
            nodes_.clear();
            suffixNodes_.clear();
        }

        /// <summary>是否为空树。</summary>
        /// <returns>无文本时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return text_.IsEmpty(); }

        /// <summary>被索引的文本。</summary>
        /// <returns>文本引用。</returns>
        [[nodiscard]] const String& Text() const noexcept { return text_; }

        /// <summary>文本长度。</summary>
        /// <returns>字符数。</returns>
        [[nodiscard]] Int32 Size() const noexcept { return static_cast<Int32>(text_.Length()); }

        /// <summary>节点数（含根）。</summary>
        /// <returns>节点数。</returns>
        [[nodiscard]] Int32 NodeCount() const noexcept
        {
            return static_cast<Int32>(nodes_.size());
        }

        /// <summary>边数（= 节点数 - 1，空树为 0）。</summary>
        /// <returns>边数。</returns>
        [[nodiscard]] Int32 EdgeCount() const noexcept
        {
            return nodes_.empty() ? 0 : static_cast<Int32>(nodes_.size()) - 1;
        }

        /// <summary>判断文本是否包含指定模式。</summary>
        /// <param name="pattern">模式串。</param>
        /// <returns>包含（或模式为空）返回 true。</returns>
        [[nodiscard]] bool Contains(StringView pattern) const
        {
            return FindNode(pattern) >= 0;
        }

        /// <summary>统计模式在文本中的出现次数（允许重叠）。</summary>
        /// <param name="pattern">模式串。</param>
        /// <returns>出现次数；未找到返回 0。</returns>
        [[nodiscard]] Int32 CountOccurrences(StringView pattern) const
        {
            const Int32 node = FindNode(pattern);
            if (node < 0) { return 0; }
            return nodes_[static_cast<SizeType>(node)].leafCount;
        }

        /// <summary>求最长重复子串（至少出现两次的最长子串）。</summary>
        /// <param name="out">输出子串；无重复时清空。</param>
        /// <returns>子串长度；无重复返回 0。</returns>
        [[nodiscard]] Int32 LongestRepeatedSubstring(String& out) const
        {
            out = String();
            Int32 best = -1;
            Int32 bestDepth = 0;
            for (Int32 index = 1; index < static_cast<Int32>(nodes_.size()); ++index)
            {
                const Node& node = nodes_[static_cast<SizeType>(index)];
                if (node.children.empty() || node.leafCount < 2) { continue; }
                if (node.depth > bestDepth)
                {
                    bestDepth = node.depth;
                    best = index;
                }
            }
            if (best < 0) { return 0; }
            std::vector<String> parts;
            Int32 current = best;
            while (current > 0)
            {
                const Node& node = nodes_[static_cast<SizeType>(current)];
                parts.push_back(String(text_.Data() + node.edgeStart,
                                        node.edgeEnd - node.edgeStart));
                current = node.parent;
            }
            for (SizeType i = parts.size(); i > 0; --i) { out.Append(parts[i - 1]); }
            return bestDepth;
        }

        /// <summary>统计文本中不同子串的个数（不含空串）。</summary>
        /// <returns>不同子串数。</returns>
        [[nodiscard]] Int32 DistinctSubstrings() const
        {
            Int32 total = 0;
            for (Int32 index = 1; index < static_cast<Int32>(nodes_.size()); ++index)
            {
                const Node& node = nodes_[static_cast<SizeType>(index)];
                const Int32 parentDepth = (node.parent >= 0)
                                              ? nodes_[static_cast<SizeType>(node.parent)].depth
                                              : 0;
                total += node.depth - parentDepth;
            }
            return total;
        }

    private:
        /// <summary>树节点：一条父边（[edgeStart, edgeEnd)）+ 子节点索引。</summary>
        struct Node
        {
            /// <summary>父节点索引（根为 -1）。</summary>
            Int32 parent = -1;
            /// <summary>父边在文本中的起点。</summary>
            Int32 edgeStart = 0;
            /// <summary>父边在文本中的终点（不含）。</summary>
            Int32 edgeEnd = 0;
            /// <summary>叶子对应的后缀起点；内部节点为 -1。</summary>
            Int32 suffixStart = -1;
            /// <summary>节点字符串深度（根到该节点的字符数）。</summary>
            Int32 depth = 0;
            /// <summary>子树内叶子数（= 该路径代表子串的出现次数）。</summary>
            Int32 leafCount = 0;
            /// <summary>子节点索引。</summary>
            std::vector<Int32> children;
        };

        /// <summary>插入以 start 开头的后缀。</summary>
        /// <param name="start">后缀起点。</param>
        void InsertSuffix(Int32 start)
        {
            const Int32 n = static_cast<Int32>(text_.Length());
            Int32 node = 0;
            Int32 pos = start;
            while (true)
            {
                if (pos >= n)
                {
                    // 整条后缀恰好走完已有路径：把当前节点标记为后缀终点
                    if (node != 0) { nodes_[static_cast<SizeType>(node)].suffixStart = start; }
                    suffixNodes_[static_cast<SizeType>(start)] = node;
                    return;
                }
                Int32 found = -1;
                for (const Int32 child : nodes_[static_cast<SizeType>(node)].children)
                {
                    if (text_.Data()[nodes_[static_cast<SizeType>(child)].edgeStart] ==
                        text_.Data()[pos])
                    {
                        found = child;
                        break;
                    }
                }
                if (found < 0)
                {
                    const Int32 leaf = static_cast<Int32>(nodes_.size());
                    nodes_.push_back(Node());
                    nodes_[static_cast<SizeType>(leaf)].parent = node;
                    nodes_[static_cast<SizeType>(leaf)].edgeStart = pos;
                    nodes_[static_cast<SizeType>(leaf)].edgeEnd = n;
                    nodes_[static_cast<SizeType>(leaf)].suffixStart = start;
                    nodes_[static_cast<SizeType>(leaf)].depth =
                        nodes_[static_cast<SizeType>(node)].depth + (n - pos);
                    nodes_[static_cast<SizeType>(node)].children.push_back(leaf);
                    suffixNodes_[static_cast<SizeType>(start)] = leaf;
                    return;
                }
                const Int32 childStart = nodes_[static_cast<SizeType>(found)].edgeStart;
                const Int32 childEnd = nodes_[static_cast<SizeType>(found)].edgeEnd;
                const Int32 edgeLength = childEnd - childStart;
                Int32 match = 0;
                while (match < edgeLength && pos + match < n &&
                       text_.Data()[childStart + match] == text_.Data()[pos + match])
                {
                    ++match;
                }
                if (match == edgeLength)
                {
                    node = found;
                    pos += match;
                    continue;
                }
                // 分裂：把 found 的父边在 match 处断开，新建内部节点
                const Int32 splitIndex = static_cast<Int32>(nodes_.size());
                nodes_.push_back(Node());
                nodes_[static_cast<SizeType>(splitIndex)].parent = node;
                nodes_[static_cast<SizeType>(splitIndex)].edgeStart = childStart;
                nodes_[static_cast<SizeType>(splitIndex)].edgeEnd = childStart + match;
                nodes_[static_cast<SizeType>(splitIndex)].depth =
                    nodes_[static_cast<SizeType>(node)].depth + match;
                nodes_[static_cast<SizeType>(splitIndex)].children.push_back(found);
                for (Int32& child : nodes_[static_cast<SizeType>(node)].children)
                {
                    if (child == found)
                    {
                        child = splitIndex;
                        break;
                    }
                }
                nodes_[static_cast<SizeType>(found)].parent = splitIndex;
                nodes_[static_cast<SizeType>(found)].edgeStart = childStart + match;
                if (pos + match == n)
                {
                    // 后缀恰好在分裂点结束（是已有路径的前缀）：标记为终点即可
                    nodes_[static_cast<SizeType>(splitIndex)].suffixStart = start;
                    suffixNodes_[static_cast<SizeType>(start)] = splitIndex;
                    return;
                }
                const Int32 leaf = static_cast<Int32>(nodes_.size());
                nodes_.push_back(Node());
                nodes_[static_cast<SizeType>(leaf)].parent = splitIndex;
                nodes_[static_cast<SizeType>(leaf)].edgeStart = pos + match;
                nodes_[static_cast<SizeType>(leaf)].edgeEnd = n;
                nodes_[static_cast<SizeType>(leaf)].suffixStart = start;
                nodes_[static_cast<SizeType>(leaf)].depth =
                    nodes_[static_cast<SizeType>(splitIndex)].depth + (n - (pos + match));
                nodes_[static_cast<SizeType>(splitIndex)].children.push_back(leaf);
                suffixNodes_[static_cast<SizeType>(start)] = leaf;
                return;
            }
        }

        /// <summary>定位模式：返回模式终点所在节点索引。</summary>
        /// <param name="pattern">模式串。</param>
        /// <returns>节点索引；未找到返回 -1。</returns>
        [[nodiscard]] Int32 FindNode(StringView pattern) const
        {
            if (pattern.Length() == 0) { return nodes_.empty() ? -1 : 0; }
            Int32 node = 0;
            SizeType pos = 0;
            const SizeType patternLength = pattern.Length();
            while (pos < patternLength)
            {
                Int32 found = -1;
                for (const Int32 child : nodes_[static_cast<SizeType>(node)].children)
                {
                    if (text_.Data()[nodes_[static_cast<SizeType>(child)].edgeStart] ==
                        pattern.Data()[pos])
                    {
                        found = child;
                        break;
                    }
                }
                if (found < 0) { return -1; }
                const Node& child = nodes_[static_cast<SizeType>(found)];
                const Int32 edgeLength = child.edgeEnd - child.edgeStart;
                for (Int32 k = 0; k < edgeLength; ++k)
                {
                    if (pos + static_cast<SizeType>(k) >= pattern.Length())
                    {
                        // 模式在边中间结束：命中该子树
                        return found;
                    }
                    if (text_.Data()[child.edgeStart + k] != pattern.Data()[pos + k])
                    {
                        return -1;
                    }
                }
                pos += static_cast<SizeType>(edgeLength);
                node = found;
            }
            return node;
        }

        /// <summary>被索引的文本。</summary>
        String text_;
        /// <summary>全部节点（索引 0 为根）。</summary>
        std::vector<Node> nodes_;
        /// <summary>每个后缀在树中的终点节点（用于累计叶子数）。</summary>
        std::vector<Int32> suffixNodes_;
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_SUFFIXTREE_H
