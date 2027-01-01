#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Extension 第二轮 100 批次扩充：20 类工程工具原型（每批次各生成一个具体类型）。

领域边界：全部是工程侧通用组件，不与主库（.NET BCL 对齐 + 性能内核）
及 Extension 既有模块（缓存/熔断/重试/限流/状态机等）重叠。
"""

from __future__ import annotations

EXTENSION_ARCHETYPES_V2 = [
    "BatchAggregator",
    "DedupWindow",
    "PercentileTracker",
    "LeakyBucket",
    "WeightedRoundRobin",
    "RingJournal",
    "DeltaEncoder",
    "BitPacker",
    "RunLengthCodec",
    "TopKSelector",
    "MovingVariance",
    "ExponentialSmoother",
    "HistogramBuckets",
    "UniqueCounter",
    "LeaseManager",
    "QuotaTracker",
    "PriorityDeduper",
    "ShadowBuffer",
    "ChunkSplitter",
    "HashTree",
]


def render_extension_v2(archetype: str, ctx: dict) -> str:
    """按原型名生成完整的、带 XML 注释的 C++ 类型定义。"""
    return globals()["render_" + archetype](ctx)


def _header(ctx: dict, summary: str) -> str:
    return (
        f"    /// <summary>{ctx['domain']} 域的 {ctx['name']}：{summary}。</summary>\n"
        f"    class {ctx['name']} final\n"
        "    {\n"
        "    public:\n"
    )


def render_BatchAggregator(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "按条数预算聚批") + f"""        /// <summary>构造聚批器并指定单批上限。</summary>
        /// <param name="batchSize">单批最大条数。</param>
        explicit {n}(SizeType batchSize = {lim}u) noexcept
            : batchSize_(batchSize < {lim}u ? batchSize : {lim}u) {{}}

        /// <summary>取得单批上限。</summary>
        /// <returns>批大小。</returns>
        [[nodiscard]] SizeType BatchSize() const noexcept {{ return batchSize_; }}

        /// <summary>取得待发送条数。</summary>
        /// <returns>缓冲中的条数。</returns>
        [[nodiscard]] SizeType Pending() const noexcept {{ return pending_.size(); }}

        /// <summary>取得累计完成的批数。</summary>
        /// <returns>已取出的批数。</returns>
        [[nodiscard]] SizeType Batches() const noexcept {{ return batches_; }}

        /// <summary>加入一条负载；超出批预算返回 false。</summary>
        /// <param name="payload">负载数值。</param>
        /// <returns>加入成功返回 true。</returns>
        bool Add(Int64 payload)
        {{
            if (pending_.size() >= batchSize_) {{ return false; }}
            pending_.push_back(payload);
            ++accepted_;
            return true;
        }}

        /// <summary>缓冲满时取出整批，否则返回空批。</summary>
        /// <returns>整批负载数组；未满时为空。</returns>
        [[nodiscard]] std::vector<Int64> TakeIfFull()
        {{
            if (pending_.size() < batchSize_) {{ return {{}}; }}
            return Take();
        }}

        /// <summary>取出当前缓冲作为一批（可为部分批）。</summary>
        /// <returns>批内负载数组。</returns>
        [[nodiscard]] std::vector<Int64> Take()
        {{
            std::vector<Int64> batch;
            batch.swap(pending_);
            if (!batch.empty()) {{ ++batches_; }}
            return batch;
        }}

        /// <summary>取得累计接受条数。</summary>
        /// <returns>总条数。</returns>
        [[nodiscard]] SizeType Accepted() const noexcept {{ return accepted_; }}

        /// <summary>清空缓冲并重置统计。</summary>
        void Reset() noexcept
        {{
            pending_.clear();
            batches_ = 0;
            accepted_ = 0;
        }}

    private:
        /// <summary>单批上限。</summary>
        SizeType batchSize_;
        /// <summary>待发送缓冲。</summary>
        std::vector<Int64> pending_;
        /// <summary>完成批数。</summary>
        SizeType batches_ = 0;
        /// <summary>累计接受条数。</summary>
        SizeType accepted_ = 0;
    }};
"""


def render_DedupWindow(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "滑动窗口去重（指纹索引 + 环形淘汰）") + f"""        /// <summary>构造去重窗口。</summary>
        /// <param name="capacity">窗口容量。</param>
        explicit {n}(SizeType capacity = {lim}u) noexcept
            : capacity_(capacity < {lim}u ? capacity : {lim}u) {{}}

        /// <summary>取得窗口容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept {{ return capacity_; }}

        /// <summary>取得窗口内键数。</summary>
        /// <returns>键数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept {{ return count_; }}

        /// <summary>取得判定为重复的次数。</summary>
        /// <returns>重复计数。</returns>
        [[nodiscard]] SizeType Duplicates() const noexcept {{ return duplicates_; }}

        /// <summary>取得窗口接受的唯一键次数。</summary>
        /// <returns>唯一计数。</returns>
        [[nodiscard]] SizeType Uniques() const noexcept {{ return uniques_; }}

        /// <summary>判断键在窗口内是否首次出现并记录。</summary>
        /// <param name="key">键值。</param>
        /// <returns>首次出现返回 true；重复返回 false。</returns>
        /// <remarks>用 64 位指纹表做 O(1) 成员判定，环形缓冲维护淘汰顺序。</remarks>
        bool Seen(Int64 key)
        {{
            const UInt64 fingerprint = Fingerprint(key);
            for (SizeType probe = 0; probe < tableSize_; ++probe)
            {{
                const SizeType slot =
                    static_cast<SizeType>((fingerprint + static_cast<UInt64>(probe)) &
                                          (tableSize_ - 1u));
                if (!occupied_[slot])
                {{
                    Insert(key, fingerprint, slot);
                    ++uniques_;
                    return true;
                }}
                if (fingerprints_[slot] == fingerprint &&
                    ring_[ringIndex_[slot]] == key)
                {{
                    ++duplicates_;
                    return false;
                }}
            }}
            return false;
        }}

        /// <summary>清空窗口与统计。</summary>
        void Reset() noexcept
        {{
            for (SizeType i = 0; i < tableSize_; ++i) {{ occupied_[i] = 0; }}
            head_ = 0;
            count_ = 0;
            duplicates_ = 0;
            uniques_ = 0;
        }}

    private:
        /// <summary>计算键的 64 位 FNV-1a 指纹。</summary>
        /// <param name="key">键值。</param>
        /// <returns>指纹。</returns>
        [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
        {{
            UInt64 hash = 14695981039346656037ULL;
            for (int i = 0; i < 8; ++i)
            {{
                hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
                hash *= 1099511628211ULL;
            }}
            return hash;
        }}

        /// <summary>把新键写入环形缓冲并在指纹表中登记。</summary>
        /// <param name="key">键值。</param>
        /// <param name="fingerprint">键指纹。</param>
        /// <param name="slot">指纹表空闲槽位。</param>
        void Insert(Int64 key, UInt64 fingerprint, SizeType slot)
        {{
            SizeType ringSlot = 0;
            if (count_ < capacity_)
            {{
                ringSlot = (head_ + count_) % capacity_;
                ++count_;
            }}
            else
            {{
                // 淘汰最旧键：先释放它的指纹槽，再复用环形槽位。
                ringSlot = head_;
                const SizeType oldSlot = slotOfRing_[ringSlot];
                occupied_[oldSlot] = 0;
                head_ = (head_ + 1u) % capacity_;
            }}
            ring_[ringSlot] = key;
            occupied_[slot] = 1;
            fingerprints_[slot] = fingerprint;
            ringIndex_[slot] = ringSlot;
            slotOfRing_[ringSlot] = slot;
        }}

        /// <summary>窗口容量。</summary>
        SizeType capacity_;
        /// <summary>环形键缓冲。</summary>
        std::vector<Int64> ring_ =
            std::vector<Int64>(static_cast<SizeType>({lim}u < 4096u ? {lim}u : 4096u), 0);
        /// <summary>指纹表槽数（2 的幂，最小 8192，约为容量的 2 倍以上）。</summary>
        SizeType tableSize_ = 8192u;
        /// <summary>指纹表。</summary>
        std::vector<UInt64> fingerprints_ = std::vector<UInt64>(8192u, 0);
        /// <summary>指纹槽占用标记。</summary>
        std::vector<UInt8> occupied_ = std::vector<UInt8>(8192u, 0);
        /// <summary>指纹槽对应的环形下标。</summary>
        std::vector<SizeType> ringIndex_ = std::vector<SizeType>(8192u, 0);
        /// <summary>环形槽位对应的指纹槽（淘汰时释放用）。</summary>
        std::vector<SizeType> slotOfRing_ =
            std::vector<SizeType>(static_cast<SizeType>({lim}u < 4096u ? {lim}u : 4096u), 0);
        /// <summary>窗口起始下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前键数。</summary>
        SizeType count_ = 0;
        /// <summary>重复计数。</summary>
        SizeType duplicates_ = 0;
        /// <summary>唯一计数。</summary>
        SizeType uniques_ = 0;
    }};
