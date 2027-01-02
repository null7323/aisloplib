#pragma once
// Extension/Batches/B0321_B0330.h
// 第三轮批次 321..330，每批 20 个扩展类型，合计 200 个类型。
// 由 Bridge/Tools/gen_round3.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 321：UploadParts · 上传分块
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0321
{
/// <summary>UploadParts 域的 UploadPartsBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class UploadPartsBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        UploadPartsBloomFilterLite() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsCountMinSketch：计数最小频率草图。</summary>
class UploadPartsCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        UploadPartsCountMinSketch() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class UploadPartsCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        UploadPartsCuckooFilter() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsConsistentHashRing：一致性哈希环分片。</summary>
class UploadPartsConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        UploadPartsConsistentHashRing() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsFenwickTree：树状数组动态前缀和。</summary>
class UploadPartsFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        UploadPartsFenwickTree() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsSegmentTree：线段树区间求和。</summary>
class UploadPartsSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        UploadPartsSegmentTree() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsSparseTable：稀疏表静态区间最小值。</summary>
class UploadPartsSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        UploadPartsSparseTable() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsTriePrefix：小写字母前缀树。</summary>
class UploadPartsTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        UploadPartsTriePrefix() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class UploadPartsRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        UploadPartsRadixSortLite() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsBoundedHeap：有界最小堆。</summary>
class UploadPartsBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        UploadPartsBoundedHeap() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsIntervalMerger：区间合并与覆盖长度。</summary>
class UploadPartsIntervalMerger final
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
        UploadPartsIntervalMerger() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsBitMatrix：定宽位矩阵。</summary>
class UploadPartsBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        UploadPartsBitMatrix() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsRingBuffer：定容覆盖写环形缓冲。</summary>
class UploadPartsRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        UploadPartsRingBuffer() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsWatermarkTracker：单调高水位与乱序统计。</summary>
class UploadPartsWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        UploadPartsWatermarkTracker() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class UploadPartsHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        UploadPartsHeavyHitters() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsHyperLogLogLite：分桶前导零基数估计。</summary>
class UploadPartsHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        UploadPartsHyperLogLogLite() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsLruCacheLite：定容 LRU 缓存。</summary>
class UploadPartsLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        UploadPartsLruCacheLite() noexcept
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

/// <summary>UploadParts 域的 UploadPartsBatchedCommit：序号化批次提交器。</summary>
class UploadPartsBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        UploadPartsBatchedCommit() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsSkipListLite：四层索引跳表。</summary>
class UploadPartsSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        UploadPartsSkipListLite() noexcept = default;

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

/// <summary>UploadParts 域的 UploadPartsTimeWheel：环形时间轮定时任务。</summary>
class UploadPartsTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        UploadPartsTimeWheel() noexcept = default;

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

}  // namespace ASL::Extension::B0321

