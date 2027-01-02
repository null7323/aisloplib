#pragma once
// Extension/Batches/B0331_B0340.h
// 第三轮批次 331..340，每批 20 个扩展类型，合计 200 个类型。
// 由 Bridge/Tools/gen_round3.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 331：ScanRows · 扫描行区间
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0331
{
/// <summary>ScanRows 域的 ScanRowsBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class ScanRowsBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        ScanRowsBloomFilterLite() noexcept = default;

        /// <summary>取得位数组容量（位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] static constexpr SizeType MaxBits() noexcept { return 24 * 64u; }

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
        UInt64 bits_[24] = {};
        /// <summary>加入键数。</summary>
        SizeType count_ = 0;
};

/// <summary>ScanRows 域的 ScanRowsCountMinSketch：计数最小频率草图。</summary>
class ScanRowsCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        ScanRowsCountMinSketch() noexcept = default;

        /// <summary>取得草图行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 24; }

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
        SizeType table_[24][32u] = {};
        /// <summary>累计更新次数。</summary>
        SizeType count_ = 0;
};

/// <summary>ScanRows 域的 ScanRowsCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class ScanRowsCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        ScanRowsCuckooFilter() noexcept = default;

        /// <summary>取得双桶槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 24; }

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
        UInt16 buckets_[24][2] = {};
        /// <summary>已插入元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>ScanRows 域的 ScanRowsConsistentHashRing：一致性哈希环分片。</summary>
class ScanRowsConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        ScanRowsConsistentHashRing() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 24; }

        /// <summary>加入一个节点标识（自动混合为环上位置）。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>加入成功返回 true。</returns>
        bool AddNode(UInt64 nodeId)
        {
            if (nodes_.size() >= 24) { return false; }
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
};

/// <summary>ScanRows 域的 ScanRowsFenwickTree：树状数组动态前缀和。</summary>
class ScanRowsFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        ScanRowsFenwickTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 24; }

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
        Int64 tree_[24 + 1u] = {};
        /// <summary>全量总和。</summary>
        Int64 total_ = 0;
};

/// <summary>ScanRows 域的 ScanRowsSegmentTree：线段树区间求和。</summary>
class ScanRowsSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        ScanRowsSegmentTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 24; }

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
        Int64 tree_[4u * 24] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
};

/// <summary>ScanRows 域的 ScanRowsSparseTable：稀疏表静态区间最小值。</summary>
class ScanRowsSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        ScanRowsSparseTable() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 24; }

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
        Int64 table_[7u][24] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
        /// <summary>已构建层数。</summary>
        SizeType levels_ = 0;
};

/// <summary>ScanRows 域的 ScanRowsTriePrefix：小写字母前缀树。</summary>
class ScanRowsTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        ScanRowsTriePrefix() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 24 * 16u; }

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
};

/// <summary>ScanRows 域的 ScanRowsRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class ScanRowsRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        ScanRowsRadixSortLite() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 24 * 1024u; }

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
};

/// <summary>ScanRows 域的 ScanRowsBoundedHeap：有界最小堆。</summary>
class ScanRowsBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        ScanRowsBoundedHeap() noexcept = default;

        /// <summary>取得堆容量上限。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return 24; }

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
};

/// <summary>ScanRows 域的 ScanRowsIntervalMerger：区间合并与覆盖长度。</summary>
class ScanRowsIntervalMerger final
{
public:
        /// <summary>区间端点（闭区间）。</summary>
        struct Interval final
        {
            /// <summary>区间起点。</summary>
            Int64 begin = 0;
            /// <summary>区间终点。</summary>
            Int64 end = 0;
        };

        /// <summary>构造空区间集合。</summary>
        ScanRowsIntervalMerger() noexcept = default;

        /// <summary>取得区间数量上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxIntervals() noexcept { return 24; }

        /// <summary>加入一个闭区间。</summary>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点。</param>
        /// <returns>合法且未超容量返回 true。</returns>
        bool Add(Int64 begin, Int64 end)
        {
            if (begin > end || intervals_.size() >= 24) { return false; }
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
};

/// <summary>ScanRows 域的 ScanRowsBitMatrix：定宽位矩阵。</summary>
class ScanRowsBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        ScanRowsBitMatrix() noexcept = default;

        /// <summary>取得最大行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 24; }

        /// <summary>取得最大列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] static constexpr SizeType MaxCols() noexcept { return 24; }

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
        UInt64 words_[24 * ((24 + 63u) / 64u)] = {};
};

/// <summary>ScanRows 域的 ScanRowsRingBuffer：定容覆盖写环形缓冲。</summary>
class ScanRowsRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        ScanRowsRingBuffer() noexcept = default;

        /// <summary>取得缓冲容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 24; }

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
        Int64 data_[24] = {};
        /// <summary>最旧元素下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>ScanRows 域的 ScanRowsWatermarkTracker：单调高水位与乱序统计。</summary>
class ScanRowsWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        ScanRowsWatermarkTracker() noexcept = default;

        /// <summary>取得最大样本数。</summary>
        /// <returns>样本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 24 * 1024u; }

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
};

/// <summary>ScanRows 域的 ScanRowsHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class ScanRowsHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        ScanRowsHeavyHitters() noexcept = default;

        /// <summary>取得摘要槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 24; }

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
        Slot slots_[24];
};

/// <summary>ScanRows 域的 ScanRowsHyperLogLogLite：分桶前导零基数估计。</summary>
class ScanRowsHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        ScanRowsHyperLogLogLite() noexcept = default;

        /// <summary>取得寄存器数量。</summary>
        /// <returns>寄存器数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRegisters() noexcept { return 24; }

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
        UInt8 registers_[24] = {};
};

/// <summary>ScanRows 域的 ScanRowsLruCacheLite：定容 LRU 缓存。</summary>
class ScanRowsLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        ScanRowsLruCacheLite() noexcept
        {
            nodes_.resize(Capacity() + 2u);
            ResetList();
        }

        /// <summary>取得缓存容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 24; }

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
        [[nodiscard]] static constexpr SizeType IndexSize() noexcept { return 24 * 2u + 1u; }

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
        IndexSlot index_[24 * 2u + 1u] = {};
        /// <summary>可复用节点下标栈。</summary>
        SizeType freeNodes_[24] = {};
        /// <summary>空闲栈长度。</summary>
        SizeType freeCount_ = 0u;
        /// <summary>当前条目数。</summary>
        SizeType size_ = 0u;
        /// <summary>累计淘汰数。</summary>
        SizeType evictions_ = 0u;
};

/// <summary>ScanRows 域的 ScanRowsBatchedCommit：序号化批次提交器。</summary>
class ScanRowsBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        ScanRowsBatchedCommit() noexcept = default;

        /// <summary>取得单批最大条数。</summary>
        /// <returns>批次上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBatch() noexcept { return 24; }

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
};

/// <summary>ScanRows 域的 ScanRowsSkipListLite：四层索引跳表。</summary>
class ScanRowsSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        ScanRowsSkipListLite() noexcept = default;

        /// <summary>取得节点数量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 24; }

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
};

/// <summary>ScanRows 域的 ScanRowsTimeWheel：环形时间轮定时任务。</summary>
class ScanRowsTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        ScanRowsTimeWheel() noexcept = default;

        /// <summary>取得时间轮槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 24; }

        /// <summary>在指定 tick 调度一个负载。</summary>
        /// <param name="tick">触发 tick。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>调度成功返回 true。</returns>
        bool Schedule(UInt64 tick, Int64 payload)
        {
            if (pending_ >= 24 * 16u) { return false; }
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
        std::vector<Entry> slots_[24];
        /// <summary>待触发任务数。</summary>
        SizeType pending_ = 0;
        /// <summary>当前 tick。</summary>
        UInt64 currentTick_ = 0;
};

}  // namespace ASL::Extension::B0331

// ---------------------------------------------------------------------------
// 批次 332：ScoreRank · 记分索引
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0332
{
/// <summary>ScoreRank 域的 ScoreRankBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class ScoreRankBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        ScoreRankBloomFilterLite() noexcept = default;

        /// <summary>取得位数组容量（位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] static constexpr SizeType MaxBits() noexcept { return 28 * 64u; }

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
        UInt64 bits_[28] = {};
        /// <summary>加入键数。</summary>
        SizeType count_ = 0;
};

/// <summary>ScoreRank 域的 ScoreRankCountMinSketch：计数最小频率草图。</summary>
class ScoreRankCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        ScoreRankCountMinSketch() noexcept = default;

        /// <summary>取得草图行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 28; }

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
        SizeType table_[28][32u] = {};
        /// <summary>累计更新次数。</summary>
        SizeType count_ = 0;
};

/// <summary>ScoreRank 域的 ScoreRankCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class ScoreRankCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        ScoreRankCuckooFilter() noexcept = default;

        /// <summary>取得双桶槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 28; }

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
        UInt16 buckets_[28][2] = {};
        /// <summary>已插入元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>ScoreRank 域的 ScoreRankConsistentHashRing：一致性哈希环分片。</summary>
class ScoreRankConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        ScoreRankConsistentHashRing() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 28; }

        /// <summary>加入一个节点标识（自动混合为环上位置）。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>加入成功返回 true。</returns>
        bool AddNode(UInt64 nodeId)
        {
            if (nodes_.size() >= 28) { return false; }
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
};

/// <summary>ScoreRank 域的 ScoreRankFenwickTree：树状数组动态前缀和。</summary>
class ScoreRankFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        ScoreRankFenwickTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 28; }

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
        Int64 tree_[28 + 1u] = {};
        /// <summary>全量总和。</summary>
        Int64 total_ = 0;
};