"""


def render_PercentileTracker(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "定宽直方图近似分位数") + f"""        /// <summary>构造分位数跟踪器，值域为 [0, {lim})。</summary>
        {n}() noexcept = default;

        /// <summary>取得值域上限。</summary>
        /// <returns>最大可统计值。</returns>
        [[nodiscard]] static constexpr Int64 Range() noexcept {{ return {lim}; }}

        /// <summary>取得已统计样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept {{ return total_; }}

        /// <summary>取得溢出样本数（值超出值域）。</summary>
        /// <returns>溢出计数。</returns>
        [[nodiscard]] SizeType Overflow() const noexcept {{ return overflow_; }}

        /// <summary>加入一个样本。</summary>
        /// <param name="value">非负样本值。</param>
        void Add(Int64 value)
        {{
            // 负值经补码转换后必然大于等于值域上界，与溢出共用一条无符号比较。
            const UInt64 normalized = static_cast<UInt64>(value);
            if (normalized >= static_cast<UInt64>({lim}))
            {{
                ++overflow_;
                ++total_;
                return;
            }}
            ++buckets_[static_cast<SizeType>(value)];
            ++total_;
        }}

        /// <summary>取近似分位数：返回累积计数达到 p 的最小桶下标。</summary>
        /// <param name="percent">0..100 的百分位。</param>
        /// <returns>桶下标；无样本返回 -1。</returns>
        [[nodiscard]] Int64 Percentile(SizeType percent) const
        {{
            if (total_ == 0 || percent > 100u) {{ return -1; }}
            const SizeType target = (total_ * percent + 99u) / 100u;
            SizeType cumulative = 0;
            for (SizeType i = 0; i < static_cast<SizeType>({lim}); ++i)
            {{
                cumulative += buckets_[i];
                if (cumulative >= target) {{ return static_cast<Int64>(i); }}
            }}
            return static_cast<Int64>({lim}) - 1;
        }}

        /// <summary>取得指定桶计数。</summary>
        /// <param name="index">桶下标。</param>
        /// <returns>计数；越界返回 0。</returns>
        [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
        {{
            return index < static_cast<SizeType>({lim}) ? buckets_[index] : 0u;
        }}

        /// <summary>清空全部桶与计数。</summary>
        void Clear() noexcept
        {{
            for (SizeType i = 0; i < static_cast<SizeType>({lim}); ++i) {{ buckets_[i] = 0; }}
            total_ = 0;
            overflow_ = 0;
        }}

    private:
        /// <summary>每个值的计数桶。</summary>
        SizeType buckets_[{lim}] = {{}};
        /// <summary>总样本数。</summary>
        SizeType total_ = 0;
        /// <summary>溢出样本数。</summary>
        SizeType overflow_ = 0;
    }};
"""


def render_LeakyBucket(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "漏桶整形（按时间滴漏）") + f"""        /// <summary>构造漏桶。</summary>
        /// <param name="capacity">桶容量（{lim} 为上限）。</param>
        /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
        {n}(SizeType capacity = {lim}u, Int64 leakPerTick = 1)
            : capacity_(static_cast<Int64>(capacity < {lim}u ? capacity : {lim}u)),
              leak_(leakPerTick > 0 ? leakPerTick : 1) {{}}

        /// <summary>取得当前水位。</summary>
        /// <returns>水位值。</returns>
        [[nodiscard]] Int64 Level() const noexcept {{ return level_; }}

        /// <summary>取得桶容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] Int64 Capacity() const noexcept {{ return capacity_; }}

        /// <summary>尝试取水；水位不足时拒绝。</summary>
        /// <param name="amount">请求量。</param>
        /// <returns>成功扣减返回 true。</returns>
        bool TryConsume(Int64 amount)
        {{
            if (amount < 0 || level_ < amount) {{ return false; }}
            level_ -= amount;
            ++consumed_;
            return true;
        }}

        /// <summary>推进入水并滴漏。</summary>
        /// <param name="inflow">本次入水量。</param>
        /// <param name="ticks">经过的滴漏步数。</param>
        void Tick(Int64 inflow, Int64 ticks = 1)
        {{
            Int64 leaked = leak_ * (ticks > 0 ? ticks : 1);
            level_ += inflow;
            if (level_ > capacity_) {{ level_ = capacity_; ++dropped_; }}
            level_ -= leaked;
            if (level_ < 0) {{ level_ = 0; }}
        }}

        /// <summary>取得溢出丢弃量。</summary>
        /// <returns>丢弃计数。</returns>
        [[nodiscard]] Int64 Dropped() const noexcept {{ return dropped_; }}

        /// <summary>取得累计取水量。</summary>
        /// <returns>取水计数。</returns>
        [[nodiscard]] Int64 Consumed() const noexcept {{ return consumed_; }}

        /// <summary>清空水位与统计。</summary>
        void Reset() noexcept
        {{
            level_ = 0;
            dropped_ = 0;
            consumed_ = 0;
        }}

    private:
        /// <summary>桶容量。</summary>
        Int64 capacity_;
        /// <summary>每步滴漏量。</summary>
        Int64 leak_;
        /// <summary>当前水位。</summary>
        Int64 level_ = 0;
        /// <summary>溢出丢弃量。</summary>
        Int64 dropped_ = 0;
        /// <summary>累计取水量。</summary>
        Int64 consumed_ = 0;
    }};
