#pragma once

// ============================================================================
//  ASL/Mathematics/ConsistentHash.h
//  ConsistentHashRing<TNode> —— 带虚拟节点的一致性哈希环
//
//  语义
//  --------------------------------------------------------------------------
//    * 节点与键都映射到 64 位环上，键沿顺时针落到第一个虚拟节点；
//    * 增删节点只影响环上相邻的一小段，缓存/分片重映射量约为 1/N；
//    * 权重通过虚拟节点数量体现（weight=2 的节点约承担两倍键空间）；
//    * 全部哈希确定性、无随机数，跨进程 / 重启后分布一致。
//
//  键的来源
//  --------------------------------------------------------------------------
//    TryGetNode(UInt64 hash, ...) 直接使用调用方算好的哈希；
//    TryGetNodeFor(key, ...) 用 ConsistentHashKey<T> 计算，默认支持整数、
//    有 GetHashCode() 的类型（如 ASL::String）、std::string 与任意
//    ASL::Hash<T> 可处理的类型；用户可特化 ConsistentHashKey 覆盖。
// ============================================================================

#include "../Core/Hash.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <cstring>
#include <type_traits>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>一致性哈希环的默认键哈希器。</summary>
    /// <typeparam name="T">键类型。</typeparam>
    template <typename T>
    struct ConsistentHashKey
    {
        /// <summary>计算键的 64 位哈希。</summary>
        /// <param name="value">键。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] UInt64 operator()(const T& value) const noexcept
        {
            if constexpr (std::is_integral_v<T>)
            {
                return static_cast<UInt64>(value);
            }
            else if constexpr (requires { value.GetHashCode(); })
            {
                return static_cast<UInt64>(value.GetHashCode());
            }
            else
            {
                return static_cast<UInt64>(ASL::Hash<T>{}(value));
            }
        }
    };

    /// <summary>带虚拟节点的一致性哈希环。</summary>
    /// <typeparam name="TNode">节点类型，需要可拷贝且支持 == 比较。</typeparam>
    /// <typeparam name="TKeyHash">键哈希函数对象。</typeparam>
    template <typename TNode, typename TKeyHash = ConsistentHashKey<TNode>>
    class ConsistentHashRing final
    {
    private:
        /// <summary>环上的虚拟节点。</summary>
        struct Entry
        {
            /// <summary>环上位置。</summary>
            UInt64 Point = 0;
            /// <summary>所属真实节点下标。</summary>
            SizeType NodeIndex = 0;
        };

        /// <summary>真实节点列表。</summary>
        std::vector<TNode> nodes_;
        /// <summary>按 Point 升序排列的虚拟节点。</summary>
        std::vector<Entry> ring_;
        /// <summary>每个权重单位的虚拟节点数。</summary>
        SizeType replicas_ = 0;

        /// <summary>二分查找某个环上位置是否已存在。</summary>
        /// <param name="point">环上位置。</param>
        /// <returns>是否存在。</returns>
        [[nodiscard]] bool HasPoint(UInt64 point) const noexcept
        {
            const auto it = std::lower_bound(
                ring_.begin(), ring_.end(), point,
                [](const Entry& entry, UInt64 value) { return entry.Point < value; });
            return it != ring_.end() && it->Point == point;
        }

        /// <summary>计算节点与虚拟节点编号对应的环上位置。</summary>
        /// <param name="nodeKey">节点标识哈希。</param>
        /// <param name="replica">虚拟节点编号。</param>
        /// <returns>环上位置。</returns>
        [[nodiscard]] UInt64 VirtualPoint(UInt64 nodeKey, SizeType replica) const noexcept
        {
            UInt64 material[2] = {nodeKey, static_cast<UInt64>(replica)};
            UInt64 point = ASL::Hashing::HashBytes(material, sizeof(material), nodeKey);
            // 线性探测保证终止（环大小远小于 2^64），且探测过程完全确定
            while (HasPoint(point)) { ++point; }
            return point;
        }

        /// <summary>按环上位置找真实节点。</summary>
        /// <param name="point">环上位置。</param>
        /// <returns>真实节点下标。</returns>
        [[nodiscard]] SizeType OwnerOf(UInt64 point) const
        {
            if (ring_.empty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("ConsistentHashRing has no nodes");
            }
            const auto it = std::lower_bound(
                ring_.begin(), ring_.end(), point,
                [](const Entry& entry, UInt64 value) { return entry.Point < value; });
            const SizeType index = it == ring_.end() ? 0u :
                                   static_cast<SizeType>(it - ring_.begin());
            return ring_[index].NodeIndex;
        }

        /// <summary>重建环（节点下标变化后保持确定性）。</summary>
        void Rebuild()
        {
            ring_.clear();
            for (SizeType i = 0; i < nodes_.size(); ++i)
            {
                AddPoints(i);
            }
        }

        /// <summary>为某个真实节点生成虚拟节点。</summary>
        /// <param name="nodeIndex">真实节点下标。</param>
        void AddPoints(SizeType nodeIndex)
        {
            const UInt64 nodeKey = static_cast<UInt64>(TKeyHash{}(nodes_[nodeIndex]));
            for (SizeType replica = 0; replica < replicas_; ++replica)
            {
                const UInt64 point = VirtualPoint(nodeKey, replica);
                Entry entry;
                entry.Point = point;
                entry.NodeIndex = nodeIndex;
                const auto it = std::lower_bound(
                    ring_.begin(), ring_.end(), point,
                    [](const Entry& left, UInt64 value) { return left.Point < value; });
                ring_.insert(it, entry);
            }
        }

    public:
        /// <summary>按每个节点的虚拟节点数构造。</summary>
        /// <param name="replicas">虚拟节点数，至少 1。</param>
        explicit ConsistentHashRing(SizeType replicas = 128) : replicas_(replicas)
        {
            if (replicas == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("replicas");
            }
        }

        /// <summary>真实节点个数。</summary>
        /// <returns>节点数。</returns>
        [[nodiscard]] SizeType NodeCount() const noexcept { return nodes_.size(); }

        /// <summary>环上虚拟节点总数。</summary>
        /// <returns>虚拟节点数。</returns>
        [[nodiscard]] SizeType VirtualNodeCount() const noexcept { return ring_.size(); }

        /// <summary>每个节点的虚拟节点数。</summary>
        /// <returns>副本数。</returns>
        [[nodiscard]] SizeType Replicas() const noexcept { return replicas_; }

        /// <summary>读取真实节点。</summary>
        /// <param name="index">节点下标。</param>
        /// <returns>节点值。</returns>
        [[nodiscard]] const TNode& NodeAt(SizeType index) const
        {
            if (index >= nodes_.size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            return nodes_[index];
        }

        /// <summary>新增节点（已存在时不做任何事）。</summary>
        /// <param name="node">节点值。</param>
        /// <returns>确实新增时 true。</returns>
        bool AddNode(const TNode& node)
        {
            for (const TNode& existing : nodes_)
            {
                if (existing == node) { return false; }
            }
            nodes_.push_back(node);
            Rebuild();
            return true;
        }

        /// <summary>移除节点。</summary>
        /// <param name="node">节点值。</param>
        /// <returns>确实移除时 true。</returns>
        bool RemoveNode(const TNode& node)
        {
            SizeType found = nodes_.size();
            for (SizeType i = 0; i < nodes_.size(); ++i)
            {
                if (nodes_[i] == node) { found = i; break; }
            }
            if (found == nodes_.size()) { return false; }
            nodes_.erase(nodes_.begin() + static_cast<std::ptrdiff_t>(found));
            Rebuild();
            return true;
        }

        /// <summary>按已计算的哈希取节点。</summary>
        /// <param name="hash">键的 64 位哈希。</param>
        /// <param name="node">节点输出。</param>
        /// <returns>环非空时 true。</returns>
        [[nodiscard]] bool TryGetNode(UInt64 hash, TNode& node) const
        {
            if (ring_.empty()) { return false; }
            node = nodes_[OwnerOf(hash)];
            return true;
        }

        /// <summary>按键值取节点。</summary>
        /// <typeparam name="TKey">键类型。</typeparam>
        /// <param name="key">键。</param>
        /// <param name="node">节点输出。</param>
        /// <returns>环非空时 true。</returns>
        template <typename TKey>
        [[nodiscard]] bool TryGetNodeFor(const TKey& key, TNode& node) const
        {
            return TryGetNode(static_cast<UInt64>(ConsistentHashKey<TKey>{}(key)), node);
        }

        /// <summary>按已计算的哈希取节点下标；环空时抛异常。</summary>
        /// <param name="hash">键的 64 位哈希。</param>
        /// <returns>节点下标。</returns>
        [[nodiscard]] SizeType GetNodeIndex(UInt64 hash) const
        {
            return OwnerOf(hash);
        }

        /// <summary>清空所有节点。</summary>
        void Clear() noexcept
        {
            nodes_.clear();
            ring_.clear();
        }
    };
}
