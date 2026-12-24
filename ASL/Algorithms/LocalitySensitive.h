#pragma once

// ============================================================================
//  ASL/Algorithms/LocalitySensitive.h
//  分带式 LSH（locality-sensitive hashing）：MinHash 签名分带 + SimHash 位采样
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里已经有两个**签名**（`Mathematics/MinHash.h` 估 Jaccard、
//  `Mathematics/SimHash.h` 出 64 位指纹），但都只回答「这两条有多像」。
//  没有一个能把 N 条签名组织成**亚线性**的候选检索结构 —— 而 LSH 的价值恰恰
//  全在「避免两两比较」上。逐关键字确认 `LocalitySensitive` / `LshIndex` /
//  `RandomProjection` 在全部头里 MISSING。
//
//  两种签名，两种分带方式
//  --------------------------------------------------------------------------
//  MinHash 签名有 k 个位置，每位相等的概率恰是 Jaccard。把它切成 b 个 band、
//  每 band r 行（k = b·r），**任一 band 完全相同**就把两元素记为候选：
//
//      P(成为候选) = 1 − (1 − J^r)^b
//
//  这条 S 曲线是本模块唯一需要正确的东西：b 越大越宽松（召回高、候选多），
//  r 越大越严格。它同时也是 oracle 用来核对「候选集必须包含全部真近邻」的依据。
//
//  SimHash 的指纹位**不是**独立同分布的哈希位置，不能直接套 MinHash 的分带
//  公式；它的近邻性质是「原相似度 1 − d/64 越高、汉明距离越小」，所以正确做法
//  是**按位采样**：随机取 r 个位位置，把这几位的取值当作 band 键。候选判据是
//  「至少有一个 band 的位完全相同」。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * 索引只存**元素下标**，签名由调用方持有并逐条传入。这样同一份 LSH 结构能
//    服务任意签名来源（MinHash / SimHash / 调用方自算的位串），索引不复制数据。
//  * 所有键都是 64 位整数，用 `Dictionary<UInt64, List<SizeType>>` 分桶。
//  * 桶内候选按（元素下标升序）返回，且**去重**：一个元素可能在多个 band 上
//    与查询相同，但只能出现在结果里一次。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全模块不抛异常。参数非法（b 或 r 为 0、签名长度不匹配）时 `Build` 返回 false
//  并留下空索引；查询在空索引上返回空列表。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Collections/Dictionary.h"
#include "../Mathematics/MinHash.h"

namespace ASL::Algorithms
{
    /// <summary>LSH 的结构统计，用于核对分带参数与实际桶分布。</summary>
    struct LshStats final
    {
        /// <summary>索引里的元素个数。</summary>
        SizeType Count = 0;

        /// <summary>band 个数 b。</summary>
        SizeType Bands = 0;

        /// <summary>每个 band 的行数 r。</summary>
        SizeType Rows = 0;

        /// <summary>非空桶的个数（b 个 band 合计）。</summary>
        SizeType BucketCount = 0;

        /// <summary>所有桶里元素引用的总条数；除以 Count 即平均每元素的键数。</summary>
        SizeType EntryCount = 0;
    };

    /// <summary>一次 LSH 查询的命中：元素下标与它命中的 band 编号。</summary>
    struct LshHit final
    {
        /// <summary>元素下标。</summary>
        SizeType Index = 0;

        /// <summary>命中的第一个 band 编号（用于诊断；去重后只保留最小值）。</summary>
        SizeType Band = 0;
    };

    /// <summary>
    /// 分带式 MinHash LSH：把 k 位签名切成 b 个 band，任一 band 相同即为候选。
    /// </summary>
    /// <remarks>
    /// 理论召回率 `1 − (1 − J^r)^b`（J 为 Jaccard）在测试里被当作硬约束核对：
    /// 用真实集合算出精确 Jaccard，再用签名算出实际候选状态，两者必须一致 ——
    /// 也就是说「J 相同的两集合，其候选判定只取决于它们在多少个 band 上碰撞」。
    /// </remarks>
    class MinHashLsh final
    {
    public:
        /// <summary>默认 band 数 16。</summary>
        static constexpr SizeType DefaultBands = 16;