"""


def render_WeightedRoundRobin(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "加权轮询选择器") + f"""        /// <summary>构造空选择器。</summary>
        {n}() noexcept = default;

        /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
        /// <param name="weight">正整数权重。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(SizeType weight)
        {{
            if (weight == 0 || candidates_.size() >= {lim}u) {{ return false; }}
            candidates_.push_back(Candidate{{ weight, weight }});
            total_ += weight;
            return true;
        }}

        /// <summary>取得候选数量。</summary>
        /// <returns>候选个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept {{ return candidates_.size(); }}

        /// <summary>取得总权重。</summary>
        /// <returns>权重和。</returns>
        [[nodiscard]] SizeType TotalWeight() const noexcept {{ return total_; }}

        /// <summary>按加权轮询选取候选下标（平滑权重递减算法）。</summary>
        /// <returns>候选下标；无候选返回 -1。</returns>
        [[nodiscard]] Int32 Pick()
        {{
            if (candidates_.empty()) {{ return -1; }}
            SizeType best = 0;
            for (SizeType i = 0; i < candidates_.size(); ++i)
            {{
                candidates_[i].Current += candidates_[i].Weight;
                if (candidates_[i].Current > candidates_[best].Current) {{ best = i; }}
            }}
            candidates_[best].Current -= total_;
            ++picks_;
            return static_cast<Int32>(best);
        }}

        /// <summary>取得累计选取次数。</summary>
        /// <returns>选取计数。</returns>
        [[nodiscard]] SizeType Picks() const noexcept {{ return picks_; }}

        /// <summary>清空候选。</summary>
        void Clear() noexcept
        {{
            candidates_.clear();
            total_ = 0;
            picks_ = 0;
        }}

    private:
        /// <summary>候选条目。</summary>
        struct Candidate final
        {{
            /// <summary>静态权重。</summary>
            SizeType Weight;
            /// <summary>平滑当前权重。</summary>
            SizeType Current;
        }};
        /// <summary>候选列表。</summary>
        std::vector<Candidate> candidates_;
        /// <summary>总权重。</summary>
        SizeType total_ = 0;
        /// <summary>选取计数。</summary>
        SizeType picks_ = 0;
    }};
"""


def render_RingJournal(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "带序号的环形追加日志") + f"""        /// <summary>构造环形日志。</summary>
        /// <param name="capacity">环形槽数。</param>
        explicit {n}(SizeType capacity = {lim}u) noexcept
            : capacity_(capacity < {lim}u ? capacity : {lim}u) {{}}

        /// <summary>取得槽数。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept {{ return capacity_; }}

        /// <summary>取得最新序号（从 1 开始，0 表示空日志）。</summary>
        /// <returns>最新序号。</returns>
        [[nodiscard]] UInt64 LatestSeq() const noexcept {{ return latest_; }}

        /// <summary>取得被覆盖的条目数。</summary>
        /// <returns>覆盖计数。</returns>
        [[nodiscard]] SizeType Overwritten() const noexcept {{ return overwritten_; }}

        /// <summary>追加一条记录并返回其序号。</summary>
        /// <param name="payload">记录负载。</param>
        /// <returns>新序号。</returns>
        UInt64 Append(Int64 payload)
        {{
            ++latest_;
            const SizeType slot = static_cast<SizeType>((latest_ - 1u) % capacity_);
            if (filled_ == capacity_) {{ ++overwritten_; }}
            else {{ ++filled_; }}
            slots_[slot] = payload;
            return latest_;
        }}

        /// <summary>按序号读取记录。</summary>
        /// <param name="seq">条目序号。</param>
        /// <param name="output">输出负载。</param>
        /// <returns>序号仍在窗口内返回 true。</returns>
        [[nodiscard]] bool At(UInt64 seq, Int64& output) const
        {{
            if (seq == 0 || seq > latest_ || latest_ - seq >= capacity_)
            {{
                return false;
            }}
            const SizeType slot = static_cast<SizeType>((seq - 1u) % capacity_);
            output = slots_[slot];
            return true;
        }}

        /// <summary>清空日志。</summary>
        void Clear() noexcept
        {{
            latest_ = 0;
            filled_ = 0;
            overwritten_ = 0;
        }}

    private:
        /// <summary>槽数。</summary>
        SizeType capacity_;
        /// <summary>环形槽数据。</summary>
        std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>({lim}u < 4096u ? {lim}u : 4096u), 0);
        /// <summary>最新序号。</summary>
        UInt64 latest_ = 0;
        /// <summary>已填充槽数。</summary>
        SizeType filled_ = 0;
        /// <summary>覆盖计数。</summary>
        SizeType overwritten_ = 0;
    }};
"""


def render_DeltaEncoder(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "Delta + ZigZag 变长字节流编解码") + f"""        /// <summary>构造编解码器。</summary>
        {n}() noexcept = default;

        /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
        /// <returns>字节长度。</returns>
        [[nodiscard]] SizeType LastEncodedBytes() const noexcept {{ return lastBytes_; }}

        /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
        /// <param name="values">输入序列（长度不超过 {lim}）。</param>
        /// <param name="output">输出字节容器。</param>
        /// <returns>编码成功返回 true。</returns>
        [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                                  std::vector<UInt8>& output) const
        {{
            output.clear();
            if (values.size() > {lim}u) {{ return false; }}
            Int64 previous = 0;
            for (Int64 value : values)
            {{
                const Int64 delta = value - previous;
                previous = value;
                const UInt64 zigzag = static_cast<UInt64>((delta << 1) ^ (delta >> 63));
                UInt64 rest = zigzag;
                while (rest >= 0x80u)
                {{
                    output.push_back(static_cast<UInt8>((rest & 0x7Fu) | 0x80u));
                    rest >>= 7;
                }}
                output.push_back(static_cast<UInt8>(rest));
            }}
            return true;
        }}

        /// <summary>从字节流解码回整数序列。</summary>
        /// <param name="bytes">编码字节流。</param>
        /// <param name="output">输出序列。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] bool Decode(const std::vector<UInt8>& bytes,
                                  std::vector<Int64>& output) const
        {{
            output.clear();
            Int64 previous = 0;
            SizeType i = 0;
            while (i < bytes.size())
            {{
                UInt64 zigzag = 0;
                int shift = 0;
                while (i < bytes.size())
                {{
                    const UInt8 byte = bytes[i++];
                    zigzag |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                    if ((byte & 0x80u) == 0) {{ break; }}
                    shift += 7;
                    if (shift > 63) {{ return false; }}
                }}
                const Int64 delta = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1u) + 1u));
                previous += delta;
                output.push_back(previous);
            }}
            return true;
        }}

        /// <summary>记录一次编码的字节长度（供统计用）。</summary>
        /// <param name="bytes">编码结果长度。</param>
        void NoteEncoded(SizeType bytes) noexcept {{ lastBytes_ = bytes; }}

        /// <summary>取得编码上限。</summary>
        /// <returns>序列长度上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept {{ return {lim}u; }}

    private:
        /// <summary>上次编码字节长度。</summary>
        SizeType lastBytes_ = 0;
    }};
