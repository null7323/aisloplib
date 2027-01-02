#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Extension 第三轮（B0301..B0340）全新原型族：概率索引、有序结构与流式治理。

与前两轮 27 个原型（BatchAggregator / DedupWindow / PercentileTracker /
LeakyBucket / WeightedRoundRobin / RingJournal / DeltaEncoder / BitPacker /
RunLengthCodec / TopKSelector / MovingVariance / ExponentialSmoother /
HistogramBuckets / UniqueCounter / LeaseManager / QuotaTracker /
PriorityDeduper / ShadowBuffer / ChunkSplitter / HashTree）完全独立，
也不重复主库算法模块。
"""

from __future__ import annotations

EXT3_ARCHETYPES = [
    "BloomFilterLite",
    "CountMinSketch",
    "CuckooFilter",
    "ConsistentHashRing",
    "FenwickTree",
    "SegmentTree",
    "SparseTable",
    "TriePrefix",
    "RadixSortLite",
    "BoundedHeap",
    "IntervalMerger",
    "BitMatrix",
    "RingBuffer",
    "WatermarkTracker",
    "HeavyHitters",
    "HyperLogLogLite",
    "LruCacheLite",
    "BatchedCommit",
    "SkipListLite",
    "TimeWheel",
]


def _wrap(ctx: dict, description: str, body: str) -> str:
    body = body.replace(ctx["archetype"] + "(", "@NAME@(")
    text = (
        "/// <summary>@TAG@ 域的 @NAME@：@DESC@。</summary>\n"
        "class @NAME@ final\n"
        "{\n"
        "public:\n"
        + body
        + "};\n"
    )
    return (
        text.replace("@NAME@", ctx["name"])
        .replace("@TAG@", ctx["domain"])
        .replace("@DESC@", description)
        .replace("@LIM@", str(ctx["limit"]))
    )


def _render_BloomFilterLite(ctx: dict) -> str:
    return _wrap(ctx, "定宽双哈希布隆过滤器", """        /// <summary>构造空布隆过滤器。</summary>
        BloomFilterLite() noexcept = default;

        /// <summary>取得位数组容量（位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] static constexpr SizeType MaxBits() noexcept { return @LIM@ * 64u; }

        /// <summary>加入一个 64 位键。</summary>
        /// <param name="key">键。</param>
        void Add(UInt64 key) noexcept
        {
            const UInt64 h1 = Mix(key);
            const UInt64 h2 = Mix(key ^ 0x9E3779B97F4A7C15ULL);
            bits_[static_cast<SizeType>(h1 % MaxBits()) >> 6] |=
                1ULL << (static_cast<SizeType>(h1 % MaxBits()) & 63u);
            bits_[static_cast<SizeType>(h2 % MaxBits()) >> 6] |=
                1ULL << (static_cast<SizeType>(h2 % MaxBits()) & 63u);
            ++count_;
        }

        /// <summary>判断键是否可能存在（可能出现误判，绝不漏判）。</summary>
        /// <param name="key">键。</param>
        /// <returns>可能存在返回 true。</returns>
        [[nodiscard]] bool Contains(UInt64 key) const noexcept
        {
            const UInt64 h1 = Mix(key);
            const UInt64 h2 = Mix(key ^ 0x9E3779B97F4A7C15ULL);
            const SizeType p1 = static_cast<SizeType>(h1 % MaxBits());
            const SizeType p2 = static_cast<SizeType>(h2 % MaxBits());
            return (bits_[p1 >> 6] & (1ULL << (p1 & 63u))) != 0ULL &&
                   (bits_[p2 >> 6] & (1ULL << (p2 & 63u))) != 0ULL;
        }

        /// <summary>取得已加入的键数。</summary>
        /// <returns>加入次数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>清空位数组与计数。</summary>
        void Clear() noexcept
        {
            for (UInt64& word : bits_) { word = 0ULL; }
            count_ = 0;
        }

    private:
        /// <summary>64 位整数雪崩混合。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>混合后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Mix(UInt64 value) noexcept
        {
            value ^= value >> 30;
            value *= 0xBF58476D1CE4E5B9ULL;
            value ^= value >> 27;
            value *= 0x94D049BB133111EBULL;
            value ^= value >> 31;
            return value;
        }

        /// <summary>位数组。</summary>
        UInt64 bits_[@LIM@] = {};
        /// <summary>加入键数。</summary>
        SizeType count_ = 0;
""")


def _render_CountMinSketch(ctx: dict) -> str:
    return _wrap(ctx, "计数最小频率草图", """        /// <summary>构造频率草图。</summary>
        CountMinSketch() noexcept = default;

        /// <summary>取得草图行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return @LIM@; }

        /// <summary>取得每行桶数。</summary>
        /// <returns>桶数。</returns>
        [[nodiscard]] static constexpr SizeType Width() noexcept { return 32u; }

        /// <summary>为键增加权重。</summary>
        /// <param name="key">键。</param>
        /// <param name="weight">增量（非负）。</param>
        void Add(UInt64 key, SizeType weight = 1u) noexcept
        {
            for (SizeType row = 0; row < MaxRows(); ++row)
            {
                const SizeType col = Bucket(row, key);
                SizeType& cell = table_[row][col];
                constexpr SizeType Ceiling = 0x3FFFFFFFu;
                cell = cell > Ceiling - weight ? Ceiling : cell + weight;
            }
            ++count_;
        }

        /// <summary>估计键的累计频率（不低于真实值）。</summary>
        /// <param name="key">键。</param>
        /// <returns>频率估计值。</returns>
        [[nodiscard]] SizeType Estimate(UInt64 key) const noexcept
        {
            SizeType best = table_[0][Bucket(0, key)];
            for (SizeType row = 1; row < MaxRows(); ++row)
            {
                const SizeType value = table_[row][Bucket(row, key)];
                if (value < best) { best = value; }
            }
            return best;
        }

        /// <summary>取得累计更新次数。</summary>
        /// <returns>更新次数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>清空草图。</summary>
        void Clear() noexcept
        {
            for (SizeType row = 0; row < MaxRows(); ++row)
            {
                for (SizeType col = 0; col < Width(); ++col) { table_[row][col] = 0; }
            }
            count_ = 0;
        }

    private:
        /// <summary>计算某一行的桶下标。</summary>
        /// <param name="row">行号。</param>
        /// <param name="key">键。</param>
        /// <returns>桶下标。</returns>
        [[nodiscard]] static SizeType Bucket(SizeType row, UInt64 key) noexcept
        {
            UInt64 hash = key ^ (static_cast<UInt64>(row + 1u) * 0x9E3779B97F4A7C15ULL);
            hash ^= hash >> 33;
            hash *= 0xFF51AFD7ED558CCDULL;
            hash ^= hash >> 33;
            return static_cast<SizeType>(hash & (Width() - 1u));
        }

        /// <summary>计数表。</summary>
        SizeType table_[@LIM@][32u] = {};
        /// <summary>累计更新次数。</summary>
        SizeType count_ = 0;