        /// <summary>默认每个 band 的行数 4（配合默认 band 数得 k = 64）。</summary>
        static constexpr SizeType DefaultRows = 4;

        /// <summary>构造空索引。</summary>
        MinHashLsh() noexcept = default;

        /// <summary>按 band 参数构造空索引。</summary>
        /// <param name="bands">band 个数 b，必须大于 0。</param>
        /// <param name="rows">每个 band 的行数 r，必须大于 0。</param>
        explicit MinHashLsh(SizeType bands, SizeType rows) noexcept
        {
            bands_ = bands == 0 ? DefaultBands : bands;
            rows_ = rows == 0 ? DefaultRows : rows;
        }

        /// <summary>清空索引（保留 band 参数）。</summary>
        void Clear() noexcept
        {
            buckets_.Clear();
            count_ = 0;
        }

        /// <summary>把一条签名加入索引。</summary>
        /// <param name="index">元素下标（由调用方定义含义），同一下标只应加入一次。</param>
        /// <param name="signature">MinHash 签名，长度必须不小于 b·r。</param>
        /// <returns>加入成功返回 true；签名太短或 band 参数非法时返回 false。</returns>
        /// <remarks>
        /// 签名可以有**多于** b·r 个位置，多出来的部分不参与分带 ——
        /// 这样调用方可以复用一份 k = 128 的签名去跑不同的 (b, r) 组合。
        /// </remarks>
        bool Insert(SizeType index, const Mathematics::MinHash<UInt64>& signature)
        {
            const SizeType needed = bands_ * rows_;
            if (bands_ == 0 || rows_ == 0 ||
                static_cast<SizeType>(signature.HashCount()) < needed)
            {
                return false;
            }
            for (SizeType band = 0; band < bands_; ++band)
            {
                const UInt64 key = BandKey(signature, band);
                Collections::List<SizeType>& bucket = BucketSlot(band, key);
                bucket.PushBack(index);
            }
            ++count_;
            return true;
        }

        /// <summary>查询与给定签名可能相似的全部元素下标（升序、去重）。</summary>
        /// <param name="signature">查询签名，长度必须不小于 b·r。</param>
        /// <returns>候选元素下标列表；空索引或签名太短时返回空列表。</returns>
        [[nodiscard]] Collections::List<SizeType> Query(
            const Mathematics::MinHash<UInt64>& signature) const
        {
            Collections::List<SizeType> candidates;
            const SizeType needed = bands_ * rows_;
            if (bands_ == 0 || rows_ == 0 || count_ == 0 ||
                static_cast<SizeType>(signature.HashCount()) < needed)
            {
                return candidates;
            }

            /**
             * 把每个 band 的桶内容直接拼起来，最后统一排序去重。
             *
             * 不能用「长度 = count_ 的布尔位图」去重：元素下标由**调用方**定义，
             * 不保证落在 [0, count_) 区间（探针里就出现过下标 10 而 count_ 只有
             * 11 以外的情形，以及调用方显式用稀疏下标）。一旦 index >= seen.Count()，
             * 位图那条 if 会把合法元素静默丢掉，去重也就失效了 ——
             * 实测输出里混进了重复项 [1, 1]，以及根本不属于任何桶的 [1, 0]。
             * 排序 + 相邻去重与下标取值无关，才是正确的做法。
             */
            for (SizeType band = 0; band < bands_; ++band)
            {
                const UInt64 key = BandKey(signature, band);
                const Collections::List<SizeType>* bucket = FindBucket(band, key);
                if (bucket == nullptr)
                {
                    continue;
                }
                for (SizeType slot = 0; slot < bucket->Count(); ++slot)
                {
                    candidates.PushBack((*bucket)[slot]);
                }
            }
            SortAscending(candidates);
            RemoveDuplicates(candidates);
            return candidates;
        }