"""


def render_BitPacker(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "定宽位打包与解包") + f"""        /// <summary>构造位打包器。</summary>
        {n}() noexcept = default;

        /// <summary>取得单批元素上限。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept {{ return {lim}u; }}

        /// <summary>计算容纳 maxValue 所需位宽。</summary>
        /// <param name="maxValue">最大非负值。</param>
        /// <returns>位宽（0 值至少 1 位）。</returns>
        [[nodiscard]] static SizeType BitsFor(UInt32 maxValue) noexcept
        {{
            SizeType bits = 1;
            while (maxValue > 1u) {{ maxValue >>= 1; ++bits; }}
            return bits;
        }}

        /// <summary>按固定位宽把无符号序列打包为字节流。</summary>
        /// <param name="values">输入值序列。</param>
        /// <param name="bits">位宽（1..32）。</param>
        /// <param name="output">输出字节容器。</param>
        /// <returns>打包成功返回 true。</returns>
        [[nodiscard]] static bool Pack(const std::vector<UInt32>& values, SizeType bits,
                                       std::vector<UInt8>& output)
        {{
            output.clear();
            if (bits == 0 || bits > 32 || values.size() > {lim}u) {{ return false; }}
            UInt64 accumulator = 0;
            SizeType used = 0;
            for (UInt32 value : values)
            {{
                accumulator |= static_cast<UInt64>(value) << used;
                used += bits;
                while (used >= 8u)
                {{
                    output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                    accumulator >>= 8;
                    used -= 8u;
                }}
            }}
            if (used > 0u) {{ output.push_back(static_cast<UInt8>(accumulator & 0xFFu)); }}
            return true;
        }}

        /// <summary>按固定位宽从字节流解包出序列。</summary>
        /// <param name="bytes">打包字节流。</param>
        /// <param name="count">期望元素个数。</param>
        /// <param name="bits">位宽。</param>
        /// <param name="output">输出序列。</param>
        /// <returns>解包成功返回 true。</returns>
        [[nodiscard]] static bool Unpack(const std::vector<UInt8>& bytes, SizeType count,
                                         SizeType bits, std::vector<UInt32>& output)
        {{
            output.clear();
            if (bits == 0 || bits > 32 || count > {lim}u) {{ return false; }}
            const SizeType need = (count * bits + 7u) / 8u;
            if (bytes.size() < need) {{ return false; }}
            UInt64 accumulator = 0;
            SizeType used = 0;
            SizeType index = 0;
            for (UInt8 byte : bytes)
            {{
                accumulator |= static_cast<UInt64>(byte) << used;
                used += 8u;
                while (used >= bits && index < count)
                {{
                    const UInt64 mask = bits >= 64u ? ~0ULL : ((1ULL << bits) - 1u);
                    output.push_back(static_cast<UInt32>(accumulator & mask));
                    accumulator >>= bits;
                    used -= bits;
                    ++index;
                }}
            }}
            return index == count;
        }}
    }};
"""


def render_RunLengthCodec(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "字节游程编码与解码") + f"""        /// <summary>游程条目。</summary>
        struct Run final
        {{
            /// <summary>字节值。</summary>
            UInt8 Value = 0;
            /// <summary>重复次数（1..255）。</summary>
            SizeType Count = 0;
        }};

        /// <summary>构造编解码器。</summary>
        {n}() noexcept = default;

        /// <summary>取得输入长度上限。</summary>
        /// <returns>长度上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxInput() noexcept {{ return {lim}u; }}

        /// <summary>对字节序列做游程编码。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="runs">输出游程列表。</param>
        /// <returns>编码成功返回 true。</returns>
        [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                         std::vector<Run>& runs)
        {{
            runs.clear();
            if (data.size() > {lim}u) {{ return false; }}
            SizeType i = 0;
            while (i < data.size())
            {{
                const UInt8 value = data[i];
                SizeType count = 1;
                while (i + count < data.size() && data[i + count] == value && count < 255u)
                {{
                    ++count;
                }}
                runs.push_back(Run{{ value, count }});
                i += count;
            }}
            return true;
        }}

        /// <summary>从游程列表还原字节序列。</summary>
        /// <param name="runs">游程列表。</param>
        /// <param name="output">输出字节。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] static bool Decode(const std::vector<Run>& runs,
                                         std::vector<UInt8>& output)
        {{
            output.clear();
            for (const Run& run : runs)
            {{
                if (run.Count == 0 || run.Count > 255u) {{ return false; }}
                output.insert(output.end(), run.Count, run.Value);
            }}
            return output.size() <= {lim}u;
        }}

        /// <summary>计算压缩后的游程条目数。</summary>
        /// <param name="runs">游程列表。</param>
        /// <returns>条目数。</returns>
        [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
        {{
            return runs.size() * 2u;
        }}
    }};
"""


def render_TopKSelector(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "有界 Top-K 大顶堆") + f"""        /// <summary>构造 Top-K 选择器。</summary>
        /// <param name="k">保留的最大条数（不超过 {lim}）。</param>
        explicit {n}(SizeType k = 8) noexcept
            : k_(k < {lim}u ? k : {lim}u) {{}}

        /// <summary>取得 K 值。</summary>
        /// <returns>保留条数。</returns>
        [[nodiscard]] SizeType K() const noexcept {{ return k_; }}

        /// <summary>取得已加入样本数。</summary>
        /// <returns>样本总数。</returns>
        [[nodiscard]] SizeType Total() const noexcept {{ return total_; }}

        /// <summary>加入一个样本。</summary>
        /// <param name="value">样本值。</param>
        void Push(Int64 value)
        {{
            ++total_;
            if (heap_.size() < k_)
            {{
                heap_.push_back(value);
                SiftUp(heap_.size() - 1u);
                return;
            }}
            if (heap_.empty() || value <= heap_[0]) {{ return; }}
            heap_[0] = value;
            SiftDown(0);
        }}

        /// <summary>取得当前 Top-K（未排序，堆序）。</summary>
        /// <returns>样本数组。</returns>
        [[nodiscard]] const std::vector<Int64>& Items() const noexcept {{ return heap_; }}

        /// <summary>取得当前最小门槛值（堆顶）。</summary>
        /// <returns>门槛值；无样本返回 0。</returns>
        [[nodiscard]] Int64 Threshold() const noexcept
        {{
            return heap_.empty() ? 0 : heap_[0];
        }}

        /// <summary>清空样本。</summary>
        void Reset() noexcept
        {{
            heap_.clear();
            total_ = 0;
        }}

    private:
        /// <summary>上浮调整小顶堆。</summary>
        /// <param name="index">起始下标。</param>
        void SiftUp(SizeType index)
        {{
            while (index > 0u)
            {{
                const SizeType parent = (index - 1u) / 2u;
                if (heap_[parent] <= heap_[index]) {{ break; }}
                std::swap(heap_[parent], heap_[index]);
                index = parent;
            }}
        }}

        /// <summary>下沉调整小顶堆。</summary>
        /// <param name="index">起始下标。</param>
        void SiftDown(SizeType index)
        {{
            for (;;)
            {{
                const SizeType left = index * 2u + 1u;
                const SizeType right = left + 1u;
                SizeType smallest = index;
                if (left < heap_.size() && heap_[left] < heap_[smallest]) {{ smallest = left; }}
                if (right < heap_.size() && heap_[right] < heap_[smallest]) {{ smallest = right; }}
                if (smallest == index) {{ break; }}
                std::swap(heap_[smallest], heap_[index]);
                index = smallest;
            }}
        }}

        /// <summary>保留条数。</summary>
        SizeType k_;
        /// <summary>小顶堆（堆顶为当前第 K 大）。</summary>
        std::vector<Int64> heap_;
        /// <summary>样本总数。</summary>
        SizeType total_ = 0;
    }};