/// <summary>ScoreRank 域的 ScoreRankSegmentTree：线段树区间求和。</summary>
class ScoreRankSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        ScoreRankSegmentTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 28; }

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
        Int64 tree_[4u * 28] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
};

/// <summary>ScoreRank 域的 ScoreRankSparseTable：稀疏表静态区间最小值。</summary>
class ScoreRankSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        ScoreRankSparseTable() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 28; }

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
        Int64 table_[7u][28] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
        /// <summary>已构建层数。</summary>
        SizeType levels_ = 0;
};

/// <summary>ScoreRank 域的 ScoreRankTriePrefix：小写字母前缀树。</summary>
class ScoreRankTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        ScoreRankTriePrefix() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 28 * 16u; }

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
};

/// <summary>ScoreRank 域的 ScoreRankRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class ScoreRankRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        ScoreRankRadixSortLite() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 28 * 1024u; }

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
};

/// <summary>ScoreRank 域的 ScoreRankBoundedHeap：有界最小堆。</summary>
class ScoreRankBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        ScoreRankBoundedHeap() noexcept = default;

        /// <summary>取得堆容量上限。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return 28; }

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
};

/// <summary>ScoreRank 域的 ScoreRankIntervalMerger：区间合并与覆盖长度。</summary>
class ScoreRankIntervalMerger final
{
public:
        /// <summary>区间端点（闭区间）。</summary>
        struct Interval final
        {
            /// <summary>区间起点。</summary>
            Int64 begin = 0;
            /// <summary>区间终点。</summary>
            Int64 end = 0;
        };

        /// <summary>构造空区间集合。</summary>
        ScoreRankIntervalMerger() noexcept = default;

        /// <summary>取得区间数量上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxIntervals() noexcept { return 28; }

        /// <summary>加入一个闭区间。</summary>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点。</param>
        /// <returns>合法且未超容量返回 true。</returns>
        bool Add(Int64 begin, Int64 end)
        {
            if (begin > end || intervals_.size() >= 28) { return false; }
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
};

/// <summary>ScoreRank 域的 ScoreRankBitMatrix：定宽位矩阵。</summary>
class ScoreRankBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        ScoreRankBitMatrix() noexcept = default;

        /// <summary>取得最大行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 28; }

        /// <summary>取得最大列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] static constexpr SizeType MaxCols() noexcept { return 28; }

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
        UInt64 words_[28 * ((28 + 63u) / 64u)] = {};
};

/// <summary>ScoreRank 域的 ScoreRankRingBuffer：定容覆盖写环形缓冲。</summary>
class ScoreRankRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        ScoreRankRingBuffer() noexcept = default;

        /// <summary>取得缓冲容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 28; }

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
        Int64 data_[28] = {};
        /// <summary>最旧元素下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>ScoreRank 域的 ScoreRankWatermarkTracker：单调高水位与乱序统计。</summary>
class ScoreRankWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        ScoreRankWatermarkTracker() noexcept = default;

        /// <summary>取得最大样本数。</summary>
        /// <returns>样本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 28 * 1024u; }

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
};

/// <summary>ScoreRank 域的 ScoreRankHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class ScoreRankHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        ScoreRankHeavyHitters() noexcept = default;

        /// <summary>取得摘要槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 28; }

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
        Slot slots_[28];
};

/// <summary>ScoreRank 域的 ScoreRankHyperLogLogLite：分桶前导零基数估计。</summary>
class ScoreRankHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        ScoreRankHyperLogLogLite() noexcept = default;

        /// <summary>取得寄存器数量。</summary>
        /// <returns>寄存器数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRegisters() noexcept { return 28; }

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
        UInt8 registers_[28] = {};
};

/// <summary>ScoreRank 域的 ScoreRankLruCacheLite：定容 LRU 缓存。</summary>
class ScoreRankLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        ScoreRankLruCacheLite() noexcept
        {
            nodes_.resize(Capacity() + 2u);
            ResetList();
        }

        /// <summary>取得缓存容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 28; }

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
        [[nodiscard]] static constexpr SizeType IndexSize() noexcept { return 28 * 2u + 1u; }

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
        IndexSlot index_[28 * 2u + 1u] = {};
        /// <summary>可复用节点下标栈。</summary>
        SizeType freeNodes_[28] = {};
        /// <summary>空闲栈长度。</summary>
        SizeType freeCount_ = 0u;
        /// <summary>当前条目数。</summary>
        SizeType size_ = 0u;
        /// <summary>累计淘汰数。</summary>
        SizeType evictions_ = 0u;
};

/// <summary>ScoreRank 域的 ScoreRankBatchedCommit：序号化批次提交器。</summary>
class ScoreRankBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        ScoreRankBatchedCommit() noexcept = default;

        /// <summary>取得单批最大条数。</summary>
        /// <returns>批次上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBatch() noexcept { return 28; }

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
};

/// <summary>ScoreRank 域的 ScoreRankSkipListLite：四层索引跳表。</summary>
class ScoreRankSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        ScoreRankSkipListLite() noexcept = default;

        /// <summary>取得节点数量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 28; }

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
};

/// <summary>ScoreRank 域的 ScoreRankTimeWheel：环形时间轮定时任务。</summary>
class ScoreRankTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        ScoreRankTimeWheel() noexcept = default;

        /// <summary>取得时间轮槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 28; }

        /// <summary>在指定 tick 调度一个负载。</summary>
        /// <param name="tick">触发 tick。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>调度成功返回 true。</returns>
        bool Schedule(UInt64 tick, Int64 payload)
        {
            if (pending_ >= 28 * 16u) { return false; }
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
        std::vector<Entry> slots_[28];
        /// <summary>待触发任务数。</summary>
        SizeType pending_ = 0;
        /// <summary>当前 tick。</summary>
        UInt64 currentTick_ = 0;
};

}  // namespace ASL::Extension::B0332

// ---------------------------------------------------------------------------
// 批次 333：DriftWatch · 漂移监测
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0333
{
/// <summary>DriftWatch 域的 DriftWatchBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class DriftWatchBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        DriftWatchBloomFilterLite() noexcept = default;

        /// <summary>取得位数组容量（位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] static constexpr SizeType MaxBits() noexcept { return 32 * 64u; }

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
        UInt64 bits_[32] = {};
        /// <summary>加入键数。</summary>
        SizeType count_ = 0;
};

/// <summary>DriftWatch 域的 DriftWatchCountMinSketch：计数最小频率草图。</summary>
class DriftWatchCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        DriftWatchCountMinSketch() noexcept = default;

        /// <summary>取得草图行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 32; }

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
        SizeType table_[32][32u] = {};
        /// <summary>累计更新次数。</summary>
        SizeType count_ = 0;
};

/// <summary>DriftWatch 域的 DriftWatchCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class DriftWatchCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        DriftWatchCuckooFilter() noexcept = default;

        /// <summary>取得双桶槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 32; }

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
        UInt16 buckets_[32][2] = {};
        /// <summary>已插入元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>DriftWatch 域的 DriftWatchConsistentHashRing：一致性哈希环分片。</summary>
class DriftWatchConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        DriftWatchConsistentHashRing() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 32; }

        /// <summary>加入一个节点标识（自动混合为环上位置）。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>加入成功返回 true。</returns>
        bool AddNode(UInt64 nodeId)
        {
            if (nodes_.size() >= 32) { return false; }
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
};

/// <summary>DriftWatch 域的 DriftWatchFenwickTree：树状数组动态前缀和。</summary>
class DriftWatchFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        DriftWatchFenwickTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 32; }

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
        Int64 tree_[32 + 1u] = {};
        /// <summary>全量总和。</summary>
        Int64 total_ = 0;
};

/// <summary>DriftWatch 域的 DriftWatchSegmentTree：线段树区间求和。</summary>
class DriftWatchSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        DriftWatchSegmentTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 32; }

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
        Int64 tree_[4u * 32] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
};

/// <summary>DriftWatch 域的 DriftWatchSparseTable：稀疏表静态区间最小值。</summary>
class DriftWatchSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        DriftWatchSparseTable() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 32; }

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
        Int64 table_[7u][32] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
        /// <summary>已构建层数。</summary>
        SizeType levels_ = 0;
};

/// <summary>DriftWatch 域的 DriftWatchTriePrefix：小写字母前缀树。</summary>
class DriftWatchTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        DriftWatchTriePrefix() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 32 * 16u; }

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
};

/// <summary>DriftWatch 域的 DriftWatchRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class DriftWatchRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        DriftWatchRadixSortLite() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 32 * 1024u; }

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
};

/// <summary>DriftWatch 域的 DriftWatchBoundedHeap：有界最小堆。</summary>
class DriftWatchBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        DriftWatchBoundedHeap() noexcept = default;

        /// <summary>取得堆容量上限。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return 32; }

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
};

/// <summary>DriftWatch 域的 DriftWatchIntervalMerger：区间合并与覆盖长度。</summary>
class DriftWatchIntervalMerger final
{
public:
        /// <summary>区间端点（闭区间）。</summary>
        struct Interval final
        {
            /// <summary>区间起点。</summary>
            Int64 begin = 0;
            /// <summary>区间终点。</summary>
            Int64 end = 0;
        };

        /// <summary>构造空区间集合。</summary>
        DriftWatchIntervalMerger() noexcept = default;

        /// <summary>取得区间数量上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxIntervals() noexcept { return 32; }

        /// <summary>加入一个闭区间。</summary>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点。</param>
        /// <returns>合法且未超容量返回 true。</returns>
        bool Add(Int64 begin, Int64 end)
        {
            if (begin > end || intervals_.size() >= 32) { return false; }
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
};

/// <summary>DriftWatch 域的 DriftWatchBitMatrix：定宽位矩阵。</summary>
class DriftWatchBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        DriftWatchBitMatrix() noexcept = default;