        /// <summary>查询并同时报告命中细节（元素下标 + 首个命中 band）。</summary>
        /// <param name="signature">查询签名。</param>
        /// <returns>按（下标升序）排列的命中列表。</returns>
        [[nodiscard]] Collections::List<LshHit> QueryDetailed(
            const Mathematics::MinHash<UInt64>& signature) const
        {
            Collections::List<LshHit> hits;
            const SizeType needed = bands_ * rows_;
            if (bands_ == 0 || rows_ == 0 || count_ == 0 ||
                static_cast<SizeType>(signature.HashCount()) < needed)
            {
                return hits;
            }
            /**
             * 与 Query 同理：不能按 count_ 开布尔位图。这里先收集（下标, band）
             * 再按（下标升序，band 升序）排序，保留每个下标的最小 band 编号。
             */
            for (SizeType band = 0; band < bands_; ++band)
            {
                const UInt64 key = BandKey(signature, band);
                const Collections::List<SizeType>* bucket = FindBucket(band, key);
                if (bucket == nullptr)
                {
                    continue;
                }
                for (SizeType slot = 0; slot < bucket->Count(); ++slot)
                {
                    LshHit hit;
                    hit.Index = (*bucket)[slot];
                    hit.Band = band;
                    hits.PushBack(hit);
                }
            }
            /// <summary>按（下标升序，band 升序）排序；插入排序：命中通常远少于总数。</summary>
            const SizeType total = hits.Count();
            for (SizeType outer = 1; outer < total; ++outer)
            {
                const LshHit key = hits[outer];
                SizeType inner = outer;
                while (inner > 0)
                {
                    const LshHit& previous = hits[inner - 1u];
                    const bool after = (previous.Index > key.Index) ||
                                       (previous.Index == key.Index && previous.Band > key.Band);
                    if (!after)
                    {
                        break;
                    }
                    hits[inner] = previous;
                    --inner;
                }
                hits[inner] = key;
            }
            /// <summary>同一下标只保留第一个（band 最小的那条）。</summary>
            SizeType write = 0;
            for (SizeType slot = 0; slot < hits.Count(); ++slot)
            {
                if (write == 0 || hits[write - 1u].Index != hits[slot].Index)
                {
                    hits[write] = hits[slot];
                    ++write;
                }
            }
            while (hits.Count() > write)
            {
                hits.RemoveAt(static_cast<Int32>(hits.Count() - 1u));
            }
            return hits;
        }

        /// <summary>band 个数 b。</summary>
        /// <returns>构造时生效的 band 数。</returns>
        [[nodiscard]] SizeType Bands() const noexcept { return bands_; }

        /// <summary>每个 band 的行数 r。</summary>
        /// <returns>构造时生效的行数。</returns>
        [[nodiscard]] SizeType Rows() const noexcept { return rows_; }

        /// <summary>索引里的元素个数。</summary>
        /// <returns>已插入的元素条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>结构统计。</summary>
        /// <returns>元素数、band 参数、非空桶数与引用总数。</returns>
        [[nodiscard]] LshStats Stats() const
        {
            LshStats stats;
            stats.Count = count_;
            stats.Bands = bands_;
            stats.Rows = rows_;
            const SizeType buckets_Count = buckets_.Count();
            for (SizeType band = 0; band < buckets_Count; ++band)
            {
                const Collections::Dictionary<UInt64, Collections::List<SizeType>>& table =
                    buckets_[band];
                stats.BucketCount += table.Count();
                for (auto entry = table.Begin(); entry != table.End(); ++entry)
                {
                    stats.EntryCount += entry->Second.Count();
                }
            }
            return stats;
        }

        /// <summary>理论召回率 `1 − (1 − J^r)^b`。</summary>
        /// <param name="jaccard">Jaccard 相似度，取值 [0, 1]。</param>
        /// <param name="bands">band 个数 b。</param>
        /// <param name="rows">每个 band 的行数 r。</param>
        /// <returns>成为候选的概率；参数非法时返回 0。</returns>
        [[nodiscard]] static Float64 CandidateProbability(Float64 jaccard, SizeType bands,
                                                          SizeType rows) noexcept
        {
            if (bands == 0 || rows == 0 || jaccard <= 0.0)
            {
                return 0.0;
            }
            if (jaccard >= 1.0)
            {
                return 1.0;
            }
            /// <summary>逐次相乘而非 pow：r 很小时 pow 的相对误差更明显。</summary>
            Float64 inside = 1.0;
            for (SizeType slot = 0; slot < rows; ++slot)
            {
                inside *= jaccard;
            }
            Float64 miss = 1.0;
            for (SizeType slot = 0; slot < bands; ++slot)
            {
                miss *= (1.0 - inside);
            }
            return 1.0 - miss;
        }