"""


def render_MovingVariance(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "流式均值与方差（sum/sumSq 单遍累加）") + f"""        /// <summary>构造统计器。</summary>
        {n}() noexcept = default;

        /// <summary>取得样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept {{ return count_; }}

        /// <summary>取得当前均值。</summary>
        /// <returns>均值；无样本为 0。</returns>
        [[nodiscard]] Float64 Mean() const noexcept
        {{
            return count_ == 0u ? 0.0 : sum_ / static_cast<Float64>(count_);
        }}

        /// <summary>取得样本方差（无偏，n-1）。</summary>
        /// <returns>方差；样本数不足 2 时为 0。</returns>
        [[nodiscard]] Float64 Variance() const noexcept
        {{
            if (count_ < 2u) {{ return 0.0; }}
            const Float64 count = static_cast<Float64>(count_);
            const Float64 mean = sum_ / count;
            const Float64 total = sumSq_ - count * mean * mean;
            const Float64 value = total / (count - 1.0);
            return value > 0.0 ? value : 0.0;
        }}

        /// <summary>取得总体方差（n）。</summary>
        /// <returns>方差。</returns>
        [[nodiscard]] Float64 PopulationVariance() const noexcept
        {{
            if (count_ == 0u) {{ return 0.0; }}
            const Float64 mean = sum_ / static_cast<Float64>(count_);
            const Float64 value = sumSq_ / static_cast<Float64>(count_) - mean * mean;
            return value > 0.0 ? value : 0.0;
        }}

        /// <summary>加入一个样本（单遍累加，无逐样本依赖链）。</summary>
        /// <param name="value">样本值。</param>
        void Push(Float64 value)
        {{
            sum_ += value;
            sumSq_ += value * value;
            ++count_;
        }}

        /// <summary>合并另一个统计器。</summary>
        /// <param name="other">另一统计器。</param>
        void Merge(const {n}& other)
        {{
            sum_ += other.sum_;
            sumSq_ += other.sumSq_;
            count_ += other.count_;
        }}

        /// <summary>清空统计。</summary>
        void Reset() noexcept
        {{
            sum_ = 0.0;
            sumSq_ = 0.0;
            count_ = 0;
        }}

    private:
        /// <summary>样本数。</summary>
        SizeType count_ = 0;
        /// <summary>样本和。</summary>
        Float64 sum_ = 0.0;
        /// <summary>样本平方和。</summary>
        Float64 sumSq_ = 0.0;
    }};
"""


def render_ExponentialSmoother(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "指数加权滑动平均") + f"""        /// <summary>构造平滑器。</summary>
        /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
        explicit {n}(Float64 alpha = 0.5) noexcept
            : alpha_(alpha > 0.0 && alpha <= 1.0 ? alpha : 0.5) {{}}

        /// <summary>取得平滑系数。</summary>
        /// <returns>系数值。</returns>
        [[nodiscard]] Float64 Alpha() const noexcept {{ return alpha_; }}

        /// <summary>取得当前平滑值。</summary>
        /// <returns>平滑值；未初始化为 0。</returns>
        [[nodiscard]] Float64 Value() const noexcept {{ return value_; }}

        /// <summary>判断是否已有样本。</summary>
        /// <returns>已喂入样本返回 true。</returns>
        [[nodiscard]] bool HasValue() const noexcept {{ return primed_; }}

        /// <summary>取得累计喂入样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept {{ return count_; }}

        /// <summary>喂入一个新样本。</summary>
        /// <param name="sample">样本值。</param>
        void Push(Float64 sample)
        {{
            if (!primed_)
            {{
                value_ = sample;
                primed_ = true;
            }}
            else
            {{
                value_ = alpha_ * sample + (1.0 - alpha_) * value_;
            }}
            ++count_;
        }}

        /// <summary>重置并指定种子值。</summary>
        /// <param name="seed">初始平滑值。</param>
        void Reset(Float64 seed = 0.0) noexcept
        {{
            value_ = seed;
            primed_ = seed != 0.0;
            count_ = 0;
        }}

        /// <summary>取得平滑上限（与 {lim} 对齐的文档常量）。</summary>
        /// <returns>名义上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept {{ return {lim}u; }}

    private:
        /// <summary>平滑系数。</summary>
        Float64 alpha_;
        /// <summary>当前平滑值。</summary>
        Float64 value_ = 0.0;
        /// <summary>是否已初始化。</summary>
        bool primed_ = false;
        /// <summary>样本数。</summary>
        SizeType count_ = 0;
    }};
"""


def render_HistogramBuckets(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "等距分桶直方图") + f"""        /// <summary>构造直方图。</summary>
        /// <param name="lower">下界（含）。</param>
        /// <param name="upper">上界（不含）。</param>
        {n}(Float64 lower = 0.0, Float64 upper = static_cast<Float64>({lim}))
            : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
        {{
            width_ = (upper_ - lower_) / static_cast<Float64>({lim});
        }}

        /// <summary>取得桶数量。</summary>
        /// <returns>桶数。</returns>
        [[nodiscard]] static constexpr SizeType BucketCount() noexcept {{ return {lim}u; }}

        /// <summary>取得桶宽。</summary>
        /// <returns>每桶宽度。</returns>
        [[nodiscard]] Float64 Width() const noexcept {{ return width_; }}

        /// <summary>取得下界。</summary>
        /// <returns>下界。</returns>
        [[nodiscard]] Float64 Lower() const noexcept {{ return lower_; }}

        /// <summary>取得落入桶内的样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType InnerCount() const noexcept {{ return inner_; }}

        /// <summary>取得低于下界的样本数。</summary>
        /// <returns>下溢计数。</returns>
        [[nodiscard]] SizeType Underflow() const noexcept {{ return under_; }}

        /// <summary>取得高于上界的样本数。</summary>
        /// <returns>上溢计数。</returns>
        [[nodiscard]] SizeType Overflow() const noexcept {{ return over_; }}

        /// <summary>加入一个样本。</summary>
        /// <param name="value">样本值。</param>
        void Add(Float64 value)
        {{
            if (value < lower_) {{ ++under_; return; }}
            if (value >= upper_) {{ ++over_; return; }}
            SizeType index = static_cast<SizeType>((value - lower_) / width_);
            if (index >= {lim}u) {{ index = {lim}u - 1u; }}
            ++buckets_[index];
            ++inner_;
        }}

        /// <summary>取得指定桶计数。</summary>
        /// <param name="index">桶下标。</param>
        /// <returns>计数；越界返回 0。</returns>
        [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
        {{
            return index < {lim}u ? buckets_[index] : 0u;
        }}

        /// <summary>取得最高桶计数。</summary>
        /// <returns>峰值计数。</returns>
        [[nodiscard]] SizeType Peak() const noexcept
        {{
            SizeType best = 0;
            for (SizeType i = 0; i < {lim}u; ++i)
            {{
                if (buckets_[i] > best) {{ best = buckets_[i]; }}
            }}
            return best;
        }}

        /// <summary>清空直方图。</summary>
        void Clear() noexcept
        {{
            for (SizeType i = 0; i < {lim}u; ++i) {{ buckets_[i] = 0; }}
            inner_ = 0;
            under_ = 0;
            over_ = 0;
        }}

    private:
        /// <summary>下界。</summary>
        Float64 lower_;
        /// <summary>上界。</summary>
        Float64 upper_;
        /// <summary>桶宽。</summary>
        Float64 width_ = 1.0;
        /// <summary>桶计数。</summary>
        SizeType buckets_[{lim}] = {{}};
        /// <summary>桶内样本数。</summary>
        SizeType inner_ = 0;
        /// <summary>下溢样本数。</summary>
        SizeType under_ = 0;
        /// <summary>上溢样本数。</summary>
        SizeType over_ = 0;
    }};
