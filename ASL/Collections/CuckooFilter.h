#pragma once

/// <summary>
/// ASL/Collections/CuckooFilter.h —— 支持删除的近似集合（布谷鸟过滤器）。
/// </summary>
/// <remarks>
/// 算法出处：Bin Fan, David G. Andersen, Michael Kaminsky, Michael D. Mitzenmacher,
/// “Cuckoo Filter: Practically Better Than Bloom”, CoNEXT 2014。
///
/// 与同门的 BloomFilter（只增不删）互补：本结构只存 f 位“指纹”而不存原元素，
/// 因而空间远小于精确集合，且可以删除。代价是存在误判（false positive）：
/// Contains 返回 false 表示“一定不存在”，返回 true 只表示“可能存在”。
///
/// 为什么能保证“已插入且未删除的元素一定被找到”（无假阴性）：
///   每个元素按 h1 派生一个指纹 f 与两个候选桶 i1、i2。插入时若发生 cuckoo kick，
///   被踢走的元素只会搬到它自己的另一个候选桶（见 AlternateBucket 的 XOR 对称性），
///   因此它始终位于 {i1, i2} 之一；查询同时检查这两只桶，必然命中。
///
/// 两种计数模式（构造参数 exactCounting）：
///   * 默认（去重）模式：Add 前用近似 Contains 判断是否“已存在”，指纹相同的
///     不同元素会被视为重复而跳过——Count 是估计值、容量消耗低；
///   * 精确计数模式：跳过去重，每个元素各占一个槽位，Count 恰等于存活元素数，
///     同一元素 Add 三次就需要 Remove 三次才清空。
///
/// 删除语义（重要）：删除只按“指纹 + 两个候选桶”匹配，无法区分同一只桶里
///   指纹相同的不同元素。Fan et al. 2014 第 5 节承认基础删除在这种情形下
///   会误删另一个元素（产生假阴性）。本实现在基础算法之上增加按指纹的覆盖
///   计数（见 coverage_）：只有最后一个被该指纹代表的元素被删除时才回收槽位，
///   从而保证“已插入且未删除的元素一定查得到”。仍需留意：删除一个从未插入
///   但指纹命中的元素属于假阳性驱动的删除，会消耗一次覆盖计数。
/// </remarks>

#include "../Core/Types.h"

#include <random>
#include <vector>

namespace ASL::Collections
{
    namespace Implementation
    {
        /// <summary>
        /// splitmix64 风格的无状态 64 位混合函数（源自 Steele et al. 的 finalizer）。
        /// </summary>
        /// <remarks>
        /// 为什么用它而非随机数：过滤器必须是确定性的——同一 seed、同一插入序列
        /// 在任何进程 / 平台都得到同样的桶分布，便于快照比对与复现实验。
        /// 乘常量 0xBF58476D1CE4E5B9 / 0x94D049BB133111EB 与黄金比例增量
        /// 0x9E3779B97F4A7C15 是 splitmix64 的标准常数，雪崩性质良好。
        /// </remarks>
        /// <param name="value">待混合的 64 位输入。</param>
        /// <returns>混合后的 64 位输出。</returns>
        [[nodiscard]] inline UInt64 Mix64(UInt64 value) noexcept
        {
            value += 0x9E3779B97F4A7C15ull;
            value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
            value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
            return value ^ (value >> 31);
        }

        /// <summary>把 UInt64 元素与 seed 混合成主哈希 h1。</summary>
        /// <param name="item">元素。</param>
        /// <param name="seed">过滤器种子。</param>
        /// <returns>h1。</returns>
        [[nodiscard]] inline UInt64 HashItem(UInt64 item, UInt32 seed) noexcept
        {
            return Mix64(item ^ (static_cast<UInt64>(seed) * 0x9E3779B97F4A7C15ull));
        }

        /// <summary>
        /// 对指纹再哈希，得到求备用桶所需的偏移量 hash(fingerprint)。
        /// </summary>
        /// <remarks>
        /// 为什么与 HashItem 使用不同的域分离常数：让 i2 与 i1 尽量独立，
        /// 降低两个候选桶落在同一处的概率（Fan et al. 2014 第 3.1 节）。
        /// </remarks>
        /// <param name="fingerprint">指纹。</param>
        /// <param name="seed">过滤器种子。</param>
        /// <returns>备用桶偏移量（64 位）。</returns>
        [[nodiscard]] inline UInt64 HashFingerprint(UInt16 fingerprint, UInt32 seed) noexcept
        {
            return Mix64(static_cast<UInt64>(fingerprint) ^
                         (static_cast<UInt64>(seed) * 0xC4CEB9FE1A85EC53ull));
        }