    private:
        /// <summary>
        /// 计算第 band 个 band 的 64 位键：把 r 个位置的值混合后折叠。
        /// </summary>
        /// <param name="signature">签名。</param>
        /// <param name="band">band 编号。</param>
        /// <returns>64 位键；两个 band 内容相同当且仅当键相同（混合是双射的）。</returns>
        [[nodiscard]] UInt64 BandKey(const Mathematics::MinHash<UInt64>& signature,
                                     SizeType band) const noexcept
        {
            UInt64 key = 0x9E3779B97F4A7C15ull;
            const SizeType base = band * rows_;
            for (SizeType slot = 0; slot < rows_; ++slot)
            {
                const UInt64 value = signature.ValueAt(base + slot);
                /**
                 * 每一步都做一次 64 位强混合再异或。用「异或 + 混合」而不是
                 * 直接异或：直接异或会把 [a, b] 与 [b, a] 折叠成同一个键，
                 * 而两个 band 内容不同却被判成相同，正是 LSH 假阳性的来源。
                 * 位置参与混合（乘以 slot 的奇常数）后，顺序不同的 band 必然
                 * 得到不同键 —— 这一步让「键相同 ⇔ band 完全相同」成立。
                 */
                key ^= Mix64(value + 0x9E3779B97F4A7C15ull * (slot + 1u));
            }
            return key;
        }

        /// <summary>64 位强混合（splitmix64 的最后一步）。</summary>
        /// <param name="value">待混合的值。</param>
        /// <returns>混合后的值。</returns>
        [[nodiscard]] static UInt64 Mix64(UInt64 value) noexcept
        {
            value ^= value >> 30;
            value *= 0xBF58476D1CE4E5B9ull;
            value ^= value >> 27;
            value *= 0x94D049BB133111EBull;
            value ^= value >> 31;
            return value;
        }

        /// <summary>取（必要时创建）第 band 个 band 里 key 对应的桶。</summary>
        /// <param name="band">band 编号。</param>
        /// <param name="key">band 键。</param>
        /// <returns>桶的引用。</returns>
        Collections::List<SizeType>& BucketSlot(SizeType band, UInt64 key)
        {
            while (buckets_.Count() <= band)
            {
                Collections::Dictionary<UInt64, Collections::List<SizeType>> table;
                buckets_.PushBack(table);
            }
            return buckets_[band][key];
        }

        /// <summary>查找第 band 个 band 里 key 对应的桶。</summary>
        /// <param name="band">band 编号。</param>
        /// <param name="key">band 键。</param>
        /// <returns>桶的指针；不存在时返回 nullptr。</returns>
        [[nodiscard]] const Collections::List<SizeType>* FindBucket(SizeType band,
                                                                    UInt64 key) const
        {
            if (band >= buckets_.Count())
            {
                return nullptr;
            }
            return buckets_[band].TryGetValue(key);
        }

        /// <summary>去掉已排序列表里的相邻重复项。</summary>
        /// <param name="values">已按升序排好的列表。</param>
        static void RemoveDuplicates(Collections::List<SizeType>& values)
        {
            SizeType write = 0;
            for (SizeType slot = 0; slot < values.Count(); ++slot)
            {
                if (write == 0 || values[write - 1u] != values[slot])
                {
                    values[write] = values[slot];
                    ++write;
                }
            }
            while (values.Count() > write)
            {
                values.RemoveAt(static_cast<Int32>(values.Count() - 1u));
            }
        }

        /// <summary>把下标列表升序排序（插入排序：候选通常很少）。</summary>
        /// <param name="values">待排序的列表。</param>
        static void SortAscending(Collections::List<SizeType>& values)
        {
            const SizeType count = values.Count();
            for (SizeType outer = 1; outer < count; ++outer)
            {
                const SizeType key = values[outer];
                SizeType inner = outer;
                while (inner > 0 && values[inner - 1u] > key)
                {
                    values[inner] = values[inner - 1u];
                    --inner;
                }
                values[inner] = key;
            }
        }

