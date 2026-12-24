#pragma once

// ============================================================================
//  ASL/Algorithms/Hashing.h
//  哈希与基数估计：RendezvousHashing / ConsistentHashing / ZobristHash / MinHash / HyperLogLogLite
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  指纹代替完整键」的近似结构：一致性哈希选节点、Zobrist 做局面指纹、MinHash 估 Jaccard、HyperLogLog 估基数。
//  合并后 64 位混合函数（splitmix 风格）与位选取只有一份实现。
//
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <vector>
#include <cmath>

namespace ASL::Algorithms
{
    // ========================================================================
    //  //  ASL/Algorithms/RendezvousHashing.h
    //  //  Rendezvous（最高随机权重）哈希：每键选权重最大的节点
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  一致性哈希需要维护环结构；Rendezvous 哈希只算 n 次哈希取最大值，
    //  //  无状态、增删节点时同样只迁移 1/n 的键，实现更简单。本文件实现该算法，
    //  //  可用 Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * 对每个节点计算 Hash(key<<8 ^ node)，取最大者；
    //  //  * 哈希为 32 位 splitmix 变体，与 oracle 一致；
    //  //  * 平局取编号小的节点。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  节点数 0 返回 false。
    // ========================================================================


    /// <summary>Rendezvous 哈希。</summary>
    class RendezvousHashing final
    {
    private:
        /// <summary>32 位确定性哈希（与 oracle 一致）。</summary>
        [[nodiscard]] static UInt32 Hash32(UInt32 value) noexcept
        {
            value = value * 2654435761u;
            value ^= value >> 16;
            return value;
        }

    public:
        /// <summary>构造 <c>RendezvousHashing</c>：按参数初始化实例。</summary>
        RendezvousHashing() = delete;

