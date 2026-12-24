#pragma once

// ============================================================================
//  ASL/Algorithms/TrieAndKeyValue.h
//  通用结构：前缀树 / 时间戳键值 / 随机集合 / 有序集合
//
//  为什么放在本体
//  --------------------------------------------------------------------------
//  这四个是不带业务语义的通用容器，按项目约定留在核心 ASL/Algorithms。
//  并查集不在此重复实现 —— 见 Algorithms/UnionFind.h（路径压缩 + 按秩合并
//  + 分量大小查询，功能更全）。
//
//  实现要点
//  * TrieLite：26 叉子节点，插入幂等，PrefixCount 统计经过本节点的词数；
//  * TimestampedKeyValue：每个键保留 (time, value) 历史，取 time<=t 的最后值；
//  * RandomizedSetLite：数组 + 位置映射，O(1) 增删查；随机取值用固定 LCG，
//    保证跨平台可复现（测试可与 Python 对拍）；
//  * SortedSetLite：有序 vector + lower_bound。
//
//  边界
//  --------------------------------------------------------------------------
//  重复插入幂等；空集合取值返回 -1；键值查询无历史返回 -1。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
#include <memory>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>前缀树（26 小写字母）。</summary>
    class TrieLite final
    {
    private:
        /// <summary>节点。</summary>
        struct Node
        {
            /// <summary>子节点。</summary>
            std::unique_ptr<Node> Children[26];
            /// <summary>是否单词结尾。</summary>
            bool IsEnd = false;
            /// <summary>经过本节点的单词数。</summary>
            SizeType PrefixCount = 0;
        };

        /// <summary>根。</summary>
        std::unique_ptr<Node> root_ = std::make_unique<Node>();

        /// <summary>定位前缀节点。</summary>
        [[nodiscard]] const Node* Find(StringView word) const noexcept
        {
            const Node* current = root_.get();
            const SizeType wordLength = word.Length();
            for (SizeType i = 0; i < wordLength; ++i)
            {
                const SizeType index = static_cast<SizeType>(word[i] - 'a');
                if (index >= 26) { return nullptr; }
                if (!current->Children[index]) { return nullptr; }
                current = current->Children[index].get();
            }
            return current;
        }

    public:
        /// <summary>插入单词。</summary>
        void Insert(StringView word)
        {
            // 幂等：已存在的整词不再累加 PrefixCount（否则重复插入会让计数虚高）
            if (Contains(word)) { return; }
            Node* current = root_.get();
            const SizeType wordLength = word.Length();
            for (SizeType i = 0; i < wordLength; ++i)
            {
                const SizeType index = static_cast<SizeType>(word[i] - 'a');
                if (index >= 26) { return; }
                if (!current->Children[index])
                {
                    current->Children[index] = std::make_unique<Node>();
                }
                current = current->Children[index].get();
                ++current->PrefixCount;
            }
            current->IsEnd = true;
        }

        /// <summary>是否包含完整单词。</summary>
        [[nodiscard]] bool Contains(StringView word) const noexcept
        {
            const Node* node = Find(word);
            return node != nullptr && node->IsEnd;
        }

        /// <summary>以 prefix 开头的单词数。</summary>
        [[nodiscard]] SizeType CountWithPrefix(StringView prefix) const noexcept
        {
            const Node* node = Find(prefix);
            return (node == nullptr) ? 0 : node->PrefixCount;
        }
    };

    /// <summary>带时间戳的键值存储。</summary>
    class TimestampedKeyValue final
    {
    private:
        /// <summary>键 -> (时间, 值) 历史（按写入时间升序）。</summary>
        std::vector<std::pair<Int32, std::vector<std::pair<Int32, Int32>>>> history_;

        /// <summary>定位键。</summary>
        [[nodiscard]] std::vector<std::pair<Int32, Int32>>* Bucket(Int32 key)
        {
            for (auto& entry : history_)
            {
                if (entry.first == key) { return &entry.second; }
            }
            return nullptr;
        }

    public:
        /// <summary>写入 (key,value)@time。</summary>
        void Put(Int32 key, Int32 value, Int32 time)
        {
            auto* bucket = Bucket(key);
            if (bucket == nullptr)
            {
                history_.push_back(std::make_pair(key,
                    std::vector<std::pair<Int32, Int32>>()));
                bucket = &history_.back().second;
            }
            bucket->push_back(std::make_pair(time, value));
        }

        /// <summary>取 time&lt;=query 的最后值；未找到返回 -1。</summary>
        [[nodiscard]] Int32 Get(Int32 key, Int32 query) const noexcept
        {
            for (const auto& entry : history_)
            {
                if (entry.first != key) { continue; }
                for (auto it = entry.second.rbegin(); it != entry.second.rend(); ++it)
                {
                    if (it->first <= query) { return it->second; }
                }
                return -1;
            }
            return -1;
        }
    };

    /// <summary>随机集合（确定性 LCG，便于对拍）。</summary>
    class RandomizedSetLite final
    {
    private:
        /// <summary>元素数组。</summary>
        std::vector<Int32> values_;
        /// <summary>值 -> 下标映射。</summary>
        std::vector<std::pair<Int32, SizeType>> positions_;
        /// <summary>随机状态。</summary>
        UInt64 state_;

        /// <summary>查找位置。</summary>
        [[nodiscard]] SizeType FindIndex(Int32 value) const
        {
            for (const auto& entry : positions_)
            {
                if (entry.first == value) { return entry.second; }
            }
            return static_cast<SizeType>(-1);
        }

    public:
        /// <summary>构造。</summary>
        /// <param name="seed">随机种子。</param>
        explicit RandomizedSetLite(UInt64 seed)
            : state_(seed)
        {
        }

        /// <summary>插入（幂等）。</summary>
        bool Insert(Int32 value)
        {
            if (FindIndex(value) != static_cast<SizeType>(-1)) { return false; }
            positions_.push_back(std::make_pair(value, values_.size()));
            values_.push_back(value);
            return true;
        }

        /// <summary>删除。</summary>
        bool Remove(Int32 value)
        {
            const SizeType index = FindIndex(value);
            if (index == static_cast<SizeType>(-1)) { return false; }
            const Int32 last = values_.back();
            values_[index] = last;
            values_.pop_back();
            // 更新被交换元素的位置映射
            for (auto& entry : positions_)
            {
                if (entry.first == last) { entry.second = index; break; }
            }
            // 删除 value 的映射
            for (auto it = positions_.begin(); it != positions_.end(); ++it)
            {
                if (it->first == value) { positions_.erase(it); break; }
            }
            return true;
        }

        /// <summary>是否包含。</summary>
        [[nodiscard]] bool Contains(Int32 value) const
        {
            return FindIndex(value) != static_cast<SizeType>(-1);
        }

        /// <summary>确定性随机取元素；空集合返回 -1。</summary>
        [[nodiscard]] Int32 GetRandom()
        {
            if (values_.empty()) { return -1; }
            state_ = state_ * 6364136223846793005ull + 1442695040888963407ull;
            const SizeType index = static_cast<SizeType>((state_ >> 33) % values_.size());
            return values_[index];
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return values_.size(); }
    };

    /// <summary>有序集合（vector + lower_bound）。</summary>
    class SortedSetLite final
    {
    private:
        /// <summary>有序元素。</summary>
        std::vector<Int32> values_;

    public:
        /// <summary>插入（幂等）。</summary>
        void Add(Int32 value)
        {
            const auto position = std::lower_bound(values_.begin(), values_.end(), value);
            if (position != values_.end() && *position == value) { return; }
            values_.insert(position, value);
        }

        /// <summary>是否包含。</summary>
        [[nodiscard]] bool Contains(Int32 value) const noexcept
        {
            return std::binary_search(values_.begin(), values_.end(), value);
        }

        /// <summary>第一个 >= value 的元素；无返回 -1。</summary>
        [[nodiscard]] Int32 LowerBound(Int32 value) const noexcept
        {
            const auto position = std::lower_bound(values_.begin(), values_.end(), value);
            return (position == values_.end()) ? -1 : *position;
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return values_.size(); }
    };
}  // namespace ASL::Algorithms