// ---------------------------------------------------------------------------
// 批次 322：ManifestTree · 清单索引
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0322
{
/// <summary>ManifestTree 域的 ManifestTreeBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class ManifestTreeBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        ManifestTreeBloomFilterLite() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeCountMinSketch：计数最小频率草图。</summary>
class ManifestTreeCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        ManifestTreeCountMinSketch() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class ManifestTreeCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        ManifestTreeCuckooFilter() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeConsistentHashRing：一致性哈希环分片。</summary>
class ManifestTreeConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        ManifestTreeConsistentHashRing() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeFenwickTree：树状数组动态前缀和。</summary>
class ManifestTreeFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        ManifestTreeFenwickTree() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeSegmentTree：线段树区间求和。</summary>
class ManifestTreeSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        ManifestTreeSegmentTree() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeSparseTable：稀疏表静态区间最小值。</summary>
class ManifestTreeSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        ManifestTreeSparseTable() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeTriePrefix：小写字母前缀树。</summary>
class ManifestTreeTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        ManifestTreeTriePrefix() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class ManifestTreeRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        ManifestTreeRadixSortLite() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeBoundedHeap：有界最小堆。</summary>
class ManifestTreeBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        ManifestTreeBoundedHeap() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeIntervalMerger：区间合并与覆盖长度。</summary>
class ManifestTreeIntervalMerger final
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
        ManifestTreeIntervalMerger() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeBitMatrix：定宽位矩阵。</summary>
class ManifestTreeBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        ManifestTreeBitMatrix() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeRingBuffer：定容覆盖写环形缓冲。</summary>
class ManifestTreeRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        ManifestTreeRingBuffer() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeWatermarkTracker：单调高水位与乱序统计。</summary>
class ManifestTreeWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        ManifestTreeWatermarkTracker() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class ManifestTreeHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        ManifestTreeHeavyHitters() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeHyperLogLogLite：分桶前导零基数估计。</summary>
class ManifestTreeHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        ManifestTreeHyperLogLogLite() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeLruCacheLite：定容 LRU 缓存。</summary>
class ManifestTreeLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        ManifestTreeLruCacheLite() noexcept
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

/// <summary>ManifestTree 域的 ManifestTreeBatchedCommit：序号化批次提交器。</summary>
class ManifestTreeBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        ManifestTreeBatchedCommit() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeSkipListLite：四层索引跳表。</summary>
class ManifestTreeSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        ManifestTreeSkipListLite() noexcept = default;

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

/// <summary>ManifestTree 域的 ManifestTreeTimeWheel：环形时间轮定时任务。</summary>
class ManifestTreeTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        ManifestTreeTimeWheel() noexcept = default;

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

}  // namespace ASL::Extension::B0322

// ---------------------------------------------------------------------------
// 批次 323：ExportQueue · 导出队列
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0323
{
/// <summary>ExportQueue 域的 ExportQueueBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class ExportQueueBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        ExportQueueBloomFilterLite() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueCountMinSketch：计数最小频率草图。</summary>
class ExportQueueCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        ExportQueueCountMinSketch() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class ExportQueueCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        ExportQueueCuckooFilter() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueConsistentHashRing：一致性哈希环分片。</summary>
class ExportQueueConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        ExportQueueConsistentHashRing() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueFenwickTree：树状数组动态前缀和。</summary>
class ExportQueueFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        ExportQueueFenwickTree() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueSegmentTree：线段树区间求和。</summary>
class ExportQueueSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        ExportQueueSegmentTree() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueSparseTable：稀疏表静态区间最小值。</summary>
class ExportQueueSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        ExportQueueSparseTable() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueTriePrefix：小写字母前缀树。</summary>
class ExportQueueTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        ExportQueueTriePrefix() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class ExportQueueRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        ExportQueueRadixSortLite() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueBoundedHeap：有界最小堆。</summary>
class ExportQueueBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        ExportQueueBoundedHeap() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueIntervalMerger：区间合并与覆盖长度。</summary>
class ExportQueueIntervalMerger final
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
        ExportQueueIntervalMerger() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueBitMatrix：定宽位矩阵。</summary>
class ExportQueueBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        ExportQueueBitMatrix() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueRingBuffer：定容覆盖写环形缓冲。</summary>
class ExportQueueRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        ExportQueueRingBuffer() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueWatermarkTracker：单调高水位与乱序统计。</summary>
class ExportQueueWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        ExportQueueWatermarkTracker() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class ExportQueueHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        ExportQueueHeavyHitters() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueHyperLogLogLite：分桶前导零基数估计。</summary>
class ExportQueueHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        ExportQueueHyperLogLogLite() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueLruCacheLite：定容 LRU 缓存。</summary>
class ExportQueueLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        ExportQueueLruCacheLite() noexcept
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

/// <summary>ExportQueue 域的 ExportQueueBatchedCommit：序号化批次提交器。</summary>
class ExportQueueBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        ExportQueueBatchedCommit() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueSkipListLite：四层索引跳表。</summary>
class ExportQueueSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        ExportQueueSkipListLite() noexcept = default;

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

/// <summary>ExportQueue 域的 ExportQueueTimeWheel：环形时间轮定时任务。</summary>
class ExportQueueTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        ExportQueueTimeWheel() noexcept = default;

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

}  // namespace ASL::Extension::B0323