"""


def render_UniqueCounter(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "基于指纹表的近似去重计数") + f"""        /// <summary>构造去重计数器。</summary>
        /// <param name="capacity">指纹槽数（不超过 {lim}）。</param>
        explicit {n}(SizeType capacity = {lim}u) noexcept
            : capacity_(capacity < {lim}u ? capacity : {lim}u) {{}}

        /// <summary>取得去重结果。</summary>
        /// <returns>唯一指纹数。</returns>
        [[nodiscard]] SizeType Unique() const noexcept {{ return unique_; }}

        /// <summary>取得喂入总数。</summary>
        /// <returns>喂入计数。</returns>
        [[nodiscard]] SizeType Total() const noexcept {{ return total_; }}

        /// <summary>取得指纹槽数。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept {{ return capacity_; }}

        /// <summary>判断是否已饱和（无法再登记新指纹）。</summary>
        /// <returns>饱和返回 true。</returns>
        [[nodiscard]] bool Saturated() const noexcept {{ return saturated_; }}

        /// <summary>喂入一个键，按 64 位指纹登记。</summary>
        /// <param name="key">整数键。</param>
        void Add(Int64 key)
        {{
            ++total_;
            const UInt64 fingerprint = Fingerprint(key);
            for (SizeType probe = 0; probe < capacity_; ++probe)
            {{
                const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
                if (slots_[slot] == fingerprint) {{ return; }}
                if (!used_[slot])
                {{
                    used_[slot] = true;
                    slots_[slot] = fingerprint;
                    ++unique_;
                    if (unique_ == capacity_) {{ saturated_ = true; }}
                    return;
                }}
            }}
            saturated_ = true;
        }}

        /// <summary>判断键的指纹是否已登记。</summary>
        /// <param name="key">整数键。</param>
        /// <returns>已登记返回 true。</returns>
        [[nodiscard]] bool Contains(Int64 key) const noexcept
        {{
            const UInt64 fingerprint = Fingerprint(key);
            for (SizeType probe = 0; probe < capacity_; ++probe)
            {{
                const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
                if (!used_[slot]) {{ return false; }}
                if (slots_[slot] == fingerprint) {{ return true; }}
            }}
            return false;
        }}

        /// <summary>清空指纹表。</summary>
        void Reset() noexcept
        {{
            for (SizeType i = 0; i < capacity_; ++i) {{ used_[i] = false; }}
            unique_ = 0;
            total_ = 0;
            saturated_ = false;
        }}

    private:
        /// <summary>计算键的 FNV-1a 64 位指纹。</summary>
        /// <param name="key">整数键。</param>
        /// <returns>指纹值。</returns>
        [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
        {{
            UInt64 hash = 14695981039346656037ULL;
            for (int i = 0; i < 8; ++i)
            {{
                hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
                hash *= 1099511628211ULL;
            }}
            return hash;
        }}

        /// <summary>槽数。</summary>
        SizeType capacity_;
        /// <summary>指纹槽。</summary>
        std::vector<UInt64> slots_ = std::vector<UInt64>({lim}u < 4096u ? {lim}u : 4096u, 0);
        /// <summary>占用标记。</summary>
        std::vector<UInt8> used_ = std::vector<UInt8>({lim}u < 4096u ? {lim}u : 4096u, 0);
        /// <summary>唯一指纹数。</summary>
        SizeType unique_ = 0;
        /// <summary>喂入总数。</summary>
        SizeType total_ = 0;
        /// <summary>饱和标记。</summary>
        bool saturated_ = false;
    }};
"""


def render_LeaseManager(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "时间片租约授予与回收") + f"""        /// <summary>构造租约管理器。</summary>
        /// <param name="maxActive">最大并发租约数（不超过 {lim}）。</param>
        explicit {n}(SizeType maxActive = {lim}u) noexcept
            : maxActive_(maxActive < {lim}u ? maxActive : {lim}u) {{}}

        /// <summary>取得最大并发租约数。</summary>
        /// <returns>上限值。</returns>
        [[nodiscard]] SizeType MaxActive() const noexcept {{ return maxActive_; }}

        /// <summary>取得当前活跃租约数。</summary>
        /// <returns>活跃数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept {{ return leases_.size(); }}

        /// <summary>取得累计过期租约数。</summary>
        /// <returns>过期计数。</returns>
        [[nodiscard]] SizeType Expired() const noexcept {{ return expired_; }}

        /// <summary>授予租约。</summary>
        /// <param name="holder">持有者编号。</param>
        /// <param name="ttl">存活时长（tick 数）。</param>
        /// <returns>授予成功返回 true。</returns>
        bool Grant(Int64 holder, Int64 ttl)
        {{
            if (ttl <= 0 || leases_.size() >= maxActive_) {{ return false; }}
            leases_.push_back(Lease{{ holder, ttl }});
            ++granted_;
            return true;
        }}

        /// <summary>续租指定持有者的全部租约。</summary>
        /// <param name="holder">持有者编号。</param>
        /// <param name="extra">续期时长。</param>
        /// <returns>至少续约一条返回 true。</returns>
        bool Renew(Int64 holder, Int64 extra)
        {{
            bool renewed = false;
            for (Lease& lease : leases_)
            {{
                if (lease.Holder == holder)
                {{
                    lease.Ticks += extra;
                    renewed = true;
                }}
            }}
            return renewed;
        }}

        /// <summary>推进一个时间片，回收到期租约。</summary>
        void Tick()
        {{
            SizeType write = 0;
            for (SizeType i = 0; i < leases_.size(); ++i)
            {{
                if (leases_[i].Ticks > 1) {{ leases_[i].Ticks -= 1; }}
                else {{ ++expired_; continue; }}
                leases_[write++] = leases_[i];
            }}
            leases_.resize(write);
        }}

        /// <summary>判断持有者是否持有活跃租约。</summary>
        /// <param name="holder">持有者编号。</param>
        /// <returns>持有返回 true。</returns>
        [[nodiscard]] bool Holds(Int64 holder) const noexcept
        {{
            for (const Lease& lease : leases_)
            {{
                if (lease.Holder == holder) {{ return true; }}
            }}
            return false;
        }}

        /// <summary>取得累计授予次数。</summary>
        /// <returns>授予计数。</returns>
        [[nodiscard]] SizeType Granted() const noexcept {{ return granted_; }}

        /// <summary>清空租约。</summary>
        void Clear() noexcept
        {{
            leases_.clear();
            expired_ = 0;
            granted_ = 0;
        }}

    private:
        /// <summary>租约条目。</summary>
        struct Lease final
        {{
            /// <summary>持有者编号。</summary>
            Int64 Holder;
            /// <summary>剩余存活时长。</summary>
            Int64 Ticks;
        }};
        /// <summary>最大并发数。</summary>
        SizeType maxActive_;
        /// <summary>活跃租约。</summary>
        std::vector<Lease> leases_;
        /// <summary>过期计数。</summary>
        SizeType expired_ = 0;
        /// <summary>授予计数。</summary>
        SizeType granted_ = 0;
    }};