        /// <summary>取得最大行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 32; }

        /// <summary>取得最大列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] static constexpr SizeType MaxCols() noexcept { return 32; }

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
        UInt64 words_[32 * ((32 + 63u) / 64u)] = {};
};

/// <summary>DriftWatch 域的 DriftWatchRingBuffer：定容覆盖写环形缓冲。</summary>
class DriftWatchRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        DriftWatchRingBuffer() noexcept = default;

        /// <summary>取得缓冲容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 32; }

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
        Int64 data_[32] = {};
        /// <summary>最旧元素下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>DriftWatch 域的 DriftWatchWatermarkTracker：单调高水位与乱序统计。</summary>
class DriftWatchWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        DriftWatchWatermarkTracker() noexcept = default;

        /// <summary>取得最大样本数。</summary>
        /// <returns>样本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 32 * 1024u; }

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
};

/// <summary>DriftWatch 域的 DriftWatchHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class DriftWatchHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        DriftWatchHeavyHitters() noexcept = default;

        /// <summary>取得摘要槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 32; }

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
        Slot slots_[32];
};

/// <summary>DriftWatch 域的 DriftWatchHyperLogLogLite：分桶前导零基数估计。</summary>
class DriftWatchHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        DriftWatchHyperLogLogLite() noexcept = default;

        /// <summary>取得寄存器数量。</summary>
        /// <returns>寄存器数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRegisters() noexcept { return 32; }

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
        UInt8 registers_[32] = {};
};

/// <summary>DriftWatch 域的 DriftWatchLruCacheLite：定容 LRU 缓存。</summary>
class DriftWatchLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        DriftWatchLruCacheLite() noexcept
        {
            nodes_.resize(Capacity() + 2u);
            ResetList();
        }

        /// <summary>取得缓存容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 32; }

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
        [[nodiscard]] static constexpr SizeType IndexSize() noexcept { return 32 * 2u + 1u; }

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
        IndexSlot index_[32 * 2u + 1u] = {};
        /// <summary>可复用节点下标栈。</summary>
        SizeType freeNodes_[32] = {};
        /// <summary>空闲栈长度。</summary>
        SizeType freeCount_ = 0u;
        /// <summary>当前条目数。</summary>
        SizeType size_ = 0u;
        /// <summary>累计淘汰数。</summary>
        SizeType evictions_ = 0u;
};

/// <summary>DriftWatch 域的 DriftWatchBatchedCommit：序号化批次提交器。</summary>
class DriftWatchBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        DriftWatchBatchedCommit() noexcept = default;

        /// <summary>取得单批最大条数。</summary>
        /// <returns>批次上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBatch() noexcept { return 32; }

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
};

/// <summary>DriftWatch 域的 DriftWatchSkipListLite：四层索引跳表。</summary>
class DriftWatchSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        DriftWatchSkipListLite() noexcept = default;

        /// <summary>取得节点数量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 32; }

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
};

/// <summary>DriftWatch 域的 DriftWatchTimeWheel：环形时间轮定时任务。</summary>
class DriftWatchTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        DriftWatchTimeWheel() noexcept = default;

        /// <summary>取得时间轮槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 32; }

        /// <summary>在指定 tick 调度一个负载。</summary>
        /// <param name="tick">触发 tick。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>调度成功返回 true。</returns>
        bool Schedule(UInt64 tick, Int64 payload)
        {
            if (pending_ >= 32 * 16u) { return false; }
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
        std::vector<Entry> slots_[32];
        /// <summary>待触发任务数。</summary>
        SizeType pending_ = 0;
        /// <summary>当前 tick。</summary>
        UInt64 currentTick_ = 0;
};

}  // namespace ASL::Extension::B0333

// ---------------------------------------------------------------------------
// 批次 334：KalmanBin · 滤波样本
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0334
{
/// <summary>KalmanBin 域的 KalmanBinBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class KalmanBinBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        KalmanBinBloomFilterLite() noexcept = default;

        /// <summary>取得位数组容量（位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] static constexpr SizeType MaxBits() noexcept { return 36 * 64u; }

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
        UInt64 bits_[36] = {};
        /// <summary>加入键数。</summary>
        SizeType count_ = 0;
};

/// <summary>KalmanBin 域的 KalmanBinCountMinSketch：计数最小频率草图。</summary>
class KalmanBinCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        KalmanBinCountMinSketch() noexcept = default;

        /// <summary>取得草图行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 36; }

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
        SizeType table_[36][32u] = {};
        /// <summary>累计更新次数。</summary>
        SizeType count_ = 0;
};

/// <summary>KalmanBin 域的 KalmanBinCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class KalmanBinCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        KalmanBinCuckooFilter() noexcept = default;

        /// <summary>取得双桶槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 36; }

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
        UInt16 buckets_[36][2] = {};
        /// <summary>已插入元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>KalmanBin 域的 KalmanBinConsistentHashRing：一致性哈希环分片。</summary>
class KalmanBinConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        KalmanBinConsistentHashRing() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 36; }

        /// <summary>加入一个节点标识（自动混合为环上位置）。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>加入成功返回 true。</returns>
        bool AddNode(UInt64 nodeId)
        {
            if (nodes_.size() >= 36) { return false; }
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
};

/// <summary>KalmanBin 域的 KalmanBinFenwickTree：树状数组动态前缀和。</summary>
class KalmanBinFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        KalmanBinFenwickTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 36; }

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
        Int64 tree_[36 + 1u] = {};
        /// <summary>全量总和。</summary>
        Int64 total_ = 0;
};

/// <summary>KalmanBin 域的 KalmanBinSegmentTree：线段树区间求和。</summary>
class KalmanBinSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        KalmanBinSegmentTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 36; }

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
        Int64 tree_[4u * 36] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
};

/// <summary>KalmanBin 域的 KalmanBinSparseTable：稀疏表静态区间最小值。</summary>
class KalmanBinSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        KalmanBinSparseTable() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 36; }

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
        Int64 table_[7u][36] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
        /// <summary>已构建层数。</summary>
        SizeType levels_ = 0;
};

/// <summary>KalmanBin 域的 KalmanBinTriePrefix：小写字母前缀树。</summary>
class KalmanBinTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        KalmanBinTriePrefix() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 36 * 16u; }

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
};

/// <summary>KalmanBin 域的 KalmanBinRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class KalmanBinRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        KalmanBinRadixSortLite() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 36 * 1024u; }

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
};

/// <summary>KalmanBin 域的 KalmanBinBoundedHeap：有界最小堆。</summary>
class KalmanBinBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        KalmanBinBoundedHeap() noexcept = default;

        /// <summary>取得堆容量上限。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return 36; }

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
};

/// <summary>KalmanBin 域的 KalmanBinIntervalMerger：区间合并与覆盖长度。</summary>
class KalmanBinIntervalMerger final
{
public:
        /// <summary>区间端点（闭区间）。</summary>
        struct Interval final
        {
            /// <summary>区间起点。</summary>
            Int64 begin = 0;
            /// <summary>区间终点。</summary>
            Int64 end = 0;
        };

        /// <summary>构造空区间集合。</summary>
        KalmanBinIntervalMerger() noexcept = default;

        /// <summary>取得区间数量上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxIntervals() noexcept { return 36; }

        /// <summary>加入一个闭区间。</summary>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点。</param>
        /// <returns>合法且未超容量返回 true。</returns>
        bool Add(Int64 begin, Int64 end)
        {
            if (begin > end || intervals_.size() >= 36) { return false; }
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
};

/// <summary>KalmanBin 域的 KalmanBinBitMatrix：定宽位矩阵。</summary>
class KalmanBinBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        KalmanBinBitMatrix() noexcept = default;

        /// <summary>取得最大行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 36; }

        /// <summary>取得最大列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] static constexpr SizeType MaxCols() noexcept { return 36; }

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
        UInt64 words_[36 * ((36 + 63u) / 64u)] = {};
};

/// <summary>KalmanBin 域的 KalmanBinRingBuffer：定容覆盖写环形缓冲。</summary>
class KalmanBinRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        KalmanBinRingBuffer() noexcept = default;

        /// <summary>取得缓冲容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 36; }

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
        Int64 data_[36] = {};
        /// <summary>最旧元素下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>KalmanBin 域的 KalmanBinWatermarkTracker：单调高水位与乱序统计。</summary>
class KalmanBinWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        KalmanBinWatermarkTracker() noexcept = default;

        /// <summary>取得最大样本数。</summary>
        /// <returns>样本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 36 * 1024u; }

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
};

/// <summary>KalmanBin 域的 KalmanBinHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class KalmanBinHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        KalmanBinHeavyHitters() noexcept = default;

        /// <summary>取得摘要槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 36; }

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
        Slot slots_[36];
};

/// <summary>KalmanBin 域的 KalmanBinHyperLogLogLite：分桶前导零基数估计。</summary>
class KalmanBinHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        KalmanBinHyperLogLogLite() noexcept = default;

        /// <summary>取得寄存器数量。</summary>
        /// <returns>寄存器数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRegisters() noexcept { return 36; }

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
        UInt8 registers_[36] = {};
};

/// <summary>KalmanBin 域的 KalmanBinLruCacheLite：定容 LRU 缓存。</summary>
class KalmanBinLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        KalmanBinLruCacheLite() noexcept
        {
            nodes_.resize(Capacity() + 2u);
            ResetList();
        }

        /// <summary>取得缓存容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 36; }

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
        [[nodiscard]] static constexpr SizeType IndexSize() noexcept { return 36 * 2u + 1u; }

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
        IndexSlot index_[36 * 2u + 1u] = {};
        /// <summary>可复用节点下标栈。</summary>
        SizeType freeNodes_[36] = {};
        /// <summary>空闲栈长度。</summary>
        SizeType freeCount_ = 0u;
        /// <summary>当前条目数。</summary>
        SizeType size_ = 0u;
        /// <summary>累计淘汰数。</summary>
        SizeType evictions_ = 0u;
};