// ---------------------------------------------------------------------------
// 批次 324：FirehoseKey · 高速流键
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0324
{
/// <summary>FirehoseKey 域的 FirehoseKeyBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class FirehoseKeyBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        FirehoseKeyBloomFilterLite() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyCountMinSketch：计数最小频率草图。</summary>
class FirehoseKeyCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        FirehoseKeyCountMinSketch() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class FirehoseKeyCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        FirehoseKeyCuckooFilter() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyConsistentHashRing：一致性哈希环分片。</summary>
class FirehoseKeyConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        FirehoseKeyConsistentHashRing() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyFenwickTree：树状数组动态前缀和。</summary>
class FirehoseKeyFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        FirehoseKeyFenwickTree() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeySegmentTree：线段树区间求和。</summary>
class FirehoseKeySegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        FirehoseKeySegmentTree() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeySparseTable：稀疏表静态区间最小值。</summary>
class FirehoseKeySparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        FirehoseKeySparseTable() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyTriePrefix：小写字母前缀树。</summary>
class FirehoseKeyTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        FirehoseKeyTriePrefix() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class FirehoseKeyRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        FirehoseKeyRadixSortLite() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyBoundedHeap：有界最小堆。</summary>
class FirehoseKeyBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        FirehoseKeyBoundedHeap() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyIntervalMerger：区间合并与覆盖长度。</summary>
class FirehoseKeyIntervalMerger final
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
        FirehoseKeyIntervalMerger() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyBitMatrix：定宽位矩阵。</summary>
class FirehoseKeyBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        FirehoseKeyBitMatrix() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyRingBuffer：定容覆盖写环形缓冲。</summary>
class FirehoseKeyRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        FirehoseKeyRingBuffer() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyWatermarkTracker：单调高水位与乱序统计。</summary>
class FirehoseKeyWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        FirehoseKeyWatermarkTracker() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class FirehoseKeyHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        FirehoseKeyHeavyHitters() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyHyperLogLogLite：分桶前导零基数估计。</summary>
class FirehoseKeyHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        FirehoseKeyHyperLogLogLite() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyLruCacheLite：定容 LRU 缓存。</summary>
class FirehoseKeyLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        FirehoseKeyLruCacheLite() noexcept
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

/// <summary>FirehoseKey 域的 FirehoseKeyBatchedCommit：序号化批次提交器。</summary>
class FirehoseKeyBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        FirehoseKeyBatchedCommit() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeySkipListLite：四层索引跳表。</summary>
class FirehoseKeySkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        FirehoseKeySkipListLite() noexcept = default;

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

/// <summary>FirehoseKey 域的 FirehoseKeyTimeWheel：环形时间轮定时任务。</summary>
class FirehoseKeyTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        FirehoseKeyTimeWheel() noexcept = default;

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

}  // namespace ASL::Extension::B0324

// ---------------------------------------------------------------------------
// 批次 325：SloWindow · SLO 窗口
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0325
{
/// <summary>SloWindow 域的 SloWindowBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class SloWindowBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        SloWindowBloomFilterLite() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowCountMinSketch：计数最小频率草图。</summary>
class SloWindowCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        SloWindowCountMinSketch() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class SloWindowCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        SloWindowCuckooFilter() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowConsistentHashRing：一致性哈希环分片。</summary>
class SloWindowConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        SloWindowConsistentHashRing() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowFenwickTree：树状数组动态前缀和。</summary>
class SloWindowFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        SloWindowFenwickTree() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowSegmentTree：线段树区间求和。</summary>
class SloWindowSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        SloWindowSegmentTree() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowSparseTable：稀疏表静态区间最小值。</summary>
class SloWindowSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        SloWindowSparseTable() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowTriePrefix：小写字母前缀树。</summary>
class SloWindowTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        SloWindowTriePrefix() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class SloWindowRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        SloWindowRadixSortLite() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowBoundedHeap：有界最小堆。</summary>
class SloWindowBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        SloWindowBoundedHeap() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowIntervalMerger：区间合并与覆盖长度。</summary>
class SloWindowIntervalMerger final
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
        SloWindowIntervalMerger() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowBitMatrix：定宽位矩阵。</summary>
class SloWindowBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        SloWindowBitMatrix() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowRingBuffer：定容覆盖写环形缓冲。</summary>
class SloWindowRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        SloWindowRingBuffer() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowWatermarkTracker：单调高水位与乱序统计。</summary>
class SloWindowWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        SloWindowWatermarkTracker() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class SloWindowHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        SloWindowHeavyHitters() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowHyperLogLogLite：分桶前导零基数估计。</summary>
class SloWindowHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        SloWindowHyperLogLogLite() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowLruCacheLite：定容 LRU 缓存。</summary>
class SloWindowLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        SloWindowLruCacheLite() noexcept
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

/// <summary>SloWindow 域的 SloWindowBatchedCommit：序号化批次提交器。</summary>
class SloWindowBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        SloWindowBatchedCommit() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowSkipListLite：四层索引跳表。</summary>
class SloWindowSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        SloWindowSkipListLite() noexcept = default;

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

/// <summary>SloWindow 域的 SloWindowTimeWheel：环形时间轮定时任务。</summary>
class SloWindowTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        SloWindowTimeWheel() noexcept = default;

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

}  // namespace ASL::Extension::B0325