"""


def render_QuotaTracker(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "周期配额窗口") + f"""        /// <summary>构造配额跟踪器。</summary>
        /// <param name="quota">每窗口配额。</param>
        /// <param name="windowTicks">窗口长度（tick 数）。</param>
        {n}(Int64 quota = {lim}, Int64 windowTicks = 100) noexcept
            : quota_(quota), window_(windowTicks > 0 ? windowTicks : 1) {{}}

        /// <summary>取得配额上限。</summary>
        /// <returns>配额值。</returns>
        [[nodiscard]] Int64 Quota() const noexcept {{ return quota_; }}

        /// <summary>取得窗口长度。</summary>
        /// <returns>窗口 tick 数。</returns>
        [[nodiscard]] Int64 Window() const noexcept {{ return window_; }}

        /// <summary>取得本窗口已用量。</summary>
        /// <returns>已用量。</returns>
        [[nodiscard]] Int64 Used() const noexcept {{ return used_; }}

        /// <summary>取得本窗口剩余量。</summary>
        /// <returns>剩余量。</returns>
        [[nodiscard]] Int64 Remaining() const noexcept
        {{
            return used_ >= quota_ ? 0 : quota_ - used_;
        }}

        /// <summary>取得历史窗口数。</summary>
        /// <returns>窗口轮转次数。</returns>
        [[nodiscard]] SizeType Windows() const noexcept {{ return windows_; }}

        /// <summary>在当前窗口内消耗配额。</summary>
        /// <param name="amount">请求量。</param>
        /// <returns>配额足够返回 true。</returns>
        bool Consume(Int64 amount)
        {{
            if (amount < 0 || used_ + amount > quota_) {{ return false; }}
            used_ += amount;
            return true;
        }}

        /// <summary>推进时间并在窗口滚动时重置配额。</summary>
        /// <param name="ticks">经过的 tick 数。</param>
        void Tick(Int64 ticks = 1)
        {{
            if (ticks <= 0) {{ return; }}
            elapsed_ += ticks;
            while (elapsed_ >= window_)
            {{
                elapsed_ -= window_;
                used_ = 0;
                ++windows_;
            }}
        }}

        /// <summary>重置统计。</summary>
        void Reset() noexcept
        {{
            used_ = 0;
            elapsed_ = 0;
            windows_ = 0;
        }}

    private:
        /// <summary>配额。</summary>
        Int64 quota_;
        /// <summary>窗口长度。</summary>
        Int64 window_;
        /// <summary>本窗口已用量。</summary>
        Int64 used_ = 0;
        /// <summary>当前窗口内经过的 tick。</summary>
        Int64 elapsed_ = 0;
        /// <summary>窗口轮转次数。</summary>
        SizeType windows_ = 0;
    }};
"""


def render_PriorityDeduper(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "按优先级保留的去重表") + f"""        /// <summary>构造去重表。</summary>
        /// <param name="capacity">容量上限。</param>
        explicit {n}(SizeType capacity = {lim}u) noexcept
            : capacity_(capacity < {lim}u ? capacity : {lim}u) {{}}

        /// <summary>取得条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Size() const noexcept {{ return entries_.size(); }}

        /// <summary>取得容量。</summary>
        /// <returns>容量上限。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept {{ return capacity_; }}

        /// <summary>取得被更高优先级覆盖的次数。</summary>
        /// <returns>覆盖计数。</returns>
        [[nodiscard]] SizeType Superseded() const noexcept {{ return superseded_; }}

        /// <summary>登记键与优先级；同键只保留最高优先级。</summary>
        /// <param name="key">整数键。</param>
        /// <param name="priority">优先级（越大越高）。</param>
        /// <returns>新键返回 true；被覆盖返回 false。</returns>
        bool Offer(Int64 key, Int64 priority)
        {{
            for (Entry& entry : entries_)
            {{
                if (entry.Key == key)
                {{
                    if (priority > entry.Priority)
                    {{
                        entry.Priority = priority;
                        ++superseded_;
                    }}
                    return false;
                }}
            }}
            if (entries_.size() >= capacity_)
            {{
                SizeType victim = 0;
                for (SizeType i = 1; i < entries_.size(); ++i)
                {{
                    if (entries_[i].Priority < entries_[victim].Priority) {{ victim = i; }}
                }}
                if (entries_[victim].Priority >= priority) {{ return false; }}
                entries_[victim] = Entry{{ key, priority }};
                return true;
            }}
            entries_.push_back(Entry{{ key, priority }});
            return true;
        }}

        /// <summary>读取键的保留优先级。</summary>
        /// <param name="key">整数键。</param>
        /// <param name="priority">输出优先级。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Best(Int64 key, Int64& priority) const noexcept
        {{
            for (const Entry& entry : entries_)
            {{
                if (entry.Key == key)
                {{
                    priority = entry.Priority;
                    return true;
                }}
            }}
            return false;
        }}

        /// <summary>取得最高优先级键。</summary>
        /// <returns>键值；空表返回 0。</returns>
        [[nodiscard]] Int64 TopKey() const noexcept
        {{
            if (entries_.empty()) {{ return 0; }}
            SizeType best = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {{
                if (entries_[i].Priority > entries_[best].Priority) {{ best = i; }}
            }}
            return entries_[best].Key;
        }}

        /// <summary>删除键。</summary>
        /// <param name="key">整数键。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(Int64 key)
        {{
            for (SizeType i = 0; i < entries_.size(); ++i)
            {{
                if (entries_[i].Key == key)
                {{
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }}
            }}
            return false;
        }}

        /// <summary>清空。</summary>
        void Clear() noexcept
        {{
            entries_.clear();
            superseded_ = 0;
        }}

    private:
        /// <summary>条目。</summary>
        struct Entry final
        {{
            /// <summary>键。</summary>
            Int64 Key;
            /// <summary>优先级。</summary>
            Int64 Priority;
        }};
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>条目表。</summary>
        std::vector<Entry> entries_;
        /// <summary>覆盖计数。</summary>
        SizeType superseded_ = 0;
    }};
"""


def render_ShadowBuffer(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "读写分离双缓冲") + f"""        /// <summary>构造双缓冲。</summary>
        /// <param name="capacity">单侧容量。</param>
        explicit {n}(SizeType capacity = {lim}u) noexcept
            : capacity_(capacity < {lim}u ? capacity : {lim}u) {{}}

        /// <summary>取得单侧容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept {{ return capacity_; }}

        /// <summary>取得已发布侧元素数。</summary>
        /// <returns>发布数量。</returns>
        [[nodiscard]] SizeType FrontSize() const noexcept {{ return front_.size(); }}

        /// <summary>取得待发布元素数。</summary>
        /// <returns>写入数量。</returns>
        [[nodiscard]] SizeType PendingSize() const noexcept {{ return back_.size(); }}

        /// <summary>取得累计发布次数。</summary>
        /// <returns>提交计数。</returns>
        [[nodiscard]] SizeType Commits() const noexcept {{ return commits_; }}

        /// <summary>向待发布侧追加元素。</summary>
        /// <param name="value">元素值。</param>
        /// <returns>容量未满返回 true。</returns>
        bool Write(Int64 value)
        {{
            if (back_.size() >= capacity_) {{ return false; }}
            back_.push_back(value);
            return true;
        }}

        /// <summary>把待发布侧发布为读侧（交换双缓冲）。</summary>
        void Commit()
        {{
            front_.swap(back_);
            back_.clear();
            ++commits_;
        }}

        /// <summary>读取已发布侧元素。</summary>
        /// <param name="index">下标。</param>
        /// <returns>元素值；越界返回 0。</returns>
        [[nodiscard]] Int64 Read(SizeType index) const noexcept
        {{
            return index < front_.size() ? front_[index] : 0;
        }}

        /// <summary>清空两侧。</summary>
        void Clear() noexcept
        {{
            front_.clear();
            back_.clear();
            commits_ = 0;
        }}

    private:
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>已发布侧。</summary>
        std::vector<Int64> front_;
        /// <summary>待发布侧。</summary>
        std::vector<Int64> back_;
        /// <summary>提交计数。</summary>
        SizeType commits_ = 0;
    }};