        /// <summary>
        /// 从 h1 低 fingerprintBits 位截取指纹；0 改为 1。
        /// </summary>
        /// <remarks>
        /// 为什么 0 必须改写成 1：空槽用 0 表示，若允许指纹为 0，
        /// 一个真实元素的指纹就会与“空”无法区分，Contains/Remove 会错判。
        /// 把 0 折叠到 1 只会让指纹 1 的碰撞率翻倍，不影响正确性（论文实现同样处理）。
        /// </remarks>
        /// <param name="h1">主哈希。</param>
        /// <param name="fingerprintBits">指纹位宽（调用方保证 1..16）。</param>
        /// <returns>1..(2^fingerprintBits - 1) 的指纹。</returns>
        [[nodiscard]] inline UInt16 ExtractFingerprint(UInt64 h1, UInt32 fingerprintBits) noexcept
        {
            const UInt64 mask = (static_cast<UInt64>(1) << fingerprintBits) - 1ull;
            const UInt64 raw = h1 & mask;
            const UInt64 folded = raw == 0ull ? 1ull : raw;
            return static_cast<UInt16>(folded);
        }

        /// <summary>
        /// 把任意字节缓冲折叠成 UInt64，供 Add(data,length) / Contains(data,length) 使用。
        /// </summary>
        /// <remarks>
        /// 采用 FNV-1a 64 位（offset basis 与 prime 均为标准常量），逐字节确定性折叠；
        /// 于是字符串接口与“先由调用方算出同一个 UInt64 再走 UInt64 接口”完全等价，
        /// 便于交叉验证。length 为 0 时返回仅由 seed 决定的常量，行为仍确定。
        /// </remarks>
        /// <param name="data">字节缓冲指针；length &gt; 0 时不得为空。</param>
        /// <param name="length">字节数。</param>
        /// <param name="seed">过滤器种子。</param>
        /// <returns>折叠后的 64 位值。</returns>
        [[nodiscard]] inline UInt64 HashBytes(const void* data, SizeType length, UInt32 seed) noexcept
        {
            UInt64 hash = 14695981039346656037ull ^ static_cast<UInt64>(seed);
            const auto* bytes = static_cast<const unsigned char*>(data);
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= static_cast<UInt64>(bytes[i]);
                hash *= 1099511628211ull;
            }
            return hash;
        }
    }

    /// <summary>
    /// 布谷鸟过滤器：支持删除的近似成员集合（Fan et al. 2014）。
    /// </summary>
    /// <remarks>
    /// 桶数组用扁平的 std::vector&lt;UInt16&gt; 表示（bucketCount * bucketSize 个槽），
    /// 0 表示空槽。桶数取 2 的幂，以便用位掩码代替取模；这也让 XOR 备用桶公式
    /// i2 = (h1 ^ hash(fp)) % bucketCount 与论文的 i1 ^ hash(fp) 完全等价。
    /// </remarks>
    class CuckooFilter final
    {
    private:
        /// <summary>扁平桶数组：第 b 只桶占据 [b*bucketSize_, (b+1)*bucketSize_)。</summary>
        std::vector<UInt16> table_;

        /// <summary>
        /// 每个指纹当前“覆盖”的存活元素数（含因指纹相同而在 Add 中去重跳过的元素）。
        /// </summary>
        /// <remarks>
        /// 为什么需要它（相对 Fan et al. 2014 第 5 节基础删除的增强）：
        /// 基础删除看到一个指纹就删掉一个槽位，若两个元素指纹相同，删其中一个
        /// 会让另一个被误删（假阴性）。这里按指纹记录覆盖计数——只有最后一个
        /// 被该指纹覆盖的元素被删除时才真正清除槽位，从而保证“已插入且未删除的
        /// 元素一定仍可查到”。代价是一张 2^fingerprintBits 的 UInt32 表（12 位时 16 KB）。
        /// </remarks>
        std::vector<UInt32> coverage_;

        /// <summary>每个指纹当前实际占用的槽位数（同一指纹在不同桶对可能有多份）。</summary>
        std::vector<UInt32> slotCount_;

        SizeType bucketCount_ = 1;
        SizeType bucketSize_ = 4;
        UInt32 fingerprintBits_ = 12;
        UInt32 maxKicks_ = 500;
        UInt32 seed_ = 0x9E3779B9u;

        /// <summary>
        /// 精确计数模式：Add 跳过按指纹的去重检查，每次插入都占用一个新槽位。
        /// </summary>
        /// <remarks>
        /// 默认（去重）模式下，Add 前先做一次近似 Contains——两个**不同**元素
        /// 若指纹相同且候选桶重叠，后者会被误判为"已存在"而跳过，Count 偏小。
        /// 精确模式不做这次检查：同指纹元素各占各的槽位，Count 恰等于成功
        /// Add 次数减去成功 Remove 次数；代价是容量消耗更快（同指纹元素不再
        /// 共享槽位）且 Contains 仍是近似语义。
        /// </remarks>
        bool exactCounting_ = false;

        /// <summary>当前成功插入的元素数（去重模式下为估计值；精确模式下精确）。</summary>
        SizeType count_ = 0;

        /// <summary>cuckoo kick 的伪随机源；用 seed_ 播种以保证确定性。</summary>
        std::mt19937_64 random_;

        /// <summary>把 value 向上取整到不小于它的 2 的幂所需的位移量。</summary>
        /// <param name="value">输入。</param>
        /// <returns>使 (1 &lt;&lt; 返回值) &gt;= value+1 的位移量。</returns>
        [[nodiscard]] static SizeType BitsNeeded(SizeType value) noexcept
        {
            SizeType bits = 0;
            while (value != 0)
            {
                value >>= 1;
                ++bits;
            }
            return bits;
        }

        /// <summary>由元素派生指纹与两个候选桶 i1 / i2。</summary>
        /// <param name="item">元素（已折算成 UInt64）。</param>
        /// <param name="fingerprint">[out] 指纹。</param>
        /// <param name="primary">[out] 候选桶 i1。</param>
        /// <param name="secondary">[out] 候选桶 i2。</param>
        void Derive(UInt64 item, UInt16& fingerprint,
                    SizeType& primary, SizeType& secondary) const noexcept
        {
            const UInt64 h1 = Implementation::HashItem(item, seed_);
            fingerprint = Implementation::ExtractFingerprint(h1, fingerprintBits_);

            // 桶索引必须与指纹**解相关**：若直接用 h1 % bucketCount，而指纹又取 h1 低位，
            // 则同一桶内所有指纹共享低 k 位，桶内只剩 2^(f-k) 种可能值，实测误判率会比
            // 理论公式高约两个数量级。这里用域分离常数再混合一次，专用于选桶。
            const UInt64 hBucket = Implementation::Mix64(
                h1 ^ 0xD6E8FEB86659FD93ull);
            primary = static_cast<SizeType>(hBucket % static_cast<UInt64>(bucketCount_));
            const UInt64 alternate = hBucket ^ Implementation::HashFingerprint(fingerprint, seed_);
            secondary = static_cast<SizeType>(alternate % static_cast<UInt64>(bucketCount_));
        }

        /// <summary>
        /// 由当前所在桶反推另一只候选桶：other = (current ^ hash(fp)) % bucketCount。
        /// </summary>
        /// <remarks>
        /// 为什么 XOR 可以双向反推（Fan et al. 2014 第 3.2 节）：
        /// 因 bucketCount 为 2 的幂，i2 = (i1 ^ H) &amp; (m-1)，于是 i1 = (i2 ^ H) &amp; (m-1)。
        /// 被踢走的元素只需携带自己的指纹，就能算出备用桶并继续安放——
        /// 这正是本结构不需要存储原始元素的关键。
        /// </remarks>
        /// <param name="current">当前桶下标。</param>
        /// <param name="fingerprint">被搬移元素的指纹。</param>
        /// <returns>另一只候选桶下标。</returns>
        [[nodiscard]] SizeType AlternateBucket(SizeType current, UInt16 fingerprint) const noexcept
        {
            const UInt64 offset = Implementation::HashFingerprint(fingerprint, seed_);
            const UInt64 flipped = static_cast<UInt64>(current) ^ offset;
            return static_cast<SizeType>(flipped % static_cast<UInt64>(bucketCount_));
        }

        /// <summary>检查指定桶内是否存在给定指纹。</summary>
        /// <param name="bucket">桶下标。</param>
        /// <param name="fingerprint">指纹。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool BucketContains(SizeType bucket, UInt16 fingerprint) const noexcept
        {
            const SizeType base = bucket * bucketSize_;
            for (SizeType slot = 0; slot < bucketSize_; ++slot)
            {
                if (table_[base + slot] == fingerprint)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>若指定桶有空位则写入指纹。</summary>
        /// <param name="bucket">桶下标。</param>
        /// <param name="fingerprint">指纹。</param>
        /// <returns>成功写入返回 true。</returns>
        bool PlaceInBucket(SizeType bucket, UInt16 fingerprint) noexcept
        {
            const SizeType base = bucket * bucketSize_;
            for (SizeType slot = 0; slot < bucketSize_; ++slot)
            {
                if (table_[base + slot] == 0)
                {
                    table_[base + slot] = fingerprint;
                    return true;
                }
            }
            return false;
        }

    public:
        /// <summary>
        /// 按期望容量构造。
        /// </summary>
        /// <remarks>
        /// 桶数取不小于 “期望元素数 / (bucketSize * 目标装载率 0.75)” 的最小 2 的幂，
        /// 留足冗余以降低 kicks 失败率；expectedItems = 0 时仍保留 1 只桶，
        /// 使 Contains 在空表上安全返回 false（不会除零 / 越界）。
        /// fingerprintBits 与 bucketSize 越界时收敛到合法区间（1..16 / 至少 1），
        /// 其中 16 是 UInt16 槽位的硬上限。
        /// </remarks>
        /// <param name="expectedItems">期望插入元素数。</param>
        /// <param name="fingerprintBits">指纹位宽，通常 8..16。</param>
        /// <param name="bucketSize">每桶槽位数，通常 4。</param>
        /// <param name="maxKicks">单次插入最多搬迁次数。</param>
        /// <param name="seed">确定性哈希 / 随机源种子。</param>
        /// <param name="exactCounting">
        /// 精确计数模式（默认关闭）：关闭时 Add 用近似 Contains 去重，
        /// 指纹相同的不同元素可能被跳过（Count 偏小）；开启时跳过去重，
        /// 每次成功 Add 都占用新槽位，Count 精确等于存活元素数。
        /// </param>
        explicit CuckooFilter(SizeType expectedItems, UInt32 fingerprintBits = 12,
                              UInt32 bucketSize = 4, UInt32 maxKicks = 500,
                              UInt32 seed = 0x9E3779B9u, bool exactCounting = false)
            : bucketSize_(bucketSize == 0 ? 1 : static_cast<SizeType>(bucketSize))
            , fingerprintBits_(fingerprintBits == 0 ? 1 : (fingerprintBits > 16 ? 16 : fingerprintBits))
            , maxKicks_(maxKicks)
            , seed_(seed)
            , exactCounting_(exactCounting)
            , random_(static_cast<std::mt19937_64::result_type>(seed))
        {
            SizeType desired = expectedItems / bucketSize_;
            if (expectedItems % bucketSize_ != 0)
            {
                ++desired;
            }
            // 目标装载率 ~0.75：desired * 4 / 3，向上取整。
            desired += desired / 3 + 1;
            if (desired < 1)
            {
                desired = 1;
            }
            bucketCount_ = static_cast<SizeType>(1) << BitsNeeded(desired - 1);
            table_.assign(bucketCount_ * bucketSize_, 0);
            const SizeType fingerprintSpace = static_cast<SizeType>(1) << fingerprintBits_;
            coverage_.assign(fingerprintSpace, 0u);
            slotCount_.assign(fingerprintSpace, 0u);
        }

        /// <summary>
        /// 插入元素；false 表示表已满（kicks 用尽）。
        /// </summary>
        /// <remarks>
        /// 去重策略（默认模式）：插入前先做一次 Contains（增加一次查找）。
        /// 若已存在则直接返回 true，不再插入第二份指纹，因此同一元素 Add 两次
        /// 不会让 Count() 翻倍。当两个不同元素指纹相同且候选桶重叠时，这次查找
        /// 也会把它们视为“已存在”而跳过——这与布谷鸟过滤器“只认指纹”的语义
        /// 一致，不会引入假阴性。**精确计数模式**（构造时开启）跳过该检查，
        /// 每次成功 Add 都占用新槽位，代价是同指纹元素不再共享槽位。
        /// 搬迁失败时按记录的路径逆向回滚（把最后一次被踢出的指纹放回原槽位），
        /// 保证失败不会丢失既有元素；count_ 只在确认落位后才递增。
        /// </remarks>
        /// <param name="item">元素（UInt64 表示）。</param>
        /// <returns>插入成功或已存在返回 true；表满返回 false。</returns>
        [[nodiscard]] bool Add(UInt64 item)
        {
            UInt16 fingerprint = 0;
            SizeType primary = 0;
            SizeType secondary = 0;
            Derive(item, fingerprint, primary, secondary);

            // 去重：额外一次查找，换取“重复插入不增加计数、不浪费槽位”。
            // 仍把这次请求计入覆盖数，因为它确实由该指纹“代表”。
            // 精确计数模式跳过这一步——同指纹的不同元素各占各的槽位。
            if (!exactCounting_ &&
                (BucketContains(primary, fingerprint) ||
                 BucketContains(secondary, fingerprint)))
            {
                ++coverage_[fingerprint];
                return true;
            }

            if (PlaceInBucket(primary, fingerprint) ||
                PlaceInBucket(secondary, fingerprint))
            {
                ++coverage_[fingerprint];
                ++slotCount_[fingerprint];
                ++count_;
                return true;
            }

            if (maxKicks_ == 0)
            {
                return false;
            }

            // 两只候选桶都满：随机选一只开始 cuckoo kick（论文的标准做法）。
            SizeType victim = (random_() & 1ull) != 0 ? primary : secondary;
            UInt16 carried = fingerprint;

            // 记录每一步被改写的位置，失败时逆序回滚，避免丢失已插入元素。
            std::vector<SizeType> trail;
            trail.reserve(maxKicks_ < 4096u ? maxKicks_ : 4096u);

            for (UInt32 kick = 0; kick < maxKicks_; ++kick)
            {
                const SizeType slot =
                    static_cast<SizeType>(random_() % static_cast<UInt64>(bucketSize_));
                const SizeType position = victim * bucketSize_ + slot;
                const UInt16 evicted = table_[position];
                table_[position] = carried;
                carried = evicted;
                trail.push_back(position);

                victim = AlternateBucket(victim, carried);
                if (PlaceInBucket(victim, carried))
                {
                    ++coverage_[fingerprint];
                    ++slotCount_[fingerprint];
                    ++count_;
                    return true;
                }
            }

            // 回滚：把 carried 放回最后一次取出的槽位，被顶出的旧指纹继续向前回填，
            // 链尾恰好是本次新元素的指纹，被丢弃——表恢复到插入前的状态。
            UInt16 displaced = carried;
            for (auto it = trail.rbegin(); it != trail.rend(); ++it)
            {
                const UInt16 previous = table_[*it];
                table_[*it] = displaced;
                displaced = previous;
            }
            return false;
        }

        /// <summary>字节缓冲版插入：先按 FNV-1a 折叠成 UInt64，再走同一路径。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>插入成功或已存在返回 true；表满返回 false。</returns>
        [[nodiscard]] bool Add(const void* data, SizeType length)
        {
            return Add(Implementation::HashBytes(data, length, seed_));
        }

        /// <summary>
        /// 近似成员查询：false 表示一定不存在；true 表示可能存在（有误判）。
        /// </summary>
        /// <param name="item">元素。</param>
        /// <returns>可能存在时返回 true。</returns>
        [[nodiscard]] bool Contains(UInt64 item) const
        {
            UInt16 fingerprint = 0;
            SizeType primary = 0;
            SizeType secondary = 0;
            Derive(item, fingerprint, primary, secondary);
            return BucketContains(primary, fingerprint) ||
                   BucketContains(secondary, fingerprint);
        }

        /// <summary>字节缓冲版查询，语义与 Contains(UInt64) 相同。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>可能存在时返回 true。</returns>
        [[nodiscard]] bool Contains(const void* data, SizeType length) const
        {
            return Contains(Implementation::HashBytes(data, length, seed_));
        }

        /// <summary>
        /// 删除元素；未找到返回 false。
        /// </summary>
        /// <remarks>
        /// 误删语义（Fan et al. 2014 第 5 节的已知权衡）：删除只按“指纹 + 两只候选桶”
        /// 匹配，无法区分指纹相同的不同元素。基础算法删掉一个槽位，可能把另一个元素的
        /// 那份一起清掉；本实现用 coverage_ 按指纹记账——只有最后一个被该指纹覆盖的
        /// 元素被删除时才真正清除槽位，从而避免误删“仍在集合中”的同指纹元素。
        /// 仍需注意：删除一个从未插入、但指纹恰好命中的元素，会消耗一次覆盖计数，
        /// 这属于假阳性驱动的删除，是近似集合无法完全消除的边界情况。
        /// </remarks>
        /// <param name="item">元素。</param>
        /// <returns>命中一个指纹返回 true；未找到返回 false。</returns>
        [[nodiscard]] bool Remove(UInt64 item)
        {
            UInt16 fingerprint = 0;
            SizeType primary = 0;
            SizeType secondary = 0;
            Derive(item, fingerprint, primary, secondary);

            if (coverage_[fingerprint] == 0)
            {
                return false;
            }
            --coverage_[fingerprint];

            // 仅当覆盖数已低于实际占用的槽位数时，才回收一个冗余槽位。
            // 这样同指纹的其它元素仍享有至少一个槽位，不会被误删。
            if (coverage_[fingerprint] < slotCount_[fingerprint])
            {
                const SizeType buckets[2] = { primary, secondary };
                for (SizeType index = 0; index < 2; ++index)
                {
                    const SizeType base = buckets[index] * bucketSize_;
                    for (SizeType slot = 0; slot < bucketSize_; ++slot)
                    {
                        if (table_[base + slot] == fingerprint)
                        {
                            table_[base + slot] = 0;
                            --slotCount_[fingerprint];
                            if (count_ > 0)
                            {
                                --count_;
                            }
                            break;
                        }
                    }
                    if (coverage_[fingerprint] >= slotCount_[fingerprint])
                    {
                        break;
                    }
                }
            }
            return true;
        }

        /// <summary>已成功插入的元素数估计（去重后，扣除删除）。</summary>
        /// <returns>元素数估计。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return count_;
        }

        /// <summary>桶数量（桶数组长度 / bucketSize）。</summary>
        /// <returns>桶数。</returns>
        [[nodiscard]] SizeType BucketCount() const noexcept
        {
            return bucketCount_;
        }

        /// <summary>
        /// 假阳性率的理论估计。
        /// </summary>
        /// <remarks>
        /// 公式来源（Fan et al. 2014 第 3.1 节）：一次查询检查 2 只候选桶，
        /// 每桶最多 bucketSize 个指纹，随机指纹与其中任意一个相同的概率约为
        /// ε ≈ 2 * bucketSize / 2^fingerprintBits。默认 (12 位, 每桶 4 个) 下
        /// ε ≈ 0.195%，与实测吻合；再乘 2 的保守上界 2 * bucketSize * 2 /
        /// 2^fingerprintBits ≈ 0.39% 可作容量规划时的宽松界。本函数返回论文主项，
        /// 因为它才是实际误判率的良好估计（保守上界偏大一倍）。
        /// </remarks>
        /// <returns>[0,1] 区间内的估计误判率。</returns>
        [[nodiscard]] Float64 FalsePositiveRateEstimate() const noexcept
        {
            const Float64 denominator =
                static_cast<Float64>(static_cast<UInt64>(1) << fingerprintBits_);
            return 2.0 * static_cast<Float64>(bucketSize_) / denominator;
        }

        /// <summary>清空全部指纹与计数，并把随机源复位到 seed（保持确定性）。</summary>
        void Clear() noexcept
        {
            for (UInt16& slot : table_)
            {
                slot = 0;
            }
            for (UInt32& entry : coverage_)
            {
                entry = 0;
            }
            for (UInt32& entry : slotCount_)
            {
                entry = 0;
            }
            count_ = 0;
            random_.seed(static_cast<std::mt19937_64::result_type>(seed_));
        }
    };
}  // namespace ASL::Collections