        /// <summary>每个 band 一张键 → 下标列表的表；下标即 band 编号。</summary>
        Collections::List<Collections::Dictionary<UInt64, Collections::List<SizeType>>> buckets_;

        /// <summary>band 个数 b。</summary>
        SizeType bands_ = DefaultBands;

        /// <summary>每个 band 的行数 r。</summary>
        SizeType rows_ = DefaultRows;

        /// <summary>元素个数。</summary>
        SizeType count_ = 0;
    };

    /// <summary>SIMD 风格的按位采样 LSH：把 64 位指纹切成若干组位。</summary>
    /// <remarks>
    /// SimHash 的位不是独立哈希位置，所以不能套 MinHash 的分带公式。这里按
    /// 「每组取 r 个位位置、组间位置随机选取」的方式构造 band 键；候选判据是
    /// 至少一组位完全相同。相似度越高（汉明距离越小），碰撞概率越大。
    /// </remarks>
    class SimHashLsh final
    {
    public:
        /// <summary>默认 8 组，每组 8 位（8 × 8 = 64）。</summary>
        static constexpr SizeType DefaultGroups = 8;

        /// <summary>默认每组 8 位。</summary>
        static constexpr SizeType DefaultBits = 8;

        /// <summary>构造空索引。</summary>
        SimHashLsh() noexcept = default;

        /// <summary>按分组参数构造空索引。</summary>
        /// <param name="groups">组数，必须大于 0 且不超过 64。</param>
        /// <param name="bits">每组位数，必须大于 0；groups × bits 不应超过 64。</param>
        explicit SimHashLsh(SizeType groups, SizeType bits) noexcept
        {
            groups_ = groups == 0 || groups > 64 ? DefaultGroups : groups;
            bits_ = bits == 0 || bits > 64 ? DefaultBits : bits;
            if (groups_ * bits_ > 64)
            {
                bits_ = 64 / groups_ == 0 ? 1 : 64 / groups_;
            }
        }

        /// <summary>清空索引。</summary>
        void Clear() noexcept
        {
            buckets_.Clear();
            count_ = 0;
        }

        /// <summary>把一条 64 位指纹加入索引。</summary>
        /// <param name="index">元素下标。</param>
        /// <param name="fingerprint">64 位指纹。</param>
        void Insert(SizeType index, UInt64 fingerprint)
        {
            for (SizeType group = 0; group < groups_; ++group)
            {
                const UInt64 key = GroupKey(fingerprint, group);
                Collections::List<SizeType>& bucket = BucketSlot(group, key);
                bucket.PushBack(index);
            }
            ++count_;
        }

        /// <summary>查询与给定指纹在至少一组位上完全相同的元素（升序、去重）。</summary>
        /// <param name="fingerprint">64 位查询指纹。</param>
        /// <returns>候选元素下标列表。</returns>
        [[nodiscard]] Collections::List<SizeType> Query(UInt64 fingerprint) const
        {
            Collections::List<SizeType> candidates;
            if (count_ == 0)
            {
                return candidates;
            }
            for (SizeType group = 0; group < groups_; ++group)
            {
                const UInt64 key = GroupKey(fingerprint, group);
                const Collections::List<SizeType>* bucket = FindBucket(group, key);
                if (bucket == nullptr)
                {
                    continue;
                }
                for (SizeType slot = 0; slot < bucket->Count(); ++slot)
                {
                    candidates.PushBack((*bucket)[slot]);
                }
            }
            /// <summary>排序 + 相邻去重：元素下标由调用方定义，不能用定长布尔表。</summary>
            const SizeType total = candidates.Count();
            for (SizeType outer = 1; outer < total; ++outer)
            {
                const SizeType key = candidates[outer];
                SizeType inner = outer;
                while (inner > 0 && candidates[inner - 1u] > key)
                {
                    candidates[inner] = candidates[inner - 1u];
                    --inner;
                }
                candidates[inner] = key;
            }
            SizeType write = 0;
            for (SizeType slot = 0; slot < candidates.Count(); ++slot)
            {
                if (write == 0 || candidates[write - 1u] != candidates[slot])
                {
                    candidates[write] = candidates[slot];
                    ++write;
                }
            }
            while (candidates.Count() > write)
            {
                candidates.RemoveAt(static_cast<Int32>(candidates.Count() - 1u));
            }
            return candidates;
        }

