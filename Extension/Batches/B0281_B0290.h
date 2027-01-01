#pragma once
// Extension/Batches/B0281_B0290.h
// 第二轮批次 281..290，每批 20 个扩展类型，合计 200 个类型。
// 由 Bridge/Tools/gen_extension100.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 281：Tape · 磁带分块
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0281
{
/// <summary>磁带分块 域的 TapeBatchAggregator：按条数预算聚批。</summary>
class TapeBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit TapeBatchAggregator(SizeType batchSize = 23u) noexcept
        : batchSize_(batchSize < 23u ? batchSize : 23u) {}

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
/// <summary>磁带分块 域的 TapeDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class TapeDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit TapeDedupWindow(SizeType capacity = 23u) noexcept
        : capacity_(capacity < 23u ? capacity : 23u) {}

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
        std::vector<Int64>(static_cast<SizeType>(23u < 4096u ? 23u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(23u < 4096u ? 23u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>磁带分块 域的 TapePercentileTracker：定宽直方图近似分位数。</summary>
class TapePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 23)。</summary>
    TapePercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 23; }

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
        if (normalized >= static_cast<UInt64>(23))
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
        for (SizeType i = 0; i < static_cast<SizeType>(23); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(23) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(23) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(23); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[23] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>磁带分块 域的 TapeLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class TapeLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（23 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    TapeLeakyBucket(SizeType capacity = 23u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 23u ? capacity : 23u)),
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
/// <summary>磁带分块 域的 TapeWeightedRoundRobin：加权轮询选择器。</summary>
class TapeWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    TapeWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 23u) { return false; }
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
/// <summary>磁带分块 域的 TapeRingJournal：带序号的环形追加日志。</summary>
class TapeRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit TapeRingJournal(SizeType capacity = 23u) noexcept
        : capacity_(capacity < 23u ? capacity : 23u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(23u < 4096u ? 23u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>磁带分块 域的 TapeDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class TapeDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    TapeDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 23）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 23u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 23u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>磁带分块 域的 TapeBitPacker：定宽位打包与解包。</summary>
class TapeBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    TapeBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 23u; }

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
        if (bits == 0 || bits > 32 || values.size() > 23u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 23u) { return false; }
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
/// <summary>磁带分块 域的 TapeRunLengthCodec：字节游程编码与解码。</summary>
class TapeRunLengthCodec final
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
    TapeRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 23u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 23u) { return false; }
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
        return output.size() <= 23u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>磁带分块 域的 TapeTopKSelector：有界 Top-K 大顶堆。</summary>
class TapeTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 23）。</param>
    explicit TapeTopKSelector(SizeType k = 8) noexcept
        : k_(k < 23u ? k : 23u) {}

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
/// <summary>磁带分块 域的 TapeMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class TapeMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    TapeMovingVariance() noexcept = default;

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
    void Merge(const TapeMovingVariance& other)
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
/// <summary>磁带分块 域的 TapeExponentialSmoother：指数加权滑动平均。</summary>
class TapeExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit TapeExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 23 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 23u; }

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
/// <summary>磁带分块 域的 TapeHistogramBuckets：等距分桶直方图。</summary>
class TapeHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    TapeHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(23))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(23);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 23u; }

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
        if (index >= 23u) { index = 23u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 23u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 23u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 23u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[23] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>磁带分块 域的 TapeUniqueCounter：基于指纹表的近似去重计数。</summary>
class TapeUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 23）。</param>
    explicit TapeUniqueCounter(SizeType capacity = 23u) noexcept
        : capacity_(capacity < 23u ? capacity : 23u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(23u < 4096u ? 23u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(23u < 4096u ? 23u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>磁带分块 域的 TapeLeaseManager：时间片租约授予与回收。</summary>
class TapeLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 23）。</param>
    explicit TapeLeaseManager(SizeType maxActive = 23u) noexcept
        : maxActive_(maxActive < 23u ? maxActive : 23u) {}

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
/// <summary>磁带分块 域的 TapeQuotaTracker：周期配额窗口。</summary>
class TapeQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    TapeQuotaTracker(Int64 quota = 23, Int64 windowTicks = 100) noexcept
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
/// <summary>磁带分块 域的 TapePriorityDeduper：按优先级保留的去重表。</summary>
class TapePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit TapePriorityDeduper(SizeType capacity = 23u) noexcept
        : capacity_(capacity < 23u ? capacity : 23u) {}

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
/// <summary>磁带分块 域的 TapeShadowBuffer：读写分离双缓冲。</summary>
class TapeShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit TapeShadowBuffer(SizeType capacity = 23u) noexcept
        : capacity_(capacity < 23u ? capacity : 23u) {}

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
/// <summary>磁带分块 域的 TapeChunkSplitter：定长分块与余量处理。</summary>
class TapeChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit TapeChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 23u) { return chunks; }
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
/// <summary>磁带分块 域的 TapeHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class TapeHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    TapeHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 23u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 23u) { return false; }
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
        return index < 23u ? leaves_[index] : 0u;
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
    UInt64 leaves_[23] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[23 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 282：Checksum · 校验哈希树
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0282
{
/// <summary>校验哈希树 域的 ChecksumBatchAggregator：按条数预算聚批。</summary>
class ChecksumBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit ChecksumBatchAggregator(SizeType batchSize = 51u) noexcept
        : batchSize_(batchSize < 51u ? batchSize : 51u) {}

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
/// <summary>校验哈希树 域的 ChecksumDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class ChecksumDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit ChecksumDedupWindow(SizeType capacity = 51u) noexcept
        : capacity_(capacity < 51u ? capacity : 51u) {}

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
        std::vector<Int64>(static_cast<SizeType>(51u < 4096u ? 51u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(51u < 4096u ? 51u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>校验哈希树 域的 ChecksumPercentileTracker：定宽直方图近似分位数。</summary>
class ChecksumPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 51)。</summary>
    ChecksumPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 51; }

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
        if (normalized >= static_cast<UInt64>(51))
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
        for (SizeType i = 0; i < static_cast<SizeType>(51); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(51) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(51) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(51); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[51] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>校验哈希树 域的 ChecksumLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class ChecksumLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（51 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    ChecksumLeakyBucket(SizeType capacity = 51u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 51u ? capacity : 51u)),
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
/// <summary>校验哈希树 域的 ChecksumWeightedRoundRobin：加权轮询选择器。</summary>
class ChecksumWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    ChecksumWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 51u) { return false; }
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
/// <summary>校验哈希树 域的 ChecksumRingJournal：带序号的环形追加日志。</summary>
class ChecksumRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit ChecksumRingJournal(SizeType capacity = 51u) noexcept
        : capacity_(capacity < 51u ? capacity : 51u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(51u < 4096u ? 51u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>校验哈希树 域的 ChecksumDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class ChecksumDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    ChecksumDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 51）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 51u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 51u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>校验哈希树 域的 ChecksumBitPacker：定宽位打包与解包。</summary>
class ChecksumBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    ChecksumBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 51u; }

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
        if (bits == 0 || bits > 32 || values.size() > 51u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 51u) { return false; }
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
/// <summary>校验哈希树 域的 ChecksumRunLengthCodec：字节游程编码与解码。</summary>
class ChecksumRunLengthCodec final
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
    ChecksumRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 51u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 51u) { return false; }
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
        return output.size() <= 51u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>校验哈希树 域的 ChecksumTopKSelector：有界 Top-K 大顶堆。</summary>
class ChecksumTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 51）。</param>
    explicit ChecksumTopKSelector(SizeType k = 8) noexcept
        : k_(k < 51u ? k : 51u) {}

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
/// <summary>校验哈希树 域的 ChecksumMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class ChecksumMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    ChecksumMovingVariance() noexcept = default;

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
    void Merge(const ChecksumMovingVariance& other)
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
/// <summary>校验哈希树 域的 ChecksumExponentialSmoother：指数加权滑动平均。</summary>
class ChecksumExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit ChecksumExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 51 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 51u; }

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
/// <summary>校验哈希树 域的 ChecksumHistogramBuckets：等距分桶直方图。</summary>
class ChecksumHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    ChecksumHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(51))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(51);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 51u; }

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
        if (index >= 51u) { index = 51u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 51u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 51u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 51u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[51] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>校验哈希树 域的 ChecksumUniqueCounter：基于指纹表的近似去重计数。</summary>
class ChecksumUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 51）。</param>
    explicit ChecksumUniqueCounter(SizeType capacity = 51u) noexcept
        : capacity_(capacity < 51u ? capacity : 51u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(51u < 4096u ? 51u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(51u < 4096u ? 51u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>校验哈希树 域的 ChecksumLeaseManager：时间片租约授予与回收。</summary>
class ChecksumLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 51）。</param>
    explicit ChecksumLeaseManager(SizeType maxActive = 51u) noexcept
        : maxActive_(maxActive < 51u ? maxActive : 51u) {}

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
/// <summary>校验哈希树 域的 ChecksumQuotaTracker：周期配额窗口。</summary>
class ChecksumQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    ChecksumQuotaTracker(Int64 quota = 51, Int64 windowTicks = 100) noexcept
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
/// <summary>校验哈希树 域的 ChecksumPriorityDeduper：按优先级保留的去重表。</summary>
class ChecksumPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit ChecksumPriorityDeduper(SizeType capacity = 51u) noexcept
        : capacity_(capacity < 51u ? capacity : 51u) {}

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
/// <summary>校验哈希树 域的 ChecksumShadowBuffer：读写分离双缓冲。</summary>
class ChecksumShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit ChecksumShadowBuffer(SizeType capacity = 51u) noexcept
        : capacity_(capacity < 51u ? capacity : 51u) {}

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
/// <summary>校验哈希树 域的 ChecksumChunkSplitter：定长分块与余量处理。</summary>
class ChecksumChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit ChecksumChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 51u) { return chunks; }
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
/// <summary>校验哈希树 域的 ChecksumHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class ChecksumHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    ChecksumHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 51u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 51u) { return false; }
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
        return index < 51u ? leaves_[index] : 0u;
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
    UInt64 leaves_[51] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[51 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 283：Funnel · 漏斗聚批
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0283
{
/// <summary>漏斗聚批 域的 FunnelBatchAggregator：按条数预算聚批。</summary>
class FunnelBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit FunnelBatchAggregator(SizeType batchSize = 59u) noexcept
        : batchSize_(batchSize < 59u ? batchSize : 59u) {}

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
/// <summary>漏斗聚批 域的 FunnelDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class FunnelDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit FunnelDedupWindow(SizeType capacity = 59u) noexcept
        : capacity_(capacity < 59u ? capacity : 59u) {}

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
        std::vector<Int64>(static_cast<SizeType>(59u < 4096u ? 59u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(59u < 4096u ? 59u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>漏斗聚批 域的 FunnelPercentileTracker：定宽直方图近似分位数。</summary>
class FunnelPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 59)。</summary>
    FunnelPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 59; }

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
        if (normalized >= static_cast<UInt64>(59))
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
        for (SizeType i = 0; i < static_cast<SizeType>(59); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(59) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(59) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(59); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[59] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>漏斗聚批 域的 FunnelLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class FunnelLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（59 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    FunnelLeakyBucket(SizeType capacity = 59u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 59u ? capacity : 59u)),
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
/// <summary>漏斗聚批 域的 FunnelWeightedRoundRobin：加权轮询选择器。</summary>
class FunnelWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    FunnelWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 59u) { return false; }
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
/// <summary>漏斗聚批 域的 FunnelRingJournal：带序号的环形追加日志。</summary>
class FunnelRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit FunnelRingJournal(SizeType capacity = 59u) noexcept
        : capacity_(capacity < 59u ? capacity : 59u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(59u < 4096u ? 59u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>漏斗聚批 域的 FunnelDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class FunnelDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    FunnelDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 59）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 59u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 59u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>漏斗聚批 域的 FunnelBitPacker：定宽位打包与解包。</summary>
class FunnelBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    FunnelBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 59u; }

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
        if (bits == 0 || bits > 32 || values.size() > 59u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 59u) { return false; }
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
/// <summary>漏斗聚批 域的 FunnelRunLengthCodec：字节游程编码与解码。</summary>
class FunnelRunLengthCodec final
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
    FunnelRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 59u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 59u) { return false; }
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
        return output.size() <= 59u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>漏斗聚批 域的 FunnelTopKSelector：有界 Top-K 大顶堆。</summary>
class FunnelTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 59）。</param>
    explicit FunnelTopKSelector(SizeType k = 8) noexcept
        : k_(k < 59u ? k : 59u) {}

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
/// <summary>漏斗聚批 域的 FunnelMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class FunnelMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    FunnelMovingVariance() noexcept = default;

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
    void Merge(const FunnelMovingVariance& other)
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
/// <summary>漏斗聚批 域的 FunnelExponentialSmoother：指数加权滑动平均。</summary>
class FunnelExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit FunnelExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 59 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 59u; }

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
/// <summary>漏斗聚批 域的 FunnelHistogramBuckets：等距分桶直方图。</summary>
class FunnelHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    FunnelHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(59))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(59);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 59u; }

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
        if (index >= 59u) { index = 59u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 59u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 59u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 59u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[59] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>漏斗聚批 域的 FunnelUniqueCounter：基于指纹表的近似去重计数。</summary>
class FunnelUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 59）。</param>
    explicit FunnelUniqueCounter(SizeType capacity = 59u) noexcept
        : capacity_(capacity < 59u ? capacity : 59u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(59u < 4096u ? 59u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(59u < 4096u ? 59u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>漏斗聚批 域的 FunnelLeaseManager：时间片租约授予与回收。</summary>
class FunnelLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 59）。</param>
    explicit FunnelLeaseManager(SizeType maxActive = 59u) noexcept
        : maxActive_(maxActive < 59u ? maxActive : 59u) {}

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
/// <summary>漏斗聚批 域的 FunnelQuotaTracker：周期配额窗口。</summary>
class FunnelQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    FunnelQuotaTracker(Int64 quota = 59, Int64 windowTicks = 100) noexcept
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
/// <summary>漏斗聚批 域的 FunnelPriorityDeduper：按优先级保留的去重表。</summary>
class FunnelPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit FunnelPriorityDeduper(SizeType capacity = 59u) noexcept
        : capacity_(capacity < 59u ? capacity : 59u) {}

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
/// <summary>漏斗聚批 域的 FunnelShadowBuffer：读写分离双缓冲。</summary>
class FunnelShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit FunnelShadowBuffer(SizeType capacity = 59u) noexcept
        : capacity_(capacity < 59u ? capacity : 59u) {}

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
/// <summary>漏斗聚批 域的 FunnelChunkSplitter：定长分块与余量处理。</summary>
class FunnelChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit FunnelChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 59u) { return chunks; }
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
/// <summary>漏斗聚批 域的 FunnelHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class FunnelHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    FunnelHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 59u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 59u) { return false; }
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
        return index < 59u ? leaves_[index] : 0u;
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
    UInt64 leaves_[59] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[59 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 284：SeenKeys · 已见键去重
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0284
{
/// <summary>已见键去重 域的 SeenKeysBatchAggregator：按条数预算聚批。</summary>
class SeenKeysBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit SeenKeysBatchAggregator(SizeType batchSize = 57u) noexcept
        : batchSize_(batchSize < 57u ? batchSize : 57u) {}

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
/// <summary>已见键去重 域的 SeenKeysDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class SeenKeysDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit SeenKeysDedupWindow(SizeType capacity = 57u) noexcept
        : capacity_(capacity < 57u ? capacity : 57u) {}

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
        std::vector<Int64>(static_cast<SizeType>(57u < 4096u ? 57u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(57u < 4096u ? 57u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>已见键去重 域的 SeenKeysPercentileTracker：定宽直方图近似分位数。</summary>
class SeenKeysPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 57)。</summary>
    SeenKeysPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 57; }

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
        if (normalized >= static_cast<UInt64>(57))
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
        for (SizeType i = 0; i < static_cast<SizeType>(57); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(57) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(57) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(57); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[57] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>已见键去重 域的 SeenKeysLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class SeenKeysLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（57 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    SeenKeysLeakyBucket(SizeType capacity = 57u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 57u ? capacity : 57u)),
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
/// <summary>已见键去重 域的 SeenKeysWeightedRoundRobin：加权轮询选择器。</summary>
class SeenKeysWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    SeenKeysWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 57u) { return false; }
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
/// <summary>已见键去重 域的 SeenKeysRingJournal：带序号的环形追加日志。</summary>
class SeenKeysRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit SeenKeysRingJournal(SizeType capacity = 57u) noexcept
        : capacity_(capacity < 57u ? capacity : 57u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(57u < 4096u ? 57u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>已见键去重 域的 SeenKeysDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class SeenKeysDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    SeenKeysDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 57）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 57u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 57u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>已见键去重 域的 SeenKeysBitPacker：定宽位打包与解包。</summary>
class SeenKeysBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    SeenKeysBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 57u; }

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
        if (bits == 0 || bits > 32 || values.size() > 57u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 57u) { return false; }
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
/// <summary>已见键去重 域的 SeenKeysRunLengthCodec：字节游程编码与解码。</summary>
class SeenKeysRunLengthCodec final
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
    SeenKeysRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 57u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 57u) { return false; }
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
        return output.size() <= 57u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>已见键去重 域的 SeenKeysTopKSelector：有界 Top-K 大顶堆。</summary>
class SeenKeysTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 57）。</param>
    explicit SeenKeysTopKSelector(SizeType k = 8) noexcept
        : k_(k < 57u ? k : 57u) {}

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
/// <summary>已见键去重 域的 SeenKeysMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class SeenKeysMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    SeenKeysMovingVariance() noexcept = default;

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
    void Merge(const SeenKeysMovingVariance& other)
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
/// <summary>已见键去重 域的 SeenKeysExponentialSmoother：指数加权滑动平均。</summary>
class SeenKeysExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit SeenKeysExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 57 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 57u; }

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
/// <summary>已见键去重 域的 SeenKeysHistogramBuckets：等距分桶直方图。</summary>
class SeenKeysHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    SeenKeysHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(57))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(57);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 57u; }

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
        if (index >= 57u) { index = 57u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 57u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 57u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 57u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[57] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>已见键去重 域的 SeenKeysUniqueCounter：基于指纹表的近似去重计数。</summary>
class SeenKeysUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 57）。</param>
    explicit SeenKeysUniqueCounter(SizeType capacity = 57u) noexcept
        : capacity_(capacity < 57u ? capacity : 57u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(57u < 4096u ? 57u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(57u < 4096u ? 57u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>已见键去重 域的 SeenKeysLeaseManager：时间片租约授予与回收。</summary>
class SeenKeysLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 57）。</param>
    explicit SeenKeysLeaseManager(SizeType maxActive = 57u) noexcept
        : maxActive_(maxActive < 57u ? maxActive : 57u) {}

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
/// <summary>已见键去重 域的 SeenKeysQuotaTracker：周期配额窗口。</summary>
class SeenKeysQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    SeenKeysQuotaTracker(Int64 quota = 57, Int64 windowTicks = 100) noexcept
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
/// <summary>已见键去重 域的 SeenKeysPriorityDeduper：按优先级保留的去重表。</summary>
class SeenKeysPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit SeenKeysPriorityDeduper(SizeType capacity = 57u) noexcept
        : capacity_(capacity < 57u ? capacity : 57u) {}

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
/// <summary>已见键去重 域的 SeenKeysShadowBuffer：读写分离双缓冲。</summary>
class SeenKeysShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit SeenKeysShadowBuffer(SizeType capacity = 57u) noexcept
        : capacity_(capacity < 57u ? capacity : 57u) {}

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
/// <summary>已见键去重 域的 SeenKeysChunkSplitter：定长分块与余量处理。</summary>
class SeenKeysChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit SeenKeysChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 57u) { return chunks; }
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
/// <summary>已见键去重 域的 SeenKeysHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class SeenKeysHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    SeenKeysHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 57u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 57u) { return false; }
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
        return index < 57u ? leaves_[index] : 0u;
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
    UInt64 leaves_[57] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[57 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 285：Tail · 尾部分位数
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0285
{
/// <summary>尾部分位数 域的 TailBatchAggregator：按条数预算聚批。</summary>
class TailBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit TailBatchAggregator(SizeType batchSize = 90u) noexcept
        : batchSize_(batchSize < 90u ? batchSize : 90u) {}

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
/// <summary>尾部分位数 域的 TailDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class TailDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit TailDedupWindow(SizeType capacity = 90u) noexcept
        : capacity_(capacity < 90u ? capacity : 90u) {}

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
        std::vector<Int64>(static_cast<SizeType>(90u < 4096u ? 90u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(90u < 4096u ? 90u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>尾部分位数 域的 TailPercentileTracker：定宽直方图近似分位数。</summary>
class TailPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 90)。</summary>
    TailPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 90; }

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
        if (normalized >= static_cast<UInt64>(90))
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
        for (SizeType i = 0; i < static_cast<SizeType>(90); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(90) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(90) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(90); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[90] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>尾部分位数 域的 TailLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class TailLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（90 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    TailLeakyBucket(SizeType capacity = 90u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 90u ? capacity : 90u)),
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
/// <summary>尾部分位数 域的 TailWeightedRoundRobin：加权轮询选择器。</summary>
class TailWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    TailWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 90u) { return false; }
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
/// <summary>尾部分位数 域的 TailRingJournal：带序号的环形追加日志。</summary>
class TailRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit TailRingJournal(SizeType capacity = 90u) noexcept
        : capacity_(capacity < 90u ? capacity : 90u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(90u < 4096u ? 90u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>尾部分位数 域的 TailDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class TailDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    TailDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 90）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 90u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 90u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>尾部分位数 域的 TailBitPacker：定宽位打包与解包。</summary>
class TailBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    TailBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 90u; }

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
        if (bits == 0 || bits > 32 || values.size() > 90u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 90u) { return false; }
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
/// <summary>尾部分位数 域的 TailRunLengthCodec：字节游程编码与解码。</summary>
class TailRunLengthCodec final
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
    TailRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 90u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 90u) { return false; }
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
        return output.size() <= 90u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>尾部分位数 域的 TailTopKSelector：有界 Top-K 大顶堆。</summary>
class TailTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 90）。</param>
    explicit TailTopKSelector(SizeType k = 8) noexcept
        : k_(k < 90u ? k : 90u) {}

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
/// <summary>尾部分位数 域的 TailMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class TailMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    TailMovingVariance() noexcept = default;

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
    void Merge(const TailMovingVariance& other)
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
/// <summary>尾部分位数 域的 TailExponentialSmoother：指数加权滑动平均。</summary>
class TailExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit TailExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 90 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 90u; }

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
/// <summary>尾部分位数 域的 TailHistogramBuckets：等距分桶直方图。</summary>
class TailHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    TailHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(90))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(90);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 90u; }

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
        if (index >= 90u) { index = 90u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 90u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 90u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 90u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[90] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>尾部分位数 域的 TailUniqueCounter：基于指纹表的近似去重计数。</summary>
class TailUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 90）。</param>
    explicit TailUniqueCounter(SizeType capacity = 90u) noexcept
        : capacity_(capacity < 90u ? capacity : 90u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(90u < 4096u ? 90u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(90u < 4096u ? 90u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>尾部分位数 域的 TailLeaseManager：时间片租约授予与回收。</summary>
class TailLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 90）。</param>
    explicit TailLeaseManager(SizeType maxActive = 90u) noexcept
        : maxActive_(maxActive < 90u ? maxActive : 90u) {}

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
/// <summary>尾部分位数 域的 TailQuotaTracker：周期配额窗口。</summary>
class TailQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    TailQuotaTracker(Int64 quota = 90, Int64 windowTicks = 100) noexcept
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
/// <summary>尾部分位数 域的 TailPriorityDeduper：按优先级保留的去重表。</summary>
class TailPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit TailPriorityDeduper(SizeType capacity = 90u) noexcept
        : capacity_(capacity < 90u ? capacity : 90u) {}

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
/// <summary>尾部分位数 域的 TailShadowBuffer：读写分离双缓冲。</summary>
class TailShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit TailShadowBuffer(SizeType capacity = 90u) noexcept
        : capacity_(capacity < 90u ? capacity : 90u) {}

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
/// <summary>尾部分位数 域的 TailChunkSplitter：定长分块与余量处理。</summary>
class TailChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit TailChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 90u) { return chunks; }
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
/// <summary>尾部分位数 域的 TailHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class TailHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    TailHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 90u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 90u) { return false; }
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
        return index < 90u ? leaves_[index] : 0u;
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
    UInt64 leaves_[90] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[90 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 286：Pump · 泵送漏桶
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0286
{
/// <summary>泵送漏桶 域的 PumpBatchAggregator：按条数预算聚批。</summary>
class PumpBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit PumpBatchAggregator(SizeType batchSize = 58u) noexcept
        : batchSize_(batchSize < 58u ? batchSize : 58u) {}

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
/// <summary>泵送漏桶 域的 PumpDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class PumpDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit PumpDedupWindow(SizeType capacity = 58u) noexcept
        : capacity_(capacity < 58u ? capacity : 58u) {}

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
        std::vector<Int64>(static_cast<SizeType>(58u < 4096u ? 58u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(58u < 4096u ? 58u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>泵送漏桶 域的 PumpPercentileTracker：定宽直方图近似分位数。</summary>
class PumpPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 58)。</summary>
    PumpPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 58; }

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
        if (normalized >= static_cast<UInt64>(58))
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
        for (SizeType i = 0; i < static_cast<SizeType>(58); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(58) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(58) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(58); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[58] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>泵送漏桶 域的 PumpLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class PumpLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（58 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    PumpLeakyBucket(SizeType capacity = 58u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 58u ? capacity : 58u)),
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
/// <summary>泵送漏桶 域的 PumpWeightedRoundRobin：加权轮询选择器。</summary>
class PumpWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    PumpWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 58u) { return false; }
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
/// <summary>泵送漏桶 域的 PumpRingJournal：带序号的环形追加日志。</summary>
class PumpRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit PumpRingJournal(SizeType capacity = 58u) noexcept
        : capacity_(capacity < 58u ? capacity : 58u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(58u < 4096u ? 58u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>泵送漏桶 域的 PumpDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class PumpDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    PumpDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 58）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 58u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 58u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>泵送漏桶 域的 PumpBitPacker：定宽位打包与解包。</summary>
class PumpBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    PumpBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 58u; }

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
        if (bits == 0 || bits > 32 || values.size() > 58u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 58u) { return false; }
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
/// <summary>泵送漏桶 域的 PumpRunLengthCodec：字节游程编码与解码。</summary>
class PumpRunLengthCodec final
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
    PumpRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 58u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 58u) { return false; }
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
        return output.size() <= 58u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>泵送漏桶 域的 PumpTopKSelector：有界 Top-K 大顶堆。</summary>
class PumpTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 58）。</param>
    explicit PumpTopKSelector(SizeType k = 8) noexcept
        : k_(k < 58u ? k : 58u) {}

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
/// <summary>泵送漏桶 域的 PumpMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class PumpMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    PumpMovingVariance() noexcept = default;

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
    void Merge(const PumpMovingVariance& other)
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
/// <summary>泵送漏桶 域的 PumpExponentialSmoother：指数加权滑动平均。</summary>
class PumpExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit PumpExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 58 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 58u; }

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
/// <summary>泵送漏桶 域的 PumpHistogramBuckets：等距分桶直方图。</summary>
class PumpHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    PumpHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(58))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(58);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 58u; }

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
        if (index >= 58u) { index = 58u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 58u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 58u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 58u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[58] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>泵送漏桶 域的 PumpUniqueCounter：基于指纹表的近似去重计数。</summary>
class PumpUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 58）。</param>
    explicit PumpUniqueCounter(SizeType capacity = 58u) noexcept
        : capacity_(capacity < 58u ? capacity : 58u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(58u < 4096u ? 58u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(58u < 4096u ? 58u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>泵送漏桶 域的 PumpLeaseManager：时间片租约授予与回收。</summary>
class PumpLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 58）。</param>
    explicit PumpLeaseManager(SizeType maxActive = 58u) noexcept
        : maxActive_(maxActive < 58u ? maxActive : 58u) {}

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
/// <summary>泵送漏桶 域的 PumpQuotaTracker：周期配额窗口。</summary>
class PumpQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    PumpQuotaTracker(Int64 quota = 58, Int64 windowTicks = 100) noexcept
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
/// <summary>泵送漏桶 域的 PumpPriorityDeduper：按优先级保留的去重表。</summary>
class PumpPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit PumpPriorityDeduper(SizeType capacity = 58u) noexcept
        : capacity_(capacity < 58u ? capacity : 58u) {}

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
/// <summary>泵送漏桶 域的 PumpShadowBuffer：读写分离双缓冲。</summary>
class PumpShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit PumpShadowBuffer(SizeType capacity = 58u) noexcept
        : capacity_(capacity < 58u ? capacity : 58u) {}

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
/// <summary>泵送漏桶 域的 PumpChunkSplitter：定长分块与余量处理。</summary>
class PumpChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit PumpChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 58u) { return chunks; }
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
/// <summary>泵送漏桶 域的 PumpHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class PumpHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    PumpHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 58u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 58u) { return false; }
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
        return index < 58u ? leaves_[index] : 0u;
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
    UInt64 leaves_[58] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[58 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 287：Chooser · 选择器加权
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0287
{
/// <summary>选择器加权 域的 ChooserBatchAggregator：按条数预算聚批。</summary>
class ChooserBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit ChooserBatchAggregator(SizeType batchSize = 86u) noexcept
        : batchSize_(batchSize < 86u ? batchSize : 86u) {}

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
/// <summary>选择器加权 域的 ChooserDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class ChooserDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit ChooserDedupWindow(SizeType capacity = 86u) noexcept
        : capacity_(capacity < 86u ? capacity : 86u) {}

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
        std::vector<Int64>(static_cast<SizeType>(86u < 4096u ? 86u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(86u < 4096u ? 86u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>选择器加权 域的 ChooserPercentileTracker：定宽直方图近似分位数。</summary>
class ChooserPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 86)。</summary>
    ChooserPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 86; }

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
        if (normalized >= static_cast<UInt64>(86))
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
        for (SizeType i = 0; i < static_cast<SizeType>(86); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(86) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(86) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(86); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[86] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>选择器加权 域的 ChooserLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class ChooserLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（86 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    ChooserLeakyBucket(SizeType capacity = 86u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 86u ? capacity : 86u)),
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
/// <summary>选择器加权 域的 ChooserWeightedRoundRobin：加权轮询选择器。</summary>
class ChooserWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    ChooserWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 86u) { return false; }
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
/// <summary>选择器加权 域的 ChooserRingJournal：带序号的环形追加日志。</summary>
class ChooserRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit ChooserRingJournal(SizeType capacity = 86u) noexcept
        : capacity_(capacity < 86u ? capacity : 86u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(86u < 4096u ? 86u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>选择器加权 域的 ChooserDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class ChooserDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    ChooserDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 86）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 86u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 86u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>选择器加权 域的 ChooserBitPacker：定宽位打包与解包。</summary>
class ChooserBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    ChooserBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 86u; }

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
        if (bits == 0 || bits > 32 || values.size() > 86u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 86u) { return false; }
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
/// <summary>选择器加权 域的 ChooserRunLengthCodec：字节游程编码与解码。</summary>
class ChooserRunLengthCodec final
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
    ChooserRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 86u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 86u) { return false; }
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
        return output.size() <= 86u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>选择器加权 域的 ChooserTopKSelector：有界 Top-K 大顶堆。</summary>
class ChooserTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 86）。</param>
    explicit ChooserTopKSelector(SizeType k = 8) noexcept
        : k_(k < 86u ? k : 86u) {}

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
/// <summary>选择器加权 域的 ChooserMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class ChooserMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    ChooserMovingVariance() noexcept = default;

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
    void Merge(const ChooserMovingVariance& other)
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
/// <summary>选择器加权 域的 ChooserExponentialSmoother：指数加权滑动平均。</summary>
class ChooserExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit ChooserExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 86 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 86u; }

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
/// <summary>选择器加权 域的 ChooserHistogramBuckets：等距分桶直方图。</summary>
class ChooserHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    ChooserHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(86))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(86);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 86u; }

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
        if (index >= 86u) { index = 86u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 86u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 86u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 86u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[86] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>选择器加权 域的 ChooserUniqueCounter：基于指纹表的近似去重计数。</summary>
class ChooserUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 86）。</param>
    explicit ChooserUniqueCounter(SizeType capacity = 86u) noexcept
        : capacity_(capacity < 86u ? capacity : 86u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(86u < 4096u ? 86u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(86u < 4096u ? 86u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>选择器加权 域的 ChooserLeaseManager：时间片租约授予与回收。</summary>
class ChooserLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 86）。</param>
    explicit ChooserLeaseManager(SizeType maxActive = 86u) noexcept
        : maxActive_(maxActive < 86u ? maxActive : 86u) {}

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
/// <summary>选择器加权 域的 ChooserQuotaTracker：周期配额窗口。</summary>
class ChooserQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    ChooserQuotaTracker(Int64 quota = 86, Int64 windowTicks = 100) noexcept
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
/// <summary>选择器加权 域的 ChooserPriorityDeduper：按优先级保留的去重表。</summary>
class ChooserPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit ChooserPriorityDeduper(SizeType capacity = 86u) noexcept
        : capacity_(capacity < 86u ? capacity : 86u) {}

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
/// <summary>选择器加权 域的 ChooserShadowBuffer：读写分离双缓冲。</summary>
class ChooserShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit ChooserShadowBuffer(SizeType capacity = 86u) noexcept
        : capacity_(capacity < 86u ? capacity : 86u) {}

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
/// <summary>选择器加权 域的 ChooserChunkSplitter：定长分块与余量处理。</summary>
class ChooserChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit ChooserChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 86u) { return chunks; }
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
/// <summary>选择器加权 域的 ChooserHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class ChooserHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    ChooserHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 86u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 86u) { return false; }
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
        return index < 86u ? leaves_[index] : 0u;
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
    UInt64 leaves_[86] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[86 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 288：EventLog · 事件日志环
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0288
{
/// <summary>事件日志环 域的 EventLogBatchAggregator：按条数预算聚批。</summary>
class EventLogBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit EventLogBatchAggregator(SizeType batchSize = 109u) noexcept
        : batchSize_(batchSize < 109u ? batchSize : 109u) {}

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
/// <summary>事件日志环 域的 EventLogDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class EventLogDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit EventLogDedupWindow(SizeType capacity = 109u) noexcept
        : capacity_(capacity < 109u ? capacity : 109u) {}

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
        std::vector<Int64>(static_cast<SizeType>(109u < 4096u ? 109u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(109u < 4096u ? 109u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>事件日志环 域的 EventLogPercentileTracker：定宽直方图近似分位数。</summary>
class EventLogPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 109)。</summary>
    EventLogPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 109; }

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
        if (normalized >= static_cast<UInt64>(109))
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
        for (SizeType i = 0; i < static_cast<SizeType>(109); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(109) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(109) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(109); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[109] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>事件日志环 域的 EventLogLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class EventLogLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（109 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    EventLogLeakyBucket(SizeType capacity = 109u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 109u ? capacity : 109u)),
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
/// <summary>事件日志环 域的 EventLogWeightedRoundRobin：加权轮询选择器。</summary>
class EventLogWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    EventLogWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 109u) { return false; }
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
/// <summary>事件日志环 域的 EventLogRingJournal：带序号的环形追加日志。</summary>
class EventLogRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit EventLogRingJournal(SizeType capacity = 109u) noexcept
        : capacity_(capacity < 109u ? capacity : 109u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(109u < 4096u ? 109u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>事件日志环 域的 EventLogDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class EventLogDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    EventLogDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 109）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 109u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 109u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>事件日志环 域的 EventLogBitPacker：定宽位打包与解包。</summary>
class EventLogBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    EventLogBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 109u; }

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
        if (bits == 0 || bits > 32 || values.size() > 109u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 109u) { return false; }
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
/// <summary>事件日志环 域的 EventLogRunLengthCodec：字节游程编码与解码。</summary>
class EventLogRunLengthCodec final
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
    EventLogRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 109u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 109u) { return false; }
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
        return output.size() <= 109u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>事件日志环 域的 EventLogTopKSelector：有界 Top-K 大顶堆。</summary>
class EventLogTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 109）。</param>
    explicit EventLogTopKSelector(SizeType k = 8) noexcept
        : k_(k < 109u ? k : 109u) {}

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
/// <summary>事件日志环 域的 EventLogMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class EventLogMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    EventLogMovingVariance() noexcept = default;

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
    void Merge(const EventLogMovingVariance& other)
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
/// <summary>事件日志环 域的 EventLogExponentialSmoother：指数加权滑动平均。</summary>
class EventLogExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit EventLogExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 109 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 109u; }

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
/// <summary>事件日志环 域的 EventLogHistogramBuckets：等距分桶直方图。</summary>
class EventLogHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    EventLogHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(109))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(109);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 109u; }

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
        if (index >= 109u) { index = 109u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 109u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 109u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 109u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[109] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>事件日志环 域的 EventLogUniqueCounter：基于指纹表的近似去重计数。</summary>
class EventLogUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 109）。</param>
    explicit EventLogUniqueCounter(SizeType capacity = 109u) noexcept
        : capacity_(capacity < 109u ? capacity : 109u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(109u < 4096u ? 109u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(109u < 4096u ? 109u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>事件日志环 域的 EventLogLeaseManager：时间片租约授予与回收。</summary>
class EventLogLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 109）。</param>
    explicit EventLogLeaseManager(SizeType maxActive = 109u) noexcept
        : maxActive_(maxActive < 109u ? maxActive : 109u) {}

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
/// <summary>事件日志环 域的 EventLogQuotaTracker：周期配额窗口。</summary>
class EventLogQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    EventLogQuotaTracker(Int64 quota = 109, Int64 windowTicks = 100) noexcept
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
/// <summary>事件日志环 域的 EventLogPriorityDeduper：按优先级保留的去重表。</summary>
class EventLogPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit EventLogPriorityDeduper(SizeType capacity = 109u) noexcept
        : capacity_(capacity < 109u ? capacity : 109u) {}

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
/// <summary>事件日志环 域的 EventLogShadowBuffer：读写分离双缓冲。</summary>
class EventLogShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit EventLogShadowBuffer(SizeType capacity = 109u) noexcept
        : capacity_(capacity < 109u ? capacity : 109u) {}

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
/// <summary>事件日志环 域的 EventLogChunkSplitter：定长分块与余量处理。</summary>
class EventLogChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit EventLogChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 109u) { return chunks; }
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
/// <summary>事件日志环 域的 EventLogHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class EventLogHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    EventLogHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 109u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 109u) { return false; }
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
        return index < 109u ? leaves_[index] : 0u;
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
    UInt64 leaves_[109] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[109 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 289：Wave · 波形差分
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0289
{
/// <summary>波形差分 域的 WaveBatchAggregator：按条数预算聚批。</summary>
class WaveBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit WaveBatchAggregator(SizeType batchSize = 127u) noexcept
        : batchSize_(batchSize < 127u ? batchSize : 127u) {}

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
/// <summary>波形差分 域的 WaveDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class WaveDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit WaveDedupWindow(SizeType capacity = 127u) noexcept
        : capacity_(capacity < 127u ? capacity : 127u) {}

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
        std::vector<Int64>(static_cast<SizeType>(127u < 4096u ? 127u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(127u < 4096u ? 127u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>波形差分 域的 WavePercentileTracker：定宽直方图近似分位数。</summary>
class WavePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 127)。</summary>
    WavePercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 127; }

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
        if (normalized >= static_cast<UInt64>(127))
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
        for (SizeType i = 0; i < static_cast<SizeType>(127); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(127) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(127) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(127); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[127] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>波形差分 域的 WaveLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class WaveLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（127 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    WaveLeakyBucket(SizeType capacity = 127u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 127u ? capacity : 127u)),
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
/// <summary>波形差分 域的 WaveWeightedRoundRobin：加权轮询选择器。</summary>
class WaveWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    WaveWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 127u) { return false; }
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
/// <summary>波形差分 域的 WaveRingJournal：带序号的环形追加日志。</summary>
class WaveRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit WaveRingJournal(SizeType capacity = 127u) noexcept
        : capacity_(capacity < 127u ? capacity : 127u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(127u < 4096u ? 127u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>波形差分 域的 WaveDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class WaveDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    WaveDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 127）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 127u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 127u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>波形差分 域的 WaveBitPacker：定宽位打包与解包。</summary>
class WaveBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    WaveBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 127u; }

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
        if (bits == 0 || bits > 32 || values.size() > 127u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 127u) { return false; }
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
/// <summary>波形差分 域的 WaveRunLengthCodec：字节游程编码与解码。</summary>
class WaveRunLengthCodec final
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
    WaveRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 127u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 127u) { return false; }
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
        return output.size() <= 127u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>波形差分 域的 WaveTopKSelector：有界 Top-K 大顶堆。</summary>
class WaveTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 127）。</param>
    explicit WaveTopKSelector(SizeType k = 8) noexcept
        : k_(k < 127u ? k : 127u) {}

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
/// <summary>波形差分 域的 WaveMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class WaveMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    WaveMovingVariance() noexcept = default;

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
    void Merge(const WaveMovingVariance& other)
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
/// <summary>波形差分 域的 WaveExponentialSmoother：指数加权滑动平均。</summary>
class WaveExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit WaveExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 127 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 127u; }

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
/// <summary>波形差分 域的 WaveHistogramBuckets：等距分桶直方图。</summary>
class WaveHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    WaveHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(127))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(127);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 127u; }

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
        if (index >= 127u) { index = 127u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 127u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 127u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 127u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[127] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>波形差分 域的 WaveUniqueCounter：基于指纹表的近似去重计数。</summary>
class WaveUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 127）。</param>
    explicit WaveUniqueCounter(SizeType capacity = 127u) noexcept
        : capacity_(capacity < 127u ? capacity : 127u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(127u < 4096u ? 127u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(127u < 4096u ? 127u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>波形差分 域的 WaveLeaseManager：时间片租约授予与回收。</summary>
class WaveLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 127）。</param>
    explicit WaveLeaseManager(SizeType maxActive = 127u) noexcept
        : maxActive_(maxActive < 127u ? maxActive : 127u) {}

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
/// <summary>波形差分 域的 WaveQuotaTracker：周期配额窗口。</summary>
class WaveQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    WaveQuotaTracker(Int64 quota = 127, Int64 windowTicks = 100) noexcept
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
/// <summary>波形差分 域的 WavePriorityDeduper：按优先级保留的去重表。</summary>
class WavePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit WavePriorityDeduper(SizeType capacity = 127u) noexcept
        : capacity_(capacity < 127u ? capacity : 127u) {}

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
/// <summary>波形差分 域的 WaveShadowBuffer：读写分离双缓冲。</summary>
class WaveShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit WaveShadowBuffer(SizeType capacity = 127u) noexcept
        : capacity_(capacity < 127u ? capacity : 127u) {}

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
/// <summary>波形差分 域的 WaveChunkSplitter：定长分块与余量处理。</summary>
class WaveChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit WaveChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 127u) { return chunks; }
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
/// <summary>波形差分 域的 WaveHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class WaveHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    WaveHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 127u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 127u) { return false; }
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
        return index < 127u ? leaves_[index] : 0u;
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
    UInt64 leaves_[127] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[127 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 290：Tile · 瓦片位打包
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0290
{
/// <summary>瓦片位打包 域的 TileBatchAggregator：按条数预算聚批。</summary>
class TileBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit TileBatchAggregator(SizeType batchSize = 23u) noexcept
        : batchSize_(batchSize < 23u ? batchSize : 23u) {}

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
/// <summary>瓦片位打包 域的 TileDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class TileDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit TileDedupWindow(SizeType capacity = 23u) noexcept
        : capacity_(capacity < 23u ? capacity : 23u) {}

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
        std::vector<Int64>(static_cast<SizeType>(23u < 4096u ? 23u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(23u < 4096u ? 23u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>瓦片位打包 域的 TilePercentileTracker：定宽直方图近似分位数。</summary>
class TilePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 23)。</summary>
    TilePercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 23; }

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
        if (normalized >= static_cast<UInt64>(23))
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
        for (SizeType i = 0; i < static_cast<SizeType>(23); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(23) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(23) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(23); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[23] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>瓦片位打包 域的 TileLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class TileLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（23 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    TileLeakyBucket(SizeType capacity = 23u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 23u ? capacity : 23u)),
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
/// <summary>瓦片位打包 域的 TileWeightedRoundRobin：加权轮询选择器。</summary>
class TileWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    TileWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 23u) { return false; }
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
/// <summary>瓦片位打包 域的 TileRingJournal：带序号的环形追加日志。</summary>
class TileRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit TileRingJournal(SizeType capacity = 23u) noexcept
        : capacity_(capacity < 23u ? capacity : 23u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(23u < 4096u ? 23u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>瓦片位打包 域的 TileDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class TileDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    TileDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 23）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 23u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 23u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>瓦片位打包 域的 TileBitPacker：定宽位打包与解包。</summary>
class TileBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    TileBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 23u; }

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
        if (bits == 0 || bits > 32 || values.size() > 23u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 23u) { return false; }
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
/// <summary>瓦片位打包 域的 TileRunLengthCodec：字节游程编码与解码。</summary>
class TileRunLengthCodec final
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
    TileRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 23u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 23u) { return false; }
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
        return output.size() <= 23u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>瓦片位打包 域的 TileTopKSelector：有界 Top-K 大顶堆。</summary>
class TileTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 23）。</param>
    explicit TileTopKSelector(SizeType k = 8) noexcept
        : k_(k < 23u ? k : 23u) {}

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
/// <summary>瓦片位打包 域的 TileMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class TileMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    TileMovingVariance() noexcept = default;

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
    void Merge(const TileMovingVariance& other)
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
/// <summary>瓦片位打包 域的 TileExponentialSmoother：指数加权滑动平均。</summary>
class TileExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit TileExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 23 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 23u; }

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
/// <summary>瓦片位打包 域的 TileHistogramBuckets：等距分桶直方图。</summary>
class TileHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    TileHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(23))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(23);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 23u; }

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
        if (index >= 23u) { index = 23u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 23u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 23u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 23u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[23] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>瓦片位打包 域的 TileUniqueCounter：基于指纹表的近似去重计数。</summary>
class TileUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 23）。</param>
    explicit TileUniqueCounter(SizeType capacity = 23u) noexcept
        : capacity_(capacity < 23u ? capacity : 23u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(23u < 4096u ? 23u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(23u < 4096u ? 23u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>瓦片位打包 域的 TileLeaseManager：时间片租约授予与回收。</summary>
class TileLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 23）。</param>
    explicit TileLeaseManager(SizeType maxActive = 23u) noexcept
        : maxActive_(maxActive < 23u ? maxActive : 23u) {}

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
/// <summary>瓦片位打包 域的 TileQuotaTracker：周期配额窗口。</summary>
class TileQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    TileQuotaTracker(Int64 quota = 23, Int64 windowTicks = 100) noexcept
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
/// <summary>瓦片位打包 域的 TilePriorityDeduper：按优先级保留的去重表。</summary>
class TilePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit TilePriorityDeduper(SizeType capacity = 23u) noexcept
        : capacity_(capacity < 23u ? capacity : 23u) {}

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
/// <summary>瓦片位打包 域的 TileShadowBuffer：读写分离双缓冲。</summary>
class TileShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit TileShadowBuffer(SizeType capacity = 23u) noexcept
        : capacity_(capacity < 23u ? capacity : 23u) {}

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
/// <summary>瓦片位打包 域的 TileChunkSplitter：定长分块与余量处理。</summary>
class TileChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit TileChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 23u) { return chunks; }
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
/// <summary>瓦片位打包 域的 TileHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class TileHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    TileHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 23u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 23u) { return false; }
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
        return index < 23u ? leaves_[index] : 0u;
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
    UInt64 leaves_[23] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[23 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