""")


def _render_CuckooFilter(ctx: dict) -> str:
    return _wrap(ctx, "可删除指纹布谷鸟过滤器", """        /// <summary>构造空指纹表。</summary>
        CuckooFilter() noexcept = default;

        /// <summary>取得双桶槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return @LIM@; }

        /// <summary>尝试插入一个键。</summary>
        /// <param name="key">键。</param>
        /// <returns>插入成功返回 true；表满或已存在返回 false。</returns>
        bool Insert(UInt64 key)
        {
            const UInt16 fp = Fingerprint(key);
            const SizeType i1 = Bucket1(key);
            const SizeType i2 = AltBucket(key, i1);
            if (Contains(key)) { return false; }
            if (buckets_[i1][0] == 0) { buckets_[i1][0] = fp; ++count_; return true; }
            if (buckets_[i1][1] == 0) { buckets_[i1][1] = fp; ++count_; return true; }
            if (buckets_[i2][0] == 0) { buckets_[i2][0] = fp; ++count_; return true; }
            if (buckets_[i2][1] == 0) { buckets_[i2][1] = fp; ++count_; return true; }
            SizeType current = (count_ & 1u) != 0u ? i1 : i2;
            UInt16 carried = fp;
            for (int step = 0; step < 8; ++step)
            {
                const SizeType slot = static_cast<SizeType>(step & 1);
                UInt16& cell = buckets_[current][slot];
                const UInt16 displaced = cell;
                cell = carried;
                carried = displaced;
                current = (current ^ static_cast<SizeType>(carried % MaxSlots())) % MaxSlots();
                if (carried == 0) { return true; }
            }
            return false;
        }

        /// <summary>判断键是否可能存在。</summary>
        /// <param name="key">键。</param>
        /// <returns>可能存在返回 true。</returns>
        [[nodiscard]] bool Contains(UInt64 key) const noexcept
        {
            const UInt16 fp = Fingerprint(key);
            const SizeType i1 = Bucket1(key);
            const SizeType i2 = AltBucket(key, i1);
            return buckets_[i1][0] == fp || buckets_[i1][1] == fp ||
                   buckets_[i2][0] == fp || buckets_[i2][1] == fp;
        }

        /// <summary>删除一个键对应的指纹。</summary>
        /// <param name="key">键。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(UInt64 key) noexcept
        {
            const UInt16 fp = Fingerprint(key);
            const SizeType i1 = Bucket1(key);
            const SizeType i2 = AltBucket(key, i1);
            UInt16* candidates[4] = {
                &buckets_[i1][0], &buckets_[i1][1],
                &buckets_[i2][0], &buckets_[i2][1]
            };
            for (UInt16* cell : candidates)
            {
                if (*cell == fp) { *cell = 0; --count_; return true; }
            }
            return false;
        }

        /// <summary>取得已插入元素数。</summary>
        /// <returns>元素数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>清空过滤器。</summary>
        void Clear() noexcept
        {
            for (SizeType i = 0; i < MaxSlots(); ++i)
            {
                buckets_[i][0] = 0;
                buckets_[i][1] = 0;
            }
            count_ = 0;
        }

    private:
        /// <summary>生成非零 16 位指纹。</summary>
        /// <param name="key">键。</param>
        /// <returns>非零指纹。</returns>
        [[nodiscard]] static UInt16 Fingerprint(UInt64 key) noexcept
        {
            UInt64 hash = key * 0x9E3779B97F4A7C15ULL;
            hash ^= hash >> 32;
            return static_cast<UInt16>((hash % 65535u) + 1u);
        }

        /// <summary>计算首个桶下标。</summary>
        /// <param name="key">键。</param>
        /// <returns>桶下标。</returns>
        [[nodiscard]] static SizeType Bucket1(UInt64 key) noexcept
        {
            return static_cast<SizeType>((key ^ (key >> 32)) % MaxSlots());
        }

        /// <summary>计算备桶下标。</summary>
        /// <param name="key">键。</param>
        /// <param name="first">主桶下标。</param>
        /// <returns>备桶下标。</returns>
        [[nodiscard]] static SizeType AltBucket(UInt64 key, SizeType first) noexcept
        {
            const SizeType offset = static_cast<SizeType>(
                Fingerprint(key ^ 0xD1B54A32D192ED03ULL) % MaxSlots());
            return (first ^ offset) % MaxSlots();
        }

        /// <summary>双槽指纹桶数组。</summary>
        UInt16 buckets_[@LIM@][2] = {};
        /// <summary>已插入元素数。</summary>
        SizeType count_ = 0;
""")


def _render_ConsistentHashRing(ctx: dict) -> str:
    return _wrap(ctx, "一致性哈希环分片", """        /// <summary>构造空哈希环。</summary>
        ConsistentHashRing() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return @LIM@; }

        /// <summary>加入一个节点标识（自动混合为环上位置）。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>加入成功返回 true。</returns>
        bool AddNode(UInt64 nodeId)
        {
            if (nodes_.size() >= @LIM@) { return false; }
            const UInt64 point = Mix(nodeId);
            for (UInt64 existing : nodes_)
            {
                if (existing == point) { return false; }
            }
            nodes_.push_back(point);
            std::sort(nodes_.begin(), nodes_.end());
            return true;
        }

        /// <summary>移除一个节点。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveNode(UInt64 nodeId)
        {
            const UInt64 point = Mix(nodeId);
            auto it = std::lower_bound(nodes_.begin(), nodes_.end(), point);
            if (it == nodes_.end() || *it != point) { return false; }
            nodes_.erase(it);
            return true;
        }

        /// <summary>顺时针定位键所属节点。</summary>
        /// <param name="key">键。</param>
        /// <returns>节点环位置；环为空返回 0。</returns>
        [[nodiscard]] UInt64 Locate(UInt64 key) const noexcept
        {
            if (nodes_.empty()) { return 0u; }
            const UInt64 point = Mix(key);
            auto it = std::lower_bound(nodes_.begin(), nodes_.end(), point);
            return it == nodes_.end() ? nodes_.front() : *it;
        }

        /// <summary>取得当前节点数。</summary>
        /// <returns>节点数量。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return nodes_.size(); }

        /// <summary>清空全部节点。</summary>
        void Clear() noexcept { nodes_.clear(); }

    private:
        /// <summary>64 位混合函数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>环上位置。</returns>
        [[nodiscard]] static UInt64 Mix(UInt64 value) noexcept
        {
            value ^= value >> 33;
            value *= 0xFF51AFD7ED558CCDULL;
            value ^= value >> 33;
            value *= 0xC4CEB9FE1A85EC53ULL;
            value ^= value >> 33;
            return value;
        }

        /// <summary>有序环上节点位置。</summary>
        std::vector<UInt64> nodes_;
""")


def _render_FenwickTree(ctx: dict) -> str:
    return _wrap(ctx, "树状数组动态前缀和", """        /// <summary>构造空树状数组。</summary>
        FenwickTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return @LIM@; }

        /// <summary>单点增加增量。</summary>
        /// <param name="index">下标（0..MaxElements-1）。</param>
        /// <param name="delta">增量。</param>
        /// <returns>下标合法返回 true。</returns>
        bool Add(SizeType index, Int64 delta) noexcept
        {
            if (index >= MaxElements()) { return false; }
            for (SizeType i = index + 1u; i <= MaxElements(); i += i & (~i + 1u))
            {
                tree_[i] += delta;
            }
            total_ += delta;
            return true;
        }

        /// <summary>计算 [0, count) 的前缀和。</summary>
        /// <param name="count">前缀长度。</param>
        /// <returns>前缀和；越界按 MaxElements 处理。</returns>
        [[nodiscard]] Int64 PrefixSum(SizeType count) const noexcept
        {
            SizeType limit = count > MaxElements() ? MaxElements() : count;
            Int64 sum = 0;
            for (SizeType i = limit; i > 0u; i -= i & (~i + 1u)) { sum += tree_[i]; }
            return sum;
        }

        /// <summary>计算闭区间 [begin, end] 的和。</summary>
        /// <param name="begin">区间起点。</param>
        /// <param name="end">区间终点。</param>
        /// <returns>区间和；非法区间返回 0。</returns>
        [[nodiscard]] Int64 RangeSum(SizeType begin, SizeType end) const noexcept
        {
            if (begin > end || end >= MaxElements()) { return 0; }
            return PrefixSum(end + 1u) - PrefixSum(begin);
        }

        /// <summary>取得全部元素总和。</summary>
        /// <returns>总和。</returns>
        [[nodiscard]] Int64 Total() const noexcept { return total_; }

        /// <summary>清空树状数组。</summary>
        void Clear() noexcept
        {
            for (SizeType i = 0; i <= MaxElements(); ++i) { tree_[i] = 0; }
            total_ = 0;
        }

    private:
        /// <summary>内部 1-based 树数组。</summary>
        Int64 tree_[@LIM@ + 1u] = {};
        /// <summary>全量总和。</summary>
        Int64 total_ = 0;