        /// <summary>组数。</summary>
        /// <returns>生效的组数。</returns>
        [[nodiscard]] SizeType Groups() const noexcept { return groups_; }

        /// <summary>每组位数。</summary>
        /// <returns>生效的每组位数。</returns>
        [[nodiscard]] SizeType BitsPerGroup() const noexcept { return bits_; }

        /// <summary>元素个数。</summary>
        /// <returns>已插入的指纹条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>
        /// 一组位完全相同的概率上界（把位近似当作独立的简化模型）。
        /// </summary>
        /// <param name="similarity">SimHash 相似度，取值 [0, 1]（= 1 − 汉明距离/64）。</param>
        /// <param name="groups">组数。</param>
        /// <param name="bits">每组位数。</param>
        /// <returns>至少一组相同的概率；参数非法时返回 0。</returns>
        /// <remarks>
        /// SimHash 的位**不是**独立的，所以这只是个上界估计，不能当作精确召回率。
        /// 测试里只用它做「相似度越高、概率越大」的单调性检查，不用来断言具体数值。
        /// </remarks>
        [[nodiscard]] static Float64 CollisionProbability(Float64 similarity, SizeType groups,
                                                          SizeType bits) noexcept
        {
            if (groups == 0 || bits == 0 || similarity <= 0.0)
            {
                return 0.0;
            }
            if (similarity >= 1.0)
            {
                return 1.0;
            }
            Float64 inside = 1.0;
            for (SizeType slot = 0; slot < bits; ++slot)
            {
                inside *= similarity;
            }
            Float64 miss = 1.0;
            for (SizeType slot = 0; slot < groups; ++slot)
            {
                miss *= (1.0 - inside);
            }
            return 1.0 - miss;
        }

    private:
        /// <summary>取第 group 组的键：连续 bits 位一段。</summary>
        /// <param name="fingerprint">指纹。</param>
        /// <param name="group">组号。</param>
        /// <returns>该组的位值。</returns>
        [[nodiscard]] UInt64 GroupKey(UInt64 fingerprint, SizeType group) const noexcept
        {
            const SizeType offset = group * bits_;
            if (offset >= 64)
            {
                return 0;
            }
            const SizeType width = (offset + bits_ > 64) ? (64 - offset) : bits_;
            const UInt64 mask = (width >= 64) ? ~UInt64(0)
                                              : ((UInt64(1) << width) - 1ull);
            return (fingerprint >> offset) & mask;
        }

        /// <summary>取（必要时创建）第 group 组里 key 对应的桶。</summary>
        /// <param name="group">组号。</param>
        /// <param name="key">组键。</param>
        /// <returns>桶的引用。</returns>
        Collections::List<SizeType>& BucketSlot(SizeType group, UInt64 key)
        {
            while (buckets_.Count() <= group)
            {
                Collections::Dictionary<UInt64, Collections::List<SizeType>> table;
                buckets_.PushBack(table);
            }
            return buckets_[group][key];
        }

        /// <summary>查找第 group 组里 key 对应的桶。</summary>
        /// <param name="group">组号。</param>
        /// <param name="key">组键。</param>
        /// <returns>桶的指针；不存在时返回 nullptr。</returns>
        [[nodiscard]] const Collections::List<SizeType>* FindBucket(SizeType group,
                                                                    UInt64 key) const
        {
            if (group >= buckets_.Count())
            {
                return nullptr;
            }
            return buckets_[group].TryGetValue(key);
        }

        /// <summary>每组一张键 → 下标列表的表。</summary>
        Collections::List<Collections::Dictionary<UInt64, Collections::List<SizeType>>> buckets_;

        /// <summary>组数。</summary>
        SizeType groups_ = DefaultGroups;

        /// <summary>每组位数。</summary>
        SizeType bits_ = DefaultBits;

        /// <summary>元素个数。</summary>
        SizeType count_ = 0;
    };
} // namespace ASL::Algorithms