/// <summary>KalmanBin 域的 KalmanBinBatchedCommit：序号化批次提交器。</summary>
class KalmanBinBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        KalmanBinBatchedCommit() noexcept = default;

        /// <summary>取得单批最大条数。</summary>
        /// <returns>批次上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBatch() noexcept { return 36; }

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
};

/// <summary>KalmanBin 域的 KalmanBinSkipListLite：四层索引跳表。</summary>
class KalmanBinSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        KalmanBinSkipListLite() noexcept = default;

        /// <summary>取得节点数量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 36; }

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
};

/// <summary>KalmanBin 域的 KalmanBinTimeWheel：环形时间轮定时任务。</summary>
class KalmanBinTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        KalmanBinTimeWheel() noexcept = default;

        /// <summary>取得时间轮槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 36; }

        /// <summary>在指定 tick 调度一个负载。</summary>
        /// <param name="tick">触发 tick。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>调度成功返回 true。</returns>
        bool Schedule(UInt64 tick, Int64 payload)
        {
            if (pending_ >= 36 * 16u) { return false; }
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
        std::vector<Entry> slots_[36];
        /// <summary>待触发任务数。</summary>
        SizeType pending_ = 0;
        /// <summary>当前 tick。</summary>
        UInt64 currentTick_ = 0;
};

}  // namespace ASL::Extension::B0334

// ---------------------------------------------------------------------------
// 批次 335：BucketRoll · 分桶卷动
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0335
{
/// <summary>BucketRoll 域的 BucketRollBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class BucketRollBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        BucketRollBloomFilterLite() noexcept = default;

        /// <summary>取得位数组容量（位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] static constexpr SizeType MaxBits() noexcept { return 40 * 64u; }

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
        UInt64 bits_[40] = {};
        /// <summary>加入键数。</summary>
        SizeType count_ = 0;
};

/// <summary>BucketRoll 域的 BucketRollCountMinSketch：计数最小频率草图。</summary>
class BucketRollCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        BucketRollCountMinSketch() noexcept = default;

        /// <summary>取得草图行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 40; }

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
        SizeType table_[40][32u] = {};
        /// <summary>累计更新次数。</summary>
        SizeType count_ = 0;
};

/// <summary>BucketRoll 域的 BucketRollCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class BucketRollCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        BucketRollCuckooFilter() noexcept = default;

        /// <summary>取得双桶槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 40; }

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
        UInt16 buckets_[40][2] = {};
        /// <summary>已插入元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>BucketRoll 域的 BucketRollConsistentHashRing：一致性哈希环分片。</summary>
class BucketRollConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        BucketRollConsistentHashRing() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 40; }

        /// <summary>加入一个节点标识（自动混合为环上位置）。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>加入成功返回 true。</returns>
        bool AddNode(UInt64 nodeId)
        {
            if (nodes_.size() >= 40) { return false; }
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
};

/// <summary>BucketRoll 域的 BucketRollFenwickTree：树状数组动态前缀和。</summary>
class BucketRollFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        BucketRollFenwickTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 40; }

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
        Int64 tree_[40 + 1u] = {};
        /// <summary>全量总和。</summary>
        Int64 total_ = 0;
};

/// <summary>BucketRoll 域的 BucketRollSegmentTree：线段树区间求和。</summary>
class BucketRollSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        BucketRollSegmentTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 40; }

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
        Int64 tree_[4u * 40] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
};

/// <summary>BucketRoll 域的 BucketRollSparseTable：稀疏表静态区间最小值。</summary>
class BucketRollSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        BucketRollSparseTable() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 40; }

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
        Int64 table_[7u][40] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
        /// <summary>已构建层数。</summary>
        SizeType levels_ = 0;
};

/// <summary>BucketRoll 域的 BucketRollTriePrefix：小写字母前缀树。</summary>
class BucketRollTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        BucketRollTriePrefix() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 40 * 16u; }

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
};

/// <summary>BucketRoll 域的 BucketRollRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class BucketRollRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        BucketRollRadixSortLite() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 40 * 1024u; }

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
};

/// <summary>BucketRoll 域的 BucketRollBoundedHeap：有界最小堆。</summary>
class BucketRollBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        BucketRollBoundedHeap() noexcept = default;

        /// <summary>取得堆容量上限。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return 40; }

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
};

/// <summary>BucketRoll 域的 BucketRollIntervalMerger：区间合并与覆盖长度。</summary>
class BucketRollIntervalMerger final
{
public:
        /// <summary>区间端点（闭区间）。</summary>
        struct Interval final
        {
            /// <summary>区间起点。</summary>
            Int64 begin = 0;
            /// <summary>区间终点。</summary>
            Int64 end = 0;
        };

        /// <summary>构造空区间集合。</summary>
        BucketRollIntervalMerger() noexcept = default;

        /// <summary>取得区间数量上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxIntervals() noexcept { return 40; }

        /// <summary>加入一个闭区间。</summary>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点。</param>
        /// <returns>合法且未超容量返回 true。</returns>
        bool Add(Int64 begin, Int64 end)
        {
            if (begin > end || intervals_.size() >= 40) { return false; }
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
};

/// <summary>BucketRoll 域的 BucketRollBitMatrix：定宽位矩阵。</summary>
class BucketRollBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        BucketRollBitMatrix() noexcept = default;

        /// <summary>取得最大行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 40; }

        /// <summary>取得最大列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] static constexpr SizeType MaxCols() noexcept { return 40; }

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
        UInt64 words_[40 * ((40 + 63u) / 64u)] = {};
};

/// <summary>BucketRoll 域的 BucketRollRingBuffer：定容覆盖写环形缓冲。</summary>
class BucketRollRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        BucketRollRingBuffer() noexcept = default;

        /// <summary>取得缓冲容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 40; }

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
        Int64 data_[40] = {};
        /// <summary>最旧元素下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>BucketRoll 域的 BucketRollWatermarkTracker：单调高水位与乱序统计。</summary>
class BucketRollWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        BucketRollWatermarkTracker() noexcept = default;

        /// <summary>取得最大样本数。</summary>
        /// <returns>样本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 40 * 1024u; }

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
};

/// <summary>BucketRoll 域的 BucketRollHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class BucketRollHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        BucketRollHeavyHitters() noexcept = default;

        /// <summary>取得摘要槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 40; }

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
        Slot slots_[40];
};

/// <summary>BucketRoll 域的 BucketRollHyperLogLogLite：分桶前导零基数估计。</summary>
class BucketRollHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        BucketRollHyperLogLogLite() noexcept = default;

        /// <summary>取得寄存器数量。</summary>
        /// <returns>寄存器数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRegisters() noexcept { return 40; }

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
        UInt8 registers_[40] = {};
};

/// <summary>BucketRoll 域的 BucketRollLruCacheLite：定容 LRU 缓存。</summary>
class BucketRollLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        BucketRollLruCacheLite() noexcept
        {
            nodes_.resize(Capacity() + 2u);
            ResetList();
        }

        /// <summary>取得缓存容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 40; }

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
        [[nodiscard]] static constexpr SizeType IndexSize() noexcept { return 40 * 2u + 1u; }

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
        IndexSlot index_[40 * 2u + 1u] = {};
        /// <summary>可复用节点下标栈。</summary>
        SizeType freeNodes_[40] = {};
        /// <summary>空闲栈长度。</summary>
        SizeType freeCount_ = 0u;
        /// <summary>当前条目数。</summary>
        SizeType size_ = 0u;
        /// <summary>累计淘汰数。</summary>
        SizeType evictions_ = 0u;
};

/// <summary>BucketRoll 域的 BucketRollBatchedCommit：序号化批次提交器。</summary>
class BucketRollBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        BucketRollBatchedCommit() noexcept = default;

        /// <summary>取得单批最大条数。</summary>
        /// <returns>批次上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBatch() noexcept { return 40; }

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
};

/// <summary>BucketRoll 域的 BucketRollSkipListLite：四层索引跳表。</summary>
class BucketRollSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        BucketRollSkipListLite() noexcept = default;

        /// <summary>取得节点数量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 40; }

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
};

/// <summary>BucketRoll 域的 BucketRollTimeWheel：环形时间轮定时任务。</summary>
class BucketRollTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        BucketRollTimeWheel() noexcept = default;

        /// <summary>取得时间轮槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 40; }

        /// <summary>在指定 tick 调度一个负载。</summary>
        /// <param name="tick">触发 tick。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>调度成功返回 true。</returns>
        bool Schedule(UInt64 tick, Int64 payload)
        {
            if (pending_ >= 40 * 16u) { return false; }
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
        std::vector<Entry> slots_[40];
        /// <summary>待触发任务数。</summary>
        SizeType pending_ = 0;
        /// <summary>当前 tick。</summary>
        UInt64 currentTick_ = 0;
};

}  // namespace ASL::Extension::B0335

// ---------------------------------------------------------------------------
// 批次 336：FingerprintSlot · 指纹槽位
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0336
{
/// <summary>FingerprintSlot 域的 FingerprintSlotBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class FingerprintSlotBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        FingerprintSlotBloomFilterLite() noexcept = default;

        /// <summary>取得位数组容量（位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] static constexpr SizeType MaxBits() noexcept { return 16 * 64u; }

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
        UInt64 bits_[16] = {};
        /// <summary>加入键数。</summary>
        SizeType count_ = 0;
};