// ---------------------------------------------------------------------------
// 批次 326：AdmissionGate · 准入控制
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0326
{
/// <summary>AdmissionGate 域的 AdmissionGateBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class AdmissionGateBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        AdmissionGateBloomFilterLite() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateCountMinSketch：计数最小频率草图。</summary>
class AdmissionGateCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        AdmissionGateCountMinSketch() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class AdmissionGateCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        AdmissionGateCuckooFilter() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateConsistentHashRing：一致性哈希环分片。</summary>
class AdmissionGateConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        AdmissionGateConsistentHashRing() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateFenwickTree：树状数组动态前缀和。</summary>
class AdmissionGateFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        AdmissionGateFenwickTree() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateSegmentTree：线段树区间求和。</summary>
class AdmissionGateSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        AdmissionGateSegmentTree() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateSparseTable：稀疏表静态区间最小值。</summary>
class AdmissionGateSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        AdmissionGateSparseTable() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateTriePrefix：小写字母前缀树。</summary>
class AdmissionGateTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        AdmissionGateTriePrefix() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class AdmissionGateRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        AdmissionGateRadixSortLite() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateBoundedHeap：有界最小堆。</summary>
class AdmissionGateBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        AdmissionGateBoundedHeap() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateIntervalMerger：区间合并与覆盖长度。</summary>
class AdmissionGateIntervalMerger final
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
        AdmissionGateIntervalMerger() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateBitMatrix：定宽位矩阵。</summary>
class AdmissionGateBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        AdmissionGateBitMatrix() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateRingBuffer：定容覆盖写环形缓冲。</summary>
class AdmissionGateRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        AdmissionGateRingBuffer() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateWatermarkTracker：单调高水位与乱序统计。</summary>
class AdmissionGateWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        AdmissionGateWatermarkTracker() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class AdmissionGateHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        AdmissionGateHeavyHitters() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateHyperLogLogLite：分桶前导零基数估计。</summary>
class AdmissionGateHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        AdmissionGateHyperLogLogLite() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateLruCacheLite：定容 LRU 缓存。</summary>
class AdmissionGateLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        AdmissionGateLruCacheLite() noexcept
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

/// <summary>AdmissionGate 域的 AdmissionGateBatchedCommit：序号化批次提交器。</summary>
class AdmissionGateBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        AdmissionGateBatchedCommit() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateSkipListLite：四层索引跳表。</summary>
class AdmissionGateSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        AdmissionGateSkipListLite() noexcept = default;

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

/// <summary>AdmissionGate 域的 AdmissionGateTimeWheel：环形时间轮定时任务。</summary>
class AdmissionGateTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        AdmissionGateTimeWheel() noexcept = default;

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

}  // namespace ASL::Extension::B0326