""")


def _render_SegmentTree(ctx: dict) -> str:
    return _wrap(ctx, "线段树区间求和", """        /// <summary>构造空线段树。</summary>
        SegmentTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return @LIM@; }

        /// <summary>用给定元素构建线段树。</summary>
        /// <param name="values">输入元素（超过上限的部分忽略）。</param>
        void Build(const std::vector<Int64>& values)
        {
            for (SizeType i = 0; i < 4u * MaxElements(); ++i) { tree_[i] = 0; }
            size_ = values.size() > MaxElements() ? MaxElements() : values.size();
            if (size_ != 0u) { BuildNode(1u, 0u, size_ - 1u, values); }
        }

        /// <summary>单点设值。</summary>
        /// <param name="index">下标。</param>
        /// <param name="value">新值。</param>
        /// <returns>下标合法返回 true。</returns>
        bool Update(SizeType index, Int64 value)
        {
            if (index >= size_) { return false; }
            UpdateNode(1u, 0u, size_ - 1u, index, value);
            return true;
        }

        /// <summary>查询闭区间 [begin, end] 的和。</summary>
        /// <param name="begin">区间起点。</param>
        /// <param name="end">区间终点。</param>
        /// <returns>区间和；非法区间返回 0。</returns>
        [[nodiscard]] Int64 Query(SizeType begin, SizeType end) const noexcept
        {
            if (size_ == 0u || begin > end || end >= size_) { return 0; }
            return QueryNode(1u, 0u, size_ - 1u, begin, end);
        }

        /// <summary>取得当前元素数。</summary>
        /// <returns>元素数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return size_; }

    private:
        /// <summary>递归建树。</summary>
        /// <param name="node">节点下标。</param>
        /// <param name="left">区间左端。</param>
        /// <param name="right">区间右端。</param>
        /// <param name="values">源数组。</param>
        void BuildNode(SizeType node, SizeType left, SizeType right,
                       const std::vector<Int64>& values) noexcept
        {
            if (left == right) { tree_[node] = values[left]; return; }
            const SizeType mid = left + (right - left) / 2u;
            BuildNode(node * 2u, left, mid, values);
            BuildNode(node * 2u + 1u, mid + 1u, right, values);
            tree_[node] = tree_[node * 2u] + tree_[node * 2u + 1u];
        }

        /// <summary>递归单点更新。</summary>
        /// <param name="node">节点下标。</param>
        /// <param name="left">区间左端。</param>
        /// <param name="right">区间右端。</param>
        /// <param name="index">目标下标。</param>
        /// <param name="value">新值。</param>
        void UpdateNode(SizeType node, SizeType left, SizeType right,
                        SizeType index, Int64 value) noexcept
        {
            if (left == right) { tree_[node] = value; return; }
            const SizeType mid = left + (right - left) / 2u;
            if (index <= mid) { UpdateNode(node * 2u, left, mid, index, value); }
            else { UpdateNode(node * 2u + 1u, mid + 1u, right, index, value); }
            tree_[node] = tree_[node * 2u] + tree_[node * 2u + 1u];
        }

        /// <summary>递归区间求和。</summary>
        /// <param name="node">节点下标。</param>
        /// <param name="left">区间左端。</param>
        /// <param name="right">区间右端。</param>
        /// <param name="begin">查询左端。</param>
        /// <param name="end">查询右端。</param>
        /// <returns>区间和。</returns>
        [[nodiscard]] Int64 QueryNode(SizeType node, SizeType left, SizeType right,
                                      SizeType begin, SizeType end) const noexcept
        {
            if (begin <= left && right <= end) { return tree_[node]; }
            const SizeType mid = left + (right - left) / 2u;
            Int64 sum = 0;
            if (begin <= mid) { sum += QueryNode(node * 2u, left, mid, begin, end); }
            if (end > mid) { sum += QueryNode(node * 2u + 1u, mid + 1u, right, begin, end); }
            return sum;
        }

        /// <summary>线段树数组。</summary>
        Int64 tree_[4u * @LIM@] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
""")


def _render_SparseTable(ctx: dict) -> str:
    return _wrap(ctx, "稀疏表静态区间最小值", """        /// <summary>构造空稀疏表。</summary>
        SparseTable() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return @LIM@; }

        /// <summary>由静态数组构建稀疏表。</summary>
        /// <param name="values">输入元素。</param>
        void Build(const std::vector<Int64>& values)
        {
            size_ = values.size() > MaxElements() ? MaxElements() : values.size();
            levels_ = 1u;
            while ((1u << levels_) <= size_) { ++levels_; }
            for (SizeType i = 0; i < size_; ++i) { table_[0][i] = values[i]; }
            for (SizeType k = 1u; k < levels_; ++k)
            {
                const SizeType span = 1u << (k - 1u);
                for (SizeType i = 0u; i + (1u << k) <= size_; ++i)
                {
                    const Int64 left = table_[k - 1u][i];
                    const Int64 right = table_[k - 1u][i + span];
                    table_[k][i] = left < right ? left : right;
                }
            }
        }

        /// <summary>查询闭区间 [begin, end] 的最小值（O(1)）。</summary>
        /// <param name="begin">区间起点。</param>
        /// <param name="end">区间终点。</param>
        /// <returns>最小值；非法区间返回 0。</returns>
        [[nodiscard]] Int64 RangeMin(SizeType begin, SizeType end) const noexcept
        {
            if (size_ == 0u || begin > end || end >= size_) { return 0; }
            SizeType length = end - begin + 1u;
            SizeType k = 0u;
            while ((1u << (k + 1u)) <= length) { ++k; }
            const Int64 a = table_[k][begin];
            const Int64 b = table_[k][end + 1u - (1u << k)];
            return a < b ? a : b;
        }

        /// <summary>取得当前元素数。</summary>
        /// <returns>元素数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return size_; }

        /// <summary>取得已构建层数。</summary>
        /// <returns>层数。</returns>
        [[nodiscard]] SizeType Levels() const noexcept { return levels_; }

    private:
        /// <summary>稀疏表层数组。</summary>
        Int64 table_[7u][@LIM@] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
        /// <summary>已构建层数。</summary>
        SizeType levels_ = 0;