/// <summary>FingerprintSlot 域的 FingerprintSlotCountMinSketch：计数最小频率草图。</summary>
class FingerprintSlotCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        FingerprintSlotCountMinSketch() noexcept = default;

        /// <summary>取得草图行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 16; }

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
        SizeType table_[16][32u] = {};
        /// <summary>累计更新次数。</summary>
        SizeType count_ = 0;
};

/// <summary>FingerprintSlot 域的 FingerprintSlotCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class FingerprintSlotCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        FingerprintSlotCuckooFilter() noexcept = default;

        /// <summary>取得双桶槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 16; }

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
        UInt16 buckets_[16][2] = {};
        /// <summary>已插入元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>FingerprintSlot 域的 FingerprintSlotConsistentHashRing：一致性哈希环分片。</summary>
class FingerprintSlotConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        FingerprintSlotConsistentHashRing() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 16; }

        /// <summary>加入一个节点标识（自动混合为环上位置）。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>加入成功返回 true。</returns>
        bool AddNode(UInt64 nodeId)
        {
            if (nodes_.size() >= 16) { return false; }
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
};

/// <summary>FingerprintSlot 域的 FingerprintSlotFenwickTree：树状数组动态前缀和。</summary>
class FingerprintSlotFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        FingerprintSlotFenwickTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 16; }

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
        Int64 tree_[16 + 1u] = {};
        /// <summary>全量总和。</summary>
        Int64 total_ = 0;
};

/// <summary>FingerprintSlot 域的 FingerprintSlotSegmentTree：线段树区间求和。</summary>
class FingerprintSlotSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        FingerprintSlotSegmentTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 16; }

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
        Int64 tree_[4u * 16] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
};

/// <summary>FingerprintSlot 域的 FingerprintSlotSparseTable：稀疏表静态区间最小值。</summary>
class FingerprintSlotSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        FingerprintSlotSparseTable() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 16; }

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
        Int64 table_[7u][16] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
        /// <summary>已构建层数。</summary>
        SizeType levels_ = 0;
};

/// <summary>FingerprintSlot 域的 FingerprintSlotTriePrefix：小写字母前缀树。</summary>
class FingerprintSlotTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        FingerprintSlotTriePrefix() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 16 * 16u; }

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
};

/// <summary>FingerprintSlot 域的 FingerprintSlotRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class FingerprintSlotRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        FingerprintSlotRadixSortLite() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 16 * 1024u; }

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
};

/// <summary>FingerprintSlot 域的 FingerprintSlotBoundedHeap：有界最小堆。</summary>
class FingerprintSlotBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        FingerprintSlotBoundedHeap() noexcept = default;

        /// <summary>取得堆容量上限。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return 16; }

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
};

/// <summary>FingerprintSlot 域的 FingerprintSlotIntervalMerger：区间合并与覆盖长度。</summary>
class FingerprintSlotIntervalMerger final
{
public:
        /// <summary>区间端点（闭区间）。</summary>
        struct Interval final
        {
            /// <summary>区间起点。</summary>
            Int64 begin = 0;
            /// <summary>区间终点。</summary>
            Int64 end = 0;
        };

        /// <summary>构造空区间集合。</summary>
        FingerprintSlotIntervalMerger() noexcept = default;

        /// <summary>取得区间数量上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxIntervals() noexcept { return 16; }

        /// <summary>加入一个闭区间。</summary>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点。</param>
        /// <returns>合法且未超容量返回 true。</returns>
        bool Add(Int64 begin, Int64 end)
        {
            if (begin > end || intervals_.size() >= 16) { return false; }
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
};

/// <summary>FingerprintSlot 域的 FingerprintSlotBitMatrix：定宽位矩阵。</summary>
class FingerprintSlotBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        FingerprintSlotBitMatrix() noexcept = default;

        /// <summary>取得最大行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 16; }

        /// <summary>取得最大列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] static constexpr SizeType MaxCols() noexcept { return 16; }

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
        UInt64 words_[16 * ((16 + 63u) / 64u)] = {};
};

/// <summary>FingerprintSlot 域的 FingerprintSlotRingBuffer：定容覆盖写环形缓冲。</summary>
class FingerprintSlotRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        FingerprintSlotRingBuffer() noexcept = default;

        /// <summary>取得缓冲容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 16; }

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
        Int64 data_[16] = {};
        /// <summary>最旧元素下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>FingerprintSlot 域的 FingerprintSlotWatermarkTracker：单调高水位与乱序统计。</summary>
class FingerprintSlotWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        FingerprintSlotWatermarkTracker() noexcept = default;

        /// <summary>取得最大样本数。</summary>
        /// <returns>样本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 16 * 1024u; }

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
};

/// <summary>FingerprintSlot 域的 FingerprintSlotHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class FingerprintSlotHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        FingerprintSlotHeavyHitters() noexcept = default;

        /// <summary>取得摘要槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 16; }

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
        Slot slots_[16];
};

/// <summary>FingerprintSlot 域的 FingerprintSlotHyperLogLogLite：分桶前导零基数估计。</summary>
class FingerprintSlotHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        FingerprintSlotHyperLogLogLite() noexcept = default;

        /// <summary>取得寄存器数量。</summary>
        /// <returns>寄存器数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRegisters() noexcept { return 16; }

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
        UInt8 registers_[16] = {};
};

/// <summary>FingerprintSlot 域的 FingerprintSlotLruCacheLite：定容 LRU 缓存。</summary>
class FingerprintSlotLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        FingerprintSlotLruCacheLite() noexcept
        {
            nodes_.resize(Capacity() + 2u);
            ResetList();
        }

        /// <summary>取得缓存容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 16; }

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
        [[nodiscard]] static constexpr SizeType IndexSize() noexcept { return 16 * 2u + 1u; }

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
        IndexSlot index_[16 * 2u + 1u] = {};
        /// <summary>可复用节点下标栈。</summary>
        SizeType freeNodes_[16] = {};
        /// <summary>空闲栈长度。</summary>
        SizeType freeCount_ = 0u;
        /// <summary>当前条目数。</summary>
        SizeType size_ = 0u;
        /// <summary>累计淘汰数。</summary>
        SizeType evictions_ = 0u;
};

/// <summary>FingerprintSlot 域的 FingerprintSlotBatchedCommit：序号化批次提交器。</summary>
class FingerprintSlotBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        FingerprintSlotBatchedCommit() noexcept = default;

        /// <summary>取得单批最大条数。</summary>
        /// <returns>批次上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBatch() noexcept { return 16; }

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
};

/// <summary>FingerprintSlot 域的 FingerprintSlotSkipListLite：四层索引跳表。</summary>
class FingerprintSlotSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        FingerprintSlotSkipListLite() noexcept = default;

        /// <summary>取得节点数量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 16; }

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
};

/// <summary>FingerprintSlot 域的 FingerprintSlotTimeWheel：环形时间轮定时任务。</summary>
class FingerprintSlotTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        FingerprintSlotTimeWheel() noexcept = default;

        /// <summary>取得时间轮槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 16; }

        /// <summary>在指定 tick 调度一个负载。</summary>
        /// <param name="tick">触发 tick。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>调度成功返回 true。</returns>
        bool Schedule(UInt64 tick, Int64 payload)
        {
            if (pending_ >= 16 * 16u) { return false; }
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
        std::vector<Entry> slots_[16];
        /// <summary>待触发任务数。</summary>
        SizeType pending_ = 0;
        /// <summary>当前 tick。</summary>
        UInt64 currentTick_ = 0;
};

}  // namespace ASL::Extension::B0336

// ---------------------------------------------------------------------------
// 批次 337：LeaseEpoch · 租约代际
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0337
{
/// <summary>LeaseEpoch 域的 LeaseEpochBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class LeaseEpochBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        LeaseEpochBloomFilterLite() noexcept = default;

        /// <summary>取得位数组容量（位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] static constexpr SizeType MaxBits() noexcept { return 20 * 64u; }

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
        UInt64 bits_[20] = {};
        /// <summary>加入键数。</summary>
        SizeType count_ = 0;
};

/// <summary>LeaseEpoch 域的 LeaseEpochCountMinSketch：计数最小频率草图。</summary>
class LeaseEpochCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        LeaseEpochCountMinSketch() noexcept = default;

        /// <summary>取得草图行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 20; }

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
        SizeType table_[20][32u] = {};
        /// <summary>累计更新次数。</summary>
        SizeType count_ = 0;
};

/// <summary>LeaseEpoch 域的 LeaseEpochCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class LeaseEpochCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        LeaseEpochCuckooFilter() noexcept = default;

        /// <summary>取得双桶槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 20; }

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
        UInt16 buckets_[20][2] = {};
        /// <summary>已插入元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>LeaseEpoch 域的 LeaseEpochConsistentHashRing：一致性哈希环分片。</summary>
class LeaseEpochConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        LeaseEpochConsistentHashRing() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 20; }

        /// <summary>加入一个节点标识（自动混合为环上位置）。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>加入成功返回 true。</returns>
        bool AddNode(UInt64 nodeId)
        {
            if (nodes_.size() >= 20) { return false; }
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
};

/// <summary>LeaseEpoch 域的 LeaseEpochFenwickTree：树状数组动态前缀和。</summary>
class LeaseEpochFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        LeaseEpochFenwickTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 20; }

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
        Int64 tree_[20 + 1u] = {};
        /// <summary>全量总和。</summary>
        Int64 total_ = 0;
};

/// <summary>LeaseEpoch 域的 LeaseEpochSegmentTree：线段树区间求和。</summary>
class LeaseEpochSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        LeaseEpochSegmentTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 20; }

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
        Int64 tree_[4u * 20] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
};

/// <summary>LeaseEpoch 域的 LeaseEpochSparseTable：稀疏表静态区间最小值。</summary>
class LeaseEpochSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        LeaseEpochSparseTable() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 20; }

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
        Int64 table_[7u][20] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
        /// <summary>已构建层数。</summary>
        SizeType levels_ = 0;
};