// ---------------------------------------------------------------------------
// 批次 327：ShardPicker · 分片选择
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0327
{
/// <summary>ShardPicker 域的 ShardPickerBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class ShardPickerBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        ShardPickerBloomFilterLite() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerCountMinSketch：计数最小频率草图。</summary>
class ShardPickerCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        ShardPickerCountMinSketch() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class ShardPickerCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        ShardPickerCuckooFilter() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerConsistentHashRing：一致性哈希环分片。</summary>
class ShardPickerConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        ShardPickerConsistentHashRing() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerFenwickTree：树状数组动态前缀和。</summary>
class ShardPickerFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        ShardPickerFenwickTree() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerSegmentTree：线段树区间求和。</summary>
class ShardPickerSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        ShardPickerSegmentTree() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerSparseTable：稀疏表静态区间最小值。</summary>
class ShardPickerSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        ShardPickerSparseTable() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerTriePrefix：小写字母前缀树。</summary>
class ShardPickerTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        ShardPickerTriePrefix() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class ShardPickerRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        ShardPickerRadixSortLite() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerBoundedHeap：有界最小堆。</summary>
class ShardPickerBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        ShardPickerBoundedHeap() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerIntervalMerger：区间合并与覆盖长度。</summary>
class ShardPickerIntervalMerger final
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
        ShardPickerIntervalMerger() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerBitMatrix：定宽位矩阵。</summary>
class ShardPickerBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        ShardPickerBitMatrix() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerRingBuffer：定容覆盖写环形缓冲。</summary>
class ShardPickerRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        ShardPickerRingBuffer() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerWatermarkTracker：单调高水位与乱序统计。</summary>
class ShardPickerWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        ShardPickerWatermarkTracker() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class ShardPickerHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        ShardPickerHeavyHitters() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerHyperLogLogLite：分桶前导零基数估计。</summary>
class ShardPickerHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        ShardPickerHyperLogLogLite() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerLruCacheLite：定容 LRU 缓存。</summary>
class ShardPickerLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        ShardPickerLruCacheLite() noexcept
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

/// <summary>ShardPicker 域的 ShardPickerBatchedCommit：序号化批次提交器。</summary>
class ShardPickerBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        ShardPickerBatchedCommit() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerSkipListLite：四层索引跳表。</summary>
class ShardPickerSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        ShardPickerSkipListLite() noexcept = default;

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

/// <summary>ShardPicker 域的 ShardPickerTimeWheel：环形时间轮定时任务。</summary>
class ShardPickerTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        ShardPickerTimeWheel() noexcept = default;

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

}  // namespace ASL::Extension::B0327

// ---------------------------------------------------------------------------
// 批次 328：ReplayTape · 回放缓冲
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0328
{
/// <summary>ReplayTape 域的 ReplayTapeBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class ReplayTapeBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        ReplayTapeBloomFilterLite() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeCountMinSketch：计数最小频率草图。</summary>
class ReplayTapeCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        ReplayTapeCountMinSketch() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class ReplayTapeCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        ReplayTapeCuckooFilter() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeConsistentHashRing：一致性哈希环分片。</summary>
class ReplayTapeConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        ReplayTapeConsistentHashRing() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeFenwickTree：树状数组动态前缀和。</summary>
class ReplayTapeFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        ReplayTapeFenwickTree() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeSegmentTree：线段树区间求和。</summary>
class ReplayTapeSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        ReplayTapeSegmentTree() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeSparseTable：稀疏表静态区间最小值。</summary>
class ReplayTapeSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        ReplayTapeSparseTable() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeTriePrefix：小写字母前缀树。</summary>
class ReplayTapeTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        ReplayTapeTriePrefix() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class ReplayTapeRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        ReplayTapeRadixSortLite() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeBoundedHeap：有界最小堆。</summary>
class ReplayTapeBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        ReplayTapeBoundedHeap() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeIntervalMerger：区间合并与覆盖长度。</summary>
class ReplayTapeIntervalMerger final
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
        ReplayTapeIntervalMerger() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeBitMatrix：定宽位矩阵。</summary>
class ReplayTapeBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        ReplayTapeBitMatrix() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeRingBuffer：定容覆盖写环形缓冲。</summary>
class ReplayTapeRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        ReplayTapeRingBuffer() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeWatermarkTracker：单调高水位与乱序统计。</summary>
class ReplayTapeWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        ReplayTapeWatermarkTracker() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class ReplayTapeHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        ReplayTapeHeavyHitters() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeHyperLogLogLite：分桶前导零基数估计。</summary>
class ReplayTapeHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        ReplayTapeHyperLogLogLite() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeLruCacheLite：定容 LRU 缓存。</summary>
class ReplayTapeLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        ReplayTapeLruCacheLite() noexcept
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

/// <summary>ReplayTape 域的 ReplayTapeBatchedCommit：序号化批次提交器。</summary>
class ReplayTapeBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        ReplayTapeBatchedCommit() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeSkipListLite：四层索引跳表。</summary>
class ReplayTapeSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        ReplayTapeSkipListLite() noexcept = default;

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

/// <summary>ReplayTape 域的 ReplayTapeTimeWheel：环形时间轮定时任务。</summary>
class ReplayTapeTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        ReplayTapeTimeWheel() noexcept = default;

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

}  // namespace ASL::Extension::B0328