""")


def _render_TriePrefix(ctx: dict) -> str:
    return _wrap(ctx, "小写字母前缀树", """        /// <summary>构造空前缀树。</summary>
        TriePrefix() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return @LIM@ * 16u; }

        /// <summary>插入一个小写字母单词。</summary>
        /// <param name="word">单词文本。</param>
        /// <returns>插入成功返回 true；非法字符或节点耗尽返回 false。</returns>
        bool Insert(const String& word)
        {
            SizeType node = 0u;
            for (SizeType i = 0; i < word.Length(); ++i)
            {
                const char c = word[i];
                if (c < 'a' || c > 'z') { return false; }
                const SizeType letter = static_cast<SizeType>(c - 'a');
                SizeType next = nodes_[node].children[letter];
                if (next == 0u)
                {
                    if (nodes_.size() >= MaxNodes()) { return false; }
                    Node fresh;
                    nodes_.push_back(fresh);
                    next = nodes_.size() - 1u;
                    nodes_[node].children[letter] = next;
                }
                node = next;
                ++nodes_[node].subtree;
            }
            ++nodes_[node].terminal;
            ++words_;
            return true;
        }

        /// <summary>统计以给定前缀开头的单词数（含重复插入）。</summary>
        /// <param name="prefix">前缀文本。</param>
        /// <returns>匹配单词数。</returns>
        [[nodiscard]] SizeType CountPrefix(const String& prefix) const noexcept
        {
            SizeType node = 0u;
            if (!Walk(prefix, node)) { return 0u; }
            return nodes_[node].subtree;
        }

        /// <summary>判断单词是否曾插入。</summary>
        /// <param name="word">单词文本。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Has(const String& word) const noexcept
        {
            SizeType node = 0u;
            if (!Walk(word, node)) { return false; }
            return nodes_[node].terminal != 0u;
        }

        /// <summary>取得已插入单词总数。</summary>
        /// <returns>单词数。</returns>
        [[nodiscard]] SizeType WordCount() const noexcept { return words_; }

        /// <summary>清空前缀树。</summary>
        void Clear() noexcept
        {
            nodes_.clear();
            nodes_.push_back(Node());
            words_ = 0;
        }

    private:
        /// <summary>前缀树节点。</summary>
        struct Node final
        {
            /// <summary>26 个小写字母的子节点下标（0 表示不存在）。</summary>
            SizeType children[26u] = {};
            /// <summary>以该节点结尾的单词数。</summary>
            SizeType terminal = 0;
            /// <summary>经过该节点的子树单词总数。</summary>
            SizeType subtree = 0;
        };

        /// <summary>沿文本走到对应节点并累加子树计数。</summary>
        /// <param name="text">路径文本。</param>
        /// <param name="node">输入输出：起始/终点节点下标。</param>
        /// <returns>路径存在返回 true。</returns>
        bool Walk(const String& text, SizeType& node) const noexcept
        {
            SizeType cursor = node;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < 'a' || c > 'z') { return false; }
                const SizeType next = nodes_[cursor].children[static_cast<SizeType>(c - 'a')];
                if (next == 0u || next >= nodes_.size()) { return false; }
                cursor = next;
            }
            node = cursor;
            return true;
        }

        /// <summary>节点池（0 号根节点）。</summary>
        std::vector<Node> nodes_ = { Node() };
        /// <summary>已插入单词总数。</summary>
        SizeType words_ = 0;
""")


def _render_RadixSortLite(ctx: dict) -> str:
    return _wrap(ctx, "四轮 8 位 LSD 稳定基数排序", """        /// <summary>构造排序器。</summary>
        RadixSortLite() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return @LIM@ * 1024u; }

        /// <summary>对 32 位无符号整数数组做稳定升序排序。</summary>
        /// <param name="values">待排序数组（长度不超过 MaxElements）。</param>
        /// <returns>排序成功返回 true；超限返回 false。</returns>
        bool Sort(std::vector<UInt32>& values)
        {
            if (values.size() > MaxElements()) { return false; }
            if (values.size() < 2u) { return true; }
            const SizeType n = values.size();
            buffer_.resize(n);
            UInt32* source = values.data();
            UInt32* target = buffer_.data();
            for (SizeType shift = 0u; shift < 32u; shift += 8u)
            {
                SizeType counts[257u] = {};
                for (SizeType i = 0; i < n; ++i)
                {
                    ++counts[static_cast<SizeType>((source[i] >> shift) & 0xFFu) + 1u];
                }
                for (SizeType i = 1u; i <= 256u; ++i) { counts[i] += counts[i - 1u]; }
                for (SizeType i = 0; i < n; ++i)
                {
                    const SizeType digit = static_cast<SizeType>((source[i] >> shift) & 0xFFu);
                    target[counts[digit]++] = source[i];
                }
                UInt32* swap = source;
                source = target;
                target = swap;
            }
            if (source != values.data())
            {
                for (SizeType i = 0; i < n; ++i) { values[i] = source[i]; }
            }
            return true;
        }

    private:
        /// <summary>排序临时缓冲。</summary>
        std::vector<UInt32> buffer_;
""")


def _render_BoundedHeap(ctx: dict) -> str:
    return _wrap(ctx, "有界最小堆", """        /// <summary>构造有界堆。</summary>
        BoundedHeap() noexcept = default;

        /// <summary>取得堆容量上限。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return @LIM@; }

        /// <summary>推入一个值；满堆时仅当新值大于堆顶才替换。</summary>
        /// <param name="value">待推入值。</param>
        /// <returns>值被保留返回 true。</returns>
        bool Push(Int64 value)
        {
            if (heap_.size() < MaxCapacity())
            {
                heap_.push_back(value);
                SiftUp(heap_.size() - 1u);
                return true;
            }
            if (heap_.empty() || value <= heap_.front()) { return false; }
            heap_.front() = value;
            SiftDown(0u);
            return true;
        }

        /// <summary>弹出堆顶最小值。</summary>
        /// <returns>堆顶值；空堆返回 0。</returns>
        Int64 Pop()
        {
            if (heap_.empty()) { return 0; }
            const Int64 top = heap_.front();
            heap_.front() = heap_.back();
            heap_.pop_back();
            if (!heap_.empty()) { SiftDown(0u); }
            return top;
        }

        /// <summary>查看堆顶最小值。</summary>
        /// <returns>堆顶值；空堆返回 0。</returns>
        [[nodiscard]] Int64 Top() const noexcept { return heap_.empty() ? 0 : heap_.front(); }

        /// <summary>取得当前堆大小。</summary>
        /// <returns>元素数量。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return heap_.size(); }

        /// <summary>清空堆。</summary>
        void Clear() noexcept { heap_.clear(); }

    private:
        /// <summary>向上调整。</summary>
        /// <param name="index">起始下标。</param>
        void SiftUp(SizeType index) noexcept
        {
            while (index > 0u)
            {
                const SizeType parent = (index - 1u) / 2u;
                if (heap_[parent] <= heap_[index]) { break; }
                Int64 tmp = heap_[parent];
                heap_[parent] = heap_[index];
                heap_[index] = tmp;
                index = parent;
            }
        }

        /// <summary>向下调整。</summary>
        /// <param name="index">起始下标。</param>
        void SiftDown(SizeType index) noexcept
        {
            const SizeType n = heap_.size();
            while (true)
            {
                const SizeType left = index * 2u + 1u;
                if (left >= n) { break; }
                SizeType smallest = left;
                const SizeType right = left + 1u;
                if (right < n && heap_[right] < heap_[left]) { smallest = right; }
                if (heap_[index] <= heap_[smallest]) { break; }
                Int64 tmp = heap_[index];
                heap_[index] = heap_[smallest];
                heap_[smallest] = tmp;
                index = smallest;
            }
        }

        /// <summary>堆数组。</summary>
        std::vector<Int64> heap_;