/// <summary>LeaseEpoch 域的 LeaseEpochTriePrefix：小写字母前缀树。</summary>
class LeaseEpochTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        LeaseEpochTriePrefix() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 20 * 16u; }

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
};

/// <summary>LeaseEpoch 域的 LeaseEpochRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class LeaseEpochRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        LeaseEpochRadixSortLite() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 20 * 1024u; }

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
};

/// <summary>LeaseEpoch 域的 LeaseEpochBoundedHeap：有界最小堆。</summary>
class LeaseEpochBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        LeaseEpochBoundedHeap() noexcept = default;

        /// <summary>取得堆容量上限。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return 20; }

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
};

/// <summary>LeaseEpoch 域的 LeaseEpochIntervalMerger：区间合并与覆盖长度。</summary>
class LeaseEpochIntervalMerger final
{
public:
        /// <summary>区间端点（闭区间）。</summary>
        struct Interval final
        {
            /// <summary>区间起点。</summary>
            Int64 begin = 0;
            /// <summary>区间终点。</summary>
            Int64 end = 0;
        };

        /// <summary>构造空区间集合。</summary>
        LeaseEpochIntervalMerger() noexcept = default;

        /// <summary>取得区间数量上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxIntervals() noexcept { return 20; }

        /// <summary>加入一个闭区间。</summary>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点。</param>
        /// <returns>合法且未超容量返回 true。</returns>
        bool Add(Int64 begin, Int64 end)
        {
            if (begin > end || intervals_.size() >= 20) { return false; }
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
};

/// <summary>LeaseEpoch 域的 LeaseEpochBitMatrix：定宽位矩阵。</summary>
class LeaseEpochBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        LeaseEpochBitMatrix() noexcept = default;

        /// <summary>取得最大行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 20; }

        /// <summary>取得最大列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] static constexpr SizeType MaxCols() noexcept { return 20; }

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
        UInt64 words_[20 * ((20 + 63u) / 64u)] = {};
};

/// <summary>LeaseEpoch 域的 LeaseEpochRingBuffer：定容覆盖写环形缓冲。</summary>
class LeaseEpochRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        LeaseEpochRingBuffer() noexcept = default;

        /// <summary>取得缓冲容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 20; }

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
        Int64 data_[20] = {};
        /// <summary>最旧元素下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>LeaseEpoch 域的 LeaseEpochWatermarkTracker：单调高水位与乱序统计。</summary>
class LeaseEpochWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        LeaseEpochWatermarkTracker() noexcept = default;

        /// <summary>取得最大样本数。</summary>
        /// <returns>样本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 20 * 1024u; }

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
};

/// <summary>LeaseEpoch 域的 LeaseEpochHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class LeaseEpochHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        LeaseEpochHeavyHitters() noexcept = default;

        /// <summary>取得摘要槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 20; }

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
        Slot slots_[20];
};

/// <summary>LeaseEpoch 域的 LeaseEpochHyperLogLogLite：分桶前导零基数估计。</summary>
class LeaseEpochHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        LeaseEpochHyperLogLogLite() noexcept = default;

        /// <summary>取得寄存器数量。</summary>
        /// <returns>寄存器数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRegisters() noexcept { return 20; }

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
        UInt8 registers_[20] = {};
};

/// <summary>LeaseEpoch 域的 LeaseEpochLruCacheLite：定容 LRU 缓存。</summary>
class LeaseEpochLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        LeaseEpochLruCacheLite() noexcept
        {
            nodes_.resize(Capacity() + 2u);
            ResetList();
        }

        /// <summary>取得缓存容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 20; }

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
        [[nodiscard]] static constexpr SizeType IndexSize() noexcept { return 20 * 2u + 1u; }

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
        IndexSlot index_[20 * 2u + 1u] = {};
        /// <summary>可复用节点下标栈。</summary>
        SizeType freeNodes_[20] = {};
        /// <summary>空闲栈长度。</summary>
        SizeType freeCount_ = 0u;
        /// <summary>当前条目数。</summary>
        SizeType size_ = 0u;
        /// <summary>累计淘汰数。</summary>
        SizeType evictions_ = 0u;
};

/// <summary>LeaseEpoch 域的 LeaseEpochBatchedCommit：序号化批次提交器。</summary>
class LeaseEpochBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        LeaseEpochBatchedCommit() noexcept = default;

        /// <summary>取得单批最大条数。</summary>
        /// <returns>批次上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBatch() noexcept { return 20; }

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
};

/// <summary>LeaseEpoch 域的 LeaseEpochSkipListLite：四层索引跳表。</summary>
class LeaseEpochSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        LeaseEpochSkipListLite() noexcept = default;

        /// <summary>取得节点数量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 20; }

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
};

/// <summary>LeaseEpoch 域的 LeaseEpochTimeWheel：环形时间轮定时任务。</summary>
class LeaseEpochTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        LeaseEpochTimeWheel() noexcept = default;

        /// <summary>取得时间轮槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 20; }

        /// <summary>在指定 tick 调度一个负载。</summary>
        /// <param name="tick">触发 tick。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>调度成功返回 true。</returns>
        bool Schedule(UInt64 tick, Int64 payload)
        {
            if (pending_ >= 20 * 16u) { return false; }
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
        std::vector<Entry> slots_[20];
        /// <summary>待触发任务数。</summary>
        SizeType pending_ = 0;
        /// <summary>当前 tick。</summary>
        UInt64 currentTick_ = 0;
};

}  // namespace ASL::Extension::B0337

// ---------------------------------------------------------------------------
// 批次 338：QuotaBank · 配额池
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0338
{
/// <summary>QuotaBank 域的 QuotaBankBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class QuotaBankBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        QuotaBankBloomFilterLite() noexcept = default;

        /// <summary>取得位数组容量（位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] static constexpr SizeType MaxBits() noexcept { return 24 * 64u; }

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
        UInt64 bits_[24] = {};
        /// <summary>加入键数。</summary>
        SizeType count_ = 0;
};

/// <summary>QuotaBank 域的 QuotaBankCountMinSketch：计数最小频率草图。</summary>
class QuotaBankCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        QuotaBankCountMinSketch() noexcept = default;

        /// <summary>取得草图行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 24; }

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
        SizeType table_[24][32u] = {};
        /// <summary>累计更新次数。</summary>
        SizeType count_ = 0;
};

/// <summary>QuotaBank 域的 QuotaBankCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class QuotaBankCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        QuotaBankCuckooFilter() noexcept = default;

        /// <summary>取得双桶槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 24; }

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
        UInt16 buckets_[24][2] = {};
        /// <summary>已插入元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>QuotaBank 域的 QuotaBankConsistentHashRing：一致性哈希环分片。</summary>
class QuotaBankConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        QuotaBankConsistentHashRing() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 24; }

        /// <summary>加入一个节点标识（自动混合为环上位置）。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>加入成功返回 true。</returns>
        bool AddNode(UInt64 nodeId)
        {
            if (nodes_.size() >= 24) { return false; }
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
};

/// <summary>QuotaBank 域的 QuotaBankFenwickTree：树状数组动态前缀和。</summary>
class QuotaBankFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        QuotaBankFenwickTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 24; }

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
        Int64 tree_[24 + 1u] = {};
        /// <summary>全量总和。</summary>
        Int64 total_ = 0;
};

/// <summary>QuotaBank 域的 QuotaBankSegmentTree：线段树区间求和。</summary>
class QuotaBankSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        QuotaBankSegmentTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 24; }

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
        Int64 tree_[4u * 24] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
};

/// <summary>QuotaBank 域的 QuotaBankSparseTable：稀疏表静态区间最小值。</summary>
class QuotaBankSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        QuotaBankSparseTable() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 24; }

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
        Int64 table_[7u][24] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
        /// <summary>已构建层数。</summary>
        SizeType levels_ = 0;
};

/// <summary>QuotaBank 域的 QuotaBankTriePrefix：小写字母前缀树。</summary>
class QuotaBankTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        QuotaBankTriePrefix() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 24 * 16u; }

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
};

/// <summary>QuotaBank 域的 QuotaBankRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class QuotaBankRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        QuotaBankRadixSortLite() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 24 * 1024u; }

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
};

/// <summary>QuotaBank 域的 QuotaBankBoundedHeap：有界最小堆。</summary>
class QuotaBankBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        QuotaBankBoundedHeap() noexcept = default;

        /// <summary>取得堆容量上限。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return 24; }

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
};

/// <summary>QuotaBank 域的 QuotaBankIntervalMerger：区间合并与覆盖长度。</summary>
class QuotaBankIntervalMerger final
{
public:
        /// <summary>区间端点（闭区间）。</summary>
        struct Interval final
        {
            /// <summary>区间起点。</summary>
            Int64 begin = 0;
            /// <summary>区间终点。</summary>
            Int64 end = 0;
        };

        /// <summary>构造空区间集合。</summary>
        QuotaBankIntervalMerger() noexcept = default;

        /// <summary>取得区间数量上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxIntervals() noexcept { return 24; }

        /// <summary>加入一个闭区间。</summary>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点。</param>
        /// <returns>合法且未超容量返回 true。</returns>
        bool Add(Int64 begin, Int64 end)
        {
            if (begin > end || intervals_.size() >= 24) { return false; }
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
};

/// <summary>QuotaBank 域的 QuotaBankBitMatrix：定宽位矩阵。</summary>
class QuotaBankBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        QuotaBankBitMatrix() noexcept = default;

        /// <summary>取得最大行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 24; }

        /// <summary>取得最大列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] static constexpr SizeType MaxCols() noexcept { return 24; }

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
        UInt64 words_[24 * ((24 + 63u) / 64u)] = {};
};

