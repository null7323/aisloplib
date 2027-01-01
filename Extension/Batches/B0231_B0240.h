#pragma once
// Extension/Batches/B0231_B0240.h
// 第二轮批次 231..240，每批 20 个扩展类型，合计 200 个类型。
// 由 Bridge/Tools/gen_extension100.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 231：Scan · 扫描线游程
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0231
{
/// <summary>扫描线游程 域的 ScanBatchAggregator：按条数预算聚批。</summary>
class ScanBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit ScanBatchAggregator(SizeType batchSize = 40u) noexcept
        : batchSize_(batchSize < 40u ? batchSize : 40u) {}

    /// <summary>取得单批上限。</summary>
    /// <returns>批大小。</returns>
    [[nodiscard]] SizeType BatchSize() const noexcept { return batchSize_; }

    /// <summary>取得待发送条数。</summary>
    /// <returns>缓冲中的条数。</returns>
    [[nodiscard]] SizeType Pending() const noexcept { return pending_.size(); }

    /// <summary>取得累计完成的批数。</summary>
    /// <returns>已取出的批数。</returns>
    [[nodiscard]] SizeType Batches() const noexcept { return batches_; }

    /// <summary>加入一条负载；超出批预算返回 false。</summary>
    /// <param name="payload">负载数值。</param>
    /// <returns>加入成功返回 true。</returns>
    bool Add(Int64 payload)
    {
        if (pending_.size() >= batchSize_) { return false; }
        pending_.push_back(payload);
        ++accepted_;
        return true;
    }

    /// <summary>缓冲满时取出整批，否则返回空批。</summary>
    /// <returns>整批负载数组；未满时为空。</returns>
    [[nodiscard]] std::vector<Int64> TakeIfFull()
    {
        if (pending_.size() < batchSize_) { return {}; }
        return Take();
    }

    /// <summary>取出当前缓冲作为一批（可为部分批）。</summary>
    /// <returns>批内负载数组。</returns>
    [[nodiscard]] std::vector<Int64> Take()
    {
        std::vector<Int64> batch;
        batch.swap(pending_);
        if (!batch.empty()) { ++batches_; }
        return batch;
    }

    /// <summary>取得累计接受条数。</summary>
    /// <returns>总条数。</returns>
    [[nodiscard]] SizeType Accepted() const noexcept { return accepted_; }

    /// <summary>清空缓冲并重置统计。</summary>
    void Reset() noexcept
    {
        pending_.clear();
        batches_ = 0;
        accepted_ = 0;
    }

private:
    /// <summary>单批上限。</summary>
    SizeType batchSize_;
    /// <summary>待发送缓冲。</summary>
    std::vector<Int64> pending_;
    /// <summary>完成批数。</summary>
    SizeType batches_ = 0;
    /// <summary>累计接受条数。</summary>
    SizeType accepted_ = 0;
};
/// <summary>扫描线游程 域的 ScanDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class ScanDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit ScanDedupWindow(SizeType capacity = 40u) noexcept
        : capacity_(capacity < 40u ? capacity : 40u) {}

    /// <summary>取得窗口容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得窗口内键数。</summary>
    /// <returns>键数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得判定为重复的次数。</summary>
    /// <returns>重复计数。</returns>
    [[nodiscard]] SizeType Duplicates() const noexcept { return duplicates_; }

    /// <summary>取得窗口接受的唯一键次数。</summary>
    /// <returns>唯一计数。</returns>
    [[nodiscard]] SizeType Uniques() const noexcept { return uniques_; }

    /// <summary>判断键在窗口内是否首次出现并记录。</summary>
    /// <param name="key">键值。</param>
    /// <returns>首次出现返回 true；重复返回 false。</returns>
    /// <remarks>用 64 位指纹表做 O(1) 成员判定，环形缓冲维护淘汰顺序。</remarks>
    bool Seen(Int64 key)
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < tableSize_; ++probe)
        {
            const SizeType slot =
                static_cast<SizeType>((fingerprint + static_cast<UInt64>(probe)) &
                                      (tableSize_ - 1u));
            if (!occupied_[slot])
            {
                Insert(key, fingerprint, slot);
                ++uniques_;
                return true;
            }
            if (fingerprints_[slot] == fingerprint &&
                ring_[ringIndex_[slot]] == key)
            {
                ++duplicates_;
                return false;
            }
        }
        return false;
    }

    /// <summary>清空窗口与统计。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < tableSize_; ++i) { occupied_[i] = 0; }
        head_ = 0;
        count_ = 0;
        duplicates_ = 0;
        uniques_ = 0;
    }

private:
    /// <summary>计算键的 64 位 FNV-1a 指纹。</summary>
    /// <param name="key">键值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>把新键写入环形缓冲并在指纹表中登记。</summary>
    /// <param name="key">键值。</param>
    /// <param name="fingerprint">键指纹。</param>
    /// <param name="slot">指纹表空闲槽位。</param>
    void Insert(Int64 key, UInt64 fingerprint, SizeType slot)
    {
        SizeType ringSlot = 0;
        if (count_ < capacity_)
        {
            ringSlot = (head_ + count_) % capacity_;
            ++count_;
        }
        else
        {
            // 淘汰最旧键：先释放它的指纹槽，再复用环形槽位。
            ringSlot = head_;
            const SizeType oldSlot = slotOfRing_[ringSlot];
            occupied_[oldSlot] = 0;
            head_ = (head_ + 1u) % capacity_;
        }
        ring_[ringSlot] = key;
        occupied_[slot] = 1;
        fingerprints_[slot] = fingerprint;
        ringIndex_[slot] = ringSlot;
        slotOfRing_[ringSlot] = slot;
    }

    /// <summary>窗口容量。</summary>
    SizeType capacity_;
    /// <summary>环形键缓冲。</summary>
    std::vector<Int64> ring_ =
        std::vector<Int64>(static_cast<SizeType>(40u < 4096u ? 40u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(40u < 4096u ? 40u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>扫描线游程 域的 ScanPercentileTracker：定宽直方图近似分位数。</summary>
class ScanPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 40)。</summary>
    ScanPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 40; }

    /// <summary>取得已统计样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return total_; }

    /// <summary>取得溢出样本数（值超出值域）。</summary>
    /// <returns>溢出计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return overflow_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">非负样本值。</param>
    void Add(Int64 value)
    {
        // 负值经补码转换后必然大于等于值域上界，与溢出共用一条无符号比较。
        const UInt64 normalized = static_cast<UInt64>(value);
        if (normalized >= static_cast<UInt64>(40))
        {
            ++overflow_;
            ++total_;
            return;
        }
        ++buckets_[static_cast<SizeType>(value)];
        ++total_;
    }

    /// <summary>取近似分位数：返回累积计数达到 p 的最小桶下标。</summary>
    /// <param name="percent">0..100 的百分位。</param>
    /// <returns>桶下标；无样本返回 -1。</returns>
    [[nodiscard]] Int64 Percentile(SizeType percent) const
    {
        if (total_ == 0 || percent > 100u) { return -1; }
        const SizeType target = (total_ * percent + 99u) / 100u;
        SizeType cumulative = 0;
        for (SizeType i = 0; i < static_cast<SizeType>(40); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(40) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(40) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(40); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[40] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>扫描线游程 域的 ScanLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class ScanLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（40 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    ScanLeakyBucket(SizeType capacity = 40u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 40u ? capacity : 40u)),
          leak_(leakPerTick > 0 ? leakPerTick : 1) {}

    /// <summary>取得当前水位。</summary>
    /// <returns>水位值。</returns>
    [[nodiscard]] Int64 Level() const noexcept { return level_; }

    /// <summary>取得桶容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] Int64 Capacity() const noexcept { return capacity_; }

    /// <summary>尝试取水；水位不足时拒绝。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>成功扣减返回 true。</returns>
    bool TryConsume(Int64 amount)
    {
        if (amount < 0 || level_ < amount) { return false; }
        level_ -= amount;
        ++consumed_;
        return true;
    }

    /// <summary>推进入水并滴漏。</summary>
    /// <param name="inflow">本次入水量。</param>
    /// <param name="ticks">经过的滴漏步数。</param>
    void Tick(Int64 inflow, Int64 ticks = 1)
    {
        Int64 leaked = leak_ * (ticks > 0 ? ticks : 1);
        level_ += inflow;
        if (level_ > capacity_) { level_ = capacity_; ++dropped_; }
        level_ -= leaked;
        if (level_ < 0) { level_ = 0; }
    }

    /// <summary>取得溢出丢弃量。</summary>
    /// <returns>丢弃计数。</returns>
    [[nodiscard]] Int64 Dropped() const noexcept { return dropped_; }

    /// <summary>取得累计取水量。</summary>
    /// <returns>取水计数。</returns>
    [[nodiscard]] Int64 Consumed() const noexcept { return consumed_; }

    /// <summary>清空水位与统计。</summary>
    void Reset() noexcept
    {
        level_ = 0;
        dropped_ = 0;
        consumed_ = 0;
    }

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
};
/// <summary>扫描线游程 域的 ScanWeightedRoundRobin：加权轮询选择器。</summary>
class ScanWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    ScanWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 40u) { return false; }
        candidates_.push_back(Candidate{ weight, weight });
        total_ += weight;
        return true;
    }

    /// <summary>取得候选数量。</summary>
    /// <returns>候选个数。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return candidates_.size(); }

    /// <summary>取得总权重。</summary>
    /// <returns>权重和。</returns>
    [[nodiscard]] SizeType TotalWeight() const noexcept { return total_; }

    /// <summary>按加权轮询选取候选下标（平滑权重递减算法）。</summary>
    /// <returns>候选下标；无候选返回 -1。</returns>
    [[nodiscard]] Int32 Pick()
    {
        if (candidates_.empty()) { return -1; }
        SizeType best = 0;
        for (SizeType i = 0; i < candidates_.size(); ++i)
        {
            candidates_[i].Current += candidates_[i].Weight;
            if (candidates_[i].Current > candidates_[best].Current) { best = i; }
        }
        candidates_[best].Current -= total_;
        ++picks_;
        return static_cast<Int32>(best);
    }

    /// <summary>取得累计选取次数。</summary>
    /// <returns>选取计数。</returns>
    [[nodiscard]] SizeType Picks() const noexcept { return picks_; }

    /// <summary>清空候选。</summary>
    void Clear() noexcept
    {
        candidates_.clear();
        total_ = 0;
        picks_ = 0;
    }

private:
    /// <summary>候选条目。</summary>
    struct Candidate final
    {
        /// <summary>静态权重。</summary>
        SizeType Weight;
        /// <summary>平滑当前权重。</summary>
        SizeType Current;
    };
    /// <summary>候选列表。</summary>
    std::vector<Candidate> candidates_;
    /// <summary>总权重。</summary>
    SizeType total_ = 0;
    /// <summary>选取计数。</summary>
    SizeType picks_ = 0;
};
/// <summary>扫描线游程 域的 ScanRingJournal：带序号的环形追加日志。</summary>
class ScanRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit ScanRingJournal(SizeType capacity = 40u) noexcept
        : capacity_(capacity < 40u ? capacity : 40u) {}

    /// <summary>取得槽数。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得最新序号（从 1 开始，0 表示空日志）。</summary>
    /// <returns>最新序号。</returns>
    [[nodiscard]] UInt64 LatestSeq() const noexcept { return latest_; }

    /// <summary>取得被覆盖的条目数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Overwritten() const noexcept { return overwritten_; }

    /// <summary>追加一条记录并返回其序号。</summary>
    /// <param name="payload">记录负载。</param>
    /// <returns>新序号。</returns>
    UInt64 Append(Int64 payload)
    {
        ++latest_;
        const SizeType slot = static_cast<SizeType>((latest_ - 1u) % capacity_);
        if (filled_ == capacity_) { ++overwritten_; }
        else { ++filled_; }
        slots_[slot] = payload;
        return latest_;
    }

    /// <summary>按序号读取记录。</summary>
    /// <param name="seq">条目序号。</param>
    /// <param name="output">输出负载。</param>
    /// <returns>序号仍在窗口内返回 true。</returns>
    [[nodiscard]] bool At(UInt64 seq, Int64& output) const
    {
        if (seq == 0 || seq > latest_ || latest_ - seq >= capacity_)
        {
            return false;
        }
        const SizeType slot = static_cast<SizeType>((seq - 1u) % capacity_);
        output = slots_[slot];
        return true;
    }

    /// <summary>清空日志。</summary>
    void Clear() noexcept
    {
        latest_ = 0;
        filled_ = 0;
        overwritten_ = 0;
    }

private:
    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>环形槽数据。</summary>
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(40u < 4096u ? 40u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>扫描线游程 域的 ScanDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class ScanDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    ScanDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 40）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 40u) { return false; }
        Int64 previous = 0;
        for (Int64 value : values)
        {
            const Int64 delta = value - previous;
            previous = value;
            const UInt64 zigzag = static_cast<UInt64>((delta << 1) ^ (delta >> 63));
            UInt64 rest = zigzag;
            while (rest >= 0x80u)
            {
                output.push_back(static_cast<UInt8>((rest & 0x7Fu) | 0x80u));
                rest >>= 7;
            }
            output.push_back(static_cast<UInt8>(rest));
        }
        return true;
    }

    /// <summary>从字节流解码回整数序列。</summary>
    /// <param name="bytes">编码字节流。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] bool Decode(const std::vector<UInt8>& bytes,
                              std::vector<Int64>& output) const
    {
        output.clear();
        Int64 previous = 0;
        SizeType i = 0;
        while (i < bytes.size())
        {
            UInt64 zigzag = 0;
            int shift = 0;
            while (i < bytes.size())
            {
                const UInt8 byte = bytes[i++];
                zigzag |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { break; }
                shift += 7;
                if (shift > 63) { return false; }
            }
            const Int64 delta = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1u) + 1u));
            previous += delta;
            output.push_back(previous);
        }
        return true;
    }

    /// <summary>记录一次编码的字节长度（供统计用）。</summary>
    /// <param name="bytes">编码结果长度。</param>
    void NoteEncoded(SizeType bytes) noexcept { lastBytes_ = bytes; }

    /// <summary>取得编码上限。</summary>
    /// <returns>序列长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 40u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>扫描线游程 域的 ScanBitPacker：定宽位打包与解包。</summary>
class ScanBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    ScanBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 40u; }

    /// <summary>计算容纳 maxValue 所需位宽。</summary>
    /// <param name="maxValue">最大非负值。</param>
    /// <returns>位宽（0 值至少 1 位）。</returns>
    [[nodiscard]] static SizeType BitsFor(UInt32 maxValue) noexcept
    {
        SizeType bits = 1;
        while (maxValue > 1u) { maxValue >>= 1; ++bits; }
        return bits;
    }

    /// <summary>按固定位宽把无符号序列打包为字节流。</summary>
    /// <param name="values">输入值序列。</param>
    /// <param name="bits">位宽（1..32）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>打包成功返回 true。</returns>
    [[nodiscard]] static bool Pack(const std::vector<UInt32>& values, SizeType bits,
                                   std::vector<UInt8>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || values.size() > 40u) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        for (UInt32 value : values)
        {
            accumulator |= static_cast<UInt64>(value) << used;
            used += bits;
            while (used >= 8u)
            {
                output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                accumulator >>= 8;
                used -= 8u;
            }
        }
        if (used > 0u) { output.push_back(static_cast<UInt8>(accumulator & 0xFFu)); }
        return true;
    }

    /// <summary>按固定位宽从字节流解包出序列。</summary>
    /// <param name="bytes">打包字节流。</param>
    /// <param name="count">期望元素个数。</param>
    /// <param name="bits">位宽。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解包成功返回 true。</returns>
    [[nodiscard]] static bool Unpack(const std::vector<UInt8>& bytes, SizeType count,
                                     SizeType bits, std::vector<UInt32>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || count > 40u) { return false; }
        const SizeType need = (count * bits + 7u) / 8u;
        if (bytes.size() < need) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        SizeType index = 0;
        for (UInt8 byte : bytes)
        {
            accumulator |= static_cast<UInt64>(byte) << used;
            used += 8u;
            while (used >= bits && index < count)
            {
                const UInt64 mask = bits >= 64u ? ~0ULL : ((1ULL << bits) - 1u);
                output.push_back(static_cast<UInt32>(accumulator & mask));
                accumulator >>= bits;
                used -= bits;
                ++index;
            }
        }
        return index == count;
    }
};
/// <summary>扫描线游程 域的 ScanRunLengthCodec：字节游程编码与解码。</summary>
class ScanRunLengthCodec final
{
public:
    /// <summary>游程条目。</summary>
    struct Run final
    {
        /// <summary>字节值。</summary>
        UInt8 Value = 0;
        /// <summary>重复次数（1..255）。</summary>
        SizeType Count = 0;
    };

    /// <summary>构造编解码器。</summary>
    ScanRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 40u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 40u) { return false; }
        SizeType i = 0;
        while (i < data.size())
        {
            const UInt8 value = data[i];
            SizeType count = 1;
            while (i + count < data.size() && data[i + count] == value && count < 255u)
            {
                ++count;
            }
            runs.push_back(Run{ value, count });
            i += count;
        }
        return true;
    }

    /// <summary>从游程列表还原字节序列。</summary>
    /// <param name="runs">游程列表。</param>
    /// <param name="output">输出字节。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] static bool Decode(const std::vector<Run>& runs,
                                     std::vector<UInt8>& output)
    {
        output.clear();
        for (const Run& run : runs)
        {
            if (run.Count == 0 || run.Count > 255u) { return false; }
            output.insert(output.end(), run.Count, run.Value);
        }
        return output.size() <= 40u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>扫描线游程 域的 ScanTopKSelector：有界 Top-K 大顶堆。</summary>
class ScanTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 40）。</param>
    explicit ScanTopKSelector(SizeType k = 8) noexcept
        : k_(k < 40u ? k : 40u) {}

    /// <summary>取得 K 值。</summary>
    /// <returns>保留条数。</returns>
    [[nodiscard]] SizeType K() const noexcept { return k_; }

    /// <summary>取得已加入样本数。</summary>
    /// <returns>样本总数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Push(Int64 value)
    {
        ++total_;
        if (heap_.size() < k_)
        {
            heap_.push_back(value);
            SiftUp(heap_.size() - 1u);
            return;
        }
        if (heap_.empty() || value <= heap_[0]) { return; }
        heap_[0] = value;
        SiftDown(0);
    }

    /// <summary>取得当前 Top-K（未排序，堆序）。</summary>
    /// <returns>样本数组。</returns>
    [[nodiscard]] const std::vector<Int64>& Items() const noexcept { return heap_; }

    /// <summary>取得当前最小门槛值（堆顶）。</summary>
    /// <returns>门槛值；无样本返回 0。</returns>
    [[nodiscard]] Int64 Threshold() const noexcept
    {
        return heap_.empty() ? 0 : heap_[0];
    }

    /// <summary>清空样本。</summary>
    void Reset() noexcept
    {
        heap_.clear();
        total_ = 0;
    }

private:
    /// <summary>上浮调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftUp(SizeType index)
    {
        while (index > 0u)
        {
            const SizeType parent = (index - 1u) / 2u;
            if (heap_[parent] <= heap_[index]) { break; }
            std::swap(heap_[parent], heap_[index]);
            index = parent;
        }
    }

    /// <summary>下沉调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftDown(SizeType index)
    {
        for (;;)
        {
            const SizeType left = index * 2u + 1u;
            const SizeType right = left + 1u;
            SizeType smallest = index;
            if (left < heap_.size() && heap_[left] < heap_[smallest]) { smallest = left; }
            if (right < heap_.size() && heap_[right] < heap_[smallest]) { smallest = right; }
            if (smallest == index) { break; }
            std::swap(heap_[smallest], heap_[index]);
            index = smallest;
        }
    }

    /// <summary>保留条数。</summary>
    SizeType k_;
    /// <summary>小顶堆（堆顶为当前第 K 大）。</summary>
    std::vector<Int64> heap_;
    /// <summary>样本总数。</summary>
    SizeType total_ = 0;
};
/// <summary>扫描线游程 域的 ScanMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class ScanMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    ScanMovingVariance() noexcept = default;

    /// <summary>取得样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得当前均值。</summary>
    /// <returns>均值；无样本为 0。</returns>
    [[nodiscard]] Float64 Mean() const noexcept
    {
        return count_ == 0u ? 0.0 : sum_ / static_cast<Float64>(count_);
    }

    /// <summary>取得样本方差（无偏，n-1）。</summary>
    /// <returns>方差；样本数不足 2 时为 0。</returns>
    [[nodiscard]] Float64 Variance() const noexcept
    {
        if (count_ < 2u) { return 0.0; }
        const Float64 count = static_cast<Float64>(count_);
        const Float64 mean = sum_ / count;
        const Float64 total = sumSq_ - count * mean * mean;
        const Float64 value = total / (count - 1.0);
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>取得总体方差（n）。</summary>
    /// <returns>方差。</returns>
    [[nodiscard]] Float64 PopulationVariance() const noexcept
    {
        if (count_ == 0u) { return 0.0; }
        const Float64 mean = sum_ / static_cast<Float64>(count_);
        const Float64 value = sumSq_ / static_cast<Float64>(count_) - mean * mean;
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>加入一个样本（单遍累加，无逐样本依赖链）。</summary>
    /// <param name="value">样本值。</param>
    void Push(Float64 value)
    {
        sum_ += value;
        sumSq_ += value * value;
        ++count_;
    }

    /// <summary>合并另一个统计器。</summary>
    /// <param name="other">另一统计器。</param>
    void Merge(const ScanMovingVariance& other)
    {
        sum_ += other.sum_;
        sumSq_ += other.sumSq_;
        count_ += other.count_;
    }

    /// <summary>清空统计。</summary>
    void Reset() noexcept
    {
        sum_ = 0.0;
        sumSq_ = 0.0;
        count_ = 0;
    }

private:
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
    /// <summary>样本和。</summary>
    Float64 sum_ = 0.0;
    /// <summary>样本平方和。</summary>
    Float64 sumSq_ = 0.0;
};
/// <summary>扫描线游程 域的 ScanExponentialSmoother：指数加权滑动平均。</summary>
class ScanExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit ScanExponentialSmoother(Float64 alpha = 0.5) noexcept
        : alpha_(alpha > 0.0 && alpha <= 1.0 ? alpha : 0.5) {}

    /// <summary>取得平滑系数。</summary>
    /// <returns>系数值。</returns>
    [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

    /// <summary>取得当前平滑值。</summary>
    /// <returns>平滑值；未初始化为 0。</returns>
    [[nodiscard]] Float64 Value() const noexcept { return value_; }

    /// <summary>判断是否已有样本。</summary>
    /// <returns>已喂入样本返回 true。</returns>
    [[nodiscard]] bool HasValue() const noexcept { return primed_; }

    /// <summary>取得累计喂入样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>喂入一个新样本。</summary>
    /// <param name="sample">样本值。</param>
    void Push(Float64 sample)
    {
        if (!primed_)
        {
            value_ = sample;
            primed_ = true;
        }
        else
        {
            value_ = alpha_ * sample + (1.0 - alpha_) * value_;
        }
        ++count_;
    }

    /// <summary>重置并指定种子值。</summary>
    /// <param name="seed">初始平滑值。</param>
    void Reset(Float64 seed = 0.0) noexcept
    {
        value_ = seed;
        primed_ = seed != 0.0;
        count_ = 0;
    }

    /// <summary>取得平滑上限（与 40 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 40u; }

private:
    /// <summary>平滑系数。</summary>
    Float64 alpha_;
    /// <summary>当前平滑值。</summary>
    Float64 value_ = 0.0;
    /// <summary>是否已初始化。</summary>
    bool primed_ = false;
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
};
/// <summary>扫描线游程 域的 ScanHistogramBuckets：等距分桶直方图。</summary>
class ScanHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    ScanHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(40))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(40);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 40u; }

    /// <summary>取得桶宽。</summary>
    /// <returns>每桶宽度。</returns>
    [[nodiscard]] Float64 Width() const noexcept { return width_; }

    /// <summary>取得下界。</summary>
    /// <returns>下界。</returns>
    [[nodiscard]] Float64 Lower() const noexcept { return lower_; }

    /// <summary>取得落入桶内的样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType InnerCount() const noexcept { return inner_; }

    /// <summary>取得低于下界的样本数。</summary>
    /// <returns>下溢计数。</returns>
    [[nodiscard]] SizeType Underflow() const noexcept { return under_; }

    /// <summary>取得高于上界的样本数。</summary>
    /// <returns>上溢计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return over_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Add(Float64 value)
    {
        if (value < lower_) { ++under_; return; }
        if (value >= upper_) { ++over_; return; }
        SizeType index = static_cast<SizeType>((value - lower_) / width_);
        if (index >= 40u) { index = 40u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 40u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 40u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 40u; ++i) { buckets_[i] = 0; }
        inner_ = 0;
        under_ = 0;
        over_ = 0;
    }

private:
    /// <summary>下界。</summary>
    Float64 lower_;
    /// <summary>上界。</summary>
    Float64 upper_;
    /// <summary>桶宽。</summary>
    Float64 width_ = 1.0;
    /// <summary>桶计数。</summary>
    SizeType buckets_[40] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>扫描线游程 域的 ScanUniqueCounter：基于指纹表的近似去重计数。</summary>
class ScanUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 40）。</param>
    explicit ScanUniqueCounter(SizeType capacity = 40u) noexcept
        : capacity_(capacity < 40u ? capacity : 40u) {}

    /// <summary>取得去重结果。</summary>
    /// <returns>唯一指纹数。</returns>
    [[nodiscard]] SizeType Unique() const noexcept { return unique_; }

    /// <summary>取得喂入总数。</summary>
    /// <returns>喂入计数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>取得指纹槽数。</summary>
    /// <returns>容量。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>判断是否已饱和（无法再登记新指纹）。</summary>
    /// <returns>饱和返回 true。</returns>
    [[nodiscard]] bool Saturated() const noexcept { return saturated_; }

    /// <summary>喂入一个键，按 64 位指纹登记。</summary>
    /// <param name="key">整数键。</param>
    void Add(Int64 key)
    {
        ++total_;
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (slots_[slot] == fingerprint) { return; }
            if (!used_[slot])
            {
                used_[slot] = true;
                slots_[slot] = fingerprint;
                ++unique_;
                if (unique_ == capacity_) { saturated_ = true; }
                return;
            }
        }
        saturated_ = true;
    }

    /// <summary>判断键的指纹是否已登记。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>已登记返回 true。</returns>
    [[nodiscard]] bool Contains(Int64 key) const noexcept
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (!used_[slot]) { return false; }
            if (slots_[slot] == fingerprint) { return true; }
        }
        return false;
    }

    /// <summary>清空指纹表。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < capacity_; ++i) { used_[i] = false; }
        unique_ = 0;
        total_ = 0;
        saturated_ = false;
    }

private:
    /// <summary>计算键的 FNV-1a 64 位指纹。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>指纹值。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>指纹槽。</summary>
    std::vector<UInt64> slots_ = std::vector<UInt64>(40u < 4096u ? 40u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(40u < 4096u ? 40u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>扫描线游程 域的 ScanLeaseManager：时间片租约授予与回收。</summary>
class ScanLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 40）。</param>
    explicit ScanLeaseManager(SizeType maxActive = 40u) noexcept
        : maxActive_(maxActive < 40u ? maxActive : 40u) {}

    /// <summary>取得最大并发租约数。</summary>
    /// <returns>上限值。</returns>
    [[nodiscard]] SizeType MaxActive() const noexcept { return maxActive_; }

    /// <summary>取得当前活跃租约数。</summary>
    /// <returns>活跃数量。</returns>
    [[nodiscard]] SizeType Active() const noexcept { return leases_.size(); }

    /// <summary>取得累计过期租约数。</summary>
    /// <returns>过期计数。</returns>
    [[nodiscard]] SizeType Expired() const noexcept { return expired_; }

    /// <summary>授予租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="ttl">存活时长（tick 数）。</param>
    /// <returns>授予成功返回 true。</returns>
    bool Grant(Int64 holder, Int64 ttl)
    {
        if (ttl <= 0 || leases_.size() >= maxActive_) { return false; }
        leases_.push_back(Lease{ holder, ttl });
        ++granted_;
        return true;
    }

    /// <summary>续租指定持有者的全部租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="extra">续期时长。</param>
    /// <returns>至少续约一条返回 true。</returns>
    bool Renew(Int64 holder, Int64 extra)
    {
        bool renewed = false;
        for (Lease& lease : leases_)
        {
            if (lease.Holder == holder)
            {
                lease.Ticks += extra;
                renewed = true;
            }
        }
        return renewed;
    }

    /// <summary>推进一个时间片，回收到期租约。</summary>
    void Tick()
    {
        SizeType write = 0;
        for (SizeType i = 0; i < leases_.size(); ++i)
        {
            if (leases_[i].Ticks > 1) { leases_[i].Ticks -= 1; }
            else { ++expired_; continue; }
            leases_[write++] = leases_[i];
        }
        leases_.resize(write);
    }

    /// <summary>判断持有者是否持有活跃租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <returns>持有返回 true。</returns>
    [[nodiscard]] bool Holds(Int64 holder) const noexcept
    {
        for (const Lease& lease : leases_)
        {
            if (lease.Holder == holder) { return true; }
        }
        return false;
    }

    /// <summary>取得累计授予次数。</summary>
    /// <returns>授予计数。</returns>
    [[nodiscard]] SizeType Granted() const noexcept { return granted_; }

    /// <summary>清空租约。</summary>
    void Clear() noexcept
    {
        leases_.clear();
        expired_ = 0;
        granted_ = 0;
    }

private:
    /// <summary>租约条目。</summary>
    struct Lease final
    {
        /// <summary>持有者编号。</summary>
        Int64 Holder;
        /// <summary>剩余存活时长。</summary>
        Int64 Ticks;
    };
    /// <summary>最大并发数。</summary>
    SizeType maxActive_;
    /// <summary>活跃租约。</summary>
    std::vector<Lease> leases_;
    /// <summary>过期计数。</summary>
    SizeType expired_ = 0;
    /// <summary>授予计数。</summary>
    SizeType granted_ = 0;
};
/// <summary>扫描线游程 域的 ScanQuotaTracker：周期配额窗口。</summary>
class ScanQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    ScanQuotaTracker(Int64 quota = 40, Int64 windowTicks = 100) noexcept
        : quota_(quota), window_(windowTicks > 0 ? windowTicks : 1) {}

    /// <summary>取得配额上限。</summary>
    /// <returns>配额值。</returns>
    [[nodiscard]] Int64 Quota() const noexcept { return quota_; }

    /// <summary>取得窗口长度。</summary>
    /// <returns>窗口 tick 数。</returns>
    [[nodiscard]] Int64 Window() const noexcept { return window_; }

    /// <summary>取得本窗口已用量。</summary>
    /// <returns>已用量。</returns>
    [[nodiscard]] Int64 Used() const noexcept { return used_; }

    /// <summary>取得本窗口剩余量。</summary>
    /// <returns>剩余量。</returns>
    [[nodiscard]] Int64 Remaining() const noexcept
    {
        return used_ >= quota_ ? 0 : quota_ - used_;
    }

    /// <summary>取得历史窗口数。</summary>
    /// <returns>窗口轮转次数。</returns>
    [[nodiscard]] SizeType Windows() const noexcept { return windows_; }

    /// <summary>在当前窗口内消耗配额。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>配额足够返回 true。</returns>
    bool Consume(Int64 amount)
    {
        if (amount < 0 || used_ + amount > quota_) { return false; }
        used_ += amount;
        return true;
    }

    /// <summary>推进时间并在窗口滚动时重置配额。</summary>
    /// <param name="ticks">经过的 tick 数。</param>
    void Tick(Int64 ticks = 1)
    {
        if (ticks <= 0) { return; }
        elapsed_ += ticks;
        while (elapsed_ >= window_)
        {
            elapsed_ -= window_;
            used_ = 0;
            ++windows_;
        }
    }

    /// <summary>重置统计。</summary>
    void Reset() noexcept
    {
        used_ = 0;
        elapsed_ = 0;
        windows_ = 0;
    }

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
};
/// <summary>扫描线游程 域的 ScanPriorityDeduper：按优先级保留的去重表。</summary>
class ScanPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit ScanPriorityDeduper(SizeType capacity = 40u) noexcept
        : capacity_(capacity < 40u ? capacity : 40u) {}

    /// <summary>取得条目数。</summary>
    /// <returns>条目数量。</returns>
    [[nodiscard]] SizeType Size() const noexcept { return entries_.size(); }

    /// <summary>取得容量。</summary>
    /// <returns>容量上限。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得被更高优先级覆盖的次数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Superseded() const noexcept { return superseded_; }

    /// <summary>登记键与优先级；同键只保留最高优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">优先级（越大越高）。</param>
    /// <returns>新键返回 true；被覆盖返回 false。</returns>
    bool Offer(Int64 key, Int64 priority)
    {
        for (Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                if (priority > entry.Priority)
                {
                    entry.Priority = priority;
                    ++superseded_;
                }
                return false;
            }
        }
        if (entries_.size() >= capacity_)
        {
            SizeType victim = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {
                if (entries_[i].Priority < entries_[victim].Priority) { victim = i; }
            }
            if (entries_[victim].Priority >= priority) { return false; }
            entries_[victim] = Entry{ key, priority };
            return true;
        }
        entries_.push_back(Entry{ key, priority });
        return true;
    }

    /// <summary>读取键的保留优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">输出优先级。</param>
    /// <returns>存在返回 true。</returns>
    [[nodiscard]] bool Best(Int64 key, Int64& priority) const noexcept
    {
        for (const Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                priority = entry.Priority;
                return true;
            }
        }
        return false;
    }

    /// <summary>取得最高优先级键。</summary>
    /// <returns>键值；空表返回 0。</returns>
    [[nodiscard]] Int64 TopKey() const noexcept
    {
        if (entries_.empty()) { return 0; }
        SizeType best = 0;
        for (SizeType i = 1; i < entries_.size(); ++i)
        {
            if (entries_[i].Priority > entries_[best].Priority) { best = i; }
        }
        return entries_[best].Key;
    }

    /// <summary>删除键。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>删除成功返回 true。</returns>
    bool Remove(Int64 key)
    {
        for (SizeType i = 0; i < entries_.size(); ++i)
        {
            if (entries_[i].Key == key)
            {
                entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        entries_.clear();
        superseded_ = 0;
    }

private:
    /// <summary>条目。</summary>
    struct Entry final
    {
        /// <summary>键。</summary>
        Int64 Key;
        /// <summary>优先级。</summary>
        Int64 Priority;
    };
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>条目表。</summary>
    std::vector<Entry> entries_;
    /// <summary>覆盖计数。</summary>
    SizeType superseded_ = 0;
};
/// <summary>扫描线游程 域的 ScanShadowBuffer：读写分离双缓冲。</summary>
class ScanShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit ScanShadowBuffer(SizeType capacity = 40u) noexcept
        : capacity_(capacity < 40u ? capacity : 40u) {}

    /// <summary>取得单侧容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得已发布侧元素数。</summary>
    /// <returns>发布数量。</returns>
    [[nodiscard]] SizeType FrontSize() const noexcept { return front_.size(); }

    /// <summary>取得待发布元素数。</summary>
    /// <returns>写入数量。</returns>
    [[nodiscard]] SizeType PendingSize() const noexcept { return back_.size(); }

    /// <summary>取得累计发布次数。</summary>
    /// <returns>提交计数。</returns>
    [[nodiscard]] SizeType Commits() const noexcept { return commits_; }

    /// <summary>向待发布侧追加元素。</summary>
    /// <param name="value">元素值。</param>
    /// <returns>容量未满返回 true。</returns>
    bool Write(Int64 value)
    {
        if (back_.size() >= capacity_) { return false; }
        back_.push_back(value);
        return true;
    }

    /// <summary>把待发布侧发布为读侧（交换双缓冲）。</summary>
    void Commit()
    {
        front_.swap(back_);
        back_.clear();
        ++commits_;
    }

    /// <summary>读取已发布侧元素。</summary>
    /// <param name="index">下标。</param>
    /// <returns>元素值；越界返回 0。</returns>
    [[nodiscard]] Int64 Read(SizeType index) const noexcept
    {
        return index < front_.size() ? front_[index] : 0;
    }

    /// <summary>清空两侧。</summary>
    void Clear() noexcept
    {
        front_.clear();
        back_.clear();
        commits_ = 0;
    }

private:
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>已发布侧。</summary>
    std::vector<Int64> front_;
    /// <summary>待发布侧。</summary>
    std::vector<Int64> back_;
    /// <summary>提交计数。</summary>
    SizeType commits_ = 0;
};
/// <summary>扫描线游程 域的 ScanChunkSplitter：定长分块与余量处理。</summary>
class ScanChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit ScanChunkSplitter(SizeType chunkSize = 16) noexcept
        : chunkSize_(chunkSize > 0 ? chunkSize : 1) {}

    /// <summary>取得块大小。</summary>
    /// <returns>块大小。</returns>
    [[nodiscard]] SizeType ChunkSize() const noexcept { return chunkSize_; }

    /// <summary>计算序列的完整块数。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>完整块数。</returns>
    [[nodiscard]] SizeType FullChunks(SizeType length) const noexcept
    {
        return length / chunkSize_;
    }

    /// <summary>计算末尾余量大小。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>余量字节数。</returns>
    [[nodiscard]] SizeType Remainder(SizeType length) const noexcept
    {
        return length % chunkSize_;
    }

    /// <summary>把文本切分为定长块（余量并入最后一块）。</summary>
    /// <param name="text">输入文本。</param>
    /// <returns>块列表。</returns>
    [[nodiscard]] std::vector<String> Split(const String& text) const
    {
        std::vector<String> chunks;
        if (text.Length() > 40u) { return chunks; }
        for (SizeType i = 0; i < text.Length(); i += chunkSize_)
        {
            const SizeType take = (i + chunkSize_ <= text.Length())
                ? chunkSize_ : text.Length() - i;
            chunks.push_back(text.SubString(i, take));
        }
        return chunks;
    }

    /// <summary>按块编号提取指定块。</summary>
    /// <param name="text">输入文本。</param>
    /// <param name="index">块编号。</param>
    /// <returns>块内容；越界返回空串。</returns>
    [[nodiscard]] String ChunkAt(const String& text, SizeType index) const
    {
        const SizeType start = index * chunkSize_;
        if (start >= text.Length()) { return String(); }
        const SizeType take = (start + chunkSize_ <= text.Length())
            ? chunkSize_ : text.Length() - start;
        return text.SubString(start, take);
    }

    /// <summary>取得块数量。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>块数（含余量块）。</returns>
    [[nodiscard]] SizeType ChunkCount(SizeType length) const noexcept
    {
        return length == 0u ? 0u : (length + chunkSize_ - 1u) / chunkSize_;
    }

private:
    /// <summary>块大小。</summary>
    SizeType chunkSize_;
};
/// <summary>扫描线游程 域的 ScanHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class ScanHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    ScanHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 40u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 40u) { return false; }
        leaves_[index] = Fingerprint(value);
        if (leafCount_ <= index) { leafCount_ = index + 1u; }
        built_ = false;
        return true;
    }

    /// <summary>取得叶子数。</summary>
    /// <returns>叶子数量。</returns>
    [[nodiscard]] SizeType LeafCount() const noexcept { return leafCount_; }

    /// <summary>取得树高（0 表示无叶子）。</summary>
    /// <returns>树高。</returns>
    [[nodiscard]] SizeType Height() const noexcept
    {
        SizeType height = 0;
        SizeType level = leafCount_;
        while (level > 1u) { level = (level + 1u) / 2u; ++height; }
        return height;
    }

    /// <summary>构建内部节点指纹。</summary>
    void Build()
    {
        SizeType level = leafCount_;
        SizeType offset = 0;
        SizeType source = 0;
        for (SizeType i = 0; i < level; ++i) { nodes_[offset + i] = leaves_[i]; }
        while (level > 1u)
        {
            const SizeType next = (level + 1u) / 2u;
            for (SizeType i = 0; i < next; ++i)
            {
                const UInt64 left = nodes_[offset + i * 2u];
                const UInt64 right = (i * 2u + 1u < level)
                    ? nodes_[offset + i * 2u + 1u] : left;
                nodes_[offset + level + i] = Mix(left, right);
            }
            offset += level;
            level = next;
        }
        root_ = level == 0u ? 0u : nodes_[offset];
        built_ = true;
    }

    /// <summary>取得根指纹（未构建时先构建）。</summary>
    /// <returns>根指纹值。</returns>
    [[nodiscard]] UInt64 Root()
    {
        if (!built_) { Build(); }
        return root_;
    }

    /// <summary>取得指定叶子的指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <returns>指纹值；越界返回 0。</returns>
    [[nodiscard]] UInt64 LeafHash(SizeType index) const noexcept
    {
        return index < 40u ? leaves_[index] : 0u;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        leafCount_ = 0;
        root_ = 0;
        built_ = false;
    }

private:
    /// <summary>计算 64 位 FNV-1a 指纹。</summary>
    /// <param name="value">整数值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 value) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(value >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>混合两个子节点指纹。</summary>
    /// <param name="left">左指纹。</param>
    /// <param name="right">右指纹。</param>
    /// <returns>父指纹。</returns>
    [[nodiscard]] static UInt64 Mix(UInt64 left, UInt64 right) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(left >> (i * 8));
            hash *= 1099511628211ULL;
        }
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(right >> (i * 8));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>叶子指纹。</summary>
    UInt64 leaves_[40] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[40 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 232：Ranking · 排名 Top-K
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0232
{
/// <summary>排名 Top-K 域的 RankingBatchAggregator：按条数预算聚批。</summary>
class RankingBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit RankingBatchAggregator(SizeType batchSize = 43u) noexcept
        : batchSize_(batchSize < 43u ? batchSize : 43u) {}

    /// <summary>取得单批上限。</summary>
    /// <returns>批大小。</returns>
    [[nodiscard]] SizeType BatchSize() const noexcept { return batchSize_; }

    /// <summary>取得待发送条数。</summary>
    /// <returns>缓冲中的条数。</returns>
    [[nodiscard]] SizeType Pending() const noexcept { return pending_.size(); }

    /// <summary>取得累计完成的批数。</summary>
    /// <returns>已取出的批数。</returns>
    [[nodiscard]] SizeType Batches() const noexcept { return batches_; }

    /// <summary>加入一条负载；超出批预算返回 false。</summary>
    /// <param name="payload">负载数值。</param>
    /// <returns>加入成功返回 true。</returns>
    bool Add(Int64 payload)
    {
        if (pending_.size() >= batchSize_) { return false; }
        pending_.push_back(payload);
        ++accepted_;
        return true;
    }

    /// <summary>缓冲满时取出整批，否则返回空批。</summary>
    /// <returns>整批负载数组；未满时为空。</returns>
    [[nodiscard]] std::vector<Int64> TakeIfFull()
    {
        if (pending_.size() < batchSize_) { return {}; }
        return Take();
    }

    /// <summary>取出当前缓冲作为一批（可为部分批）。</summary>
    /// <returns>批内负载数组。</returns>
    [[nodiscard]] std::vector<Int64> Take()
    {
        std::vector<Int64> batch;
        batch.swap(pending_);
        if (!batch.empty()) { ++batches_; }
        return batch;
    }

    /// <summary>取得累计接受条数。</summary>
    /// <returns>总条数。</returns>
    [[nodiscard]] SizeType Accepted() const noexcept { return accepted_; }

    /// <summary>清空缓冲并重置统计。</summary>
    void Reset() noexcept
    {
        pending_.clear();
        batches_ = 0;
        accepted_ = 0;
    }

private:
    /// <summary>单批上限。</summary>
    SizeType batchSize_;
    /// <summary>待发送缓冲。</summary>
    std::vector<Int64> pending_;
    /// <summary>完成批数。</summary>
    SizeType batches_ = 0;
    /// <summary>累计接受条数。</summary>
    SizeType accepted_ = 0;
};
/// <summary>排名 Top-K 域的 RankingDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class RankingDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit RankingDedupWindow(SizeType capacity = 43u) noexcept
        : capacity_(capacity < 43u ? capacity : 43u) {}

    /// <summary>取得窗口容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得窗口内键数。</summary>
    /// <returns>键数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得判定为重复的次数。</summary>
    /// <returns>重复计数。</returns>
    [[nodiscard]] SizeType Duplicates() const noexcept { return duplicates_; }

    /// <summary>取得窗口接受的唯一键次数。</summary>
    /// <returns>唯一计数。</returns>
    [[nodiscard]] SizeType Uniques() const noexcept { return uniques_; }

    /// <summary>判断键在窗口内是否首次出现并记录。</summary>
    /// <param name="key">键值。</param>
    /// <returns>首次出现返回 true；重复返回 false。</returns>
    /// <remarks>用 64 位指纹表做 O(1) 成员判定，环形缓冲维护淘汰顺序。</remarks>
    bool Seen(Int64 key)
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < tableSize_; ++probe)
        {
            const SizeType slot =
                static_cast<SizeType>((fingerprint + static_cast<UInt64>(probe)) &
                                      (tableSize_ - 1u));
            if (!occupied_[slot])
            {
                Insert(key, fingerprint, slot);
                ++uniques_;
                return true;
            }
            if (fingerprints_[slot] == fingerprint &&
                ring_[ringIndex_[slot]] == key)
            {
                ++duplicates_;
                return false;
            }
        }
        return false;
    }

    /// <summary>清空窗口与统计。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < tableSize_; ++i) { occupied_[i] = 0; }
        head_ = 0;
        count_ = 0;
        duplicates_ = 0;
        uniques_ = 0;
    }

private:
    /// <summary>计算键的 64 位 FNV-1a 指纹。</summary>
    /// <param name="key">键值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>把新键写入环形缓冲并在指纹表中登记。</summary>
    /// <param name="key">键值。</param>
    /// <param name="fingerprint">键指纹。</param>
    /// <param name="slot">指纹表空闲槽位。</param>
    void Insert(Int64 key, UInt64 fingerprint, SizeType slot)
    {
        SizeType ringSlot = 0;
        if (count_ < capacity_)
        {
            ringSlot = (head_ + count_) % capacity_;
            ++count_;
        }
        else
        {
            // 淘汰最旧键：先释放它的指纹槽，再复用环形槽位。
            ringSlot = head_;
            const SizeType oldSlot = slotOfRing_[ringSlot];
            occupied_[oldSlot] = 0;
            head_ = (head_ + 1u) % capacity_;
        }
        ring_[ringSlot] = key;
        occupied_[slot] = 1;
        fingerprints_[slot] = fingerprint;
        ringIndex_[slot] = ringSlot;
        slotOfRing_[ringSlot] = slot;
    }

    /// <summary>窗口容量。</summary>
    SizeType capacity_;
    /// <summary>环形键缓冲。</summary>
    std::vector<Int64> ring_ =
        std::vector<Int64>(static_cast<SizeType>(43u < 4096u ? 43u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(43u < 4096u ? 43u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>排名 Top-K 域的 RankingPercentileTracker：定宽直方图近似分位数。</summary>
class RankingPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 43)。</summary>
    RankingPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 43; }

    /// <summary>取得已统计样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return total_; }

    /// <summary>取得溢出样本数（值超出值域）。</summary>
    /// <returns>溢出计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return overflow_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">非负样本值。</param>
    void Add(Int64 value)
    {
        // 负值经补码转换后必然大于等于值域上界，与溢出共用一条无符号比较。
        const UInt64 normalized = static_cast<UInt64>(value);
        if (normalized >= static_cast<UInt64>(43))
        {
            ++overflow_;
            ++total_;
            return;
        }
        ++buckets_[static_cast<SizeType>(value)];
        ++total_;
    }

    /// <summary>取近似分位数：返回累积计数达到 p 的最小桶下标。</summary>
    /// <param name="percent">0..100 的百分位。</param>
    /// <returns>桶下标；无样本返回 -1。</returns>
    [[nodiscard]] Int64 Percentile(SizeType percent) const
    {
        if (total_ == 0 || percent > 100u) { return -1; }
        const SizeType target = (total_ * percent + 99u) / 100u;
        SizeType cumulative = 0;
        for (SizeType i = 0; i < static_cast<SizeType>(43); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(43) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(43) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(43); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[43] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>排名 Top-K 域的 RankingLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class RankingLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（43 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    RankingLeakyBucket(SizeType capacity = 43u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 43u ? capacity : 43u)),
          leak_(leakPerTick > 0 ? leakPerTick : 1) {}

    /// <summary>取得当前水位。</summary>
    /// <returns>水位值。</returns>
    [[nodiscard]] Int64 Level() const noexcept { return level_; }

    /// <summary>取得桶容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] Int64 Capacity() const noexcept { return capacity_; }

    /// <summary>尝试取水；水位不足时拒绝。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>成功扣减返回 true。</returns>
    bool TryConsume(Int64 amount)
    {
        if (amount < 0 || level_ < amount) { return false; }
        level_ -= amount;
        ++consumed_;
        return true;
    }

    /// <summary>推进入水并滴漏。</summary>
    /// <param name="inflow">本次入水量。</param>
    /// <param name="ticks">经过的滴漏步数。</param>
    void Tick(Int64 inflow, Int64 ticks = 1)
    {
        Int64 leaked = leak_ * (ticks > 0 ? ticks : 1);
        level_ += inflow;
        if (level_ > capacity_) { level_ = capacity_; ++dropped_; }
        level_ -= leaked;
        if (level_ < 0) { level_ = 0; }
    }

    /// <summary>取得溢出丢弃量。</summary>
    /// <returns>丢弃计数。</returns>
    [[nodiscard]] Int64 Dropped() const noexcept { return dropped_; }

    /// <summary>取得累计取水量。</summary>
    /// <returns>取水计数。</returns>
    [[nodiscard]] Int64 Consumed() const noexcept { return consumed_; }

    /// <summary>清空水位与统计。</summary>
    void Reset() noexcept
    {
        level_ = 0;
        dropped_ = 0;
        consumed_ = 0;
    }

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
};
/// <summary>排名 Top-K 域的 RankingWeightedRoundRobin：加权轮询选择器。</summary>
class RankingWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    RankingWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 43u) { return false; }
        candidates_.push_back(Candidate{ weight, weight });
        total_ += weight;
        return true;
    }

    /// <summary>取得候选数量。</summary>
    /// <returns>候选个数。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return candidates_.size(); }

    /// <summary>取得总权重。</summary>
    /// <returns>权重和。</returns>
    [[nodiscard]] SizeType TotalWeight() const noexcept { return total_; }

    /// <summary>按加权轮询选取候选下标（平滑权重递减算法）。</summary>
    /// <returns>候选下标；无候选返回 -1。</returns>
    [[nodiscard]] Int32 Pick()
    {
        if (candidates_.empty()) { return -1; }
        SizeType best = 0;
        for (SizeType i = 0; i < candidates_.size(); ++i)
        {
            candidates_[i].Current += candidates_[i].Weight;
            if (candidates_[i].Current > candidates_[best].Current) { best = i; }
        }
        candidates_[best].Current -= total_;
        ++picks_;
        return static_cast<Int32>(best);
    }

    /// <summary>取得累计选取次数。</summary>
    /// <returns>选取计数。</returns>
    [[nodiscard]] SizeType Picks() const noexcept { return picks_; }

    /// <summary>清空候选。</summary>
    void Clear() noexcept
    {
        candidates_.clear();
        total_ = 0;
        picks_ = 0;
    }

private:
    /// <summary>候选条目。</summary>
    struct Candidate final
    {
        /// <summary>静态权重。</summary>
        SizeType Weight;
        /// <summary>平滑当前权重。</summary>
        SizeType Current;
    };
    /// <summary>候选列表。</summary>
    std::vector<Candidate> candidates_;
    /// <summary>总权重。</summary>
    SizeType total_ = 0;
    /// <summary>选取计数。</summary>
    SizeType picks_ = 0;
};
/// <summary>排名 Top-K 域的 RankingRingJournal：带序号的环形追加日志。</summary>
class RankingRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit RankingRingJournal(SizeType capacity = 43u) noexcept
        : capacity_(capacity < 43u ? capacity : 43u) {}

    /// <summary>取得槽数。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得最新序号（从 1 开始，0 表示空日志）。</summary>
    /// <returns>最新序号。</returns>
    [[nodiscard]] UInt64 LatestSeq() const noexcept { return latest_; }

    /// <summary>取得被覆盖的条目数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Overwritten() const noexcept { return overwritten_; }

    /// <summary>追加一条记录并返回其序号。</summary>
    /// <param name="payload">记录负载。</param>
    /// <returns>新序号。</returns>
    UInt64 Append(Int64 payload)
    {
        ++latest_;
        const SizeType slot = static_cast<SizeType>((latest_ - 1u) % capacity_);
        if (filled_ == capacity_) { ++overwritten_; }
        else { ++filled_; }
        slots_[slot] = payload;
        return latest_;
    }

    /// <summary>按序号读取记录。</summary>
    /// <param name="seq">条目序号。</param>
    /// <param name="output">输出负载。</param>
    /// <returns>序号仍在窗口内返回 true。</returns>
    [[nodiscard]] bool At(UInt64 seq, Int64& output) const
    {
        if (seq == 0 || seq > latest_ || latest_ - seq >= capacity_)
        {
            return false;
        }
        const SizeType slot = static_cast<SizeType>((seq - 1u) % capacity_);
        output = slots_[slot];
        return true;
    }

    /// <summary>清空日志。</summary>
    void Clear() noexcept
    {
        latest_ = 0;
        filled_ = 0;
        overwritten_ = 0;
    }

private:
    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>环形槽数据。</summary>
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(43u < 4096u ? 43u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>排名 Top-K 域的 RankingDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class RankingDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    RankingDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 43）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 43u) { return false; }
        Int64 previous = 0;
        for (Int64 value : values)
        {
            const Int64 delta = value - previous;
            previous = value;
            const UInt64 zigzag = static_cast<UInt64>((delta << 1) ^ (delta >> 63));
            UInt64 rest = zigzag;
            while (rest >= 0x80u)
            {
                output.push_back(static_cast<UInt8>((rest & 0x7Fu) | 0x80u));
                rest >>= 7;
            }
            output.push_back(static_cast<UInt8>(rest));
        }
        return true;
    }

    /// <summary>从字节流解码回整数序列。</summary>
    /// <param name="bytes">编码字节流。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] bool Decode(const std::vector<UInt8>& bytes,
                              std::vector<Int64>& output) const
    {
        output.clear();
        Int64 previous = 0;
        SizeType i = 0;
        while (i < bytes.size())
        {
            UInt64 zigzag = 0;
            int shift = 0;
            while (i < bytes.size())
            {
                const UInt8 byte = bytes[i++];
                zigzag |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { break; }
                shift += 7;
                if (shift > 63) { return false; }
            }
            const Int64 delta = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1u) + 1u));
            previous += delta;
            output.push_back(previous);
        }
        return true;
    }

    /// <summary>记录一次编码的字节长度（供统计用）。</summary>
    /// <param name="bytes">编码结果长度。</param>
    void NoteEncoded(SizeType bytes) noexcept { lastBytes_ = bytes; }

    /// <summary>取得编码上限。</summary>
    /// <returns>序列长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 43u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>排名 Top-K 域的 RankingBitPacker：定宽位打包与解包。</summary>
class RankingBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    RankingBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 43u; }

    /// <summary>计算容纳 maxValue 所需位宽。</summary>
    /// <param name="maxValue">最大非负值。</param>
    /// <returns>位宽（0 值至少 1 位）。</returns>
    [[nodiscard]] static SizeType BitsFor(UInt32 maxValue) noexcept
    {
        SizeType bits = 1;
        while (maxValue > 1u) { maxValue >>= 1; ++bits; }
        return bits;
    }

    /// <summary>按固定位宽把无符号序列打包为字节流。</summary>
    /// <param name="values">输入值序列。</param>
    /// <param name="bits">位宽（1..32）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>打包成功返回 true。</returns>
    [[nodiscard]] static bool Pack(const std::vector<UInt32>& values, SizeType bits,
                                   std::vector<UInt8>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || values.size() > 43u) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        for (UInt32 value : values)
        {
            accumulator |= static_cast<UInt64>(value) << used;
            used += bits;
            while (used >= 8u)
            {
                output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                accumulator >>= 8;
                used -= 8u;
            }
        }
        if (used > 0u) { output.push_back(static_cast<UInt8>(accumulator & 0xFFu)); }
        return true;
    }

    /// <summary>按固定位宽从字节流解包出序列。</summary>
    /// <param name="bytes">打包字节流。</param>
    /// <param name="count">期望元素个数。</param>
    /// <param name="bits">位宽。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解包成功返回 true。</returns>
    [[nodiscard]] static bool Unpack(const std::vector<UInt8>& bytes, SizeType count,
                                     SizeType bits, std::vector<UInt32>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || count > 43u) { return false; }
        const SizeType need = (count * bits + 7u) / 8u;
        if (bytes.size() < need) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        SizeType index = 0;
        for (UInt8 byte : bytes)
        {
            accumulator |= static_cast<UInt64>(byte) << used;
            used += 8u;
            while (used >= bits && index < count)
            {
                const UInt64 mask = bits >= 64u ? ~0ULL : ((1ULL << bits) - 1u);
                output.push_back(static_cast<UInt32>(accumulator & mask));
                accumulator >>= bits;
                used -= bits;
                ++index;
            }
        }
        return index == count;
    }
};
/// <summary>排名 Top-K 域的 RankingRunLengthCodec：字节游程编码与解码。</summary>
class RankingRunLengthCodec final
{
public:
    /// <summary>游程条目。</summary>
    struct Run final
    {
        /// <summary>字节值。</summary>
        UInt8 Value = 0;
        /// <summary>重复次数（1..255）。</summary>
        SizeType Count = 0;
    };

    /// <summary>构造编解码器。</summary>
    RankingRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 43u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 43u) { return false; }
        SizeType i = 0;
        while (i < data.size())
        {
            const UInt8 value = data[i];
            SizeType count = 1;
            while (i + count < data.size() && data[i + count] == value && count < 255u)
            {
                ++count;
            }
            runs.push_back(Run{ value, count });
            i += count;
        }
        return true;
    }

    /// <summary>从游程列表还原字节序列。</summary>
    /// <param name="runs">游程列表。</param>
    /// <param name="output">输出字节。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] static bool Decode(const std::vector<Run>& runs,
                                     std::vector<UInt8>& output)
    {
        output.clear();
        for (const Run& run : runs)
        {
            if (run.Count == 0 || run.Count > 255u) { return false; }
            output.insert(output.end(), run.Count, run.Value);
        }
        return output.size() <= 43u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>排名 Top-K 域的 RankingTopKSelector：有界 Top-K 大顶堆。</summary>
class RankingTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 43）。</param>
    explicit RankingTopKSelector(SizeType k = 8) noexcept
        : k_(k < 43u ? k : 43u) {}

    /// <summary>取得 K 值。</summary>
    /// <returns>保留条数。</returns>
    [[nodiscard]] SizeType K() const noexcept { return k_; }

    /// <summary>取得已加入样本数。</summary>
    /// <returns>样本总数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Push(Int64 value)
    {
        ++total_;
        if (heap_.size() < k_)
        {
            heap_.push_back(value);
            SiftUp(heap_.size() - 1u);
            return;
        }
        if (heap_.empty() || value <= heap_[0]) { return; }
        heap_[0] = value;
        SiftDown(0);
    }

    /// <summary>取得当前 Top-K（未排序，堆序）。</summary>
    /// <returns>样本数组。</returns>
    [[nodiscard]] const std::vector<Int64>& Items() const noexcept { return heap_; }

    /// <summary>取得当前最小门槛值（堆顶）。</summary>
    /// <returns>门槛值；无样本返回 0。</returns>
    [[nodiscard]] Int64 Threshold() const noexcept
    {
        return heap_.empty() ? 0 : heap_[0];
    }

    /// <summary>清空样本。</summary>
    void Reset() noexcept
    {
        heap_.clear();
        total_ = 0;
    }

private:
    /// <summary>上浮调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftUp(SizeType index)
    {
        while (index > 0u)
        {
            const SizeType parent = (index - 1u) / 2u;
            if (heap_[parent] <= heap_[index]) { break; }
            std::swap(heap_[parent], heap_[index]);
            index = parent;
        }
    }

    /// <summary>下沉调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftDown(SizeType index)
    {
        for (;;)
        {
            const SizeType left = index * 2u + 1u;
            const SizeType right = left + 1u;
            SizeType smallest = index;
            if (left < heap_.size() && heap_[left] < heap_[smallest]) { smallest = left; }
            if (right < heap_.size() && heap_[right] < heap_[smallest]) { smallest = right; }
            if (smallest == index) { break; }
            std::swap(heap_[smallest], heap_[index]);
            index = smallest;
        }
    }

    /// <summary>保留条数。</summary>
    SizeType k_;
    /// <summary>小顶堆（堆顶为当前第 K 大）。</summary>
    std::vector<Int64> heap_;
    /// <summary>样本总数。</summary>
    SizeType total_ = 0;
};
/// <summary>排名 Top-K 域的 RankingMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class RankingMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    RankingMovingVariance() noexcept = default;

    /// <summary>取得样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得当前均值。</summary>
    /// <returns>均值；无样本为 0。</returns>
    [[nodiscard]] Float64 Mean() const noexcept
    {
        return count_ == 0u ? 0.0 : sum_ / static_cast<Float64>(count_);
    }

    /// <summary>取得样本方差（无偏，n-1）。</summary>
    /// <returns>方差；样本数不足 2 时为 0。</returns>
    [[nodiscard]] Float64 Variance() const noexcept
    {
        if (count_ < 2u) { return 0.0; }
        const Float64 count = static_cast<Float64>(count_);
        const Float64 mean = sum_ / count;
        const Float64 total = sumSq_ - count * mean * mean;
        const Float64 value = total / (count - 1.0);
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>取得总体方差（n）。</summary>
    /// <returns>方差。</returns>
    [[nodiscard]] Float64 PopulationVariance() const noexcept
    {
        if (count_ == 0u) { return 0.0; }
        const Float64 mean = sum_ / static_cast<Float64>(count_);
        const Float64 value = sumSq_ / static_cast<Float64>(count_) - mean * mean;
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>加入一个样本（单遍累加，无逐样本依赖链）。</summary>
    /// <param name="value">样本值。</param>
    void Push(Float64 value)
    {
        sum_ += value;
        sumSq_ += value * value;
        ++count_;
    }

    /// <summary>合并另一个统计器。</summary>
    /// <param name="other">另一统计器。</param>
    void Merge(const RankingMovingVariance& other)
    {
        sum_ += other.sum_;
        sumSq_ += other.sumSq_;
        count_ += other.count_;
    }

    /// <summary>清空统计。</summary>
    void Reset() noexcept
    {
        sum_ = 0.0;
        sumSq_ = 0.0;
        count_ = 0;
    }

private:
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
    /// <summary>样本和。</summary>
    Float64 sum_ = 0.0;
    /// <summary>样本平方和。</summary>
    Float64 sumSq_ = 0.0;
};
/// <summary>排名 Top-K 域的 RankingExponentialSmoother：指数加权滑动平均。</summary>
class RankingExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit RankingExponentialSmoother(Float64 alpha = 0.5) noexcept
        : alpha_(alpha > 0.0 && alpha <= 1.0 ? alpha : 0.5) {}

    /// <summary>取得平滑系数。</summary>
    /// <returns>系数值。</returns>
    [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

    /// <summary>取得当前平滑值。</summary>
    /// <returns>平滑值；未初始化为 0。</returns>
    [[nodiscard]] Float64 Value() const noexcept { return value_; }

    /// <summary>判断是否已有样本。</summary>
    /// <returns>已喂入样本返回 true。</returns>
    [[nodiscard]] bool HasValue() const noexcept { return primed_; }

    /// <summary>取得累计喂入样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>喂入一个新样本。</summary>
    /// <param name="sample">样本值。</param>
    void Push(Float64 sample)
    {
        if (!primed_)
        {
            value_ = sample;
            primed_ = true;
        }
        else
        {
            value_ = alpha_ * sample + (1.0 - alpha_) * value_;
        }
        ++count_;
    }

    /// <summary>重置并指定种子值。</summary>
    /// <param name="seed">初始平滑值。</param>
    void Reset(Float64 seed = 0.0) noexcept
    {
        value_ = seed;
        primed_ = seed != 0.0;
        count_ = 0;
    }

    /// <summary>取得平滑上限（与 43 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 43u; }

private:
    /// <summary>平滑系数。</summary>
    Float64 alpha_;
    /// <summary>当前平滑值。</summary>
    Float64 value_ = 0.0;
    /// <summary>是否已初始化。</summary>
    bool primed_ = false;
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
};
/// <summary>排名 Top-K 域的 RankingHistogramBuckets：等距分桶直方图。</summary>
class RankingHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    RankingHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(43))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(43);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 43u; }

    /// <summary>取得桶宽。</summary>
    /// <returns>每桶宽度。</returns>
    [[nodiscard]] Float64 Width() const noexcept { return width_; }

    /// <summary>取得下界。</summary>
    /// <returns>下界。</returns>
    [[nodiscard]] Float64 Lower() const noexcept { return lower_; }

    /// <summary>取得落入桶内的样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType InnerCount() const noexcept { return inner_; }

    /// <summary>取得低于下界的样本数。</summary>
    /// <returns>下溢计数。</returns>
    [[nodiscard]] SizeType Underflow() const noexcept { return under_; }

    /// <summary>取得高于上界的样本数。</summary>
    /// <returns>上溢计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return over_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Add(Float64 value)
    {
        if (value < lower_) { ++under_; return; }
        if (value >= upper_) { ++over_; return; }
        SizeType index = static_cast<SizeType>((value - lower_) / width_);
        if (index >= 43u) { index = 43u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 43u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 43u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 43u; ++i) { buckets_[i] = 0; }
        inner_ = 0;
        under_ = 0;
        over_ = 0;
    }

private:
    /// <summary>下界。</summary>
    Float64 lower_;
    /// <summary>上界。</summary>
    Float64 upper_;
    /// <summary>桶宽。</summary>
    Float64 width_ = 1.0;
    /// <summary>桶计数。</summary>
    SizeType buckets_[43] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>排名 Top-K 域的 RankingUniqueCounter：基于指纹表的近似去重计数。</summary>
class RankingUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 43）。</param>
    explicit RankingUniqueCounter(SizeType capacity = 43u) noexcept
        : capacity_(capacity < 43u ? capacity : 43u) {}

    /// <summary>取得去重结果。</summary>
    /// <returns>唯一指纹数。</returns>
    [[nodiscard]] SizeType Unique() const noexcept { return unique_; }

    /// <summary>取得喂入总数。</summary>
    /// <returns>喂入计数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>取得指纹槽数。</summary>
    /// <returns>容量。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>判断是否已饱和（无法再登记新指纹）。</summary>
    /// <returns>饱和返回 true。</returns>
    [[nodiscard]] bool Saturated() const noexcept { return saturated_; }

    /// <summary>喂入一个键，按 64 位指纹登记。</summary>
    /// <param name="key">整数键。</param>
    void Add(Int64 key)
    {
        ++total_;
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (slots_[slot] == fingerprint) { return; }
            if (!used_[slot])
            {
                used_[slot] = true;
                slots_[slot] = fingerprint;
                ++unique_;
                if (unique_ == capacity_) { saturated_ = true; }
                return;
            }
        }
        saturated_ = true;
    }

    /// <summary>判断键的指纹是否已登记。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>已登记返回 true。</returns>
    [[nodiscard]] bool Contains(Int64 key) const noexcept
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (!used_[slot]) { return false; }
            if (slots_[slot] == fingerprint) { return true; }
        }
        return false;
    }

    /// <summary>清空指纹表。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < capacity_; ++i) { used_[i] = false; }
        unique_ = 0;
        total_ = 0;
        saturated_ = false;
    }

private:
    /// <summary>计算键的 FNV-1a 64 位指纹。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>指纹值。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>指纹槽。</summary>
    std::vector<UInt64> slots_ = std::vector<UInt64>(43u < 4096u ? 43u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(43u < 4096u ? 43u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>排名 Top-K 域的 RankingLeaseManager：时间片租约授予与回收。</summary>
class RankingLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 43）。</param>
    explicit RankingLeaseManager(SizeType maxActive = 43u) noexcept
        : maxActive_(maxActive < 43u ? maxActive : 43u) {}

    /// <summary>取得最大并发租约数。</summary>
    /// <returns>上限值。</returns>
    [[nodiscard]] SizeType MaxActive() const noexcept { return maxActive_; }

    /// <summary>取得当前活跃租约数。</summary>
    /// <returns>活跃数量。</returns>
    [[nodiscard]] SizeType Active() const noexcept { return leases_.size(); }

    /// <summary>取得累计过期租约数。</summary>
    /// <returns>过期计数。</returns>
    [[nodiscard]] SizeType Expired() const noexcept { return expired_; }

    /// <summary>授予租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="ttl">存活时长（tick 数）。</param>
    /// <returns>授予成功返回 true。</returns>
    bool Grant(Int64 holder, Int64 ttl)
    {
        if (ttl <= 0 || leases_.size() >= maxActive_) { return false; }
        leases_.push_back(Lease{ holder, ttl });
        ++granted_;
        return true;
    }

    /// <summary>续租指定持有者的全部租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="extra">续期时长。</param>
    /// <returns>至少续约一条返回 true。</returns>
    bool Renew(Int64 holder, Int64 extra)
    {
        bool renewed = false;
        for (Lease& lease : leases_)
        {
            if (lease.Holder == holder)
            {
                lease.Ticks += extra;
                renewed = true;
            }
        }
        return renewed;
    }

    /// <summary>推进一个时间片，回收到期租约。</summary>
    void Tick()
    {
        SizeType write = 0;
        for (SizeType i = 0; i < leases_.size(); ++i)
        {
            if (leases_[i].Ticks > 1) { leases_[i].Ticks -= 1; }
            else { ++expired_; continue; }
            leases_[write++] = leases_[i];
        }
        leases_.resize(write);
    }

    /// <summary>判断持有者是否持有活跃租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <returns>持有返回 true。</returns>
    [[nodiscard]] bool Holds(Int64 holder) const noexcept
    {
        for (const Lease& lease : leases_)
        {
            if (lease.Holder == holder) { return true; }
        }
        return false;
    }

    /// <summary>取得累计授予次数。</summary>
    /// <returns>授予计数。</returns>
    [[nodiscard]] SizeType Granted() const noexcept { return granted_; }

    /// <summary>清空租约。</summary>
    void Clear() noexcept
    {
        leases_.clear();
        expired_ = 0;
        granted_ = 0;
    }

private:
    /// <summary>租约条目。</summary>
    struct Lease final
    {
        /// <summary>持有者编号。</summary>
        Int64 Holder;
        /// <summary>剩余存活时长。</summary>
        Int64 Ticks;
    };
    /// <summary>最大并发数。</summary>
    SizeType maxActive_;
    /// <summary>活跃租约。</summary>
    std::vector<Lease> leases_;
    /// <summary>过期计数。</summary>
    SizeType expired_ = 0;
    /// <summary>授予计数。</summary>
    SizeType granted_ = 0;
};
/// <summary>排名 Top-K 域的 RankingQuotaTracker：周期配额窗口。</summary>
class RankingQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    RankingQuotaTracker(Int64 quota = 43, Int64 windowTicks = 100) noexcept
        : quota_(quota), window_(windowTicks > 0 ? windowTicks : 1) {}

    /// <summary>取得配额上限。</summary>
    /// <returns>配额值。</returns>
    [[nodiscard]] Int64 Quota() const noexcept { return quota_; }

    /// <summary>取得窗口长度。</summary>
    /// <returns>窗口 tick 数。</returns>
    [[nodiscard]] Int64 Window() const noexcept { return window_; }

    /// <summary>取得本窗口已用量。</summary>
    /// <returns>已用量。</returns>
    [[nodiscard]] Int64 Used() const noexcept { return used_; }

    /// <summary>取得本窗口剩余量。</summary>
    /// <returns>剩余量。</returns>
    [[nodiscard]] Int64 Remaining() const noexcept
    {
        return used_ >= quota_ ? 0 : quota_ - used_;
    }

    /// <summary>取得历史窗口数。</summary>
    /// <returns>窗口轮转次数。</returns>
    [[nodiscard]] SizeType Windows() const noexcept { return windows_; }

    /// <summary>在当前窗口内消耗配额。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>配额足够返回 true。</returns>
    bool Consume(Int64 amount)
    {
        if (amount < 0 || used_ + amount > quota_) { return false; }
        used_ += amount;
        return true;
    }

    /// <summary>推进时间并在窗口滚动时重置配额。</summary>
    /// <param name="ticks">经过的 tick 数。</param>
    void Tick(Int64 ticks = 1)
    {
        if (ticks <= 0) { return; }
        elapsed_ += ticks;
        while (elapsed_ >= window_)
        {
            elapsed_ -= window_;
            used_ = 0;
            ++windows_;
        }
    }

    /// <summary>重置统计。</summary>
    void Reset() noexcept
    {
        used_ = 0;
        elapsed_ = 0;
        windows_ = 0;
    }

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
};
/// <summary>排名 Top-K 域的 RankingPriorityDeduper：按优先级保留的去重表。</summary>
class RankingPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit RankingPriorityDeduper(SizeType capacity = 43u) noexcept
        : capacity_(capacity < 43u ? capacity : 43u) {}

    /// <summary>取得条目数。</summary>
    /// <returns>条目数量。</returns>
    [[nodiscard]] SizeType Size() const noexcept { return entries_.size(); }

    /// <summary>取得容量。</summary>
    /// <returns>容量上限。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得被更高优先级覆盖的次数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Superseded() const noexcept { return superseded_; }

    /// <summary>登记键与优先级；同键只保留最高优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">优先级（越大越高）。</param>
    /// <returns>新键返回 true；被覆盖返回 false。</returns>
    bool Offer(Int64 key, Int64 priority)
    {
        for (Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                if (priority > entry.Priority)
                {
                    entry.Priority = priority;
                    ++superseded_;
                }
                return false;
            }
        }
        if (entries_.size() >= capacity_)
        {
            SizeType victim = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {
                if (entries_[i].Priority < entries_[victim].Priority) { victim = i; }
            }
            if (entries_[victim].Priority >= priority) { return false; }
            entries_[victim] = Entry{ key, priority };
            return true;
        }
        entries_.push_back(Entry{ key, priority });
        return true;
    }

    /// <summary>读取键的保留优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">输出优先级。</param>
    /// <returns>存在返回 true。</returns>
    [[nodiscard]] bool Best(Int64 key, Int64& priority) const noexcept
    {
        for (const Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                priority = entry.Priority;
                return true;
            }
        }
        return false;
    }

    /// <summary>取得最高优先级键。</summary>
    /// <returns>键值；空表返回 0。</returns>
    [[nodiscard]] Int64 TopKey() const noexcept
    {
        if (entries_.empty()) { return 0; }
        SizeType best = 0;
        for (SizeType i = 1; i < entries_.size(); ++i)
        {
            if (entries_[i].Priority > entries_[best].Priority) { best = i; }
        }
        return entries_[best].Key;
    }

    /// <summary>删除键。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>删除成功返回 true。</returns>
    bool Remove(Int64 key)
    {
        for (SizeType i = 0; i < entries_.size(); ++i)
        {
            if (entries_[i].Key == key)
            {
                entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        entries_.clear();
        superseded_ = 0;
    }

private:
    /// <summary>条目。</summary>
    struct Entry final
    {
        /// <summary>键。</summary>
        Int64 Key;
        /// <summary>优先级。</summary>
        Int64 Priority;
    };
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>条目表。</summary>
    std::vector<Entry> entries_;
    /// <summary>覆盖计数。</summary>
    SizeType superseded_ = 0;
};
/// <summary>排名 Top-K 域的 RankingShadowBuffer：读写分离双缓冲。</summary>
class RankingShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit RankingShadowBuffer(SizeType capacity = 43u) noexcept
        : capacity_(capacity < 43u ? capacity : 43u) {}

    /// <summary>取得单侧容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得已发布侧元素数。</summary>
    /// <returns>发布数量。</returns>
    [[nodiscard]] SizeType FrontSize() const noexcept { return front_.size(); }

    /// <summary>取得待发布元素数。</summary>
    /// <returns>写入数量。</returns>
    [[nodiscard]] SizeType PendingSize() const noexcept { return back_.size(); }

    /// <summary>取得累计发布次数。</summary>
    /// <returns>提交计数。</returns>
    [[nodiscard]] SizeType Commits() const noexcept { return commits_; }

    /// <summary>向待发布侧追加元素。</summary>
    /// <param name="value">元素值。</param>
    /// <returns>容量未满返回 true。</returns>
    bool Write(Int64 value)
    {
        if (back_.size() >= capacity_) { return false; }
        back_.push_back(value);
        return true;
    }

    /// <summary>把待发布侧发布为读侧（交换双缓冲）。</summary>
    void Commit()
    {
        front_.swap(back_);
        back_.clear();
        ++commits_;
    }

    /// <summary>读取已发布侧元素。</summary>
    /// <param name="index">下标。</param>
    /// <returns>元素值；越界返回 0。</returns>
    [[nodiscard]] Int64 Read(SizeType index) const noexcept
    {
        return index < front_.size() ? front_[index] : 0;
    }

    /// <summary>清空两侧。</summary>
    void Clear() noexcept
    {
        front_.clear();
        back_.clear();
        commits_ = 0;
    }

private:
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>已发布侧。</summary>
    std::vector<Int64> front_;
    /// <summary>待发布侧。</summary>
    std::vector<Int64> back_;
    /// <summary>提交计数。</summary>
    SizeType commits_ = 0;
};
/// <summary>排名 Top-K 域的 RankingChunkSplitter：定长分块与余量处理。</summary>
class RankingChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit RankingChunkSplitter(SizeType chunkSize = 16) noexcept
        : chunkSize_(chunkSize > 0 ? chunkSize : 1) {}

    /// <summary>取得块大小。</summary>
    /// <returns>块大小。</returns>
    [[nodiscard]] SizeType ChunkSize() const noexcept { return chunkSize_; }

    /// <summary>计算序列的完整块数。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>完整块数。</returns>
    [[nodiscard]] SizeType FullChunks(SizeType length) const noexcept
    {
        return length / chunkSize_;
    }

    /// <summary>计算末尾余量大小。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>余量字节数。</returns>
    [[nodiscard]] SizeType Remainder(SizeType length) const noexcept
    {
        return length % chunkSize_;
    }

    /// <summary>把文本切分为定长块（余量并入最后一块）。</summary>
    /// <param name="text">输入文本。</param>
    /// <returns>块列表。</returns>
    [[nodiscard]] std::vector<String> Split(const String& text) const
    {
        std::vector<String> chunks;
        if (text.Length() > 43u) { return chunks; }
        for (SizeType i = 0; i < text.Length(); i += chunkSize_)
        {
            const SizeType take = (i + chunkSize_ <= text.Length())
                ? chunkSize_ : text.Length() - i;
            chunks.push_back(text.SubString(i, take));
        }
        return chunks;
    }

    /// <summary>按块编号提取指定块。</summary>
    /// <param name="text">输入文本。</param>
    /// <param name="index">块编号。</param>
    /// <returns>块内容；越界返回空串。</returns>
    [[nodiscard]] String ChunkAt(const String& text, SizeType index) const
    {
        const SizeType start = index * chunkSize_;
        if (start >= text.Length()) { return String(); }
        const SizeType take = (start + chunkSize_ <= text.Length())
            ? chunkSize_ : text.Length() - start;
        return text.SubString(start, take);
    }

    /// <summary>取得块数量。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>块数（含余量块）。</returns>
    [[nodiscard]] SizeType ChunkCount(SizeType length) const noexcept
    {
        return length == 0u ? 0u : (length + chunkSize_ - 1u) / chunkSize_;
    }

private:
    /// <summary>块大小。</summary>
    SizeType chunkSize_;
};
/// <summary>排名 Top-K 域的 RankingHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class RankingHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    RankingHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 43u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 43u) { return false; }
        leaves_[index] = Fingerprint(value);
        if (leafCount_ <= index) { leafCount_ = index + 1u; }
        built_ = false;
        return true;
    }

    /// <summary>取得叶子数。</summary>
    /// <returns>叶子数量。</returns>
    [[nodiscard]] SizeType LeafCount() const noexcept { return leafCount_; }

    /// <summary>取得树高（0 表示无叶子）。</summary>
    /// <returns>树高。</returns>
    [[nodiscard]] SizeType Height() const noexcept
    {
        SizeType height = 0;
        SizeType level = leafCount_;
        while (level > 1u) { level = (level + 1u) / 2u; ++height; }
        return height;
    }

    /// <summary>构建内部节点指纹。</summary>
    void Build()
    {
        SizeType level = leafCount_;
        SizeType offset = 0;
        SizeType source = 0;
        for (SizeType i = 0; i < level; ++i) { nodes_[offset + i] = leaves_[i]; }
        while (level > 1u)
        {
            const SizeType next = (level + 1u) / 2u;
            for (SizeType i = 0; i < next; ++i)
            {
                const UInt64 left = nodes_[offset + i * 2u];
                const UInt64 right = (i * 2u + 1u < level)
                    ? nodes_[offset + i * 2u + 1u] : left;
                nodes_[offset + level + i] = Mix(left, right);
            }
            offset += level;
            level = next;
        }
        root_ = level == 0u ? 0u : nodes_[offset];
        built_ = true;
    }

    /// <summary>取得根指纹（未构建时先构建）。</summary>
    /// <returns>根指纹值。</returns>
    [[nodiscard]] UInt64 Root()
    {
        if (!built_) { Build(); }
        return root_;
    }

    /// <summary>取得指定叶子的指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <returns>指纹值；越界返回 0。</returns>
    [[nodiscard]] UInt64 LeafHash(SizeType index) const noexcept
    {
        return index < 43u ? leaves_[index] : 0u;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        leafCount_ = 0;
        root_ = 0;
        built_ = false;
    }

private:
    /// <summary>计算 64 位 FNV-1a 指纹。</summary>
    /// <param name="value">整数值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 value) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(value >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>混合两个子节点指纹。</summary>
    /// <param name="left">左指纹。</param>
    /// <param name="right">右指纹。</param>
    /// <returns>父指纹。</returns>
    [[nodiscard]] static UInt64 Mix(UInt64 left, UInt64 right) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(left >> (i * 8));
            hash *= 1099511628211ULL;
        }
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(right >> (i * 8));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>叶子指纹。</summary>
    UInt64 leaves_[43] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[43 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 233：Drift · 漂移方差监测
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0233
{
/// <summary>漂移方差监测 域的 DriftBatchAggregator：按条数预算聚批。</summary>
class DriftBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit DriftBatchAggregator(SizeType batchSize = 46u) noexcept
        : batchSize_(batchSize < 46u ? batchSize : 46u) {}

    /// <summary>取得单批上限。</summary>
    /// <returns>批大小。</returns>
    [[nodiscard]] SizeType BatchSize() const noexcept { return batchSize_; }

    /// <summary>取得待发送条数。</summary>
    /// <returns>缓冲中的条数。</returns>
    [[nodiscard]] SizeType Pending() const noexcept { return pending_.size(); }

    /// <summary>取得累计完成的批数。</summary>
    /// <returns>已取出的批数。</returns>
    [[nodiscard]] SizeType Batches() const noexcept { return batches_; }

    /// <summary>加入一条负载；超出批预算返回 false。</summary>
    /// <param name="payload">负载数值。</param>
    /// <returns>加入成功返回 true。</returns>
    bool Add(Int64 payload)
    {
        if (pending_.size() >= batchSize_) { return false; }
        pending_.push_back(payload);
        ++accepted_;
        return true;
    }

    /// <summary>缓冲满时取出整批，否则返回空批。</summary>
    /// <returns>整批负载数组；未满时为空。</returns>
    [[nodiscard]] std::vector<Int64> TakeIfFull()
    {
        if (pending_.size() < batchSize_) { return {}; }
        return Take();
    }

    /// <summary>取出当前缓冲作为一批（可为部分批）。</summary>
    /// <returns>批内负载数组。</returns>
    [[nodiscard]] std::vector<Int64> Take()
    {
        std::vector<Int64> batch;
        batch.swap(pending_);
        if (!batch.empty()) { ++batches_; }
        return batch;
    }

    /// <summary>取得累计接受条数。</summary>
    /// <returns>总条数。</returns>
    [[nodiscard]] SizeType Accepted() const noexcept { return accepted_; }

    /// <summary>清空缓冲并重置统计。</summary>
    void Reset() noexcept
    {
        pending_.clear();
        batches_ = 0;
        accepted_ = 0;
    }

private:
    /// <summary>单批上限。</summary>
    SizeType batchSize_;
    /// <summary>待发送缓冲。</summary>
    std::vector<Int64> pending_;
    /// <summary>完成批数。</summary>
    SizeType batches_ = 0;
    /// <summary>累计接受条数。</summary>
    SizeType accepted_ = 0;
};
/// <summary>漂移方差监测 域的 DriftDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class DriftDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit DriftDedupWindow(SizeType capacity = 46u) noexcept
        : capacity_(capacity < 46u ? capacity : 46u) {}

    /// <summary>取得窗口容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得窗口内键数。</summary>
    /// <returns>键数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得判定为重复的次数。</summary>
    /// <returns>重复计数。</returns>
    [[nodiscard]] SizeType Duplicates() const noexcept { return duplicates_; }

    /// <summary>取得窗口接受的唯一键次数。</summary>
    /// <returns>唯一计数。</returns>
    [[nodiscard]] SizeType Uniques() const noexcept { return uniques_; }

    /// <summary>判断键在窗口内是否首次出现并记录。</summary>
    /// <param name="key">键值。</param>
    /// <returns>首次出现返回 true；重复返回 false。</returns>
    /// <remarks>用 64 位指纹表做 O(1) 成员判定，环形缓冲维护淘汰顺序。</remarks>
    bool Seen(Int64 key)
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < tableSize_; ++probe)
        {
            const SizeType slot =
                static_cast<SizeType>((fingerprint + static_cast<UInt64>(probe)) &
                                      (tableSize_ - 1u));
            if (!occupied_[slot])
            {
                Insert(key, fingerprint, slot);
                ++uniques_;
                return true;
            }
            if (fingerprints_[slot] == fingerprint &&
                ring_[ringIndex_[slot]] == key)
            {
                ++duplicates_;
                return false;
            }
        }
        return false;
    }

    /// <summary>清空窗口与统计。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < tableSize_; ++i) { occupied_[i] = 0; }
        head_ = 0;
        count_ = 0;
        duplicates_ = 0;
        uniques_ = 0;
    }

private:
    /// <summary>计算键的 64 位 FNV-1a 指纹。</summary>
    /// <param name="key">键值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>把新键写入环形缓冲并在指纹表中登记。</summary>
    /// <param name="key">键值。</param>
    /// <param name="fingerprint">键指纹。</param>
    /// <param name="slot">指纹表空闲槽位。</param>
    void Insert(Int64 key, UInt64 fingerprint, SizeType slot)
    {
        SizeType ringSlot = 0;
        if (count_ < capacity_)
        {
            ringSlot = (head_ + count_) % capacity_;
            ++count_;
        }
        else
        {
            // 淘汰最旧键：先释放它的指纹槽，再复用环形槽位。
            ringSlot = head_;
            const SizeType oldSlot = slotOfRing_[ringSlot];
            occupied_[oldSlot] = 0;
            head_ = (head_ + 1u) % capacity_;
        }
        ring_[ringSlot] = key;
        occupied_[slot] = 1;
        fingerprints_[slot] = fingerprint;
        ringIndex_[slot] = ringSlot;
        slotOfRing_[ringSlot] = slot;
    }

    /// <summary>窗口容量。</summary>
    SizeType capacity_;
    /// <summary>环形键缓冲。</summary>
    std::vector<Int64> ring_ =
        std::vector<Int64>(static_cast<SizeType>(46u < 4096u ? 46u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(46u < 4096u ? 46u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>漂移方差监测 域的 DriftPercentileTracker：定宽直方图近似分位数。</summary>
class DriftPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 46)。</summary>
    DriftPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 46; }

    /// <summary>取得已统计样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return total_; }

    /// <summary>取得溢出样本数（值超出值域）。</summary>
    /// <returns>溢出计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return overflow_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">非负样本值。</param>
    void Add(Int64 value)
    {
        // 负值经补码转换后必然大于等于值域上界，与溢出共用一条无符号比较。
        const UInt64 normalized = static_cast<UInt64>(value);
        if (normalized >= static_cast<UInt64>(46))
        {
            ++overflow_;
            ++total_;
            return;
        }
        ++buckets_[static_cast<SizeType>(value)];
        ++total_;
    }

    /// <summary>取近似分位数：返回累积计数达到 p 的最小桶下标。</summary>
    /// <param name="percent">0..100 的百分位。</param>
    /// <returns>桶下标；无样本返回 -1。</returns>
    [[nodiscard]] Int64 Percentile(SizeType percent) const
    {
        if (total_ == 0 || percent > 100u) { return -1; }
        const SizeType target = (total_ * percent + 99u) / 100u;
        SizeType cumulative = 0;
        for (SizeType i = 0; i < static_cast<SizeType>(46); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(46) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(46) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(46); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[46] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>漂移方差监测 域的 DriftLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class DriftLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（46 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    DriftLeakyBucket(SizeType capacity = 46u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 46u ? capacity : 46u)),
          leak_(leakPerTick > 0 ? leakPerTick : 1) {}

    /// <summary>取得当前水位。</summary>
    /// <returns>水位值。</returns>
    [[nodiscard]] Int64 Level() const noexcept { return level_; }

    /// <summary>取得桶容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] Int64 Capacity() const noexcept { return capacity_; }

    /// <summary>尝试取水；水位不足时拒绝。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>成功扣减返回 true。</returns>
    bool TryConsume(Int64 amount)
    {
        if (amount < 0 || level_ < amount) { return false; }
        level_ -= amount;
        ++consumed_;
        return true;
    }

    /// <summary>推进入水并滴漏。</summary>
    /// <param name="inflow">本次入水量。</param>
    /// <param name="ticks">经过的滴漏步数。</param>
    void Tick(Int64 inflow, Int64 ticks = 1)
    {
        Int64 leaked = leak_ * (ticks > 0 ? ticks : 1);
        level_ += inflow;
        if (level_ > capacity_) { level_ = capacity_; ++dropped_; }
        level_ -= leaked;
        if (level_ < 0) { level_ = 0; }
    }

    /// <summary>取得溢出丢弃量。</summary>
    /// <returns>丢弃计数。</returns>
    [[nodiscard]] Int64 Dropped() const noexcept { return dropped_; }

    /// <summary>取得累计取水量。</summary>
    /// <returns>取水计数。</returns>
    [[nodiscard]] Int64 Consumed() const noexcept { return consumed_; }

    /// <summary>清空水位与统计。</summary>
    void Reset() noexcept
    {
        level_ = 0;
        dropped_ = 0;
        consumed_ = 0;
    }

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
};
/// <summary>漂移方差监测 域的 DriftWeightedRoundRobin：加权轮询选择器。</summary>
class DriftWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    DriftWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 46u) { return false; }
        candidates_.push_back(Candidate{ weight, weight });
        total_ += weight;
        return true;
    }

    /// <summary>取得候选数量。</summary>
    /// <returns>候选个数。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return candidates_.size(); }

    /// <summary>取得总权重。</summary>
    /// <returns>权重和。</returns>
    [[nodiscard]] SizeType TotalWeight() const noexcept { return total_; }

    /// <summary>按加权轮询选取候选下标（平滑权重递减算法）。</summary>
    /// <returns>候选下标；无候选返回 -1。</returns>
    [[nodiscard]] Int32 Pick()
    {
        if (candidates_.empty()) { return -1; }
        SizeType best = 0;
        for (SizeType i = 0; i < candidates_.size(); ++i)
        {
            candidates_[i].Current += candidates_[i].Weight;
            if (candidates_[i].Current > candidates_[best].Current) { best = i; }
        }
        candidates_[best].Current -= total_;
        ++picks_;
        return static_cast<Int32>(best);
    }

    /// <summary>取得累计选取次数。</summary>
    /// <returns>选取计数。</returns>
    [[nodiscard]] SizeType Picks() const noexcept { return picks_; }

    /// <summary>清空候选。</summary>
    void Clear() noexcept
    {
        candidates_.clear();
        total_ = 0;
        picks_ = 0;
    }

private:
    /// <summary>候选条目。</summary>
    struct Candidate final
    {
        /// <summary>静态权重。</summary>
        SizeType Weight;
        /// <summary>平滑当前权重。</summary>
        SizeType Current;
    };
    /// <summary>候选列表。</summary>
    std::vector<Candidate> candidates_;
    /// <summary>总权重。</summary>
    SizeType total_ = 0;
    /// <summary>选取计数。</summary>
    SizeType picks_ = 0;
};
/// <summary>漂移方差监测 域的 DriftRingJournal：带序号的环形追加日志。</summary>
class DriftRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit DriftRingJournal(SizeType capacity = 46u) noexcept
        : capacity_(capacity < 46u ? capacity : 46u) {}

    /// <summary>取得槽数。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得最新序号（从 1 开始，0 表示空日志）。</summary>
    /// <returns>最新序号。</returns>
    [[nodiscard]] UInt64 LatestSeq() const noexcept { return latest_; }

    /// <summary>取得被覆盖的条目数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Overwritten() const noexcept { return overwritten_; }

    /// <summary>追加一条记录并返回其序号。</summary>
    /// <param name="payload">记录负载。</param>
    /// <returns>新序号。</returns>
    UInt64 Append(Int64 payload)
    {
        ++latest_;
        const SizeType slot = static_cast<SizeType>((latest_ - 1u) % capacity_);
        if (filled_ == capacity_) { ++overwritten_; }
        else { ++filled_; }
        slots_[slot] = payload;
        return latest_;
    }

    /// <summary>按序号读取记录。</summary>
    /// <param name="seq">条目序号。</param>
    /// <param name="output">输出负载。</param>
    /// <returns>序号仍在窗口内返回 true。</returns>
    [[nodiscard]] bool At(UInt64 seq, Int64& output) const
    {
        if (seq == 0 || seq > latest_ || latest_ - seq >= capacity_)
        {
            return false;
        }
        const SizeType slot = static_cast<SizeType>((seq - 1u) % capacity_);
        output = slots_[slot];
        return true;
    }

    /// <summary>清空日志。</summary>
    void Clear() noexcept
    {
        latest_ = 0;
        filled_ = 0;
        overwritten_ = 0;
    }

private:
    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>环形槽数据。</summary>
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(46u < 4096u ? 46u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>漂移方差监测 域的 DriftDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class DriftDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    DriftDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 46）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 46u) { return false; }
        Int64 previous = 0;
        for (Int64 value : values)
        {
            const Int64 delta = value - previous;
            previous = value;
            const UInt64 zigzag = static_cast<UInt64>((delta << 1) ^ (delta >> 63));
            UInt64 rest = zigzag;
            while (rest >= 0x80u)
            {
                output.push_back(static_cast<UInt8>((rest & 0x7Fu) | 0x80u));
                rest >>= 7;
            }
            output.push_back(static_cast<UInt8>(rest));
        }
        return true;
    }

    /// <summary>从字节流解码回整数序列。</summary>
    /// <param name="bytes">编码字节流。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] bool Decode(const std::vector<UInt8>& bytes,
                              std::vector<Int64>& output) const
    {
        output.clear();
        Int64 previous = 0;
        SizeType i = 0;
        while (i < bytes.size())
        {
            UInt64 zigzag = 0;
            int shift = 0;
            while (i < bytes.size())
            {
                const UInt8 byte = bytes[i++];
                zigzag |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { break; }
                shift += 7;
                if (shift > 63) { return false; }
            }
            const Int64 delta = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1u) + 1u));
            previous += delta;
            output.push_back(previous);
        }
        return true;
    }

    /// <summary>记录一次编码的字节长度（供统计用）。</summary>
    /// <param name="bytes">编码结果长度。</param>
    void NoteEncoded(SizeType bytes) noexcept { lastBytes_ = bytes; }

    /// <summary>取得编码上限。</summary>
    /// <returns>序列长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 46u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>漂移方差监测 域的 DriftBitPacker：定宽位打包与解包。</summary>
class DriftBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    DriftBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 46u; }

    /// <summary>计算容纳 maxValue 所需位宽。</summary>
    /// <param name="maxValue">最大非负值。</param>
    /// <returns>位宽（0 值至少 1 位）。</returns>
    [[nodiscard]] static SizeType BitsFor(UInt32 maxValue) noexcept
    {
        SizeType bits = 1;
        while (maxValue > 1u) { maxValue >>= 1; ++bits; }
        return bits;
    }

    /// <summary>按固定位宽把无符号序列打包为字节流。</summary>
    /// <param name="values">输入值序列。</param>
    /// <param name="bits">位宽（1..32）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>打包成功返回 true。</returns>
    [[nodiscard]] static bool Pack(const std::vector<UInt32>& values, SizeType bits,
                                   std::vector<UInt8>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || values.size() > 46u) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        for (UInt32 value : values)
        {
            accumulator |= static_cast<UInt64>(value) << used;
            used += bits;
            while (used >= 8u)
            {
                output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                accumulator >>= 8;
                used -= 8u;
            }
        }
        if (used > 0u) { output.push_back(static_cast<UInt8>(accumulator & 0xFFu)); }
        return true;
    }

    /// <summary>按固定位宽从字节流解包出序列。</summary>
    /// <param name="bytes">打包字节流。</param>
    /// <param name="count">期望元素个数。</param>
    /// <param name="bits">位宽。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解包成功返回 true。</returns>
    [[nodiscard]] static bool Unpack(const std::vector<UInt8>& bytes, SizeType count,
                                     SizeType bits, std::vector<UInt32>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || count > 46u) { return false; }
        const SizeType need = (count * bits + 7u) / 8u;
        if (bytes.size() < need) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        SizeType index = 0;
        for (UInt8 byte : bytes)
        {
            accumulator |= static_cast<UInt64>(byte) << used;
            used += 8u;
            while (used >= bits && index < count)
            {
                const UInt64 mask = bits >= 64u ? ~0ULL : ((1ULL << bits) - 1u);
                output.push_back(static_cast<UInt32>(accumulator & mask));
                accumulator >>= bits;
                used -= bits;
                ++index;
            }
        }
        return index == count;
    }
};
/// <summary>漂移方差监测 域的 DriftRunLengthCodec：字节游程编码与解码。</summary>
class DriftRunLengthCodec final
{
public:
    /// <summary>游程条目。</summary>
    struct Run final
    {
        /// <summary>字节值。</summary>
        UInt8 Value = 0;
        /// <summary>重复次数（1..255）。</summary>
        SizeType Count = 0;
    };

    /// <summary>构造编解码器。</summary>
    DriftRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 46u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 46u) { return false; }
        SizeType i = 0;
        while (i < data.size())
        {
            const UInt8 value = data[i];
            SizeType count = 1;
            while (i + count < data.size() && data[i + count] == value && count < 255u)
            {
                ++count;
            }
            runs.push_back(Run{ value, count });
            i += count;
        }
        return true;
    }

    /// <summary>从游程列表还原字节序列。</summary>
    /// <param name="runs">游程列表。</param>
    /// <param name="output">输出字节。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] static bool Decode(const std::vector<Run>& runs,
                                     std::vector<UInt8>& output)
    {
        output.clear();
        for (const Run& run : runs)
        {
            if (run.Count == 0 || run.Count > 255u) { return false; }
            output.insert(output.end(), run.Count, run.Value);
        }
        return output.size() <= 46u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>漂移方差监测 域的 DriftTopKSelector：有界 Top-K 大顶堆。</summary>
class DriftTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 46）。</param>
    explicit DriftTopKSelector(SizeType k = 8) noexcept
        : k_(k < 46u ? k : 46u) {}

    /// <summary>取得 K 值。</summary>
    /// <returns>保留条数。</returns>
    [[nodiscard]] SizeType K() const noexcept { return k_; }

    /// <summary>取得已加入样本数。</summary>
    /// <returns>样本总数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Push(Int64 value)
    {
        ++total_;
        if (heap_.size() < k_)
        {
            heap_.push_back(value);
            SiftUp(heap_.size() - 1u);
            return;
        }
        if (heap_.empty() || value <= heap_[0]) { return; }
        heap_[0] = value;
        SiftDown(0);
    }

    /// <summary>取得当前 Top-K（未排序，堆序）。</summary>
    /// <returns>样本数组。</returns>
    [[nodiscard]] const std::vector<Int64>& Items() const noexcept { return heap_; }

    /// <summary>取得当前最小门槛值（堆顶）。</summary>
    /// <returns>门槛值；无样本返回 0。</returns>
    [[nodiscard]] Int64 Threshold() const noexcept
    {
        return heap_.empty() ? 0 : heap_[0];
    }

    /// <summary>清空样本。</summary>
    void Reset() noexcept
    {
        heap_.clear();
        total_ = 0;
    }

private:
    /// <summary>上浮调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftUp(SizeType index)
    {
        while (index > 0u)
        {
            const SizeType parent = (index - 1u) / 2u;
            if (heap_[parent] <= heap_[index]) { break; }
            std::swap(heap_[parent], heap_[index]);
            index = parent;
        }
    }

    /// <summary>下沉调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftDown(SizeType index)
    {
        for (;;)
        {
            const SizeType left = index * 2u + 1u;
            const SizeType right = left + 1u;
            SizeType smallest = index;
            if (left < heap_.size() && heap_[left] < heap_[smallest]) { smallest = left; }
            if (right < heap_.size() && heap_[right] < heap_[smallest]) { smallest = right; }
            if (smallest == index) { break; }
            std::swap(heap_[smallest], heap_[index]);
            index = smallest;
        }
    }

    /// <summary>保留条数。</summary>
    SizeType k_;
    /// <summary>小顶堆（堆顶为当前第 K 大）。</summary>
    std::vector<Int64> heap_;
    /// <summary>样本总数。</summary>
    SizeType total_ = 0;
};
/// <summary>漂移方差监测 域的 DriftMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class DriftMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    DriftMovingVariance() noexcept = default;

    /// <summary>取得样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得当前均值。</summary>
    /// <returns>均值；无样本为 0。</returns>
    [[nodiscard]] Float64 Mean() const noexcept
    {
        return count_ == 0u ? 0.0 : sum_ / static_cast<Float64>(count_);
    }

    /// <summary>取得样本方差（无偏，n-1）。</summary>
    /// <returns>方差；样本数不足 2 时为 0。</returns>
    [[nodiscard]] Float64 Variance() const noexcept
    {
        if (count_ < 2u) { return 0.0; }
        const Float64 count = static_cast<Float64>(count_);
        const Float64 mean = sum_ / count;
        const Float64 total = sumSq_ - count * mean * mean;
        const Float64 value = total / (count - 1.0);
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>取得总体方差（n）。</summary>
    /// <returns>方差。</returns>
    [[nodiscard]] Float64 PopulationVariance() const noexcept
    {
        if (count_ == 0u) { return 0.0; }
        const Float64 mean = sum_ / static_cast<Float64>(count_);
        const Float64 value = sumSq_ / static_cast<Float64>(count_) - mean * mean;
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>加入一个样本（单遍累加，无逐样本依赖链）。</summary>
    /// <param name="value">样本值。</param>
    void Push(Float64 value)
    {
        sum_ += value;
        sumSq_ += value * value;
        ++count_;
    }

    /// <summary>合并另一个统计器。</summary>
    /// <param name="other">另一统计器。</param>
    void Merge(const DriftMovingVariance& other)
    {
        sum_ += other.sum_;
        sumSq_ += other.sumSq_;
        count_ += other.count_;
    }

    /// <summary>清空统计。</summary>
    void Reset() noexcept
    {
        sum_ = 0.0;
        sumSq_ = 0.0;
        count_ = 0;
    }

private:
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
    /// <summary>样本和。</summary>
    Float64 sum_ = 0.0;
    /// <summary>样本平方和。</summary>
    Float64 sumSq_ = 0.0;
};
/// <summary>漂移方差监测 域的 DriftExponentialSmoother：指数加权滑动平均。</summary>
class DriftExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit DriftExponentialSmoother(Float64 alpha = 0.5) noexcept
        : alpha_(alpha > 0.0 && alpha <= 1.0 ? alpha : 0.5) {}

    /// <summary>取得平滑系数。</summary>
    /// <returns>系数值。</returns>
    [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

    /// <summary>取得当前平滑值。</summary>
    /// <returns>平滑值；未初始化为 0。</returns>
    [[nodiscard]] Float64 Value() const noexcept { return value_; }

    /// <summary>判断是否已有样本。</summary>
    /// <returns>已喂入样本返回 true。</returns>
    [[nodiscard]] bool HasValue() const noexcept { return primed_; }

    /// <summary>取得累计喂入样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>喂入一个新样本。</summary>
    /// <param name="sample">样本值。</param>
    void Push(Float64 sample)
    {
        if (!primed_)
        {
            value_ = sample;
            primed_ = true;
        }
        else
        {
            value_ = alpha_ * sample + (1.0 - alpha_) * value_;
        }
        ++count_;
    }

    /// <summary>重置并指定种子值。</summary>
    /// <param name="seed">初始平滑值。</param>
    void Reset(Float64 seed = 0.0) noexcept
    {
        value_ = seed;
        primed_ = seed != 0.0;
        count_ = 0;
    }

    /// <summary>取得平滑上限（与 46 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 46u; }

private:
    /// <summary>平滑系数。</summary>
    Float64 alpha_;
    /// <summary>当前平滑值。</summary>
    Float64 value_ = 0.0;
    /// <summary>是否已初始化。</summary>
    bool primed_ = false;
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
};
/// <summary>漂移方差监测 域的 DriftHistogramBuckets：等距分桶直方图。</summary>
class DriftHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    DriftHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(46))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(46);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 46u; }

    /// <summary>取得桶宽。</summary>
    /// <returns>每桶宽度。</returns>
    [[nodiscard]] Float64 Width() const noexcept { return width_; }

    /// <summary>取得下界。</summary>
    /// <returns>下界。</returns>
    [[nodiscard]] Float64 Lower() const noexcept { return lower_; }

    /// <summary>取得落入桶内的样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType InnerCount() const noexcept { return inner_; }

    /// <summary>取得低于下界的样本数。</summary>
    /// <returns>下溢计数。</returns>
    [[nodiscard]] SizeType Underflow() const noexcept { return under_; }

    /// <summary>取得高于上界的样本数。</summary>
    /// <returns>上溢计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return over_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Add(Float64 value)
    {
        if (value < lower_) { ++under_; return; }
        if (value >= upper_) { ++over_; return; }
        SizeType index = static_cast<SizeType>((value - lower_) / width_);
        if (index >= 46u) { index = 46u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 46u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 46u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 46u; ++i) { buckets_[i] = 0; }
        inner_ = 0;
        under_ = 0;
        over_ = 0;
    }

private:
    /// <summary>下界。</summary>
    Float64 lower_;
    /// <summary>上界。</summary>
    Float64 upper_;
    /// <summary>桶宽。</summary>
    Float64 width_ = 1.0;
    /// <summary>桶计数。</summary>
    SizeType buckets_[46] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>漂移方差监测 域的 DriftUniqueCounter：基于指纹表的近似去重计数。</summary>
class DriftUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 46）。</param>
    explicit DriftUniqueCounter(SizeType capacity = 46u) noexcept
        : capacity_(capacity < 46u ? capacity : 46u) {}

    /// <summary>取得去重结果。</summary>
    /// <returns>唯一指纹数。</returns>
    [[nodiscard]] SizeType Unique() const noexcept { return unique_; }

    /// <summary>取得喂入总数。</summary>
    /// <returns>喂入计数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>取得指纹槽数。</summary>
    /// <returns>容量。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>判断是否已饱和（无法再登记新指纹）。</summary>
    /// <returns>饱和返回 true。</returns>
    [[nodiscard]] bool Saturated() const noexcept { return saturated_; }

    /// <summary>喂入一个键，按 64 位指纹登记。</summary>
    /// <param name="key">整数键。</param>
    void Add(Int64 key)
    {
        ++total_;
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (slots_[slot] == fingerprint) { return; }
            if (!used_[slot])
            {
                used_[slot] = true;
                slots_[slot] = fingerprint;
                ++unique_;
                if (unique_ == capacity_) { saturated_ = true; }
                return;
            }
        }
        saturated_ = true;
    }

    /// <summary>判断键的指纹是否已登记。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>已登记返回 true。</returns>
    [[nodiscard]] bool Contains(Int64 key) const noexcept
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (!used_[slot]) { return false; }
            if (slots_[slot] == fingerprint) { return true; }
        }
        return false;
    }

    /// <summary>清空指纹表。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < capacity_; ++i) { used_[i] = false; }
        unique_ = 0;
        total_ = 0;
        saturated_ = false;
    }

private:
    /// <summary>计算键的 FNV-1a 64 位指纹。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>指纹值。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>指纹槽。</summary>
    std::vector<UInt64> slots_ = std::vector<UInt64>(46u < 4096u ? 46u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(46u < 4096u ? 46u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>漂移方差监测 域的 DriftLeaseManager：时间片租约授予与回收。</summary>
class DriftLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 46）。</param>
    explicit DriftLeaseManager(SizeType maxActive = 46u) noexcept
        : maxActive_(maxActive < 46u ? maxActive : 46u) {}

    /// <summary>取得最大并发租约数。</summary>
    /// <returns>上限值。</returns>
    [[nodiscard]] SizeType MaxActive() const noexcept { return maxActive_; }

    /// <summary>取得当前活跃租约数。</summary>
    /// <returns>活跃数量。</returns>
    [[nodiscard]] SizeType Active() const noexcept { return leases_.size(); }

    /// <summary>取得累计过期租约数。</summary>
    /// <returns>过期计数。</returns>
    [[nodiscard]] SizeType Expired() const noexcept { return expired_; }

    /// <summary>授予租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="ttl">存活时长（tick 数）。</param>
    /// <returns>授予成功返回 true。</returns>
    bool Grant(Int64 holder, Int64 ttl)
    {
        if (ttl <= 0 || leases_.size() >= maxActive_) { return false; }
        leases_.push_back(Lease{ holder, ttl });
        ++granted_;
        return true;
    }

    /// <summary>续租指定持有者的全部租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="extra">续期时长。</param>
    /// <returns>至少续约一条返回 true。</returns>
    bool Renew(Int64 holder, Int64 extra)
    {
        bool renewed = false;
        for (Lease& lease : leases_)
        {
            if (lease.Holder == holder)
            {
                lease.Ticks += extra;
                renewed = true;
            }
        }
        return renewed;
    }

    /// <summary>推进一个时间片，回收到期租约。</summary>
    void Tick()
    {
        SizeType write = 0;
        for (SizeType i = 0; i < leases_.size(); ++i)
        {
            if (leases_[i].Ticks > 1) { leases_[i].Ticks -= 1; }
            else { ++expired_; continue; }
            leases_[write++] = leases_[i];
        }
        leases_.resize(write);
    }

    /// <summary>判断持有者是否持有活跃租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <returns>持有返回 true。</returns>
    [[nodiscard]] bool Holds(Int64 holder) const noexcept
    {
        for (const Lease& lease : leases_)
        {
            if (lease.Holder == holder) { return true; }
        }
        return false;
    }

    /// <summary>取得累计授予次数。</summary>
    /// <returns>授予计数。</returns>
    [[nodiscard]] SizeType Granted() const noexcept { return granted_; }

    /// <summary>清空租约。</summary>
    void Clear() noexcept
    {
        leases_.clear();
        expired_ = 0;
        granted_ = 0;
    }

private:
    /// <summary>租约条目。</summary>
    struct Lease final
    {
        /// <summary>持有者编号。</summary>
        Int64 Holder;
        /// <summary>剩余存活时长。</summary>
        Int64 Ticks;
    };
    /// <summary>最大并发数。</summary>
    SizeType maxActive_;
    /// <summary>活跃租约。</summary>
    std::vector<Lease> leases_;
    /// <summary>过期计数。</summary>
    SizeType expired_ = 0;
    /// <summary>授予计数。</summary>
    SizeType granted_ = 0;
};
/// <summary>漂移方差监测 域的 DriftQuotaTracker：周期配额窗口。</summary>
class DriftQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    DriftQuotaTracker(Int64 quota = 46, Int64 windowTicks = 100) noexcept
        : quota_(quota), window_(windowTicks > 0 ? windowTicks : 1) {}

    /// <summary>取得配额上限。</summary>
    /// <returns>配额值。</returns>
    [[nodiscard]] Int64 Quota() const noexcept { return quota_; }

    /// <summary>取得窗口长度。</summary>
    /// <returns>窗口 tick 数。</returns>
    [[nodiscard]] Int64 Window() const noexcept { return window_; }

    /// <summary>取得本窗口已用量。</summary>
    /// <returns>已用量。</returns>
    [[nodiscard]] Int64 Used() const noexcept { return used_; }

    /// <summary>取得本窗口剩余量。</summary>
    /// <returns>剩余量。</returns>
    [[nodiscard]] Int64 Remaining() const noexcept
    {
        return used_ >= quota_ ? 0 : quota_ - used_;
    }

    /// <summary>取得历史窗口数。</summary>
    /// <returns>窗口轮转次数。</returns>
    [[nodiscard]] SizeType Windows() const noexcept { return windows_; }

    /// <summary>在当前窗口内消耗配额。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>配额足够返回 true。</returns>
    bool Consume(Int64 amount)
    {
        if (amount < 0 || used_ + amount > quota_) { return false; }
        used_ += amount;
        return true;
    }

    /// <summary>推进时间并在窗口滚动时重置配额。</summary>
    /// <param name="ticks">经过的 tick 数。</param>
    void Tick(Int64 ticks = 1)
    {
        if (ticks <= 0) { return; }
        elapsed_ += ticks;
        while (elapsed_ >= window_)
        {
            elapsed_ -= window_;
            used_ = 0;
            ++windows_;
        }
    }

    /// <summary>重置统计。</summary>
    void Reset() noexcept
    {
        used_ = 0;
        elapsed_ = 0;
        windows_ = 0;
    }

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
};
/// <summary>漂移方差监测 域的 DriftPriorityDeduper：按优先级保留的去重表。</summary>
class DriftPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit DriftPriorityDeduper(SizeType capacity = 46u) noexcept
        : capacity_(capacity < 46u ? capacity : 46u) {}

    /// <summary>取得条目数。</summary>
    /// <returns>条目数量。</returns>
    [[nodiscard]] SizeType Size() const noexcept { return entries_.size(); }

    /// <summary>取得容量。</summary>
    /// <returns>容量上限。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得被更高优先级覆盖的次数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Superseded() const noexcept { return superseded_; }

    /// <summary>登记键与优先级；同键只保留最高优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">优先级（越大越高）。</param>
    /// <returns>新键返回 true；被覆盖返回 false。</returns>
    bool Offer(Int64 key, Int64 priority)
    {
        for (Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                if (priority > entry.Priority)
                {
                    entry.Priority = priority;
                    ++superseded_;
                }
                return false;
            }
        }
        if (entries_.size() >= capacity_)
        {
            SizeType victim = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {
                if (entries_[i].Priority < entries_[victim].Priority) { victim = i; }
            }
            if (entries_[victim].Priority >= priority) { return false; }
            entries_[victim] = Entry{ key, priority };
            return true;
        }
        entries_.push_back(Entry{ key, priority });
        return true;
    }

    /// <summary>读取键的保留优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">输出优先级。</param>
    /// <returns>存在返回 true。</returns>
    [[nodiscard]] bool Best(Int64 key, Int64& priority) const noexcept
    {
        for (const Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                priority = entry.Priority;
                return true;
            }
        }
        return false;
    }

    /// <summary>取得最高优先级键。</summary>
    /// <returns>键值；空表返回 0。</returns>
    [[nodiscard]] Int64 TopKey() const noexcept
    {
        if (entries_.empty()) { return 0; }
        SizeType best = 0;
        for (SizeType i = 1; i < entries_.size(); ++i)
        {
            if (entries_[i].Priority > entries_[best].Priority) { best = i; }
        }
        return entries_[best].Key;
    }

    /// <summary>删除键。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>删除成功返回 true。</returns>
    bool Remove(Int64 key)
    {
        for (SizeType i = 0; i < entries_.size(); ++i)
        {
            if (entries_[i].Key == key)
            {
                entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        entries_.clear();
        superseded_ = 0;
    }

private:
    /// <summary>条目。</summary>
    struct Entry final
    {
        /// <summary>键。</summary>
        Int64 Key;
        /// <summary>优先级。</summary>
        Int64 Priority;
    };
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>条目表。</summary>
    std::vector<Entry> entries_;
    /// <summary>覆盖计数。</summary>
    SizeType superseded_ = 0;
};
/// <summary>漂移方差监测 域的 DriftShadowBuffer：读写分离双缓冲。</summary>
class DriftShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit DriftShadowBuffer(SizeType capacity = 46u) noexcept
        : capacity_(capacity < 46u ? capacity : 46u) {}

    /// <summary>取得单侧容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得已发布侧元素数。</summary>
    /// <returns>发布数量。</returns>
    [[nodiscard]] SizeType FrontSize() const noexcept { return front_.size(); }

    /// <summary>取得待发布元素数。</summary>
    /// <returns>写入数量。</returns>
    [[nodiscard]] SizeType PendingSize() const noexcept { return back_.size(); }

    /// <summary>取得累计发布次数。</summary>
    /// <returns>提交计数。</returns>
    [[nodiscard]] SizeType Commits() const noexcept { return commits_; }

    /// <summary>向待发布侧追加元素。</summary>
    /// <param name="value">元素值。</param>
    /// <returns>容量未满返回 true。</returns>
    bool Write(Int64 value)
    {
        if (back_.size() >= capacity_) { return false; }
        back_.push_back(value);
        return true;
    }

    /// <summary>把待发布侧发布为读侧（交换双缓冲）。</summary>
    void Commit()
    {
        front_.swap(back_);
        back_.clear();
        ++commits_;
    }

    /// <summary>读取已发布侧元素。</summary>
    /// <param name="index">下标。</param>
    /// <returns>元素值；越界返回 0。</returns>
    [[nodiscard]] Int64 Read(SizeType index) const noexcept
    {
        return index < front_.size() ? front_[index] : 0;
    }

    /// <summary>清空两侧。</summary>
    void Clear() noexcept
    {
        front_.clear();
        back_.clear();
        commits_ = 0;
    }

private:
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>已发布侧。</summary>
    std::vector<Int64> front_;
    /// <summary>待发布侧。</summary>
    std::vector<Int64> back_;
    /// <summary>提交计数。</summary>
    SizeType commits_ = 0;
};
/// <summary>漂移方差监测 域的 DriftChunkSplitter：定长分块与余量处理。</summary>
class DriftChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit DriftChunkSplitter(SizeType chunkSize = 16) noexcept
        : chunkSize_(chunkSize > 0 ? chunkSize : 1) {}

    /// <summary>取得块大小。</summary>
    /// <returns>块大小。</returns>
    [[nodiscard]] SizeType ChunkSize() const noexcept { return chunkSize_; }

    /// <summary>计算序列的完整块数。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>完整块数。</returns>
    [[nodiscard]] SizeType FullChunks(SizeType length) const noexcept
    {
        return length / chunkSize_;
    }

    /// <summary>计算末尾余量大小。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>余量字节数。</returns>
    [[nodiscard]] SizeType Remainder(SizeType length) const noexcept
    {
        return length % chunkSize_;
    }

    /// <summary>把文本切分为定长块（余量并入最后一块）。</summary>
    /// <param name="text">输入文本。</param>
    /// <returns>块列表。</returns>
    [[nodiscard]] std::vector<String> Split(const String& text) const
    {
        std::vector<String> chunks;
        if (text.Length() > 46u) { return chunks; }
        for (SizeType i = 0; i < text.Length(); i += chunkSize_)
        {
            const SizeType take = (i + chunkSize_ <= text.Length())
                ? chunkSize_ : text.Length() - i;
            chunks.push_back(text.SubString(i, take));
        }
        return chunks;
    }

    /// <summary>按块编号提取指定块。</summary>
    /// <param name="text">输入文本。</param>
    /// <param name="index">块编号。</param>
    /// <returns>块内容；越界返回空串。</returns>
    [[nodiscard]] String ChunkAt(const String& text, SizeType index) const
    {
        const SizeType start = index * chunkSize_;
        if (start >= text.Length()) { return String(); }
        const SizeType take = (start + chunkSize_ <= text.Length())
            ? chunkSize_ : text.Length() - start;
        return text.SubString(start, take);
    }

    /// <summary>取得块数量。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>块数（含余量块）。</returns>
    [[nodiscard]] SizeType ChunkCount(SizeType length) const noexcept
    {
        return length == 0u ? 0u : (length + chunkSize_ - 1u) / chunkSize_;
    }

private:
    /// <summary>块大小。</summary>
    SizeType chunkSize_;
};
/// <summary>漂移方差监测 域的 DriftHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class DriftHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    DriftHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 46u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 46u) { return false; }
        leaves_[index] = Fingerprint(value);
        if (leafCount_ <= index) { leafCount_ = index + 1u; }
        built_ = false;
        return true;
    }

    /// <summary>取得叶子数。</summary>
    /// <returns>叶子数量。</returns>
    [[nodiscard]] SizeType LeafCount() const noexcept { return leafCount_; }

    /// <summary>取得树高（0 表示无叶子）。</summary>
    /// <returns>树高。</returns>
    [[nodiscard]] SizeType Height() const noexcept
    {
        SizeType height = 0;
        SizeType level = leafCount_;
        while (level > 1u) { level = (level + 1u) / 2u; ++height; }
        return height;
    }

    /// <summary>构建内部节点指纹。</summary>
    void Build()
    {
        SizeType level = leafCount_;
        SizeType offset = 0;
        SizeType source = 0;
        for (SizeType i = 0; i < level; ++i) { nodes_[offset + i] = leaves_[i]; }
        while (level > 1u)
        {
            const SizeType next = (level + 1u) / 2u;
            for (SizeType i = 0; i < next; ++i)
            {
                const UInt64 left = nodes_[offset + i * 2u];
                const UInt64 right = (i * 2u + 1u < level)
                    ? nodes_[offset + i * 2u + 1u] : left;
                nodes_[offset + level + i] = Mix(left, right);
            }
            offset += level;
            level = next;
        }
        root_ = level == 0u ? 0u : nodes_[offset];
        built_ = true;
    }

    /// <summary>取得根指纹（未构建时先构建）。</summary>
    /// <returns>根指纹值。</returns>
    [[nodiscard]] UInt64 Root()
    {
        if (!built_) { Build(); }
        return root_;
    }

    /// <summary>取得指定叶子的指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <returns>指纹值；越界返回 0。</returns>
    [[nodiscard]] UInt64 LeafHash(SizeType index) const noexcept
    {
        return index < 46u ? leaves_[index] : 0u;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        leafCount_ = 0;
        root_ = 0;
        built_ = false;
    }

private:
    /// <summary>计算 64 位 FNV-1a 指纹。</summary>
    /// <param name="value">整数值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 value) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(value >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>混合两个子节点指纹。</summary>
    /// <param name="left">左指纹。</param>
    /// <param name="right">右指纹。</param>
    /// <returns>父指纹。</returns>
    [[nodiscard]] static UInt64 Mix(UInt64 left, UInt64 right) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(left >> (i * 8));
            hash *= 1099511628211ULL;
        }
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(right >> (i * 8));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>叶子指纹。</summary>
    UInt64 leaves_[46] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[46 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 234：Kalman · 轻量平滑滤波
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0234
{
/// <summary>轻量平滑滤波 域的 KalmanBatchAggregator：按条数预算聚批。</summary>
class KalmanBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit KalmanBatchAggregator(SizeType batchSize = 89u) noexcept
        : batchSize_(batchSize < 89u ? batchSize : 89u) {}

    /// <summary>取得单批上限。</summary>
    /// <returns>批大小。</returns>
    [[nodiscard]] SizeType BatchSize() const noexcept { return batchSize_; }

    /// <summary>取得待发送条数。</summary>
    /// <returns>缓冲中的条数。</returns>
    [[nodiscard]] SizeType Pending() const noexcept { return pending_.size(); }

    /// <summary>取得累计完成的批数。</summary>
    /// <returns>已取出的批数。</returns>
    [[nodiscard]] SizeType Batches() const noexcept { return batches_; }

    /// <summary>加入一条负载；超出批预算返回 false。</summary>
    /// <param name="payload">负载数值。</param>
    /// <returns>加入成功返回 true。</returns>
    bool Add(Int64 payload)
    {
        if (pending_.size() >= batchSize_) { return false; }
        pending_.push_back(payload);
        ++accepted_;
        return true;
    }

    /// <summary>缓冲满时取出整批，否则返回空批。</summary>
    /// <returns>整批负载数组；未满时为空。</returns>
    [[nodiscard]] std::vector<Int64> TakeIfFull()
    {
        if (pending_.size() < batchSize_) { return {}; }
        return Take();
    }

    /// <summary>取出当前缓冲作为一批（可为部分批）。</summary>
    /// <returns>批内负载数组。</returns>
    [[nodiscard]] std::vector<Int64> Take()
    {
        std::vector<Int64> batch;
        batch.swap(pending_);
        if (!batch.empty()) { ++batches_; }
        return batch;
    }

    /// <summary>取得累计接受条数。</summary>
    /// <returns>总条数。</returns>
    [[nodiscard]] SizeType Accepted() const noexcept { return accepted_; }

    /// <summary>清空缓冲并重置统计。</summary>
    void Reset() noexcept
    {
        pending_.clear();
        batches_ = 0;
        accepted_ = 0;
    }

private:
    /// <summary>单批上限。</summary>
    SizeType batchSize_;
    /// <summary>待发送缓冲。</summary>
    std::vector<Int64> pending_;
    /// <summary>完成批数。</summary>
    SizeType batches_ = 0;
    /// <summary>累计接受条数。</summary>
    SizeType accepted_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class KalmanDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit KalmanDedupWindow(SizeType capacity = 89u) noexcept
        : capacity_(capacity < 89u ? capacity : 89u) {}

    /// <summary>取得窗口容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得窗口内键数。</summary>
    /// <returns>键数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得判定为重复的次数。</summary>
    /// <returns>重复计数。</returns>
    [[nodiscard]] SizeType Duplicates() const noexcept { return duplicates_; }

    /// <summary>取得窗口接受的唯一键次数。</summary>
    /// <returns>唯一计数。</returns>
    [[nodiscard]] SizeType Uniques() const noexcept { return uniques_; }

    /// <summary>判断键在窗口内是否首次出现并记录。</summary>
    /// <param name="key">键值。</param>
    /// <returns>首次出现返回 true；重复返回 false。</returns>
    /// <remarks>用 64 位指纹表做 O(1) 成员判定，环形缓冲维护淘汰顺序。</remarks>
    bool Seen(Int64 key)
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < tableSize_; ++probe)
        {
            const SizeType slot =
                static_cast<SizeType>((fingerprint + static_cast<UInt64>(probe)) &
                                      (tableSize_ - 1u));
            if (!occupied_[slot])
            {
                Insert(key, fingerprint, slot);
                ++uniques_;
                return true;
            }
            if (fingerprints_[slot] == fingerprint &&
                ring_[ringIndex_[slot]] == key)
            {
                ++duplicates_;
                return false;
            }
        }
        return false;
    }

    /// <summary>清空窗口与统计。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < tableSize_; ++i) { occupied_[i] = 0; }
        head_ = 0;
        count_ = 0;
        duplicates_ = 0;
        uniques_ = 0;
    }

private:
    /// <summary>计算键的 64 位 FNV-1a 指纹。</summary>
    /// <param name="key">键值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>把新键写入环形缓冲并在指纹表中登记。</summary>
    /// <param name="key">键值。</param>
    /// <param name="fingerprint">键指纹。</param>
    /// <param name="slot">指纹表空闲槽位。</param>
    void Insert(Int64 key, UInt64 fingerprint, SizeType slot)
    {
        SizeType ringSlot = 0;
        if (count_ < capacity_)
        {
            ringSlot = (head_ + count_) % capacity_;
            ++count_;
        }
        else
        {
            // 淘汰最旧键：先释放它的指纹槽，再复用环形槽位。
            ringSlot = head_;
            const SizeType oldSlot = slotOfRing_[ringSlot];
            occupied_[oldSlot] = 0;
            head_ = (head_ + 1u) % capacity_;
        }
        ring_[ringSlot] = key;
        occupied_[slot] = 1;
        fingerprints_[slot] = fingerprint;
        ringIndex_[slot] = ringSlot;
        slotOfRing_[ringSlot] = slot;
    }

    /// <summary>窗口容量。</summary>
    SizeType capacity_;
    /// <summary>环形键缓冲。</summary>
    std::vector<Int64> ring_ =
        std::vector<Int64>(static_cast<SizeType>(89u < 4096u ? 89u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(89u < 4096u ? 89u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanPercentileTracker：定宽直方图近似分位数。</summary>
class KalmanPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 89)。</summary>
    KalmanPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 89; }

    /// <summary>取得已统计样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return total_; }

    /// <summary>取得溢出样本数（值超出值域）。</summary>
    /// <returns>溢出计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return overflow_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">非负样本值。</param>
    void Add(Int64 value)
    {
        // 负值经补码转换后必然大于等于值域上界，与溢出共用一条无符号比较。
        const UInt64 normalized = static_cast<UInt64>(value);
        if (normalized >= static_cast<UInt64>(89))
        {
            ++overflow_;
            ++total_;
            return;
        }
        ++buckets_[static_cast<SizeType>(value)];
        ++total_;
    }

    /// <summary>取近似分位数：返回累积计数达到 p 的最小桶下标。</summary>
    /// <param name="percent">0..100 的百分位。</param>
    /// <returns>桶下标；无样本返回 -1。</returns>
    [[nodiscard]] Int64 Percentile(SizeType percent) const
    {
        if (total_ == 0 || percent > 100u) { return -1; }
        const SizeType target = (total_ * percent + 99u) / 100u;
        SizeType cumulative = 0;
        for (SizeType i = 0; i < static_cast<SizeType>(89); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(89) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(89) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(89); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[89] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class KalmanLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（89 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    KalmanLeakyBucket(SizeType capacity = 89u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 89u ? capacity : 89u)),
          leak_(leakPerTick > 0 ? leakPerTick : 1) {}

    /// <summary>取得当前水位。</summary>
    /// <returns>水位值。</returns>
    [[nodiscard]] Int64 Level() const noexcept { return level_; }

    /// <summary>取得桶容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] Int64 Capacity() const noexcept { return capacity_; }

    /// <summary>尝试取水；水位不足时拒绝。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>成功扣减返回 true。</returns>
    bool TryConsume(Int64 amount)
    {
        if (amount < 0 || level_ < amount) { return false; }
        level_ -= amount;
        ++consumed_;
        return true;
    }

    /// <summary>推进入水并滴漏。</summary>
    /// <param name="inflow">本次入水量。</param>
    /// <param name="ticks">经过的滴漏步数。</param>
    void Tick(Int64 inflow, Int64 ticks = 1)
    {
        Int64 leaked = leak_ * (ticks > 0 ? ticks : 1);
        level_ += inflow;
        if (level_ > capacity_) { level_ = capacity_; ++dropped_; }
        level_ -= leaked;
        if (level_ < 0) { level_ = 0; }
    }

    /// <summary>取得溢出丢弃量。</summary>
    /// <returns>丢弃计数。</returns>
    [[nodiscard]] Int64 Dropped() const noexcept { return dropped_; }

    /// <summary>取得累计取水量。</summary>
    /// <returns>取水计数。</returns>
    [[nodiscard]] Int64 Consumed() const noexcept { return consumed_; }

    /// <summary>清空水位与统计。</summary>
    void Reset() noexcept
    {
        level_ = 0;
        dropped_ = 0;
        consumed_ = 0;
    }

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
};
/// <summary>轻量平滑滤波 域的 KalmanWeightedRoundRobin：加权轮询选择器。</summary>
class KalmanWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    KalmanWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 89u) { return false; }
        candidates_.push_back(Candidate{ weight, weight });
        total_ += weight;
        return true;
    }

    /// <summary>取得候选数量。</summary>
    /// <returns>候选个数。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return candidates_.size(); }

    /// <summary>取得总权重。</summary>
    /// <returns>权重和。</returns>
    [[nodiscard]] SizeType TotalWeight() const noexcept { return total_; }

    /// <summary>按加权轮询选取候选下标（平滑权重递减算法）。</summary>
    /// <returns>候选下标；无候选返回 -1。</returns>
    [[nodiscard]] Int32 Pick()
    {
        if (candidates_.empty()) { return -1; }
        SizeType best = 0;
        for (SizeType i = 0; i < candidates_.size(); ++i)
        {
            candidates_[i].Current += candidates_[i].Weight;
            if (candidates_[i].Current > candidates_[best].Current) { best = i; }
        }
        candidates_[best].Current -= total_;
        ++picks_;
        return static_cast<Int32>(best);
    }

    /// <summary>取得累计选取次数。</summary>
    /// <returns>选取计数。</returns>
    [[nodiscard]] SizeType Picks() const noexcept { return picks_; }

    /// <summary>清空候选。</summary>
    void Clear() noexcept
    {
        candidates_.clear();
        total_ = 0;
        picks_ = 0;
    }

private:
    /// <summary>候选条目。</summary>
    struct Candidate final
    {
        /// <summary>静态权重。</summary>
        SizeType Weight;
        /// <summary>平滑当前权重。</summary>
        SizeType Current;
    };
    /// <summary>候选列表。</summary>
    std::vector<Candidate> candidates_;
    /// <summary>总权重。</summary>
    SizeType total_ = 0;
    /// <summary>选取计数。</summary>
    SizeType picks_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanRingJournal：带序号的环形追加日志。</summary>
class KalmanRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit KalmanRingJournal(SizeType capacity = 89u) noexcept
        : capacity_(capacity < 89u ? capacity : 89u) {}

    /// <summary>取得槽数。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得最新序号（从 1 开始，0 表示空日志）。</summary>
    /// <returns>最新序号。</returns>
    [[nodiscard]] UInt64 LatestSeq() const noexcept { return latest_; }

    /// <summary>取得被覆盖的条目数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Overwritten() const noexcept { return overwritten_; }

    /// <summary>追加一条记录并返回其序号。</summary>
    /// <param name="payload">记录负载。</param>
    /// <returns>新序号。</returns>
    UInt64 Append(Int64 payload)
    {
        ++latest_;
        const SizeType slot = static_cast<SizeType>((latest_ - 1u) % capacity_);
        if (filled_ == capacity_) { ++overwritten_; }
        else { ++filled_; }
        slots_[slot] = payload;
        return latest_;
    }

    /// <summary>按序号读取记录。</summary>
    /// <param name="seq">条目序号。</param>
    /// <param name="output">输出负载。</param>
    /// <returns>序号仍在窗口内返回 true。</returns>
    [[nodiscard]] bool At(UInt64 seq, Int64& output) const
    {
        if (seq == 0 || seq > latest_ || latest_ - seq >= capacity_)
        {
            return false;
        }
        const SizeType slot = static_cast<SizeType>((seq - 1u) % capacity_);
        output = slots_[slot];
        return true;
    }

    /// <summary>清空日志。</summary>
    void Clear() noexcept
    {
        latest_ = 0;
        filled_ = 0;
        overwritten_ = 0;
    }

private:
    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>环形槽数据。</summary>
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(89u < 4096u ? 89u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class KalmanDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    KalmanDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 89）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 89u) { return false; }
        Int64 previous = 0;
        for (Int64 value : values)
        {
            const Int64 delta = value - previous;
            previous = value;
            const UInt64 zigzag = static_cast<UInt64>((delta << 1) ^ (delta >> 63));
            UInt64 rest = zigzag;
            while (rest >= 0x80u)
            {
                output.push_back(static_cast<UInt8>((rest & 0x7Fu) | 0x80u));
                rest >>= 7;
            }
            output.push_back(static_cast<UInt8>(rest));
        }
        return true;
    }

    /// <summary>从字节流解码回整数序列。</summary>
    /// <param name="bytes">编码字节流。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] bool Decode(const std::vector<UInt8>& bytes,
                              std::vector<Int64>& output) const
    {
        output.clear();
        Int64 previous = 0;
        SizeType i = 0;
        while (i < bytes.size())
        {
            UInt64 zigzag = 0;
            int shift = 0;
            while (i < bytes.size())
            {
                const UInt8 byte = bytes[i++];
                zigzag |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { break; }
                shift += 7;
                if (shift > 63) { return false; }
            }
            const Int64 delta = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1u) + 1u));
            previous += delta;
            output.push_back(previous);
        }
        return true;
    }

    /// <summary>记录一次编码的字节长度（供统计用）。</summary>
    /// <param name="bytes">编码结果长度。</param>
    void NoteEncoded(SizeType bytes) noexcept { lastBytes_ = bytes; }

    /// <summary>取得编码上限。</summary>
    /// <returns>序列长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 89u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanBitPacker：定宽位打包与解包。</summary>
class KalmanBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    KalmanBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 89u; }

    /// <summary>计算容纳 maxValue 所需位宽。</summary>
    /// <param name="maxValue">最大非负值。</param>
    /// <returns>位宽（0 值至少 1 位）。</returns>
    [[nodiscard]] static SizeType BitsFor(UInt32 maxValue) noexcept
    {
        SizeType bits = 1;
        while (maxValue > 1u) { maxValue >>= 1; ++bits; }
        return bits;
    }

    /// <summary>按固定位宽把无符号序列打包为字节流。</summary>
    /// <param name="values">输入值序列。</param>
    /// <param name="bits">位宽（1..32）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>打包成功返回 true。</returns>
    [[nodiscard]] static bool Pack(const std::vector<UInt32>& values, SizeType bits,
                                   std::vector<UInt8>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || values.size() > 89u) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        for (UInt32 value : values)
        {
            accumulator |= static_cast<UInt64>(value) << used;
            used += bits;
            while (used >= 8u)
            {
                output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                accumulator >>= 8;
                used -= 8u;
            }
        }
        if (used > 0u) { output.push_back(static_cast<UInt8>(accumulator & 0xFFu)); }
        return true;
    }

    /// <summary>按固定位宽从字节流解包出序列。</summary>
    /// <param name="bytes">打包字节流。</param>
    /// <param name="count">期望元素个数。</param>
    /// <param name="bits">位宽。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解包成功返回 true。</returns>
    [[nodiscard]] static bool Unpack(const std::vector<UInt8>& bytes, SizeType count,
                                     SizeType bits, std::vector<UInt32>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || count > 89u) { return false; }
        const SizeType need = (count * bits + 7u) / 8u;
        if (bytes.size() < need) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        SizeType index = 0;
        for (UInt8 byte : bytes)
        {
            accumulator |= static_cast<UInt64>(byte) << used;
            used += 8u;
            while (used >= bits && index < count)
            {
                const UInt64 mask = bits >= 64u ? ~0ULL : ((1ULL << bits) - 1u);
                output.push_back(static_cast<UInt32>(accumulator & mask));
                accumulator >>= bits;
                used -= bits;
                ++index;
            }
        }
        return index == count;
    }
};
/// <summary>轻量平滑滤波 域的 KalmanRunLengthCodec：字节游程编码与解码。</summary>
class KalmanRunLengthCodec final
{
public:
    /// <summary>游程条目。</summary>
    struct Run final
    {
        /// <summary>字节值。</summary>
        UInt8 Value = 0;
        /// <summary>重复次数（1..255）。</summary>
        SizeType Count = 0;
    };

    /// <summary>构造编解码器。</summary>
    KalmanRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 89u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 89u) { return false; }
        SizeType i = 0;
        while (i < data.size())
        {
            const UInt8 value = data[i];
            SizeType count = 1;
            while (i + count < data.size() && data[i + count] == value && count < 255u)
            {
                ++count;
            }
            runs.push_back(Run{ value, count });
            i += count;
        }
        return true;
    }

    /// <summary>从游程列表还原字节序列。</summary>
    /// <param name="runs">游程列表。</param>
    /// <param name="output">输出字节。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] static bool Decode(const std::vector<Run>& runs,
                                     std::vector<UInt8>& output)
    {
        output.clear();
        for (const Run& run : runs)
        {
            if (run.Count == 0 || run.Count > 255u) { return false; }
            output.insert(output.end(), run.Count, run.Value);
        }
        return output.size() <= 89u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>轻量平滑滤波 域的 KalmanTopKSelector：有界 Top-K 大顶堆。</summary>
class KalmanTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 89）。</param>
    explicit KalmanTopKSelector(SizeType k = 8) noexcept
        : k_(k < 89u ? k : 89u) {}

    /// <summary>取得 K 值。</summary>
    /// <returns>保留条数。</returns>
    [[nodiscard]] SizeType K() const noexcept { return k_; }

    /// <summary>取得已加入样本数。</summary>
    /// <returns>样本总数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Push(Int64 value)
    {
        ++total_;
        if (heap_.size() < k_)
        {
            heap_.push_back(value);
            SiftUp(heap_.size() - 1u);
            return;
        }
        if (heap_.empty() || value <= heap_[0]) { return; }
        heap_[0] = value;
        SiftDown(0);
    }

    /// <summary>取得当前 Top-K（未排序，堆序）。</summary>
    /// <returns>样本数组。</returns>
    [[nodiscard]] const std::vector<Int64>& Items() const noexcept { return heap_; }

    /// <summary>取得当前最小门槛值（堆顶）。</summary>
    /// <returns>门槛值；无样本返回 0。</returns>
    [[nodiscard]] Int64 Threshold() const noexcept
    {
        return heap_.empty() ? 0 : heap_[0];
    }

    /// <summary>清空样本。</summary>
    void Reset() noexcept
    {
        heap_.clear();
        total_ = 0;
    }

private:
    /// <summary>上浮调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftUp(SizeType index)
    {
        while (index > 0u)
        {
            const SizeType parent = (index - 1u) / 2u;
            if (heap_[parent] <= heap_[index]) { break; }
            std::swap(heap_[parent], heap_[index]);
            index = parent;
        }
    }

    /// <summary>下沉调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftDown(SizeType index)
    {
        for (;;)
        {
            const SizeType left = index * 2u + 1u;
            const SizeType right = left + 1u;
            SizeType smallest = index;
            if (left < heap_.size() && heap_[left] < heap_[smallest]) { smallest = left; }
            if (right < heap_.size() && heap_[right] < heap_[smallest]) { smallest = right; }
            if (smallest == index) { break; }
            std::swap(heap_[smallest], heap_[index]);
            index = smallest;
        }
    }

    /// <summary>保留条数。</summary>
    SizeType k_;
    /// <summary>小顶堆（堆顶为当前第 K 大）。</summary>
    std::vector<Int64> heap_;
    /// <summary>样本总数。</summary>
    SizeType total_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class KalmanMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    KalmanMovingVariance() noexcept = default;

    /// <summary>取得样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得当前均值。</summary>
    /// <returns>均值；无样本为 0。</returns>
    [[nodiscard]] Float64 Mean() const noexcept
    {
        return count_ == 0u ? 0.0 : sum_ / static_cast<Float64>(count_);
    }

    /// <summary>取得样本方差（无偏，n-1）。</summary>
    /// <returns>方差；样本数不足 2 时为 0。</returns>
    [[nodiscard]] Float64 Variance() const noexcept
    {
        if (count_ < 2u) { return 0.0; }
        const Float64 count = static_cast<Float64>(count_);
        const Float64 mean = sum_ / count;
        const Float64 total = sumSq_ - count * mean * mean;
        const Float64 value = total / (count - 1.0);
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>取得总体方差（n）。</summary>
    /// <returns>方差。</returns>
    [[nodiscard]] Float64 PopulationVariance() const noexcept
    {
        if (count_ == 0u) { return 0.0; }
        const Float64 mean = sum_ / static_cast<Float64>(count_);
        const Float64 value = sumSq_ / static_cast<Float64>(count_) - mean * mean;
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>加入一个样本（单遍累加，无逐样本依赖链）。</summary>
    /// <param name="value">样本值。</param>
    void Push(Float64 value)
    {
        sum_ += value;
        sumSq_ += value * value;
        ++count_;
    }

    /// <summary>合并另一个统计器。</summary>
    /// <param name="other">另一统计器。</param>
    void Merge(const KalmanMovingVariance& other)
    {
        sum_ += other.sum_;
        sumSq_ += other.sumSq_;
        count_ += other.count_;
    }

    /// <summary>清空统计。</summary>
    void Reset() noexcept
    {
        sum_ = 0.0;
        sumSq_ = 0.0;
        count_ = 0;
    }

private:
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
    /// <summary>样本和。</summary>
    Float64 sum_ = 0.0;
    /// <summary>样本平方和。</summary>
    Float64 sumSq_ = 0.0;
};
/// <summary>轻量平滑滤波 域的 KalmanExponentialSmoother：指数加权滑动平均。</summary>
class KalmanExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit KalmanExponentialSmoother(Float64 alpha = 0.5) noexcept
        : alpha_(alpha > 0.0 && alpha <= 1.0 ? alpha : 0.5) {}

    /// <summary>取得平滑系数。</summary>
    /// <returns>系数值。</returns>
    [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

    /// <summary>取得当前平滑值。</summary>
    /// <returns>平滑值；未初始化为 0。</returns>
    [[nodiscard]] Float64 Value() const noexcept { return value_; }

    /// <summary>判断是否已有样本。</summary>
    /// <returns>已喂入样本返回 true。</returns>
    [[nodiscard]] bool HasValue() const noexcept { return primed_; }

    /// <summary>取得累计喂入样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>喂入一个新样本。</summary>
    /// <param name="sample">样本值。</param>
    void Push(Float64 sample)
    {
        if (!primed_)
        {
            value_ = sample;
            primed_ = true;
        }
        else
        {
            value_ = alpha_ * sample + (1.0 - alpha_) * value_;
        }
        ++count_;
    }

    /// <summary>重置并指定种子值。</summary>
    /// <param name="seed">初始平滑值。</param>
    void Reset(Float64 seed = 0.0) noexcept
    {
        value_ = seed;
        primed_ = seed != 0.0;
        count_ = 0;
    }

    /// <summary>取得平滑上限（与 89 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 89u; }

private:
    /// <summary>平滑系数。</summary>
    Float64 alpha_;
    /// <summary>当前平滑值。</summary>
    Float64 value_ = 0.0;
    /// <summary>是否已初始化。</summary>
    bool primed_ = false;
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanHistogramBuckets：等距分桶直方图。</summary>
class KalmanHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    KalmanHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(89))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(89);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 89u; }

    /// <summary>取得桶宽。</summary>
    /// <returns>每桶宽度。</returns>
    [[nodiscard]] Float64 Width() const noexcept { return width_; }

    /// <summary>取得下界。</summary>
    /// <returns>下界。</returns>
    [[nodiscard]] Float64 Lower() const noexcept { return lower_; }

    /// <summary>取得落入桶内的样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType InnerCount() const noexcept { return inner_; }

    /// <summary>取得低于下界的样本数。</summary>
    /// <returns>下溢计数。</returns>
    [[nodiscard]] SizeType Underflow() const noexcept { return under_; }

    /// <summary>取得高于上界的样本数。</summary>
    /// <returns>上溢计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return over_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Add(Float64 value)
    {
        if (value < lower_) { ++under_; return; }
        if (value >= upper_) { ++over_; return; }
        SizeType index = static_cast<SizeType>((value - lower_) / width_);
        if (index >= 89u) { index = 89u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 89u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 89u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 89u; ++i) { buckets_[i] = 0; }
        inner_ = 0;
        under_ = 0;
        over_ = 0;
    }

private:
    /// <summary>下界。</summary>
    Float64 lower_;
    /// <summary>上界。</summary>
    Float64 upper_;
    /// <summary>桶宽。</summary>
    Float64 width_ = 1.0;
    /// <summary>桶计数。</summary>
    SizeType buckets_[89] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanUniqueCounter：基于指纹表的近似去重计数。</summary>
class KalmanUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 89）。</param>
    explicit KalmanUniqueCounter(SizeType capacity = 89u) noexcept
        : capacity_(capacity < 89u ? capacity : 89u) {}

    /// <summary>取得去重结果。</summary>
    /// <returns>唯一指纹数。</returns>
    [[nodiscard]] SizeType Unique() const noexcept { return unique_; }

    /// <summary>取得喂入总数。</summary>
    /// <returns>喂入计数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>取得指纹槽数。</summary>
    /// <returns>容量。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>判断是否已饱和（无法再登记新指纹）。</summary>
    /// <returns>饱和返回 true。</returns>
    [[nodiscard]] bool Saturated() const noexcept { return saturated_; }

    /// <summary>喂入一个键，按 64 位指纹登记。</summary>
    /// <param name="key">整数键。</param>
    void Add(Int64 key)
    {
        ++total_;
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (slots_[slot] == fingerprint) { return; }
            if (!used_[slot])
            {
                used_[slot] = true;
                slots_[slot] = fingerprint;
                ++unique_;
                if (unique_ == capacity_) { saturated_ = true; }
                return;
            }
        }
        saturated_ = true;
    }

    /// <summary>判断键的指纹是否已登记。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>已登记返回 true。</returns>
    [[nodiscard]] bool Contains(Int64 key) const noexcept
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (!used_[slot]) { return false; }
            if (slots_[slot] == fingerprint) { return true; }
        }
        return false;
    }

    /// <summary>清空指纹表。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < capacity_; ++i) { used_[i] = false; }
        unique_ = 0;
        total_ = 0;
        saturated_ = false;
    }

private:
    /// <summary>计算键的 FNV-1a 64 位指纹。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>指纹值。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>指纹槽。</summary>
    std::vector<UInt64> slots_ = std::vector<UInt64>(89u < 4096u ? 89u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(89u < 4096u ? 89u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>轻量平滑滤波 域的 KalmanLeaseManager：时间片租约授予与回收。</summary>
class KalmanLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 89）。</param>
    explicit KalmanLeaseManager(SizeType maxActive = 89u) noexcept
        : maxActive_(maxActive < 89u ? maxActive : 89u) {}

    /// <summary>取得最大并发租约数。</summary>
    /// <returns>上限值。</returns>
    [[nodiscard]] SizeType MaxActive() const noexcept { return maxActive_; }

    /// <summary>取得当前活跃租约数。</summary>
    /// <returns>活跃数量。</returns>
    [[nodiscard]] SizeType Active() const noexcept { return leases_.size(); }

    /// <summary>取得累计过期租约数。</summary>
    /// <returns>过期计数。</returns>
    [[nodiscard]] SizeType Expired() const noexcept { return expired_; }

    /// <summary>授予租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="ttl">存活时长（tick 数）。</param>
    /// <returns>授予成功返回 true。</returns>
    bool Grant(Int64 holder, Int64 ttl)
    {
        if (ttl <= 0 || leases_.size() >= maxActive_) { return false; }
        leases_.push_back(Lease{ holder, ttl });
        ++granted_;
        return true;
    }

    /// <summary>续租指定持有者的全部租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="extra">续期时长。</param>
    /// <returns>至少续约一条返回 true。</returns>
    bool Renew(Int64 holder, Int64 extra)
    {
        bool renewed = false;
        for (Lease& lease : leases_)
        {
            if (lease.Holder == holder)
            {
                lease.Ticks += extra;
                renewed = true;
            }
        }
        return renewed;
    }

    /// <summary>推进一个时间片，回收到期租约。</summary>
    void Tick()
    {
        SizeType write = 0;
        for (SizeType i = 0; i < leases_.size(); ++i)
        {
            if (leases_[i].Ticks > 1) { leases_[i].Ticks -= 1; }
            else { ++expired_; continue; }
            leases_[write++] = leases_[i];
        }
        leases_.resize(write);
    }

    /// <summary>判断持有者是否持有活跃租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <returns>持有返回 true。</returns>
    [[nodiscard]] bool Holds(Int64 holder) const noexcept
    {
        for (const Lease& lease : leases_)
        {
            if (lease.Holder == holder) { return true; }
        }
        return false;
    }

    /// <summary>取得累计授予次数。</summary>
    /// <returns>授予计数。</returns>
    [[nodiscard]] SizeType Granted() const noexcept { return granted_; }

    /// <summary>清空租约。</summary>
    void Clear() noexcept
    {
        leases_.clear();
        expired_ = 0;
        granted_ = 0;
    }

private:
    /// <summary>租约条目。</summary>
    struct Lease final
    {
        /// <summary>持有者编号。</summary>
        Int64 Holder;
        /// <summary>剩余存活时长。</summary>
        Int64 Ticks;
    };
    /// <summary>最大并发数。</summary>
    SizeType maxActive_;
    /// <summary>活跃租约。</summary>
    std::vector<Lease> leases_;
    /// <summary>过期计数。</summary>
    SizeType expired_ = 0;
    /// <summary>授予计数。</summary>
    SizeType granted_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanQuotaTracker：周期配额窗口。</summary>
class KalmanQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    KalmanQuotaTracker(Int64 quota = 89, Int64 windowTicks = 100) noexcept
        : quota_(quota), window_(windowTicks > 0 ? windowTicks : 1) {}

    /// <summary>取得配额上限。</summary>
    /// <returns>配额值。</returns>
    [[nodiscard]] Int64 Quota() const noexcept { return quota_; }

    /// <summary>取得窗口长度。</summary>
    /// <returns>窗口 tick 数。</returns>
    [[nodiscard]] Int64 Window() const noexcept { return window_; }

    /// <summary>取得本窗口已用量。</summary>
    /// <returns>已用量。</returns>
    [[nodiscard]] Int64 Used() const noexcept { return used_; }

    /// <summary>取得本窗口剩余量。</summary>
    /// <returns>剩余量。</returns>
    [[nodiscard]] Int64 Remaining() const noexcept
    {
        return used_ >= quota_ ? 0 : quota_ - used_;
    }

    /// <summary>取得历史窗口数。</summary>
    /// <returns>窗口轮转次数。</returns>
    [[nodiscard]] SizeType Windows() const noexcept { return windows_; }

    /// <summary>在当前窗口内消耗配额。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>配额足够返回 true。</returns>
    bool Consume(Int64 amount)
    {
        if (amount < 0 || used_ + amount > quota_) { return false; }
        used_ += amount;
        return true;
    }

    /// <summary>推进时间并在窗口滚动时重置配额。</summary>
    /// <param name="ticks">经过的 tick 数。</param>
    void Tick(Int64 ticks = 1)
    {
        if (ticks <= 0) { return; }
        elapsed_ += ticks;
        while (elapsed_ >= window_)
        {
            elapsed_ -= window_;
            used_ = 0;
            ++windows_;
        }
    }

    /// <summary>重置统计。</summary>
    void Reset() noexcept
    {
        used_ = 0;
        elapsed_ = 0;
        windows_ = 0;
    }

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
};
/// <summary>轻量平滑滤波 域的 KalmanPriorityDeduper：按优先级保留的去重表。</summary>
class KalmanPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit KalmanPriorityDeduper(SizeType capacity = 89u) noexcept
        : capacity_(capacity < 89u ? capacity : 89u) {}

    /// <summary>取得条目数。</summary>
    /// <returns>条目数量。</returns>
    [[nodiscard]] SizeType Size() const noexcept { return entries_.size(); }

    /// <summary>取得容量。</summary>
    /// <returns>容量上限。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得被更高优先级覆盖的次数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Superseded() const noexcept { return superseded_; }

    /// <summary>登记键与优先级；同键只保留最高优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">优先级（越大越高）。</param>
    /// <returns>新键返回 true；被覆盖返回 false。</returns>
    bool Offer(Int64 key, Int64 priority)
    {
        for (Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                if (priority > entry.Priority)
                {
                    entry.Priority = priority;
                    ++superseded_;
                }
                return false;
            }
        }
        if (entries_.size() >= capacity_)
        {
            SizeType victim = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {
                if (entries_[i].Priority < entries_[victim].Priority) { victim = i; }
            }
            if (entries_[victim].Priority >= priority) { return false; }
            entries_[victim] = Entry{ key, priority };
            return true;
        }
        entries_.push_back(Entry{ key, priority });
        return true;
    }

    /// <summary>读取键的保留优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">输出优先级。</param>
    /// <returns>存在返回 true。</returns>
    [[nodiscard]] bool Best(Int64 key, Int64& priority) const noexcept
    {
        for (const Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                priority = entry.Priority;
                return true;
            }
        }
        return false;
    }

    /// <summary>取得最高优先级键。</summary>
    /// <returns>键值；空表返回 0。</returns>
    [[nodiscard]] Int64 TopKey() const noexcept
    {
        if (entries_.empty()) { return 0; }
        SizeType best = 0;
        for (SizeType i = 1; i < entries_.size(); ++i)
        {
            if (entries_[i].Priority > entries_[best].Priority) { best = i; }
        }
        return entries_[best].Key;
    }

    /// <summary>删除键。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>删除成功返回 true。</returns>
    bool Remove(Int64 key)
    {
        for (SizeType i = 0; i < entries_.size(); ++i)
        {
            if (entries_[i].Key == key)
            {
                entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        entries_.clear();
        superseded_ = 0;
    }

private:
    /// <summary>条目。</summary>
    struct Entry final
    {
        /// <summary>键。</summary>
        Int64 Key;
        /// <summary>优先级。</summary>
        Int64 Priority;
    };
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>条目表。</summary>
    std::vector<Entry> entries_;
    /// <summary>覆盖计数。</summary>
    SizeType superseded_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanShadowBuffer：读写分离双缓冲。</summary>
class KalmanShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit KalmanShadowBuffer(SizeType capacity = 89u) noexcept
        : capacity_(capacity < 89u ? capacity : 89u) {}

    /// <summary>取得单侧容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得已发布侧元素数。</summary>
    /// <returns>发布数量。</returns>
    [[nodiscard]] SizeType FrontSize() const noexcept { return front_.size(); }

    /// <summary>取得待发布元素数。</summary>
    /// <returns>写入数量。</returns>
    [[nodiscard]] SizeType PendingSize() const noexcept { return back_.size(); }

    /// <summary>取得累计发布次数。</summary>
    /// <returns>提交计数。</returns>
    [[nodiscard]] SizeType Commits() const noexcept { return commits_; }

    /// <summary>向待发布侧追加元素。</summary>
    /// <param name="value">元素值。</param>
    /// <returns>容量未满返回 true。</returns>
    bool Write(Int64 value)
    {
        if (back_.size() >= capacity_) { return false; }
        back_.push_back(value);
        return true;
    }

    /// <summary>把待发布侧发布为读侧（交换双缓冲）。</summary>
    void Commit()
    {
        front_.swap(back_);
        back_.clear();
        ++commits_;
    }

    /// <summary>读取已发布侧元素。</summary>
    /// <param name="index">下标。</param>
    /// <returns>元素值；越界返回 0。</returns>
    [[nodiscard]] Int64 Read(SizeType index) const noexcept
    {
        return index < front_.size() ? front_[index] : 0;
    }

    /// <summary>清空两侧。</summary>
    void Clear() noexcept
    {
        front_.clear();
        back_.clear();
        commits_ = 0;
    }

private:
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>已发布侧。</summary>
    std::vector<Int64> front_;
    /// <summary>待发布侧。</summary>
    std::vector<Int64> back_;
    /// <summary>提交计数。</summary>
    SizeType commits_ = 0;
};
/// <summary>轻量平滑滤波 域的 KalmanChunkSplitter：定长分块与余量处理。</summary>
class KalmanChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit KalmanChunkSplitter(SizeType chunkSize = 16) noexcept
        : chunkSize_(chunkSize > 0 ? chunkSize : 1) {}

    /// <summary>取得块大小。</summary>
    /// <returns>块大小。</returns>
    [[nodiscard]] SizeType ChunkSize() const noexcept { return chunkSize_; }

    /// <summary>计算序列的完整块数。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>完整块数。</returns>
    [[nodiscard]] SizeType FullChunks(SizeType length) const noexcept
    {
        return length / chunkSize_;
    }

    /// <summary>计算末尾余量大小。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>余量字节数。</returns>
    [[nodiscard]] SizeType Remainder(SizeType length) const noexcept
    {
        return length % chunkSize_;
    }

    /// <summary>把文本切分为定长块（余量并入最后一块）。</summary>
    /// <param name="text">输入文本。</param>
    /// <returns>块列表。</returns>
    [[nodiscard]] std::vector<String> Split(const String& text) const
    {
        std::vector<String> chunks;
        if (text.Length() > 89u) { return chunks; }
        for (SizeType i = 0; i < text.Length(); i += chunkSize_)
        {
            const SizeType take = (i + chunkSize_ <= text.Length())
                ? chunkSize_ : text.Length() - i;
            chunks.push_back(text.SubString(i, take));
        }
        return chunks;
    }

    /// <summary>按块编号提取指定块。</summary>
    /// <param name="text">输入文本。</param>
    /// <param name="index">块编号。</param>
    /// <returns>块内容；越界返回空串。</returns>
    [[nodiscard]] String ChunkAt(const String& text, SizeType index) const
    {
        const SizeType start = index * chunkSize_;
        if (start >= text.Length()) { return String(); }
        const SizeType take = (start + chunkSize_ <= text.Length())
            ? chunkSize_ : text.Length() - start;
        return text.SubString(start, take);
    }

    /// <summary>取得块数量。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>块数（含余量块）。</returns>
    [[nodiscard]] SizeType ChunkCount(SizeType length) const noexcept
    {
        return length == 0u ? 0u : (length + chunkSize_ - 1u) / chunkSize_;
    }

private:
    /// <summary>块大小。</summary>
    SizeType chunkSize_;
};
/// <summary>轻量平滑滤波 域的 KalmanHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class KalmanHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    KalmanHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 89u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 89u) { return false; }
        leaves_[index] = Fingerprint(value);
        if (leafCount_ <= index) { leafCount_ = index + 1u; }
        built_ = false;
        return true;
    }

    /// <summary>取得叶子数。</summary>
    /// <returns>叶子数量。</returns>
    [[nodiscard]] SizeType LeafCount() const noexcept { return leafCount_; }

    /// <summary>取得树高（0 表示无叶子）。</summary>
    /// <returns>树高。</returns>
    [[nodiscard]] SizeType Height() const noexcept
    {
        SizeType height = 0;
        SizeType level = leafCount_;
        while (level > 1u) { level = (level + 1u) / 2u; ++height; }
        return height;
    }

    /// <summary>构建内部节点指纹。</summary>
    void Build()
    {
        SizeType level = leafCount_;
        SizeType offset = 0;
        SizeType source = 0;
        for (SizeType i = 0; i < level; ++i) { nodes_[offset + i] = leaves_[i]; }
        while (level > 1u)
        {
            const SizeType next = (level + 1u) / 2u;
            for (SizeType i = 0; i < next; ++i)
            {
                const UInt64 left = nodes_[offset + i * 2u];
                const UInt64 right = (i * 2u + 1u < level)
                    ? nodes_[offset + i * 2u + 1u] : left;
                nodes_[offset + level + i] = Mix(left, right);
            }
            offset += level;
            level = next;
        }
        root_ = level == 0u ? 0u : nodes_[offset];
        built_ = true;
    }

    /// <summary>取得根指纹（未构建时先构建）。</summary>
    /// <returns>根指纹值。</returns>
    [[nodiscard]] UInt64 Root()
    {
        if (!built_) { Build(); }
        return root_;
    }

    /// <summary>取得指定叶子的指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <returns>指纹值；越界返回 0。</returns>
    [[nodiscard]] UInt64 LeafHash(SizeType index) const noexcept
    {
        return index < 89u ? leaves_[index] : 0u;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        leafCount_ = 0;
        root_ = 0;
        built_ = false;
    }

private:
    /// <summary>计算 64 位 FNV-1a 指纹。</summary>
    /// <param name="value">整数值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 value) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(value >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>混合两个子节点指纹。</summary>
    /// <param name="left">左指纹。</param>
    /// <param name="right">右指纹。</param>
    /// <returns>父指纹。</returns>
    [[nodiscard]] static UInt64 Mix(UInt64 left, UInt64 right) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(left >> (i * 8));
            hash *= 1099511628211ULL;
        }
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(right >> (i * 8));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>叶子指纹。</summary>
    UInt64 leaves_[89] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[89 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 235：Buckets · 分桶直方图
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0235
{
/// <summary>分桶直方图 域的 BucketsBatchAggregator：按条数预算聚批。</summary>
class BucketsBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit BucketsBatchAggregator(SizeType batchSize = 92u) noexcept
        : batchSize_(batchSize < 92u ? batchSize : 92u) {}

    /// <summary>取得单批上限。</summary>
    /// <returns>批大小。</returns>
    [[nodiscard]] SizeType BatchSize() const noexcept { return batchSize_; }

    /// <summary>取得待发送条数。</summary>
    /// <returns>缓冲中的条数。</returns>
    [[nodiscard]] SizeType Pending() const noexcept { return pending_.size(); }

    /// <summary>取得累计完成的批数。</summary>
    /// <returns>已取出的批数。</returns>
    [[nodiscard]] SizeType Batches() const noexcept { return batches_; }

    /// <summary>加入一条负载；超出批预算返回 false。</summary>
    /// <param name="payload">负载数值。</param>
    /// <returns>加入成功返回 true。</returns>
    bool Add(Int64 payload)
    {
        if (pending_.size() >= batchSize_) { return false; }
        pending_.push_back(payload);
        ++accepted_;
        return true;
    }

    /// <summary>缓冲满时取出整批，否则返回空批。</summary>
    /// <returns>整批负载数组；未满时为空。</returns>
    [[nodiscard]] std::vector<Int64> TakeIfFull()
    {
        if (pending_.size() < batchSize_) { return {}; }
        return Take();
    }

    /// <summary>取出当前缓冲作为一批（可为部分批）。</summary>
    /// <returns>批内负载数组。</returns>
    [[nodiscard]] std::vector<Int64> Take()
    {
        std::vector<Int64> batch;
        batch.swap(pending_);
        if (!batch.empty()) { ++batches_; }
        return batch;
    }

    /// <summary>取得累计接受条数。</summary>
    /// <returns>总条数。</returns>
    [[nodiscard]] SizeType Accepted() const noexcept { return accepted_; }

    /// <summary>清空缓冲并重置统计。</summary>
    void Reset() noexcept
    {
        pending_.clear();
        batches_ = 0;
        accepted_ = 0;
    }

private:
    /// <summary>单批上限。</summary>
    SizeType batchSize_;
    /// <summary>待发送缓冲。</summary>
    std::vector<Int64> pending_;
    /// <summary>完成批数。</summary>
    SizeType batches_ = 0;
    /// <summary>累计接受条数。</summary>
    SizeType accepted_ = 0;
};
/// <summary>分桶直方图 域的 BucketsDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class BucketsDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit BucketsDedupWindow(SizeType capacity = 92u) noexcept
        : capacity_(capacity < 92u ? capacity : 92u) {}

    /// <summary>取得窗口容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得窗口内键数。</summary>
    /// <returns>键数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得判定为重复的次数。</summary>
    /// <returns>重复计数。</returns>
    [[nodiscard]] SizeType Duplicates() const noexcept { return duplicates_; }

    /// <summary>取得窗口接受的唯一键次数。</summary>
    /// <returns>唯一计数。</returns>
    [[nodiscard]] SizeType Uniques() const noexcept { return uniques_; }

    /// <summary>判断键在窗口内是否首次出现并记录。</summary>
    /// <param name="key">键值。</param>
    /// <returns>首次出现返回 true；重复返回 false。</returns>
    /// <remarks>用 64 位指纹表做 O(1) 成员判定，环形缓冲维护淘汰顺序。</remarks>
    bool Seen(Int64 key)
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < tableSize_; ++probe)
        {
            const SizeType slot =
                static_cast<SizeType>((fingerprint + static_cast<UInt64>(probe)) &
                                      (tableSize_ - 1u));
            if (!occupied_[slot])
            {
                Insert(key, fingerprint, slot);
                ++uniques_;
                return true;
            }
            if (fingerprints_[slot] == fingerprint &&
                ring_[ringIndex_[slot]] == key)
            {
                ++duplicates_;
                return false;
            }
        }
        return false;
    }

    /// <summary>清空窗口与统计。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < tableSize_; ++i) { occupied_[i] = 0; }
        head_ = 0;
        count_ = 0;
        duplicates_ = 0;
        uniques_ = 0;
    }

private:
    /// <summary>计算键的 64 位 FNV-1a 指纹。</summary>
    /// <param name="key">键值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>把新键写入环形缓冲并在指纹表中登记。</summary>
    /// <param name="key">键值。</param>
    /// <param name="fingerprint">键指纹。</param>
    /// <param name="slot">指纹表空闲槽位。</param>
    void Insert(Int64 key, UInt64 fingerprint, SizeType slot)
    {
        SizeType ringSlot = 0;
        if (count_ < capacity_)
        {
            ringSlot = (head_ + count_) % capacity_;
            ++count_;
        }
        else
        {
            // 淘汰最旧键：先释放它的指纹槽，再复用环形槽位。
            ringSlot = head_;
            const SizeType oldSlot = slotOfRing_[ringSlot];
            occupied_[oldSlot] = 0;
            head_ = (head_ + 1u) % capacity_;
        }
        ring_[ringSlot] = key;
        occupied_[slot] = 1;
        fingerprints_[slot] = fingerprint;
        ringIndex_[slot] = ringSlot;
        slotOfRing_[ringSlot] = slot;
    }

    /// <summary>窗口容量。</summary>
    SizeType capacity_;
    /// <summary>环形键缓冲。</summary>
    std::vector<Int64> ring_ =
        std::vector<Int64>(static_cast<SizeType>(92u < 4096u ? 92u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(92u < 4096u ? 92u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>分桶直方图 域的 BucketsPercentileTracker：定宽直方图近似分位数。</summary>
class BucketsPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 92)。</summary>
    BucketsPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 92; }

    /// <summary>取得已统计样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return total_; }

    /// <summary>取得溢出样本数（值超出值域）。</summary>
    /// <returns>溢出计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return overflow_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">非负样本值。</param>
    void Add(Int64 value)
    {
        // 负值经补码转换后必然大于等于值域上界，与溢出共用一条无符号比较。
        const UInt64 normalized = static_cast<UInt64>(value);
        if (normalized >= static_cast<UInt64>(92))
        {
            ++overflow_;
            ++total_;
            return;
        }
        ++buckets_[static_cast<SizeType>(value)];
        ++total_;
    }

    /// <summary>取近似分位数：返回累积计数达到 p 的最小桶下标。</summary>
    /// <param name="percent">0..100 的百分位。</param>
    /// <returns>桶下标；无样本返回 -1。</returns>
    [[nodiscard]] Int64 Percentile(SizeType percent) const
    {
        if (total_ == 0 || percent > 100u) { return -1; }
        const SizeType target = (total_ * percent + 99u) / 100u;
        SizeType cumulative = 0;
        for (SizeType i = 0; i < static_cast<SizeType>(92); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(92) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(92) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(92); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[92] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>分桶直方图 域的 BucketsLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class BucketsLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（92 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    BucketsLeakyBucket(SizeType capacity = 92u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 92u ? capacity : 92u)),
          leak_(leakPerTick > 0 ? leakPerTick : 1) {}

    /// <summary>取得当前水位。</summary>
    /// <returns>水位值。</returns>
    [[nodiscard]] Int64 Level() const noexcept { return level_; }

    /// <summary>取得桶容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] Int64 Capacity() const noexcept { return capacity_; }

    /// <summary>尝试取水；水位不足时拒绝。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>成功扣减返回 true。</returns>
    bool TryConsume(Int64 amount)
    {
        if (amount < 0 || level_ < amount) { return false; }
        level_ -= amount;
        ++consumed_;
        return true;
    }

    /// <summary>推进入水并滴漏。</summary>
    /// <param name="inflow">本次入水量。</param>
    /// <param name="ticks">经过的滴漏步数。</param>
    void Tick(Int64 inflow, Int64 ticks = 1)
    {
        Int64 leaked = leak_ * (ticks > 0 ? ticks : 1);
        level_ += inflow;
        if (level_ > capacity_) { level_ = capacity_; ++dropped_; }
        level_ -= leaked;
        if (level_ < 0) { level_ = 0; }
    }

    /// <summary>取得溢出丢弃量。</summary>
    /// <returns>丢弃计数。</returns>
    [[nodiscard]] Int64 Dropped() const noexcept { return dropped_; }

    /// <summary>取得累计取水量。</summary>
    /// <returns>取水计数。</returns>
    [[nodiscard]] Int64 Consumed() const noexcept { return consumed_; }

    /// <summary>清空水位与统计。</summary>
    void Reset() noexcept
    {
        level_ = 0;
        dropped_ = 0;
        consumed_ = 0;
    }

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
};
/// <summary>分桶直方图 域的 BucketsWeightedRoundRobin：加权轮询选择器。</summary>
class BucketsWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    BucketsWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 92u) { return false; }
        candidates_.push_back(Candidate{ weight, weight });
        total_ += weight;
        return true;
    }

    /// <summary>取得候选数量。</summary>
    /// <returns>候选个数。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return candidates_.size(); }

    /// <summary>取得总权重。</summary>
    /// <returns>权重和。</returns>
    [[nodiscard]] SizeType TotalWeight() const noexcept { return total_; }

    /// <summary>按加权轮询选取候选下标（平滑权重递减算法）。</summary>
    /// <returns>候选下标；无候选返回 -1。</returns>
    [[nodiscard]] Int32 Pick()
    {
        if (candidates_.empty()) { return -1; }
        SizeType best = 0;
        for (SizeType i = 0; i < candidates_.size(); ++i)
        {
            candidates_[i].Current += candidates_[i].Weight;
            if (candidates_[i].Current > candidates_[best].Current) { best = i; }
        }
        candidates_[best].Current -= total_;
        ++picks_;
        return static_cast<Int32>(best);
    }

    /// <summary>取得累计选取次数。</summary>
    /// <returns>选取计数。</returns>
    [[nodiscard]] SizeType Picks() const noexcept { return picks_; }

    /// <summary>清空候选。</summary>
    void Clear() noexcept
    {
        candidates_.clear();
        total_ = 0;
        picks_ = 0;
    }

private:
    /// <summary>候选条目。</summary>
    struct Candidate final
    {
        /// <summary>静态权重。</summary>
        SizeType Weight;
        /// <summary>平滑当前权重。</summary>
        SizeType Current;
    };
    /// <summary>候选列表。</summary>
    std::vector<Candidate> candidates_;
    /// <summary>总权重。</summary>
    SizeType total_ = 0;
    /// <summary>选取计数。</summary>
    SizeType picks_ = 0;
};
/// <summary>分桶直方图 域的 BucketsRingJournal：带序号的环形追加日志。</summary>
class BucketsRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit BucketsRingJournal(SizeType capacity = 92u) noexcept
        : capacity_(capacity < 92u ? capacity : 92u) {}

    /// <summary>取得槽数。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得最新序号（从 1 开始，0 表示空日志）。</summary>
    /// <returns>最新序号。</returns>
    [[nodiscard]] UInt64 LatestSeq() const noexcept { return latest_; }

    /// <summary>取得被覆盖的条目数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Overwritten() const noexcept { return overwritten_; }

    /// <summary>追加一条记录并返回其序号。</summary>
    /// <param name="payload">记录负载。</param>
    /// <returns>新序号。</returns>
    UInt64 Append(Int64 payload)
    {
        ++latest_;
        const SizeType slot = static_cast<SizeType>((latest_ - 1u) % capacity_);
        if (filled_ == capacity_) { ++overwritten_; }
        else { ++filled_; }
        slots_[slot] = payload;
        return latest_;
    }

    /// <summary>按序号读取记录。</summary>
    /// <param name="seq">条目序号。</param>
    /// <param name="output">输出负载。</param>
    /// <returns>序号仍在窗口内返回 true。</returns>
    [[nodiscard]] bool At(UInt64 seq, Int64& output) const
    {
        if (seq == 0 || seq > latest_ || latest_ - seq >= capacity_)
        {
            return false;
        }
        const SizeType slot = static_cast<SizeType>((seq - 1u) % capacity_);
        output = slots_[slot];
        return true;
    }

    /// <summary>清空日志。</summary>
    void Clear() noexcept
    {
        latest_ = 0;
        filled_ = 0;
        overwritten_ = 0;
    }

private:
    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>环形槽数据。</summary>
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(92u < 4096u ? 92u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>分桶直方图 域的 BucketsDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class BucketsDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    BucketsDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 92）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 92u) { return false; }
        Int64 previous = 0;
        for (Int64 value : values)
        {
            const Int64 delta = value - previous;
            previous = value;
            const UInt64 zigzag = static_cast<UInt64>((delta << 1) ^ (delta >> 63));
            UInt64 rest = zigzag;
            while (rest >= 0x80u)
            {
                output.push_back(static_cast<UInt8>((rest & 0x7Fu) | 0x80u));
                rest >>= 7;
            }
            output.push_back(static_cast<UInt8>(rest));
        }
        return true;
    }

    /// <summary>从字节流解码回整数序列。</summary>
    /// <param name="bytes">编码字节流。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] bool Decode(const std::vector<UInt8>& bytes,
                              std::vector<Int64>& output) const
    {
        output.clear();
        Int64 previous = 0;
        SizeType i = 0;
        while (i < bytes.size())
        {
            UInt64 zigzag = 0;
            int shift = 0;
            while (i < bytes.size())
            {
                const UInt8 byte = bytes[i++];
                zigzag |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { break; }
                shift += 7;
                if (shift > 63) { return false; }
            }
            const Int64 delta = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1u) + 1u));
            previous += delta;
            output.push_back(previous);
        }
        return true;
    }

    /// <summary>记录一次编码的字节长度（供统计用）。</summary>
    /// <param name="bytes">编码结果长度。</param>
    void NoteEncoded(SizeType bytes) noexcept { lastBytes_ = bytes; }

    /// <summary>取得编码上限。</summary>
    /// <returns>序列长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 92u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>分桶直方图 域的 BucketsBitPacker：定宽位打包与解包。</summary>
class BucketsBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    BucketsBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 92u; }

    /// <summary>计算容纳 maxValue 所需位宽。</summary>
    /// <param name="maxValue">最大非负值。</param>
    /// <returns>位宽（0 值至少 1 位）。</returns>
    [[nodiscard]] static SizeType BitsFor(UInt32 maxValue) noexcept
    {
        SizeType bits = 1;
        while (maxValue > 1u) { maxValue >>= 1; ++bits; }
        return bits;
    }

    /// <summary>按固定位宽把无符号序列打包为字节流。</summary>
    /// <param name="values">输入值序列。</param>
    /// <param name="bits">位宽（1..32）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>打包成功返回 true。</returns>
    [[nodiscard]] static bool Pack(const std::vector<UInt32>& values, SizeType bits,
                                   std::vector<UInt8>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || values.size() > 92u) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        for (UInt32 value : values)
        {
            accumulator |= static_cast<UInt64>(value) << used;
            used += bits;
            while (used >= 8u)
            {
                output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                accumulator >>= 8;
                used -= 8u;
            }
        }
        if (used > 0u) { output.push_back(static_cast<UInt8>(accumulator & 0xFFu)); }
        return true;
    }

    /// <summary>按固定位宽从字节流解包出序列。</summary>
    /// <param name="bytes">打包字节流。</param>
    /// <param name="count">期望元素个数。</param>
    /// <param name="bits">位宽。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解包成功返回 true。</returns>
    [[nodiscard]] static bool Unpack(const std::vector<UInt8>& bytes, SizeType count,
                                     SizeType bits, std::vector<UInt32>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || count > 92u) { return false; }
        const SizeType need = (count * bits + 7u) / 8u;
        if (bytes.size() < need) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        SizeType index = 0;
        for (UInt8 byte : bytes)
        {
            accumulator |= static_cast<UInt64>(byte) << used;
            used += 8u;
            while (used >= bits && index < count)
            {
                const UInt64 mask = bits >= 64u ? ~0ULL : ((1ULL << bits) - 1u);
                output.push_back(static_cast<UInt32>(accumulator & mask));
                accumulator >>= bits;
                used -= bits;
                ++index;
            }
        }
        return index == count;
    }
};
/// <summary>分桶直方图 域的 BucketsRunLengthCodec：字节游程编码与解码。</summary>
class BucketsRunLengthCodec final
{
public:
    /// <summary>游程条目。</summary>
    struct Run final
    {
        /// <summary>字节值。</summary>
        UInt8 Value = 0;
        /// <summary>重复次数（1..255）。</summary>
        SizeType Count = 0;
    };

    /// <summary>构造编解码器。</summary>
    BucketsRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 92u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 92u) { return false; }
        SizeType i = 0;
        while (i < data.size())
        {
            const UInt8 value = data[i];
            SizeType count = 1;
            while (i + count < data.size() && data[i + count] == value && count < 255u)
            {
                ++count;
            }
            runs.push_back(Run{ value, count });
            i += count;
        }
        return true;
    }

    /// <summary>从游程列表还原字节序列。</summary>
    /// <param name="runs">游程列表。</param>
    /// <param name="output">输出字节。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] static bool Decode(const std::vector<Run>& runs,
                                     std::vector<UInt8>& output)
    {
        output.clear();
        for (const Run& run : runs)
        {
            if (run.Count == 0 || run.Count > 255u) { return false; }
            output.insert(output.end(), run.Count, run.Value);
        }
        return output.size() <= 92u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>分桶直方图 域的 BucketsTopKSelector：有界 Top-K 大顶堆。</summary>
class BucketsTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 92）。</param>
    explicit BucketsTopKSelector(SizeType k = 8) noexcept
        : k_(k < 92u ? k : 92u) {}

    /// <summary>取得 K 值。</summary>
    /// <returns>保留条数。</returns>
    [[nodiscard]] SizeType K() const noexcept { return k_; }

    /// <summary>取得已加入样本数。</summary>
    /// <returns>样本总数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Push(Int64 value)
    {
        ++total_;
        if (heap_.size() < k_)
        {
            heap_.push_back(value);
            SiftUp(heap_.size() - 1u);
            return;
        }
        if (heap_.empty() || value <= heap_[0]) { return; }
        heap_[0] = value;
        SiftDown(0);
    }

    /// <summary>取得当前 Top-K（未排序，堆序）。</summary>
    /// <returns>样本数组。</returns>
    [[nodiscard]] const std::vector<Int64>& Items() const noexcept { return heap_; }

    /// <summary>取得当前最小门槛值（堆顶）。</summary>
    /// <returns>门槛值；无样本返回 0。</returns>
    [[nodiscard]] Int64 Threshold() const noexcept
    {
        return heap_.empty() ? 0 : heap_[0];
    }

    /// <summary>清空样本。</summary>
    void Reset() noexcept
    {
        heap_.clear();
        total_ = 0;
    }

private:
    /// <summary>上浮调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftUp(SizeType index)
    {
        while (index > 0u)
        {
            const SizeType parent = (index - 1u) / 2u;
            if (heap_[parent] <= heap_[index]) { break; }
            std::swap(heap_[parent], heap_[index]);
            index = parent;
        }
    }

    /// <summary>下沉调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftDown(SizeType index)
    {
        for (;;)
        {
            const SizeType left = index * 2u + 1u;
            const SizeType right = left + 1u;
            SizeType smallest = index;
            if (left < heap_.size() && heap_[left] < heap_[smallest]) { smallest = left; }
            if (right < heap_.size() && heap_[right] < heap_[smallest]) { smallest = right; }
            if (smallest == index) { break; }
            std::swap(heap_[smallest], heap_[index]);
            index = smallest;
        }
    }

    /// <summary>保留条数。</summary>
    SizeType k_;
    /// <summary>小顶堆（堆顶为当前第 K 大）。</summary>
    std::vector<Int64> heap_;
    /// <summary>样本总数。</summary>
    SizeType total_ = 0;
};
/// <summary>分桶直方图 域的 BucketsMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class BucketsMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    BucketsMovingVariance() noexcept = default;

    /// <summary>取得样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得当前均值。</summary>
    /// <returns>均值；无样本为 0。</returns>
    [[nodiscard]] Float64 Mean() const noexcept
    {
        return count_ == 0u ? 0.0 : sum_ / static_cast<Float64>(count_);
    }

    /// <summary>取得样本方差（无偏，n-1）。</summary>
    /// <returns>方差；样本数不足 2 时为 0。</returns>
    [[nodiscard]] Float64 Variance() const noexcept
    {
        if (count_ < 2u) { return 0.0; }
        const Float64 count = static_cast<Float64>(count_);
        const Float64 mean = sum_ / count;
        const Float64 total = sumSq_ - count * mean * mean;
        const Float64 value = total / (count - 1.0);
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>取得总体方差（n）。</summary>
    /// <returns>方差。</returns>
    [[nodiscard]] Float64 PopulationVariance() const noexcept
    {
        if (count_ == 0u) { return 0.0; }
        const Float64 mean = sum_ / static_cast<Float64>(count_);
        const Float64 value = sumSq_ / static_cast<Float64>(count_) - mean * mean;
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>加入一个样本（单遍累加，无逐样本依赖链）。</summary>
    /// <param name="value">样本值。</param>
    void Push(Float64 value)
    {
        sum_ += value;
        sumSq_ += value * value;
        ++count_;
    }

    /// <summary>合并另一个统计器。</summary>
    /// <param name="other">另一统计器。</param>
    void Merge(const BucketsMovingVariance& other)
    {
        sum_ += other.sum_;
        sumSq_ += other.sumSq_;
        count_ += other.count_;
    }

    /// <summary>清空统计。</summary>
    void Reset() noexcept
    {
        sum_ = 0.0;
        sumSq_ = 0.0;
        count_ = 0;
    }

private:
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
    /// <summary>样本和。</summary>
    Float64 sum_ = 0.0;
    /// <summary>样本平方和。</summary>
    Float64 sumSq_ = 0.0;
};
/// <summary>分桶直方图 域的 BucketsExponentialSmoother：指数加权滑动平均。</summary>
class BucketsExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit BucketsExponentialSmoother(Float64 alpha = 0.5) noexcept
        : alpha_(alpha > 0.0 && alpha <= 1.0 ? alpha : 0.5) {}

    /// <summary>取得平滑系数。</summary>
    /// <returns>系数值。</returns>
    [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

    /// <summary>取得当前平滑值。</summary>
    /// <returns>平滑值；未初始化为 0。</returns>
    [[nodiscard]] Float64 Value() const noexcept { return value_; }

    /// <summary>判断是否已有样本。</summary>
    /// <returns>已喂入样本返回 true。</returns>
    [[nodiscard]] bool HasValue() const noexcept { return primed_; }

    /// <summary>取得累计喂入样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>喂入一个新样本。</summary>
    /// <param name="sample">样本值。</param>
    void Push(Float64 sample)
    {
        if (!primed_)
        {
            value_ = sample;
            primed_ = true;
        }
        else
        {
            value_ = alpha_ * sample + (1.0 - alpha_) * value_;
        }
        ++count_;
    }

    /// <summary>重置并指定种子值。</summary>
    /// <param name="seed">初始平滑值。</param>
    void Reset(Float64 seed = 0.0) noexcept
    {
        value_ = seed;
        primed_ = seed != 0.0;
        count_ = 0;
    }

    /// <summary>取得平滑上限（与 92 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 92u; }

private:
    /// <summary>平滑系数。</summary>
    Float64 alpha_;
    /// <summary>当前平滑值。</summary>
    Float64 value_ = 0.0;
    /// <summary>是否已初始化。</summary>
    bool primed_ = false;
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
};
/// <summary>分桶直方图 域的 BucketsHistogramBuckets：等距分桶直方图。</summary>
class BucketsHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    BucketsHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(92))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(92);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 92u; }

    /// <summary>取得桶宽。</summary>
    /// <returns>每桶宽度。</returns>
    [[nodiscard]] Float64 Width() const noexcept { return width_; }

    /// <summary>取得下界。</summary>
    /// <returns>下界。</returns>
    [[nodiscard]] Float64 Lower() const noexcept { return lower_; }

    /// <summary>取得落入桶内的样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType InnerCount() const noexcept { return inner_; }

    /// <summary>取得低于下界的样本数。</summary>
    /// <returns>下溢计数。</returns>
    [[nodiscard]] SizeType Underflow() const noexcept { return under_; }

    /// <summary>取得高于上界的样本数。</summary>
    /// <returns>上溢计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return over_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Add(Float64 value)
    {
        if (value < lower_) { ++under_; return; }
        if (value >= upper_) { ++over_; return; }
        SizeType index = static_cast<SizeType>((value - lower_) / width_);
        if (index >= 92u) { index = 92u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 92u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 92u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 92u; ++i) { buckets_[i] = 0; }
        inner_ = 0;
        under_ = 0;
        over_ = 0;
    }

private:
    /// <summary>下界。</summary>
    Float64 lower_;
    /// <summary>上界。</summary>
    Float64 upper_;
    /// <summary>桶宽。</summary>
    Float64 width_ = 1.0;
    /// <summary>桶计数。</summary>
    SizeType buckets_[92] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>分桶直方图 域的 BucketsUniqueCounter：基于指纹表的近似去重计数。</summary>
class BucketsUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 92）。</param>
    explicit BucketsUniqueCounter(SizeType capacity = 92u) noexcept
        : capacity_(capacity < 92u ? capacity : 92u) {}

    /// <summary>取得去重结果。</summary>
    /// <returns>唯一指纹数。</returns>
    [[nodiscard]] SizeType Unique() const noexcept { return unique_; }

    /// <summary>取得喂入总数。</summary>
    /// <returns>喂入计数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>取得指纹槽数。</summary>
    /// <returns>容量。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>判断是否已饱和（无法再登记新指纹）。</summary>
    /// <returns>饱和返回 true。</returns>
    [[nodiscard]] bool Saturated() const noexcept { return saturated_; }

    /// <summary>喂入一个键，按 64 位指纹登记。</summary>
    /// <param name="key">整数键。</param>
    void Add(Int64 key)
    {
        ++total_;
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (slots_[slot] == fingerprint) { return; }
            if (!used_[slot])
            {
                used_[slot] = true;
                slots_[slot] = fingerprint;
                ++unique_;
                if (unique_ == capacity_) { saturated_ = true; }
                return;
            }
        }
        saturated_ = true;
    }

    /// <summary>判断键的指纹是否已登记。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>已登记返回 true。</returns>
    [[nodiscard]] bool Contains(Int64 key) const noexcept
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (!used_[slot]) { return false; }
            if (slots_[slot] == fingerprint) { return true; }
        }
        return false;
    }

    /// <summary>清空指纹表。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < capacity_; ++i) { used_[i] = false; }
        unique_ = 0;
        total_ = 0;
        saturated_ = false;
    }

private:
    /// <summary>计算键的 FNV-1a 64 位指纹。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>指纹值。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>指纹槽。</summary>
    std::vector<UInt64> slots_ = std::vector<UInt64>(92u < 4096u ? 92u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(92u < 4096u ? 92u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>分桶直方图 域的 BucketsLeaseManager：时间片租约授予与回收。</summary>
class BucketsLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 92）。</param>
    explicit BucketsLeaseManager(SizeType maxActive = 92u) noexcept
        : maxActive_(maxActive < 92u ? maxActive : 92u) {}

    /// <summary>取得最大并发租约数。</summary>
    /// <returns>上限值。</returns>
    [[nodiscard]] SizeType MaxActive() const noexcept { return maxActive_; }

    /// <summary>取得当前活跃租约数。</summary>
    /// <returns>活跃数量。</returns>
    [[nodiscard]] SizeType Active() const noexcept { return leases_.size(); }

    /// <summary>取得累计过期租约数。</summary>
    /// <returns>过期计数。</returns>
    [[nodiscard]] SizeType Expired() const noexcept { return expired_; }

    /// <summary>授予租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="ttl">存活时长（tick 数）。</param>
    /// <returns>授予成功返回 true。</returns>
    bool Grant(Int64 holder, Int64 ttl)
    {
        if (ttl <= 0 || leases_.size() >= maxActive_) { return false; }
        leases_.push_back(Lease{ holder, ttl });
        ++granted_;
        return true;
    }

    /// <summary>续租指定持有者的全部租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="extra">续期时长。</param>
    /// <returns>至少续约一条返回 true。</returns>
    bool Renew(Int64 holder, Int64 extra)
    {
        bool renewed = false;
        for (Lease& lease : leases_)
        {
            if (lease.Holder == holder)
            {
                lease.Ticks += extra;
                renewed = true;
            }
        }
        return renewed;
    }

    /// <summary>推进一个时间片，回收到期租约。</summary>
    void Tick()
    {
        SizeType write = 0;
        for (SizeType i = 0; i < leases_.size(); ++i)
        {
            if (leases_[i].Ticks > 1) { leases_[i].Ticks -= 1; }
            else { ++expired_; continue; }
            leases_[write++] = leases_[i];
        }
        leases_.resize(write);
    }

    /// <summary>判断持有者是否持有活跃租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <returns>持有返回 true。</returns>
    [[nodiscard]] bool Holds(Int64 holder) const noexcept
    {
        for (const Lease& lease : leases_)
        {
            if (lease.Holder == holder) { return true; }
        }
        return false;
    }

    /// <summary>取得累计授予次数。</summary>
    /// <returns>授予计数。</returns>
    [[nodiscard]] SizeType Granted() const noexcept { return granted_; }

    /// <summary>清空租约。</summary>
    void Clear() noexcept
    {
        leases_.clear();
        expired_ = 0;
        granted_ = 0;
    }

private:
    /// <summary>租约条目。</summary>
    struct Lease final
    {
        /// <summary>持有者编号。</summary>
        Int64 Holder;
        /// <summary>剩余存活时长。</summary>
        Int64 Ticks;
    };
    /// <summary>最大并发数。</summary>
    SizeType maxActive_;
    /// <summary>活跃租约。</summary>
    std::vector<Lease> leases_;
    /// <summary>过期计数。</summary>
    SizeType expired_ = 0;
    /// <summary>授予计数。</summary>
    SizeType granted_ = 0;
};
/// <summary>分桶直方图 域的 BucketsQuotaTracker：周期配额窗口。</summary>
class BucketsQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    BucketsQuotaTracker(Int64 quota = 92, Int64 windowTicks = 100) noexcept
        : quota_(quota), window_(windowTicks > 0 ? windowTicks : 1) {}

    /// <summary>取得配额上限。</summary>
    /// <returns>配额值。</returns>
    [[nodiscard]] Int64 Quota() const noexcept { return quota_; }

    /// <summary>取得窗口长度。</summary>
    /// <returns>窗口 tick 数。</returns>
    [[nodiscard]] Int64 Window() const noexcept { return window_; }

    /// <summary>取得本窗口已用量。</summary>
    /// <returns>已用量。</returns>
    [[nodiscard]] Int64 Used() const noexcept { return used_; }

    /// <summary>取得本窗口剩余量。</summary>
    /// <returns>剩余量。</returns>
    [[nodiscard]] Int64 Remaining() const noexcept
    {
        return used_ >= quota_ ? 0 : quota_ - used_;
    }

    /// <summary>取得历史窗口数。</summary>
    /// <returns>窗口轮转次数。</returns>
    [[nodiscard]] SizeType Windows() const noexcept { return windows_; }

    /// <summary>在当前窗口内消耗配额。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>配额足够返回 true。</returns>
    bool Consume(Int64 amount)
    {
        if (amount < 0 || used_ + amount > quota_) { return false; }
        used_ += amount;
        return true;
    }

    /// <summary>推进时间并在窗口滚动时重置配额。</summary>
    /// <param name="ticks">经过的 tick 数。</param>
    void Tick(Int64 ticks = 1)
    {
        if (ticks <= 0) { return; }
        elapsed_ += ticks;
        while (elapsed_ >= window_)
        {
            elapsed_ -= window_;
            used_ = 0;
            ++windows_;
        }
    }

    /// <summary>重置统计。</summary>
    void Reset() noexcept
    {
        used_ = 0;
        elapsed_ = 0;
        windows_ = 0;
    }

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
};
/// <summary>分桶直方图 域的 BucketsPriorityDeduper：按优先级保留的去重表。</summary>
class BucketsPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit BucketsPriorityDeduper(SizeType capacity = 92u) noexcept
        : capacity_(capacity < 92u ? capacity : 92u) {}

    /// <summary>取得条目数。</summary>
    /// <returns>条目数量。</returns>
    [[nodiscard]] SizeType Size() const noexcept { return entries_.size(); }

    /// <summary>取得容量。</summary>
    /// <returns>容量上限。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得被更高优先级覆盖的次数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Superseded() const noexcept { return superseded_; }

    /// <summary>登记键与优先级；同键只保留最高优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">优先级（越大越高）。</param>
    /// <returns>新键返回 true；被覆盖返回 false。</returns>
    bool Offer(Int64 key, Int64 priority)
    {
        for (Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                if (priority > entry.Priority)
                {
                    entry.Priority = priority;
                    ++superseded_;
                }
                return false;
            }
        }
        if (entries_.size() >= capacity_)
        {
            SizeType victim = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {
                if (entries_[i].Priority < entries_[victim].Priority) { victim = i; }
            }
            if (entries_[victim].Priority >= priority) { return false; }
            entries_[victim] = Entry{ key, priority };
            return true;
        }
        entries_.push_back(Entry{ key, priority });
        return true;
    }

    /// <summary>读取键的保留优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">输出优先级。</param>
    /// <returns>存在返回 true。</returns>
    [[nodiscard]] bool Best(Int64 key, Int64& priority) const noexcept
    {
        for (const Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                priority = entry.Priority;
                return true;
            }
        }
        return false;
    }

    /// <summary>取得最高优先级键。</summary>
    /// <returns>键值；空表返回 0。</returns>
    [[nodiscard]] Int64 TopKey() const noexcept
    {
        if (entries_.empty()) { return 0; }
        SizeType best = 0;
        for (SizeType i = 1; i < entries_.size(); ++i)
        {
            if (entries_[i].Priority > entries_[best].Priority) { best = i; }
        }
        return entries_[best].Key;
    }

    /// <summary>删除键。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>删除成功返回 true。</returns>
    bool Remove(Int64 key)
    {
        for (SizeType i = 0; i < entries_.size(); ++i)
        {
            if (entries_[i].Key == key)
            {
                entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        entries_.clear();
        superseded_ = 0;
    }

private:
    /// <summary>条目。</summary>
    struct Entry final
    {
        /// <summary>键。</summary>
        Int64 Key;
        /// <summary>优先级。</summary>
        Int64 Priority;
    };
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>条目表。</summary>
    std::vector<Entry> entries_;
    /// <summary>覆盖计数。</summary>
    SizeType superseded_ = 0;
};
/// <summary>分桶直方图 域的 BucketsShadowBuffer：读写分离双缓冲。</summary>
class BucketsShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit BucketsShadowBuffer(SizeType capacity = 92u) noexcept
        : capacity_(capacity < 92u ? capacity : 92u) {}

    /// <summary>取得单侧容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得已发布侧元素数。</summary>
    /// <returns>发布数量。</returns>
    [[nodiscard]] SizeType FrontSize() const noexcept { return front_.size(); }

    /// <summary>取得待发布元素数。</summary>
    /// <returns>写入数量。</returns>
    [[nodiscard]] SizeType PendingSize() const noexcept { return back_.size(); }

    /// <summary>取得累计发布次数。</summary>
    /// <returns>提交计数。</returns>
    [[nodiscard]] SizeType Commits() const noexcept { return commits_; }

    /// <summary>向待发布侧追加元素。</summary>
    /// <param name="value">元素值。</param>
    /// <returns>容量未满返回 true。</returns>
    bool Write(Int64 value)
    {
        if (back_.size() >= capacity_) { return false; }
        back_.push_back(value);
        return true;
    }

    /// <summary>把待发布侧发布为读侧（交换双缓冲）。</summary>
    void Commit()
    {
        front_.swap(back_);
        back_.clear();
        ++commits_;
    }

    /// <summary>读取已发布侧元素。</summary>
    /// <param name="index">下标。</param>
    /// <returns>元素值；越界返回 0。</returns>
    [[nodiscard]] Int64 Read(SizeType index) const noexcept
    {
        return index < front_.size() ? front_[index] : 0;
    }

    /// <summary>清空两侧。</summary>
    void Clear() noexcept
    {
        front_.clear();
        back_.clear();
        commits_ = 0;
    }

private:
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>已发布侧。</summary>
    std::vector<Int64> front_;
    /// <summary>待发布侧。</summary>
    std::vector<Int64> back_;
    /// <summary>提交计数。</summary>
    SizeType commits_ = 0;
};
/// <summary>分桶直方图 域的 BucketsChunkSplitter：定长分块与余量处理。</summary>
class BucketsChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit BucketsChunkSplitter(SizeType chunkSize = 16) noexcept
        : chunkSize_(chunkSize > 0 ? chunkSize : 1) {}

    /// <summary>取得块大小。</summary>
    /// <returns>块大小。</returns>
    [[nodiscard]] SizeType ChunkSize() const noexcept { return chunkSize_; }

    /// <summary>计算序列的完整块数。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>完整块数。</returns>
    [[nodiscard]] SizeType FullChunks(SizeType length) const noexcept
    {
        return length / chunkSize_;
    }

    /// <summary>计算末尾余量大小。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>余量字节数。</returns>
    [[nodiscard]] SizeType Remainder(SizeType length) const noexcept
    {
        return length % chunkSize_;
    }

    /// <summary>把文本切分为定长块（余量并入最后一块）。</summary>
    /// <param name="text">输入文本。</param>
    /// <returns>块列表。</returns>
    [[nodiscard]] std::vector<String> Split(const String& text) const
    {
        std::vector<String> chunks;
        if (text.Length() > 92u) { return chunks; }
        for (SizeType i = 0; i < text.Length(); i += chunkSize_)
        {
            const SizeType take = (i + chunkSize_ <= text.Length())
                ? chunkSize_ : text.Length() - i;
            chunks.push_back(text.SubString(i, take));
        }
        return chunks;
    }

    /// <summary>按块编号提取指定块。</summary>
    /// <param name="text">输入文本。</param>
    /// <param name="index">块编号。</param>
    /// <returns>块内容；越界返回空串。</returns>
    [[nodiscard]] String ChunkAt(const String& text, SizeType index) const
    {
        const SizeType start = index * chunkSize_;
        if (start >= text.Length()) { return String(); }
        const SizeType take = (start + chunkSize_ <= text.Length())
            ? chunkSize_ : text.Length() - start;
        return text.SubString(start, take);
    }

    /// <summary>取得块数量。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>块数（含余量块）。</returns>
    [[nodiscard]] SizeType ChunkCount(SizeType length) const noexcept
    {
        return length == 0u ? 0u : (length + chunkSize_ - 1u) / chunkSize_;
    }

private:
    /// <summary>块大小。</summary>
    SizeType chunkSize_;
};
/// <summary>分桶直方图 域的 BucketsHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class BucketsHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    BucketsHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 92u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 92u) { return false; }
        leaves_[index] = Fingerprint(value);
        if (leafCount_ <= index) { leafCount_ = index + 1u; }
        built_ = false;
        return true;
    }

    /// <summary>取得叶子数。</summary>
    /// <returns>叶子数量。</returns>
    [[nodiscard]] SizeType LeafCount() const noexcept { return leafCount_; }

    /// <summary>取得树高（0 表示无叶子）。</summary>
    /// <returns>树高。</returns>
    [[nodiscard]] SizeType Height() const noexcept
    {
        SizeType height = 0;
        SizeType level = leafCount_;
        while (level > 1u) { level = (level + 1u) / 2u; ++height; }
        return height;
    }

    /// <summary>构建内部节点指纹。</summary>
    void Build()
    {
        SizeType level = leafCount_;
        SizeType offset = 0;
        SizeType source = 0;
        for (SizeType i = 0; i < level; ++i) { nodes_[offset + i] = leaves_[i]; }
        while (level > 1u)
        {
            const SizeType next = (level + 1u) / 2u;
            for (SizeType i = 0; i < next; ++i)
            {
                const UInt64 left = nodes_[offset + i * 2u];
                const UInt64 right = (i * 2u + 1u < level)
                    ? nodes_[offset + i * 2u + 1u] : left;
                nodes_[offset + level + i] = Mix(left, right);
            }
            offset += level;
            level = next;
        }
        root_ = level == 0u ? 0u : nodes_[offset];
        built_ = true;
    }

    /// <summary>取得根指纹（未构建时先构建）。</summary>
    /// <returns>根指纹值。</returns>
    [[nodiscard]] UInt64 Root()
    {
        if (!built_) { Build(); }
        return root_;
    }

    /// <summary>取得指定叶子的指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <returns>指纹值；越界返回 0。</returns>
    [[nodiscard]] UInt64 LeafHash(SizeType index) const noexcept
    {
        return index < 92u ? leaves_[index] : 0u;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        leafCount_ = 0;
        root_ = 0;
        built_ = false;
    }

private:
    /// <summary>计算 64 位 FNV-1a 指纹。</summary>
    /// <param name="value">整数值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 value) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(value >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>混合两个子节点指纹。</summary>
    /// <param name="left">左指纹。</param>
    /// <param name="right">右指纹。</param>
    /// <returns>父指纹。</returns>
    [[nodiscard]] static UInt64 Mix(UInt64 left, UInt64 right) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(left >> (i * 8));
            hash *= 1099511628211ULL;
        }
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(right >> (i * 8));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>叶子指纹。</summary>
    UInt64 leaves_[92] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[92 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 236：Fingerprint · 指纹去重
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0236
{
/// <summary>指纹去重 域的 FingerprintBatchAggregator：按条数预算聚批。</summary>
class FingerprintBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit FingerprintBatchAggregator(SizeType batchSize = 115u) noexcept
        : batchSize_(batchSize < 115u ? batchSize : 115u) {}

    /// <summary>取得单批上限。</summary>
    /// <returns>批大小。</returns>
    [[nodiscard]] SizeType BatchSize() const noexcept { return batchSize_; }

    /// <summary>取得待发送条数。</summary>
    /// <returns>缓冲中的条数。</returns>
    [[nodiscard]] SizeType Pending() const noexcept { return pending_.size(); }

    /// <summary>取得累计完成的批数。</summary>
    /// <returns>已取出的批数。</returns>
    [[nodiscard]] SizeType Batches() const noexcept { return batches_; }

    /// <summary>加入一条负载；超出批预算返回 false。</summary>
    /// <param name="payload">负载数值。</param>
    /// <returns>加入成功返回 true。</returns>
    bool Add(Int64 payload)
    {
        if (pending_.size() >= batchSize_) { return false; }
        pending_.push_back(payload);
        ++accepted_;
        return true;
    }

    /// <summary>缓冲满时取出整批，否则返回空批。</summary>
    /// <returns>整批负载数组；未满时为空。</returns>
    [[nodiscard]] std::vector<Int64> TakeIfFull()
    {
        if (pending_.size() < batchSize_) { return {}; }
        return Take();
    }

    /// <summary>取出当前缓冲作为一批（可为部分批）。</summary>
    /// <returns>批内负载数组。</returns>
    [[nodiscard]] std::vector<Int64> Take()
    {
        std::vector<Int64> batch;
        batch.swap(pending_);
        if (!batch.empty()) { ++batches_; }
        return batch;
    }

    /// <summary>取得累计接受条数。</summary>
    /// <returns>总条数。</returns>
    [[nodiscard]] SizeType Accepted() const noexcept { return accepted_; }

    /// <summary>清空缓冲并重置统计。</summary>
    void Reset() noexcept
    {
        pending_.clear();
        batches_ = 0;
        accepted_ = 0;
    }

private:
    /// <summary>单批上限。</summary>
    SizeType batchSize_;
    /// <summary>待发送缓冲。</summary>
    std::vector<Int64> pending_;
    /// <summary>完成批数。</summary>
    SizeType batches_ = 0;
    /// <summary>累计接受条数。</summary>
    SizeType accepted_ = 0;
};
/// <summary>指纹去重 域的 FingerprintDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class FingerprintDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit FingerprintDedupWindow(SizeType capacity = 115u) noexcept
        : capacity_(capacity < 115u ? capacity : 115u) {}

    /// <summary>取得窗口容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得窗口内键数。</summary>
    /// <returns>键数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得判定为重复的次数。</summary>
    /// <returns>重复计数。</returns>
    [[nodiscard]] SizeType Duplicates() const noexcept { return duplicates_; }

    /// <summary>取得窗口接受的唯一键次数。</summary>
    /// <returns>唯一计数。</returns>
    [[nodiscard]] SizeType Uniques() const noexcept { return uniques_; }

    /// <summary>判断键在窗口内是否首次出现并记录。</summary>
    /// <param name="key">键值。</param>
    /// <returns>首次出现返回 true；重复返回 false。</returns>
    /// <remarks>用 64 位指纹表做 O(1) 成员判定，环形缓冲维护淘汰顺序。</remarks>
    bool Seen(Int64 key)
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < tableSize_; ++probe)
        {
            const SizeType slot =
                static_cast<SizeType>((fingerprint + static_cast<UInt64>(probe)) &
                                      (tableSize_ - 1u));
            if (!occupied_[slot])
            {
                Insert(key, fingerprint, slot);
                ++uniques_;
                return true;
            }
            if (fingerprints_[slot] == fingerprint &&
                ring_[ringIndex_[slot]] == key)
            {
                ++duplicates_;
                return false;
            }
        }
        return false;
    }

    /// <summary>清空窗口与统计。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < tableSize_; ++i) { occupied_[i] = 0; }
        head_ = 0;
        count_ = 0;
        duplicates_ = 0;
        uniques_ = 0;
    }

private:
    /// <summary>计算键的 64 位 FNV-1a 指纹。</summary>
    /// <param name="key">键值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>把新键写入环形缓冲并在指纹表中登记。</summary>
    /// <param name="key">键值。</param>
    /// <param name="fingerprint">键指纹。</param>
    /// <param name="slot">指纹表空闲槽位。</param>
    void Insert(Int64 key, UInt64 fingerprint, SizeType slot)
    {
        SizeType ringSlot = 0;
        if (count_ < capacity_)
        {
            ringSlot = (head_ + count_) % capacity_;
            ++count_;
        }
        else
        {
            // 淘汰最旧键：先释放它的指纹槽，再复用环形槽位。
            ringSlot = head_;
            const SizeType oldSlot = slotOfRing_[ringSlot];
            occupied_[oldSlot] = 0;
            head_ = (head_ + 1u) % capacity_;
        }
        ring_[ringSlot] = key;
        occupied_[slot] = 1;
        fingerprints_[slot] = fingerprint;
        ringIndex_[slot] = ringSlot;
        slotOfRing_[ringSlot] = slot;
    }

    /// <summary>窗口容量。</summary>
    SizeType capacity_;
    /// <summary>环形键缓冲。</summary>
    std::vector<Int64> ring_ =
        std::vector<Int64>(static_cast<SizeType>(115u < 4096u ? 115u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(115u < 4096u ? 115u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>指纹去重 域的 FingerprintPercentileTracker：定宽直方图近似分位数。</summary>
class FingerprintPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 115)。</summary>
    FingerprintPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 115; }

    /// <summary>取得已统计样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return total_; }

    /// <summary>取得溢出样本数（值超出值域）。</summary>
    /// <returns>溢出计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return overflow_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">非负样本值。</param>
    void Add(Int64 value)
    {
        // 负值经补码转换后必然大于等于值域上界，与溢出共用一条无符号比较。
        const UInt64 normalized = static_cast<UInt64>(value);
        if (normalized >= static_cast<UInt64>(115))
        {
            ++overflow_;
            ++total_;
            return;
        }
        ++buckets_[static_cast<SizeType>(value)];
        ++total_;
    }

    /// <summary>取近似分位数：返回累积计数达到 p 的最小桶下标。</summary>
    /// <param name="percent">0..100 的百分位。</param>
    /// <returns>桶下标；无样本返回 -1。</returns>
    [[nodiscard]] Int64 Percentile(SizeType percent) const
    {
        if (total_ == 0 || percent > 100u) { return -1; }
        const SizeType target = (total_ * percent + 99u) / 100u;
        SizeType cumulative = 0;
        for (SizeType i = 0; i < static_cast<SizeType>(115); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(115) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(115) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(115); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[115] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>指纹去重 域的 FingerprintLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class FingerprintLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（115 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    FingerprintLeakyBucket(SizeType capacity = 115u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 115u ? capacity : 115u)),
          leak_(leakPerTick > 0 ? leakPerTick : 1) {}

    /// <summary>取得当前水位。</summary>
    /// <returns>水位值。</returns>
    [[nodiscard]] Int64 Level() const noexcept { return level_; }

    /// <summary>取得桶容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] Int64 Capacity() const noexcept { return capacity_; }

    /// <summary>尝试取水；水位不足时拒绝。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>成功扣减返回 true。</returns>
    bool TryConsume(Int64 amount)
    {
        if (amount < 0 || level_ < amount) { return false; }
        level_ -= amount;
        ++consumed_;
        return true;
    }

    /// <summary>推进入水并滴漏。</summary>
    /// <param name="inflow">本次入水量。</param>
    /// <param name="ticks">经过的滴漏步数。</param>
    void Tick(Int64 inflow, Int64 ticks = 1)
    {
        Int64 leaked = leak_ * (ticks > 0 ? ticks : 1);
        level_ += inflow;
        if (level_ > capacity_) { level_ = capacity_; ++dropped_; }
        level_ -= leaked;
        if (level_ < 0) { level_ = 0; }
    }

    /// <summary>取得溢出丢弃量。</summary>
    /// <returns>丢弃计数。</returns>
    [[nodiscard]] Int64 Dropped() const noexcept { return dropped_; }

    /// <summary>取得累计取水量。</summary>
    /// <returns>取水计数。</returns>
    [[nodiscard]] Int64 Consumed() const noexcept { return consumed_; }

    /// <summary>清空水位与统计。</summary>
    void Reset() noexcept
    {
        level_ = 0;
        dropped_ = 0;
        consumed_ = 0;
    }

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
};
/// <summary>指纹去重 域的 FingerprintWeightedRoundRobin：加权轮询选择器。</summary>
class FingerprintWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    FingerprintWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 115u) { return false; }
        candidates_.push_back(Candidate{ weight, weight });
        total_ += weight;
        return true;
    }

    /// <summary>取得候选数量。</summary>
    /// <returns>候选个数。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return candidates_.size(); }

    /// <summary>取得总权重。</summary>
    /// <returns>权重和。</returns>
    [[nodiscard]] SizeType TotalWeight() const noexcept { return total_; }

    /// <summary>按加权轮询选取候选下标（平滑权重递减算法）。</summary>
    /// <returns>候选下标；无候选返回 -1。</returns>
    [[nodiscard]] Int32 Pick()
    {
        if (candidates_.empty()) { return -1; }
        SizeType best = 0;
        for (SizeType i = 0; i < candidates_.size(); ++i)
        {
            candidates_[i].Current += candidates_[i].Weight;
            if (candidates_[i].Current > candidates_[best].Current) { best = i; }
        }
        candidates_[best].Current -= total_;
        ++picks_;
        return static_cast<Int32>(best);
    }

    /// <summary>取得累计选取次数。</summary>
    /// <returns>选取计数。</returns>
    [[nodiscard]] SizeType Picks() const noexcept { return picks_; }

    /// <summary>清空候选。</summary>
    void Clear() noexcept
    {
        candidates_.clear();
        total_ = 0;
        picks_ = 0;
    }

private:
    /// <summary>候选条目。</summary>
    struct Candidate final
    {
        /// <summary>静态权重。</summary>
        SizeType Weight;
        /// <summary>平滑当前权重。</summary>
        SizeType Current;
    };
    /// <summary>候选列表。</summary>
    std::vector<Candidate> candidates_;
    /// <summary>总权重。</summary>
    SizeType total_ = 0;
    /// <summary>选取计数。</summary>
    SizeType picks_ = 0;
};
/// <summary>指纹去重 域的 FingerprintRingJournal：带序号的环形追加日志。</summary>
class FingerprintRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit FingerprintRingJournal(SizeType capacity = 115u) noexcept
        : capacity_(capacity < 115u ? capacity : 115u) {}

    /// <summary>取得槽数。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得最新序号（从 1 开始，0 表示空日志）。</summary>
    /// <returns>最新序号。</returns>
    [[nodiscard]] UInt64 LatestSeq() const noexcept { return latest_; }

    /// <summary>取得被覆盖的条目数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Overwritten() const noexcept { return overwritten_; }

    /// <summary>追加一条记录并返回其序号。</summary>
    /// <param name="payload">记录负载。</param>
    /// <returns>新序号。</returns>
    UInt64 Append(Int64 payload)
    {
        ++latest_;
        const SizeType slot = static_cast<SizeType>((latest_ - 1u) % capacity_);
        if (filled_ == capacity_) { ++overwritten_; }
        else { ++filled_; }
        slots_[slot] = payload;
        return latest_;
    }

    /// <summary>按序号读取记录。</summary>
    /// <param name="seq">条目序号。</param>
    /// <param name="output">输出负载。</param>
    /// <returns>序号仍在窗口内返回 true。</returns>
    [[nodiscard]] bool At(UInt64 seq, Int64& output) const
    {
        if (seq == 0 || seq > latest_ || latest_ - seq >= capacity_)
        {
            return false;
        }
        const SizeType slot = static_cast<SizeType>((seq - 1u) % capacity_);
        output = slots_[slot];
        return true;
    }

    /// <summary>清空日志。</summary>
    void Clear() noexcept
    {
        latest_ = 0;
        filled_ = 0;
        overwritten_ = 0;
    }

private:
    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>环形槽数据。</summary>
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(115u < 4096u ? 115u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>指纹去重 域的 FingerprintDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class FingerprintDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    FingerprintDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 115）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 115u) { return false; }
        Int64 previous = 0;
        for (Int64 value : values)
        {
            const Int64 delta = value - previous;
            previous = value;
            const UInt64 zigzag = static_cast<UInt64>((delta << 1) ^ (delta >> 63));
            UInt64 rest = zigzag;
            while (rest >= 0x80u)
            {
                output.push_back(static_cast<UInt8>((rest & 0x7Fu) | 0x80u));
                rest >>= 7;
            }
            output.push_back(static_cast<UInt8>(rest));
        }
        return true;
    }

    /// <summary>从字节流解码回整数序列。</summary>
    /// <param name="bytes">编码字节流。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] bool Decode(const std::vector<UInt8>& bytes,
                              std::vector<Int64>& output) const
    {
        output.clear();
        Int64 previous = 0;
        SizeType i = 0;
        while (i < bytes.size())
        {
            UInt64 zigzag = 0;
            int shift = 0;
            while (i < bytes.size())
            {
                const UInt8 byte = bytes[i++];
                zigzag |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { break; }
                shift += 7;
                if (shift > 63) { return false; }
            }
            const Int64 delta = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1u) + 1u));
            previous += delta;
            output.push_back(previous);
        }
        return true;
    }

    /// <summary>记录一次编码的字节长度（供统计用）。</summary>
    /// <param name="bytes">编码结果长度。</param>
    void NoteEncoded(SizeType bytes) noexcept { lastBytes_ = bytes; }

    /// <summary>取得编码上限。</summary>
    /// <returns>序列长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 115u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>指纹去重 域的 FingerprintBitPacker：定宽位打包与解包。</summary>
class FingerprintBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    FingerprintBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 115u; }

    /// <summary>计算容纳 maxValue 所需位宽。</summary>
    /// <param name="maxValue">最大非负值。</param>
    /// <returns>位宽（0 值至少 1 位）。</returns>
    [[nodiscard]] static SizeType BitsFor(UInt32 maxValue) noexcept
    {
        SizeType bits = 1;
        while (maxValue > 1u) { maxValue >>= 1; ++bits; }
        return bits;
    }

    /// <summary>按固定位宽把无符号序列打包为字节流。</summary>
    /// <param name="values">输入值序列。</param>
    /// <param name="bits">位宽（1..32）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>打包成功返回 true。</returns>
    [[nodiscard]] static bool Pack(const std::vector<UInt32>& values, SizeType bits,
                                   std::vector<UInt8>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || values.size() > 115u) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        for (UInt32 value : values)
        {
            accumulator |= static_cast<UInt64>(value) << used;
            used += bits;
            while (used >= 8u)
            {
                output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                accumulator >>= 8;
                used -= 8u;
            }
        }
        if (used > 0u) { output.push_back(static_cast<UInt8>(accumulator & 0xFFu)); }
        return true;
    }

    /// <summary>按固定位宽从字节流解包出序列。</summary>
    /// <param name="bytes">打包字节流。</param>
    /// <param name="count">期望元素个数。</param>
    /// <param name="bits">位宽。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解包成功返回 true。</returns>
    [[nodiscard]] static bool Unpack(const std::vector<UInt8>& bytes, SizeType count,
                                     SizeType bits, std::vector<UInt32>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || count > 115u) { return false; }
        const SizeType need = (count * bits + 7u) / 8u;
        if (bytes.size() < need) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        SizeType index = 0;
        for (UInt8 byte : bytes)
        {
            accumulator |= static_cast<UInt64>(byte) << used;
            used += 8u;
            while (used >= bits && index < count)
            {
                const UInt64 mask = bits >= 64u ? ~0ULL : ((1ULL << bits) - 1u);
                output.push_back(static_cast<UInt32>(accumulator & mask));
                accumulator >>= bits;
                used -= bits;
                ++index;
            }
        }
        return index == count;
    }
};
/// <summary>指纹去重 域的 FingerprintRunLengthCodec：字节游程编码与解码。</summary>
class FingerprintRunLengthCodec final
{
public:
    /// <summary>游程条目。</summary>
    struct Run final
    {
        /// <summary>字节值。</summary>
        UInt8 Value = 0;
        /// <summary>重复次数（1..255）。</summary>
        SizeType Count = 0;
    };

    /// <summary>构造编解码器。</summary>
    FingerprintRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 115u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 115u) { return false; }
        SizeType i = 0;
        while (i < data.size())
        {
            const UInt8 value = data[i];
            SizeType count = 1;
            while (i + count < data.size() && data[i + count] == value && count < 255u)
            {
                ++count;
            }
            runs.push_back(Run{ value, count });
            i += count;
        }
        return true;
    }

    /// <summary>从游程列表还原字节序列。</summary>
    /// <param name="runs">游程列表。</param>
    /// <param name="output">输出字节。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] static bool Decode(const std::vector<Run>& runs,
                                     std::vector<UInt8>& output)
    {
        output.clear();
        for (const Run& run : runs)
        {
            if (run.Count == 0 || run.Count > 255u) { return false; }
            output.insert(output.end(), run.Count, run.Value);
        }
        return output.size() <= 115u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>指纹去重 域的 FingerprintTopKSelector：有界 Top-K 大顶堆。</summary>
class FingerprintTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 115）。</param>
    explicit FingerprintTopKSelector(SizeType k = 8) noexcept
        : k_(k < 115u ? k : 115u) {}

    /// <summary>取得 K 值。</summary>
    /// <returns>保留条数。</returns>
    [[nodiscard]] SizeType K() const noexcept { return k_; }

    /// <summary>取得已加入样本数。</summary>
    /// <returns>样本总数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Push(Int64 value)
    {
        ++total_;
        if (heap_.size() < k_)
        {
            heap_.push_back(value);
            SiftUp(heap_.size() - 1u);
            return;
        }
        if (heap_.empty() || value <= heap_[0]) { return; }
        heap_[0] = value;
        SiftDown(0);
    }

    /// <summary>取得当前 Top-K（未排序，堆序）。</summary>
    /// <returns>样本数组。</returns>
    [[nodiscard]] const std::vector<Int64>& Items() const noexcept { return heap_; }

    /// <summary>取得当前最小门槛值（堆顶）。</summary>
    /// <returns>门槛值；无样本返回 0。</returns>
    [[nodiscard]] Int64 Threshold() const noexcept
    {
        return heap_.empty() ? 0 : heap_[0];
    }

    /// <summary>清空样本。</summary>
    void Reset() noexcept
    {
        heap_.clear();
        total_ = 0;
    }

private:
    /// <summary>上浮调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftUp(SizeType index)
    {
        while (index > 0u)
        {
            const SizeType parent = (index - 1u) / 2u;
            if (heap_[parent] <= heap_[index]) { break; }
            std::swap(heap_[parent], heap_[index]);
            index = parent;
        }
    }

    /// <summary>下沉调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftDown(SizeType index)
    {
        for (;;)
        {
            const SizeType left = index * 2u + 1u;
            const SizeType right = left + 1u;
            SizeType smallest = index;
            if (left < heap_.size() && heap_[left] < heap_[smallest]) { smallest = left; }
            if (right < heap_.size() && heap_[right] < heap_[smallest]) { smallest = right; }
            if (smallest == index) { break; }
            std::swap(heap_[smallest], heap_[index]);
            index = smallest;
        }
    }

    /// <summary>保留条数。</summary>
    SizeType k_;
    /// <summary>小顶堆（堆顶为当前第 K 大）。</summary>
    std::vector<Int64> heap_;
    /// <summary>样本总数。</summary>
    SizeType total_ = 0;
};
/// <summary>指纹去重 域的 FingerprintMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class FingerprintMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    FingerprintMovingVariance() noexcept = default;

    /// <summary>取得样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得当前均值。</summary>
    /// <returns>均值；无样本为 0。</returns>
    [[nodiscard]] Float64 Mean() const noexcept
    {
        return count_ == 0u ? 0.0 : sum_ / static_cast<Float64>(count_);
    }

    /// <summary>取得样本方差（无偏，n-1）。</summary>
    /// <returns>方差；样本数不足 2 时为 0。</returns>
    [[nodiscard]] Float64 Variance() const noexcept
    {
        if (count_ < 2u) { return 0.0; }
        const Float64 count = static_cast<Float64>(count_);
        const Float64 mean = sum_ / count;
        const Float64 total = sumSq_ - count * mean * mean;
        const Float64 value = total / (count - 1.0);
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>取得总体方差（n）。</summary>
    /// <returns>方差。</returns>
    [[nodiscard]] Float64 PopulationVariance() const noexcept
    {
        if (count_ == 0u) { return 0.0; }
        const Float64 mean = sum_ / static_cast<Float64>(count_);
        const Float64 value = sumSq_ / static_cast<Float64>(count_) - mean * mean;
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>加入一个样本（单遍累加，无逐样本依赖链）。</summary>
    /// <param name="value">样本值。</param>
    void Push(Float64 value)
    {
        sum_ += value;
        sumSq_ += value * value;
        ++count_;
    }

    /// <summary>合并另一个统计器。</summary>
    /// <param name="other">另一统计器。</param>
    void Merge(const FingerprintMovingVariance& other)
    {
        sum_ += other.sum_;
        sumSq_ += other.sumSq_;
        count_ += other.count_;
    }

    /// <summary>清空统计。</summary>
    void Reset() noexcept
    {
        sum_ = 0.0;
        sumSq_ = 0.0;
        count_ = 0;
    }

private:
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
    /// <summary>样本和。</summary>
    Float64 sum_ = 0.0;
    /// <summary>样本平方和。</summary>
    Float64 sumSq_ = 0.0;
};
/// <summary>指纹去重 域的 FingerprintExponentialSmoother：指数加权滑动平均。</summary>
class FingerprintExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit FingerprintExponentialSmoother(Float64 alpha = 0.5) noexcept
        : alpha_(alpha > 0.0 && alpha <= 1.0 ? alpha : 0.5) {}

    /// <summary>取得平滑系数。</summary>
    /// <returns>系数值。</returns>
    [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

    /// <summary>取得当前平滑值。</summary>
    /// <returns>平滑值；未初始化为 0。</returns>
    [[nodiscard]] Float64 Value() const noexcept { return value_; }

    /// <summary>判断是否已有样本。</summary>
    /// <returns>已喂入样本返回 true。</returns>
    [[nodiscard]] bool HasValue() const noexcept { return primed_; }

    /// <summary>取得累计喂入样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>喂入一个新样本。</summary>
    /// <param name="sample">样本值。</param>
    void Push(Float64 sample)
    {
        if (!primed_)
        {
            value_ = sample;
            primed_ = true;
        }
        else
        {
            value_ = alpha_ * sample + (1.0 - alpha_) * value_;
        }
        ++count_;
    }

    /// <summary>重置并指定种子值。</summary>
    /// <param name="seed">初始平滑值。</param>
    void Reset(Float64 seed = 0.0) noexcept
    {
        value_ = seed;
        primed_ = seed != 0.0;
        count_ = 0;
    }

    /// <summary>取得平滑上限（与 115 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 115u; }

private:
    /// <summary>平滑系数。</summary>
    Float64 alpha_;
    /// <summary>当前平滑值。</summary>
    Float64 value_ = 0.0;
    /// <summary>是否已初始化。</summary>
    bool primed_ = false;
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
};
/// <summary>指纹去重 域的 FingerprintHistogramBuckets：等距分桶直方图。</summary>
class FingerprintHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    FingerprintHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(115))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(115);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 115u; }

    /// <summary>取得桶宽。</summary>
    /// <returns>每桶宽度。</returns>
    [[nodiscard]] Float64 Width() const noexcept { return width_; }

    /// <summary>取得下界。</summary>
    /// <returns>下界。</returns>
    [[nodiscard]] Float64 Lower() const noexcept { return lower_; }

    /// <summary>取得落入桶内的样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType InnerCount() const noexcept { return inner_; }

    /// <summary>取得低于下界的样本数。</summary>
    /// <returns>下溢计数。</returns>
    [[nodiscard]] SizeType Underflow() const noexcept { return under_; }

    /// <summary>取得高于上界的样本数。</summary>
    /// <returns>上溢计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return over_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Add(Float64 value)
    {
        if (value < lower_) { ++under_; return; }
        if (value >= upper_) { ++over_; return; }
        SizeType index = static_cast<SizeType>((value - lower_) / width_);
        if (index >= 115u) { index = 115u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 115u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 115u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 115u; ++i) { buckets_[i] = 0; }
        inner_ = 0;
        under_ = 0;
        over_ = 0;
    }

private:
    /// <summary>下界。</summary>
    Float64 lower_;
    /// <summary>上界。</summary>
    Float64 upper_;
    /// <summary>桶宽。</summary>
    Float64 width_ = 1.0;
    /// <summary>桶计数。</summary>
    SizeType buckets_[115] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>指纹去重 域的 FingerprintUniqueCounter：基于指纹表的近似去重计数。</summary>
class FingerprintUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 115）。</param>
    explicit FingerprintUniqueCounter(SizeType capacity = 115u) noexcept
        : capacity_(capacity < 115u ? capacity : 115u) {}

    /// <summary>取得去重结果。</summary>
    /// <returns>唯一指纹数。</returns>
    [[nodiscard]] SizeType Unique() const noexcept { return unique_; }

    /// <summary>取得喂入总数。</summary>
    /// <returns>喂入计数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>取得指纹槽数。</summary>
    /// <returns>容量。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>判断是否已饱和（无法再登记新指纹）。</summary>
    /// <returns>饱和返回 true。</returns>
    [[nodiscard]] bool Saturated() const noexcept { return saturated_; }

    /// <summary>喂入一个键，按 64 位指纹登记。</summary>
    /// <param name="key">整数键。</param>
    void Add(Int64 key)
    {
        ++total_;
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (slots_[slot] == fingerprint) { return; }
            if (!used_[slot])
            {
                used_[slot] = true;
                slots_[slot] = fingerprint;
                ++unique_;
                if (unique_ == capacity_) { saturated_ = true; }
                return;
            }
        }
        saturated_ = true;
    }

    /// <summary>判断键的指纹是否已登记。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>已登记返回 true。</returns>
    [[nodiscard]] bool Contains(Int64 key) const noexcept
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (!used_[slot]) { return false; }
            if (slots_[slot] == fingerprint) { return true; }
        }
        return false;
    }

    /// <summary>清空指纹表。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < capacity_; ++i) { used_[i] = false; }
        unique_ = 0;
        total_ = 0;
        saturated_ = false;
    }

private:
    /// <summary>计算键的 FNV-1a 64 位指纹。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>指纹值。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>指纹槽。</summary>
    std::vector<UInt64> slots_ = std::vector<UInt64>(115u < 4096u ? 115u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(115u < 4096u ? 115u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>指纹去重 域的 FingerprintLeaseManager：时间片租约授予与回收。</summary>
class FingerprintLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 115）。</param>
    explicit FingerprintLeaseManager(SizeType maxActive = 115u) noexcept
        : maxActive_(maxActive < 115u ? maxActive : 115u) {}

    /// <summary>取得最大并发租约数。</summary>
    /// <returns>上限值。</returns>
    [[nodiscard]] SizeType MaxActive() const noexcept { return maxActive_; }

    /// <summary>取得当前活跃租约数。</summary>
    /// <returns>活跃数量。</returns>
    [[nodiscard]] SizeType Active() const noexcept { return leases_.size(); }

    /// <summary>取得累计过期租约数。</summary>
    /// <returns>过期计数。</returns>
    [[nodiscard]] SizeType Expired() const noexcept { return expired_; }

    /// <summary>授予租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="ttl">存活时长（tick 数）。</param>
    /// <returns>授予成功返回 true。</returns>
    bool Grant(Int64 holder, Int64 ttl)
    {
        if (ttl <= 0 || leases_.size() >= maxActive_) { return false; }
        leases_.push_back(Lease{ holder, ttl });
        ++granted_;
        return true;
    }

    /// <summary>续租指定持有者的全部租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="extra">续期时长。</param>
    /// <returns>至少续约一条返回 true。</returns>
    bool Renew(Int64 holder, Int64 extra)
    {
        bool renewed = false;
        for (Lease& lease : leases_)
        {
            if (lease.Holder == holder)
            {
                lease.Ticks += extra;
                renewed = true;
            }
        }
        return renewed;
    }

    /// <summary>推进一个时间片，回收到期租约。</summary>
    void Tick()
    {
        SizeType write = 0;
        for (SizeType i = 0; i < leases_.size(); ++i)
        {
            if (leases_[i].Ticks > 1) { leases_[i].Ticks -= 1; }
            else { ++expired_; continue; }
            leases_[write++] = leases_[i];
        }
        leases_.resize(write);
    }

    /// <summary>判断持有者是否持有活跃租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <returns>持有返回 true。</returns>
    [[nodiscard]] bool Holds(Int64 holder) const noexcept
    {
        for (const Lease& lease : leases_)
        {
            if (lease.Holder == holder) { return true; }
        }
        return false;
    }

    /// <summary>取得累计授予次数。</summary>
    /// <returns>授予计数。</returns>
    [[nodiscard]] SizeType Granted() const noexcept { return granted_; }

    /// <summary>清空租约。</summary>
    void Clear() noexcept
    {
        leases_.clear();
        expired_ = 0;
        granted_ = 0;
    }

private:
    /// <summary>租约条目。</summary>
    struct Lease final
    {
        /// <summary>持有者编号。</summary>
        Int64 Holder;
        /// <summary>剩余存活时长。</summary>
        Int64 Ticks;
    };
    /// <summary>最大并发数。</summary>
    SizeType maxActive_;
    /// <summary>活跃租约。</summary>
    std::vector<Lease> leases_;
    /// <summary>过期计数。</summary>
    SizeType expired_ = 0;
    /// <summary>授予计数。</summary>
    SizeType granted_ = 0;
};
/// <summary>指纹去重 域的 FingerprintQuotaTracker：周期配额窗口。</summary>
class FingerprintQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    FingerprintQuotaTracker(Int64 quota = 115, Int64 windowTicks = 100) noexcept
        : quota_(quota), window_(windowTicks > 0 ? windowTicks : 1) {}

    /// <summary>取得配额上限。</summary>
    /// <returns>配额值。</returns>
    [[nodiscard]] Int64 Quota() const noexcept { return quota_; }

    /// <summary>取得窗口长度。</summary>
    /// <returns>窗口 tick 数。</returns>
    [[nodiscard]] Int64 Window() const noexcept { return window_; }

    /// <summary>取得本窗口已用量。</summary>
    /// <returns>已用量。</returns>
    [[nodiscard]] Int64 Used() const noexcept { return used_; }

    /// <summary>取得本窗口剩余量。</summary>
    /// <returns>剩余量。</returns>
    [[nodiscard]] Int64 Remaining() const noexcept
    {
        return used_ >= quota_ ? 0 : quota_ - used_;
    }

    /// <summary>取得历史窗口数。</summary>
    /// <returns>窗口轮转次数。</returns>
    [[nodiscard]] SizeType Windows() const noexcept { return windows_; }

    /// <summary>在当前窗口内消耗配额。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>配额足够返回 true。</returns>
    bool Consume(Int64 amount)
    {
        if (amount < 0 || used_ + amount > quota_) { return false; }
        used_ += amount;
        return true;
    }

    /// <summary>推进时间并在窗口滚动时重置配额。</summary>
    /// <param name="ticks">经过的 tick 数。</param>
    void Tick(Int64 ticks = 1)
    {
        if (ticks <= 0) { return; }
        elapsed_ += ticks;
        while (elapsed_ >= window_)
        {
            elapsed_ -= window_;
            used_ = 0;
            ++windows_;
        }
    }

    /// <summary>重置统计。</summary>
    void Reset() noexcept
    {
        used_ = 0;
        elapsed_ = 0;
        windows_ = 0;
    }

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
};
/// <summary>指纹去重 域的 FingerprintPriorityDeduper：按优先级保留的去重表。</summary>
class FingerprintPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit FingerprintPriorityDeduper(SizeType capacity = 115u) noexcept
        : capacity_(capacity < 115u ? capacity : 115u) {}

    /// <summary>取得条目数。</summary>
    /// <returns>条目数量。</returns>
    [[nodiscard]] SizeType Size() const noexcept { return entries_.size(); }

    /// <summary>取得容量。</summary>
    /// <returns>容量上限。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得被更高优先级覆盖的次数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Superseded() const noexcept { return superseded_; }

    /// <summary>登记键与优先级；同键只保留最高优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">优先级（越大越高）。</param>
    /// <returns>新键返回 true；被覆盖返回 false。</returns>
    bool Offer(Int64 key, Int64 priority)
    {
        for (Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                if (priority > entry.Priority)
                {
                    entry.Priority = priority;
                    ++superseded_;
                }
                return false;
            }
        }
        if (entries_.size() >= capacity_)
        {
            SizeType victim = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {
                if (entries_[i].Priority < entries_[victim].Priority) { victim = i; }
            }
            if (entries_[victim].Priority >= priority) { return false; }
            entries_[victim] = Entry{ key, priority };
            return true;
        }
        entries_.push_back(Entry{ key, priority });
        return true;
    }

    /// <summary>读取键的保留优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">输出优先级。</param>
    /// <returns>存在返回 true。</returns>
    [[nodiscard]] bool Best(Int64 key, Int64& priority) const noexcept
    {
        for (const Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                priority = entry.Priority;
                return true;
            }
        }
        return false;
    }

    /// <summary>取得最高优先级键。</summary>
    /// <returns>键值；空表返回 0。</returns>
    [[nodiscard]] Int64 TopKey() const noexcept
    {
        if (entries_.empty()) { return 0; }
        SizeType best = 0;
        for (SizeType i = 1; i < entries_.size(); ++i)
        {
            if (entries_[i].Priority > entries_[best].Priority) { best = i; }
        }
        return entries_[best].Key;
    }

    /// <summary>删除键。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>删除成功返回 true。</returns>
    bool Remove(Int64 key)
    {
        for (SizeType i = 0; i < entries_.size(); ++i)
        {
            if (entries_[i].Key == key)
            {
                entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        entries_.clear();
        superseded_ = 0;
    }

private:
    /// <summary>条目。</summary>
    struct Entry final
    {
        /// <summary>键。</summary>
        Int64 Key;
        /// <summary>优先级。</summary>
        Int64 Priority;
    };
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>条目表。</summary>
    std::vector<Entry> entries_;
    /// <summary>覆盖计数。</summary>
    SizeType superseded_ = 0;
};
/// <summary>指纹去重 域的 FingerprintShadowBuffer：读写分离双缓冲。</summary>
class FingerprintShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit FingerprintShadowBuffer(SizeType capacity = 115u) noexcept
        : capacity_(capacity < 115u ? capacity : 115u) {}

    /// <summary>取得单侧容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得已发布侧元素数。</summary>
    /// <returns>发布数量。</returns>
    [[nodiscard]] SizeType FrontSize() const noexcept { return front_.size(); }

    /// <summary>取得待发布元素数。</summary>
    /// <returns>写入数量。</returns>
    [[nodiscard]] SizeType PendingSize() const noexcept { return back_.size(); }

    /// <summary>取得累计发布次数。</summary>
    /// <returns>提交计数。</returns>
    [[nodiscard]] SizeType Commits() const noexcept { return commits_; }

    /// <summary>向待发布侧追加元素。</summary>
    /// <param name="value">元素值。</param>
    /// <returns>容量未满返回 true。</returns>
    bool Write(Int64 value)
    {
        if (back_.size() >= capacity_) { return false; }
        back_.push_back(value);
        return true;
    }

    /// <summary>把待发布侧发布为读侧（交换双缓冲）。</summary>
    void Commit()
    {
        front_.swap(back_);
        back_.clear();
        ++commits_;
    }

    /// <summary>读取已发布侧元素。</summary>
    /// <param name="index">下标。</param>
    /// <returns>元素值；越界返回 0。</returns>
    [[nodiscard]] Int64 Read(SizeType index) const noexcept
    {
        return index < front_.size() ? front_[index] : 0;
    }

    /// <summary>清空两侧。</summary>
    void Clear() noexcept
    {
        front_.clear();
        back_.clear();
        commits_ = 0;
    }

private:
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>已发布侧。</summary>
    std::vector<Int64> front_;
    /// <summary>待发布侧。</summary>
    std::vector<Int64> back_;
    /// <summary>提交计数。</summary>
    SizeType commits_ = 0;
};
/// <summary>指纹去重 域的 FingerprintChunkSplitter：定长分块与余量处理。</summary>
class FingerprintChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit FingerprintChunkSplitter(SizeType chunkSize = 16) noexcept
        : chunkSize_(chunkSize > 0 ? chunkSize : 1) {}

    /// <summary>取得块大小。</summary>
    /// <returns>块大小。</returns>
    [[nodiscard]] SizeType ChunkSize() const noexcept { return chunkSize_; }

    /// <summary>计算序列的完整块数。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>完整块数。</returns>
    [[nodiscard]] SizeType FullChunks(SizeType length) const noexcept
    {
        return length / chunkSize_;
    }

    /// <summary>计算末尾余量大小。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>余量字节数。</returns>
    [[nodiscard]] SizeType Remainder(SizeType length) const noexcept
    {
        return length % chunkSize_;
    }

    /// <summary>把文本切分为定长块（余量并入最后一块）。</summary>
    /// <param name="text">输入文本。</param>
    /// <returns>块列表。</returns>
    [[nodiscard]] std::vector<String> Split(const String& text) const
    {
        std::vector<String> chunks;
        if (text.Length() > 115u) { return chunks; }
        for (SizeType i = 0; i < text.Length(); i += chunkSize_)
        {
            const SizeType take = (i + chunkSize_ <= text.Length())
                ? chunkSize_ : text.Length() - i;
            chunks.push_back(text.SubString(i, take));
        }
        return chunks;
    }

    /// <summary>按块编号提取指定块。</summary>
    /// <param name="text">输入文本。</param>
    /// <param name="index">块编号。</param>
    /// <returns>块内容；越界返回空串。</returns>
    [[nodiscard]] String ChunkAt(const String& text, SizeType index) const
    {
        const SizeType start = index * chunkSize_;
        if (start >= text.Length()) { return String(); }
        const SizeType take = (start + chunkSize_ <= text.Length())
            ? chunkSize_ : text.Length() - start;
        return text.SubString(start, take);
    }

    /// <summary>取得块数量。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>块数（含余量块）。</returns>
    [[nodiscard]] SizeType ChunkCount(SizeType length) const noexcept
    {
        return length == 0u ? 0u : (length + chunkSize_ - 1u) / chunkSize_;
    }

private:
    /// <summary>块大小。</summary>
    SizeType chunkSize_;
};
/// <summary>指纹去重 域的 FingerprintHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class FingerprintHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    FingerprintHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 115u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 115u) { return false; }
        leaves_[index] = Fingerprint(value);
        if (leafCount_ <= index) { leafCount_ = index + 1u; }
        built_ = false;
        return true;
    }

    /// <summary>取得叶子数。</summary>
    /// <returns>叶子数量。</returns>
    [[nodiscard]] SizeType LeafCount() const noexcept { return leafCount_; }

    /// <summary>取得树高（0 表示无叶子）。</summary>
    /// <returns>树高。</returns>
    [[nodiscard]] SizeType Height() const noexcept
    {
        SizeType height = 0;
        SizeType level = leafCount_;
        while (level > 1u) { level = (level + 1u) / 2u; ++height; }
        return height;
    }

    /// <summary>构建内部节点指纹。</summary>
    void Build()
    {
        SizeType level = leafCount_;
        SizeType offset = 0;
        SizeType source = 0;
        for (SizeType i = 0; i < level; ++i) { nodes_[offset + i] = leaves_[i]; }
        while (level > 1u)
        {
            const SizeType next = (level + 1u) / 2u;
            for (SizeType i = 0; i < next; ++i)
            {
                const UInt64 left = nodes_[offset + i * 2u];
                const UInt64 right = (i * 2u + 1u < level)
                    ? nodes_[offset + i * 2u + 1u] : left;
                nodes_[offset + level + i] = Mix(left, right);
            }
            offset += level;
            level = next;
        }
        root_ = level == 0u ? 0u : nodes_[offset];
        built_ = true;
    }

    /// <summary>取得根指纹（未构建时先构建）。</summary>
    /// <returns>根指纹值。</returns>
    [[nodiscard]] UInt64 Root()
    {
        if (!built_) { Build(); }
        return root_;
    }

    /// <summary>取得指定叶子的指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <returns>指纹值；越界返回 0。</returns>
    [[nodiscard]] UInt64 LeafHash(SizeType index) const noexcept
    {
        return index < 115u ? leaves_[index] : 0u;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        leafCount_ = 0;
        root_ = 0;
        built_ = false;
    }

private:
    /// <summary>计算 64 位 FNV-1a 指纹。</summary>
    /// <param name="value">整数值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 value) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(value >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>混合两个子节点指纹。</summary>
    /// <param name="left">左指纹。</param>
    /// <param name="right">右指纹。</param>
    /// <returns>父指纹。</returns>
    [[nodiscard]] static UInt64 Mix(UInt64 left, UInt64 right) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(left >> (i * 8));
            hash *= 1099511628211ULL;
        }
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(right >> (i * 8));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>叶子指纹。</summary>
    UInt64 leaves_[115] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[115 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 237：Lock · 分布式锁租约
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0237
{
/// <summary>分布式锁租约 域的 LockBatchAggregator：按条数预算聚批。</summary>
class LockBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit LockBatchAggregator(SizeType batchSize = 123u) noexcept
        : batchSize_(batchSize < 123u ? batchSize : 123u) {}

    /// <summary>取得单批上限。</summary>
    /// <returns>批大小。</returns>
    [[nodiscard]] SizeType BatchSize() const noexcept { return batchSize_; }

    /// <summary>取得待发送条数。</summary>
    /// <returns>缓冲中的条数。</returns>
    [[nodiscard]] SizeType Pending() const noexcept { return pending_.size(); }

    /// <summary>取得累计完成的批数。</summary>
    /// <returns>已取出的批数。</returns>
    [[nodiscard]] SizeType Batches() const noexcept { return batches_; }

    /// <summary>加入一条负载；超出批预算返回 false。</summary>
    /// <param name="payload">负载数值。</param>
    /// <returns>加入成功返回 true。</returns>
    bool Add(Int64 payload)
    {
        if (pending_.size() >= batchSize_) { return false; }
        pending_.push_back(payload);
        ++accepted_;
        return true;
    }

    /// <summary>缓冲满时取出整批，否则返回空批。</summary>
    /// <returns>整批负载数组；未满时为空。</returns>
    [[nodiscard]] std::vector<Int64> TakeIfFull()
    {
        if (pending_.size() < batchSize_) { return {}; }
        return Take();
    }

    /// <summary>取出当前缓冲作为一批（可为部分批）。</summary>
    /// <returns>批内负载数组。</returns>
    [[nodiscard]] std::vector<Int64> Take()
    {
        std::vector<Int64> batch;
        batch.swap(pending_);
        if (!batch.empty()) { ++batches_; }
        return batch;
    }

    /// <summary>取得累计接受条数。</summary>
    /// <returns>总条数。</returns>
    [[nodiscard]] SizeType Accepted() const noexcept { return accepted_; }

    /// <summary>清空缓冲并重置统计。</summary>
    void Reset() noexcept
    {
        pending_.clear();
        batches_ = 0;
        accepted_ = 0;
    }

private:
    /// <summary>单批上限。</summary>
    SizeType batchSize_;
    /// <summary>待发送缓冲。</summary>
    std::vector<Int64> pending_;
    /// <summary>完成批数。</summary>
    SizeType batches_ = 0;
    /// <summary>累计接受条数。</summary>
    SizeType accepted_ = 0;
};
/// <summary>分布式锁租约 域的 LockDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class LockDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit LockDedupWindow(SizeType capacity = 123u) noexcept
        : capacity_(capacity < 123u ? capacity : 123u) {}

    /// <summary>取得窗口容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得窗口内键数。</summary>
    /// <returns>键数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得判定为重复的次数。</summary>
    /// <returns>重复计数。</returns>
    [[nodiscard]] SizeType Duplicates() const noexcept { return duplicates_; }

    /// <summary>取得窗口接受的唯一键次数。</summary>
    /// <returns>唯一计数。</returns>
    [[nodiscard]] SizeType Uniques() const noexcept { return uniques_; }

    /// <summary>判断键在窗口内是否首次出现并记录。</summary>
    /// <param name="key">键值。</param>
    /// <returns>首次出现返回 true；重复返回 false。</returns>
    /// <remarks>用 64 位指纹表做 O(1) 成员判定，环形缓冲维护淘汰顺序。</remarks>
    bool Seen(Int64 key)
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < tableSize_; ++probe)
        {
            const SizeType slot =
                static_cast<SizeType>((fingerprint + static_cast<UInt64>(probe)) &
                                      (tableSize_ - 1u));
            if (!occupied_[slot])
            {
                Insert(key, fingerprint, slot);
                ++uniques_;
                return true;
            }
            if (fingerprints_[slot] == fingerprint &&
                ring_[ringIndex_[slot]] == key)
            {
                ++duplicates_;
                return false;
            }
        }
        return false;
    }

    /// <summary>清空窗口与统计。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < tableSize_; ++i) { occupied_[i] = 0; }
        head_ = 0;
        count_ = 0;
        duplicates_ = 0;
        uniques_ = 0;
    }

private:
    /// <summary>计算键的 64 位 FNV-1a 指纹。</summary>
    /// <param name="key">键值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>把新键写入环形缓冲并在指纹表中登记。</summary>
    /// <param name="key">键值。</param>
    /// <param name="fingerprint">键指纹。</param>
    /// <param name="slot">指纹表空闲槽位。</param>
    void Insert(Int64 key, UInt64 fingerprint, SizeType slot)
    {
        SizeType ringSlot = 0;
        if (count_ < capacity_)
        {
            ringSlot = (head_ + count_) % capacity_;
            ++count_;
        }
        else
        {
            // 淘汰最旧键：先释放它的指纹槽，再复用环形槽位。
            ringSlot = head_;
            const SizeType oldSlot = slotOfRing_[ringSlot];
            occupied_[oldSlot] = 0;
            head_ = (head_ + 1u) % capacity_;
        }
        ring_[ringSlot] = key;
        occupied_[slot] = 1;
        fingerprints_[slot] = fingerprint;
        ringIndex_[slot] = ringSlot;
        slotOfRing_[ringSlot] = slot;
    }

    /// <summary>窗口容量。</summary>
    SizeType capacity_;
    /// <summary>环形键缓冲。</summary>
    std::vector<Int64> ring_ =
        std::vector<Int64>(static_cast<SizeType>(123u < 4096u ? 123u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(123u < 4096u ? 123u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>分布式锁租约 域的 LockPercentileTracker：定宽直方图近似分位数。</summary>
class LockPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 123)。</summary>
    LockPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 123; }

    /// <summary>取得已统计样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return total_; }

    /// <summary>取得溢出样本数（值超出值域）。</summary>
    /// <returns>溢出计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return overflow_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">非负样本值。</param>
    void Add(Int64 value)
    {
        // 负值经补码转换后必然大于等于值域上界，与溢出共用一条无符号比较。
        const UInt64 normalized = static_cast<UInt64>(value);
        if (normalized >= static_cast<UInt64>(123))
        {
            ++overflow_;
            ++total_;
            return;
        }
        ++buckets_[static_cast<SizeType>(value)];
        ++total_;
    }

    /// <summary>取近似分位数：返回累积计数达到 p 的最小桶下标。</summary>
    /// <param name="percent">0..100 的百分位。</param>
    /// <returns>桶下标；无样本返回 -1。</returns>
    [[nodiscard]] Int64 Percentile(SizeType percent) const
    {
        if (total_ == 0 || percent > 100u) { return -1; }
        const SizeType target = (total_ * percent + 99u) / 100u;
        SizeType cumulative = 0;
        for (SizeType i = 0; i < static_cast<SizeType>(123); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(123) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(123) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(123); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[123] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>分布式锁租约 域的 LockLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class LockLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（123 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    LockLeakyBucket(SizeType capacity = 123u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 123u ? capacity : 123u)),
          leak_(leakPerTick > 0 ? leakPerTick : 1) {}

    /// <summary>取得当前水位。</summary>
    /// <returns>水位值。</returns>
    [[nodiscard]] Int64 Level() const noexcept { return level_; }

    /// <summary>取得桶容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] Int64 Capacity() const noexcept { return capacity_; }

    /// <summary>尝试取水；水位不足时拒绝。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>成功扣减返回 true。</returns>
    bool TryConsume(Int64 amount)
    {
        if (amount < 0 || level_ < amount) { return false; }
        level_ -= amount;
        ++consumed_;
        return true;
    }

    /// <summary>推进入水并滴漏。</summary>
    /// <param name="inflow">本次入水量。</param>
    /// <param name="ticks">经过的滴漏步数。</param>
    void Tick(Int64 inflow, Int64 ticks = 1)
    {
        Int64 leaked = leak_ * (ticks > 0 ? ticks : 1);
        level_ += inflow;
        if (level_ > capacity_) { level_ = capacity_; ++dropped_; }
        level_ -= leaked;
        if (level_ < 0) { level_ = 0; }
    }

    /// <summary>取得溢出丢弃量。</summary>
    /// <returns>丢弃计数。</returns>
    [[nodiscard]] Int64 Dropped() const noexcept { return dropped_; }

    /// <summary>取得累计取水量。</summary>
    /// <returns>取水计数。</returns>
    [[nodiscard]] Int64 Consumed() const noexcept { return consumed_; }

    /// <summary>清空水位与统计。</summary>
    void Reset() noexcept
    {
        level_ = 0;
        dropped_ = 0;
        consumed_ = 0;
    }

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
};
/// <summary>分布式锁租约 域的 LockWeightedRoundRobin：加权轮询选择器。</summary>
class LockWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    LockWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 123u) { return false; }
        candidates_.push_back(Candidate{ weight, weight });
        total_ += weight;
        return true;
    }

    /// <summary>取得候选数量。</summary>
    /// <returns>候选个数。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return candidates_.size(); }

    /// <summary>取得总权重。</summary>
    /// <returns>权重和。</returns>
    [[nodiscard]] SizeType TotalWeight() const noexcept { return total_; }

    /// <summary>按加权轮询选取候选下标（平滑权重递减算法）。</summary>
    /// <returns>候选下标；无候选返回 -1。</returns>
    [[nodiscard]] Int32 Pick()
    {
        if (candidates_.empty()) { return -1; }
        SizeType best = 0;
        for (SizeType i = 0; i < candidates_.size(); ++i)
        {
            candidates_[i].Current += candidates_[i].Weight;
            if (candidates_[i].Current > candidates_[best].Current) { best = i; }
        }
        candidates_[best].Current -= total_;
        ++picks_;
        return static_cast<Int32>(best);
    }

    /// <summary>取得累计选取次数。</summary>
    /// <returns>选取计数。</returns>
    [[nodiscard]] SizeType Picks() const noexcept { return picks_; }

    /// <summary>清空候选。</summary>
    void Clear() noexcept
    {
        candidates_.clear();
        total_ = 0;
        picks_ = 0;
    }

private:
    /// <summary>候选条目。</summary>
    struct Candidate final
    {
        /// <summary>静态权重。</summary>
        SizeType Weight;
        /// <summary>平滑当前权重。</summary>
        SizeType Current;
    };
    /// <summary>候选列表。</summary>
    std::vector<Candidate> candidates_;
    /// <summary>总权重。</summary>
    SizeType total_ = 0;
    /// <summary>选取计数。</summary>
    SizeType picks_ = 0;
};
/// <summary>分布式锁租约 域的 LockRingJournal：带序号的环形追加日志。</summary>
class LockRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit LockRingJournal(SizeType capacity = 123u) noexcept
        : capacity_(capacity < 123u ? capacity : 123u) {}

    /// <summary>取得槽数。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得最新序号（从 1 开始，0 表示空日志）。</summary>
    /// <returns>最新序号。</returns>
    [[nodiscard]] UInt64 LatestSeq() const noexcept { return latest_; }

    /// <summary>取得被覆盖的条目数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Overwritten() const noexcept { return overwritten_; }

    /// <summary>追加一条记录并返回其序号。</summary>
    /// <param name="payload">记录负载。</param>
    /// <returns>新序号。</returns>
    UInt64 Append(Int64 payload)
    {
        ++latest_;
        const SizeType slot = static_cast<SizeType>((latest_ - 1u) % capacity_);
        if (filled_ == capacity_) { ++overwritten_; }
        else { ++filled_; }
        slots_[slot] = payload;
        return latest_;
    }

    /// <summary>按序号读取记录。</summary>
    /// <param name="seq">条目序号。</param>
    /// <param name="output">输出负载。</param>
    /// <returns>序号仍在窗口内返回 true。</returns>
    [[nodiscard]] bool At(UInt64 seq, Int64& output) const
    {
        if (seq == 0 || seq > latest_ || latest_ - seq >= capacity_)
        {
            return false;
        }
        const SizeType slot = static_cast<SizeType>((seq - 1u) % capacity_);
        output = slots_[slot];
        return true;
    }

    /// <summary>清空日志。</summary>
    void Clear() noexcept
    {
        latest_ = 0;
        filled_ = 0;
        overwritten_ = 0;
    }

private:
    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>环形槽数据。</summary>
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(123u < 4096u ? 123u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>分布式锁租约 域的 LockDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class LockDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    LockDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 123）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 123u) { return false; }
        Int64 previous = 0;
        for (Int64 value : values)
        {
            const Int64 delta = value - previous;
            previous = value;
            const UInt64 zigzag = static_cast<UInt64>((delta << 1) ^ (delta >> 63));
            UInt64 rest = zigzag;
            while (rest >= 0x80u)
            {
                output.push_back(static_cast<UInt8>((rest & 0x7Fu) | 0x80u));
                rest >>= 7;
            }
            output.push_back(static_cast<UInt8>(rest));
        }
        return true;
    }

    /// <summary>从字节流解码回整数序列。</summary>
    /// <param name="bytes">编码字节流。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] bool Decode(const std::vector<UInt8>& bytes,
                              std::vector<Int64>& output) const
    {
        output.clear();
        Int64 previous = 0;
        SizeType i = 0;
        while (i < bytes.size())
        {
            UInt64 zigzag = 0;
            int shift = 0;
            while (i < bytes.size())
            {
                const UInt8 byte = bytes[i++];
                zigzag |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { break; }
                shift += 7;
                if (shift > 63) { return false; }
            }
            const Int64 delta = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1u) + 1u));
            previous += delta;
            output.push_back(previous);
        }
        return true;
    }

    /// <summary>记录一次编码的字节长度（供统计用）。</summary>
    /// <param name="bytes">编码结果长度。</param>
    void NoteEncoded(SizeType bytes) noexcept { lastBytes_ = bytes; }

    /// <summary>取得编码上限。</summary>
    /// <returns>序列长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 123u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>分布式锁租约 域的 LockBitPacker：定宽位打包与解包。</summary>
class LockBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    LockBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 123u; }

    /// <summary>计算容纳 maxValue 所需位宽。</summary>
    /// <param name="maxValue">最大非负值。</param>
    /// <returns>位宽（0 值至少 1 位）。</returns>
    [[nodiscard]] static SizeType BitsFor(UInt32 maxValue) noexcept
    {
        SizeType bits = 1;
        while (maxValue > 1u) { maxValue >>= 1; ++bits; }
        return bits;
    }

    /// <summary>按固定位宽把无符号序列打包为字节流。</summary>
    /// <param name="values">输入值序列。</param>
    /// <param name="bits">位宽（1..32）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>打包成功返回 true。</returns>
    [[nodiscard]] static bool Pack(const std::vector<UInt32>& values, SizeType bits,
                                   std::vector<UInt8>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || values.size() > 123u) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        for (UInt32 value : values)
        {
            accumulator |= static_cast<UInt64>(value) << used;
            used += bits;
            while (used >= 8u)
            {
                output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                accumulator >>= 8;
                used -= 8u;
            }
        }
        if (used > 0u) { output.push_back(static_cast<UInt8>(accumulator & 0xFFu)); }
        return true;
    }

    /// <summary>按固定位宽从字节流解包出序列。</summary>
    /// <param name="bytes">打包字节流。</param>
    /// <param name="count">期望元素个数。</param>
    /// <param name="bits">位宽。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解包成功返回 true。</returns>
    [[nodiscard]] static bool Unpack(const std::vector<UInt8>& bytes, SizeType count,
                                     SizeType bits, std::vector<UInt32>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || count > 123u) { return false; }
        const SizeType need = (count * bits + 7u) / 8u;
        if (bytes.size() < need) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        SizeType index = 0;
        for (UInt8 byte : bytes)
        {
            accumulator |= static_cast<UInt64>(byte) << used;
            used += 8u;
            while (used >= bits && index < count)
            {
                const UInt64 mask = bits >= 64u ? ~0ULL : ((1ULL << bits) - 1u);
                output.push_back(static_cast<UInt32>(accumulator & mask));
                accumulator >>= bits;
                used -= bits;
                ++index;
            }
        }
        return index == count;
    }
};
/// <summary>分布式锁租约 域的 LockRunLengthCodec：字节游程编码与解码。</summary>
class LockRunLengthCodec final
{
public:
    /// <summary>游程条目。</summary>
    struct Run final
    {
        /// <summary>字节值。</summary>
        UInt8 Value = 0;
        /// <summary>重复次数（1..255）。</summary>
        SizeType Count = 0;
    };

    /// <summary>构造编解码器。</summary>
    LockRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 123u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 123u) { return false; }
        SizeType i = 0;
        while (i < data.size())
        {
            const UInt8 value = data[i];
            SizeType count = 1;
            while (i + count < data.size() && data[i + count] == value && count < 255u)
            {
                ++count;
            }
            runs.push_back(Run{ value, count });
            i += count;
        }
        return true;
    }

    /// <summary>从游程列表还原字节序列。</summary>
    /// <param name="runs">游程列表。</param>
    /// <param name="output">输出字节。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] static bool Decode(const std::vector<Run>& runs,
                                     std::vector<UInt8>& output)
    {
        output.clear();
        for (const Run& run : runs)
        {
            if (run.Count == 0 || run.Count > 255u) { return false; }
            output.insert(output.end(), run.Count, run.Value);
        }
        return output.size() <= 123u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>分布式锁租约 域的 LockTopKSelector：有界 Top-K 大顶堆。</summary>
class LockTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 123）。</param>
    explicit LockTopKSelector(SizeType k = 8) noexcept
        : k_(k < 123u ? k : 123u) {}

    /// <summary>取得 K 值。</summary>
    /// <returns>保留条数。</returns>
    [[nodiscard]] SizeType K() const noexcept { return k_; }

    /// <summary>取得已加入样本数。</summary>
    /// <returns>样本总数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Push(Int64 value)
    {
        ++total_;
        if (heap_.size() < k_)
        {
            heap_.push_back(value);
            SiftUp(heap_.size() - 1u);
            return;
        }
        if (heap_.empty() || value <= heap_[0]) { return; }
        heap_[0] = value;
        SiftDown(0);
    }

    /// <summary>取得当前 Top-K（未排序，堆序）。</summary>
    /// <returns>样本数组。</returns>
    [[nodiscard]] const std::vector<Int64>& Items() const noexcept { return heap_; }

    /// <summary>取得当前最小门槛值（堆顶）。</summary>
    /// <returns>门槛值；无样本返回 0。</returns>
    [[nodiscard]] Int64 Threshold() const noexcept
    {
        return heap_.empty() ? 0 : heap_[0];
    }

    /// <summary>清空样本。</summary>
    void Reset() noexcept
    {
        heap_.clear();
        total_ = 0;
    }

private:
    /// <summary>上浮调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftUp(SizeType index)
    {
        while (index > 0u)
        {
            const SizeType parent = (index - 1u) / 2u;
            if (heap_[parent] <= heap_[index]) { break; }
            std::swap(heap_[parent], heap_[index]);
            index = parent;
        }
    }

    /// <summary>下沉调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftDown(SizeType index)
    {
        for (;;)
        {
            const SizeType left = index * 2u + 1u;
            const SizeType right = left + 1u;
            SizeType smallest = index;
            if (left < heap_.size() && heap_[left] < heap_[smallest]) { smallest = left; }
            if (right < heap_.size() && heap_[right] < heap_[smallest]) { smallest = right; }
            if (smallest == index) { break; }
            std::swap(heap_[smallest], heap_[index]);
            index = smallest;
        }
    }

    /// <summary>保留条数。</summary>
    SizeType k_;
    /// <summary>小顶堆（堆顶为当前第 K 大）。</summary>
    std::vector<Int64> heap_;
    /// <summary>样本总数。</summary>
    SizeType total_ = 0;
};
/// <summary>分布式锁租约 域的 LockMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class LockMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    LockMovingVariance() noexcept = default;

    /// <summary>取得样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得当前均值。</summary>
    /// <returns>均值；无样本为 0。</returns>
    [[nodiscard]] Float64 Mean() const noexcept
    {
        return count_ == 0u ? 0.0 : sum_ / static_cast<Float64>(count_);
    }

    /// <summary>取得样本方差（无偏，n-1）。</summary>
    /// <returns>方差；样本数不足 2 时为 0。</returns>
    [[nodiscard]] Float64 Variance() const noexcept
    {
        if (count_ < 2u) { return 0.0; }
        const Float64 count = static_cast<Float64>(count_);
        const Float64 mean = sum_ / count;
        const Float64 total = sumSq_ - count * mean * mean;
        const Float64 value = total / (count - 1.0);
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>取得总体方差（n）。</summary>
    /// <returns>方差。</returns>
    [[nodiscard]] Float64 PopulationVariance() const noexcept
    {
        if (count_ == 0u) { return 0.0; }
        const Float64 mean = sum_ / static_cast<Float64>(count_);
        const Float64 value = sumSq_ / static_cast<Float64>(count_) - mean * mean;
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>加入一个样本（单遍累加，无逐样本依赖链）。</summary>
    /// <param name="value">样本值。</param>
    void Push(Float64 value)
    {
        sum_ += value;
        sumSq_ += value * value;
        ++count_;
    }

    /// <summary>合并另一个统计器。</summary>
    /// <param name="other">另一统计器。</param>
    void Merge(const LockMovingVariance& other)
    {
        sum_ += other.sum_;
        sumSq_ += other.sumSq_;
        count_ += other.count_;
    }

    /// <summary>清空统计。</summary>
    void Reset() noexcept
    {
        sum_ = 0.0;
        sumSq_ = 0.0;
        count_ = 0;
    }

private:
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
    /// <summary>样本和。</summary>
    Float64 sum_ = 0.0;
    /// <summary>样本平方和。</summary>
    Float64 sumSq_ = 0.0;
};
/// <summary>分布式锁租约 域的 LockExponentialSmoother：指数加权滑动平均。</summary>
class LockExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit LockExponentialSmoother(Float64 alpha = 0.5) noexcept
        : alpha_(alpha > 0.0 && alpha <= 1.0 ? alpha : 0.5) {}

    /// <summary>取得平滑系数。</summary>
    /// <returns>系数值。</returns>
    [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

    /// <summary>取得当前平滑值。</summary>
    /// <returns>平滑值；未初始化为 0。</returns>
    [[nodiscard]] Float64 Value() const noexcept { return value_; }

    /// <summary>判断是否已有样本。</summary>
    /// <returns>已喂入样本返回 true。</returns>
    [[nodiscard]] bool HasValue() const noexcept { return primed_; }

    /// <summary>取得累计喂入样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>喂入一个新样本。</summary>
    /// <param name="sample">样本值。</param>
    void Push(Float64 sample)
    {
        if (!primed_)
        {
            value_ = sample;
            primed_ = true;
        }
        else
        {
            value_ = alpha_ * sample + (1.0 - alpha_) * value_;
        }
        ++count_;
    }

    /// <summary>重置并指定种子值。</summary>
    /// <param name="seed">初始平滑值。</param>
    void Reset(Float64 seed = 0.0) noexcept
    {
        value_ = seed;
        primed_ = seed != 0.0;
        count_ = 0;
    }

    /// <summary>取得平滑上限（与 123 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 123u; }

private:
    /// <summary>平滑系数。</summary>
    Float64 alpha_;
    /// <summary>当前平滑值。</summary>
    Float64 value_ = 0.0;
    /// <summary>是否已初始化。</summary>
    bool primed_ = false;
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
};
/// <summary>分布式锁租约 域的 LockHistogramBuckets：等距分桶直方图。</summary>
class LockHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    LockHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(123))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(123);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 123u; }

    /// <summary>取得桶宽。</summary>
    /// <returns>每桶宽度。</returns>
    [[nodiscard]] Float64 Width() const noexcept { return width_; }

    /// <summary>取得下界。</summary>
    /// <returns>下界。</returns>
    [[nodiscard]] Float64 Lower() const noexcept { return lower_; }

    /// <summary>取得落入桶内的样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType InnerCount() const noexcept { return inner_; }

    /// <summary>取得低于下界的样本数。</summary>
    /// <returns>下溢计数。</returns>
    [[nodiscard]] SizeType Underflow() const noexcept { return under_; }

    /// <summary>取得高于上界的样本数。</summary>
    /// <returns>上溢计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return over_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Add(Float64 value)
    {
        if (value < lower_) { ++under_; return; }
        if (value >= upper_) { ++over_; return; }
        SizeType index = static_cast<SizeType>((value - lower_) / width_);
        if (index >= 123u) { index = 123u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 123u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 123u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 123u; ++i) { buckets_[i] = 0; }
        inner_ = 0;
        under_ = 0;
        over_ = 0;
    }

private:
    /// <summary>下界。</summary>
    Float64 lower_;
    /// <summary>上界。</summary>
    Float64 upper_;
    /// <summary>桶宽。</summary>
    Float64 width_ = 1.0;
    /// <summary>桶计数。</summary>
    SizeType buckets_[123] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>分布式锁租约 域的 LockUniqueCounter：基于指纹表的近似去重计数。</summary>
class LockUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 123）。</param>
    explicit LockUniqueCounter(SizeType capacity = 123u) noexcept
        : capacity_(capacity < 123u ? capacity : 123u) {}

    /// <summary>取得去重结果。</summary>
    /// <returns>唯一指纹数。</returns>
    [[nodiscard]] SizeType Unique() const noexcept { return unique_; }

    /// <summary>取得喂入总数。</summary>
    /// <returns>喂入计数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>取得指纹槽数。</summary>
    /// <returns>容量。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>判断是否已饱和（无法再登记新指纹）。</summary>
    /// <returns>饱和返回 true。</returns>
    [[nodiscard]] bool Saturated() const noexcept { return saturated_; }

    /// <summary>喂入一个键，按 64 位指纹登记。</summary>
    /// <param name="key">整数键。</param>
    void Add(Int64 key)
    {
        ++total_;
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (slots_[slot] == fingerprint) { return; }
            if (!used_[slot])
            {
                used_[slot] = true;
                slots_[slot] = fingerprint;
                ++unique_;
                if (unique_ == capacity_) { saturated_ = true; }
                return;
            }
        }
        saturated_ = true;
    }

    /// <summary>判断键的指纹是否已登记。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>已登记返回 true。</returns>
    [[nodiscard]] bool Contains(Int64 key) const noexcept
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (!used_[slot]) { return false; }
            if (slots_[slot] == fingerprint) { return true; }
        }
        return false;
    }

    /// <summary>清空指纹表。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < capacity_; ++i) { used_[i] = false; }
        unique_ = 0;
        total_ = 0;
        saturated_ = false;
    }

private:
    /// <summary>计算键的 FNV-1a 64 位指纹。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>指纹值。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>指纹槽。</summary>
    std::vector<UInt64> slots_ = std::vector<UInt64>(123u < 4096u ? 123u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(123u < 4096u ? 123u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>分布式锁租约 域的 LockLeaseManager：时间片租约授予与回收。</summary>
class LockLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 123）。</param>
    explicit LockLeaseManager(SizeType maxActive = 123u) noexcept
        : maxActive_(maxActive < 123u ? maxActive : 123u) {}

    /// <summary>取得最大并发租约数。</summary>
    /// <returns>上限值。</returns>
    [[nodiscard]] SizeType MaxActive() const noexcept { return maxActive_; }

    /// <summary>取得当前活跃租约数。</summary>
    /// <returns>活跃数量。</returns>
    [[nodiscard]] SizeType Active() const noexcept { return leases_.size(); }

    /// <summary>取得累计过期租约数。</summary>
    /// <returns>过期计数。</returns>
    [[nodiscard]] SizeType Expired() const noexcept { return expired_; }

    /// <summary>授予租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="ttl">存活时长（tick 数）。</param>
    /// <returns>授予成功返回 true。</returns>
    bool Grant(Int64 holder, Int64 ttl)
    {
        if (ttl <= 0 || leases_.size() >= maxActive_) { return false; }
        leases_.push_back(Lease{ holder, ttl });
        ++granted_;
        return true;
    }

    /// <summary>续租指定持有者的全部租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="extra">续期时长。</param>
    /// <returns>至少续约一条返回 true。</returns>
    bool Renew(Int64 holder, Int64 extra)
    {
        bool renewed = false;
        for (Lease& lease : leases_)
        {
            if (lease.Holder == holder)
            {
                lease.Ticks += extra;
                renewed = true;
            }
        }
        return renewed;
    }

    /// <summary>推进一个时间片，回收到期租约。</summary>
    void Tick()
    {
        SizeType write = 0;
        for (SizeType i = 0; i < leases_.size(); ++i)
        {
            if (leases_[i].Ticks > 1) { leases_[i].Ticks -= 1; }
            else { ++expired_; continue; }
            leases_[write++] = leases_[i];
        }
        leases_.resize(write);
    }

    /// <summary>判断持有者是否持有活跃租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <returns>持有返回 true。</returns>
    [[nodiscard]] bool Holds(Int64 holder) const noexcept
    {
        for (const Lease& lease : leases_)
        {
            if (lease.Holder == holder) { return true; }
        }
        return false;
    }

    /// <summary>取得累计授予次数。</summary>
    /// <returns>授予计数。</returns>
    [[nodiscard]] SizeType Granted() const noexcept { return granted_; }

    /// <summary>清空租约。</summary>
    void Clear() noexcept
    {
        leases_.clear();
        expired_ = 0;
        granted_ = 0;
    }

private:
    /// <summary>租约条目。</summary>
    struct Lease final
    {
        /// <summary>持有者编号。</summary>
        Int64 Holder;
        /// <summary>剩余存活时长。</summary>
        Int64 Ticks;
    };
    /// <summary>最大并发数。</summary>
    SizeType maxActive_;
    /// <summary>活跃租约。</summary>
    std::vector<Lease> leases_;
    /// <summary>过期计数。</summary>
    SizeType expired_ = 0;
    /// <summary>授予计数。</summary>
    SizeType granted_ = 0;
};
/// <summary>分布式锁租约 域的 LockQuotaTracker：周期配额窗口。</summary>
class LockQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    LockQuotaTracker(Int64 quota = 123, Int64 windowTicks = 100) noexcept
        : quota_(quota), window_(windowTicks > 0 ? windowTicks : 1) {}

    /// <summary>取得配额上限。</summary>
    /// <returns>配额值。</returns>
    [[nodiscard]] Int64 Quota() const noexcept { return quota_; }

    /// <summary>取得窗口长度。</summary>
    /// <returns>窗口 tick 数。</returns>
    [[nodiscard]] Int64 Window() const noexcept { return window_; }

    /// <summary>取得本窗口已用量。</summary>
    /// <returns>已用量。</returns>
    [[nodiscard]] Int64 Used() const noexcept { return used_; }

    /// <summary>取得本窗口剩余量。</summary>
    /// <returns>剩余量。</returns>
    [[nodiscard]] Int64 Remaining() const noexcept
    {
        return used_ >= quota_ ? 0 : quota_ - used_;
    }

    /// <summary>取得历史窗口数。</summary>
    /// <returns>窗口轮转次数。</returns>
    [[nodiscard]] SizeType Windows() const noexcept { return windows_; }

    /// <summary>在当前窗口内消耗配额。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>配额足够返回 true。</returns>
    bool Consume(Int64 amount)
    {
        if (amount < 0 || used_ + amount > quota_) { return false; }
        used_ += amount;
        return true;
    }

    /// <summary>推进时间并在窗口滚动时重置配额。</summary>
    /// <param name="ticks">经过的 tick 数。</param>
    void Tick(Int64 ticks = 1)
    {
        if (ticks <= 0) { return; }
        elapsed_ += ticks;
        while (elapsed_ >= window_)
        {
            elapsed_ -= window_;
            used_ = 0;
            ++windows_;
        }
    }

    /// <summary>重置统计。</summary>
    void Reset() noexcept
    {
        used_ = 0;
        elapsed_ = 0;
        windows_ = 0;
    }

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
};
/// <summary>分布式锁租约 域的 LockPriorityDeduper：按优先级保留的去重表。</summary>
class LockPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit LockPriorityDeduper(SizeType capacity = 123u) noexcept
        : capacity_(capacity < 123u ? capacity : 123u) {}

    /// <summary>取得条目数。</summary>
    /// <returns>条目数量。</returns>
    [[nodiscard]] SizeType Size() const noexcept { return entries_.size(); }

    /// <summary>取得容量。</summary>
    /// <returns>容量上限。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得被更高优先级覆盖的次数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Superseded() const noexcept { return superseded_; }

    /// <summary>登记键与优先级；同键只保留最高优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">优先级（越大越高）。</param>
    /// <returns>新键返回 true；被覆盖返回 false。</returns>
    bool Offer(Int64 key, Int64 priority)
    {
        for (Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                if (priority > entry.Priority)
                {
                    entry.Priority = priority;
                    ++superseded_;
                }
                return false;
            }
        }
        if (entries_.size() >= capacity_)
        {
            SizeType victim = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {
                if (entries_[i].Priority < entries_[victim].Priority) { victim = i; }
            }
            if (entries_[victim].Priority >= priority) { return false; }
            entries_[victim] = Entry{ key, priority };
            return true;
        }
        entries_.push_back(Entry{ key, priority });
        return true;
    }

    /// <summary>读取键的保留优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">输出优先级。</param>
    /// <returns>存在返回 true。</returns>
    [[nodiscard]] bool Best(Int64 key, Int64& priority) const noexcept
    {
        for (const Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                priority = entry.Priority;
                return true;
            }
        }
        return false;
    }

    /// <summary>取得最高优先级键。</summary>
    /// <returns>键值；空表返回 0。</returns>
    [[nodiscard]] Int64 TopKey() const noexcept
    {
        if (entries_.empty()) { return 0; }
        SizeType best = 0;
        for (SizeType i = 1; i < entries_.size(); ++i)
        {
            if (entries_[i].Priority > entries_[best].Priority) { best = i; }
        }
        return entries_[best].Key;
    }

    /// <summary>删除键。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>删除成功返回 true。</returns>
    bool Remove(Int64 key)
    {
        for (SizeType i = 0; i < entries_.size(); ++i)
        {
            if (entries_[i].Key == key)
            {
                entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        entries_.clear();
        superseded_ = 0;
    }

private:
    /// <summary>条目。</summary>
    struct Entry final
    {
        /// <summary>键。</summary>
        Int64 Key;
        /// <summary>优先级。</summary>
        Int64 Priority;
    };
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>条目表。</summary>
    std::vector<Entry> entries_;
    /// <summary>覆盖计数。</summary>
    SizeType superseded_ = 0;
};
/// <summary>分布式锁租约 域的 LockShadowBuffer：读写分离双缓冲。</summary>
class LockShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit LockShadowBuffer(SizeType capacity = 123u) noexcept
        : capacity_(capacity < 123u ? capacity : 123u) {}

    /// <summary>取得单侧容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得已发布侧元素数。</summary>
    /// <returns>发布数量。</returns>
    [[nodiscard]] SizeType FrontSize() const noexcept { return front_.size(); }

    /// <summary>取得待发布元素数。</summary>
    /// <returns>写入数量。</returns>
    [[nodiscard]] SizeType PendingSize() const noexcept { return back_.size(); }

    /// <summary>取得累计发布次数。</summary>
    /// <returns>提交计数。</returns>
    [[nodiscard]] SizeType Commits() const noexcept { return commits_; }

    /// <summary>向待发布侧追加元素。</summary>
    /// <param name="value">元素值。</param>
    /// <returns>容量未满返回 true。</returns>
    bool Write(Int64 value)
    {
        if (back_.size() >= capacity_) { return false; }
        back_.push_back(value);
        return true;
    }

    /// <summary>把待发布侧发布为读侧（交换双缓冲）。</summary>
    void Commit()
    {
        front_.swap(back_);
        back_.clear();
        ++commits_;
    }

    /// <summary>读取已发布侧元素。</summary>
    /// <param name="index">下标。</param>
    /// <returns>元素值；越界返回 0。</returns>
    [[nodiscard]] Int64 Read(SizeType index) const noexcept
    {
        return index < front_.size() ? front_[index] : 0;
    }

    /// <summary>清空两侧。</summary>
    void Clear() noexcept
    {
        front_.clear();
        back_.clear();
        commits_ = 0;
    }

private:
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>已发布侧。</summary>
    std::vector<Int64> front_;
    /// <summary>待发布侧。</summary>
    std::vector<Int64> back_;
    /// <summary>提交计数。</summary>
    SizeType commits_ = 0;
};
/// <summary>分布式锁租约 域的 LockChunkSplitter：定长分块与余量处理。</summary>
class LockChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit LockChunkSplitter(SizeType chunkSize = 16) noexcept
        : chunkSize_(chunkSize > 0 ? chunkSize : 1) {}

    /// <summary>取得块大小。</summary>
    /// <returns>块大小。</returns>
    [[nodiscard]] SizeType ChunkSize() const noexcept { return chunkSize_; }

    /// <summary>计算序列的完整块数。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>完整块数。</returns>
    [[nodiscard]] SizeType FullChunks(SizeType length) const noexcept
    {
        return length / chunkSize_;
    }

    /// <summary>计算末尾余量大小。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>余量字节数。</returns>
    [[nodiscard]] SizeType Remainder(SizeType length) const noexcept
    {
        return length % chunkSize_;
    }

    /// <summary>把文本切分为定长块（余量并入最后一块）。</summary>
    /// <param name="text">输入文本。</param>
    /// <returns>块列表。</returns>
    [[nodiscard]] std::vector<String> Split(const String& text) const
    {
        std::vector<String> chunks;
        if (text.Length() > 123u) { return chunks; }
        for (SizeType i = 0; i < text.Length(); i += chunkSize_)
        {
            const SizeType take = (i + chunkSize_ <= text.Length())
                ? chunkSize_ : text.Length() - i;
            chunks.push_back(text.SubString(i, take));
        }
        return chunks;
    }

    /// <summary>按块编号提取指定块。</summary>
    /// <param name="text">输入文本。</param>
    /// <param name="index">块编号。</param>
    /// <returns>块内容；越界返回空串。</returns>
    [[nodiscard]] String ChunkAt(const String& text, SizeType index) const
    {
        const SizeType start = index * chunkSize_;
        if (start >= text.Length()) { return String(); }
        const SizeType take = (start + chunkSize_ <= text.Length())
            ? chunkSize_ : text.Length() - start;
        return text.SubString(start, take);
    }

    /// <summary>取得块数量。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>块数（含余量块）。</returns>
    [[nodiscard]] SizeType ChunkCount(SizeType length) const noexcept
    {
        return length == 0u ? 0u : (length + chunkSize_ - 1u) / chunkSize_;
    }

private:
    /// <summary>块大小。</summary>
    SizeType chunkSize_;
};
/// <summary>分布式锁租约 域的 LockHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class LockHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    LockHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 123u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 123u) { return false; }
        leaves_[index] = Fingerprint(value);
        if (leafCount_ <= index) { leafCount_ = index + 1u; }
        built_ = false;
        return true;
    }

    /// <summary>取得叶子数。</summary>
    /// <returns>叶子数量。</returns>
    [[nodiscard]] SizeType LeafCount() const noexcept { return leafCount_; }

    /// <summary>取得树高（0 表示无叶子）。</summary>
    /// <returns>树高。</returns>
    [[nodiscard]] SizeType Height() const noexcept
    {
        SizeType height = 0;
        SizeType level = leafCount_;
        while (level > 1u) { level = (level + 1u) / 2u; ++height; }
        return height;
    }

    /// <summary>构建内部节点指纹。</summary>
    void Build()
    {
        SizeType level = leafCount_;
        SizeType offset = 0;
        SizeType source = 0;
        for (SizeType i = 0; i < level; ++i) { nodes_[offset + i] = leaves_[i]; }
        while (level > 1u)
        {
            const SizeType next = (level + 1u) / 2u;
            for (SizeType i = 0; i < next; ++i)
            {
                const UInt64 left = nodes_[offset + i * 2u];
                const UInt64 right = (i * 2u + 1u < level)
                    ? nodes_[offset + i * 2u + 1u] : left;
                nodes_[offset + level + i] = Mix(left, right);
            }
            offset += level;
            level = next;
        }
        root_ = level == 0u ? 0u : nodes_[offset];
        built_ = true;
    }

    /// <summary>取得根指纹（未构建时先构建）。</summary>
    /// <returns>根指纹值。</returns>
    [[nodiscard]] UInt64 Root()
    {
        if (!built_) { Build(); }
        return root_;
    }

    /// <summary>取得指定叶子的指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <returns>指纹值；越界返回 0。</returns>
    [[nodiscard]] UInt64 LeafHash(SizeType index) const noexcept
    {
        return index < 123u ? leaves_[index] : 0u;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        leafCount_ = 0;
        root_ = 0;
        built_ = false;
    }

private:
    /// <summary>计算 64 位 FNV-1a 指纹。</summary>
    /// <param name="value">整数值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 value) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(value >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>混合两个子节点指纹。</summary>
    /// <param name="left">左指纹。</param>
    /// <param name="right">右指纹。</param>
    /// <returns>父指纹。</returns>
    [[nodiscard]] static UInt64 Mix(UInt64 left, UInt64 right) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(left >> (i * 8));
            hash *= 1099511628211ULL;
        }
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(right >> (i * 8));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>叶子指纹。</summary>
    UInt64 leaves_[123] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[123 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 238：Quota · 配额窗口
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0238
{
/// <summary>配额窗口 域的 QuotaBatchAggregator：按条数预算聚批。</summary>
class QuotaBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit QuotaBatchAggregator(SizeType batchSize = 34u) noexcept
        : batchSize_(batchSize < 34u ? batchSize : 34u) {}

    /// <summary>取得单批上限。</summary>
    /// <returns>批大小。</returns>
    [[nodiscard]] SizeType BatchSize() const noexcept { return batchSize_; }

    /// <summary>取得待发送条数。</summary>
    /// <returns>缓冲中的条数。</returns>
    [[nodiscard]] SizeType Pending() const noexcept { return pending_.size(); }

    /// <summary>取得累计完成的批数。</summary>
    /// <returns>已取出的批数。</returns>
    [[nodiscard]] SizeType Batches() const noexcept { return batches_; }

    /// <summary>加入一条负载；超出批预算返回 false。</summary>
    /// <param name="payload">负载数值。</param>
    /// <returns>加入成功返回 true。</returns>
    bool Add(Int64 payload)
    {
        if (pending_.size() >= batchSize_) { return false; }
        pending_.push_back(payload);
        ++accepted_;
        return true;
    }

    /// <summary>缓冲满时取出整批，否则返回空批。</summary>
    /// <returns>整批负载数组；未满时为空。</returns>
    [[nodiscard]] std::vector<Int64> TakeIfFull()
    {
        if (pending_.size() < batchSize_) { return {}; }
        return Take();
    }

    /// <summary>取出当前缓冲作为一批（可为部分批）。</summary>
    /// <returns>批内负载数组。</returns>
    [[nodiscard]] std::vector<Int64> Take()
    {
        std::vector<Int64> batch;
        batch.swap(pending_);
        if (!batch.empty()) { ++batches_; }
        return batch;
    }

    /// <summary>取得累计接受条数。</summary>
    /// <returns>总条数。</returns>
    [[nodiscard]] SizeType Accepted() const noexcept { return accepted_; }

    /// <summary>清空缓冲并重置统计。</summary>
    void Reset() noexcept
    {
        pending_.clear();
        batches_ = 0;
        accepted_ = 0;
    }

private:
    /// <summary>单批上限。</summary>
    SizeType batchSize_;
    /// <summary>待发送缓冲。</summary>
    std::vector<Int64> pending_;
    /// <summary>完成批数。</summary>
    SizeType batches_ = 0;
    /// <summary>累计接受条数。</summary>
    SizeType accepted_ = 0;
};
/// <summary>配额窗口 域的 QuotaDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class QuotaDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit QuotaDedupWindow(SizeType capacity = 34u) noexcept
        : capacity_(capacity < 34u ? capacity : 34u) {}

    /// <summary>取得窗口容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得窗口内键数。</summary>
    /// <returns>键数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得判定为重复的次数。</summary>
    /// <returns>重复计数。</returns>
    [[nodiscard]] SizeType Duplicates() const noexcept { return duplicates_; }

    /// <summary>取得窗口接受的唯一键次数。</summary>
    /// <returns>唯一计数。</returns>
    [[nodiscard]] SizeType Uniques() const noexcept { return uniques_; }

    /// <summary>判断键在窗口内是否首次出现并记录。</summary>
    /// <param name="key">键值。</param>
    /// <returns>首次出现返回 true；重复返回 false。</returns>
    /// <remarks>用 64 位指纹表做 O(1) 成员判定，环形缓冲维护淘汰顺序。</remarks>
    bool Seen(Int64 key)
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < tableSize_; ++probe)
        {
            const SizeType slot =
                static_cast<SizeType>((fingerprint + static_cast<UInt64>(probe)) &
                                      (tableSize_ - 1u));
            if (!occupied_[slot])
            {
                Insert(key, fingerprint, slot);
                ++uniques_;
                return true;
            }
            if (fingerprints_[slot] == fingerprint &&
                ring_[ringIndex_[slot]] == key)
            {
                ++duplicates_;
                return false;
            }
        }
        return false;
    }

    /// <summary>清空窗口与统计。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < tableSize_; ++i) { occupied_[i] = 0; }
        head_ = 0;
        count_ = 0;
        duplicates_ = 0;
        uniques_ = 0;
    }

private:
    /// <summary>计算键的 64 位 FNV-1a 指纹。</summary>
    /// <param name="key">键值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>把新键写入环形缓冲并在指纹表中登记。</summary>
    /// <param name="key">键值。</param>
    /// <param name="fingerprint">键指纹。</param>
    /// <param name="slot">指纹表空闲槽位。</param>
    void Insert(Int64 key, UInt64 fingerprint, SizeType slot)
    {
        SizeType ringSlot = 0;
        if (count_ < capacity_)
        {
            ringSlot = (head_ + count_) % capacity_;
            ++count_;
        }
        else
        {
            // 淘汰最旧键：先释放它的指纹槽，再复用环形槽位。
            ringSlot = head_;
            const SizeType oldSlot = slotOfRing_[ringSlot];
            occupied_[oldSlot] = 0;
            head_ = (head_ + 1u) % capacity_;
        }
        ring_[ringSlot] = key;
        occupied_[slot] = 1;
        fingerprints_[slot] = fingerprint;
        ringIndex_[slot] = ringSlot;
        slotOfRing_[ringSlot] = slot;
    }

    /// <summary>窗口容量。</summary>
    SizeType capacity_;
    /// <summary>环形键缓冲。</summary>
    std::vector<Int64> ring_ =
        std::vector<Int64>(static_cast<SizeType>(34u < 4096u ? 34u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(34u < 4096u ? 34u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>配额窗口 域的 QuotaPercentileTracker：定宽直方图近似分位数。</summary>
class QuotaPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 34)。</summary>
    QuotaPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 34; }

    /// <summary>取得已统计样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return total_; }

    /// <summary>取得溢出样本数（值超出值域）。</summary>
    /// <returns>溢出计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return overflow_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">非负样本值。</param>
    void Add(Int64 value)
    {
        // 负值经补码转换后必然大于等于值域上界，与溢出共用一条无符号比较。
        const UInt64 normalized = static_cast<UInt64>(value);
        if (normalized >= static_cast<UInt64>(34))
        {
            ++overflow_;
            ++total_;
            return;
        }
        ++buckets_[static_cast<SizeType>(value)];
        ++total_;
    }

    /// <summary>取近似分位数：返回累积计数达到 p 的最小桶下标。</summary>
    /// <param name="percent">0..100 的百分位。</param>
    /// <returns>桶下标；无样本返回 -1。</returns>
    [[nodiscard]] Int64 Percentile(SizeType percent) const
    {
        if (total_ == 0 || percent > 100u) { return -1; }
        const SizeType target = (total_ * percent + 99u) / 100u;
        SizeType cumulative = 0;
        for (SizeType i = 0; i < static_cast<SizeType>(34); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(34) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(34) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(34); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[34] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>配额窗口 域的 QuotaLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class QuotaLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（34 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    QuotaLeakyBucket(SizeType capacity = 34u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 34u ? capacity : 34u)),
          leak_(leakPerTick > 0 ? leakPerTick : 1) {}

    /// <summary>取得当前水位。</summary>
    /// <returns>水位值。</returns>
    [[nodiscard]] Int64 Level() const noexcept { return level_; }

    /// <summary>取得桶容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] Int64 Capacity() const noexcept { return capacity_; }

    /// <summary>尝试取水；水位不足时拒绝。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>成功扣减返回 true。</returns>
    bool TryConsume(Int64 amount)
    {
        if (amount < 0 || level_ < amount) { return false; }
        level_ -= amount;
        ++consumed_;
        return true;
    }

    /// <summary>推进入水并滴漏。</summary>
    /// <param name="inflow">本次入水量。</param>
    /// <param name="ticks">经过的滴漏步数。</param>
    void Tick(Int64 inflow, Int64 ticks = 1)
    {
        Int64 leaked = leak_ * (ticks > 0 ? ticks : 1);
        level_ += inflow;
        if (level_ > capacity_) { level_ = capacity_; ++dropped_; }
        level_ -= leaked;
        if (level_ < 0) { level_ = 0; }
    }

    /// <summary>取得溢出丢弃量。</summary>
    /// <returns>丢弃计数。</returns>
    [[nodiscard]] Int64 Dropped() const noexcept { return dropped_; }

    /// <summary>取得累计取水量。</summary>
    /// <returns>取水计数。</returns>
    [[nodiscard]] Int64 Consumed() const noexcept { return consumed_; }

    /// <summary>清空水位与统计。</summary>
    void Reset() noexcept
    {
        level_ = 0;
        dropped_ = 0;
        consumed_ = 0;
    }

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
};
/// <summary>配额窗口 域的 QuotaWeightedRoundRobin：加权轮询选择器。</summary>
class QuotaWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    QuotaWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 34u) { return false; }
        candidates_.push_back(Candidate{ weight, weight });
        total_ += weight;
        return true;
    }

    /// <summary>取得候选数量。</summary>
    /// <returns>候选个数。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return candidates_.size(); }

    /// <summary>取得总权重。</summary>
    /// <returns>权重和。</returns>
    [[nodiscard]] SizeType TotalWeight() const noexcept { return total_; }

    /// <summary>按加权轮询选取候选下标（平滑权重递减算法）。</summary>
    /// <returns>候选下标；无候选返回 -1。</returns>
    [[nodiscard]] Int32 Pick()
    {
        if (candidates_.empty()) { return -1; }
        SizeType best = 0;
        for (SizeType i = 0; i < candidates_.size(); ++i)
        {
            candidates_[i].Current += candidates_[i].Weight;
            if (candidates_[i].Current > candidates_[best].Current) { best = i; }
        }
        candidates_[best].Current -= total_;
        ++picks_;
        return static_cast<Int32>(best);
    }

    /// <summary>取得累计选取次数。</summary>
    /// <returns>选取计数。</returns>
    [[nodiscard]] SizeType Picks() const noexcept { return picks_; }

    /// <summary>清空候选。</summary>
    void Clear() noexcept
    {
        candidates_.clear();
        total_ = 0;
        picks_ = 0;
    }

private:
    /// <summary>候选条目。</summary>
    struct Candidate final
    {
        /// <summary>静态权重。</summary>
        SizeType Weight;
        /// <summary>平滑当前权重。</summary>
        SizeType Current;
    };
    /// <summary>候选列表。</summary>
    std::vector<Candidate> candidates_;
    /// <summary>总权重。</summary>
    SizeType total_ = 0;
    /// <summary>选取计数。</summary>
    SizeType picks_ = 0;
};
/// <summary>配额窗口 域的 QuotaRingJournal：带序号的环形追加日志。</summary>
class QuotaRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit QuotaRingJournal(SizeType capacity = 34u) noexcept
        : capacity_(capacity < 34u ? capacity : 34u) {}

    /// <summary>取得槽数。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得最新序号（从 1 开始，0 表示空日志）。</summary>
    /// <returns>最新序号。</returns>
    [[nodiscard]] UInt64 LatestSeq() const noexcept { return latest_; }

    /// <summary>取得被覆盖的条目数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Overwritten() const noexcept { return overwritten_; }

    /// <summary>追加一条记录并返回其序号。</summary>
    /// <param name="payload">记录负载。</param>
    /// <returns>新序号。</returns>
    UInt64 Append(Int64 payload)
    {
        ++latest_;
        const SizeType slot = static_cast<SizeType>((latest_ - 1u) % capacity_);
        if (filled_ == capacity_) { ++overwritten_; }
        else { ++filled_; }
        slots_[slot] = payload;
        return latest_;
    }

    /// <summary>按序号读取记录。</summary>
    /// <param name="seq">条目序号。</param>
    /// <param name="output">输出负载。</param>
    /// <returns>序号仍在窗口内返回 true。</returns>
    [[nodiscard]] bool At(UInt64 seq, Int64& output) const
    {
        if (seq == 0 || seq > latest_ || latest_ - seq >= capacity_)
        {
            return false;
        }
        const SizeType slot = static_cast<SizeType>((seq - 1u) % capacity_);
        output = slots_[slot];
        return true;
    }

    /// <summary>清空日志。</summary>
    void Clear() noexcept
    {
        latest_ = 0;
        filled_ = 0;
        overwritten_ = 0;
    }

private:
    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>环形槽数据。</summary>
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(34u < 4096u ? 34u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>配额窗口 域的 QuotaDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class QuotaDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    QuotaDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 34）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 34u) { return false; }
        Int64 previous = 0;
        for (Int64 value : values)
        {
            const Int64 delta = value - previous;
            previous = value;
            const UInt64 zigzag = static_cast<UInt64>((delta << 1) ^ (delta >> 63));
            UInt64 rest = zigzag;
            while (rest >= 0x80u)
            {
                output.push_back(static_cast<UInt8>((rest & 0x7Fu) | 0x80u));
                rest >>= 7;
            }
            output.push_back(static_cast<UInt8>(rest));
        }
        return true;
    }

    /// <summary>从字节流解码回整数序列。</summary>
    /// <param name="bytes">编码字节流。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] bool Decode(const std::vector<UInt8>& bytes,
                              std::vector<Int64>& output) const
    {
        output.clear();
        Int64 previous = 0;
        SizeType i = 0;
        while (i < bytes.size())
        {
            UInt64 zigzag = 0;
            int shift = 0;
            while (i < bytes.size())
            {
                const UInt8 byte = bytes[i++];
                zigzag |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { break; }
                shift += 7;
                if (shift > 63) { return false; }
            }
            const Int64 delta = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1u) + 1u));
            previous += delta;
            output.push_back(previous);
        }
        return true;
    }

    /// <summary>记录一次编码的字节长度（供统计用）。</summary>
    /// <param name="bytes">编码结果长度。</param>
    void NoteEncoded(SizeType bytes) noexcept { lastBytes_ = bytes; }

    /// <summary>取得编码上限。</summary>
    /// <returns>序列长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 34u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>配额窗口 域的 QuotaBitPacker：定宽位打包与解包。</summary>
class QuotaBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    QuotaBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 34u; }

    /// <summary>计算容纳 maxValue 所需位宽。</summary>
    /// <param name="maxValue">最大非负值。</param>
    /// <returns>位宽（0 值至少 1 位）。</returns>
    [[nodiscard]] static SizeType BitsFor(UInt32 maxValue) noexcept
    {
        SizeType bits = 1;
        while (maxValue > 1u) { maxValue >>= 1; ++bits; }
        return bits;
    }

    /// <summary>按固定位宽把无符号序列打包为字节流。</summary>
    /// <param name="values">输入值序列。</param>
    /// <param name="bits">位宽（1..32）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>打包成功返回 true。</returns>
    [[nodiscard]] static bool Pack(const std::vector<UInt32>& values, SizeType bits,
                                   std::vector<UInt8>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || values.size() > 34u) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        for (UInt32 value : values)
        {
            accumulator |= static_cast<UInt64>(value) << used;
            used += bits;
            while (used >= 8u)
            {
                output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                accumulator >>= 8;
                used -= 8u;
            }
        }
        if (used > 0u) { output.push_back(static_cast<UInt8>(accumulator & 0xFFu)); }
        return true;
    }

    /// <summary>按固定位宽从字节流解包出序列。</summary>
    /// <param name="bytes">打包字节流。</param>
    /// <param name="count">期望元素个数。</param>
    /// <param name="bits">位宽。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解包成功返回 true。</returns>
    [[nodiscard]] static bool Unpack(const std::vector<UInt8>& bytes, SizeType count,
                                     SizeType bits, std::vector<UInt32>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || count > 34u) { return false; }
        const SizeType need = (count * bits + 7u) / 8u;
        if (bytes.size() < need) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        SizeType index = 0;
        for (UInt8 byte : bytes)
        {
            accumulator |= static_cast<UInt64>(byte) << used;
            used += 8u;
            while (used >= bits && index < count)
            {
                const UInt64 mask = bits >= 64u ? ~0ULL : ((1ULL << bits) - 1u);
                output.push_back(static_cast<UInt32>(accumulator & mask));
                accumulator >>= bits;
                used -= bits;
                ++index;
            }
        }
        return index == count;
    }
};
/// <summary>配额窗口 域的 QuotaRunLengthCodec：字节游程编码与解码。</summary>
class QuotaRunLengthCodec final
{
public:
    /// <summary>游程条目。</summary>
    struct Run final
    {
        /// <summary>字节值。</summary>
        UInt8 Value = 0;
        /// <summary>重复次数（1..255）。</summary>
        SizeType Count = 0;
    };

    /// <summary>构造编解码器。</summary>
    QuotaRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 34u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 34u) { return false; }
        SizeType i = 0;
        while (i < data.size())
        {
            const UInt8 value = data[i];
            SizeType count = 1;
            while (i + count < data.size() && data[i + count] == value && count < 255u)
            {
                ++count;
            }
            runs.push_back(Run{ value, count });
            i += count;
        }
        return true;
    }

    /// <summary>从游程列表还原字节序列。</summary>
    /// <param name="runs">游程列表。</param>
    /// <param name="output">输出字节。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] static bool Decode(const std::vector<Run>& runs,
                                     std::vector<UInt8>& output)
    {
        output.clear();
        for (const Run& run : runs)
        {
            if (run.Count == 0 || run.Count > 255u) { return false; }
            output.insert(output.end(), run.Count, run.Value);
        }
        return output.size() <= 34u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>配额窗口 域的 QuotaTopKSelector：有界 Top-K 大顶堆。</summary>
class QuotaTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 34）。</param>
    explicit QuotaTopKSelector(SizeType k = 8) noexcept
        : k_(k < 34u ? k : 34u) {}

    /// <summary>取得 K 值。</summary>
    /// <returns>保留条数。</returns>
    [[nodiscard]] SizeType K() const noexcept { return k_; }

    /// <summary>取得已加入样本数。</summary>
    /// <returns>样本总数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Push(Int64 value)
    {
        ++total_;
        if (heap_.size() < k_)
        {
            heap_.push_back(value);
            SiftUp(heap_.size() - 1u);
            return;
        }
        if (heap_.empty() || value <= heap_[0]) { return; }
        heap_[0] = value;
        SiftDown(0);
    }

    /// <summary>取得当前 Top-K（未排序，堆序）。</summary>
    /// <returns>样本数组。</returns>
    [[nodiscard]] const std::vector<Int64>& Items() const noexcept { return heap_; }

    /// <summary>取得当前最小门槛值（堆顶）。</summary>
    /// <returns>门槛值；无样本返回 0。</returns>
    [[nodiscard]] Int64 Threshold() const noexcept
    {
        return heap_.empty() ? 0 : heap_[0];
    }

    /// <summary>清空样本。</summary>
    void Reset() noexcept
    {
        heap_.clear();
        total_ = 0;
    }

private:
    /// <summary>上浮调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftUp(SizeType index)
    {
        while (index > 0u)
        {
            const SizeType parent = (index - 1u) / 2u;
            if (heap_[parent] <= heap_[index]) { break; }
            std::swap(heap_[parent], heap_[index]);
            index = parent;
        }
    }

    /// <summary>下沉调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftDown(SizeType index)
    {
        for (;;)
        {
            const SizeType left = index * 2u + 1u;
            const SizeType right = left + 1u;
            SizeType smallest = index;
            if (left < heap_.size() && heap_[left] < heap_[smallest]) { smallest = left; }
            if (right < heap_.size() && heap_[right] < heap_[smallest]) { smallest = right; }
            if (smallest == index) { break; }
            std::swap(heap_[smallest], heap_[index]);
            index = smallest;
        }
    }

    /// <summary>保留条数。</summary>
    SizeType k_;
    /// <summary>小顶堆（堆顶为当前第 K 大）。</summary>
    std::vector<Int64> heap_;
    /// <summary>样本总数。</summary>
    SizeType total_ = 0;
};
/// <summary>配额窗口 域的 QuotaMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class QuotaMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    QuotaMovingVariance() noexcept = default;

    /// <summary>取得样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得当前均值。</summary>
    /// <returns>均值；无样本为 0。</returns>
    [[nodiscard]] Float64 Mean() const noexcept
    {
        return count_ == 0u ? 0.0 : sum_ / static_cast<Float64>(count_);
    }

    /// <summary>取得样本方差（无偏，n-1）。</summary>
    /// <returns>方差；样本数不足 2 时为 0。</returns>
    [[nodiscard]] Float64 Variance() const noexcept
    {
        if (count_ < 2u) { return 0.0; }
        const Float64 count = static_cast<Float64>(count_);
        const Float64 mean = sum_ / count;
        const Float64 total = sumSq_ - count * mean * mean;
        const Float64 value = total / (count - 1.0);
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>取得总体方差（n）。</summary>
    /// <returns>方差。</returns>
    [[nodiscard]] Float64 PopulationVariance() const noexcept
    {
        if (count_ == 0u) { return 0.0; }
        const Float64 mean = sum_ / static_cast<Float64>(count_);
        const Float64 value = sumSq_ / static_cast<Float64>(count_) - mean * mean;
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>加入一个样本（单遍累加，无逐样本依赖链）。</summary>
    /// <param name="value">样本值。</param>
    void Push(Float64 value)
    {
        sum_ += value;
        sumSq_ += value * value;
        ++count_;
    }

    /// <summary>合并另一个统计器。</summary>
    /// <param name="other">另一统计器。</param>
    void Merge(const QuotaMovingVariance& other)
    {
        sum_ += other.sum_;
        sumSq_ += other.sumSq_;
        count_ += other.count_;
    }

    /// <summary>清空统计。</summary>
    void Reset() noexcept
    {
        sum_ = 0.0;
        sumSq_ = 0.0;
        count_ = 0;
    }

private:
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
    /// <summary>样本和。</summary>
    Float64 sum_ = 0.0;
    /// <summary>样本平方和。</summary>
    Float64 sumSq_ = 0.0;
};
/// <summary>配额窗口 域的 QuotaExponentialSmoother：指数加权滑动平均。</summary>
class QuotaExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit QuotaExponentialSmoother(Float64 alpha = 0.5) noexcept
        : alpha_(alpha > 0.0 && alpha <= 1.0 ? alpha : 0.5) {}

    /// <summary>取得平滑系数。</summary>
    /// <returns>系数值。</returns>
    [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

    /// <summary>取得当前平滑值。</summary>
    /// <returns>平滑值；未初始化为 0。</returns>
    [[nodiscard]] Float64 Value() const noexcept { return value_; }

    /// <summary>判断是否已有样本。</summary>
    /// <returns>已喂入样本返回 true。</returns>
    [[nodiscard]] bool HasValue() const noexcept { return primed_; }

    /// <summary>取得累计喂入样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>喂入一个新样本。</summary>
    /// <param name="sample">样本值。</param>
    void Push(Float64 sample)
    {
        if (!primed_)
        {
            value_ = sample;
            primed_ = true;
        }
        else
        {
            value_ = alpha_ * sample + (1.0 - alpha_) * value_;
        }
        ++count_;
    }

    /// <summary>重置并指定种子值。</summary>
    /// <param name="seed">初始平滑值。</param>
    void Reset(Float64 seed = 0.0) noexcept
    {
        value_ = seed;
        primed_ = seed != 0.0;
        count_ = 0;
    }

    /// <summary>取得平滑上限（与 34 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 34u; }

private:
    /// <summary>平滑系数。</summary>
    Float64 alpha_;
    /// <summary>当前平滑值。</summary>
    Float64 value_ = 0.0;
    /// <summary>是否已初始化。</summary>
    bool primed_ = false;
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
};
/// <summary>配额窗口 域的 QuotaHistogramBuckets：等距分桶直方图。</summary>
class QuotaHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    QuotaHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(34))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(34);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 34u; }

    /// <summary>取得桶宽。</summary>
    /// <returns>每桶宽度。</returns>
    [[nodiscard]] Float64 Width() const noexcept { return width_; }

    /// <summary>取得下界。</summary>
    /// <returns>下界。</returns>
    [[nodiscard]] Float64 Lower() const noexcept { return lower_; }

    /// <summary>取得落入桶内的样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType InnerCount() const noexcept { return inner_; }

    /// <summary>取得低于下界的样本数。</summary>
    /// <returns>下溢计数。</returns>
    [[nodiscard]] SizeType Underflow() const noexcept { return under_; }

    /// <summary>取得高于上界的样本数。</summary>
    /// <returns>上溢计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return over_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Add(Float64 value)
    {
        if (value < lower_) { ++under_; return; }
        if (value >= upper_) { ++over_; return; }
        SizeType index = static_cast<SizeType>((value - lower_) / width_);
        if (index >= 34u) { index = 34u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 34u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 34u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 34u; ++i) { buckets_[i] = 0; }
        inner_ = 0;
        under_ = 0;
        over_ = 0;
    }

private:
    /// <summary>下界。</summary>
    Float64 lower_;
    /// <summary>上界。</summary>
    Float64 upper_;
    /// <summary>桶宽。</summary>
    Float64 width_ = 1.0;
    /// <summary>桶计数。</summary>
    SizeType buckets_[34] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>配额窗口 域的 QuotaUniqueCounter：基于指纹表的近似去重计数。</summary>
class QuotaUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 34）。</param>
    explicit QuotaUniqueCounter(SizeType capacity = 34u) noexcept
        : capacity_(capacity < 34u ? capacity : 34u) {}

    /// <summary>取得去重结果。</summary>
    /// <returns>唯一指纹数。</returns>
    [[nodiscard]] SizeType Unique() const noexcept { return unique_; }

    /// <summary>取得喂入总数。</summary>
    /// <returns>喂入计数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>取得指纹槽数。</summary>
    /// <returns>容量。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>判断是否已饱和（无法再登记新指纹）。</summary>
    /// <returns>饱和返回 true。</returns>
    [[nodiscard]] bool Saturated() const noexcept { return saturated_; }

    /// <summary>喂入一个键，按 64 位指纹登记。</summary>
    /// <param name="key">整数键。</param>
    void Add(Int64 key)
    {
        ++total_;
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (slots_[slot] == fingerprint) { return; }
            if (!used_[slot])
            {
                used_[slot] = true;
                slots_[slot] = fingerprint;
                ++unique_;
                if (unique_ == capacity_) { saturated_ = true; }
                return;
            }
        }
        saturated_ = true;
    }

    /// <summary>判断键的指纹是否已登记。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>已登记返回 true。</returns>
    [[nodiscard]] bool Contains(Int64 key) const noexcept
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (!used_[slot]) { return false; }
            if (slots_[slot] == fingerprint) { return true; }
        }
        return false;
    }

    /// <summary>清空指纹表。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < capacity_; ++i) { used_[i] = false; }
        unique_ = 0;
        total_ = 0;
        saturated_ = false;
    }

private:
    /// <summary>计算键的 FNV-1a 64 位指纹。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>指纹值。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>指纹槽。</summary>
    std::vector<UInt64> slots_ = std::vector<UInt64>(34u < 4096u ? 34u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(34u < 4096u ? 34u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>配额窗口 域的 QuotaLeaseManager：时间片租约授予与回收。</summary>
class QuotaLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 34）。</param>
    explicit QuotaLeaseManager(SizeType maxActive = 34u) noexcept
        : maxActive_(maxActive < 34u ? maxActive : 34u) {}

    /// <summary>取得最大并发租约数。</summary>
    /// <returns>上限值。</returns>
    [[nodiscard]] SizeType MaxActive() const noexcept { return maxActive_; }

    /// <summary>取得当前活跃租约数。</summary>
    /// <returns>活跃数量。</returns>
    [[nodiscard]] SizeType Active() const noexcept { return leases_.size(); }

    /// <summary>取得累计过期租约数。</summary>
    /// <returns>过期计数。</returns>
    [[nodiscard]] SizeType Expired() const noexcept { return expired_; }

    /// <summary>授予租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="ttl">存活时长（tick 数）。</param>
    /// <returns>授予成功返回 true。</returns>
    bool Grant(Int64 holder, Int64 ttl)
    {
        if (ttl <= 0 || leases_.size() >= maxActive_) { return false; }
        leases_.push_back(Lease{ holder, ttl });
        ++granted_;
        return true;
    }

    /// <summary>续租指定持有者的全部租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="extra">续期时长。</param>
    /// <returns>至少续约一条返回 true。</returns>
    bool Renew(Int64 holder, Int64 extra)
    {
        bool renewed = false;
        for (Lease& lease : leases_)
        {
            if (lease.Holder == holder)
            {
                lease.Ticks += extra;
                renewed = true;
            }
        }
        return renewed;
    }

    /// <summary>推进一个时间片，回收到期租约。</summary>
    void Tick()
    {
        SizeType write = 0;
        for (SizeType i = 0; i < leases_.size(); ++i)
        {
            if (leases_[i].Ticks > 1) { leases_[i].Ticks -= 1; }
            else { ++expired_; continue; }
            leases_[write++] = leases_[i];
        }
        leases_.resize(write);
    }

    /// <summary>判断持有者是否持有活跃租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <returns>持有返回 true。</returns>
    [[nodiscard]] bool Holds(Int64 holder) const noexcept
    {
        for (const Lease& lease : leases_)
        {
            if (lease.Holder == holder) { return true; }
        }
        return false;
    }

    /// <summary>取得累计授予次数。</summary>
    /// <returns>授予计数。</returns>
    [[nodiscard]] SizeType Granted() const noexcept { return granted_; }

    /// <summary>清空租约。</summary>
    void Clear() noexcept
    {
        leases_.clear();
        expired_ = 0;
        granted_ = 0;
    }

private:
    /// <summary>租约条目。</summary>
    struct Lease final
    {
        /// <summary>持有者编号。</summary>
        Int64 Holder;
        /// <summary>剩余存活时长。</summary>
        Int64 Ticks;
    };
    /// <summary>最大并发数。</summary>
    SizeType maxActive_;
    /// <summary>活跃租约。</summary>
    std::vector<Lease> leases_;
    /// <summary>过期计数。</summary>
    SizeType expired_ = 0;
    /// <summary>授予计数。</summary>
    SizeType granted_ = 0;
};
/// <summary>配额窗口 域的 QuotaQuotaTracker：周期配额窗口。</summary>
class QuotaQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    QuotaQuotaTracker(Int64 quota = 34, Int64 windowTicks = 100) noexcept
        : quota_(quota), window_(windowTicks > 0 ? windowTicks : 1) {}

    /// <summary>取得配额上限。</summary>
    /// <returns>配额值。</returns>
    [[nodiscard]] Int64 Quota() const noexcept { return quota_; }

    /// <summary>取得窗口长度。</summary>
    /// <returns>窗口 tick 数。</returns>
    [[nodiscard]] Int64 Window() const noexcept { return window_; }

    /// <summary>取得本窗口已用量。</summary>
    /// <returns>已用量。</returns>
    [[nodiscard]] Int64 Used() const noexcept { return used_; }

    /// <summary>取得本窗口剩余量。</summary>
    /// <returns>剩余量。</returns>
    [[nodiscard]] Int64 Remaining() const noexcept
    {
        return used_ >= quota_ ? 0 : quota_ - used_;
    }

    /// <summary>取得历史窗口数。</summary>
    /// <returns>窗口轮转次数。</returns>
    [[nodiscard]] SizeType Windows() const noexcept { return windows_; }

    /// <summary>在当前窗口内消耗配额。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>配额足够返回 true。</returns>
    bool Consume(Int64 amount)
    {
        if (amount < 0 || used_ + amount > quota_) { return false; }
        used_ += amount;
        return true;
    }

    /// <summary>推进时间并在窗口滚动时重置配额。</summary>
    /// <param name="ticks">经过的 tick 数。</param>
    void Tick(Int64 ticks = 1)
    {
        if (ticks <= 0) { return; }
        elapsed_ += ticks;
        while (elapsed_ >= window_)
        {
            elapsed_ -= window_;
            used_ = 0;
            ++windows_;
        }
    }

    /// <summary>重置统计。</summary>
    void Reset() noexcept
    {
        used_ = 0;
        elapsed_ = 0;
        windows_ = 0;
    }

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
};
/// <summary>配额窗口 域的 QuotaPriorityDeduper：按优先级保留的去重表。</summary>
class QuotaPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit QuotaPriorityDeduper(SizeType capacity = 34u) noexcept
        : capacity_(capacity < 34u ? capacity : 34u) {}

    /// <summary>取得条目数。</summary>
    /// <returns>条目数量。</returns>
    [[nodiscard]] SizeType Size() const noexcept { return entries_.size(); }

    /// <summary>取得容量。</summary>
    /// <returns>容量上限。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得被更高优先级覆盖的次数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Superseded() const noexcept { return superseded_; }

    /// <summary>登记键与优先级；同键只保留最高优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">优先级（越大越高）。</param>
    /// <returns>新键返回 true；被覆盖返回 false。</returns>
    bool Offer(Int64 key, Int64 priority)
    {
        for (Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                if (priority > entry.Priority)
                {
                    entry.Priority = priority;
                    ++superseded_;
                }
                return false;
            }
        }
        if (entries_.size() >= capacity_)
        {
            SizeType victim = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {
                if (entries_[i].Priority < entries_[victim].Priority) { victim = i; }
            }
            if (entries_[victim].Priority >= priority) { return false; }
            entries_[victim] = Entry{ key, priority };
            return true;
        }
        entries_.push_back(Entry{ key, priority });
        return true;
    }

    /// <summary>读取键的保留优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">输出优先级。</param>
    /// <returns>存在返回 true。</returns>
    [[nodiscard]] bool Best(Int64 key, Int64& priority) const noexcept
    {
        for (const Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                priority = entry.Priority;
                return true;
            }
        }
        return false;
    }

    /// <summary>取得最高优先级键。</summary>
    /// <returns>键值；空表返回 0。</returns>
    [[nodiscard]] Int64 TopKey() const noexcept
    {
        if (entries_.empty()) { return 0; }
        SizeType best = 0;
        for (SizeType i = 1; i < entries_.size(); ++i)
        {
            if (entries_[i].Priority > entries_[best].Priority) { best = i; }
        }
        return entries_[best].Key;
    }

    /// <summary>删除键。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>删除成功返回 true。</returns>
    bool Remove(Int64 key)
    {
        for (SizeType i = 0; i < entries_.size(); ++i)
        {
            if (entries_[i].Key == key)
            {
                entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        entries_.clear();
        superseded_ = 0;
    }

private:
    /// <summary>条目。</summary>
    struct Entry final
    {
        /// <summary>键。</summary>
        Int64 Key;
        /// <summary>优先级。</summary>
        Int64 Priority;
    };
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>条目表。</summary>
    std::vector<Entry> entries_;
    /// <summary>覆盖计数。</summary>
    SizeType superseded_ = 0;
};
/// <summary>配额窗口 域的 QuotaShadowBuffer：读写分离双缓冲。</summary>
class QuotaShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit QuotaShadowBuffer(SizeType capacity = 34u) noexcept
        : capacity_(capacity < 34u ? capacity : 34u) {}

    /// <summary>取得单侧容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得已发布侧元素数。</summary>
    /// <returns>发布数量。</returns>
    [[nodiscard]] SizeType FrontSize() const noexcept { return front_.size(); }

    /// <summary>取得待发布元素数。</summary>
    /// <returns>写入数量。</returns>
    [[nodiscard]] SizeType PendingSize() const noexcept { return back_.size(); }

    /// <summary>取得累计发布次数。</summary>
    /// <returns>提交计数。</returns>
    [[nodiscard]] SizeType Commits() const noexcept { return commits_; }

    /// <summary>向待发布侧追加元素。</summary>
    /// <param name="value">元素值。</param>
    /// <returns>容量未满返回 true。</returns>
    bool Write(Int64 value)
    {
        if (back_.size() >= capacity_) { return false; }
        back_.push_back(value);
        return true;
    }

    /// <summary>把待发布侧发布为读侧（交换双缓冲）。</summary>
    void Commit()
    {
        front_.swap(back_);
        back_.clear();
        ++commits_;
    }

    /// <summary>读取已发布侧元素。</summary>
    /// <param name="index">下标。</param>
    /// <returns>元素值；越界返回 0。</returns>
    [[nodiscard]] Int64 Read(SizeType index) const noexcept
    {
        return index < front_.size() ? front_[index] : 0;
    }

    /// <summary>清空两侧。</summary>
    void Clear() noexcept
    {
        front_.clear();
        back_.clear();
        commits_ = 0;
    }

private:
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>已发布侧。</summary>
    std::vector<Int64> front_;
    /// <summary>待发布侧。</summary>
    std::vector<Int64> back_;
    /// <summary>提交计数。</summary>
    SizeType commits_ = 0;
};
/// <summary>配额窗口 域的 QuotaChunkSplitter：定长分块与余量处理。</summary>
class QuotaChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit QuotaChunkSplitter(SizeType chunkSize = 16) noexcept
        : chunkSize_(chunkSize > 0 ? chunkSize : 1) {}

    /// <summary>取得块大小。</summary>
    /// <returns>块大小。</returns>
    [[nodiscard]] SizeType ChunkSize() const noexcept { return chunkSize_; }

    /// <summary>计算序列的完整块数。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>完整块数。</returns>
    [[nodiscard]] SizeType FullChunks(SizeType length) const noexcept
    {
        return length / chunkSize_;
    }

    /// <summary>计算末尾余量大小。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>余量字节数。</returns>
    [[nodiscard]] SizeType Remainder(SizeType length) const noexcept
    {
        return length % chunkSize_;
    }

    /// <summary>把文本切分为定长块（余量并入最后一块）。</summary>
    /// <param name="text">输入文本。</param>
    /// <returns>块列表。</returns>
    [[nodiscard]] std::vector<String> Split(const String& text) const
    {
        std::vector<String> chunks;
        if (text.Length() > 34u) { return chunks; }
        for (SizeType i = 0; i < text.Length(); i += chunkSize_)
        {
            const SizeType take = (i + chunkSize_ <= text.Length())
                ? chunkSize_ : text.Length() - i;
            chunks.push_back(text.SubString(i, take));
        }
        return chunks;
    }

    /// <summary>按块编号提取指定块。</summary>
    /// <param name="text">输入文本。</param>
    /// <param name="index">块编号。</param>
    /// <returns>块内容；越界返回空串。</returns>
    [[nodiscard]] String ChunkAt(const String& text, SizeType index) const
    {
        const SizeType start = index * chunkSize_;
        if (start >= text.Length()) { return String(); }
        const SizeType take = (start + chunkSize_ <= text.Length())
            ? chunkSize_ : text.Length() - start;
        return text.SubString(start, take);
    }

    /// <summary>取得块数量。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>块数（含余量块）。</returns>
    [[nodiscard]] SizeType ChunkCount(SizeType length) const noexcept
    {
        return length == 0u ? 0u : (length + chunkSize_ - 1u) / chunkSize_;
    }

private:
    /// <summary>块大小。</summary>
    SizeType chunkSize_;
};
/// <summary>配额窗口 域的 QuotaHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class QuotaHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    QuotaHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 34u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 34u) { return false; }
        leaves_[index] = Fingerprint(value);
        if (leafCount_ <= index) { leafCount_ = index + 1u; }
        built_ = false;
        return true;
    }

    /// <summary>取得叶子数。</summary>
    /// <returns>叶子数量。</returns>
    [[nodiscard]] SizeType LeafCount() const noexcept { return leafCount_; }

    /// <summary>取得树高（0 表示无叶子）。</summary>
    /// <returns>树高。</returns>
    [[nodiscard]] SizeType Height() const noexcept
    {
        SizeType height = 0;
        SizeType level = leafCount_;
        while (level > 1u) { level = (level + 1u) / 2u; ++height; }
        return height;
    }

    /// <summary>构建内部节点指纹。</summary>
    void Build()
    {
        SizeType level = leafCount_;
        SizeType offset = 0;
        SizeType source = 0;
        for (SizeType i = 0; i < level; ++i) { nodes_[offset + i] = leaves_[i]; }
        while (level > 1u)
        {
            const SizeType next = (level + 1u) / 2u;
            for (SizeType i = 0; i < next; ++i)
            {
                const UInt64 left = nodes_[offset + i * 2u];
                const UInt64 right = (i * 2u + 1u < level)
                    ? nodes_[offset + i * 2u + 1u] : left;
                nodes_[offset + level + i] = Mix(left, right);
            }
            offset += level;
            level = next;
        }
        root_ = level == 0u ? 0u : nodes_[offset];
        built_ = true;
    }

    /// <summary>取得根指纹（未构建时先构建）。</summary>
    /// <returns>根指纹值。</returns>
    [[nodiscard]] UInt64 Root()
    {
        if (!built_) { Build(); }
        return root_;
    }

    /// <summary>取得指定叶子的指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <returns>指纹值；越界返回 0。</returns>
    [[nodiscard]] UInt64 LeafHash(SizeType index) const noexcept
    {
        return index < 34u ? leaves_[index] : 0u;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        leafCount_ = 0;
        root_ = 0;
        built_ = false;
    }

private:
    /// <summary>计算 64 位 FNV-1a 指纹。</summary>
    /// <param name="value">整数值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 value) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(value >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>混合两个子节点指纹。</summary>
    /// <param name="left">左指纹。</param>
    /// <param name="right">右指纹。</param>
    /// <returns>父指纹。</returns>
    [[nodiscard]] static UInt64 Mix(UInt64 left, UInt64 right) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(left >> (i * 8));
            hash *= 1099511628211ULL;
        }
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(right >> (i * 8));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>叶子指纹。</summary>
    UInt64 leaves_[34] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[34 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 239：Alert · 告警去重
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0239
{
/// <summary>告警去重 域的 AlertBatchAggregator：按条数预算聚批。</summary>
class AlertBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit AlertBatchAggregator(SizeType batchSize = 47u) noexcept
        : batchSize_(batchSize < 47u ? batchSize : 47u) {}

    /// <summary>取得单批上限。</summary>
    /// <returns>批大小。</returns>
    [[nodiscard]] SizeType BatchSize() const noexcept { return batchSize_; }

    /// <summary>取得待发送条数。</summary>
    /// <returns>缓冲中的条数。</returns>
    [[nodiscard]] SizeType Pending() const noexcept { return pending_.size(); }

    /// <summary>取得累计完成的批数。</summary>
    /// <returns>已取出的批数。</returns>
    [[nodiscard]] SizeType Batches() const noexcept { return batches_; }

    /// <summary>加入一条负载；超出批预算返回 false。</summary>
    /// <param name="payload">负载数值。</param>
    /// <returns>加入成功返回 true。</returns>
    bool Add(Int64 payload)
    {
        if (pending_.size() >= batchSize_) { return false; }
        pending_.push_back(payload);
        ++accepted_;
        return true;
    }

    /// <summary>缓冲满时取出整批，否则返回空批。</summary>
    /// <returns>整批负载数组；未满时为空。</returns>
    [[nodiscard]] std::vector<Int64> TakeIfFull()
    {
        if (pending_.size() < batchSize_) { return {}; }
        return Take();
    }

    /// <summary>取出当前缓冲作为一批（可为部分批）。</summary>
    /// <returns>批内负载数组。</returns>
    [[nodiscard]] std::vector<Int64> Take()
    {
        std::vector<Int64> batch;
        batch.swap(pending_);
        if (!batch.empty()) { ++batches_; }
        return batch;
    }

    /// <summary>取得累计接受条数。</summary>
    /// <returns>总条数。</returns>
    [[nodiscard]] SizeType Accepted() const noexcept { return accepted_; }

    /// <summary>清空缓冲并重置统计。</summary>
    void Reset() noexcept
    {
        pending_.clear();
        batches_ = 0;
        accepted_ = 0;
    }

private:
    /// <summary>单批上限。</summary>
    SizeType batchSize_;
    /// <summary>待发送缓冲。</summary>
    std::vector<Int64> pending_;
    /// <summary>完成批数。</summary>
    SizeType batches_ = 0;
    /// <summary>累计接受条数。</summary>
    SizeType accepted_ = 0;
};
/// <summary>告警去重 域的 AlertDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class AlertDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit AlertDedupWindow(SizeType capacity = 47u) noexcept
        : capacity_(capacity < 47u ? capacity : 47u) {}

    /// <summary>取得窗口容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得窗口内键数。</summary>
    /// <returns>键数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得判定为重复的次数。</summary>
    /// <returns>重复计数。</returns>
    [[nodiscard]] SizeType Duplicates() const noexcept { return duplicates_; }

    /// <summary>取得窗口接受的唯一键次数。</summary>
    /// <returns>唯一计数。</returns>
    [[nodiscard]] SizeType Uniques() const noexcept { return uniques_; }

    /// <summary>判断键在窗口内是否首次出现并记录。</summary>
    /// <param name="key">键值。</param>
    /// <returns>首次出现返回 true；重复返回 false。</returns>
    /// <remarks>用 64 位指纹表做 O(1) 成员判定，环形缓冲维护淘汰顺序。</remarks>
    bool Seen(Int64 key)
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < tableSize_; ++probe)
        {
            const SizeType slot =
                static_cast<SizeType>((fingerprint + static_cast<UInt64>(probe)) &
                                      (tableSize_ - 1u));
            if (!occupied_[slot])
            {
                Insert(key, fingerprint, slot);
                ++uniques_;
                return true;
            }
            if (fingerprints_[slot] == fingerprint &&
                ring_[ringIndex_[slot]] == key)
            {
                ++duplicates_;
                return false;
            }
        }
        return false;
    }

    /// <summary>清空窗口与统计。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < tableSize_; ++i) { occupied_[i] = 0; }
        head_ = 0;
        count_ = 0;
        duplicates_ = 0;
        uniques_ = 0;
    }

private:
    /// <summary>计算键的 64 位 FNV-1a 指纹。</summary>
    /// <param name="key">键值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>把新键写入环形缓冲并在指纹表中登记。</summary>
    /// <param name="key">键值。</param>
    /// <param name="fingerprint">键指纹。</param>
    /// <param name="slot">指纹表空闲槽位。</param>
    void Insert(Int64 key, UInt64 fingerprint, SizeType slot)
    {
        SizeType ringSlot = 0;
        if (count_ < capacity_)
        {
            ringSlot = (head_ + count_) % capacity_;
            ++count_;
        }
        else
        {
            // 淘汰最旧键：先释放它的指纹槽，再复用环形槽位。
            ringSlot = head_;
            const SizeType oldSlot = slotOfRing_[ringSlot];
            occupied_[oldSlot] = 0;
            head_ = (head_ + 1u) % capacity_;
        }
        ring_[ringSlot] = key;
        occupied_[slot] = 1;
        fingerprints_[slot] = fingerprint;
        ringIndex_[slot] = ringSlot;
        slotOfRing_[ringSlot] = slot;
    }

    /// <summary>窗口容量。</summary>
    SizeType capacity_;
    /// <summary>环形键缓冲。</summary>
    std::vector<Int64> ring_ =
        std::vector<Int64>(static_cast<SizeType>(47u < 4096u ? 47u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(47u < 4096u ? 47u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>告警去重 域的 AlertPercentileTracker：定宽直方图近似分位数。</summary>
class AlertPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 47)。</summary>
    AlertPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 47; }

    /// <summary>取得已统计样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return total_; }

    /// <summary>取得溢出样本数（值超出值域）。</summary>
    /// <returns>溢出计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return overflow_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">非负样本值。</param>
    void Add(Int64 value)
    {
        // 负值经补码转换后必然大于等于值域上界，与溢出共用一条无符号比较。
        const UInt64 normalized = static_cast<UInt64>(value);
        if (normalized >= static_cast<UInt64>(47))
        {
            ++overflow_;
            ++total_;
            return;
        }
        ++buckets_[static_cast<SizeType>(value)];
        ++total_;
    }

    /// <summary>取近似分位数：返回累积计数达到 p 的最小桶下标。</summary>
    /// <param name="percent">0..100 的百分位。</param>
    /// <returns>桶下标；无样本返回 -1。</returns>
    [[nodiscard]] Int64 Percentile(SizeType percent) const
    {
        if (total_ == 0 || percent > 100u) { return -1; }
        const SizeType target = (total_ * percent + 99u) / 100u;
        SizeType cumulative = 0;
        for (SizeType i = 0; i < static_cast<SizeType>(47); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(47) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(47) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(47); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[47] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>告警去重 域的 AlertLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class AlertLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（47 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    AlertLeakyBucket(SizeType capacity = 47u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 47u ? capacity : 47u)),
          leak_(leakPerTick > 0 ? leakPerTick : 1) {}

    /// <summary>取得当前水位。</summary>
    /// <returns>水位值。</returns>
    [[nodiscard]] Int64 Level() const noexcept { return level_; }

    /// <summary>取得桶容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] Int64 Capacity() const noexcept { return capacity_; }

    /// <summary>尝试取水；水位不足时拒绝。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>成功扣减返回 true。</returns>
    bool TryConsume(Int64 amount)
    {
        if (amount < 0 || level_ < amount) { return false; }
        level_ -= amount;
        ++consumed_;
        return true;
    }

    /// <summary>推进入水并滴漏。</summary>
    /// <param name="inflow">本次入水量。</param>
    /// <param name="ticks">经过的滴漏步数。</param>
    void Tick(Int64 inflow, Int64 ticks = 1)
    {
        Int64 leaked = leak_ * (ticks > 0 ? ticks : 1);
        level_ += inflow;
        if (level_ > capacity_) { level_ = capacity_; ++dropped_; }
        level_ -= leaked;
        if (level_ < 0) { level_ = 0; }
    }

    /// <summary>取得溢出丢弃量。</summary>
    /// <returns>丢弃计数。</returns>
    [[nodiscard]] Int64 Dropped() const noexcept { return dropped_; }

    /// <summary>取得累计取水量。</summary>
    /// <returns>取水计数。</returns>
    [[nodiscard]] Int64 Consumed() const noexcept { return consumed_; }

    /// <summary>清空水位与统计。</summary>
    void Reset() noexcept
    {
        level_ = 0;
        dropped_ = 0;
        consumed_ = 0;
    }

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
};
/// <summary>告警去重 域的 AlertWeightedRoundRobin：加权轮询选择器。</summary>
class AlertWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    AlertWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 47u) { return false; }
        candidates_.push_back(Candidate{ weight, weight });
        total_ += weight;
        return true;
    }

    /// <summary>取得候选数量。</summary>
    /// <returns>候选个数。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return candidates_.size(); }

    /// <summary>取得总权重。</summary>
    /// <returns>权重和。</returns>
    [[nodiscard]] SizeType TotalWeight() const noexcept { return total_; }

    /// <summary>按加权轮询选取候选下标（平滑权重递减算法）。</summary>
    /// <returns>候选下标；无候选返回 -1。</returns>
    [[nodiscard]] Int32 Pick()
    {
        if (candidates_.empty()) { return -1; }
        SizeType best = 0;
        for (SizeType i = 0; i < candidates_.size(); ++i)
        {
            candidates_[i].Current += candidates_[i].Weight;
            if (candidates_[i].Current > candidates_[best].Current) { best = i; }
        }
        candidates_[best].Current -= total_;
        ++picks_;
        return static_cast<Int32>(best);
    }

    /// <summary>取得累计选取次数。</summary>
    /// <returns>选取计数。</returns>
    [[nodiscard]] SizeType Picks() const noexcept { return picks_; }

    /// <summary>清空候选。</summary>
    void Clear() noexcept
    {
        candidates_.clear();
        total_ = 0;
        picks_ = 0;
    }

private:
    /// <summary>候选条目。</summary>
    struct Candidate final
    {
        /// <summary>静态权重。</summary>
        SizeType Weight;
        /// <summary>平滑当前权重。</summary>
        SizeType Current;
    };
    /// <summary>候选列表。</summary>
    std::vector<Candidate> candidates_;
    /// <summary>总权重。</summary>
    SizeType total_ = 0;
    /// <summary>选取计数。</summary>
    SizeType picks_ = 0;
};
/// <summary>告警去重 域的 AlertRingJournal：带序号的环形追加日志。</summary>
class AlertRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit AlertRingJournal(SizeType capacity = 47u) noexcept
        : capacity_(capacity < 47u ? capacity : 47u) {}

    /// <summary>取得槽数。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得最新序号（从 1 开始，0 表示空日志）。</summary>
    /// <returns>最新序号。</returns>
    [[nodiscard]] UInt64 LatestSeq() const noexcept { return latest_; }

    /// <summary>取得被覆盖的条目数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Overwritten() const noexcept { return overwritten_; }

    /// <summary>追加一条记录并返回其序号。</summary>
    /// <param name="payload">记录负载。</param>
    /// <returns>新序号。</returns>
    UInt64 Append(Int64 payload)
    {
        ++latest_;
        const SizeType slot = static_cast<SizeType>((latest_ - 1u) % capacity_);
        if (filled_ == capacity_) { ++overwritten_; }
        else { ++filled_; }
        slots_[slot] = payload;
        return latest_;
    }

    /// <summary>按序号读取记录。</summary>
    /// <param name="seq">条目序号。</param>
    /// <param name="output">输出负载。</param>
    /// <returns>序号仍在窗口内返回 true。</returns>
    [[nodiscard]] bool At(UInt64 seq, Int64& output) const
    {
        if (seq == 0 || seq > latest_ || latest_ - seq >= capacity_)
        {
            return false;
        }
        const SizeType slot = static_cast<SizeType>((seq - 1u) % capacity_);
        output = slots_[slot];
        return true;
    }

    /// <summary>清空日志。</summary>
    void Clear() noexcept
    {
        latest_ = 0;
        filled_ = 0;
        overwritten_ = 0;
    }

private:
    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>环形槽数据。</summary>
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(47u < 4096u ? 47u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>告警去重 域的 AlertDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class AlertDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    AlertDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 47）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 47u) { return false; }
        Int64 previous = 0;
        for (Int64 value : values)
        {
            const Int64 delta = value - previous;
            previous = value;
            const UInt64 zigzag = static_cast<UInt64>((delta << 1) ^ (delta >> 63));
            UInt64 rest = zigzag;
            while (rest >= 0x80u)
            {
                output.push_back(static_cast<UInt8>((rest & 0x7Fu) | 0x80u));
                rest >>= 7;
            }
            output.push_back(static_cast<UInt8>(rest));
        }
        return true;
    }

    /// <summary>从字节流解码回整数序列。</summary>
    /// <param name="bytes">编码字节流。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] bool Decode(const std::vector<UInt8>& bytes,
                              std::vector<Int64>& output) const
    {
        output.clear();
        Int64 previous = 0;
        SizeType i = 0;
        while (i < bytes.size())
        {
            UInt64 zigzag = 0;
            int shift = 0;
            while (i < bytes.size())
            {
                const UInt8 byte = bytes[i++];
                zigzag |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { break; }
                shift += 7;
                if (shift > 63) { return false; }
            }
            const Int64 delta = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1u) + 1u));
            previous += delta;
            output.push_back(previous);
        }
        return true;
    }

    /// <summary>记录一次编码的字节长度（供统计用）。</summary>
    /// <param name="bytes">编码结果长度。</param>
    void NoteEncoded(SizeType bytes) noexcept { lastBytes_ = bytes; }

    /// <summary>取得编码上限。</summary>
    /// <returns>序列长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 47u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>告警去重 域的 AlertBitPacker：定宽位打包与解包。</summary>
class AlertBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    AlertBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 47u; }

    /// <summary>计算容纳 maxValue 所需位宽。</summary>
    /// <param name="maxValue">最大非负值。</param>
    /// <returns>位宽（0 值至少 1 位）。</returns>
    [[nodiscard]] static SizeType BitsFor(UInt32 maxValue) noexcept
    {
        SizeType bits = 1;
        while (maxValue > 1u) { maxValue >>= 1; ++bits; }
        return bits;
    }

    /// <summary>按固定位宽把无符号序列打包为字节流。</summary>
    /// <param name="values">输入值序列。</param>
    /// <param name="bits">位宽（1..32）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>打包成功返回 true。</returns>
    [[nodiscard]] static bool Pack(const std::vector<UInt32>& values, SizeType bits,
                                   std::vector<UInt8>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || values.size() > 47u) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        for (UInt32 value : values)
        {
            accumulator |= static_cast<UInt64>(value) << used;
            used += bits;
            while (used >= 8u)
            {
                output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                accumulator >>= 8;
                used -= 8u;
            }
        }
        if (used > 0u) { output.push_back(static_cast<UInt8>(accumulator & 0xFFu)); }
        return true;
    }

    /// <summary>按固定位宽从字节流解包出序列。</summary>
    /// <param name="bytes">打包字节流。</param>
    /// <param name="count">期望元素个数。</param>
    /// <param name="bits">位宽。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解包成功返回 true。</returns>
    [[nodiscard]] static bool Unpack(const std::vector<UInt8>& bytes, SizeType count,
                                     SizeType bits, std::vector<UInt32>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || count > 47u) { return false; }
        const SizeType need = (count * bits + 7u) / 8u;
        if (bytes.size() < need) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        SizeType index = 0;
        for (UInt8 byte : bytes)
        {
            accumulator |= static_cast<UInt64>(byte) << used;
            used += 8u;
            while (used >= bits && index < count)
            {
                const UInt64 mask = bits >= 64u ? ~0ULL : ((1ULL << bits) - 1u);
                output.push_back(static_cast<UInt32>(accumulator & mask));
                accumulator >>= bits;
                used -= bits;
                ++index;
            }
        }
        return index == count;
    }
};
/// <summary>告警去重 域的 AlertRunLengthCodec：字节游程编码与解码。</summary>
class AlertRunLengthCodec final
{
public:
    /// <summary>游程条目。</summary>
    struct Run final
    {
        /// <summary>字节值。</summary>
        UInt8 Value = 0;
        /// <summary>重复次数（1..255）。</summary>
        SizeType Count = 0;
    };

    /// <summary>构造编解码器。</summary>
    AlertRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 47u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 47u) { return false; }
        SizeType i = 0;
        while (i < data.size())
        {
            const UInt8 value = data[i];
            SizeType count = 1;
            while (i + count < data.size() && data[i + count] == value && count < 255u)
            {
                ++count;
            }
            runs.push_back(Run{ value, count });
            i += count;
        }
        return true;
    }

    /// <summary>从游程列表还原字节序列。</summary>
    /// <param name="runs">游程列表。</param>
    /// <param name="output">输出字节。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] static bool Decode(const std::vector<Run>& runs,
                                     std::vector<UInt8>& output)
    {
        output.clear();
        for (const Run& run : runs)
        {
            if (run.Count == 0 || run.Count > 255u) { return false; }
            output.insert(output.end(), run.Count, run.Value);
        }
        return output.size() <= 47u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>告警去重 域的 AlertTopKSelector：有界 Top-K 大顶堆。</summary>
class AlertTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 47）。</param>
    explicit AlertTopKSelector(SizeType k = 8) noexcept
        : k_(k < 47u ? k : 47u) {}

    /// <summary>取得 K 值。</summary>
    /// <returns>保留条数。</returns>
    [[nodiscard]] SizeType K() const noexcept { return k_; }

    /// <summary>取得已加入样本数。</summary>
    /// <returns>样本总数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Push(Int64 value)
    {
        ++total_;
        if (heap_.size() < k_)
        {
            heap_.push_back(value);
            SiftUp(heap_.size() - 1u);
            return;
        }
        if (heap_.empty() || value <= heap_[0]) { return; }
        heap_[0] = value;
        SiftDown(0);
    }

    /// <summary>取得当前 Top-K（未排序，堆序）。</summary>
    /// <returns>样本数组。</returns>
    [[nodiscard]] const std::vector<Int64>& Items() const noexcept { return heap_; }

    /// <summary>取得当前最小门槛值（堆顶）。</summary>
    /// <returns>门槛值；无样本返回 0。</returns>
    [[nodiscard]] Int64 Threshold() const noexcept
    {
        return heap_.empty() ? 0 : heap_[0];
    }

    /// <summary>清空样本。</summary>
    void Reset() noexcept
    {
        heap_.clear();
        total_ = 0;
    }

private:
    /// <summary>上浮调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftUp(SizeType index)
    {
        while (index > 0u)
        {
            const SizeType parent = (index - 1u) / 2u;
            if (heap_[parent] <= heap_[index]) { break; }
            std::swap(heap_[parent], heap_[index]);
            index = parent;
        }
    }

    /// <summary>下沉调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftDown(SizeType index)
    {
        for (;;)
        {
            const SizeType left = index * 2u + 1u;
            const SizeType right = left + 1u;
            SizeType smallest = index;
            if (left < heap_.size() && heap_[left] < heap_[smallest]) { smallest = left; }
            if (right < heap_.size() && heap_[right] < heap_[smallest]) { smallest = right; }
            if (smallest == index) { break; }
            std::swap(heap_[smallest], heap_[index]);
            index = smallest;
        }
    }

    /// <summary>保留条数。</summary>
    SizeType k_;
    /// <summary>小顶堆（堆顶为当前第 K 大）。</summary>
    std::vector<Int64> heap_;
    /// <summary>样本总数。</summary>
    SizeType total_ = 0;
};
/// <summary>告警去重 域的 AlertMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class AlertMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    AlertMovingVariance() noexcept = default;

    /// <summary>取得样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得当前均值。</summary>
    /// <returns>均值；无样本为 0。</returns>
    [[nodiscard]] Float64 Mean() const noexcept
    {
        return count_ == 0u ? 0.0 : sum_ / static_cast<Float64>(count_);
    }

    /// <summary>取得样本方差（无偏，n-1）。</summary>
    /// <returns>方差；样本数不足 2 时为 0。</returns>
    [[nodiscard]] Float64 Variance() const noexcept
    {
        if (count_ < 2u) { return 0.0; }
        const Float64 count = static_cast<Float64>(count_);
        const Float64 mean = sum_ / count;
        const Float64 total = sumSq_ - count * mean * mean;
        const Float64 value = total / (count - 1.0);
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>取得总体方差（n）。</summary>
    /// <returns>方差。</returns>
    [[nodiscard]] Float64 PopulationVariance() const noexcept
    {
        if (count_ == 0u) { return 0.0; }
        const Float64 mean = sum_ / static_cast<Float64>(count_);
        const Float64 value = sumSq_ / static_cast<Float64>(count_) - mean * mean;
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>加入一个样本（单遍累加，无逐样本依赖链）。</summary>
    /// <param name="value">样本值。</param>
    void Push(Float64 value)
    {
        sum_ += value;
        sumSq_ += value * value;
        ++count_;
    }

    /// <summary>合并另一个统计器。</summary>
    /// <param name="other">另一统计器。</param>
    void Merge(const AlertMovingVariance& other)
    {
        sum_ += other.sum_;
        sumSq_ += other.sumSq_;
        count_ += other.count_;
    }

    /// <summary>清空统计。</summary>
    void Reset() noexcept
    {
        sum_ = 0.0;
        sumSq_ = 0.0;
        count_ = 0;
    }

private:
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
    /// <summary>样本和。</summary>
    Float64 sum_ = 0.0;
    /// <summary>样本平方和。</summary>
    Float64 sumSq_ = 0.0;
};
/// <summary>告警去重 域的 AlertExponentialSmoother：指数加权滑动平均。</summary>
class AlertExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit AlertExponentialSmoother(Float64 alpha = 0.5) noexcept
        : alpha_(alpha > 0.0 && alpha <= 1.0 ? alpha : 0.5) {}

    /// <summary>取得平滑系数。</summary>
    /// <returns>系数值。</returns>
    [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

    /// <summary>取得当前平滑值。</summary>
    /// <returns>平滑值；未初始化为 0。</returns>
    [[nodiscard]] Float64 Value() const noexcept { return value_; }

    /// <summary>判断是否已有样本。</summary>
    /// <returns>已喂入样本返回 true。</returns>
    [[nodiscard]] bool HasValue() const noexcept { return primed_; }

    /// <summary>取得累计喂入样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>喂入一个新样本。</summary>
    /// <param name="sample">样本值。</param>
    void Push(Float64 sample)
    {
        if (!primed_)
        {
            value_ = sample;
            primed_ = true;
        }
        else
        {
            value_ = alpha_ * sample + (1.0 - alpha_) * value_;
        }
        ++count_;
    }

    /// <summary>重置并指定种子值。</summary>
    /// <param name="seed">初始平滑值。</param>
    void Reset(Float64 seed = 0.0) noexcept
    {
        value_ = seed;
        primed_ = seed != 0.0;
        count_ = 0;
    }

    /// <summary>取得平滑上限（与 47 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 47u; }

private:
    /// <summary>平滑系数。</summary>
    Float64 alpha_;
    /// <summary>当前平滑值。</summary>
    Float64 value_ = 0.0;
    /// <summary>是否已初始化。</summary>
    bool primed_ = false;
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
};
/// <summary>告警去重 域的 AlertHistogramBuckets：等距分桶直方图。</summary>
class AlertHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    AlertHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(47))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(47);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 47u; }

    /// <summary>取得桶宽。</summary>
    /// <returns>每桶宽度。</returns>
    [[nodiscard]] Float64 Width() const noexcept { return width_; }

    /// <summary>取得下界。</summary>
    /// <returns>下界。</returns>
    [[nodiscard]] Float64 Lower() const noexcept { return lower_; }

    /// <summary>取得落入桶内的样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType InnerCount() const noexcept { return inner_; }

    /// <summary>取得低于下界的样本数。</summary>
    /// <returns>下溢计数。</returns>
    [[nodiscard]] SizeType Underflow() const noexcept { return under_; }

    /// <summary>取得高于上界的样本数。</summary>
    /// <returns>上溢计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return over_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Add(Float64 value)
    {
        if (value < lower_) { ++under_; return; }
        if (value >= upper_) { ++over_; return; }
        SizeType index = static_cast<SizeType>((value - lower_) / width_);
        if (index >= 47u) { index = 47u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 47u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 47u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 47u; ++i) { buckets_[i] = 0; }
        inner_ = 0;
        under_ = 0;
        over_ = 0;
    }

private:
    /// <summary>下界。</summary>
    Float64 lower_;
    /// <summary>上界。</summary>
    Float64 upper_;
    /// <summary>桶宽。</summary>
    Float64 width_ = 1.0;
    /// <summary>桶计数。</summary>
    SizeType buckets_[47] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>告警去重 域的 AlertUniqueCounter：基于指纹表的近似去重计数。</summary>
class AlertUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 47）。</param>
    explicit AlertUniqueCounter(SizeType capacity = 47u) noexcept
        : capacity_(capacity < 47u ? capacity : 47u) {}

    /// <summary>取得去重结果。</summary>
    /// <returns>唯一指纹数。</returns>
    [[nodiscard]] SizeType Unique() const noexcept { return unique_; }

    /// <summary>取得喂入总数。</summary>
    /// <returns>喂入计数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>取得指纹槽数。</summary>
    /// <returns>容量。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>判断是否已饱和（无法再登记新指纹）。</summary>
    /// <returns>饱和返回 true。</returns>
    [[nodiscard]] bool Saturated() const noexcept { return saturated_; }

    /// <summary>喂入一个键，按 64 位指纹登记。</summary>
    /// <param name="key">整数键。</param>
    void Add(Int64 key)
    {
        ++total_;
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (slots_[slot] == fingerprint) { return; }
            if (!used_[slot])
            {
                used_[slot] = true;
                slots_[slot] = fingerprint;
                ++unique_;
                if (unique_ == capacity_) { saturated_ = true; }
                return;
            }
        }
        saturated_ = true;
    }

    /// <summary>判断键的指纹是否已登记。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>已登记返回 true。</returns>
    [[nodiscard]] bool Contains(Int64 key) const noexcept
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (!used_[slot]) { return false; }
            if (slots_[slot] == fingerprint) { return true; }
        }
        return false;
    }

    /// <summary>清空指纹表。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < capacity_; ++i) { used_[i] = false; }
        unique_ = 0;
        total_ = 0;
        saturated_ = false;
    }

private:
    /// <summary>计算键的 FNV-1a 64 位指纹。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>指纹值。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>指纹槽。</summary>
    std::vector<UInt64> slots_ = std::vector<UInt64>(47u < 4096u ? 47u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(47u < 4096u ? 47u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>告警去重 域的 AlertLeaseManager：时间片租约授予与回收。</summary>
class AlertLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 47）。</param>
    explicit AlertLeaseManager(SizeType maxActive = 47u) noexcept
        : maxActive_(maxActive < 47u ? maxActive : 47u) {}

    /// <summary>取得最大并发租约数。</summary>
    /// <returns>上限值。</returns>
    [[nodiscard]] SizeType MaxActive() const noexcept { return maxActive_; }

    /// <summary>取得当前活跃租约数。</summary>
    /// <returns>活跃数量。</returns>
    [[nodiscard]] SizeType Active() const noexcept { return leases_.size(); }

    /// <summary>取得累计过期租约数。</summary>
    /// <returns>过期计数。</returns>
    [[nodiscard]] SizeType Expired() const noexcept { return expired_; }

    /// <summary>授予租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="ttl">存活时长（tick 数）。</param>
    /// <returns>授予成功返回 true。</returns>
    bool Grant(Int64 holder, Int64 ttl)
    {
        if (ttl <= 0 || leases_.size() >= maxActive_) { return false; }
        leases_.push_back(Lease{ holder, ttl });
        ++granted_;
        return true;
    }

    /// <summary>续租指定持有者的全部租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="extra">续期时长。</param>
    /// <returns>至少续约一条返回 true。</returns>
    bool Renew(Int64 holder, Int64 extra)
    {
        bool renewed = false;
        for (Lease& lease : leases_)
        {
            if (lease.Holder == holder)
            {
                lease.Ticks += extra;
                renewed = true;
            }
        }
        return renewed;
    }

    /// <summary>推进一个时间片，回收到期租约。</summary>
    void Tick()
    {
        SizeType write = 0;
        for (SizeType i = 0; i < leases_.size(); ++i)
        {
            if (leases_[i].Ticks > 1) { leases_[i].Ticks -= 1; }
            else { ++expired_; continue; }
            leases_[write++] = leases_[i];
        }
        leases_.resize(write);
    }

    /// <summary>判断持有者是否持有活跃租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <returns>持有返回 true。</returns>
    [[nodiscard]] bool Holds(Int64 holder) const noexcept
    {
        for (const Lease& lease : leases_)
        {
            if (lease.Holder == holder) { return true; }
        }
        return false;
    }

    /// <summary>取得累计授予次数。</summary>
    /// <returns>授予计数。</returns>
    [[nodiscard]] SizeType Granted() const noexcept { return granted_; }

    /// <summary>清空租约。</summary>
    void Clear() noexcept
    {
        leases_.clear();
        expired_ = 0;
        granted_ = 0;
    }

private:
    /// <summary>租约条目。</summary>
    struct Lease final
    {
        /// <summary>持有者编号。</summary>
        Int64 Holder;
        /// <summary>剩余存活时长。</summary>
        Int64 Ticks;
    };
    /// <summary>最大并发数。</summary>
    SizeType maxActive_;
    /// <summary>活跃租约。</summary>
    std::vector<Lease> leases_;
    /// <summary>过期计数。</summary>
    SizeType expired_ = 0;
    /// <summary>授予计数。</summary>
    SizeType granted_ = 0;
};
/// <summary>告警去重 域的 AlertQuotaTracker：周期配额窗口。</summary>
class AlertQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    AlertQuotaTracker(Int64 quota = 47, Int64 windowTicks = 100) noexcept
        : quota_(quota), window_(windowTicks > 0 ? windowTicks : 1) {}

    /// <summary>取得配额上限。</summary>
    /// <returns>配额值。</returns>
    [[nodiscard]] Int64 Quota() const noexcept { return quota_; }

    /// <summary>取得窗口长度。</summary>
    /// <returns>窗口 tick 数。</returns>
    [[nodiscard]] Int64 Window() const noexcept { return window_; }

    /// <summary>取得本窗口已用量。</summary>
    /// <returns>已用量。</returns>
    [[nodiscard]] Int64 Used() const noexcept { return used_; }

    /// <summary>取得本窗口剩余量。</summary>
    /// <returns>剩余量。</returns>
    [[nodiscard]] Int64 Remaining() const noexcept
    {
        return used_ >= quota_ ? 0 : quota_ - used_;
    }

    /// <summary>取得历史窗口数。</summary>
    /// <returns>窗口轮转次数。</returns>
    [[nodiscard]] SizeType Windows() const noexcept { return windows_; }

    /// <summary>在当前窗口内消耗配额。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>配额足够返回 true。</returns>
    bool Consume(Int64 amount)
    {
        if (amount < 0 || used_ + amount > quota_) { return false; }
        used_ += amount;
        return true;
    }

    /// <summary>推进时间并在窗口滚动时重置配额。</summary>
    /// <param name="ticks">经过的 tick 数。</param>
    void Tick(Int64 ticks = 1)
    {
        if (ticks <= 0) { return; }
        elapsed_ += ticks;
        while (elapsed_ >= window_)
        {
            elapsed_ -= window_;
            used_ = 0;
            ++windows_;
        }
    }

    /// <summary>重置统计。</summary>
    void Reset() noexcept
    {
        used_ = 0;
        elapsed_ = 0;
        windows_ = 0;
    }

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
};
/// <summary>告警去重 域的 AlertPriorityDeduper：按优先级保留的去重表。</summary>
class AlertPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit AlertPriorityDeduper(SizeType capacity = 47u) noexcept
        : capacity_(capacity < 47u ? capacity : 47u) {}

    /// <summary>取得条目数。</summary>
    /// <returns>条目数量。</returns>
    [[nodiscard]] SizeType Size() const noexcept { return entries_.size(); }

    /// <summary>取得容量。</summary>
    /// <returns>容量上限。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得被更高优先级覆盖的次数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Superseded() const noexcept { return superseded_; }

    /// <summary>登记键与优先级；同键只保留最高优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">优先级（越大越高）。</param>
    /// <returns>新键返回 true；被覆盖返回 false。</returns>
    bool Offer(Int64 key, Int64 priority)
    {
        for (Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                if (priority > entry.Priority)
                {
                    entry.Priority = priority;
                    ++superseded_;
                }
                return false;
            }
        }
        if (entries_.size() >= capacity_)
        {
            SizeType victim = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {
                if (entries_[i].Priority < entries_[victim].Priority) { victim = i; }
            }
            if (entries_[victim].Priority >= priority) { return false; }
            entries_[victim] = Entry{ key, priority };
            return true;
        }
        entries_.push_back(Entry{ key, priority });
        return true;
    }

    /// <summary>读取键的保留优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">输出优先级。</param>
    /// <returns>存在返回 true。</returns>
    [[nodiscard]] bool Best(Int64 key, Int64& priority) const noexcept
    {
        for (const Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                priority = entry.Priority;
                return true;
            }
        }
        return false;
    }

    /// <summary>取得最高优先级键。</summary>
    /// <returns>键值；空表返回 0。</returns>
    [[nodiscard]] Int64 TopKey() const noexcept
    {
        if (entries_.empty()) { return 0; }
        SizeType best = 0;
        for (SizeType i = 1; i < entries_.size(); ++i)
        {
            if (entries_[i].Priority > entries_[best].Priority) { best = i; }
        }
        return entries_[best].Key;
    }

    /// <summary>删除键。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>删除成功返回 true。</returns>
    bool Remove(Int64 key)
    {
        for (SizeType i = 0; i < entries_.size(); ++i)
        {
            if (entries_[i].Key == key)
            {
                entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        entries_.clear();
        superseded_ = 0;
    }

private:
    /// <summary>条目。</summary>
    struct Entry final
    {
        /// <summary>键。</summary>
        Int64 Key;
        /// <summary>优先级。</summary>
        Int64 Priority;
    };
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>条目表。</summary>
    std::vector<Entry> entries_;
    /// <summary>覆盖计数。</summary>
    SizeType superseded_ = 0;
};
/// <summary>告警去重 域的 AlertShadowBuffer：读写分离双缓冲。</summary>
class AlertShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit AlertShadowBuffer(SizeType capacity = 47u) noexcept
        : capacity_(capacity < 47u ? capacity : 47u) {}

    /// <summary>取得单侧容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得已发布侧元素数。</summary>
    /// <returns>发布数量。</returns>
    [[nodiscard]] SizeType FrontSize() const noexcept { return front_.size(); }

    /// <summary>取得待发布元素数。</summary>
    /// <returns>写入数量。</returns>
    [[nodiscard]] SizeType PendingSize() const noexcept { return back_.size(); }

    /// <summary>取得累计发布次数。</summary>
    /// <returns>提交计数。</returns>
    [[nodiscard]] SizeType Commits() const noexcept { return commits_; }

    /// <summary>向待发布侧追加元素。</summary>
    /// <param name="value">元素值。</param>
    /// <returns>容量未满返回 true。</returns>
    bool Write(Int64 value)
    {
        if (back_.size() >= capacity_) { return false; }
        back_.push_back(value);
        return true;
    }

    /// <summary>把待发布侧发布为读侧（交换双缓冲）。</summary>
    void Commit()
    {
        front_.swap(back_);
        back_.clear();
        ++commits_;
    }

    /// <summary>读取已发布侧元素。</summary>
    /// <param name="index">下标。</param>
    /// <returns>元素值；越界返回 0。</returns>
    [[nodiscard]] Int64 Read(SizeType index) const noexcept
    {
        return index < front_.size() ? front_[index] : 0;
    }

    /// <summary>清空两侧。</summary>
    void Clear() noexcept
    {
        front_.clear();
        back_.clear();
        commits_ = 0;
    }

private:
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>已发布侧。</summary>
    std::vector<Int64> front_;
    /// <summary>待发布侧。</summary>
    std::vector<Int64> back_;
    /// <summary>提交计数。</summary>
    SizeType commits_ = 0;
};
/// <summary>告警去重 域的 AlertChunkSplitter：定长分块与余量处理。</summary>
class AlertChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit AlertChunkSplitter(SizeType chunkSize = 16) noexcept
        : chunkSize_(chunkSize > 0 ? chunkSize : 1) {}

    /// <summary>取得块大小。</summary>
    /// <returns>块大小。</returns>
    [[nodiscard]] SizeType ChunkSize() const noexcept { return chunkSize_; }

    /// <summary>计算序列的完整块数。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>完整块数。</returns>
    [[nodiscard]] SizeType FullChunks(SizeType length) const noexcept
    {
        return length / chunkSize_;
    }

    /// <summary>计算末尾余量大小。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>余量字节数。</returns>
    [[nodiscard]] SizeType Remainder(SizeType length) const noexcept
    {
        return length % chunkSize_;
    }

    /// <summary>把文本切分为定长块（余量并入最后一块）。</summary>
    /// <param name="text">输入文本。</param>
    /// <returns>块列表。</returns>
    [[nodiscard]] std::vector<String> Split(const String& text) const
    {
        std::vector<String> chunks;
        if (text.Length() > 47u) { return chunks; }
        for (SizeType i = 0; i < text.Length(); i += chunkSize_)
        {
            const SizeType take = (i + chunkSize_ <= text.Length())
                ? chunkSize_ : text.Length() - i;
            chunks.push_back(text.SubString(i, take));
        }
        return chunks;
    }

    /// <summary>按块编号提取指定块。</summary>
    /// <param name="text">输入文本。</param>
    /// <param name="index">块编号。</param>
    /// <returns>块内容；越界返回空串。</returns>
    [[nodiscard]] String ChunkAt(const String& text, SizeType index) const
    {
        const SizeType start = index * chunkSize_;
        if (start >= text.Length()) { return String(); }
        const SizeType take = (start + chunkSize_ <= text.Length())
            ? chunkSize_ : text.Length() - start;
        return text.SubString(start, take);
    }

    /// <summary>取得块数量。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>块数（含余量块）。</returns>
    [[nodiscard]] SizeType ChunkCount(SizeType length) const noexcept
    {
        return length == 0u ? 0u : (length + chunkSize_ - 1u) / chunkSize_;
    }

private:
    /// <summary>块大小。</summary>
    SizeType chunkSize_;
};
/// <summary>告警去重 域的 AlertHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class AlertHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    AlertHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 47u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 47u) { return false; }
        leaves_[index] = Fingerprint(value);
        if (leafCount_ <= index) { leafCount_ = index + 1u; }
        built_ = false;
        return true;
    }

    /// <summary>取得叶子数。</summary>
    /// <returns>叶子数量。</returns>
    [[nodiscard]] SizeType LeafCount() const noexcept { return leafCount_; }

    /// <summary>取得树高（0 表示无叶子）。</summary>
    /// <returns>树高。</returns>
    [[nodiscard]] SizeType Height() const noexcept
    {
        SizeType height = 0;
        SizeType level = leafCount_;
        while (level > 1u) { level = (level + 1u) / 2u; ++height; }
        return height;
    }

    /// <summary>构建内部节点指纹。</summary>
    void Build()
    {
        SizeType level = leafCount_;
        SizeType offset = 0;
        SizeType source = 0;
        for (SizeType i = 0; i < level; ++i) { nodes_[offset + i] = leaves_[i]; }
        while (level > 1u)
        {
            const SizeType next = (level + 1u) / 2u;
            for (SizeType i = 0; i < next; ++i)
            {
                const UInt64 left = nodes_[offset + i * 2u];
                const UInt64 right = (i * 2u + 1u < level)
                    ? nodes_[offset + i * 2u + 1u] : left;
                nodes_[offset + level + i] = Mix(left, right);
            }
            offset += level;
            level = next;
        }
        root_ = level == 0u ? 0u : nodes_[offset];
        built_ = true;
    }

    /// <summary>取得根指纹（未构建时先构建）。</summary>
    /// <returns>根指纹值。</returns>
    [[nodiscard]] UInt64 Root()
    {
        if (!built_) { Build(); }
        return root_;
    }

    /// <summary>取得指定叶子的指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <returns>指纹值；越界返回 0。</returns>
    [[nodiscard]] UInt64 LeafHash(SizeType index) const noexcept
    {
        return index < 47u ? leaves_[index] : 0u;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        leafCount_ = 0;
        root_ = 0;
        built_ = false;
    }

private:
    /// <summary>计算 64 位 FNV-1a 指纹。</summary>
    /// <param name="value">整数值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 value) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(value >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>混合两个子节点指纹。</summary>
    /// <param name="left">左指纹。</param>
    /// <param name="right">右指纹。</param>
    /// <returns>父指纹。</returns>
    [[nodiscard]] static UInt64 Mix(UInt64 left, UInt64 right) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(left >> (i * 8));
            hash *= 1099511628211ULL;
        }
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(right >> (i * 8));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>叶子指纹。</summary>
    UInt64 leaves_[47] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[47 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 240：Publish · 发布双缓冲
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0240
{
/// <summary>发布双缓冲 域的 PublishBatchAggregator：按条数预算聚批。</summary>
class PublishBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit PublishBatchAggregator(SizeType batchSize = 60u) noexcept
        : batchSize_(batchSize < 60u ? batchSize : 60u) {}

    /// <summary>取得单批上限。</summary>
    /// <returns>批大小。</returns>
    [[nodiscard]] SizeType BatchSize() const noexcept { return batchSize_; }

    /// <summary>取得待发送条数。</summary>
    /// <returns>缓冲中的条数。</returns>
    [[nodiscard]] SizeType Pending() const noexcept { return pending_.size(); }

    /// <summary>取得累计完成的批数。</summary>
    /// <returns>已取出的批数。</returns>
    [[nodiscard]] SizeType Batches() const noexcept { return batches_; }

    /// <summary>加入一条负载；超出批预算返回 false。</summary>
    /// <param name="payload">负载数值。</param>
    /// <returns>加入成功返回 true。</returns>
    bool Add(Int64 payload)
    {
        if (pending_.size() >= batchSize_) { return false; }
        pending_.push_back(payload);
        ++accepted_;
        return true;
    }

    /// <summary>缓冲满时取出整批，否则返回空批。</summary>
    /// <returns>整批负载数组；未满时为空。</returns>
    [[nodiscard]] std::vector<Int64> TakeIfFull()
    {
        if (pending_.size() < batchSize_) { return {}; }
        return Take();
    }

    /// <summary>取出当前缓冲作为一批（可为部分批）。</summary>
    /// <returns>批内负载数组。</returns>
    [[nodiscard]] std::vector<Int64> Take()
    {
        std::vector<Int64> batch;
        batch.swap(pending_);
        if (!batch.empty()) { ++batches_; }
        return batch;
    }

    /// <summary>取得累计接受条数。</summary>
    /// <returns>总条数。</returns>
    [[nodiscard]] SizeType Accepted() const noexcept { return accepted_; }

    /// <summary>清空缓冲并重置统计。</summary>
    void Reset() noexcept
    {
        pending_.clear();
        batches_ = 0;
        accepted_ = 0;
    }

private:
    /// <summary>单批上限。</summary>
    SizeType batchSize_;
    /// <summary>待发送缓冲。</summary>
    std::vector<Int64> pending_;
    /// <summary>完成批数。</summary>
    SizeType batches_ = 0;
    /// <summary>累计接受条数。</summary>
    SizeType accepted_ = 0;
};
/// <summary>发布双缓冲 域的 PublishDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class PublishDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit PublishDedupWindow(SizeType capacity = 60u) noexcept
        : capacity_(capacity < 60u ? capacity : 60u) {}

    /// <summary>取得窗口容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得窗口内键数。</summary>
    /// <returns>键数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得判定为重复的次数。</summary>
    /// <returns>重复计数。</returns>
    [[nodiscard]] SizeType Duplicates() const noexcept { return duplicates_; }

    /// <summary>取得窗口接受的唯一键次数。</summary>
    /// <returns>唯一计数。</returns>
    [[nodiscard]] SizeType Uniques() const noexcept { return uniques_; }

    /// <summary>判断键在窗口内是否首次出现并记录。</summary>
    /// <param name="key">键值。</param>
    /// <returns>首次出现返回 true；重复返回 false。</returns>
    /// <remarks>用 64 位指纹表做 O(1) 成员判定，环形缓冲维护淘汰顺序。</remarks>
    bool Seen(Int64 key)
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < tableSize_; ++probe)
        {
            const SizeType slot =
                static_cast<SizeType>((fingerprint + static_cast<UInt64>(probe)) &
                                      (tableSize_ - 1u));
            if (!occupied_[slot])
            {
                Insert(key, fingerprint, slot);
                ++uniques_;
                return true;
            }
            if (fingerprints_[slot] == fingerprint &&
                ring_[ringIndex_[slot]] == key)
            {
                ++duplicates_;
                return false;
            }
        }
        return false;
    }

    /// <summary>清空窗口与统计。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < tableSize_; ++i) { occupied_[i] = 0; }
        head_ = 0;
        count_ = 0;
        duplicates_ = 0;
        uniques_ = 0;
    }

private:
    /// <summary>计算键的 64 位 FNV-1a 指纹。</summary>
    /// <param name="key">键值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>把新键写入环形缓冲并在指纹表中登记。</summary>
    /// <param name="key">键值。</param>
    /// <param name="fingerprint">键指纹。</param>
    /// <param name="slot">指纹表空闲槽位。</param>
    void Insert(Int64 key, UInt64 fingerprint, SizeType slot)
    {
        SizeType ringSlot = 0;
        if (count_ < capacity_)
        {
            ringSlot = (head_ + count_) % capacity_;
            ++count_;
        }
        else
        {
            // 淘汰最旧键：先释放它的指纹槽，再复用环形槽位。
            ringSlot = head_;
            const SizeType oldSlot = slotOfRing_[ringSlot];
            occupied_[oldSlot] = 0;
            head_ = (head_ + 1u) % capacity_;
        }
        ring_[ringSlot] = key;
        occupied_[slot] = 1;
        fingerprints_[slot] = fingerprint;
        ringIndex_[slot] = ringSlot;
        slotOfRing_[ringSlot] = slot;
    }

    /// <summary>窗口容量。</summary>
    SizeType capacity_;
    /// <summary>环形键缓冲。</summary>
    std::vector<Int64> ring_ =
        std::vector<Int64>(static_cast<SizeType>(60u < 4096u ? 60u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(60u < 4096u ? 60u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>发布双缓冲 域的 PublishPercentileTracker：定宽直方图近似分位数。</summary>
class PublishPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 60)。</summary>
    PublishPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 60; }

    /// <summary>取得已统计样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return total_; }

    /// <summary>取得溢出样本数（值超出值域）。</summary>
    /// <returns>溢出计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return overflow_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">非负样本值。</param>
    void Add(Int64 value)
    {
        // 负值经补码转换后必然大于等于值域上界，与溢出共用一条无符号比较。
        const UInt64 normalized = static_cast<UInt64>(value);
        if (normalized >= static_cast<UInt64>(60))
        {
            ++overflow_;
            ++total_;
            return;
        }
        ++buckets_[static_cast<SizeType>(value)];
        ++total_;
    }

    /// <summary>取近似分位数：返回累积计数达到 p 的最小桶下标。</summary>
    /// <param name="percent">0..100 的百分位。</param>
    /// <returns>桶下标；无样本返回 -1。</returns>
    [[nodiscard]] Int64 Percentile(SizeType percent) const
    {
        if (total_ == 0 || percent > 100u) { return -1; }
        const SizeType target = (total_ * percent + 99u) / 100u;
        SizeType cumulative = 0;
        for (SizeType i = 0; i < static_cast<SizeType>(60); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(60) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(60) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(60); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[60] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>发布双缓冲 域的 PublishLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class PublishLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（60 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    PublishLeakyBucket(SizeType capacity = 60u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 60u ? capacity : 60u)),
          leak_(leakPerTick > 0 ? leakPerTick : 1) {}

    /// <summary>取得当前水位。</summary>
    /// <returns>水位值。</returns>
    [[nodiscard]] Int64 Level() const noexcept { return level_; }

    /// <summary>取得桶容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] Int64 Capacity() const noexcept { return capacity_; }

    /// <summary>尝试取水；水位不足时拒绝。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>成功扣减返回 true。</returns>
    bool TryConsume(Int64 amount)
    {
        if (amount < 0 || level_ < amount) { return false; }
        level_ -= amount;
        ++consumed_;
        return true;
    }

    /// <summary>推进入水并滴漏。</summary>
    /// <param name="inflow">本次入水量。</param>
    /// <param name="ticks">经过的滴漏步数。</param>
    void Tick(Int64 inflow, Int64 ticks = 1)
    {
        Int64 leaked = leak_ * (ticks > 0 ? ticks : 1);
        level_ += inflow;
        if (level_ > capacity_) { level_ = capacity_; ++dropped_; }
        level_ -= leaked;
        if (level_ < 0) { level_ = 0; }
    }

    /// <summary>取得溢出丢弃量。</summary>
    /// <returns>丢弃计数。</returns>
    [[nodiscard]] Int64 Dropped() const noexcept { return dropped_; }

    /// <summary>取得累计取水量。</summary>
    /// <returns>取水计数。</returns>
    [[nodiscard]] Int64 Consumed() const noexcept { return consumed_; }

    /// <summary>清空水位与统计。</summary>
    void Reset() noexcept
    {
        level_ = 0;
        dropped_ = 0;
        consumed_ = 0;
    }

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
};
/// <summary>发布双缓冲 域的 PublishWeightedRoundRobin：加权轮询选择器。</summary>
class PublishWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    PublishWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 60u) { return false; }
        candidates_.push_back(Candidate{ weight, weight });
        total_ += weight;
        return true;
    }

    /// <summary>取得候选数量。</summary>
    /// <returns>候选个数。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return candidates_.size(); }

    /// <summary>取得总权重。</summary>
    /// <returns>权重和。</returns>
    [[nodiscard]] SizeType TotalWeight() const noexcept { return total_; }

    /// <summary>按加权轮询选取候选下标（平滑权重递减算法）。</summary>
    /// <returns>候选下标；无候选返回 -1。</returns>
    [[nodiscard]] Int32 Pick()
    {
        if (candidates_.empty()) { return -1; }
        SizeType best = 0;
        for (SizeType i = 0; i < candidates_.size(); ++i)
        {
            candidates_[i].Current += candidates_[i].Weight;
            if (candidates_[i].Current > candidates_[best].Current) { best = i; }
        }
        candidates_[best].Current -= total_;
        ++picks_;
        return static_cast<Int32>(best);
    }

    /// <summary>取得累计选取次数。</summary>
    /// <returns>选取计数。</returns>
    [[nodiscard]] SizeType Picks() const noexcept { return picks_; }

    /// <summary>清空候选。</summary>
    void Clear() noexcept
    {
        candidates_.clear();
        total_ = 0;
        picks_ = 0;
    }

private:
    /// <summary>候选条目。</summary>
    struct Candidate final
    {
        /// <summary>静态权重。</summary>
        SizeType Weight;
        /// <summary>平滑当前权重。</summary>
        SizeType Current;
    };
    /// <summary>候选列表。</summary>
    std::vector<Candidate> candidates_;
    /// <summary>总权重。</summary>
    SizeType total_ = 0;
    /// <summary>选取计数。</summary>
    SizeType picks_ = 0;
};
/// <summary>发布双缓冲 域的 PublishRingJournal：带序号的环形追加日志。</summary>
class PublishRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit PublishRingJournal(SizeType capacity = 60u) noexcept
        : capacity_(capacity < 60u ? capacity : 60u) {}

    /// <summary>取得槽数。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得最新序号（从 1 开始，0 表示空日志）。</summary>
    /// <returns>最新序号。</returns>
    [[nodiscard]] UInt64 LatestSeq() const noexcept { return latest_; }

    /// <summary>取得被覆盖的条目数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Overwritten() const noexcept { return overwritten_; }

    /// <summary>追加一条记录并返回其序号。</summary>
    /// <param name="payload">记录负载。</param>
    /// <returns>新序号。</returns>
    UInt64 Append(Int64 payload)
    {
        ++latest_;
        const SizeType slot = static_cast<SizeType>((latest_ - 1u) % capacity_);
        if (filled_ == capacity_) { ++overwritten_; }
        else { ++filled_; }
        slots_[slot] = payload;
        return latest_;
    }

    /// <summary>按序号读取记录。</summary>
    /// <param name="seq">条目序号。</param>
    /// <param name="output">输出负载。</param>
    /// <returns>序号仍在窗口内返回 true。</returns>
    [[nodiscard]] bool At(UInt64 seq, Int64& output) const
    {
        if (seq == 0 || seq > latest_ || latest_ - seq >= capacity_)
        {
            return false;
        }
        const SizeType slot = static_cast<SizeType>((seq - 1u) % capacity_);
        output = slots_[slot];
        return true;
    }

    /// <summary>清空日志。</summary>
    void Clear() noexcept
    {
        latest_ = 0;
        filled_ = 0;
        overwritten_ = 0;
    }

private:
    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>环形槽数据。</summary>
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(60u < 4096u ? 60u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>发布双缓冲 域的 PublishDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class PublishDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    PublishDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 60）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 60u) { return false; }
        Int64 previous = 0;
        for (Int64 value : values)
        {
            const Int64 delta = value - previous;
            previous = value;
            const UInt64 zigzag = static_cast<UInt64>((delta << 1) ^ (delta >> 63));
            UInt64 rest = zigzag;
            while (rest >= 0x80u)
            {
                output.push_back(static_cast<UInt8>((rest & 0x7Fu) | 0x80u));
                rest >>= 7;
            }
            output.push_back(static_cast<UInt8>(rest));
        }
        return true;
    }

    /// <summary>从字节流解码回整数序列。</summary>
    /// <param name="bytes">编码字节流。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] bool Decode(const std::vector<UInt8>& bytes,
                              std::vector<Int64>& output) const
    {
        output.clear();
        Int64 previous = 0;
        SizeType i = 0;
        while (i < bytes.size())
        {
            UInt64 zigzag = 0;
            int shift = 0;
            while (i < bytes.size())
            {
                const UInt8 byte = bytes[i++];
                zigzag |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { break; }
                shift += 7;
                if (shift > 63) { return false; }
            }
            const Int64 delta = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1u) + 1u));
            previous += delta;
            output.push_back(previous);
        }
        return true;
    }

    /// <summary>记录一次编码的字节长度（供统计用）。</summary>
    /// <param name="bytes">编码结果长度。</param>
    void NoteEncoded(SizeType bytes) noexcept { lastBytes_ = bytes; }

    /// <summary>取得编码上限。</summary>
    /// <returns>序列长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 60u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>发布双缓冲 域的 PublishBitPacker：定宽位打包与解包。</summary>
class PublishBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    PublishBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 60u; }

    /// <summary>计算容纳 maxValue 所需位宽。</summary>
    /// <param name="maxValue">最大非负值。</param>
    /// <returns>位宽（0 值至少 1 位）。</returns>
    [[nodiscard]] static SizeType BitsFor(UInt32 maxValue) noexcept
    {
        SizeType bits = 1;
        while (maxValue > 1u) { maxValue >>= 1; ++bits; }
        return bits;
    }

    /// <summary>按固定位宽把无符号序列打包为字节流。</summary>
    /// <param name="values">输入值序列。</param>
    /// <param name="bits">位宽（1..32）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>打包成功返回 true。</returns>
    [[nodiscard]] static bool Pack(const std::vector<UInt32>& values, SizeType bits,
                                   std::vector<UInt8>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || values.size() > 60u) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        for (UInt32 value : values)
        {
            accumulator |= static_cast<UInt64>(value) << used;
            used += bits;
            while (used >= 8u)
            {
                output.push_back(static_cast<UInt8>(accumulator & 0xFFu));
                accumulator >>= 8;
                used -= 8u;
            }
        }
        if (used > 0u) { output.push_back(static_cast<UInt8>(accumulator & 0xFFu)); }
        return true;
    }

    /// <summary>按固定位宽从字节流解包出序列。</summary>
    /// <param name="bytes">打包字节流。</param>
    /// <param name="count">期望元素个数。</param>
    /// <param name="bits">位宽。</param>
    /// <param name="output">输出序列。</param>
    /// <returns>解包成功返回 true。</returns>
    [[nodiscard]] static bool Unpack(const std::vector<UInt8>& bytes, SizeType count,
                                     SizeType bits, std::vector<UInt32>& output)
    {
        output.clear();
        if (bits == 0 || bits > 32 || count > 60u) { return false; }
        const SizeType need = (count * bits + 7u) / 8u;
        if (bytes.size() < need) { return false; }
        UInt64 accumulator = 0;
        SizeType used = 0;
        SizeType index = 0;
        for (UInt8 byte : bytes)
        {
            accumulator |= static_cast<UInt64>(byte) << used;
            used += 8u;
            while (used >= bits && index < count)
            {
                const UInt64 mask = bits >= 64u ? ~0ULL : ((1ULL << bits) - 1u);
                output.push_back(static_cast<UInt32>(accumulator & mask));
                accumulator >>= bits;
                used -= bits;
                ++index;
            }
        }
        return index == count;
    }
};
/// <summary>发布双缓冲 域的 PublishRunLengthCodec：字节游程编码与解码。</summary>
class PublishRunLengthCodec final
{
public:
    /// <summary>游程条目。</summary>
    struct Run final
    {
        /// <summary>字节值。</summary>
        UInt8 Value = 0;
        /// <summary>重复次数（1..255）。</summary>
        SizeType Count = 0;
    };

    /// <summary>构造编解码器。</summary>
    PublishRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 60u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 60u) { return false; }
        SizeType i = 0;
        while (i < data.size())
        {
            const UInt8 value = data[i];
            SizeType count = 1;
            while (i + count < data.size() && data[i + count] == value && count < 255u)
            {
                ++count;
            }
            runs.push_back(Run{ value, count });
            i += count;
        }
        return true;
    }

    /// <summary>从游程列表还原字节序列。</summary>
    /// <param name="runs">游程列表。</param>
    /// <param name="output">输出字节。</param>
    /// <returns>解码成功返回 true。</returns>
    [[nodiscard]] static bool Decode(const std::vector<Run>& runs,
                                     std::vector<UInt8>& output)
    {
        output.clear();
        for (const Run& run : runs)
        {
            if (run.Count == 0 || run.Count > 255u) { return false; }
            output.insert(output.end(), run.Count, run.Value);
        }
        return output.size() <= 60u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>发布双缓冲 域的 PublishTopKSelector：有界 Top-K 大顶堆。</summary>
class PublishTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 60）。</param>
    explicit PublishTopKSelector(SizeType k = 8) noexcept
        : k_(k < 60u ? k : 60u) {}

    /// <summary>取得 K 值。</summary>
    /// <returns>保留条数。</returns>
    [[nodiscard]] SizeType K() const noexcept { return k_; }

    /// <summary>取得已加入样本数。</summary>
    /// <returns>样本总数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Push(Int64 value)
    {
        ++total_;
        if (heap_.size() < k_)
        {
            heap_.push_back(value);
            SiftUp(heap_.size() - 1u);
            return;
        }
        if (heap_.empty() || value <= heap_[0]) { return; }
        heap_[0] = value;
        SiftDown(0);
    }

    /// <summary>取得当前 Top-K（未排序，堆序）。</summary>
    /// <returns>样本数组。</returns>
    [[nodiscard]] const std::vector<Int64>& Items() const noexcept { return heap_; }

    /// <summary>取得当前最小门槛值（堆顶）。</summary>
    /// <returns>门槛值；无样本返回 0。</returns>
    [[nodiscard]] Int64 Threshold() const noexcept
    {
        return heap_.empty() ? 0 : heap_[0];
    }

    /// <summary>清空样本。</summary>
    void Reset() noexcept
    {
        heap_.clear();
        total_ = 0;
    }

private:
    /// <summary>上浮调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftUp(SizeType index)
    {
        while (index > 0u)
        {
            const SizeType parent = (index - 1u) / 2u;
            if (heap_[parent] <= heap_[index]) { break; }
            std::swap(heap_[parent], heap_[index]);
            index = parent;
        }
    }

    /// <summary>下沉调整小顶堆。</summary>
    /// <param name="index">起始下标。</param>
    void SiftDown(SizeType index)
    {
        for (;;)
        {
            const SizeType left = index * 2u + 1u;
            const SizeType right = left + 1u;
            SizeType smallest = index;
            if (left < heap_.size() && heap_[left] < heap_[smallest]) { smallest = left; }
            if (right < heap_.size() && heap_[right] < heap_[smallest]) { smallest = right; }
            if (smallest == index) { break; }
            std::swap(heap_[smallest], heap_[index]);
            index = smallest;
        }
    }

    /// <summary>保留条数。</summary>
    SizeType k_;
    /// <summary>小顶堆（堆顶为当前第 K 大）。</summary>
    std::vector<Int64> heap_;
    /// <summary>样本总数。</summary>
    SizeType total_ = 0;
};
/// <summary>发布双缓冲 域的 PublishMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class PublishMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    PublishMovingVariance() noexcept = default;

    /// <summary>取得样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>取得当前均值。</summary>
    /// <returns>均值；无样本为 0。</returns>
    [[nodiscard]] Float64 Mean() const noexcept
    {
        return count_ == 0u ? 0.0 : sum_ / static_cast<Float64>(count_);
    }

    /// <summary>取得样本方差（无偏，n-1）。</summary>
    /// <returns>方差；样本数不足 2 时为 0。</returns>
    [[nodiscard]] Float64 Variance() const noexcept
    {
        if (count_ < 2u) { return 0.0; }
        const Float64 count = static_cast<Float64>(count_);
        const Float64 mean = sum_ / count;
        const Float64 total = sumSq_ - count * mean * mean;
        const Float64 value = total / (count - 1.0);
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>取得总体方差（n）。</summary>
    /// <returns>方差。</returns>
    [[nodiscard]] Float64 PopulationVariance() const noexcept
    {
        if (count_ == 0u) { return 0.0; }
        const Float64 mean = sum_ / static_cast<Float64>(count_);
        const Float64 value = sumSq_ / static_cast<Float64>(count_) - mean * mean;
        return value > 0.0 ? value : 0.0;
    }

    /// <summary>加入一个样本（单遍累加，无逐样本依赖链）。</summary>
    /// <param name="value">样本值。</param>
    void Push(Float64 value)
    {
        sum_ += value;
        sumSq_ += value * value;
        ++count_;
    }

    /// <summary>合并另一个统计器。</summary>
    /// <param name="other">另一统计器。</param>
    void Merge(const PublishMovingVariance& other)
    {
        sum_ += other.sum_;
        sumSq_ += other.sumSq_;
        count_ += other.count_;
    }

    /// <summary>清空统计。</summary>
    void Reset() noexcept
    {
        sum_ = 0.0;
        sumSq_ = 0.0;
        count_ = 0;
    }

private:
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
    /// <summary>样本和。</summary>
    Float64 sum_ = 0.0;
    /// <summary>样本平方和。</summary>
    Float64 sumSq_ = 0.0;
};
/// <summary>发布双缓冲 域的 PublishExponentialSmoother：指数加权滑动平均。</summary>
class PublishExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit PublishExponentialSmoother(Float64 alpha = 0.5) noexcept
        : alpha_(alpha > 0.0 && alpha <= 1.0 ? alpha : 0.5) {}

    /// <summary>取得平滑系数。</summary>
    /// <returns>系数值。</returns>
    [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

    /// <summary>取得当前平滑值。</summary>
    /// <returns>平滑值；未初始化为 0。</returns>
    [[nodiscard]] Float64 Value() const noexcept { return value_; }

    /// <summary>判断是否已有样本。</summary>
    /// <returns>已喂入样本返回 true。</returns>
    [[nodiscard]] bool HasValue() const noexcept { return primed_; }

    /// <summary>取得累计喂入样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType Count() const noexcept { return count_; }

    /// <summary>喂入一个新样本。</summary>
    /// <param name="sample">样本值。</param>
    void Push(Float64 sample)
    {
        if (!primed_)
        {
            value_ = sample;
            primed_ = true;
        }
        else
        {
            value_ = alpha_ * sample + (1.0 - alpha_) * value_;
        }
        ++count_;
    }

    /// <summary>重置并指定种子值。</summary>
    /// <param name="seed">初始平滑值。</param>
    void Reset(Float64 seed = 0.0) noexcept
    {
        value_ = seed;
        primed_ = seed != 0.0;
        count_ = 0;
    }

    /// <summary>取得平滑上限（与 60 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 60u; }

private:
    /// <summary>平滑系数。</summary>
    Float64 alpha_;
    /// <summary>当前平滑值。</summary>
    Float64 value_ = 0.0;
    /// <summary>是否已初始化。</summary>
    bool primed_ = false;
    /// <summary>样本数。</summary>
    SizeType count_ = 0;
};
/// <summary>发布双缓冲 域的 PublishHistogramBuckets：等距分桶直方图。</summary>
class PublishHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    PublishHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(60))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(60);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 60u; }

    /// <summary>取得桶宽。</summary>
    /// <returns>每桶宽度。</returns>
    [[nodiscard]] Float64 Width() const noexcept { return width_; }

    /// <summary>取得下界。</summary>
    /// <returns>下界。</returns>
    [[nodiscard]] Float64 Lower() const noexcept { return lower_; }

    /// <summary>取得落入桶内的样本数。</summary>
    /// <returns>样本数量。</returns>
    [[nodiscard]] SizeType InnerCount() const noexcept { return inner_; }

    /// <summary>取得低于下界的样本数。</summary>
    /// <returns>下溢计数。</returns>
    [[nodiscard]] SizeType Underflow() const noexcept { return under_; }

    /// <summary>取得高于上界的样本数。</summary>
    /// <returns>上溢计数。</returns>
    [[nodiscard]] SizeType Overflow() const noexcept { return over_; }

    /// <summary>加入一个样本。</summary>
    /// <param name="value">样本值。</param>
    void Add(Float64 value)
    {
        if (value < lower_) { ++under_; return; }
        if (value >= upper_) { ++over_; return; }
        SizeType index = static_cast<SizeType>((value - lower_) / width_);
        if (index >= 60u) { index = 60u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 60u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 60u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 60u; ++i) { buckets_[i] = 0; }
        inner_ = 0;
        under_ = 0;
        over_ = 0;
    }

private:
    /// <summary>下界。</summary>
    Float64 lower_;
    /// <summary>上界。</summary>
    Float64 upper_;
    /// <summary>桶宽。</summary>
    Float64 width_ = 1.0;
    /// <summary>桶计数。</summary>
    SizeType buckets_[60] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>发布双缓冲 域的 PublishUniqueCounter：基于指纹表的近似去重计数。</summary>
class PublishUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 60）。</param>
    explicit PublishUniqueCounter(SizeType capacity = 60u) noexcept
        : capacity_(capacity < 60u ? capacity : 60u) {}

    /// <summary>取得去重结果。</summary>
    /// <returns>唯一指纹数。</returns>
    [[nodiscard]] SizeType Unique() const noexcept { return unique_; }

    /// <summary>取得喂入总数。</summary>
    /// <returns>喂入计数。</returns>
    [[nodiscard]] SizeType Total() const noexcept { return total_; }

    /// <summary>取得指纹槽数。</summary>
    /// <returns>容量。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>判断是否已饱和（无法再登记新指纹）。</summary>
    /// <returns>饱和返回 true。</returns>
    [[nodiscard]] bool Saturated() const noexcept { return saturated_; }

    /// <summary>喂入一个键，按 64 位指纹登记。</summary>
    /// <param name="key">整数键。</param>
    void Add(Int64 key)
    {
        ++total_;
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (slots_[slot] == fingerprint) { return; }
            if (!used_[slot])
            {
                used_[slot] = true;
                slots_[slot] = fingerprint;
                ++unique_;
                if (unique_ == capacity_) { saturated_ = true; }
                return;
            }
        }
        saturated_ = true;
    }

    /// <summary>判断键的指纹是否已登记。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>已登记返回 true。</returns>
    [[nodiscard]] bool Contains(Int64 key) const noexcept
    {
        const UInt64 fingerprint = Fingerprint(key);
        for (SizeType probe = 0; probe < capacity_; ++probe)
        {
            const SizeType slot = static_cast<SizeType>((fingerprint + probe) % capacity_);
            if (!used_[slot]) { return false; }
            if (slots_[slot] == fingerprint) { return true; }
        }
        return false;
    }

    /// <summary>清空指纹表。</summary>
    void Reset() noexcept
    {
        for (SizeType i = 0; i < capacity_; ++i) { used_[i] = false; }
        unique_ = 0;
        total_ = 0;
        saturated_ = false;
    }

private:
    /// <summary>计算键的 FNV-1a 64 位指纹。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>指纹值。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 key) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(key >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>槽数。</summary>
    SizeType capacity_;
    /// <summary>指纹槽。</summary>
    std::vector<UInt64> slots_ = std::vector<UInt64>(60u < 4096u ? 60u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(60u < 4096u ? 60u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>发布双缓冲 域的 PublishLeaseManager：时间片租约授予与回收。</summary>
class PublishLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 60）。</param>
    explicit PublishLeaseManager(SizeType maxActive = 60u) noexcept
        : maxActive_(maxActive < 60u ? maxActive : 60u) {}

    /// <summary>取得最大并发租约数。</summary>
    /// <returns>上限值。</returns>
    [[nodiscard]] SizeType MaxActive() const noexcept { return maxActive_; }

    /// <summary>取得当前活跃租约数。</summary>
    /// <returns>活跃数量。</returns>
    [[nodiscard]] SizeType Active() const noexcept { return leases_.size(); }

    /// <summary>取得累计过期租约数。</summary>
    /// <returns>过期计数。</returns>
    [[nodiscard]] SizeType Expired() const noexcept { return expired_; }

    /// <summary>授予租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="ttl">存活时长（tick 数）。</param>
    /// <returns>授予成功返回 true。</returns>
    bool Grant(Int64 holder, Int64 ttl)
    {
        if (ttl <= 0 || leases_.size() >= maxActive_) { return false; }
        leases_.push_back(Lease{ holder, ttl });
        ++granted_;
        return true;
    }

    /// <summary>续租指定持有者的全部租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <param name="extra">续期时长。</param>
    /// <returns>至少续约一条返回 true。</returns>
    bool Renew(Int64 holder, Int64 extra)
    {
        bool renewed = false;
        for (Lease& lease : leases_)
        {
            if (lease.Holder == holder)
            {
                lease.Ticks += extra;
                renewed = true;
            }
        }
        return renewed;
    }

    /// <summary>推进一个时间片，回收到期租约。</summary>
    void Tick()
    {
        SizeType write = 0;
        for (SizeType i = 0; i < leases_.size(); ++i)
        {
            if (leases_[i].Ticks > 1) { leases_[i].Ticks -= 1; }
            else { ++expired_; continue; }
            leases_[write++] = leases_[i];
        }
        leases_.resize(write);
    }

    /// <summary>判断持有者是否持有活跃租约。</summary>
    /// <param name="holder">持有者编号。</param>
    /// <returns>持有返回 true。</returns>
    [[nodiscard]] bool Holds(Int64 holder) const noexcept
    {
        for (const Lease& lease : leases_)
        {
            if (lease.Holder == holder) { return true; }
        }
        return false;
    }

    /// <summary>取得累计授予次数。</summary>
    /// <returns>授予计数。</returns>
    [[nodiscard]] SizeType Granted() const noexcept { return granted_; }

    /// <summary>清空租约。</summary>
    void Clear() noexcept
    {
        leases_.clear();
        expired_ = 0;
        granted_ = 0;
    }

private:
    /// <summary>租约条目。</summary>
    struct Lease final
    {
        /// <summary>持有者编号。</summary>
        Int64 Holder;
        /// <summary>剩余存活时长。</summary>
        Int64 Ticks;
    };
    /// <summary>最大并发数。</summary>
    SizeType maxActive_;
    /// <summary>活跃租约。</summary>
    std::vector<Lease> leases_;
    /// <summary>过期计数。</summary>
    SizeType expired_ = 0;
    /// <summary>授予计数。</summary>
    SizeType granted_ = 0;
};
/// <summary>发布双缓冲 域的 PublishQuotaTracker：周期配额窗口。</summary>
class PublishQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    PublishQuotaTracker(Int64 quota = 60, Int64 windowTicks = 100) noexcept
        : quota_(quota), window_(windowTicks > 0 ? windowTicks : 1) {}

    /// <summary>取得配额上限。</summary>
    /// <returns>配额值。</returns>
    [[nodiscard]] Int64 Quota() const noexcept { return quota_; }

    /// <summary>取得窗口长度。</summary>
    /// <returns>窗口 tick 数。</returns>
    [[nodiscard]] Int64 Window() const noexcept { return window_; }

    /// <summary>取得本窗口已用量。</summary>
    /// <returns>已用量。</returns>
    [[nodiscard]] Int64 Used() const noexcept { return used_; }

    /// <summary>取得本窗口剩余量。</summary>
    /// <returns>剩余量。</returns>
    [[nodiscard]] Int64 Remaining() const noexcept
    {
        return used_ >= quota_ ? 0 : quota_ - used_;
    }

    /// <summary>取得历史窗口数。</summary>
    /// <returns>窗口轮转次数。</returns>
    [[nodiscard]] SizeType Windows() const noexcept { return windows_; }

    /// <summary>在当前窗口内消耗配额。</summary>
    /// <param name="amount">请求量。</param>
    /// <returns>配额足够返回 true。</returns>
    bool Consume(Int64 amount)
    {
        if (amount < 0 || used_ + amount > quota_) { return false; }
        used_ += amount;
        return true;
    }

    /// <summary>推进时间并在窗口滚动时重置配额。</summary>
    /// <param name="ticks">经过的 tick 数。</param>
    void Tick(Int64 ticks = 1)
    {
        if (ticks <= 0) { return; }
        elapsed_ += ticks;
        while (elapsed_ >= window_)
        {
            elapsed_ -= window_;
            used_ = 0;
            ++windows_;
        }
    }

    /// <summary>重置统计。</summary>
    void Reset() noexcept
    {
        used_ = 0;
        elapsed_ = 0;
        windows_ = 0;
    }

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
};
/// <summary>发布双缓冲 域的 PublishPriorityDeduper：按优先级保留的去重表。</summary>
class PublishPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit PublishPriorityDeduper(SizeType capacity = 60u) noexcept
        : capacity_(capacity < 60u ? capacity : 60u) {}

    /// <summary>取得条目数。</summary>
    /// <returns>条目数量。</returns>
    [[nodiscard]] SizeType Size() const noexcept { return entries_.size(); }

    /// <summary>取得容量。</summary>
    /// <returns>容量上限。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得被更高优先级覆盖的次数。</summary>
    /// <returns>覆盖计数。</returns>
    [[nodiscard]] SizeType Superseded() const noexcept { return superseded_; }

    /// <summary>登记键与优先级；同键只保留最高优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">优先级（越大越高）。</param>
    /// <returns>新键返回 true；被覆盖返回 false。</returns>
    bool Offer(Int64 key, Int64 priority)
    {
        for (Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                if (priority > entry.Priority)
                {
                    entry.Priority = priority;
                    ++superseded_;
                }
                return false;
            }
        }
        if (entries_.size() >= capacity_)
        {
            SizeType victim = 0;
            for (SizeType i = 1; i < entries_.size(); ++i)
            {
                if (entries_[i].Priority < entries_[victim].Priority) { victim = i; }
            }
            if (entries_[victim].Priority >= priority) { return false; }
            entries_[victim] = Entry{ key, priority };
            return true;
        }
        entries_.push_back(Entry{ key, priority });
        return true;
    }

    /// <summary>读取键的保留优先级。</summary>
    /// <param name="key">整数键。</param>
    /// <param name="priority">输出优先级。</param>
    /// <returns>存在返回 true。</returns>
    [[nodiscard]] bool Best(Int64 key, Int64& priority) const noexcept
    {
        for (const Entry& entry : entries_)
        {
            if (entry.Key == key)
            {
                priority = entry.Priority;
                return true;
            }
        }
        return false;
    }

    /// <summary>取得最高优先级键。</summary>
    /// <returns>键值；空表返回 0。</returns>
    [[nodiscard]] Int64 TopKey() const noexcept
    {
        if (entries_.empty()) { return 0; }
        SizeType best = 0;
        for (SizeType i = 1; i < entries_.size(); ++i)
        {
            if (entries_[i].Priority > entries_[best].Priority) { best = i; }
        }
        return entries_[best].Key;
    }

    /// <summary>删除键。</summary>
    /// <param name="key">整数键。</param>
    /// <returns>删除成功返回 true。</returns>
    bool Remove(Int64 key)
    {
        for (SizeType i = 0; i < entries_.size(); ++i)
        {
            if (entries_[i].Key == key)
            {
                entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        entries_.clear();
        superseded_ = 0;
    }

private:
    /// <summary>条目。</summary>
    struct Entry final
    {
        /// <summary>键。</summary>
        Int64 Key;
        /// <summary>优先级。</summary>
        Int64 Priority;
    };
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>条目表。</summary>
    std::vector<Entry> entries_;
    /// <summary>覆盖计数。</summary>
    SizeType superseded_ = 0;
};
/// <summary>发布双缓冲 域的 PublishShadowBuffer：读写分离双缓冲。</summary>
class PublishShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit PublishShadowBuffer(SizeType capacity = 60u) noexcept
        : capacity_(capacity < 60u ? capacity : 60u) {}

    /// <summary>取得单侧容量。</summary>
    /// <returns>容量值。</returns>
    [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

    /// <summary>取得已发布侧元素数。</summary>
    /// <returns>发布数量。</returns>
    [[nodiscard]] SizeType FrontSize() const noexcept { return front_.size(); }

    /// <summary>取得待发布元素数。</summary>
    /// <returns>写入数量。</returns>
    [[nodiscard]] SizeType PendingSize() const noexcept { return back_.size(); }

    /// <summary>取得累计发布次数。</summary>
    /// <returns>提交计数。</returns>
    [[nodiscard]] SizeType Commits() const noexcept { return commits_; }

    /// <summary>向待发布侧追加元素。</summary>
    /// <param name="value">元素值。</param>
    /// <returns>容量未满返回 true。</returns>
    bool Write(Int64 value)
    {
        if (back_.size() >= capacity_) { return false; }
        back_.push_back(value);
        return true;
    }

    /// <summary>把待发布侧发布为读侧（交换双缓冲）。</summary>
    void Commit()
    {
        front_.swap(back_);
        back_.clear();
        ++commits_;
    }

    /// <summary>读取已发布侧元素。</summary>
    /// <param name="index">下标。</param>
    /// <returns>元素值；越界返回 0。</returns>
    [[nodiscard]] Int64 Read(SizeType index) const noexcept
    {
        return index < front_.size() ? front_[index] : 0;
    }

    /// <summary>清空两侧。</summary>
    void Clear() noexcept
    {
        front_.clear();
        back_.clear();
        commits_ = 0;
    }

private:
    /// <summary>容量。</summary>
    SizeType capacity_;
    /// <summary>已发布侧。</summary>
    std::vector<Int64> front_;
    /// <summary>待发布侧。</summary>
    std::vector<Int64> back_;
    /// <summary>提交计数。</summary>
    SizeType commits_ = 0;
};
/// <summary>发布双缓冲 域的 PublishChunkSplitter：定长分块与余量处理。</summary>
class PublishChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit PublishChunkSplitter(SizeType chunkSize = 16) noexcept
        : chunkSize_(chunkSize > 0 ? chunkSize : 1) {}

    /// <summary>取得块大小。</summary>
    /// <returns>块大小。</returns>
    [[nodiscard]] SizeType ChunkSize() const noexcept { return chunkSize_; }

    /// <summary>计算序列的完整块数。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>完整块数。</returns>
    [[nodiscard]] SizeType FullChunks(SizeType length) const noexcept
    {
        return length / chunkSize_;
    }

    /// <summary>计算末尾余量大小。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>余量字节数。</returns>
    [[nodiscard]] SizeType Remainder(SizeType length) const noexcept
    {
        return length % chunkSize_;
    }

    /// <summary>把文本切分为定长块（余量并入最后一块）。</summary>
    /// <param name="text">输入文本。</param>
    /// <returns>块列表。</returns>
    [[nodiscard]] std::vector<String> Split(const String& text) const
    {
        std::vector<String> chunks;
        if (text.Length() > 60u) { return chunks; }
        for (SizeType i = 0; i < text.Length(); i += chunkSize_)
        {
            const SizeType take = (i + chunkSize_ <= text.Length())
                ? chunkSize_ : text.Length() - i;
            chunks.push_back(text.SubString(i, take));
        }
        return chunks;
    }

    /// <summary>按块编号提取指定块。</summary>
    /// <param name="text">输入文本。</param>
    /// <param name="index">块编号。</param>
    /// <returns>块内容；越界返回空串。</returns>
    [[nodiscard]] String ChunkAt(const String& text, SizeType index) const
    {
        const SizeType start = index * chunkSize_;
        if (start >= text.Length()) { return String(); }
        const SizeType take = (start + chunkSize_ <= text.Length())
            ? chunkSize_ : text.Length() - start;
        return text.SubString(start, take);
    }

    /// <summary>取得块数量。</summary>
    /// <param name="length">序列长度。</param>
    /// <returns>块数（含余量块）。</returns>
    [[nodiscard]] SizeType ChunkCount(SizeType length) const noexcept
    {
        return length == 0u ? 0u : (length + chunkSize_ - 1u) / chunkSize_;
    }

private:
    /// <summary>块大小。</summary>
    SizeType chunkSize_;
};
/// <summary>发布双缓冲 域的 PublishHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class PublishHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    PublishHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 60u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 60u) { return false; }
        leaves_[index] = Fingerprint(value);
        if (leafCount_ <= index) { leafCount_ = index + 1u; }
        built_ = false;
        return true;
    }

    /// <summary>取得叶子数。</summary>
    /// <returns>叶子数量。</returns>
    [[nodiscard]] SizeType LeafCount() const noexcept { return leafCount_; }

    /// <summary>取得树高（0 表示无叶子）。</summary>
    /// <returns>树高。</returns>
    [[nodiscard]] SizeType Height() const noexcept
    {
        SizeType height = 0;
        SizeType level = leafCount_;
        while (level > 1u) { level = (level + 1u) / 2u; ++height; }
        return height;
    }

    /// <summary>构建内部节点指纹。</summary>
    void Build()
    {
        SizeType level = leafCount_;
        SizeType offset = 0;
        SizeType source = 0;
        for (SizeType i = 0; i < level; ++i) { nodes_[offset + i] = leaves_[i]; }
        while (level > 1u)
        {
            const SizeType next = (level + 1u) / 2u;
            for (SizeType i = 0; i < next; ++i)
            {
                const UInt64 left = nodes_[offset + i * 2u];
                const UInt64 right = (i * 2u + 1u < level)
                    ? nodes_[offset + i * 2u + 1u] : left;
                nodes_[offset + level + i] = Mix(left, right);
            }
            offset += level;
            level = next;
        }
        root_ = level == 0u ? 0u : nodes_[offset];
        built_ = true;
    }

    /// <summary>取得根指纹（未构建时先构建）。</summary>
    /// <returns>根指纹值。</returns>
    [[nodiscard]] UInt64 Root()
    {
        if (!built_) { Build(); }
        return root_;
    }

    /// <summary>取得指定叶子的指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <returns>指纹值；越界返回 0。</returns>
    [[nodiscard]] UInt64 LeafHash(SizeType index) const noexcept
    {
        return index < 60u ? leaves_[index] : 0u;
    }

    /// <summary>清空。</summary>
    void Clear() noexcept
    {
        leafCount_ = 0;
        root_ = 0;
        built_ = false;
    }

private:
    /// <summary>计算 64 位 FNV-1a 指纹。</summary>
    /// <param name="value">整数值。</param>
    /// <returns>指纹。</returns>
    [[nodiscard]] static UInt64 Fingerprint(Int64 value) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt64>(static_cast<UInt8>(value >> (i * 8)));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>混合两个子节点指纹。</summary>
    /// <param name="left">左指纹。</param>
    /// <param name="right">右指纹。</param>
    /// <returns>父指纹。</returns>
    [[nodiscard]] static UInt64 Mix(UInt64 left, UInt64 right) noexcept
    {
        UInt64 hash = 14695981039346656037ULL;
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(left >> (i * 8));
            hash *= 1099511628211ULL;
        }
        for (int i = 0; i < 8; ++i)
        {
            hash ^= static_cast<UInt8>(right >> (i * 8));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// <summary>叶子指纹。</summary>
    UInt64 leaves_[60] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[60 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

