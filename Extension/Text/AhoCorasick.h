#pragma once

// ============================================================================
//  Extension/AhoCorasick.h
//  多模式字符串匹配（Aho-Corasick）
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    Algorithms/Search.h 只有单模式搜索（KMP / Horspool / Rabin-Karp）；
//    Trie.h 只能做前缀查找。要在同一段文本里一次找出成百上千个关键词
//    （敏感词过滤、关键词高亮、日志规则匹配），逐个模式跑一遍是 O(模式数 ×
//    文本长度)，而 Aho-Corasick 是 O(文本长度 + 命中数)。手写最容易错在
//    失败链接（fail link）的 BFS 构造和输出链接没有合并，导致漏报。
//
//  约定
//  --------------------------------------------------------------------------
//    * 按**字节**匹配（UTF-8 中文模式与文本都能正确匹配，偏移也是字节偏移）；
//    * 失败链接采用标准 BFS 构造，并把 fail 节点的输出合并到当前节点，
//      因此一次状态转移可以输出多个模式；
//    * 重复模式在 AddPattern 时拒绝（返回 false），避免同一匹配出现多份；
//    * FindAll 返回全部命中（含重叠），按起点升序、同起点长模式在前；
//    * FindNonOverlapping 从左到右贪心选择，同起点取最长，跳过被覆盖的命中。
//
//  命名空间按功能命名为 ASL::Text，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Text
{
    /// <summary>一次多模式命中。</summary>
    struct AcMatch
    {
        /// <summary>起始字节偏移。</summary>
        SizeType Start = 0;
        /// <summary>模式字节长度。</summary>
        SizeType Length = 0;
        /// <summary>模式在添加顺序中的下标。</summary>
        SizeType PatternIndex = 0;
    };

    /// <summary>多模式匹配自动机。</summary>
    class AhoCorasick final
    {
    private:
        /// <summary>自动机节点。</summary>
        struct Node
        {
            /// <summary>子节点（字节 → 节点下标）。</summary>
            std::vector<std::pair<UInt8, SizeType>> Children;
            /// <summary>失败链接。</summary>
            SizeType Fail = 0;
            /// <summary>以本节点结尾的模式下标（已合并失败链输出）。</summary>
            std::vector<SizeType> Outputs;
        };

        /// <summary>节点集合；下标 0 为根。</summary>
        std::vector<Node> nodes_;
        /// <summary>模式原文。</summary>
        std::vector<std::string> patterns_;
        /// <summary>是否已构建失败链接。</summary>
        bool built_ = false;

        /// <summary>非法下标。</summary>
        static constexpr SizeType Invalid = static_cast<SizeType>(-1);

        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>查找子节点。</summary>
        /// <param name="node">父节点下标。</param>
        /// <param name="c">字节。</param>
        /// <returns>子节点下标；不存在时返回 Invalid。</returns>
        [[nodiscard]] SizeType FindChild(SizeType node, UInt8 c) const
        {
            for (const auto& entry : nodes_[node].Children)
            {
                if (entry.first == c) { return entry.second; }
            }
            return Invalid;
        }

        /// <summary>添加子节点。</summary>
        /// <param name="node">父节点下标。</param>
        /// <param name="c">字节。</param>
        /// <param name="child">子节点下标。</param>
        void AddChild(SizeType node, UInt8 c, SizeType child)
        {
            nodes_[node].Children.emplace_back(c, child);
        }

    public:
        /// <summary>构造空自动机（含根节点）。</summary>
        AhoCorasick() { nodes_.emplace_back(); }

        /// <summary>以一组模式构造并立即构建。</summary>
        /// <param name="patterns">模式列表。</param>
        explicit AhoCorasick(const Collections::List<String>& patterns) : AhoCorasick()
        {
            for (SizeType i = 0; i < patterns.Count(); ++i) { (void)AddPattern(patterns[i]); }
            (void)Build();
        }

        /// <summary>添加一个模式（空串与重复模式拒绝）。</summary>
        /// <param name="pattern">模式文本。</param>
        /// <returns>添加成功时 true。</returns>
        bool AddPattern(const String& pattern)
        {
            const std::string text = ToStd(pattern);
            if (text.empty()) { return false; }
            if (std::find(patterns_.begin(), patterns_.end(), text) != patterns_.end())
            {
                return false;
            }
            SizeType node = 0;
            for (const char c : text)
            {
                const UInt8 byte = static_cast<UInt8>(static_cast<unsigned char>(c));
                const SizeType child = FindChild(node, byte);
                if (child == Invalid)
                {
                    const SizeType next = nodes_.size();
                    nodes_.emplace_back();
                    AddChild(node, byte, next);
                    node = next;
                }
                else { node = child; }
            }
            nodes_[node].Outputs.push_back(patterns_.size());
            patterns_.push_back(text);
            built_ = false;
            return true;
        }

        /// <summary>构建失败链接（添加模式后必须调用）。</summary>
        /// <returns>成功时 true。</returns>
        bool Build()
        {
            if (built_) { return true; }
            for (Node& node : nodes_) { node.Fail = 0; }
            std::vector<SizeType> queue;
            queue.reserve(nodes_.size());
            for (const auto& entry : nodes_[0].Children)
            {
                nodes_[entry.second].Fail = 0;
                queue.push_back(entry.second);
            }
            SizeType head = 0;
            while (head < queue.size())
            {
                const SizeType current = queue[head++];
                for (const auto& entry : nodes_[current].Children)
                {
                    const UInt8 byte = entry.first;
                    const SizeType child = entry.second;
                    SizeType fail = nodes_[current].Fail;
                    SizeType target = Invalid;
                    while (fail != 0)
                    {
                        target = FindChild(fail, byte);
                        if (target != Invalid) { break; }
                        fail = nodes_[fail].Fail;
                    }
                    if (target == Invalid) { target = FindChild(0, byte); }
                    if (target == child) { target = Invalid; }
                    nodes_[child].Fail = target == Invalid ? 0 : target;
                    // 合并失败链输出：一次状态转移可命中多个模式
                    const std::vector<SizeType>& inherited = nodes_[nodes_[child].Fail].Outputs;
                    nodes_[child].Outputs.insert(nodes_[child].Outputs.end(),
                                                 inherited.begin(), inherited.end());
                    queue.push_back(child);
                }
            }
            built_ = true;
            return true;
        }

        /// <summary>是否已构建。</summary>
        /// <returns>已构建时 true。</returns>
        [[nodiscard]] bool IsBuilt() const noexcept { return built_; }

        /// <summary>模式数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType PatternCount() const noexcept
        {
            return static_cast<SizeType>(patterns_.size());
        }

        /// <summary>清空自动机（保留根节点）。</summary>
        void Clear()
        {
            nodes_.clear();
            nodes_.emplace_back();
            patterns_.clear();
            built_ = false;
        }

        /// <summary>找出全部命中（含重叠）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>按起点升序、同起点长模式在前的命中列表。</returns>
        [[nodiscard]] Collections::List<AcMatch> FindAll(const String& text) const
        {
            Collections::List<AcMatch> result;
            if (!built_ || patterns_.empty()) { return result; }
            const std::string source = ToStd(text);
            SizeType state = 0;
            for (SizeType position = 0; position < source.size(); ++position)
            {
                const UInt8 byte = static_cast<UInt8>(
                    static_cast<unsigned char>(source[position]));
                while (state != 0 && FindChild(state, byte) == Invalid)
                {
                    state = nodes_[state].Fail;
                }
                const SizeType next = FindChild(state, byte);
                state = next == Invalid ? 0 : next;
                for (const SizeType index : nodes_[state].Outputs)
                {
                    const SizeType length = patterns_[index].size();
                    AcMatch match;
                    match.Start = position + 1 - length;
                    match.Length = length;
                    match.PatternIndex = index;
                    result.Add(match);
                }
            }
            if (result.Count() > 1)
            {
                result.Sort([](const AcMatch& left, const AcMatch& right)
                {
                    if (left.Start != right.Start) { return left.Start < right.Start; }
                    if (left.Length != right.Length) { return left.Length > right.Length; }
                    return left.PatternIndex < right.PatternIndex;
                });
            }
            return result;
        }

        /// <summary>找出不重叠的命中（同起点取最长）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>从左到右的命中列表。</returns>
        [[nodiscard]] Collections::List<AcMatch> FindNonOverlapping(const String& text) const
        {
            const Collections::List<AcMatch> all = FindAll(text);
            Collections::List<AcMatch> result;
            SizeType covered = 0;
            for (SizeType i = 0; i < all.Count(); ++i)
            {
                if (i == 0 || all[i].Start >= covered)
                {
                    result.Add(all[i]);
                    covered = all[i].Start + all[i].Length;
                }
            }
            return result;
        }

        /// <summary>文本是否包含任一模式。</summary>
        /// <param name="text">文本。</param>
        /// <returns>包含时 true。</returns>
        [[nodiscard]] bool ContainsAny(const String& text) const
        {
            if (!built_ || patterns_.empty()) { return false; }
            const std::string source = ToStd(text);
            SizeType state = 0;
            for (SizeType position = 0; position < source.size(); ++position)
            {
                const UInt8 byte = static_cast<UInt8>(
                    static_cast<unsigned char>(source[position]));
                while (state != 0 && FindChild(state, byte) == Invalid)
                {
                    state = nodes_[state].Fail;
                }
                const SizeType next = FindChild(state, byte);
                state = next == Invalid ? 0 : next;
                if (!nodes_[state].Outputs.empty()) { return true; }
            }
            return false;
        }
    };
}  // namespace ASL::Text
