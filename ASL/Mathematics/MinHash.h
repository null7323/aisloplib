#pragma once

// ============================================================================
//  ASL/Mathematics/MinHash.h
//  MinHash —— Jaccard 相似度与包含度的无偏估计（Broder 1997）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  精确计算两个集合的 Jaccard 相似度需要物化 A∪B，空间与 |A∪B| 成正比；
//  当集合来自大规模流式数据时无法承受。MinHash 只保留 k 个定长摘要，
//  空间 O(k) 与集合大小无关，且摘要可合并（Merge），适合分布式预聚合。
//
//  数学依据
//  --------------------------------------------------------------------------
//  取一族把元素均匀映射到全序域的哈希函数 h_0..h_{k-1}，定义
//      minA[i] = min_{a∈A} h_i(a),   minB[i] = min_{b∈B} h_i(b)。
//  对任意 i，minA[i] == minB[i] 当且仅当 A∪B 在 h_i 下的最小元素落在 A∩B，
//  故 P[minA[i] == minB[i]] = |A∩B| / |A∪B| = J(A,B)。
//  k 个独立哈希给出 k 次伯努利试验，均值即 J 的无偏估计。
//  这既是 Broder (1997) 的原始 Min-wise Independent Permutations 结论，
//  也是《Mining of Massive Datasets》(MMDS) Ch.3 的 "Minhashing" 一节。
//
//  包容度 |A∩B|/|A| 由条件概率得到（MMDS Ch.3 习题的常规做法）：
//      minA[i] <= minB[i]  <=>  A∪B 的最小元素落在 A 中；
//  在其中再要求 minA[i] == minB[i]（即落在 A∩B），故
//      P[minA==minB] / P[minA<=minB] = (|A∩B|/|A∪B|) / (|A|/|A∪B|) = |A∩B|/|A|。
//
//  确定性
//  --------------------------------------------------------------------------
//  基值由 ASL::Hash<T> 给出，第 i 个哈希用 splitmix64 风格 Mix64 混合
//  (基值 + i*GOLDEN) 派生；GOLDEN = 2^64/φ 的连乘使 i*GOLDEN 在 64 位域上
//  近均匀铺开（Fibonacci 散列），再经 Mix64 雪崩后近似独立。
//  无随机数、无进程内状态：同 item + 同 seed 必得同结果，可跨进程快照比对。
// ============================================================================

#include "../Core/Hash.h"
#include "../Core/Types.h"

#include <cstdint>
#include <limits>
#include <vector>

namespace ASL::Mathematics
{
    namespace Implementation
    {
        /// <summary>
        /// 由已混入 seed 的基值派生第 index 个 64 位 MinHash 值。
        /// 为什么用 i*GOLDEN：相邻 index 的乘积在模 2^64 下近似等距分布，
        /// 避免 i 的低位相关；Mix64 再消除乘法的线性结构，使 k 个哈希近似独立。
        /// 依据：Broder (1997) 要求哈希族 min-wise 独立；MMDS Ch.3 用 k 个
        /// 独立置换实现之，这里用整数域上的确定性混合替代随机置换。
        /// </summary>
        /// <param name="seededBase">已混入 seed 的 item 基哈希。</param>
        /// <param name="index">哈希函数序号，范围 [0, k)。</param>
        /// <returns>第 index 个哈希值，均匀分布于 UInt64 全域。</returns>
        [[nodiscard]] inline UInt64 DeriveMinHash(UInt64 seededBase, UInt32 index) noexcept
        {
            return ASL::Implementation::Mix64(
                seededBase + static_cast<UInt64>(index) * ASL::GoldenRatio64);
        }
    }

    /// <summary>
    /// MinHash 摘要：以 O(k) 空间估计集合间的 Jaccard 相似度与包含度。
    /// k 个位置各维护一个最小值；每个 item 都会更新全部 k 个位置，
    /// 因此「空」由内部标志判定，而不是把哨兵值 MAX 当作真实哈希
    /// （理论上真实哈希也可能等于 MAX，用标志可避免误判为空）。
    /// 结构参数（k / seed）相同的实例才可互相 Merge 与比较。
    /// </summary>
    /// <typeparam name="T">
    /// 元素类型，必须由 ASL::Hash&lt;T&gt; 支持。库内已提供整数、浮点、指针、
    /// std::string / string_view、const char* 等，以及可自行特化的扩展点。
    /// </typeparam>
    template <typename T>
    class MinHash final
    {
    private:
        /// <summary>k 个哈希函数各自的最小值，MAX 表示该位置尚未观测到元素。</summary>
        std::vector<UInt64> minimums_;
        /// <summary>seed 经 Mix64 后的值；与基值异或后再派生哈希族。</summary>
        UInt64 seedMix_ = 0;
        /// <summary>是否尚未加入任何元素（GetHash 恰为 MAX 时仍为 false）。</summary>
        bool empty_ = true;

    public:
        /// <summary>
        /// 构造空摘要。
        /// k=0 没有估计意义且会导致除零，因此静默提升到 1；
        /// 这比抛异常更适合流式管线中的默认构造场景。
        /// k 越大估计方差越小（标准差约 1/sqrt(k)），默认 128 给出约 9% 的 1σ。
        /// </summary>
        /// <param name="numHashes">哈希函数个数 k。</param>
        /// <param name="seed">种子，决定整族哈希；同 item + 同 seed 必得同结果。</param>
        explicit MinHash(UInt32 numHashes = 128, UInt32 seed = 0x9E3779B9u)
            : minimums_(numHashes == 0u ? 1u : numHashes,
                        std::numeric_limits<UInt64>::max()),
              seedMix_(ASL::Implementation::Mix64(static_cast<UInt64>(seed)))
        {
        }