"""


def render_ChunkSplitter(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "定长分块与余量处理") + f"""        /// <summary>构造分块器。</summary>
        /// <param name="chunkSize">块大小。</param>
        explicit {n}(SizeType chunkSize = 16) noexcept
            : chunkSize_(chunkSize > 0 ? chunkSize : 1) {{}}

        /// <summary>取得块大小。</summary>
        /// <returns>块大小。</returns>
        [[nodiscard]] SizeType ChunkSize() const noexcept {{ return chunkSize_; }}

        /// <summary>计算序列的完整块数。</summary>
        /// <param name="length">序列长度。</param>
        /// <returns>完整块数。</returns>
        [[nodiscard]] SizeType FullChunks(SizeType length) const noexcept
        {{
            return length / chunkSize_;
        }}

        /// <summary>计算末尾余量大小。</summary>
        /// <param name="length">序列长度。</param>
        /// <returns>余量字节数。</returns>
        [[nodiscard]] SizeType Remainder(SizeType length) const noexcept
        {{
            return length % chunkSize_;
        }}

        /// <summary>把文本切分为定长块（余量并入最后一块）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>块列表。</returns>
        [[nodiscard]] std::vector<String> Split(const String& text) const
        {{
            std::vector<String> chunks;
            if (text.Length() > {lim}u) {{ return chunks; }}
            for (SizeType i = 0; i < text.Length(); i += chunkSize_)
            {{
                const SizeType take = (i + chunkSize_ <= text.Length())
                    ? chunkSize_ : text.Length() - i;
                chunks.push_back(text.SubString(i, take));
            }}
            return chunks;
        }}

        /// <summary>按块编号提取指定块。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="index">块编号。</param>
        /// <returns>块内容；越界返回空串。</returns>
        [[nodiscard]] String ChunkAt(const String& text, SizeType index) const
        {{
            const SizeType start = index * chunkSize_;
            if (start >= text.Length()) {{ return String(); }}
            const SizeType take = (start + chunkSize_ <= text.Length())
                ? chunkSize_ : text.Length() - start;
            return text.SubString(start, take);
        }}

        /// <summary>取得块数量。</summary>
        /// <param name="length">序列长度。</param>
        /// <returns>块数（含余量块）。</returns>
        [[nodiscard]] SizeType ChunkCount(SizeType length) const noexcept
        {{
            return length == 0u ? 0u : (length + chunkSize_ - 1u) / chunkSize_;
        }}

    private:
        /// <summary>块大小。</summary>
        SizeType chunkSize_;
    }};
"""


def render_HashTree(ctx: dict) -> str:
    n, lim = ctx["name"], ctx["limit"]
    return _header(ctx, "FNV 二叉哈希树（16 叶内）") + f"""        /// <summary>构造哈希树。</summary>
        {n}() noexcept = default;

        /// <summary>取得最大叶子数。</summary>
        /// <returns>叶子上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept {{ return {lim}u; }}

        /// <summary>设置叶子数据并计算其指纹。</summary>
        /// <param name="index">叶子下标。</param>
        /// <param name="value">整数值。</param>
        /// <returns>设置成功返回 true。</returns>
        bool SetLeaf(SizeType index, Int64 value)
        {{
            if (index >= {lim}u) {{ return false; }}
            leaves_[index] = Fingerprint(value);
            if (leafCount_ <= index) {{ leafCount_ = index + 1u; }}
            built_ = false;
            return true;
        }}

        /// <summary>取得叶子数。</summary>
        /// <returns>叶子数量。</returns>
        [[nodiscard]] SizeType LeafCount() const noexcept {{ return leafCount_; }}

        /// <summary>取得树高（0 表示无叶子）。</summary>
        /// <returns>树高。</returns>
        [[nodiscard]] SizeType Height() const noexcept
        {{
            SizeType height = 0;
            SizeType level = leafCount_;
            while (level > 1u) {{ level = (level + 1u) / 2u; ++height; }}
            return height;
        }}

        /// <summary>构建内部节点指纹。</summary>
        void Build()
        {{
            SizeType level = leafCount_;
            SizeType offset = 0;
            SizeType source = 0;
            for (SizeType i = 0; i < level; ++i) {{ nodes_[offset + i] = leaves_[i]; }}
            while (level > 1u)
            {{
                const SizeType next = (level + 1u) / 2u;
                for (SizeType i = 0; i < next; ++i)
                {{
                    const UInt64 left = nodes_[offset + i * 2u];
                    const UInt64 right = (i * 2u + 1u < level)
                        ? nodes_[offset + i * 2u + 1u] : left;
                    nodes_[offset + level + i] = Mix(left, right);
                }}
                offset += level;
                level = next;
            }}
            root_ = level == 0u ? 0u : nodes_[offset];
            built_ = true;
        }}

        /// <summary>取得根指纹（未构建时先构建）。</summary>
        /// <returns>根指纹值。</returns>
        [[nodiscard]] UInt64 Root()
        {{
            if (!built_) {{ Build(); }}
            return root_;
        }}

        /// <summary>取得指定叶子的指纹。</summary>
        /// <param name="index">叶子下标。</param>
        /// <returns>指纹值；越界返回 0。</returns>
        [[nodiscard]] UInt64 LeafHash(SizeType index) const noexcept
        {{
            return index < {lim}u ? leaves_[index] : 0u;
        }}

        /// <summary>清空。</summary>
        void Clear() noexcept
        {{
            leafCount_ = 0;
            root_ = 0;
            built_ = false;
        }}

    private:
        /// <summary>计算 64 位 FNV-1a 指纹。</summary>
        /// <param name="value">整数值。</param>
        /// <returns>指纹。</returns>
        [[nodiscard]] static UInt64 Fingerprint(Int64 value) noexcept
        {{
            UInt64 hash = 14695981039346656037ULL;
            for (int i = 0; i < 8; ++i)
            {{
                hash ^= static_cast<UInt64>(static_cast<UInt8>(value >> (i * 8)));
                hash *= 1099511628211ULL;
            }}
            return hash;
        }}

        /// <summary>混合两个子节点指纹。</summary>
        /// <param name="left">左指纹。</param>
        /// <param name="right">右指纹。</param>
        /// <returns>父指纹。</returns>
        [[nodiscard]] static UInt64 Mix(UInt64 left, UInt64 right) noexcept
        {{
            UInt64 hash = 14695981039346656037ULL;
            for (int i = 0; i < 8; ++i)
            {{
                hash ^= static_cast<UInt8>(left >> (i * 8));
                hash *= 1099511628211ULL;
            }}
            for (int i = 0; i < 8; ++i)
            {{
                hash ^= static_cast<UInt8>(right >> (i * 8));
                hash *= 1099511628211ULL;
            }}
            return hash;
        }}

        /// <summary>叶子指纹。</summary>
        UInt64 leaves_[{lim}] = {{}};
        /// <summary>内部节点缓冲（分层存放）。</summary>
        UInt64 nodes_[{lim} * 2u] = {{}};
        /// <summary>叶子数。</summary>
        SizeType leafCount_ = 0;
        /// <summary>根指纹。</summary>
        UInt64 root_ = 0;
        /// <summary>是否已构建。</summary>
        bool built_ = false;
    }};
"""