/// <summary>QuotaBank 域的 QuotaBankRingBuffer：定容覆盖写环形缓冲。</summary>
class QuotaBankRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        QuotaBankRingBuffer() noexcept = default;

        /// <summary>取得缓冲容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 24; }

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
        Int64 data_[24] = {};
        /// <summary>最旧元素下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>QuotaBank 域的 QuotaBankWatermarkTracker：单调高水位与乱序统计。</summary>
class QuotaBankWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        QuotaBankWatermarkTracker() noexcept = default;

        /// <summary>取得最大样本数。</summary>
        /// <returns>样本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 24 * 1024u; }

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
};

/// <summary>QuotaBank 域的 QuotaBankHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class QuotaBankHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        QuotaBankHeavyHitters() noexcept = default;

        /// <summary>取得摘要槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 24; }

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
        Slot slots_[24];
};

/// <summary>QuotaBank 域的 QuotaBankHyperLogLogLite：分桶前导零基数估计。</summary>
class QuotaBankHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        QuotaBankHyperLogLogLite() noexcept = default;

        /// <summary>取得寄存器数量。</summary>
        /// <returns>寄存器数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRegisters() noexcept { return 24; }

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
        UInt8 registers_[24] = {};
};

/// <summary>QuotaBank 域的 QuotaBankLruCacheLite：定容 LRU 缓存。</summary>
class QuotaBankLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        QuotaBankLruCacheLite() noexcept
        {
            nodes_.resize(Capacity() + 2u);
            ResetList();
        }

        /// <summary>取得缓存容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 24; }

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
        [[nodiscard]] static constexpr SizeType IndexSize() noexcept { return 24 * 2u + 1u; }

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
        IndexSlot index_[24 * 2u + 1u] = {};
        /// <summary>可复用节点下标栈。</summary>
        SizeType freeNodes_[24] = {};
        /// <summary>空闲栈长度。</summary>
        SizeType freeCount_ = 0u;
        /// <summary>当前条目数。</summary>
        SizeType size_ = 0u;
        /// <summary>累计淘汰数。</summary>
        SizeType evictions_ = 0u;
};

/// <summary>QuotaBank 域的 QuotaBankBatchedCommit：序号化批次提交器。</summary>
class QuotaBankBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        QuotaBankBatchedCommit() noexcept = default;

        /// <summary>取得单批最大条数。</summary>
        /// <returns>批次上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBatch() noexcept { return 24; }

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
};

/// <summary>QuotaBank 域的 QuotaBankSkipListLite：四层索引跳表。</summary>
class QuotaBankSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        QuotaBankSkipListLite() noexcept = default;

        /// <summary>取得节点数量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 24; }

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
};

/// <summary>QuotaBank 域的 QuotaBankTimeWheel：环形时间轮定时任务。</summary>
class QuotaBankTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        QuotaBankTimeWheel() noexcept = default;

        /// <summary>取得时间轮槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 24; }

        /// <summary>在指定 tick 调度一个负载。</summary>
        /// <param name="tick">触发 tick。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>调度成功返回 true。</returns>
        bool Schedule(UInt64 tick, Int64 payload)
        {
            if (pending_ >= 24 * 16u) { return false; }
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
        std::vector<Entry> slots_[24];
        /// <summary>待触发任务数。</summary>
        SizeType pending_ = 0;
        /// <summary>当前 tick。</summary>
        UInt64 currentTick_ = 0;
};

}  // namespace ASL::Extension::B0338

// ---------------------------------------------------------------------------
// 批次 339：AlertKey · 告警键
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0339
{
/// <summary>AlertKey 域的 AlertKeyBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class AlertKeyBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        AlertKeyBloomFilterLite() noexcept = default;

        /// <summary>取得位数组容量（位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] static constexpr SizeType MaxBits() noexcept { return 28 * 64u; }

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
        UInt64 bits_[28] = {};
        /// <summary>加入键数。</summary>
        SizeType count_ = 0;
};

/// <summary>AlertKey 域的 AlertKeyCountMinSketch：计数最小频率草图。</summary>
class AlertKeyCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        AlertKeyCountMinSketch() noexcept = default;

        /// <summary>取得草图行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 28; }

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
        SizeType table_[28][32u] = {};
        /// <summary>累计更新次数。</summary>
        SizeType count_ = 0;
};

/// <summary>AlertKey 域的 AlertKeyCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class AlertKeyCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        AlertKeyCuckooFilter() noexcept = default;

        /// <summary>取得双桶槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 28; }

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
        UInt16 buckets_[28][2] = {};
        /// <summary>已插入元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>AlertKey 域的 AlertKeyConsistentHashRing：一致性哈希环分片。</summary>
class AlertKeyConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        AlertKeyConsistentHashRing() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 28; }

        /// <summary>加入一个节点标识（自动混合为环上位置）。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>加入成功返回 true。</returns>
        bool AddNode(UInt64 nodeId)
        {
            if (nodes_.size() >= 28) { return false; }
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
};

/// <summary>AlertKey 域的 AlertKeyFenwickTree：树状数组动态前缀和。</summary>
class AlertKeyFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        AlertKeyFenwickTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 28; }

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
        Int64 tree_[28 + 1u] = {};
        /// <summary>全量总和。</summary>
        Int64 total_ = 0;
};

/// <summary>AlertKey 域的 AlertKeySegmentTree：线段树区间求和。</summary>
class AlertKeySegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        AlertKeySegmentTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 28; }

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
        Int64 tree_[4u * 28] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
};

/// <summary>AlertKey 域的 AlertKeySparseTable：稀疏表静态区间最小值。</summary>
class AlertKeySparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        AlertKeySparseTable() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 28; }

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
        Int64 table_[7u][28] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
        /// <summary>已构建层数。</summary>
        SizeType levels_ = 0;
};

/// <summary>AlertKey 域的 AlertKeyTriePrefix：小写字母前缀树。</summary>
class AlertKeyTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        AlertKeyTriePrefix() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 28 * 16u; }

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
};

/// <summary>AlertKey 域的 AlertKeyRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class AlertKeyRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        AlertKeyRadixSortLite() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 28 * 1024u; }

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
};

/// <summary>AlertKey 域的 AlertKeyBoundedHeap：有界最小堆。</summary>
class AlertKeyBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        AlertKeyBoundedHeap() noexcept = default;

        /// <summary>取得堆容量上限。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return 28; }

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
};

/// <summary>AlertKey 域的 AlertKeyIntervalMerger：区间合并与覆盖长度。</summary>
class AlertKeyIntervalMerger final
{
public:
        /// <summary>区间端点（闭区间）。</summary>
        struct Interval final
        {
            /// <summary>区间起点。</summary>
            Int64 begin = 0;
            /// <summary>区间终点。</summary>
            Int64 end = 0;
        };

        /// <summary>构造空区间集合。</summary>
        AlertKeyIntervalMerger() noexcept = default;

        /// <summary>取得区间数量上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxIntervals() noexcept { return 28; }

        /// <summary>加入一个闭区间。</summary>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点。</param>
        /// <returns>合法且未超容量返回 true。</returns>
        bool Add(Int64 begin, Int64 end)
        {
            if (begin > end || intervals_.size() >= 28) { return false; }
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
};

/// <summary>AlertKey 域的 AlertKeyBitMatrix：定宽位矩阵。</summary>
class AlertKeyBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        AlertKeyBitMatrix() noexcept = default;

        /// <summary>取得最大行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 28; }

        /// <summary>取得最大列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] static constexpr SizeType MaxCols() noexcept { return 28; }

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
        UInt64 words_[28 * ((28 + 63u) / 64u)] = {};
};

/// <summary>AlertKey 域的 AlertKeyRingBuffer：定容覆盖写环形缓冲。</summary>
class AlertKeyRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        AlertKeyRingBuffer() noexcept = default;

        /// <summary>取得缓冲容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 28; }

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
        Int64 data_[28] = {};
        /// <summary>最旧元素下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>AlertKey 域的 AlertKeyWatermarkTracker：单调高水位与乱序统计。</summary>
class AlertKeyWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        AlertKeyWatermarkTracker() noexcept = default;

        /// <summary>取得最大样本数。</summary>
        /// <returns>样本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 28 * 1024u; }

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
};

/// <summary>AlertKey 域的 AlertKeyHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class AlertKeyHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        AlertKeyHeavyHitters() noexcept = default;

        /// <summary>取得摘要槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 28; }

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
        Slot slots_[28];
};

/// <summary>AlertKey 域的 AlertKeyHyperLogLogLite：分桶前导零基数估计。</summary>
class AlertKeyHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        AlertKeyHyperLogLogLite() noexcept = default;

        /// <summary>取得寄存器数量。</summary>
        /// <returns>寄存器数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRegisters() noexcept { return 28; }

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
        UInt8 registers_[28] = {};
};

/// <summary>AlertKey 域的 AlertKeyLruCacheLite：定容 LRU 缓存。</summary>
class AlertKeyLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        AlertKeyLruCacheLite() noexcept
        {
            nodes_.resize(Capacity() + 2u);
            ResetList();
        }

        /// <summary>取得缓存容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 28; }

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
        [[nodiscard]] static constexpr SizeType IndexSize() noexcept { return 28 * 2u + 1u; }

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
        IndexSlot index_[28 * 2u + 1u] = {};
        /// <summary>可复用节点下标栈。</summary>
        SizeType freeNodes_[28] = {};
        /// <summary>空闲栈长度。</summary>
        SizeType freeCount_ = 0u;
        /// <summary>当前条目数。</summary>
        SizeType size_ = 0u;
        /// <summary>累计淘汰数。</summary>
        SizeType evictions_ = 0u;
};