""")


def _render_IntervalMerger(ctx: dict) -> str:
    return _wrap(ctx, "区间合并与覆盖长度", """        /// <summary>区间端点（闭区间）。</summary>
        struct Interval final
        {
            /// <summary>区间起点。</summary>
            Int64 begin = 0;
            /// <summary>区间终点。</summary>
            Int64 end = 0;
        };

        /// <summary>构造空区间集合。</summary>
        IntervalMerger() noexcept = default;

        /// <summary>取得区间数量上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxIntervals() noexcept { return @LIM@; }

        /// <summary>加入一个闭区间。</summary>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点。</param>
        /// <returns>合法且未超容量返回 true。</returns>
        bool Add(Int64 begin, Int64 end)
        {
            if (begin > end || intervals_.size() >= @LIM@) { return false; }
            intervals_.push_back(Interval{begin, end});
            return true;
        }

        /// <summary>合并重叠与相邻区间。</summary>
        /// <returns>按起点升序排列的不相交区间列表。</returns>
        [[nodiscard]] std::vector<Interval> Merge() const
        {
            std::vector<Interval> ordered = intervals_;
            std::sort(ordered.begin(), ordered.end(),
                      [](const Interval& a, const Interval& b)
                      {
                          return a.begin != b.begin ? a.begin < b.begin : a.end < b.end;
                      });
            std::vector<Interval> merged;
            for (const Interval& item : ordered)
            {
                if (!merged.empty() && item.begin <= merged.back().end + 1)
                {
                    if (item.end > merged.back().end) { merged.back().end = item.end; }
                }
                else
                {
                    merged.push_back(item);
                }
            }
            return merged;
        }

        /// <summary>计算合并后的总覆盖长度。</summary>
        /// <returns>覆盖的整数点数。</returns>
        [[nodiscard]] UInt64 CoveredLength() const
        {
            UInt64 total = 0u;
            for (const Interval& item : Merge())
            {
                total += static_cast<UInt64>(item.end - item.begin + 1);
            }
            return total;
        }

        /// <summary>取得已加入区间数。</summary>
        /// <returns>区间数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return intervals_.size(); }

        /// <summary>清空区间集合。</summary>
        void Clear() noexcept { intervals_.clear(); }

    private:
        /// <summary>区间列表。</summary>
        std::vector<Interval> intervals_;
""")


def _render_BitMatrix(ctx: dict) -> str:
    return _wrap(ctx, "定宽位矩阵", """        /// <summary>构造空位矩阵。</summary>
        BitMatrix() noexcept = default;

        /// <summary>取得最大行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return @LIM@; }

        /// <summary>取得最大列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] static constexpr SizeType MaxCols() noexcept { return @LIM@; }

        /// <summary>置位指定单元格。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="col">列下标。</param>
        /// <returns>下标合法返回 true。</returns>
        bool Set(SizeType row, SizeType col) noexcept
        {
            if (!Valid(row, col)) { return false; }
            words_[row * WordsPerRow() + (col >> 6)] |= 1ULL << (col & 63u);
            return true;
        }

        /// <summary>清除指定单元格。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="col">列下标。</param>
        /// <returns>下标合法返回 true。</returns>
        bool Clear(SizeType row, SizeType col) noexcept
        {
            if (!Valid(row, col)) { return false; }
            words_[row * WordsPerRow() + (col >> 6)] &= ~(1ULL << (col & 63u));
            return true;
        }

        /// <summary>测试指定单元格是否为 1。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="col">列下标。</param>
        /// <returns>置位返回 true；越界返回 false。</returns>
        [[nodiscard]] bool Test(SizeType row, SizeType col) const noexcept
        {
            if (!Valid(row, col)) { return false; }
            return (words_[row * WordsPerRow() + (col >> 6)] & (1ULL << (col & 63u))) != 0ULL;
        }

        /// <summary>统计一行中置位的数量。</summary>
        /// <param name="row">行下标。</param>
        /// <returns>置位数；越界返回 0。</returns>
        [[nodiscard]] SizeType RowCount(SizeType row) const noexcept
        {
            if (row >= MaxRows()) { return 0u; }
            SizeType count = 0;
            for (SizeType w = 0; w < WordsPerRow(); ++w)
            {
                UInt64 word = words_[row * WordsPerRow() + w];
                while (word != 0ULL)
                {
                    word &= word - 1ULL;
                    ++count;
                }
            }
            return count;
        }

        /// <summary>清空整个矩阵。</summary>
        void Reset() noexcept
        {
            for (UInt64& word : words_) { word = 0ULL; }
        }

    private:
        /// <summary>每行占用的 64 位字数。</summary>
        /// <returns>字数。</returns>
        [[nodiscard]] static constexpr SizeType WordsPerRow() noexcept
        {
            return (MaxCols() + 63u) / 64u;
        }

        /// <summary>检查坐标是否合法。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="col">列下标。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static constexpr bool Valid(SizeType row, SizeType col) noexcept
        {
            return row < MaxRows() && col < MaxCols();
        }

        /// <summary>位字数组。</summary>
        UInt64 words_[@LIM@ * ((@LIM@ + 63u) / 64u)] = {};
""")


def _render_RingBuffer(ctx: dict) -> str:
    return _wrap(ctx, "定容覆盖写环形缓冲", """        /// <summary>构造环形缓冲。</summary>
        RingBuffer() noexcept = default;

        /// <summary>取得缓冲容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return @LIM@; }

        /// <summary>追加一个元素；满时覆盖最旧元素。</summary>
        /// <param name="value">元素值。</param>
        void Push(Int64 value) noexcept
        {
            if (count_ < Capacity())
            {
                data_[(head_ + count_) % Capacity()] = value;
                ++count_;
            }
            else
            {
                data_[head_] = value;
                head_ = (head_ + 1u) % Capacity();
            }
        }

        /// <summary>弹出最旧元素。</summary>
        /// <returns>最旧元素；空缓冲返回 0。</returns>
        Int64 Pop() noexcept
        {
            if (count_ == 0u) { return 0; }
            const Int64 value = data_[head_];
            head_ = (head_ + 1u) % Capacity();
            --count_;
            return value;
        }

        /// <summary>查看最旧元素。</summary>
        /// <returns>最旧元素；空缓冲返回 0。</returns>
        [[nodiscard]] Int64 Front() const noexcept
        {
            return count_ == 0u ? 0 : data_[head_];
        }

        /// <summary>查看最新元素。</summary>
        /// <returns>最新元素；空缓冲返回 0。</returns>
        [[nodiscard]] Int64 Back() const noexcept
        {
            if (count_ == 0u) { return 0; }
            return data_[(head_ + count_ - 1u) % Capacity()];
        }

        /// <summary>取得当前元素数。</summary>
        /// <returns>元素数量。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return count_; }

        /// <summary>按从旧到新顺序导出快照。</summary>
        /// <returns>元素副本向量。</returns>
        [[nodiscard]] std::vector<Int64> Snapshot() const
        {
            std::vector<Int64> result;
            result.reserve(count_);
            for (SizeType i = 0; i < count_; ++i)
            {
                result.push_back(data_[(head_ + i) % Capacity()]);
            }
            return result;
        }

        /// <summary>清空缓冲。</summary>
        void Clear() noexcept { head_ = 0; count_ = 0; }

    private:
        /// <summary>固定容量元素数组。</summary>
        Int64 data_[@LIM@] = {};
        /// <summary>最旧元素下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前元素数。</summary>
        SizeType count_ = 0;
""")


def _render_WatermarkTracker(ctx: dict) -> str:
    return _wrap(ctx, "单调高水位与乱序统计", """        /// <summary>构造水位跟踪器。</summary>
        WatermarkTracker() noexcept = default;

        /// <summary>取得最大样本数。</summary>
        /// <returns>样本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return @LIM@ * 1024u; }

        /// <summary>观测一个时间戳。</summary>
        /// <param name="timestamp">时间戳。</param>
        /// <returns>未超样本上限返回 true。</returns>
        bool Observe(Int64 timestamp)
        {
            if (count_ >= MaxSamples()) { return false; }
            ++count_;
            if (count_ == 1u || timestamp >= watermark_)
            {
                watermark_ = timestamp;
                return true;
            }
            ++lateCount_;
            const Int64 lag = watermark_ - timestamp;
            if (lag > maxLag_) { maxLag_ = lag; }
            return true;
        }

        /// <summary>取得当前单调高水位。</summary>
        /// <returns>高水位；无样本返回 0。</returns>
        [[nodiscard]] Int64 Watermark() const noexcept { return watermark_; }

        /// <summary>取得迟到样本数。</summary>
        /// <returns>迟到数量。</returns>
        [[nodiscard]] SizeType LateCount() const noexcept { return lateCount_; }

        /// <summary>取得最大迟到间隔。</summary>
        /// <returns>最大滞后。</returns>
        [[nodiscard]] Int64 MaxLag() const noexcept { return maxLag_; }

        /// <summary>取得累计样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>清空统计。</summary>
        void Clear() noexcept
        {
            watermark_ = 0;
            lateCount_ = 0;
            maxLag_ = 0;
            count_ = 0;
        }

    private:
        /// <summary>当前高水位。</summary>
        Int64 watermark_ = 0;
        /// <summary>迟到样本数。</summary>
        SizeType lateCount_ = 0;
        /// <summary>最大滞后间隔。</summary>
        Int64 maxLag_ = 0;
        /// <summary>累计样本数。</summary>
        SizeType count_ = 0;