// ---------------------------------------------------------------------------
// 批次 329：SeriesFeed · 时序流
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0329
{
/// <summary>SeriesFeed 域的 SeriesFeedBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class SeriesFeedBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        SeriesFeedBloomFilterLite() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedCountMinSketch：计数最小频率草图。</summary>
class SeriesFeedCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        SeriesFeedCountMinSketch() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class SeriesFeedCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        SeriesFeedCuckooFilter() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedConsistentHashRing：一致性哈希环分片。</summary>
class SeriesFeedConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        SeriesFeedConsistentHashRing() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedFenwickTree：树状数组动态前缀和。</summary>
class SeriesFeedFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        SeriesFeedFenwickTree() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedSegmentTree：线段树区间求和。</summary>
class SeriesFeedSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        SeriesFeedSegmentTree() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedSparseTable：稀疏表静态区间最小值。</summary>
class SeriesFeedSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        SeriesFeedSparseTable() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedTriePrefix：小写字母前缀树。</summary>
class SeriesFeedTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        SeriesFeedTriePrefix() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class SeriesFeedRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        SeriesFeedRadixSortLite() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedBoundedHeap：有界最小堆。</summary>
class SeriesFeedBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        SeriesFeedBoundedHeap() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedIntervalMerger：区间合并与覆盖长度。</summary>
class SeriesFeedIntervalMerger final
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
        SeriesFeedIntervalMerger() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedBitMatrix：定宽位矩阵。</summary>
class SeriesFeedBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        SeriesFeedBitMatrix() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedRingBuffer：定容覆盖写环形缓冲。</summary>
class SeriesFeedRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        SeriesFeedRingBuffer() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedWatermarkTracker：单调高水位与乱序统计。</summary>
class SeriesFeedWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        SeriesFeedWatermarkTracker() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class SeriesFeedHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        SeriesFeedHeavyHitters() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedHyperLogLogLite：分桶前导零基数估计。</summary>
class SeriesFeedHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        SeriesFeedHyperLogLogLite() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedLruCacheLite：定容 LRU 缓存。</summary>
class SeriesFeedLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        SeriesFeedLruCacheLite() noexcept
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

/// <summary>SeriesFeed 域的 SeriesFeedBatchedCommit：序号化批次提交器。</summary>
class SeriesFeedBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        SeriesFeedBatchedCommit() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedSkipListLite：四层索引跳表。</summary>
class SeriesFeedSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        SeriesFeedSkipListLite() noexcept = default;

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

/// <summary>SeriesFeed 域的 SeriesFeedTimeWheel：环形时间轮定时任务。</summary>
class SeriesFeedTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        SeriesFeedTimeWheel() noexcept = default;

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

}  // namespace ASL::Extension::B0329