/// <summary>AlertKey 域的 AlertKeyBatchedCommit：序号化批次提交器。</summary>
class AlertKeyBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        AlertKeyBatchedCommit() noexcept = default;

        /// <summary>取得单批最大条数。</summary>
        /// <returns>批次上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBatch() noexcept { return 28; }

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
};

/// <summary>AlertKey 域的 AlertKeySkipListLite：四层索引跳表。</summary>
class AlertKeySkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        AlertKeySkipListLite() noexcept = default;

        /// <summary>取得节点数量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 28; }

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
};

/// <summary>AlertKey 域的 AlertKeyTimeWheel：环形时间轮定时任务。</summary>
class AlertKeyTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        AlertKeyTimeWheel() noexcept = default;

        /// <summary>取得时间轮槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 28; }

        /// <summary>在指定 tick 调度一个负载。</summary>
        /// <param name="tick">触发 tick。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>调度成功返回 true。</returns>
        bool Schedule(UInt64 tick, Int64 payload)
        {
            if (pending_ >= 28 * 16u) { return false; }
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
        std::vector<Entry> slots_[28];
        /// <summary>待触发任务数。</summary>
        SizeType pending_ = 0;
        /// <summary>当前 tick。</summary>
        UInt64 currentTick_ = 0;
};

}  // namespace ASL::Extension::B0339

// ---------------------------------------------------------------------------
// 批次 340：PublishFlip · 发布切换
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0340
{
/// <summary>PublishFlip 域的 PublishFlipBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class PublishFlipBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        PublishFlipBloomFilterLite() noexcept = default;

        /// <summary>取得位数组容量（位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] static constexpr SizeType MaxBits() noexcept { return 32 * 64u; }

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
        UInt64 bits_[32] = {};
        /// <summary>加入键数。</summary>
        SizeType count_ = 0;
};

/// <summary>PublishFlip 域的 PublishFlipCountMinSketch：计数最小频率草图。</summary>
class PublishFlipCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        PublishFlipCountMinSketch() noexcept = default;

        /// <summary>取得草图行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 32; }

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
        SizeType table_[32][32u] = {};
        /// <summary>累计更新次数。</summary>
        SizeType count_ = 0;
};

/// <summary>PublishFlip 域的 PublishFlipCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class PublishFlipCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        PublishFlipCuckooFilter() noexcept = default;

        /// <summary>取得双桶槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 32; }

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
        UInt16 buckets_[32][2] = {};
        /// <summary>已插入元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>PublishFlip 域的 PublishFlipConsistentHashRing：一致性哈希环分片。</summary>
class PublishFlipConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        PublishFlipConsistentHashRing() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 32; }

        /// <summary>加入一个节点标识（自动混合为环上位置）。</summary>
        /// <param name="nodeId">节点标识。</param>
        /// <returns>加入成功返回 true。</returns>
        bool AddNode(UInt64 nodeId)
        {
            if (nodes_.size() >= 32) { return false; }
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
};

/// <summary>PublishFlip 域的 PublishFlipFenwickTree：树状数组动态前缀和。</summary>
class PublishFlipFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        PublishFlipFenwickTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 32; }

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
        Int64 tree_[32 + 1u] = {};
        /// <summary>全量总和。</summary>
        Int64 total_ = 0;
};

/// <summary>PublishFlip 域的 PublishFlipSegmentTree：线段树区间求和。</summary>
class PublishFlipSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        PublishFlipSegmentTree() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 32; }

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
        Int64 tree_[4u * 32] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
};

/// <summary>PublishFlip 域的 PublishFlipSparseTable：稀疏表静态区间最小值。</summary>
class PublishFlipSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        PublishFlipSparseTable() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 32; }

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
        Int64 table_[7u][32] = {};
        /// <summary>当前元素数。</summary>
        SizeType size_ = 0;
        /// <summary>已构建层数。</summary>
        SizeType levels_ = 0;
};

/// <summary>PublishFlip 域的 PublishFlipTriePrefix：小写字母前缀树。</summary>
class PublishFlipTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        PublishFlipTriePrefix() noexcept = default;

        /// <summary>取得节点容量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxNodes() noexcept { return 32 * 16u; }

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
};

/// <summary>PublishFlip 域的 PublishFlipRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class PublishFlipRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        PublishFlipRadixSortLite() noexcept = default;

        /// <summary>取得最大元素数。</summary>
        /// <returns>元素上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 32 * 1024u; }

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
};

/// <summary>PublishFlip 域的 PublishFlipBoundedHeap：有界最小堆。</summary>
class PublishFlipBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        PublishFlipBoundedHeap() noexcept = default;

        /// <summary>取得堆容量上限。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType MaxCapacity() noexcept { return 32; }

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
};

/// <summary>PublishFlip 域的 PublishFlipIntervalMerger：区间合并与覆盖长度。</summary>
class PublishFlipIntervalMerger final
{
public:
        /// <summary>区间端点（闭区间）。</summary>
        struct Interval final
        {
            /// <summary>区间起点。</summary>
            Int64 begin = 0;
            /// <summary>区间终点。</summary>
            Int64 end = 0;
        };

        /// <summary>构造空区间集合。</summary>
        PublishFlipIntervalMerger() noexcept = default;

        /// <summary>取得区间数量上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxIntervals() noexcept { return 32; }

        /// <summary>加入一个闭区间。</summary>
        /// <param name="begin">起点。</param>
        /// <param name="end">终点。</param>
        /// <returns>合法且未超容量返回 true。</returns>
        bool Add(Int64 begin, Int64 end)
        {
            if (begin > end || intervals_.size() >= 32) { return false; }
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
};

/// <summary>PublishFlip 域的 PublishFlipBitMatrix：定宽位矩阵。</summary>
class PublishFlipBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        PublishFlipBitMatrix() noexcept = default;

        /// <summary>取得最大行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRows() noexcept { return 32; }

        /// <summary>取得最大列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] static constexpr SizeType MaxCols() noexcept { return 32; }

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
        UInt64 words_[32 * ((32 + 63u) / 64u)] = {};
};

/// <summary>PublishFlip 域的 PublishFlipRingBuffer：定容覆盖写环形缓冲。</summary>
class PublishFlipRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        PublishFlipRingBuffer() noexcept = default;

        /// <summary>取得缓冲容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 32; }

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
        Int64 data_[32] = {};
        /// <summary>最旧元素下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前元素数。</summary>
        SizeType count_ = 0;
};

/// <summary>PublishFlip 域的 PublishFlipWatermarkTracker：单调高水位与乱序统计。</summary>
class PublishFlipWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        PublishFlipWatermarkTracker() noexcept = default;

        /// <summary>取得最大样本数。</summary>
        /// <returns>样本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 32 * 1024u; }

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
};

/// <summary>PublishFlip 域的 PublishFlipHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class PublishFlipHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        PublishFlipHeavyHitters() noexcept = default;

        /// <summary>取得摘要槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 32; }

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
        Slot slots_[32];
};

/// <summary>PublishFlip 域的 PublishFlipHyperLogLogLite：分桶前导零基数估计。</summary>
class PublishFlipHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        PublishFlipHyperLogLogLite() noexcept = default;

        /// <summary>取得寄存器数量。</summary>
        /// <returns>寄存器数。</returns>
        [[nodiscard]] static constexpr SizeType MaxRegisters() noexcept { return 32; }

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
        UInt8 registers_[32] = {};
};

/// <summary>PublishFlip 域的 PublishFlipLruCacheLite：定容 LRU 缓存。</summary>
class PublishFlipLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        PublishFlipLruCacheLite() noexcept
        {
            nodes_.resize(Capacity() + 2u);
            ResetList();
        }

        /// <summary>取得缓存容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 32; }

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
        [[nodiscard]] static constexpr SizeType IndexSize() noexcept { return 32 * 2u + 1u; }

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
        IndexSlot index_[32 * 2u + 1u] = {};
        /// <summary>可复用节点下标栈。</summary>
        SizeType freeNodes_[32] = {};
        /// <summary>空闲栈长度。</summary>
        SizeType freeCount_ = 0u;
        /// <summary>当前条目数。</summary>
        SizeType size_ = 0u;
        /// <summary>累计淘汰数。</summary>
        SizeType evictions_ = 0u;
};

/// <summary>PublishFlip 域的 PublishFlipBatchedCommit：序号化批次提交器。</summary>
class PublishFlipBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        PublishFlipBatchedCommit() noexcept = default;

        /// <summary>取得单批最大条数。</summary>
        /// <returns>批次上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBatch() noexcept { return 32; }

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
};

/// <summary>PublishFlip 域的 PublishFlipSkipListLite：四层索引跳表。</summary>
class PublishFlipSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        PublishFlipSkipListLite() noexcept = default;

        /// <summary>取得节点数量上限。</summary>
        /// <returns>节点上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 32; }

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
};

/// <summary>PublishFlip 域的 PublishFlipTimeWheel：环形时间轮定时任务。</summary>
class PublishFlipTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        PublishFlipTimeWheel() noexcept = default;

        /// <summary>取得时间轮槽数。</summary>
        /// <returns>槽数。</returns>
        [[nodiscard]] static constexpr SizeType MaxSlots() noexcept { return 32; }

        /// <summary>在指定 tick 调度一个负载。</summary>
        /// <param name="tick">触发 tick。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>调度成功返回 true。</returns>
        bool Schedule(UInt64 tick, Int64 payload)
        {
            if (pending_ >= 32 * 16u) { return false; }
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
        std::vector<Entry> slots_[32];
        /// <summary>待触发任务数。</summary>
        SizeType pending_ = 0;
        /// <summary>当前 tick。</summary>
        UInt64 currentTick_ = 0;
};

}  // namespace ASL::Extension::B0340