""")


def _render_HeavyHitters(ctx: dict) -> str:
    return _wrap(ctx, "Misra-Gries 频繁项摘要", """        /// <summary>构造频繁项摘要。</summary>
        HeavyHitters() noexcept = default;

        /// <summary>取得摘要槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return @LIM@; }

        /// <summary>加入一个键。</summary>
        /// <param name="key">键。</param>
        void Add(UInt64 key) noexcept
        {
            for (Slot& slot : slots_)
            {
                if (slot.count != 0u && slot.key == key)
                {
                    ++slot.count;
                    return;
                }
            }
            for (Slot& slot : slots_)
            {
                if (slot.count == 0u)
                {
                    slot.key = key;
                    slot.count = 1u;
                    return;
                }
            }
            for (Slot& slot : slots_) { --slot.count; }
        }

        /// <summary>取得键的频率下界估计。</summary>
        /// <param name="key">键。</param>
        /// <returns>估计次数（不小于 0）。</returns>
        [[nodiscard]] SizeType Estimate(UInt64 key) const noexcept
        {
            for (const Slot& slot : slots_)
            {
                if (slot.count != 0u && slot.key == key) { return slot.count; }
            }
            return 0u;
        }

        /// <summary>取得当前非空的候选槽位数。</summary>
        /// <returns>候选数量。</returns>
        [[nodiscard]] SizeType Candidates() const noexcept
        {
            SizeType count = 0u;
            for (const Slot& slot : slots_)
            {
                if (slot.count != 0u) { ++count; }
            }
            return count;
        }

        /// <summary>清空摘要。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.key = 0u; slot.count = 0u; }
        }

    private:
        /// <summary>摘要槽位。</summary>
        struct Slot final
        {
            /// <summary>候选键。</summary>
            UInt64 key = 0u;
            /// <summary>当前计数。</summary>
            SizeType count = 0u;
        };

        /// <summary>槽位数组。</summary>
        Slot slots_[@LIM@];
""")


def _render_HyperLogLogLite(ctx: dict) -> str:
    return _wrap(ctx, "分桶前导零基数估计", """        /// <summary>构造基数估计器。</summary>
        HyperLogLogLite() noexcept = default;

        /// <summary>取得寄存器数量。</summary>
        /// <returns>寄存器数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRegisters() noexcept { return @LIM@; }

        /// <summary>加入一个 64 位键。</summary>
        /// <param name="key">键。</param>
        void Add(UInt64 key) noexcept
        {
            UInt64 hash = key ^ (key >> 33);
            hash *= 0xFF51AFD7ED558CCDULL;
            hash ^= hash >> 33;
            hash *= 0xC4CEB9FE1A85EC53ULL;
            hash ^= hash >> 33;
            const SizeType index = static_cast<SizeType>(hash % MaxRegisters());
            const UInt64 remaining = (hash << 16) | 1ULL;
            unsigned leading = 0u;
            UInt64 probe = remaining;
            while ((probe & (1ULL << 63)) == 0ULL)
            {
                ++leading;
                probe <<= 1;
            }
            const UInt8 rank = static_cast<UInt8>(leading + 1u);
            if (rank > registers_[index]) { registers_[index] = rank; }
        }

        /// <summary>估计不同键的数量。</summary>
        /// <returns>基数估计值（无样本返回 0）。</returns>
        [[nodiscard]] UInt64 Estimate() const noexcept
        {
            double harmonic = 0.0;
            SizeType zeros = 0u;
            for (SizeType i = 0; i < MaxRegisters(); ++i)
            {
                const UInt8 rank = registers_[i];
                if (rank == 0u) { ++zeros; }
                harmonic += 1.0 / static_cast<double>(1ULL << rank);
            }
            if (zeros == MaxRegisters()) { return 0u; }
            const double alpha = 0.7213 / (1.0 + 1.079 / static_cast<double>(MaxRegisters()));
            double estimate = alpha * static_cast<double>(MaxRegisters()) *
                              static_cast<double>(MaxRegisters()) / harmonic;
            if (estimate < 2.5 * static_cast<double>(MaxRegisters()) && zeros != 0u)
            {
                estimate = static_cast<double>(MaxRegisters()) *
                           std::log(static_cast<double>(MaxRegisters()) /
                                    static_cast<double>(zeros));
            }
            return static_cast<UInt64>(estimate + 0.5);
        }

        /// <summary>清空全部寄存器。</summary>
        void Clear() noexcept
        {
            for (SizeType i = 0; i < MaxRegisters(); ++i) { registers_[i] = 0u; }
        }

    private:
        /// <summary>前导零寄存器。</summary>
        UInt8 registers_[@LIM@] = {};
