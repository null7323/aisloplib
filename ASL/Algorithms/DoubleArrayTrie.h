#pragma once

// ============================================================================
//  ASL/Algorithms/DoubleArrayTrie.h
//  双数组 Trie：把前缀树压进 base/check 两个整数数组
//
//  背景
//  --------------------------------------------------------------------------
//  普通 Trie 每个节点都要一张子节点表（指针或 map），节点多时内存开销远大于
//  键本身。双数组 Trie 用两条平行数组表示状态转移：
//      child = base[state] + byte
//      check[child] == state   ⇒ 该转移属于 state
//  构建时按 BFS 给每个节点选一个 base，使它的所有子节点槽位同时空闲；
//  查询是 O(键长) 的纯数组访问，没有指针追逐与哈希。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 键按字节处理（0..255 都可以出现在任意位置，包括 '\0'）；
//  * Build 内部排序并去重，重复键只保留一个；空键合法（根即终态）；
//  * 根状态固定为 1；check[1] 为 -1；base[state] == 0 表示叶节点；
//  * 查询失败（路径断裂或终态标记缺失）返回 false / 空结果，不抛异常；
//  * Enumerate 的 limit 为 0 时按“不限制”处理（返回全部匹配键）。
//
//  复杂度
//  --------------------------------------------------------------------------
//  Build：临时 Trie O(总键长)，双数组分配采用「最小可用 base」线性探测，
//  最坏 O(节点数 × 字符集)，常见字典接近 O(节点数)；
//  Contains / CommonPrefixSearch：O(键长)；
//  Enumerate：O(匹配键的总长 + 每个状态固定 256 次空槽扫描)，用显式栈
//  避免深键递归爆栈。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>双数组前缀树（字节键）。</summary>
    class DoubleArrayTrie final
    {
    public:
        /// <summary>构造 <c>DoubleArrayTrie</c>：按参数初始化实例。</summary>
        DoubleArrayTrie() = default;

        /// <summary>由键集合构建（内部排序去重）。</summary>
        explicit DoubleArrayTrie(const std::vector<std::string>& keys)
        {
            Build(keys);
        }

        /// <summary>重建；重复调用会丢弃旧内容。</summary>
        void Build(const std::vector<std::string>& keys)
        {
            keys_.clear();
            terminal_.clear();
            base_.clear();
            check_.clear();
            count_ = 0;

            keys_ = keys;
            std::sort(keys_.begin(), keys_.end(), ByteLess);
            keys_.erase(std::unique(keys_.begin(), keys_.end()), keys_.end());
            count_ = keys_.size();

            // 1) 临时 Trie（子节点按字节升序，稍后统一排序）。
            std::vector<TempNode> temporary(1);
            for (const std::string& key : keys_)
            {
                SizeType node = 0;
                for (const char character : key)
                {
                    const UInt8 code = static_cast<UInt8>(character);
                    SizeType next = InvalidNode;
                    for (const auto& child : temporary[node].Children)
                    {
                        if (child.first == code)
                        {
                            next = child.second;
                            break;
                        }
                    }
                    if (next == InvalidNode)
                    {
                        next = temporary.size();
                        temporary.push_back(TempNode{});
                        temporary[node].Children.emplace_back(code, next);
                    }
                    node = next;
                }
                temporary[node].Terminal = true;
            }

            // 2) BFS 分配双数组槽位。
            base_.assign(2, 0);
            check_.assign(2, 0);
            terminal_.assign(2, 0);
            check_[1] = -1;  // 根已占用

            std::vector<std::pair<SizeType, SizeType>> queue;  // (临时节点, DA 状态)
            queue.reserve(temporary.size());
            queue.emplace_back(0, 1);
            for (SizeType head = 0; head < queue.size(); ++head)
            {
                const SizeType temporaryNode = queue[head].first;
                const SizeType state = queue[head].second;
                if (temporary[temporaryNode].Terminal)
                {
                    EnsureSlot(state);
                    terminal_[state] = 1;
                }
                auto& children = temporary[temporaryNode].Children;
                if (children.empty())
                {
                    EnsureSlot(state);
                    base_[state] = 0;
                    continue;
                }
                std::sort(children.begin(), children.end(),
                          [](const std::pair<UInt8, SizeType>& left,
                             const std::pair<UInt8, SizeType>& right)
                          {
                              return left.first < right.first;
                          });

                Int32 candidate = 1;
                for (;;)
                {
                    bool available = true;
                    for (const auto& child : children)
                    {
                        const Int32 slot = candidate
                                           + static_cast<Int32>(child.first);
                        if (slot == 1
                            || (static_cast<SizeType>(slot) < check_.size()
                                && check_[static_cast<SizeType>(slot)] != 0))
                        {
                            available = false;
                            break;
                        }
                    }
                    if (available)
                    {
                        break;
                    }
                    ++candidate;
                }
                EnsureSlot(state);
                base_[state] = candidate;
                for (const auto& child : children)
                {
                    const SizeType slot = static_cast<SizeType>(
                        candidate + static_cast<Int32>(child.first));
                    EnsureSlot(slot);
                    check_[slot] = static_cast<Int32>(state);
                    queue.emplace_back(child.second, slot);
                }
            }
        }

        /// <summary>键数量（去重后）。</summary>
        [[nodiscard]] SizeType Size() const noexcept { return count_; }

        /// <summary>双数组实际状态数。</summary>
        [[nodiscard]] SizeType NodeCount() const noexcept { return base_.size(); }

        /// <summary>键是否存在。</summary>
        [[nodiscard]] bool Contains(const std::string& key) const
        {
            const SizeType state = Find(key);
            return state != InvalidNode && terminal_[state] != 0;
        }

        /// <summary>
        /// 键的每个「终态前缀」长度（按从短到长）。例如 "abcd" 在字典含
        /// "a","abc" 时返回 {1,3}。
        /// </summary>
        [[nodiscard]] std::vector<SizeType> CommonPrefixSearch(
            const std::string& key) const
        {
            std::vector<SizeType> lengths;
            if (base_.empty())
            {
                return lengths;
            }
            SizeType state = 1;
            if (terminal_[1] != 0)
            {
                lengths.push_back(0);
            }
            const SizeType keySize = key.size();
            for (SizeType index = 0; index < keySize; ++index)
            {
                const SizeType child = Step(state, static_cast<UInt8>(key[index]));
                if (child == InvalidNode)
                {
                    break;
                }
                state = child;
                if (terminal_[state] != 0)
                {
                    lengths.push_back(index + 1);
                }
            }
            return lengths;
        }

        /// <summary>
        /// 枚举以 prefix 开头的键（升序，limit==0 表示不限）。prefix 本身
        /// 不是字典中的路径时返回空表。
        /// </summary>
        [[nodiscard]] std::vector<std::string> Enumerate(
            const std::string& prefix, SizeType limit = 0) const
        {
            std::vector<std::string> results;
            if (base_.empty())
            {
                return results;
            }
            SizeType state = Find(prefix);
            if (state == InvalidNode)
            {
                return results;
            }

            // 显式栈 DFS：每帧记录状态与下一个待尝试的字节。
            struct Frame final
            {
                SizeType State = 1;
                SizeType NextCode = 0;
            };
            std::vector<Frame> stack;
            stack.reserve(prefix.size() + 8);
            std::string current = prefix;
            stack.push_back(Frame{state, 0});
            if (terminal_[state] != 0)
            {
                results.push_back(current);
                if (limit != 0 && results.size() >= limit)
                {
                    return results;
                }
            }
            while (!stack.empty())
            {
                Frame& frame = stack.back();
                if (frame.NextCode >= 256)
                {
                    stack.pop_back();
                    // 根帧对应 prefix 本身，不需要弹字符；其余帧各对应一个追加字节。
                    if (!stack.empty())
                    {
                        current.pop_back();
                    }
                    continue;
                }
                const UInt8 code = static_cast<UInt8>(frame.NextCode);
                ++frame.NextCode;
                const SizeType child = Step(frame.State, code);
                if (child == InvalidNode)
                {
                    continue;
                }
                current.push_back(static_cast<char>(code));
                if (terminal_[child] != 0)
                {
                    results.push_back(current);
                    if (limit != 0 && results.size() >= limit)
                    {
                        return results;
                    }
                }
                stack.push_back(Frame{child, 0});
            }
            return results;
        }

        /// <summary>全部键（升序）。</summary>
        [[nodiscard]] std::vector<std::string> All() const
        {
            return Enumerate(std::string(), 0);
        }

    private:
        /// <summary>无效节点标记。</summary>
        static constexpr SizeType InvalidNode = static_cast<SizeType>(-1);

        /// <summary>临时 Trie 节点。</summary>
        struct TempNode final
        {
            /// <summary>字段 <c>Children</c>：保存所属类型的状态。</summary>
            std::vector<std::pair<UInt8, SizeType>> Children;
            /// <summary>字段 <c>Terminal</c>：保存所属类型的状态。</summary>
            bool Terminal = false;
        };

        /// <summary>按无符号字节比较（std::string 默认按 char 的符号）。</summary>
        [[nodiscard]] static bool ByteLess(const std::string& left,
                                           const std::string& right) noexcept
        {
            const SizeType common = std::min(left.size(), right.size());
            for (SizeType index = 0; index < common; ++index)
            {
                const UInt8 a = static_cast<UInt8>(left[index]);
                const UInt8 b = static_cast<UInt8>(right[index]);
                if (a != b)
                {
                    return a < b;
                }
            }
            return left.size() < right.size();
        }

        /// <summary>确保数组覆盖 slot。</summary>
        void EnsureSlot(SizeType slot)
        {
            if (slot >= base_.size())
            {
                const SizeType size = slot + 1;
                base_.resize(size, 0);
                check_.resize(size, 0);
                terminal_.resize(size, 0);
            }
        }

        /// <summary>走一步；失败返回 InvalidNode。</summary>
        [[nodiscard]] SizeType Step(SizeType state, UInt8 code) const noexcept
        {
            if (state >= base_.size() || base_[state] == 0)
            {
                return InvalidNode;
            }
            const Int32 child = base_[state] + static_cast<Int32>(code);
            if (child <= 0 || static_cast<SizeType>(child) >= check_.size())
            {
                return InvalidNode;
            }
            if (check_[static_cast<SizeType>(child)] != static_cast<Int32>(state))
            {
                return InvalidNode;
            }
            return static_cast<SizeType>(child);
        }

        /// <summary>走到 key 的终态；失败返回 InvalidNode。</summary>
        [[nodiscard]] SizeType Find(const std::string& key) const noexcept
        {
            if (base_.empty())
            {
                return InvalidNode;
            }
            SizeType state = 1;
            for (const char character : key)
            {
                state = Step(state, static_cast<UInt8>(character));
                if (state == InvalidNode)
                {
                    return InvalidNode;
                }
            }
            return state;
        }

        std::vector<std::string> keys_;
        std::vector<Int32> base_;
        std::vector<Int32> check_;
        std::vector<UInt8> terminal_;
        SizeType count_ = 0;
    };
}  // namespace ASL::Algorithms