// ---------------------------------------------------------------------------
// 批次 330：GlyphBits · 字模位阵
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0330
{
/// <summary>GlyphBits 域的 GlyphBitsBloomFilterLite：定宽双哈希布隆过滤器。</summary>
class GlyphBitsBloomFilterLite final
{
public:
        /// <summary>构造空布隆过滤器。</summary>
        GlyphBitsBloomFilterLite() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsCountMinSketch：计数最小频率草图。</summary>
class GlyphBitsCountMinSketch final
{
public:
        /// <summary>构造频率草图。</summary>
        GlyphBitsCountMinSketch() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsCuckooFilter：可删除指纹布谷鸟过滤器。</summary>
class GlyphBitsCuckooFilter final
{
public:
        /// <summary>构造空指纹表。</summary>
        GlyphBitsCuckooFilter() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsConsistentHashRing：一致性哈希环分片。</summary>
class GlyphBitsConsistentHashRing final
{
public:
        /// <summary>构造空哈希环。</summary>
        GlyphBitsConsistentHashRing() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsFenwickTree：树状数组动态前缀和。</summary>
class GlyphBitsFenwickTree final
{
public:
        /// <summary>构造空树状数组。</summary>
        GlyphBitsFenwickTree() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsSegmentTree：线段树区间求和。</summary>
class GlyphBitsSegmentTree final
{
public:
        /// <summary>构造空线段树。</summary>
        GlyphBitsSegmentTree() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsSparseTable：稀疏表静态区间最小值。</summary>
class GlyphBitsSparseTable final
{
public:
        /// <summary>构造空稀疏表。</summary>
        GlyphBitsSparseTable() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsTriePrefix：小写字母前缀树。</summary>
class GlyphBitsTriePrefix final
{
public:
        /// <summary>构造空前缀树。</summary>
        GlyphBitsTriePrefix() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsRadixSortLite：四轮 8 位 LSD 稳定基数排序。</summary>
class GlyphBitsRadixSortLite final
{
public:
        /// <summary>构造排序器。</summary>
        GlyphBitsRadixSortLite() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsBoundedHeap：有界最小堆。</summary>
class GlyphBitsBoundedHeap final
{
public:
        /// <summary>构造有界堆。</summary>
        GlyphBitsBoundedHeap() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsIntervalMerger：区间合并与覆盖长度。</summary>
class GlyphBitsIntervalMerger final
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
        GlyphBitsIntervalMerger() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsBitMatrix：定宽位矩阵。</summary>
class GlyphBitsBitMatrix final
{
public:
        /// <summary>构造空位矩阵。</summary>
        GlyphBitsBitMatrix() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsRingBuffer：定容覆盖写环形缓冲。</summary>
class GlyphBitsRingBuffer final
{
public:
        /// <summary>构造环形缓冲。</summary>
        GlyphBitsRingBuffer() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsWatermarkTracker：单调高水位与乱序统计。</summary>
class GlyphBitsWatermarkTracker final
{
public:
        /// <summary>构造水位跟踪器。</summary>
        GlyphBitsWatermarkTracker() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsHeavyHitters：Misra-Gries 频繁项摘要。</summary>
class GlyphBitsHeavyHitters final
{
public:
        /// <summary>构造频繁项摘要。</summary>
        GlyphBitsHeavyHitters() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsHyperLogLogLite：分桶前导零基数估计。</summary>
class GlyphBitsHyperLogLogLite final
{
public:
        /// <summary>构造基数估计器。</summary>
        GlyphBitsHyperLogLogLite() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsLruCacheLite：定容 LRU 缓存。</summary>
class GlyphBitsLruCacheLite final
{
public:
        /// <summary>构造空 LRU 缓存。</summary>
        GlyphBitsLruCacheLite() noexcept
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

/// <summary>GlyphBits 域的 GlyphBitsBatchedCommit：序号化批次提交器。</summary>
class GlyphBitsBatchedCommit final
{
public:
        /// <summary>构造批次提交器。</summary>
        GlyphBitsBatchedCommit() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsSkipListLite：四层索引跳表。</summary>
class GlyphBitsSkipListLite final
{
public:
        /// <summary>构造空跳表。</summary>
        GlyphBitsSkipListLite() noexcept = default;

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

/// <summary>GlyphBits 域的 GlyphBitsTimeWheel：环形时间轮定时任务。</summary>
class GlyphBitsTimeWheel final
{
public:
        /// <summary>构造时间轮。</summary>
        GlyphBitsTimeWheel() noexcept = default;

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

}  // namespace ASL::Extension::B0330