        /// <summary>
        /// 加入一个元素：更新全部 k 个位置的最小值。
        /// 为什么重复加入同一元素结果不变：min 是幂等的，
        /// 这正是 MinHash 可用于集合（而非多重集）的原因，也是 Merge 可交换的前提。
        /// </summary>
        /// <param name="item">待加入元素。</param>
        void Add(const T& item)
        {
            const UInt64 base = static_cast<UInt64>(ASL::Hash<T>{}(item));
            // 混入 seed：保留 ASL::Hash<T> 的确定性，又让不同 seed 得到互不相关的哈希族
            const UInt64 seeded = ASL::Implementation::Mix64(base ^ seedMix_);
            for (UInt32 i = 0; i < static_cast<UInt32>(minimums_.size()); ++i)
            {
                const UInt64 value = Implementation::DeriveMinHash(seeded, i);
                if (value < minimums_[i])
                {
                    minimums_[i] = value;
                }
            }
            empty_ = false;
        }

        /// <summary>
        /// 逐位置取 min 合并另一摘要，等价于把 other 的全部元素依次 Add 到本摘要。
        /// 依据 MMDS Ch.3：min 操作可结合、可交换，因此适合 MapReduce 式分片预聚合。
        /// 若两者 k 不同，仅合并较短前缀（不同 k 的摘要在数学上不可比，
        /// 这里做防御性截断而不抛异常）；空 other 不改变本摘要。
        /// </summary>
        /// <param name="other">另一摘要，要求结构参数一致。</param>
        void Merge(const MinHash& other)
        {
            if (other.empty_)
            {
                return;
            }
            const SizeType count = minimums_.size() < other.minimums_.size()
                                       ? minimums_.size() : other.minimums_.size();
            for (SizeType i = 0; i < count; ++i)
            {
                if (other.minimums_[i] < minimums_[i])
                {
                    minimums_[i] = other.minimums_[i];
                }
            }
            empty_ = false;
        }

        /// <summary>
        /// 估计 Jaccard 相似度 |A∩B|/|A∪B|。
        /// 为什么是 count/k：每个位置相等的概率正是 J(A,B)（Broder 1997），
        /// 故 k 个指示变量的平均值是 J 的无偏估计，标准差约 1/sqrt(k)。
        /// 任一集合为空时按定义返回 0（避免两空集全部「相等」得到 1 的假象）。
        /// </summary>
        /// <param name="other">另一摘要。</param>
        /// <returns>[0,1] 内的 Jaccard 估计；空集返回 0。</returns>
        [[nodiscard]] Float64 EstimateJaccard(const MinHash& other) const
        {
            if (empty_ || other.empty_)
            {
                return 0.0;
            }
            const SizeType count = minimums_.size() < other.minimums_.size()
                                       ? minimums_.size() : other.minimums_.size();
            UInt32 equal = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (minimums_[i] == other.minimums_[i])
                {
                    ++equal;
                }
            }
            return static_cast<Float64>(equal) / static_cast<Float64>(count);
        }

        /// <summary>
        /// 估计本摘要对 other 的包含度 |A∩B|/|A|（A 为 *this）。
        /// 为什么用 count(相等)/count(minA&lt;=minB)：minA&lt;=minB 表示 A∪B 的
        /// 最小元素落在 A 中（概率 |A|/|A∪B|）；其中相等者落在 A∩B
        /// （概率 |A∩B|/|A∪B|）。两者相除消去 |A∪B| 得 |A∩B|/|A|。
        /// 若没有位置满足 minA&lt;=minB（例如 B 真包含 A 且采样偏差），返回 0。
        /// </summary>
        /// <param name="other">另一摘要 B。</param>
        /// <returns>[0,1] 内的包含度估计；空集返回 0。</returns>
        [[nodiscard]] Float64 EstimateContainment(const MinHash& other) const
        {
            if (empty_ || other.empty_)
            {
                return 0.0;
            }
            const SizeType count = minimums_.size() < other.minimums_.size()
                                       ? minimums_.size() : other.minimums_.size();
            UInt32 equal = 0;
            UInt32 dominated = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (minimums_[i] <= other.minimums_[i])
                {
                    ++dominated;
                    if (minimums_[i] == other.minimums_[i])
                    {
                        ++equal;
                    }
                }
            }
            return dominated == 0u ? 0.0
                                   : static_cast<Float64>(equal) / static_cast<Float64>(dominated);
        }

        /// <summary>
        /// 返回哈希函数个数 k。构造时 k=0 会被提升到 1，故恒 >= 1。
        /// </summary>
        /// <returns>位置数 k。</returns>
        [[nodiscard]] UInt32 HashCount() const noexcept
        {
            return static_cast<UInt32>(minimums_.size());
        }

        /// <summary>
        /// 是否尚未加入任何元素。独立于哨兵值判定，避免哈希恰为 MAX 的误判。
        /// </summary>
        /// <returns>空摘要返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return empty_;
        }

        /// <summary>读取第 index 个位置上的最小哈希值。</summary>
        /// <param name="index">位置下标，必须小于 <see cref="HashCount"/>。</param>
        /// <returns>该位置的最小哈希值；越界时返回 0。</returns>
        /// <remarks>
        /// 分带式 LSH（见 `Algorithms/LocalitySensitive.h`）需要逐位置读取签名才能
        /// 计算每个 band 的键，所以这里必须有一个只读访问器 —— 否则调用方只能
        /// 通过 `EstimateJaccard` 拿到相似度，拿不到签名本身。
        /// 该函数只读，不改变摘要状态。
        /// </remarks>
        [[nodiscard]] UInt64 ValueAt(SizeType index) const noexcept
        {
            return index < minimums_.size() ? minimums_[index] : 0ull;
        }
    };
}