""")


def _render_LruCacheLite(ctx: dict) -> str:
    return _wrap(ctx, "定容 LRU 缓存", """        /// <summary>构造空 LRU 缓存。</summary>
        LruCacheLite() noexcept
        {
            nodes_.resize(Capacity() + 2u);
            ResetList();
        }

        /// <summary>取得缓存容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return @LIM@; }

        /// <summary>写入或更新一个键。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        void Put(UInt64 key, Int64 value) noexcept
        {
            const SizeType existing = FindNode(key);
            if (existing != 0u)
            {
                nodes_[existing].value = value;
                MoveToTail(existing);
                return;
            }
            SizeType slot = 0u;
            if (size_ == Capacity())
            {
                slot = nodes_[Head()].next;
                EraseIndex(nodes_[slot].key);
                Unlink(slot);
                ++evictions_;
                --size_;
            }
            else
            {
                slot = freeNodes_[--freeCount_];
            }
            nodes_[slot].key = key;
            nodes_[slot].value = value;
            InsertIndex(key, slot);
            AppendTail(slot);
            ++size_;
        }

        /// <summary>按 key 读取并刷新最近使用顺序。</summary>
        /// <param name="key">键。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        bool TryGet(UInt64 key, Int64& output) noexcept
        {
            const SizeType node = FindNode(key);
            if (node == 0u) { return false; }
            output = nodes_[node].value;
            MoveToTail(node);
            return true;
        }

        /// <summary>取得当前缓存条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }

        /// <summary>取得累计淘汰次数。</summary>
        /// <returns>淘汰数量。</returns>
        [[nodiscard]] SizeType Evictions() const noexcept { return evictions_; }

        /// <summary>清空缓存。</summary>
        void Clear() noexcept
        {
            ResetList();
            size_ = 0;
            evictions_ = 0;
        }

    private:
        /// <summary>双向链表节点。</summary>
        struct Node final
        {
            /// <summary>键。</summary>
            UInt64 key = 0u;
            /// <summary>值。</summary>
            Int64 value = 0;
            /// <summary>前驱节点下标。</summary>
            SizeType prev = 0u;
            /// <summary>后继节点下标。</summary>
            SizeType next = 0u;
        };

        /// <summary>开放寻址索引槽（node=0 空、node=1 墓碑、>=2 有效节点）。</summary>
        struct IndexSlot final
        {
            /// <summary>键。</summary>
            UInt64 key = 0u;
            /// <summary>对应节点下标。</summary>
            SizeType node = 0u;
        };

        /// <summary>头哨兵下标。</summary>
        [[nodiscard]] static constexpr SizeType Head() noexcept { return 0u; }

        /// <summary>尾哨兵下标（兼作删除墓碑标记）。</summary>
        [[nodiscard]] static constexpr SizeType Tail() noexcept { return 1u; }

        /// <summary>索引表槽数（至少 2 倍容量，负载不超过 0.5）。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType IndexSize() noexcept { return @LIM@ * 2u + 1u; }

        /// <summary>键的 64 位混合哈希。</summary>
        /// <param name="key">键。</param>
        /// <returns>混合值。</returns>
        [[nodiscard]] static UInt64 MixKey(UInt64 key) noexcept
        {
            key ^= key >> 33;
            key *= 0xFF51AFD7ED558CCDULL;
            key ^= key >> 33;
            return key;
        }

        /// <summary>重建空链表、空闲栈与哈希索引。</summary>
        void ResetList() noexcept
        {
            nodes_[Head()].prev = Tail();
            nodes_[Head()].next = Tail();
            nodes_[Tail()].prev = Head();
            nodes_[Tail()].next = Head();
            freeCount_ = 0u;
            for (SizeType i = 2u; i < Capacity() + 2u; ++i)
            {
                freeNodes_[freeCount_++] = i;
            }
            for (SizeType i = 0u; i < IndexSize(); ++i) { index_[i].node = 0u; }
        }

        /// <summary>在开放寻址表中查找键。</summary>
        /// <param name="key">键。</param>
        /// <returns>节点下标；未命中返回 0。</returns>
        [[nodiscard]] SizeType FindNode(UInt64 key) const noexcept
        {
            SizeType pos = static_cast<SizeType>(MixKey(key) % IndexSize());
            for (SizeType probe = 0u; probe < IndexSize(); ++probe)
            {
                const IndexSlot& slot = index_[pos];
                if (slot.node == 0u) { return 0u; }
                if (slot.node != Tail() && slot.key == key) { return slot.node; }
                pos = (pos + 1u) % IndexSize();
            }
            return 0u;
        }

        /// <summary>向开放寻址表插入或更新键映射。</summary>
        /// <param name="key">键。</param>
        /// <param name="node">节点下标。</param>
        void InsertIndex(UInt64 key, SizeType node) noexcept
        {
            SizeType pos = static_cast<SizeType>(MixKey(key) % IndexSize());
            SizeType tombstone = IndexSize();
            for (SizeType probe = 0u; probe < IndexSize(); ++probe)
            {
                IndexSlot& slot = index_[pos];
                if (slot.node == 0u)
                {
                    const SizeType target = tombstone != IndexSize() ? tombstone : pos;
                    index_[target].key = key;
                    index_[target].node = node;
                    return;
                }
                if (slot.node == Tail())
                {
                    if (tombstone == IndexSize()) { tombstone = pos; }
                }
                else if (slot.key == key)
                {
                    slot.node = node;
                    return;
                }
                pos = (pos + 1u) % IndexSize();
            }
            if (tombstone != IndexSize())
            {
                index_[tombstone].key = key;
                index_[tombstone].node = node;
            }
        }

        /// <summary>从开放寻址表删除键映射（写墓碑）。</summary>
        /// <param name="key">键。</param>
        void EraseIndex(UInt64 key) noexcept
        {
            SizeType pos = static_cast<SizeType>(MixKey(key) % IndexSize());
            for (SizeType probe = 0u; probe < IndexSize(); ++probe)
            {
                IndexSlot& slot = index_[pos];
                if (slot.node == 0u) { return; }
                if (slot.node != Tail() && slot.key == key)
                {
                    slot.node = Tail();
                    return;
                }
                pos = (pos + 1u) % IndexSize();
            }
        }

        /// <summary>把节点从链表摘除。</summary>
        /// <param name="node">节点下标。</param>
        void Unlink(SizeType node) noexcept
        {
            const SizeType p = nodes_[node].prev;
            const SizeType n = nodes_[node].next;
            nodes_[p].next = n;
            nodes_[n].prev = p;
        }

        /// <summary>把节点挂到尾部（最近使用）。</summary>
        /// <param name="node">节点下标。</param>
        void AppendTail(SizeType node) noexcept
        {
            const SizeType last = nodes_[Tail()].prev;
            nodes_[last].next = node;
            nodes_[node].prev = last;
            nodes_[node].next = Tail();
            nodes_[Tail()].prev = node;
        }

        /// <summary>把节点移到尾部。</summary>
        /// <param name="node">节点下标。</param>
        void MoveToTail(SizeType node) noexcept
        {
            Unlink(node);
            AppendTail(node);
        }

        /// <summary>节点池（0/1 号哨兵）。</summary>
        std::vector<Node> nodes_;
        /// <summary>开放寻址键索引。</summary>
        IndexSlot index_[@LIM@ * 2u + 1u] = {};
        /// <summary>可复用节点下标栈。</summary>
        SizeType freeNodes_[@LIM@] = {};
        /// <summary>空闲栈长度。</summary>
        SizeType freeCount_ = 0u;
        /// <summary>当前条目数。</summary>
        SizeType size_ = 0u;
        /// <summary>累计淘汰数。</summary>
        SizeType evictions_ = 0u;
""")


def _render_BatchedCommit(ctx: dict) -> str:
    return _wrap(ctx, "序号化批次提交器", """        /// <summary>构造批次提交器。</summary>
        BatchedCommit() noexcept = default;

        /// <summary>取得单批最大条数。</summary>
        /// <returns>批次上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBatch() noexcept { return @LIM@; }

        /// <summary>追加一条负载。</summary>
        /// <param name="payload">负载值。</param>
        /// <returns>未超批次上限返回 true。</returns>
        bool Add(Int64 payload)
        {
            if (pending_.size() >= MaxBatch()) { return false; }
            pending_.push_back(payload);
            ++accepted_;
            return true;
        }

        /// <summary>取出整批并递增提交序号。</summary>
        /// <returns>负载向量；空缓冲返回空向量。</returns>
        [[nodiscard]] std::vector<Int64> Commit()
        {
            std::vector<Int64> result;
            result.swap(pending_);
            if (!result.empty()) { ++sequence_; }
            return result;
        }

        /// <summary>取得待提交条数。</summary>
        /// <returns>缓冲条数。</returns>
        [[nodiscard]] SizeType Pending() const noexcept { return pending_.size(); }

        /// <summary>取得已完成提交序号。</summary>
        /// <returns>提交序号。</returns>
        [[nodiscard]] UInt64 Sequence() const noexcept { return sequence_; }

        /// <summary>取得累计接收条数。</summary>
        /// <returns>接收总数。</returns>
        [[nodiscard]] UInt64 Accepted() const noexcept { return accepted_; }

        /// <summary>清空待提交缓冲。</summary>
        void Clear() noexcept { pending_.clear(); }

    private:
        /// <summary>待提交负载。</summary>
        std::vector<Int64> pending_;
        /// <summary>已完成提交序号。</summary>
        UInt64 sequence_ = 0u;
        /// <summary>累计接收条数。</summary>
        UInt64 accepted_ = 0u;
