#pragma once
// Extension/Batches/B0251_B0260.h
// 第二轮批次 251..260，每批 20 个扩展类型，合计 200 个类型。
// 由 Bridge/Tools/gen_extension100.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 251：FaxStream · 传真流游程
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0251
{
/// <summary>传真流游程 域的 FaxStreamBatchAggregator：按条数预算聚批。</summary>
class FaxStreamBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit FaxStreamBatchAggregator(SizeType batchSize = 81u) noexcept
        : batchSize_(batchSize < 81u ? batchSize : 81u) {}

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
/// <summary>传真流游程 域的 FaxStreamDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class FaxStreamDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit FaxStreamDedupWindow(SizeType capacity = 81u) noexcept
        : capacity_(capacity < 81u ? capacity : 81u) {}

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
        std::vector<Int64>(static_cast<SizeType>(81u < 4096u ? 81u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(81u < 4096u ? 81u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>传真流游程 域的 FaxStreamPercentileTracker：定宽直方图近似分位数。</summary>
class FaxStreamPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 81)。</summary>
    FaxStreamPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 81; }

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
        if (normalized >= static_cast<UInt64>(81))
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
        for (SizeType i = 0; i < static_cast<SizeType>(81); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(81) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(81) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(81); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[81] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>传真流游程 域的 FaxStreamLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class FaxStreamLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（81 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    FaxStreamLeakyBucket(SizeType capacity = 81u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 81u ? capacity : 81u)),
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
/// <summary>传真流游程 域的 FaxStreamWeightedRoundRobin：加权轮询选择器。</summary>
class FaxStreamWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    FaxStreamWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 81u) { return false; }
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
/// <summary>传真流游程 域的 FaxStreamRingJournal：带序号的环形追加日志。</summary>
class FaxStreamRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit FaxStreamRingJournal(SizeType capacity = 81u) noexcept
        : capacity_(capacity < 81u ? capacity : 81u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(81u < 4096u ? 81u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>传真流游程 域的 FaxStreamDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class FaxStreamDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    FaxStreamDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 81）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 81u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 81u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>传真流游程 域的 FaxStreamBitPacker：定宽位打包与解包。</summary>
class FaxStreamBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    FaxStreamBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 81u; }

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
        if (bits == 0 || bits > 32 || values.size() > 81u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 81u) { return false; }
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
/// <summary>传真流游程 域的 FaxStreamRunLengthCodec：字节游程编码与解码。</summary>
class FaxStreamRunLengthCodec final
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
    FaxStreamRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 81u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 81u) { return false; }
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
        return output.size() <= 81u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>传真流游程 域的 FaxStreamTopKSelector：有界 Top-K 大顶堆。</summary>
class FaxStreamTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 81）。</param>
    explicit FaxStreamTopKSelector(SizeType k = 8) noexcept
        : k_(k < 81u ? k : 81u) {}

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
/// <summary>传真流游程 域的 FaxStreamMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class FaxStreamMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    FaxStreamMovingVariance() noexcept = default;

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
    void Merge(const FaxStreamMovingVariance& other)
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
/// <summary>传真流游程 域的 FaxStreamExponentialSmoother：指数加权滑动平均。</summary>
class FaxStreamExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit FaxStreamExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 81 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 81u; }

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
/// <summary>传真流游程 域的 FaxStreamHistogramBuckets：等距分桶直方图。</summary>
class FaxStreamHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    FaxStreamHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(81))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(81);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 81u; }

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
        if (index >= 81u) { index = 81u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 81u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 81u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 81u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[81] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>传真流游程 域的 FaxStreamUniqueCounter：基于指纹表的近似去重计数。</summary>
class FaxStreamUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 81）。</param>
    explicit FaxStreamUniqueCounter(SizeType capacity = 81u) noexcept
        : capacity_(capacity < 81u ? capacity : 81u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(81u < 4096u ? 81u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(81u < 4096u ? 81u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>传真流游程 域的 FaxStreamLeaseManager：时间片租约授予与回收。</summary>
class FaxStreamLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 81）。</param>
    explicit FaxStreamLeaseManager(SizeType maxActive = 81u) noexcept
        : maxActive_(maxActive < 81u ? maxActive : 81u) {}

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
/// <summary>传真流游程 域的 FaxStreamQuotaTracker：周期配额窗口。</summary>
class FaxStreamQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    FaxStreamQuotaTracker(Int64 quota = 81, Int64 windowTicks = 100) noexcept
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
/// <summary>传真流游程 域的 FaxStreamPriorityDeduper：按优先级保留的去重表。</summary>
class FaxStreamPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit FaxStreamPriorityDeduper(SizeType capacity = 81u) noexcept
        : capacity_(capacity < 81u ? capacity : 81u) {}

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
/// <summary>传真流游程 域的 FaxStreamShadowBuffer：读写分离双缓冲。</summary>
class FaxStreamShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit FaxStreamShadowBuffer(SizeType capacity = 81u) noexcept
        : capacity_(capacity < 81u ? capacity : 81u) {}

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
/// <summary>传真流游程 域的 FaxStreamChunkSplitter：定长分块与余量处理。</summary>
class FaxStreamChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit FaxStreamChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 81u) { return chunks; }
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
/// <summary>传真流游程 域的 FaxStreamHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class FaxStreamHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    FaxStreamHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 81u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 81u) { return false; }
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
        return index < 81u ? leaves_[index] : 0u;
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
    UInt64 leaves_[81] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[81 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 252：Scoreboard · 记分板 Top-K
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0252
{
/// <summary>记分板 Top-K 域的 ScoreboardBatchAggregator：按条数预算聚批。</summary>
class ScoreboardBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit ScoreboardBatchAggregator(SizeType batchSize = 94u) noexcept
        : batchSize_(batchSize < 94u ? batchSize : 94u) {}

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
/// <summary>记分板 Top-K 域的 ScoreboardDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class ScoreboardDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit ScoreboardDedupWindow(SizeType capacity = 94u) noexcept
        : capacity_(capacity < 94u ? capacity : 94u) {}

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
        std::vector<Int64>(static_cast<SizeType>(94u < 4096u ? 94u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(94u < 4096u ? 94u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>记分板 Top-K 域的 ScoreboardPercentileTracker：定宽直方图近似分位数。</summary>
class ScoreboardPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 94)。</summary>
    ScoreboardPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 94; }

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
        if (normalized >= static_cast<UInt64>(94))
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
        for (SizeType i = 0; i < static_cast<SizeType>(94); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(94) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(94) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(94); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[94] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>记分板 Top-K 域的 ScoreboardLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class ScoreboardLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（94 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    ScoreboardLeakyBucket(SizeType capacity = 94u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 94u ? capacity : 94u)),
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
/// <summary>记分板 Top-K 域的 ScoreboardWeightedRoundRobin：加权轮询选择器。</summary>
class ScoreboardWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    ScoreboardWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 94u) { return false; }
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
/// <summary>记分板 Top-K 域的 ScoreboardRingJournal：带序号的环形追加日志。</summary>
class ScoreboardRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit ScoreboardRingJournal(SizeType capacity = 94u) noexcept
        : capacity_(capacity < 94u ? capacity : 94u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(94u < 4096u ? 94u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>记分板 Top-K 域的 ScoreboardDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class ScoreboardDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    ScoreboardDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 94）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 94u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 94u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>记分板 Top-K 域的 ScoreboardBitPacker：定宽位打包与解包。</summary>
class ScoreboardBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    ScoreboardBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 94u; }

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
        if (bits == 0 || bits > 32 || values.size() > 94u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 94u) { return false; }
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
/// <summary>记分板 Top-K 域的 ScoreboardRunLengthCodec：字节游程编码与解码。</summary>
class ScoreboardRunLengthCodec final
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
    ScoreboardRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 94u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 94u) { return false; }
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
        return output.size() <= 94u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>记分板 Top-K 域的 ScoreboardTopKSelector：有界 Top-K 大顶堆。</summary>
class ScoreboardTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 94）。</param>
    explicit ScoreboardTopKSelector(SizeType k = 8) noexcept
        : k_(k < 94u ? k : 94u) {}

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
/// <summary>记分板 Top-K 域的 ScoreboardMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class ScoreboardMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    ScoreboardMovingVariance() noexcept = default;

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
    void Merge(const ScoreboardMovingVariance& other)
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
/// <summary>记分板 Top-K 域的 ScoreboardExponentialSmoother：指数加权滑动平均。</summary>
class ScoreboardExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit ScoreboardExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 94 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 94u; }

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
/// <summary>记分板 Top-K 域的 ScoreboardHistogramBuckets：等距分桶直方图。</summary>
class ScoreboardHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    ScoreboardHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(94))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(94);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 94u; }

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
        if (index >= 94u) { index = 94u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 94u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 94u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 94u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[94] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>记分板 Top-K 域的 ScoreboardUniqueCounter：基于指纹表的近似去重计数。</summary>
class ScoreboardUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 94）。</param>
    explicit ScoreboardUniqueCounter(SizeType capacity = 94u) noexcept
        : capacity_(capacity < 94u ? capacity : 94u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(94u < 4096u ? 94u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(94u < 4096u ? 94u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>记分板 Top-K 域的 ScoreboardLeaseManager：时间片租约授予与回收。</summary>
class ScoreboardLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 94）。</param>
    explicit ScoreboardLeaseManager(SizeType maxActive = 94u) noexcept
        : maxActive_(maxActive < 94u ? maxActive : 94u) {}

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
/// <summary>记分板 Top-K 域的 ScoreboardQuotaTracker：周期配额窗口。</summary>
class ScoreboardQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    ScoreboardQuotaTracker(Int64 quota = 94, Int64 windowTicks = 100) noexcept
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
/// <summary>记分板 Top-K 域的 ScoreboardPriorityDeduper：按优先级保留的去重表。</summary>
class ScoreboardPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit ScoreboardPriorityDeduper(SizeType capacity = 94u) noexcept
        : capacity_(capacity < 94u ? capacity : 94u) {}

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
/// <summary>记分板 Top-K 域的 ScoreboardShadowBuffer：读写分离双缓冲。</summary>
class ScoreboardShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit ScoreboardShadowBuffer(SizeType capacity = 94u) noexcept
        : capacity_(capacity < 94u ? capacity : 94u) {}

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
/// <summary>记分板 Top-K 域的 ScoreboardChunkSplitter：定长分块与余量处理。</summary>
class ScoreboardChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit ScoreboardChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 94u) { return chunks; }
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
/// <summary>记分板 Top-K 域的 ScoreboardHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class ScoreboardHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    ScoreboardHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 94u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 94u) { return false; }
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
        return index < 94u ? leaves_[index] : 0u;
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
    UInt64 leaves_[94] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[94 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 253：SensorFusion · 传感融合方差
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0253
{
/// <summary>传感融合方差 域的 SensorFusionBatchAggregator：按条数预算聚批。</summary>
class SensorFusionBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit SensorFusionBatchAggregator(SizeType batchSize = 122u) noexcept
        : batchSize_(batchSize < 122u ? batchSize : 122u) {}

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
/// <summary>传感融合方差 域的 SensorFusionDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class SensorFusionDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit SensorFusionDedupWindow(SizeType capacity = 122u) noexcept
        : capacity_(capacity < 122u ? capacity : 122u) {}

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
        std::vector<Int64>(static_cast<SizeType>(122u < 4096u ? 122u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(122u < 4096u ? 122u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>传感融合方差 域的 SensorFusionPercentileTracker：定宽直方图近似分位数。</summary>
class SensorFusionPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 122)。</summary>
    SensorFusionPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 122; }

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
        if (normalized >= static_cast<UInt64>(122))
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
        for (SizeType i = 0; i < static_cast<SizeType>(122); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(122) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(122) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(122); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[122] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>传感融合方差 域的 SensorFusionLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class SensorFusionLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（122 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    SensorFusionLeakyBucket(SizeType capacity = 122u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 122u ? capacity : 122u)),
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
/// <summary>传感融合方差 域的 SensorFusionWeightedRoundRobin：加权轮询选择器。</summary>
class SensorFusionWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    SensorFusionWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 122u) { return false; }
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
/// <summary>传感融合方差 域的 SensorFusionRingJournal：带序号的环形追加日志。</summary>
class SensorFusionRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit SensorFusionRingJournal(SizeType capacity = 122u) noexcept
        : capacity_(capacity < 122u ? capacity : 122u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(122u < 4096u ? 122u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>传感融合方差 域的 SensorFusionDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class SensorFusionDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    SensorFusionDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 122）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 122u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 122u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>传感融合方差 域的 SensorFusionBitPacker：定宽位打包与解包。</summary>
class SensorFusionBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    SensorFusionBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 122u; }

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
        if (bits == 0 || bits > 32 || values.size() > 122u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 122u) { return false; }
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
/// <summary>传感融合方差 域的 SensorFusionRunLengthCodec：字节游程编码与解码。</summary>
class SensorFusionRunLengthCodec final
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
    SensorFusionRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 122u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 122u) { return false; }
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
        return output.size() <= 122u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>传感融合方差 域的 SensorFusionTopKSelector：有界 Top-K 大顶堆。</summary>
class SensorFusionTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 122）。</param>
    explicit SensorFusionTopKSelector(SizeType k = 8) noexcept
        : k_(k < 122u ? k : 122u) {}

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
/// <summary>传感融合方差 域的 SensorFusionMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class SensorFusionMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    SensorFusionMovingVariance() noexcept = default;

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
    void Merge(const SensorFusionMovingVariance& other)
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
/// <summary>传感融合方差 域的 SensorFusionExponentialSmoother：指数加权滑动平均。</summary>
class SensorFusionExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit SensorFusionExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 122 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 122u; }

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
/// <summary>传感融合方差 域的 SensorFusionHistogramBuckets：等距分桶直方图。</summary>
class SensorFusionHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    SensorFusionHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(122))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(122);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 122u; }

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
        if (index >= 122u) { index = 122u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 122u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 122u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 122u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[122] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>传感融合方差 域的 SensorFusionUniqueCounter：基于指纹表的近似去重计数。</summary>
class SensorFusionUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 122）。</param>
    explicit SensorFusionUniqueCounter(SizeType capacity = 122u) noexcept
        : capacity_(capacity < 122u ? capacity : 122u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(122u < 4096u ? 122u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(122u < 4096u ? 122u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>传感融合方差 域的 SensorFusionLeaseManager：时间片租约授予与回收。</summary>
class SensorFusionLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 122）。</param>
    explicit SensorFusionLeaseManager(SizeType maxActive = 122u) noexcept
        : maxActive_(maxActive < 122u ? maxActive : 122u) {}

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
/// <summary>传感融合方差 域的 SensorFusionQuotaTracker：周期配额窗口。</summary>
class SensorFusionQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    SensorFusionQuotaTracker(Int64 quota = 122, Int64 windowTicks = 100) noexcept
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
/// <summary>传感融合方差 域的 SensorFusionPriorityDeduper：按优先级保留的去重表。</summary>
class SensorFusionPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit SensorFusionPriorityDeduper(SizeType capacity = 122u) noexcept
        : capacity_(capacity < 122u ? capacity : 122u) {}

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
/// <summary>传感融合方差 域的 SensorFusionShadowBuffer：读写分离双缓冲。</summary>
class SensorFusionShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit SensorFusionShadowBuffer(SizeType capacity = 122u) noexcept
        : capacity_(capacity < 122u ? capacity : 122u) {}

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
/// <summary>传感融合方差 域的 SensorFusionChunkSplitter：定长分块与余量处理。</summary>
class SensorFusionChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit SensorFusionChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 122u) { return chunks; }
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
/// <summary>传感融合方差 域的 SensorFusionHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class SensorFusionHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    SensorFusionHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 122u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 122u) { return false; }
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
        return index < 122u ? leaves_[index] : 0u;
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
    UInt64 leaves_[122] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[122 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 254：Denoise · 去噪平滑
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0254
{
/// <summary>去噪平滑 域的 DenoiseBatchAggregator：按条数预算聚批。</summary>
class DenoiseBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit DenoiseBatchAggregator(SizeType batchSize = 105u) noexcept
        : batchSize_(batchSize < 105u ? batchSize : 105u) {}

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
/// <summary>去噪平滑 域的 DenoiseDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class DenoiseDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit DenoiseDedupWindow(SizeType capacity = 105u) noexcept
        : capacity_(capacity < 105u ? capacity : 105u) {}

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
        std::vector<Int64>(static_cast<SizeType>(105u < 4096u ? 105u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(105u < 4096u ? 105u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>去噪平滑 域的 DenoisePercentileTracker：定宽直方图近似分位数。</summary>
class DenoisePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 105)。</summary>
    DenoisePercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 105; }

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
        if (normalized >= static_cast<UInt64>(105))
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
        for (SizeType i = 0; i < static_cast<SizeType>(105); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(105) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(105) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(105); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[105] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>去噪平滑 域的 DenoiseLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class DenoiseLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（105 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    DenoiseLeakyBucket(SizeType capacity = 105u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 105u ? capacity : 105u)),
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
/// <summary>去噪平滑 域的 DenoiseWeightedRoundRobin：加权轮询选择器。</summary>
class DenoiseWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    DenoiseWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 105u) { return false; }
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
/// <summary>去噪平滑 域的 DenoiseRingJournal：带序号的环形追加日志。</summary>
class DenoiseRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit DenoiseRingJournal(SizeType capacity = 105u) noexcept
        : capacity_(capacity < 105u ? capacity : 105u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(105u < 4096u ? 105u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>去噪平滑 域的 DenoiseDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class DenoiseDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    DenoiseDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 105）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 105u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 105u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>去噪平滑 域的 DenoiseBitPacker：定宽位打包与解包。</summary>
class DenoiseBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    DenoiseBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 105u; }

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
        if (bits == 0 || bits > 32 || values.size() > 105u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 105u) { return false; }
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
/// <summary>去噪平滑 域的 DenoiseRunLengthCodec：字节游程编码与解码。</summary>
class DenoiseRunLengthCodec final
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
    DenoiseRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 105u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 105u) { return false; }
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
        return output.size() <= 105u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>去噪平滑 域的 DenoiseTopKSelector：有界 Top-K 大顶堆。</summary>
class DenoiseTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 105）。</param>
    explicit DenoiseTopKSelector(SizeType k = 8) noexcept
        : k_(k < 105u ? k : 105u) {}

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
/// <summary>去噪平滑 域的 DenoiseMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class DenoiseMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    DenoiseMovingVariance() noexcept = default;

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
    void Merge(const DenoiseMovingVariance& other)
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
/// <summary>去噪平滑 域的 DenoiseExponentialSmoother：指数加权滑动平均。</summary>
class DenoiseExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit DenoiseExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 105 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 105u; }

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
/// <summary>去噪平滑 域的 DenoiseHistogramBuckets：等距分桶直方图。</summary>
class DenoiseHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    DenoiseHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(105))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(105);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 105u; }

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
        if (index >= 105u) { index = 105u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 105u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 105u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 105u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[105] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>去噪平滑 域的 DenoiseUniqueCounter：基于指纹表的近似去重计数。</summary>
class DenoiseUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 105）。</param>
    explicit DenoiseUniqueCounter(SizeType capacity = 105u) noexcept
        : capacity_(capacity < 105u ? capacity : 105u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(105u < 4096u ? 105u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(105u < 4096u ? 105u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>去噪平滑 域的 DenoiseLeaseManager：时间片租约授予与回收。</summary>
class DenoiseLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 105）。</param>
    explicit DenoiseLeaseManager(SizeType maxActive = 105u) noexcept
        : maxActive_(maxActive < 105u ? maxActive : 105u) {}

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
/// <summary>去噪平滑 域的 DenoiseQuotaTracker：周期配额窗口。</summary>
class DenoiseQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    DenoiseQuotaTracker(Int64 quota = 105, Int64 windowTicks = 100) noexcept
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
/// <summary>去噪平滑 域的 DenoisePriorityDeduper：按优先级保留的去重表。</summary>
class DenoisePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit DenoisePriorityDeduper(SizeType capacity = 105u) noexcept
        : capacity_(capacity < 105u ? capacity : 105u) {}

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
/// <summary>去噪平滑 域的 DenoiseShadowBuffer：读写分离双缓冲。</summary>
class DenoiseShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit DenoiseShadowBuffer(SizeType capacity = 105u) noexcept
        : capacity_(capacity < 105u ? capacity : 105u) {}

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
/// <summary>去噪平滑 域的 DenoiseChunkSplitter：定长分块与余量处理。</summary>
class DenoiseChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit DenoiseChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 105u) { return chunks; }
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
/// <summary>去噪平滑 域的 DenoiseHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class DenoiseHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    DenoiseHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 105u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 105u) { return false; }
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
        return index < 105u ? leaves_[index] : 0u;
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
    UInt64 leaves_[105] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[105 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 255：LatencyBands · 延迟分带直方图
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0255
{
/// <summary>延迟分带直方图 域的 LatencyBandsBatchAggregator：按条数预算聚批。</summary>
class LatencyBandsBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit LatencyBandsBatchAggregator(SizeType batchSize = 36u) noexcept
        : batchSize_(batchSize < 36u ? batchSize : 36u) {}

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
/// <summary>延迟分带直方图 域的 LatencyBandsDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class LatencyBandsDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit LatencyBandsDedupWindow(SizeType capacity = 36u) noexcept
        : capacity_(capacity < 36u ? capacity : 36u) {}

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
        std::vector<Int64>(static_cast<SizeType>(36u < 4096u ? 36u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(36u < 4096u ? 36u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>延迟分带直方图 域的 LatencyBandsPercentileTracker：定宽直方图近似分位数。</summary>
class LatencyBandsPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 36)。</summary>
    LatencyBandsPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 36; }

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
        if (normalized >= static_cast<UInt64>(36))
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
        for (SizeType i = 0; i < static_cast<SizeType>(36); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(36) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(36) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(36); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[36] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>延迟分带直方图 域的 LatencyBandsLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class LatencyBandsLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（36 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    LatencyBandsLeakyBucket(SizeType capacity = 36u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 36u ? capacity : 36u)),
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
/// <summary>延迟分带直方图 域的 LatencyBandsWeightedRoundRobin：加权轮询选择器。</summary>
class LatencyBandsWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    LatencyBandsWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 36u) { return false; }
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
/// <summary>延迟分带直方图 域的 LatencyBandsRingJournal：带序号的环形追加日志。</summary>
class LatencyBandsRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit LatencyBandsRingJournal(SizeType capacity = 36u) noexcept
        : capacity_(capacity < 36u ? capacity : 36u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(36u < 4096u ? 36u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>延迟分带直方图 域的 LatencyBandsDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class LatencyBandsDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    LatencyBandsDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 36）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 36u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 36u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>延迟分带直方图 域的 LatencyBandsBitPacker：定宽位打包与解包。</summary>
class LatencyBandsBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    LatencyBandsBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 36u; }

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
        if (bits == 0 || bits > 32 || values.size() > 36u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 36u) { return false; }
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
/// <summary>延迟分带直方图 域的 LatencyBandsRunLengthCodec：字节游程编码与解码。</summary>
class LatencyBandsRunLengthCodec final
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
    LatencyBandsRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 36u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 36u) { return false; }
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
        return output.size() <= 36u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>延迟分带直方图 域的 LatencyBandsTopKSelector：有界 Top-K 大顶堆。</summary>
class LatencyBandsTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 36）。</param>
    explicit LatencyBandsTopKSelector(SizeType k = 8) noexcept
        : k_(k < 36u ? k : 36u) {}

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
/// <summary>延迟分带直方图 域的 LatencyBandsMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class LatencyBandsMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    LatencyBandsMovingVariance() noexcept = default;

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
    void Merge(const LatencyBandsMovingVariance& other)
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
/// <summary>延迟分带直方图 域的 LatencyBandsExponentialSmoother：指数加权滑动平均。</summary>
class LatencyBandsExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit LatencyBandsExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 36 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 36u; }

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
/// <summary>延迟分带直方图 域的 LatencyBandsHistogramBuckets：等距分桶直方图。</summary>
class LatencyBandsHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    LatencyBandsHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(36))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(36);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 36u; }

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
        if (index >= 36u) { index = 36u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 36u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 36u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 36u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[36] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>延迟分带直方图 域的 LatencyBandsUniqueCounter：基于指纹表的近似去重计数。</summary>
class LatencyBandsUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 36）。</param>
    explicit LatencyBandsUniqueCounter(SizeType capacity = 36u) noexcept
        : capacity_(capacity < 36u ? capacity : 36u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(36u < 4096u ? 36u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(36u < 4096u ? 36u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>延迟分带直方图 域的 LatencyBandsLeaseManager：时间片租约授予与回收。</summary>
class LatencyBandsLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 36）。</param>
    explicit LatencyBandsLeaseManager(SizeType maxActive = 36u) noexcept
        : maxActive_(maxActive < 36u ? maxActive : 36u) {}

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
/// <summary>延迟分带直方图 域的 LatencyBandsQuotaTracker：周期配额窗口。</summary>
class LatencyBandsQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    LatencyBandsQuotaTracker(Int64 quota = 36, Int64 windowTicks = 100) noexcept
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
/// <summary>延迟分带直方图 域的 LatencyBandsPriorityDeduper：按优先级保留的去重表。</summary>
class LatencyBandsPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit LatencyBandsPriorityDeduper(SizeType capacity = 36u) noexcept
        : capacity_(capacity < 36u ? capacity : 36u) {}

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
/// <summary>延迟分带直方图 域的 LatencyBandsShadowBuffer：读写分离双缓冲。</summary>
class LatencyBandsShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit LatencyBandsShadowBuffer(SizeType capacity = 36u) noexcept
        : capacity_(capacity < 36u ? capacity : 36u) {}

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
/// <summary>延迟分带直方图 域的 LatencyBandsChunkSplitter：定长分块与余量处理。</summary>
class LatencyBandsChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit LatencyBandsChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 36u) { return chunks; }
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
/// <summary>延迟分带直方图 域的 LatencyBandsHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class LatencyBandsHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    LatencyBandsHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 36u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 36u) { return false; }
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
        return index < 36u ? leaves_[index] : 0u;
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
    UInt64 leaves_[36] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[36 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 256：BotFilter · 机器人指纹过滤
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0256
{
/// <summary>机器人指纹过滤 域的 BotFilterBatchAggregator：按条数预算聚批。</summary>
class BotFilterBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit BotFilterBatchAggregator(SizeType batchSize = 34u) noexcept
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
/// <summary>机器人指纹过滤 域的 BotFilterDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class BotFilterDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit BotFilterDedupWindow(SizeType capacity = 34u) noexcept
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
/// <summary>机器人指纹过滤 域的 BotFilterPercentileTracker：定宽直方图近似分位数。</summary>
class BotFilterPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 34)。</summary>
    BotFilterPercentileTracker() noexcept = default;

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
/// <summary>机器人指纹过滤 域的 BotFilterLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class BotFilterLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（34 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    BotFilterLeakyBucket(SizeType capacity = 34u, Int64 leakPerTick = 1)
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
/// <summary>机器人指纹过滤 域的 BotFilterWeightedRoundRobin：加权轮询选择器。</summary>
class BotFilterWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    BotFilterWeightedRoundRobin() noexcept = default;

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
/// <summary>机器人指纹过滤 域的 BotFilterRingJournal：带序号的环形追加日志。</summary>
class BotFilterRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit BotFilterRingJournal(SizeType capacity = 34u) noexcept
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
/// <summary>机器人指纹过滤 域的 BotFilterDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class BotFilterDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    BotFilterDeltaEncoder() noexcept = default;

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
/// <summary>机器人指纹过滤 域的 BotFilterBitPacker：定宽位打包与解包。</summary>
class BotFilterBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    BotFilterBitPacker() noexcept = default;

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
/// <summary>机器人指纹过滤 域的 BotFilterRunLengthCodec：字节游程编码与解码。</summary>
class BotFilterRunLengthCodec final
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
    BotFilterRunLengthCodec() noexcept = default;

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
/// <summary>机器人指纹过滤 域的 BotFilterTopKSelector：有界 Top-K 大顶堆。</summary>
class BotFilterTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 34）。</param>
    explicit BotFilterTopKSelector(SizeType k = 8) noexcept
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
/// <summary>机器人指纹过滤 域的 BotFilterMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class BotFilterMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    BotFilterMovingVariance() noexcept = default;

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
    void Merge(const BotFilterMovingVariance& other)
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
/// <summary>机器人指纹过滤 域的 BotFilterExponentialSmoother：指数加权滑动平均。</summary>
class BotFilterExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit BotFilterExponentialSmoother(Float64 alpha = 0.5) noexcept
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
/// <summary>机器人指纹过滤 域的 BotFilterHistogramBuckets：等距分桶直方图。</summary>
class BotFilterHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    BotFilterHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(34))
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
/// <summary>机器人指纹过滤 域的 BotFilterUniqueCounter：基于指纹表的近似去重计数。</summary>
class BotFilterUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 34）。</param>
    explicit BotFilterUniqueCounter(SizeType capacity = 34u) noexcept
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
/// <summary>机器人指纹过滤 域的 BotFilterLeaseManager：时间片租约授予与回收。</summary>
class BotFilterLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 34）。</param>
    explicit BotFilterLeaseManager(SizeType maxActive = 34u) noexcept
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
/// <summary>机器人指纹过滤 域的 BotFilterQuotaTracker：周期配额窗口。</summary>
class BotFilterQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    BotFilterQuotaTracker(Int64 quota = 34, Int64 windowTicks = 100) noexcept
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
/// <summary>机器人指纹过滤 域的 BotFilterPriorityDeduper：按优先级保留的去重表。</summary>
class BotFilterPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit BotFilterPriorityDeduper(SizeType capacity = 34u) noexcept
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
/// <summary>机器人指纹过滤 域的 BotFilterShadowBuffer：读写分离双缓冲。</summary>
class BotFilterShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit BotFilterShadowBuffer(SizeType capacity = 34u) noexcept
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
/// <summary>机器人指纹过滤 域的 BotFilterChunkSplitter：定长分块与余量处理。</summary>
class BotFilterChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit BotFilterChunkSplitter(SizeType chunkSize = 16) noexcept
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
/// <summary>机器人指纹过滤 域的 BotFilterHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class BotFilterHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    BotFilterHashTree() noexcept = default;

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
// 批次 257：NodeLease · 节点租约
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0257
{
/// <summary>节点租约 域的 NodeLeaseBatchAggregator：按条数预算聚批。</summary>
class NodeLeaseBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit NodeLeaseBatchAggregator(SizeType batchSize = 47u) noexcept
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
/// <summary>节点租约 域的 NodeLeaseDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class NodeLeaseDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit NodeLeaseDedupWindow(SizeType capacity = 47u) noexcept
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
/// <summary>节点租约 域的 NodeLeasePercentileTracker：定宽直方图近似分位数。</summary>
class NodeLeasePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 47)。</summary>
    NodeLeasePercentileTracker() noexcept = default;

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
/// <summary>节点租约 域的 NodeLeaseLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class NodeLeaseLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（47 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    NodeLeaseLeakyBucket(SizeType capacity = 47u, Int64 leakPerTick = 1)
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
/// <summary>节点租约 域的 NodeLeaseWeightedRoundRobin：加权轮询选择器。</summary>
class NodeLeaseWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    NodeLeaseWeightedRoundRobin() noexcept = default;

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
/// <summary>节点租约 域的 NodeLeaseRingJournal：带序号的环形追加日志。</summary>
class NodeLeaseRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit NodeLeaseRingJournal(SizeType capacity = 47u) noexcept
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
/// <summary>节点租约 域的 NodeLeaseDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class NodeLeaseDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    NodeLeaseDeltaEncoder() noexcept = default;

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
/// <summary>节点租约 域的 NodeLeaseBitPacker：定宽位打包与解包。</summary>
class NodeLeaseBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    NodeLeaseBitPacker() noexcept = default;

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
/// <summary>节点租约 域的 NodeLeaseRunLengthCodec：字节游程编码与解码。</summary>
class NodeLeaseRunLengthCodec final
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
    NodeLeaseRunLengthCodec() noexcept = default;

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
/// <summary>节点租约 域的 NodeLeaseTopKSelector：有界 Top-K 大顶堆。</summary>
class NodeLeaseTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 47）。</param>
    explicit NodeLeaseTopKSelector(SizeType k = 8) noexcept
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
/// <summary>节点租约 域的 NodeLeaseMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class NodeLeaseMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    NodeLeaseMovingVariance() noexcept = default;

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
    void Merge(const NodeLeaseMovingVariance& other)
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
/// <summary>节点租约 域的 NodeLeaseExponentialSmoother：指数加权滑动平均。</summary>
class NodeLeaseExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit NodeLeaseExponentialSmoother(Float64 alpha = 0.5) noexcept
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
/// <summary>节点租约 域的 NodeLeaseHistogramBuckets：等距分桶直方图。</summary>
class NodeLeaseHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    NodeLeaseHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(47))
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
/// <summary>节点租约 域的 NodeLeaseUniqueCounter：基于指纹表的近似去重计数。</summary>
class NodeLeaseUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 47）。</param>
    explicit NodeLeaseUniqueCounter(SizeType capacity = 47u) noexcept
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
/// <summary>节点租约 域的 NodeLeaseLeaseManager：时间片租约授予与回收。</summary>
class NodeLeaseLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 47）。</param>
    explicit NodeLeaseLeaseManager(SizeType maxActive = 47u) noexcept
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
/// <summary>节点租约 域的 NodeLeaseQuotaTracker：周期配额窗口。</summary>
class NodeLeaseQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    NodeLeaseQuotaTracker(Int64 quota = 47, Int64 windowTicks = 100) noexcept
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
/// <summary>节点租约 域的 NodeLeasePriorityDeduper：按优先级保留的去重表。</summary>
class NodeLeasePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit NodeLeasePriorityDeduper(SizeType capacity = 47u) noexcept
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
/// <summary>节点租约 域的 NodeLeaseShadowBuffer：读写分离双缓冲。</summary>
class NodeLeaseShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit NodeLeaseShadowBuffer(SizeType capacity = 47u) noexcept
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
/// <summary>节点租约 域的 NodeLeaseChunkSplitter：定长分块与余量处理。</summary>
class NodeLeaseChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit NodeLeaseChunkSplitter(SizeType chunkSize = 16) noexcept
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
/// <summary>节点租约 域的 NodeLeaseHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class NodeLeaseHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    NodeLeaseHashTree() noexcept = default;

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
// 批次 258：TenantQuota · 租户配额
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0258
{
/// <summary>租户配额 域的 TenantQuotaBatchAggregator：按条数预算聚批。</summary>
class TenantQuotaBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit TenantQuotaBatchAggregator(SizeType batchSize = 70u) noexcept
        : batchSize_(batchSize < 70u ? batchSize : 70u) {}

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
/// <summary>租户配额 域的 TenantQuotaDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class TenantQuotaDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit TenantQuotaDedupWindow(SizeType capacity = 70u) noexcept
        : capacity_(capacity < 70u ? capacity : 70u) {}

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
        std::vector<Int64>(static_cast<SizeType>(70u < 4096u ? 70u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(70u < 4096u ? 70u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>租户配额 域的 TenantQuotaPercentileTracker：定宽直方图近似分位数。</summary>
class TenantQuotaPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 70)。</summary>
    TenantQuotaPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 70; }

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
        if (normalized >= static_cast<UInt64>(70))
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
        for (SizeType i = 0; i < static_cast<SizeType>(70); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(70) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(70) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(70); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[70] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>租户配额 域的 TenantQuotaLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class TenantQuotaLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（70 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    TenantQuotaLeakyBucket(SizeType capacity = 70u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 70u ? capacity : 70u)),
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
/// <summary>租户配额 域的 TenantQuotaWeightedRoundRobin：加权轮询选择器。</summary>
class TenantQuotaWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    TenantQuotaWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 70u) { return false; }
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
/// <summary>租户配额 域的 TenantQuotaRingJournal：带序号的环形追加日志。</summary>
class TenantQuotaRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit TenantQuotaRingJournal(SizeType capacity = 70u) noexcept
        : capacity_(capacity < 70u ? capacity : 70u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(70u < 4096u ? 70u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>租户配额 域的 TenantQuotaDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class TenantQuotaDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    TenantQuotaDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 70）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 70u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 70u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>租户配额 域的 TenantQuotaBitPacker：定宽位打包与解包。</summary>
class TenantQuotaBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    TenantQuotaBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 70u; }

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
        if (bits == 0 || bits > 32 || values.size() > 70u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 70u) { return false; }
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
/// <summary>租户配额 域的 TenantQuotaRunLengthCodec：字节游程编码与解码。</summary>
class TenantQuotaRunLengthCodec final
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
    TenantQuotaRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 70u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 70u) { return false; }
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
        return output.size() <= 70u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>租户配额 域的 TenantQuotaTopKSelector：有界 Top-K 大顶堆。</summary>
class TenantQuotaTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 70）。</param>
    explicit TenantQuotaTopKSelector(SizeType k = 8) noexcept
        : k_(k < 70u ? k : 70u) {}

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
/// <summary>租户配额 域的 TenantQuotaMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class TenantQuotaMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    TenantQuotaMovingVariance() noexcept = default;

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
    void Merge(const TenantQuotaMovingVariance& other)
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
/// <summary>租户配额 域的 TenantQuotaExponentialSmoother：指数加权滑动平均。</summary>
class TenantQuotaExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit TenantQuotaExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 70 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 70u; }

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
/// <summary>租户配额 域的 TenantQuotaHistogramBuckets：等距分桶直方图。</summary>
class TenantQuotaHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    TenantQuotaHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(70))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(70);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 70u; }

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
        if (index >= 70u) { index = 70u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 70u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 70u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 70u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[70] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>租户配额 域的 TenantQuotaUniqueCounter：基于指纹表的近似去重计数。</summary>
class TenantQuotaUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 70）。</param>
    explicit TenantQuotaUniqueCounter(SizeType capacity = 70u) noexcept
        : capacity_(capacity < 70u ? capacity : 70u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(70u < 4096u ? 70u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(70u < 4096u ? 70u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>租户配额 域的 TenantQuotaLeaseManager：时间片租约授予与回收。</summary>
class TenantQuotaLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 70）。</param>
    explicit TenantQuotaLeaseManager(SizeType maxActive = 70u) noexcept
        : maxActive_(maxActive < 70u ? maxActive : 70u) {}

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
/// <summary>租户配额 域的 TenantQuotaQuotaTracker：周期配额窗口。</summary>
class TenantQuotaQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    TenantQuotaQuotaTracker(Int64 quota = 70, Int64 windowTicks = 100) noexcept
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
/// <summary>租户配额 域的 TenantQuotaPriorityDeduper：按优先级保留的去重表。</summary>
class TenantQuotaPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit TenantQuotaPriorityDeduper(SizeType capacity = 70u) noexcept
        : capacity_(capacity < 70u ? capacity : 70u) {}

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
/// <summary>租户配额 域的 TenantQuotaShadowBuffer：读写分离双缓冲。</summary>
class TenantQuotaShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit TenantQuotaShadowBuffer(SizeType capacity = 70u) noexcept
        : capacity_(capacity < 70u ? capacity : 70u) {}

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
/// <summary>租户配额 域的 TenantQuotaChunkSplitter：定长分块与余量处理。</summary>
class TenantQuotaChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit TenantQuotaChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 70u) { return chunks; }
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
/// <summary>租户配额 域的 TenantQuotaHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class TenantQuotaHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    TenantQuotaHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 70u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 70u) { return false; }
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
        return index < 70u ? leaves_[index] : 0u;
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
    UInt64 leaves_[70] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[70 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 259：Suppression · 抑制去重
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0259
{
/// <summary>抑制去重 域的 SuppressionBatchAggregator：按条数预算聚批。</summary>
class SuppressionBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit SuppressionBatchAggregator(SizeType batchSize = 78u) noexcept
        : batchSize_(batchSize < 78u ? batchSize : 78u) {}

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
/// <summary>抑制去重 域的 SuppressionDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class SuppressionDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit SuppressionDedupWindow(SizeType capacity = 78u) noexcept
        : capacity_(capacity < 78u ? capacity : 78u) {}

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
        std::vector<Int64>(static_cast<SizeType>(78u < 4096u ? 78u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(78u < 4096u ? 78u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>抑制去重 域的 SuppressionPercentileTracker：定宽直方图近似分位数。</summary>
class SuppressionPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 78)。</summary>
    SuppressionPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 78; }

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
        if (normalized >= static_cast<UInt64>(78))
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
        for (SizeType i = 0; i < static_cast<SizeType>(78); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(78) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(78) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(78); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[78] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>抑制去重 域的 SuppressionLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class SuppressionLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（78 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    SuppressionLeakyBucket(SizeType capacity = 78u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 78u ? capacity : 78u)),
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
/// <summary>抑制去重 域的 SuppressionWeightedRoundRobin：加权轮询选择器。</summary>
class SuppressionWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    SuppressionWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 78u) { return false; }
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
/// <summary>抑制去重 域的 SuppressionRingJournal：带序号的环形追加日志。</summary>
class SuppressionRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit SuppressionRingJournal(SizeType capacity = 78u) noexcept
        : capacity_(capacity < 78u ? capacity : 78u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(78u < 4096u ? 78u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>抑制去重 域的 SuppressionDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class SuppressionDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    SuppressionDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 78）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 78u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 78u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>抑制去重 域的 SuppressionBitPacker：定宽位打包与解包。</summary>
class SuppressionBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    SuppressionBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 78u; }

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
        if (bits == 0 || bits > 32 || values.size() > 78u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 78u) { return false; }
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
/// <summary>抑制去重 域的 SuppressionRunLengthCodec：字节游程编码与解码。</summary>
class SuppressionRunLengthCodec final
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
    SuppressionRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 78u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 78u) { return false; }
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
        return output.size() <= 78u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>抑制去重 域的 SuppressionTopKSelector：有界 Top-K 大顶堆。</summary>
class SuppressionTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 78）。</param>
    explicit SuppressionTopKSelector(SizeType k = 8) noexcept
        : k_(k < 78u ? k : 78u) {}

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
/// <summary>抑制去重 域的 SuppressionMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class SuppressionMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    SuppressionMovingVariance() noexcept = default;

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
    void Merge(const SuppressionMovingVariance& other)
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
/// <summary>抑制去重 域的 SuppressionExponentialSmoother：指数加权滑动平均。</summary>
class SuppressionExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit SuppressionExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 78 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 78u; }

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
/// <summary>抑制去重 域的 SuppressionHistogramBuckets：等距分桶直方图。</summary>
class SuppressionHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    SuppressionHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(78))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(78);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 78u; }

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
        if (index >= 78u) { index = 78u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 78u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 78u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 78u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[78] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>抑制去重 域的 SuppressionUniqueCounter：基于指纹表的近似去重计数。</summary>
class SuppressionUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 78）。</param>
    explicit SuppressionUniqueCounter(SizeType capacity = 78u) noexcept
        : capacity_(capacity < 78u ? capacity : 78u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(78u < 4096u ? 78u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(78u < 4096u ? 78u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>抑制去重 域的 SuppressionLeaseManager：时间片租约授予与回收。</summary>
class SuppressionLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 78）。</param>
    explicit SuppressionLeaseManager(SizeType maxActive = 78u) noexcept
        : maxActive_(maxActive < 78u ? maxActive : 78u) {}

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
/// <summary>抑制去重 域的 SuppressionQuotaTracker：周期配额窗口。</summary>
class SuppressionQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    SuppressionQuotaTracker(Int64 quota = 78, Int64 windowTicks = 100) noexcept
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
/// <summary>抑制去重 域的 SuppressionPriorityDeduper：按优先级保留的去重表。</summary>
class SuppressionPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit SuppressionPriorityDeduper(SizeType capacity = 78u) noexcept
        : capacity_(capacity < 78u ? capacity : 78u) {}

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
/// <summary>抑制去重 域的 SuppressionShadowBuffer：读写分离双缓冲。</summary>
class SuppressionShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit SuppressionShadowBuffer(SizeType capacity = 78u) noexcept
        : capacity_(capacity < 78u ? capacity : 78u) {}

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
/// <summary>抑制去重 域的 SuppressionChunkSplitter：定长分块与余量处理。</summary>
class SuppressionChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit SuppressionChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 78u) { return chunks; }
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
/// <summary>抑制去重 域的 SuppressionHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class SuppressionHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    SuppressionHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 78u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 78u) { return false; }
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
        return index < 78u ? leaves_[index] : 0u;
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
    UInt64 leaves_[78] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[78 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 260：Rendering · 渲染双缓冲
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0260
{
/// <summary>渲染双缓冲 域的 RenderingBatchAggregator：按条数预算聚批。</summary>
class RenderingBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit RenderingBatchAggregator(SizeType batchSize = 91u) noexcept
        : batchSize_(batchSize < 91u ? batchSize : 91u) {}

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
/// <summary>渲染双缓冲 域的 RenderingDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class RenderingDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit RenderingDedupWindow(SizeType capacity = 91u) noexcept
        : capacity_(capacity < 91u ? capacity : 91u) {}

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
        std::vector<Int64>(static_cast<SizeType>(91u < 4096u ? 91u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(91u < 4096u ? 91u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>渲染双缓冲 域的 RenderingPercentileTracker：定宽直方图近似分位数。</summary>
class RenderingPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 91)。</summary>
    RenderingPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 91; }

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
        if (normalized >= static_cast<UInt64>(91))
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
        for (SizeType i = 0; i < static_cast<SizeType>(91); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(91) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(91) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(91); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[91] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>渲染双缓冲 域的 RenderingLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class RenderingLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（91 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    RenderingLeakyBucket(SizeType capacity = 91u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 91u ? capacity : 91u)),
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
/// <summary>渲染双缓冲 域的 RenderingWeightedRoundRobin：加权轮询选择器。</summary>
class RenderingWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    RenderingWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 91u) { return false; }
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
/// <summary>渲染双缓冲 域的 RenderingRingJournal：带序号的环形追加日志。</summary>
class RenderingRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit RenderingRingJournal(SizeType capacity = 91u) noexcept
        : capacity_(capacity < 91u ? capacity : 91u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(91u < 4096u ? 91u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>渲染双缓冲 域的 RenderingDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class RenderingDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    RenderingDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 91）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 91u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 91u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>渲染双缓冲 域的 RenderingBitPacker：定宽位打包与解包。</summary>
class RenderingBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    RenderingBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 91u; }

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
        if (bits == 0 || bits > 32 || values.size() > 91u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 91u) { return false; }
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
/// <summary>渲染双缓冲 域的 RenderingRunLengthCodec：字节游程编码与解码。</summary>
class RenderingRunLengthCodec final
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
    RenderingRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 91u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 91u) { return false; }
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
        return output.size() <= 91u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>渲染双缓冲 域的 RenderingTopKSelector：有界 Top-K 大顶堆。</summary>
class RenderingTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 91）。</param>
    explicit RenderingTopKSelector(SizeType k = 8) noexcept
        : k_(k < 91u ? k : 91u) {}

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
/// <summary>渲染双缓冲 域的 RenderingMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class RenderingMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    RenderingMovingVariance() noexcept = default;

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
    void Merge(const RenderingMovingVariance& other)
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
/// <summary>渲染双缓冲 域的 RenderingExponentialSmoother：指数加权滑动平均。</summary>
class RenderingExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit RenderingExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 91 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 91u; }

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
/// <summary>渲染双缓冲 域的 RenderingHistogramBuckets：等距分桶直方图。</summary>
class RenderingHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    RenderingHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(91))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(91);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 91u; }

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
        if (index >= 91u) { index = 91u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 91u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 91u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 91u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[91] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>渲染双缓冲 域的 RenderingUniqueCounter：基于指纹表的近似去重计数。</summary>
class RenderingUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 91）。</param>
    explicit RenderingUniqueCounter(SizeType capacity = 91u) noexcept
        : capacity_(capacity < 91u ? capacity : 91u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(91u < 4096u ? 91u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(91u < 4096u ? 91u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>渲染双缓冲 域的 RenderingLeaseManager：时间片租约授予与回收。</summary>
class RenderingLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 91）。</param>
    explicit RenderingLeaseManager(SizeType maxActive = 91u) noexcept
        : maxActive_(maxActive < 91u ? maxActive : 91u) {}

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
/// <summary>渲染双缓冲 域的 RenderingQuotaTracker：周期配额窗口。</summary>
class RenderingQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    RenderingQuotaTracker(Int64 quota = 91, Int64 windowTicks = 100) noexcept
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
/// <summary>渲染双缓冲 域的 RenderingPriorityDeduper：按优先级保留的去重表。</summary>
class RenderingPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit RenderingPriorityDeduper(SizeType capacity = 91u) noexcept
        : capacity_(capacity < 91u ? capacity : 91u) {}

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
/// <summary>渲染双缓冲 域的 RenderingShadowBuffer：读写分离双缓冲。</summary>
class RenderingShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit RenderingShadowBuffer(SizeType capacity = 91u) noexcept
        : capacity_(capacity < 91u ? capacity : 91u) {}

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
/// <summary>渲染双缓冲 域的 RenderingChunkSplitter：定长分块与余量处理。</summary>
class RenderingChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit RenderingChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 91u) { return chunks; }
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
/// <summary>渲染双缓冲 域的 RenderingHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class RenderingHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    RenderingHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 91u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 91u) { return false; }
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
        return index < 91u ? leaves_[index] : 0u;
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
    UInt64 leaves_[91] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[91 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