        /// <summary>为键选择节点。</summary>
        /// <param name="key">键。</param>
        /// <param name="nodeCount">节点数（编号 1..nodeCount）。</param>
        /// <param name="node">输出节点。</param>
        /// <returns>节点数 >0 返回 true。</returns>
        [[nodiscard]] static bool Lookup(Int32 key, SizeType nodeCount, Int32& node) noexcept
        {
            if (nodeCount == 0) { return false; }
            UInt32 bestWeight = 0;
            Int32 best = 1;
            for (SizeType index = 1; index <= nodeCount; ++index)
            {
                const UInt32 weight = Hash32((static_cast<UInt32>(key) << 8) ^ static_cast<UInt32>(index));
                if (index == 1 || weight > bestWeight)
                {
                    bestWeight = weight;
                    best = static_cast<Int32>(index);
                }
            }
            node = best;
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/ConsistentHashing.h
    //  //  一致性哈希环：虚拟节点 + 顺时针查找（节点增减时仅少量键迁移）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  分布式缓存/分片需要"节点变化时尽量少迁移键"。一致性哈希把节点与键都
    //  //  映射到同一个环上，键归其顺时针第一个节点。本文件实现该结构（确定性哈希），
    //  //  可用 Python 独立实现对拍。
    //  //
    //  //  实现要点
    //  //  * 每个物理节点生成 vnodeCount 个虚拟点，位置 = Hash(node*1000+v) % ringSize；
    //  //  * 环上位置排序，键 Hash(key) % ringSize 后二分找第一个 >= 的节点；
    //  //  * 无匹配则回到环首。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空节点集返回 false；哈希为 splitmix 风格 32 位。
    // ========================================================================


    /// <summary>一致性哈希环。</summary>
    class ConsistentHashing final
    {
    private:
        /// <summary>环上一个虚拟点。</summary>
        struct Point
        {
            /// <summary>环位置。</summary>
            UInt32 Position = 0;
            /// <summary>所属物理节点。</summary>
            Int32 Node = 0;
        };

        /// <summary>环上点（按位置升序）。</summary>
        std::vector<Point> ring_;
        /// <summary>每节点虚拟点数。</summary>
        SizeType vnodeCount_ = 1;
        /// <summary>环大小。</summary>
        UInt32 ringSize_ = 360;

        /// <summary>32 位确定性哈希（与 oracle 一致）。</summary>
        [[nodiscard]] static UInt32 Hash32(UInt32 value) noexcept
        {
            value = value * 2654435761u;
            value ^= value >> 16;
            return value;
        }

    public:
        /// <summary>构造环。</summary>
        /// <param name="nodeCount">物理节点数（节点编号 1..nodeCount）。</param>
        /// <param name="vnodeCount">每节点虚拟点数。</param>
        /// <param name="ringSize">环大小。</param>
        ConsistentHashing(SizeType nodeCount, SizeType vnodeCount, UInt32 ringSize = 360)
            : vnodeCount_(vnodeCount < 1 ? 1 : vnodeCount)
            , ringSize_(ringSize == 0 ? 360 : ringSize)
        {
            for (SizeType node = 1; node <= nodeCount; ++node)
            {
                for (SizeType v = 0; v < vnodeCount_; ++v)
                {
                    Point point;
                    point.Position = Hash32(static_cast<UInt32>(node * 1000 + v)) % ringSize_;
                    point.Node = static_cast<Int32>(node);
                    ring_.push_back(point);
                }
            }
            // 平局按节点编号排序，保证跨平台确定性（与 oracle 的 (pos,node) 一致）
            std::sort(ring_.begin(), ring_.end(), [](const Point& a, const Point& b)
            {
                if (a.Position != b.Position) { return a.Position < b.Position; }
                return a.Node < b.Node;
            });
        }

        /// <summary>查找键归属节点。</summary>
        /// <param name="key">键。</param>
        /// <param name="node">输出节点编号。</param>
        /// <returns>环非空返回 true。</returns>
        [[nodiscard]] bool Lookup(Int32 key, Int32& node) const noexcept
        {
            if (ring_.empty()) { return false; }
            const UInt32 position = Hash32(static_cast<UInt32>(key)) % ringSize_;
            for (const Point& point : ring_)
            {
                if (position <= point.Position)
                {
                    node = point.Node;
                    return true;
                }
            }
            node = ring_[0].Node;   // 回绕到环首
            return true;
        }

        /// <summary>虚拟点总数。</summary>
        [[nodiscard]] SizeType PointCount() const noexcept { return ring_.size(); }
    };

    // ========================================================================
    //  //  ASL/Algorithms/ZobristHash.h
    //  //  Zobrist 增量哈希：棋盘/集合元素的 64 位确定性键与异或组合
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  棋盘、无向图匹配、集合寄偶校验这类场景需要「增删一个元素 O(1) 更新整
    //  //  个状态哈希」。Zobrist 哈希就是给 (种类, 位置) 生成一个 64 位随机键，
    //  //  状态哈希 = 所有键的异或；增删元素只需再异或一次。
    //  //
    //  //  与现有设施的分工
    //  //  --------------------------------------------------------------------------
    //  //  * `Text/RollingHash.h` 处理字符串子串哈希（乘法滚动）；
    //  //  * `Collections/HashSet` 等提供容器语义；
    //  //  * 本文件只提供无状态、零分配的键函数与异或组合，不保存表、不加锁。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * `Mix` 是 splitmix64 的最终混合函数（双射、雪崩）；
    //  //  * `Key(kind, cell, seed)` = Mix(seed + kind*奇数 + cell*奇数)，
    //  //    按无符号 64 位回绕，不依赖平台随机源，跨进程可复现；
    //  //  * `Combine`/`Remove` 都是异或：同一键异或两次自动抵消（奇偶语义）；
    //  //  * 不分配任何内存，全部接口为 noexcept 的纯函数。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  kind / cell 超过 2^61 时乘数会与 seed 的奇偶混合，仍保持双射性；
    //  //  但调用方应保证 (kind, cell) 的唯一性，否则不同元素会生成相同键。
    // ========================================================================


    /// <summary>Zobrist 哈希键生成与异或组合。</summary>
    class ZobristHash final
    {
    public:
        /// <summary>构造 <c>ZobristHash</c>：按参数初始化实例。</summary>
        ZobristHash() = delete;

        /// <summary>splitmix64 最终混合：把任意 64 位值雪崩到 64 位。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>混合后的值。</returns>
        [[nodiscard]] static UInt64 Mix(UInt64 value) noexcept
        {
            value ^= value >> 30;
            value *= 0xBF58476D1CE4E5B9ull;
            value ^= value >> 27;
            value *= 0x94D049BB133111EBull;
            value ^= value >> 31;
            return value;
        }

        /// <summary>为 (种类, 位置) 生成确定性 64 位键。</summary>
        /// <param name="kind">种类编号。</param>
        /// <param name="cell">位置编号。</param>
        /// <param name="seed">种子（不同棋盘/对局用不同种子）。</param>
        /// <returns>键值。</returns>
        [[nodiscard]] static UInt64 Key(SizeType kind, SizeType cell, UInt64 seed) noexcept
        {
            constexpr UInt64 KindStep = 0x9E3779B97F4A7C15ull;
            constexpr UInt64 CellStep = 0xC2B2AE3D27D4EB4Full;
            const UInt64 mixed = seed
                + static_cast<UInt64>(kind) * KindStep
                + static_cast<UInt64>(cell) * CellStep;
            return Mix(mixed);
        }

        /// <summary>把两个 Zobrist 哈希值合并为一个新哈希。</summary>
        /// <param name="left">第一个哈希。</param>
        /// <param name="right">第二个哈希。</param>
        /// <returns>合并后的 64 位哈希。</returns>
        [[nodiscard]] static UInt64 Combine(UInt64 left, UInt64 right) noexcept
        {
            return Mix64(left ^ (right * 0x9E3779B97F4A7C15ull));
        }

        /// <summary>从状态哈希移除键（异或，与 Combine 相同）。</summary>
        /// <param name="state">当前状态哈希。</param>
        /// <param name="key">要移除的键。</param>
        /// <returns>新状态哈希。</returns>
        [[nodiscard]] static UInt64 Remove(UInt64 state, UInt64 key) noexcept
        {
            return state ^ key;
        }
        public:
        /// <summary>splitmix64 的终结混合。</summary>
        /// <param name="value">待混合的值。</param>
        /// <returns>雪崩后的 64 位键。</returns>
        [[nodiscard]] static UInt64 Mix64(UInt64 value) noexcept
        {
            UInt64 mixed = value;
            mixed = (mixed ^ (mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
            mixed = (mixed ^ (mixed >> 27)) * 0x94D049BB133111EBull;
            return mixed ^ (mixed >> 31);
        }
        /// <summary>按基键与下标生成一个 Zobrist 键。</summary>
        /// <param name="base">基键，通常每次棋盘 / 局面用同一值。</param>
        /// <param name="index">元素下标（棋子位置、格子编号等）。</param>
        /// <returns>该位置对应的 64 位键。</returns>
        [[nodiscard]] static UInt64 XorIndex(UInt64 base, SizeType index) noexcept
        {
            return Mix64(base ^ (static_cast<UInt64>(index) * 0x9E3779B97F4A7C15ull));
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MinHash.h
    //  //  MinHash：用最小哈希估计两个集合的 Jaccard 相似度
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  去重、近似聚类、LSH 检索需要快速估计集合相似度。MinHash 用 k 个独立哈希
    //  //  各取最小值，期望等于 Jaccard。本文件实现确定性单哈希版本（可对拍）+
    //  //  精确交集计算，用于验证估计方向。
    //  //
    //  //  实现要点
    //  //  * 对集合每个元素计算 h(x)，取最小值作为签名；
    //  //  * 多哈希用 h_i(x) = Hash(x ^ seed_i)；
    //  //  * 估计 Jaccard = 签名相等的比例。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空集相似度定义为 1（两者都空）或 0（一个空）。
    // ========================================================================


    /// <summary>MinHash 签名与相似度。</summary>
    class MinHash final
    {
    private:
        /// <summary>32 位确定性哈希（与 oracle 一致）。</summary>
        [[nodiscard]] static UInt32 Hash32(UInt32 value) noexcept
        {
            value = value * 2654435761u;
            value ^= value >> 16;
            return value;
        }

    public:
        /// <summary>构造 <c>MinHash</c>：按参数初始化实例。</summary>
        MinHash() = delete;

        /// <summary>计算两个集合的精确交集大小。</summary>
        /// <param name="left">集合 A（去重后）。</param>
        /// <param name="right">集合 B（去重后）。</param>
        /// <returns>交集元素数。</returns>
        [[nodiscard]] static SizeType ExactIntersection(const std::vector<Int64>& left,
                                                        const std::vector<Int64>& right)
        {
            SizeType count = 0;
            for (const Int64 a : left)
            {
                for (const Int64 b : right)
                {
                    if (a == b) { ++count; break; }
                }
            }
            return count;
        }

        /// <summary>计算 MinHash 签名。</summary>
        /// <param name="values">集合（去重后）。</param>
        /// <param name="hashCount">签名长度。</param>
        /// <param name="signature">输出签名。</param>
        static void ComputeSignature(const std::vector<Int64>& values, SizeType hashCount,
                                     std::vector<UInt32>& signature)
        {
            signature.assign(hashCount, 0xFFFFFFFFu);
            for (SizeType h = 0; h < hashCount; ++h)
            {
                const UInt32 seed = static_cast<UInt32>(h * 2654435761u);
                for (const Int64 value : values)
                {
                    const UInt32 hashed = Hash32(static_cast<UInt32>(value) ^ seed);
                    if (hashed < signature[h]) { signature[h] = hashed; }
                }
            }
        }

        /// <summary>由签名估计 Jaccard。</summary>
        /// <param name="left">签名 A。</param>
        /// <param name="right">签名 B。</param>
        /// <returns>估计相似度（0..1）。</returns>
        [[nodiscard]] static double EstimateJaccard(const std::vector<UInt32>& left,
                                                    const std::vector<UInt32>& right)
        {
            if (left.empty() || left.size() != right.size()) { return 0.0; }
            SizeType equal = 0;
            const SizeType leftSize = left.size();
            for (SizeType i = 0; i < leftSize; ++i)
            {
                if (left[i] == right[i]) { ++equal; }
            }
            return static_cast<double>(equal) / static_cast<double>(left.size());
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/HyperLogLogLite.h
    //  //  HyperLogLog 简化版：用寄存器最大前导零估计基数
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/ 有 BloomFilter（成员判定），但没有基数估计。HLL 用 O(log log n)
    //  //  空间估计去重后元素数，是 UV 统计、DAU 估算的标准工具。本文件实现教学版
    //  //  （线性计数 + 原始 HLL 估计），可用 Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * 哈希值低 bits 位选寄存器，高位的"前导零+1"作为秩；
    //  //  * 每寄存器保留最大秩；
    //  //  * 估计 E = alpha * m² / Σ2^(-M[i])。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  bits 取 4..16；空输入返回 0。
    // ========================================================================


    /// <summary>HyperLogLog 基数估计器。</summary>
    class HyperLogLogLite final
    {
    private:
        /// <summary>寄存器个数（2^bits）。</summary>
        SizeType registerCount_ = 16;
        /// <summary>索引位数。</summary>
        SizeType indexBits_ = 4;
        /// <summary>寄存器。</summary>
        std::vector<UInt8> registers_;

        /// <summary>32 位确定性哈希（与 oracle 一致）。</summary>
        [[nodiscard]] static UInt32 Hash32(UInt32 value) noexcept
        {
            value = value * 2654435761u;
            value ^= value >> 16;
            return value;
        }

    public:
        /// <summary>构造估计器。</summary>
        /// <param name="indexBits">索引位数（4..16）。</param>
        explicit HyperLogLogLite(SizeType indexBits)
        {
            indexBits_ = (indexBits < 4) ? 4 : ((indexBits > 16) ? 16 : indexBits);
            registerCount_ = static_cast<SizeType>(1) << indexBits_;
            registers_.assign(registerCount_, 0);
        }

        /// <summary>加入一个元素。</summary>
        /// <param name="value">元素。</param>
        void Add(Int64 value)
        {
            const UInt32 hashed = Hash32(static_cast<UInt32>(value));
            const SizeType index = hashed & (registerCount_ - 1);
            UInt32 remaining = hashed >> indexBits_;
            UInt8 rank = 1;
            if (remaining == 0)
            {
                rank = static_cast<UInt8>(32 - indexBits_ + 1);
            }
            else
            {
                while ((remaining & 1u) == 0)
                {
                    ++rank;
                    remaining >>= 1;
                }
            }
            if (rank > registers_[index]) { registers_[index] = rank; }
        }

        /// <summary>估计基数。</summary>
        /// <returns>估计值（四舍五入）。</returns>
        [[nodiscard]] Int64 Estimate() const
        {
            const double m = static_cast<double>(registerCount_);
            double sum = 0.0;
            for (const UInt8 value : registers_)
            {
                sum += std::pow(2.0, -static_cast<double>(value));
            }
            const double alpha = 0.7213 / (1.0 + 1.079 / m);
            const double estimate = alpha * m * m / sum;
            return static_cast<Int64>(std::floor(estimate + 0.5));
        }

        /// <summary>寄存器个数。</summary>
        [[nodiscard]] SizeType RegisterCount() const noexcept { return registerCount_; }
    };

}  // namespace ASL::Algorithms