""")


def _render_SkipListLite(ctx: dict) -> str:
    return _wrap(ctx, "四层索引跳表", """        /// <summary>构造空跳表。</summary>
        SkipListLite() noexcept = default;

        /// <summary>取得节点数量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return @LIM@; }

        /// <summary>取得最大层数。</summary>
        /// <returns>层数。</returns>
        [[nodiscard]] static constexpr SizeType Levels() noexcept { return 4u; }

        /// <summary>插入一个键。</summary>
        /// <param name="key">键值。</param>
        /// <returns>插入成功返回 true；重复或容量耗尽返回 false。</returns>
        bool Insert(Int64 key)
        {
            if (Contains(key) || nodes_.size() >= MaxElements()) { return false; }
            SizeType update[4u] = {};
            FindPredecessors(key, update);
            const SizeType level = RandomLevel();
            const SizeType node = nodes_.size();
            Node fresh;
            fresh.key = key;
            fresh.level = level;
            for (SizeType i = 0u; i < level; ++i)
            {
                fresh.next[i] = nodes_[update[i]].next[i];
            }
            nodes_.push_back(fresh);
            for (SizeType i = 0u; i < level; ++i)
            {
                nodes_[update[i]].next[i] = node;
            }
            ++size_;
            return true;
        }

        /// <summary>判断键是否存在。</summary>
        /// <param name="key">键值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(Int64 key) const noexcept
        {
            SizeType update[4u] = {};
            FindPredecessors(key, update);
            return nodes_[update[0]].next[0] != 0u &&
                   nodes_[nodes_[update[0]].next[0]].key == key;
        }

        /// <summary>删除一个键。</summary>
        /// <param name="key">键值。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Erase(Int64 key) noexcept
        {
            SizeType update[4u] = {};
            FindPredecessors(key, update);
            const SizeType target = nodes_[update[0]].next[0];
            if (target == 0u || nodes_[target].key != key) { return false; }
            for (SizeType i = 0u; i < nodes_[target].level; ++i)
            {
                nodes_[update[i]].next[i] = nodes_[target].next[i];
            }
            nodes_[target].level = 0u;
            --size_;
            return true;
        }

        /// <summary>取得当前键数。</summary>
        /// <returns>键数量。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }

        /// <summary>清空跳表。</summary>
        void Clear() noexcept
        {
            nodes_.clear();
            nodes_.push_back(Node());
            size_ = 0u;
            rngState_ = 0x9E3779B97F4A7C15ULL;
        }

    private:
        /// <summary>跳表节点。</summary>
        struct Node final
        {
            /// <summary>键值。</summary>
            Int64 key = 0;
            /// <summary>各层后继下标。</summary>
            SizeType next[4u] = {};
            /// <summary>节点层数。</summary>
            SizeType level = 4u;
        };

        /// <summary>生成随机层高。</summary>
        /// <returns>1..Levels 的层高。</returns>
        [[nodiscard]] SizeType RandomLevel() noexcept
        {
            rngState_ ^= rngState_ << 13;
            rngState_ ^= rngState_ >> 7;
            rngState_ ^= rngState_ << 17;
            SizeType level = 1u;
            while (level < Levels() && (rngState_ & 1u) != 0u)
            {
                ++level;
                rngState_ >>= 1;
            }
            return level;
        }

        /// <summary>查找每层前驱节点。</summary>
        /// <param name="key">目标键。</param>
        /// <param name="update">输出：各层前驱下标。</param>
        void FindPredecessors(Int64 key, SizeType (&update)[4u]) const noexcept
        {
            SizeType cursor = 0u;
            for (SizeType i = Levels(); i > 0u; --i)
            {
                const SizeType level = i - 1u;
                while (nodes_[cursor].next[level] != 0u &&
                       nodes_[nodes_[cursor].next[level]].key < key)
                {
                    cursor = nodes_[cursor].next[level];
                }
                update[level] = cursor;
            }
        }

        /// <summary>节点池（0 号头节点）。</summary>
        std::vector<Node> nodes_ = { Node() };
        /// <summary>当前键数。</summary>
        SizeType size_ = 0u;
        /// <summary>层高随机数状态。</summary>
        UInt64 rngState_ = 0x9E3779B97F4A7C15ULL;
""")


def _render_TimeWheel(ctx: dict) -> str:
    return _wrap(ctx, "环形时间轮定时任务", """        /// <summary>构造时间轮。</summary>
        TimeWheel() noexcept = default;

        /// <summary>取得时间轮槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return @LIM@; }

        /// <summary>在指定 tick 调度一个负载。</summary>
        /// <param name="tick">触发 tick。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>调度成功返回 true。</returns>
        bool Schedule(UInt64 tick, Int64 payload)
        {
            if (pending_ >= @LIM@ * 16u) { return false; }
            slots_[static_cast<SizeType>(tick % MaxSlots())].push_back(
                Entry{tick, payload});
            ++pending_;
            return true;
        }

        /// <summary>推进当前 tick 并取出所有到期负载。</summary>
        /// <param name="toTick">目标 tick（单调递增）。</param>
        /// <returns>按调度顺序排列的到期负载。</returns>
        [[nodiscard]] std::vector<Int64> Advance(UInt64 toTick)
        {
            std::vector<Int64> due;
            if (toTick <= currentTick_) { return due; }
            const UInt64 limit = toTick - currentTick_ > MaxSlots()
                ? MaxSlots() : toTick - currentTick_;
            for (UInt64 step = 1u; step <= limit; ++step)
            {
                const UInt64 tick = currentTick_ + step;
                std::vector<Entry>& bucket = slots_[static_cast<SizeType>(tick % MaxSlots())];
                for (const Entry& entry : bucket)
                {
                    if (entry.tick == tick) { due.push_back(entry.payload); }
                }
                bucket.clear();
            }
            currentTick_ = toTick;
            pending_ -= due.size();
            return due;
        }

        /// <summary>取得待触发任务数。</summary>
        /// <returns>任务数量。</returns>
        [[nodiscard]] SizeType Pending() const noexcept { return pending_; }

        /// <summary>取得当前 tick。</summary>
        /// <returns>当前时钟刻度。</returns>
        [[nodiscard]] UInt64 CurrentTick() const noexcept { return currentTick_; }

        /// <summary>清空时间轮。</summary>
        void Clear() noexcept
        {
            for (auto& bucket : slots_) { bucket.clear(); }
            pending_ = 0;
            currentTick_ = 0;
        }

    private:
        /// <summary>定时任务条目。</summary>
        struct Entry final
        {
            /// <summary>触发 tick。</summary>
            UInt64 tick = 0;
            /// <summary>任务负载。</summary>
            Int64 payload = 0;
        };

        /// <summary>槽位数组。</summary>
        std::vector<Entry> slots_[@LIM@];
        /// <summary>待触发任务数。</summary>
        SizeType pending_ = 0;
        /// <summary>当前 tick。</summary>
        UInt64 currentTick_ = 0;
""")


EXT3_RENDERERS = {
    "BloomFilterLite": _render_BloomFilterLite,
    "CountMinSketch": _render_CountMinSketch,
    "CuckooFilter": _render_CuckooFilter,
    "ConsistentHashRing": _render_ConsistentHashRing,
    "FenwickTree": _render_FenwickTree,
    "SegmentTree": _render_SegmentTree,
    "SparseTable": _render_SparseTable,
    "TriePrefix": _render_TriePrefix,
    "RadixSortLite": _render_RadixSortLite,
    "BoundedHeap": _render_BoundedHeap,
    "IntervalMerger": _render_IntervalMerger,
    "BitMatrix": _render_BitMatrix,
    "RingBuffer": _render_RingBuffer,
    "WatermarkTracker": _render_WatermarkTracker,
    "HeavyHitters": _render_HeavyHitters,
    "HyperLogLogLite": _render_HyperLogLogLite,
    "LruCacheLite": _render_LruCacheLite,
    "BatchedCommit": _render_BatchedCommit,
    "SkipListLite": _render_SkipListLite,
    "TimeWheel": _render_TimeWheel,
}


def make_ext3_context(batch: int, domain: tuple, archetype: str) -> dict:
    tag, _, _ = domain
    return {
        "batch": batch,
        "domain": tag,
        "archetype": archetype,
        "name": tag + archetype,
        "limit": 16 + (batch % 7) * 4,  # 16..40，保证 SparseTable 7 层足够
    }
