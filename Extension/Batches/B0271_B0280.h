#pragma once
// Extension/Batches/B0271_B0280.h
// 第二轮批次 271..280，每批 20 个扩展类型，合计 200 个类型。
// 由 Bridge/Tools/gen_extension100.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 271：Comic · 漫画游程压缩
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0271
{
/// <summary>漫画游程压缩 域的 ComicBatchAggregator：按条数预算聚批。</summary>
class ComicBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit ComicBatchAggregator(SizeType batchSize = 112u) noexcept
        : batchSize_(batchSize < 112u ? batchSize : 112u) {}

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
/// <summary>漫画游程压缩 域的 ComicDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class ComicDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit ComicDedupWindow(SizeType capacity = 112u) noexcept
        : capacity_(capacity < 112u ? capacity : 112u) {}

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
        std::vector<Int64>(static_cast<SizeType>(112u < 4096u ? 112u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(112u < 4096u ? 112u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>漫画游程压缩 域的 ComicPercentileTracker：定宽直方图近似分位数。</summary>
class ComicPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 112)。</summary>
    ComicPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 112; }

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
        if (normalized >= static_cast<UInt64>(112))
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
        for (SizeType i = 0; i < static_cast<SizeType>(112); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(112) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(112) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(112); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[112] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>漫画游程压缩 域的 ComicLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class ComicLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（112 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    ComicLeakyBucket(SizeType capacity = 112u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 112u ? capacity : 112u)),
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
/// <summary>漫画游程压缩 域的 ComicWeightedRoundRobin：加权轮询选择器。</summary>
class ComicWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    ComicWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 112u) { return false; }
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
/// <summary>漫画游程压缩 域的 ComicRingJournal：带序号的环形追加日志。</summary>
class ComicRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit ComicRingJournal(SizeType capacity = 112u) noexcept
        : capacity_(capacity < 112u ? capacity : 112u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(112u < 4096u ? 112u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>漫画游程压缩 域的 ComicDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class ComicDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    ComicDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 112）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 112u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 112u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>漫画游程压缩 域的 ComicBitPacker：定宽位打包与解包。</summary>
class ComicBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    ComicBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 112u; }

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
        if (bits == 0 || bits > 32 || values.size() > 112u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 112u) { return false; }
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
/// <summary>漫画游程压缩 域的 ComicRunLengthCodec：字节游程编码与解码。</summary>
class ComicRunLengthCodec final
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
    ComicRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 112u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 112u) { return false; }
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
        return output.size() <= 112u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>漫画游程压缩 域的 ComicTopKSelector：有界 Top-K 大顶堆。</summary>
class ComicTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 112）。</param>
    explicit ComicTopKSelector(SizeType k = 8) noexcept
        : k_(k < 112u ? k : 112u) {}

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
/// <summary>漫画游程压缩 域的 ComicMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class ComicMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    ComicMovingVariance() noexcept = default;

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
    void Merge(const ComicMovingVariance& other)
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
/// <summary>漫画游程压缩 域的 ComicExponentialSmoother：指数加权滑动平均。</summary>
class ComicExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit ComicExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 112 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 112u; }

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
/// <summary>漫画游程压缩 域的 ComicHistogramBuckets：等距分桶直方图。</summary>
class ComicHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    ComicHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(112))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(112);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 112u; }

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
        if (index >= 112u) { index = 112u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 112u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 112u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 112u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[112] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>漫画游程压缩 域的 ComicUniqueCounter：基于指纹表的近似去重计数。</summary>
class ComicUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 112）。</param>
    explicit ComicUniqueCounter(SizeType capacity = 112u) noexcept
        : capacity_(capacity < 112u ? capacity : 112u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(112u < 4096u ? 112u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(112u < 4096u ? 112u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>漫画游程压缩 域的 ComicLeaseManager：时间片租约授予与回收。</summary>
class ComicLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 112）。</param>
    explicit ComicLeaseManager(SizeType maxActive = 112u) noexcept
        : maxActive_(maxActive < 112u ? maxActive : 112u) {}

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
/// <summary>漫画游程压缩 域的 ComicQuotaTracker：周期配额窗口。</summary>
class ComicQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    ComicQuotaTracker(Int64 quota = 112, Int64 windowTicks = 100) noexcept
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
/// <summary>漫画游程压缩 域的 ComicPriorityDeduper：按优先级保留的去重表。</summary>
class ComicPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit ComicPriorityDeduper(SizeType capacity = 112u) noexcept
        : capacity_(capacity < 112u ? capacity : 112u) {}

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
/// <summary>漫画游程压缩 域的 ComicShadowBuffer：读写分离双缓冲。</summary>
class ComicShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit ComicShadowBuffer(SizeType capacity = 112u) noexcept
        : capacity_(capacity < 112u ? capacity : 112u) {}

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
/// <summary>漫画游程压缩 域的 ComicChunkSplitter：定长分块与余量处理。</summary>
class ComicChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit ComicChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 112u) { return chunks; }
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
/// <summary>漫画游程压缩 域的 ComicHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class ComicHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    ComicHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 112u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 112u) { return false; }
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
        return index < 112u ? leaves_[index] : 0u;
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
    UInt64 leaves_[112] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[112 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 272：Race · 竞速 Top-K
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0272
{
/// <summary>竞速 Top-K 域的 RaceBatchAggregator：按条数预算聚批。</summary>
class RaceBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit RaceBatchAggregator(SizeType batchSize = 125u) noexcept
        : batchSize_(batchSize < 125u ? batchSize : 125u) {}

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
/// <summary>竞速 Top-K 域的 RaceDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class RaceDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit RaceDedupWindow(SizeType capacity = 125u) noexcept
        : capacity_(capacity < 125u ? capacity : 125u) {}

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
        std::vector<Int64>(static_cast<SizeType>(125u < 4096u ? 125u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(125u < 4096u ? 125u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>竞速 Top-K 域的 RacePercentileTracker：定宽直方图近似分位数。</summary>
class RacePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 125)。</summary>
    RacePercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 125; }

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
        if (normalized >= static_cast<UInt64>(125))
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
        for (SizeType i = 0; i < static_cast<SizeType>(125); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(125) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(125) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(125); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[125] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>竞速 Top-K 域的 RaceLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class RaceLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（125 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    RaceLeakyBucket(SizeType capacity = 125u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 125u ? capacity : 125u)),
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
/// <summary>竞速 Top-K 域的 RaceWeightedRoundRobin：加权轮询选择器。</summary>
class RaceWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    RaceWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 125u) { return false; }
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
/// <summary>竞速 Top-K 域的 RaceRingJournal：带序号的环形追加日志。</summary>
class RaceRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit RaceRingJournal(SizeType capacity = 125u) noexcept
        : capacity_(capacity < 125u ? capacity : 125u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(125u < 4096u ? 125u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>竞速 Top-K 域的 RaceDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class RaceDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    RaceDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 125）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 125u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 125u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>竞速 Top-K 域的 RaceBitPacker：定宽位打包与解包。</summary>
class RaceBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    RaceBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 125u; }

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
        if (bits == 0 || bits > 32 || values.size() > 125u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 125u) { return false; }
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
/// <summary>竞速 Top-K 域的 RaceRunLengthCodec：字节游程编码与解码。</summary>
class RaceRunLengthCodec final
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
    RaceRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 125u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 125u) { return false; }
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
        return output.size() <= 125u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>竞速 Top-K 域的 RaceTopKSelector：有界 Top-K 大顶堆。</summary>
class RaceTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 125）。</param>
    explicit RaceTopKSelector(SizeType k = 8) noexcept
        : k_(k < 125u ? k : 125u) {}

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
/// <summary>竞速 Top-K 域的 RaceMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class RaceMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    RaceMovingVariance() noexcept = default;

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
    void Merge(const RaceMovingVariance& other)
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
/// <summary>竞速 Top-K 域的 RaceExponentialSmoother：指数加权滑动平均。</summary>
class RaceExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit RaceExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 125 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 125u; }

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
/// <summary>竞速 Top-K 域的 RaceHistogramBuckets：等距分桶直方图。</summary>
class RaceHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    RaceHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(125))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(125);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 125u; }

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
        if (index >= 125u) { index = 125u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 125u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 125u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 125u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[125] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>竞速 Top-K 域的 RaceUniqueCounter：基于指纹表的近似去重计数。</summary>
class RaceUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 125）。</param>
    explicit RaceUniqueCounter(SizeType capacity = 125u) noexcept
        : capacity_(capacity < 125u ? capacity : 125u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(125u < 4096u ? 125u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(125u < 4096u ? 125u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>竞速 Top-K 域的 RaceLeaseManager：时间片租约授予与回收。</summary>
class RaceLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 125）。</param>
    explicit RaceLeaseManager(SizeType maxActive = 125u) noexcept
        : maxActive_(maxActive < 125u ? maxActive : 125u) {}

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
/// <summary>竞速 Top-K 域的 RaceQuotaTracker：周期配额窗口。</summary>
class RaceQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    RaceQuotaTracker(Int64 quota = 125, Int64 windowTicks = 100) noexcept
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
/// <summary>竞速 Top-K 域的 RacePriorityDeduper：按优先级保留的去重表。</summary>
class RacePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit RacePriorityDeduper(SizeType capacity = 125u) noexcept
        : capacity_(capacity < 125u ? capacity : 125u) {}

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
/// <summary>竞速 Top-K 域的 RaceShadowBuffer：读写分离双缓冲。</summary>
class RaceShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit RaceShadowBuffer(SizeType capacity = 125u) noexcept
        : capacity_(capacity < 125u ? capacity : 125u) {}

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
/// <summary>竞速 Top-K 域的 RaceChunkSplitter：定长分块与余量处理。</summary>
class RaceChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit RaceChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 125u) { return chunks; }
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
/// <summary>竞速 Top-K 域的 RaceHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class RaceHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    RaceHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 125u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 125u) { return false; }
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
        return index < 125u ? leaves_[index] : 0u;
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
    UInt64 leaves_[125] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[125 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 273：Quality · 质量方差
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0273
{
/// <summary>质量方差 域的 QualityBatchAggregator：按条数预算聚批。</summary>
class QualityBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit QualityBatchAggregator(SizeType batchSize = 36u) noexcept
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
/// <summary>质量方差 域的 QualityDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class QualityDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit QualityDedupWindow(SizeType capacity = 36u) noexcept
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
/// <summary>质量方差 域的 QualityPercentileTracker：定宽直方图近似分位数。</summary>
class QualityPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 36)。</summary>
    QualityPercentileTracker() noexcept = default;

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
/// <summary>质量方差 域的 QualityLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class QualityLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（36 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    QualityLeakyBucket(SizeType capacity = 36u, Int64 leakPerTick = 1)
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
/// <summary>质量方差 域的 QualityWeightedRoundRobin：加权轮询选择器。</summary>
class QualityWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    QualityWeightedRoundRobin() noexcept = default;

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
/// <summary>质量方差 域的 QualityRingJournal：带序号的环形追加日志。</summary>
class QualityRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit QualityRingJournal(SizeType capacity = 36u) noexcept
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
/// <summary>质量方差 域的 QualityDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class QualityDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    QualityDeltaEncoder() noexcept = default;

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
/// <summary>质量方差 域的 QualityBitPacker：定宽位打包与解包。</summary>
class QualityBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    QualityBitPacker() noexcept = default;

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
/// <summary>质量方差 域的 QualityRunLengthCodec：字节游程编码与解码。</summary>
class QualityRunLengthCodec final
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
    QualityRunLengthCodec() noexcept = default;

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
/// <summary>质量方差 域的 QualityTopKSelector：有界 Top-K 大顶堆。</summary>
class QualityTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 36）。</param>
    explicit QualityTopKSelector(SizeType k = 8) noexcept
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
/// <summary>质量方差 域的 QualityMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class QualityMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    QualityMovingVariance() noexcept = default;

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
    void Merge(const QualityMovingVariance& other)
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
/// <summary>质量方差 域的 QualityExponentialSmoother：指数加权滑动平均。</summary>
class QualityExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit QualityExponentialSmoother(Float64 alpha = 0.5) noexcept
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
/// <summary>质量方差 域的 QualityHistogramBuckets：等距分桶直方图。</summary>
class QualityHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    QualityHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(36))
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
/// <summary>质量方差 域的 QualityUniqueCounter：基于指纹表的近似去重计数。</summary>
class QualityUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 36）。</param>
    explicit QualityUniqueCounter(SizeType capacity = 36u) noexcept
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
/// <summary>质量方差 域的 QualityLeaseManager：时间片租约授予与回收。</summary>
class QualityLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 36）。</param>
    explicit QualityLeaseManager(SizeType maxActive = 36u) noexcept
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
/// <summary>质量方差 域的 QualityQuotaTracker：周期配额窗口。</summary>
class QualityQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    QualityQuotaTracker(Int64 quota = 36, Int64 windowTicks = 100) noexcept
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
/// <summary>质量方差 域的 QualityPriorityDeduper：按优先级保留的去重表。</summary>
class QualityPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit QualityPriorityDeduper(SizeType capacity = 36u) noexcept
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
/// <summary>质量方差 域的 QualityShadowBuffer：读写分离双缓冲。</summary>
class QualityShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit QualityShadowBuffer(SizeType capacity = 36u) noexcept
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
/// <summary>质量方差 域的 QualityChunkSplitter：定长分块与余量处理。</summary>
class QualityChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit QualityChunkSplitter(SizeType chunkSize = 16) noexcept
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
/// <summary>质量方差 域的 QualityHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class QualityHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    QualityHashTree() noexcept = default;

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
// 批次 274：Forecast · 预测平滑
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0274
{
/// <summary>预测平滑 域的 ForecastBatchAggregator：按条数预算聚批。</summary>
class ForecastBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit ForecastBatchAggregator(SizeType batchSize = 34u) noexcept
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
/// <summary>预测平滑 域的 ForecastDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class ForecastDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit ForecastDedupWindow(SizeType capacity = 34u) noexcept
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
/// <summary>预测平滑 域的 ForecastPercentileTracker：定宽直方图近似分位数。</summary>
class ForecastPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 34)。</summary>
    ForecastPercentileTracker() noexcept = default;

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
/// <summary>预测平滑 域的 ForecastLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class ForecastLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（34 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    ForecastLeakyBucket(SizeType capacity = 34u, Int64 leakPerTick = 1)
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
/// <summary>预测平滑 域的 ForecastWeightedRoundRobin：加权轮询选择器。</summary>
class ForecastWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    ForecastWeightedRoundRobin() noexcept = default;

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
/// <summary>预测平滑 域的 ForecastRingJournal：带序号的环形追加日志。</summary>
class ForecastRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit ForecastRingJournal(SizeType capacity = 34u) noexcept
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
/// <summary>预测平滑 域的 ForecastDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class ForecastDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    ForecastDeltaEncoder() noexcept = default;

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
/// <summary>预测平滑 域的 ForecastBitPacker：定宽位打包与解包。</summary>
class ForecastBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    ForecastBitPacker() noexcept = default;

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
/// <summary>预测平滑 域的 ForecastRunLengthCodec：字节游程编码与解码。</summary>
class ForecastRunLengthCodec final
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
    ForecastRunLengthCodec() noexcept = default;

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
/// <summary>预测平滑 域的 ForecastTopKSelector：有界 Top-K 大顶堆。</summary>
class ForecastTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 34）。</param>
    explicit ForecastTopKSelector(SizeType k = 8) noexcept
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
/// <summary>预测平滑 域的 ForecastMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class ForecastMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    ForecastMovingVariance() noexcept = default;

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
    void Merge(const ForecastMovingVariance& other)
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
/// <summary>预测平滑 域的 ForecastExponentialSmoother：指数加权滑动平均。</summary>
class ForecastExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit ForecastExponentialSmoother(Float64 alpha = 0.5) noexcept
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
/// <summary>预测平滑 域的 ForecastHistogramBuckets：等距分桶直方图。</summary>
class ForecastHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    ForecastHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(34))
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
/// <summary>预测平滑 域的 ForecastUniqueCounter：基于指纹表的近似去重计数。</summary>
class ForecastUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 34）。</param>
    explicit ForecastUniqueCounter(SizeType capacity = 34u) noexcept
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
/// <summary>预测平滑 域的 ForecastLeaseManager：时间片租约授予与回收。</summary>
class ForecastLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 34）。</param>
    explicit ForecastLeaseManager(SizeType maxActive = 34u) noexcept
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
/// <summary>预测平滑 域的 ForecastQuotaTracker：周期配额窗口。</summary>
class ForecastQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    ForecastQuotaTracker(Int64 quota = 34, Int64 windowTicks = 100) noexcept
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
/// <summary>预测平滑 域的 ForecastPriorityDeduper：按优先级保留的去重表。</summary>
class ForecastPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit ForecastPriorityDeduper(SizeType capacity = 34u) noexcept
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
/// <summary>预测平滑 域的 ForecastShadowBuffer：读写分离双缓冲。</summary>
class ForecastShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit ForecastShadowBuffer(SizeType capacity = 34u) noexcept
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
/// <summary>预测平滑 域的 ForecastChunkSplitter：定长分块与余量处理。</summary>
class ForecastChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit ForecastChunkSplitter(SizeType chunkSize = 16) noexcept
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
/// <summary>预测平滑 域的 ForecastHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class ForecastHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    ForecastHashTree() noexcept = default;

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
// 批次 275：Bucketer · 分桶统计
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0275
{
/// <summary>分桶统计 域的 BucketerBatchAggregator：按条数预算聚批。</summary>
class BucketerBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit BucketerBatchAggregator(SizeType batchSize = 47u) noexcept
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
/// <summary>分桶统计 域的 BucketerDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class BucketerDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit BucketerDedupWindow(SizeType capacity = 47u) noexcept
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
/// <summary>分桶统计 域的 BucketerPercentileTracker：定宽直方图近似分位数。</summary>
class BucketerPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 47)。</summary>
    BucketerPercentileTracker() noexcept = default;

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
/// <summary>分桶统计 域的 BucketerLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class BucketerLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（47 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    BucketerLeakyBucket(SizeType capacity = 47u, Int64 leakPerTick = 1)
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
/// <summary>分桶统计 域的 BucketerWeightedRoundRobin：加权轮询选择器。</summary>
class BucketerWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    BucketerWeightedRoundRobin() noexcept = default;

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
/// <summary>分桶统计 域的 BucketerRingJournal：带序号的环形追加日志。</summary>
class BucketerRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit BucketerRingJournal(SizeType capacity = 47u) noexcept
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
/// <summary>分桶统计 域的 BucketerDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class BucketerDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    BucketerDeltaEncoder() noexcept = default;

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
/// <summary>分桶统计 域的 BucketerBitPacker：定宽位打包与解包。</summary>
class BucketerBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    BucketerBitPacker() noexcept = default;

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
/// <summary>分桶统计 域的 BucketerRunLengthCodec：字节游程编码与解码。</summary>
class BucketerRunLengthCodec final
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
    BucketerRunLengthCodec() noexcept = default;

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
/// <summary>分桶统计 域的 BucketerTopKSelector：有界 Top-K 大顶堆。</summary>
class BucketerTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 47）。</param>
    explicit BucketerTopKSelector(SizeType k = 8) noexcept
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
/// <summary>分桶统计 域的 BucketerMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class BucketerMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    BucketerMovingVariance() noexcept = default;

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
    void Merge(const BucketerMovingVariance& other)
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
/// <summary>分桶统计 域的 BucketerExponentialSmoother：指数加权滑动平均。</summary>
class BucketerExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit BucketerExponentialSmoother(Float64 alpha = 0.5) noexcept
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
/// <summary>分桶统计 域的 BucketerHistogramBuckets：等距分桶直方图。</summary>
class BucketerHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    BucketerHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(47))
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
/// <summary>分桶统计 域的 BucketerUniqueCounter：基于指纹表的近似去重计数。</summary>
class BucketerUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 47）。</param>
    explicit BucketerUniqueCounter(SizeType capacity = 47u) noexcept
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
/// <summary>分桶统计 域的 BucketerLeaseManager：时间片租约授予与回收。</summary>
class BucketerLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 47）。</param>
    explicit BucketerLeaseManager(SizeType maxActive = 47u) noexcept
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
/// <summary>分桶统计 域的 BucketerQuotaTracker：周期配额窗口。</summary>
class BucketerQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    BucketerQuotaTracker(Int64 quota = 47, Int64 windowTicks = 100) noexcept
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
/// <summary>分桶统计 域的 BucketerPriorityDeduper：按优先级保留的去重表。</summary>
class BucketerPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit BucketerPriorityDeduper(SizeType capacity = 47u) noexcept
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
/// <summary>分桶统计 域的 BucketerShadowBuffer：读写分离双缓冲。</summary>
class BucketerShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit BucketerShadowBuffer(SizeType capacity = 47u) noexcept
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
/// <summary>分桶统计 域的 BucketerChunkSplitter：定长分块与余量处理。</summary>
class BucketerChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit BucketerChunkSplitter(SizeType chunkSize = 16) noexcept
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
/// <summary>分桶统计 域的 BucketerHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class BucketerHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    BucketerHashTree() noexcept = default;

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
// 批次 276：Clawback · 回收指纹计数
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0276
{
/// <summary>回收指纹计数 域的 ClawbackBatchAggregator：按条数预算聚批。</summary>
class ClawbackBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit ClawbackBatchAggregator(SizeType batchSize = 60u) noexcept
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
/// <summary>回收指纹计数 域的 ClawbackDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class ClawbackDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit ClawbackDedupWindow(SizeType capacity = 60u) noexcept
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
/// <summary>回收指纹计数 域的 ClawbackPercentileTracker：定宽直方图近似分位数。</summary>
class ClawbackPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 60)。</summary>
    ClawbackPercentileTracker() noexcept = default;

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
/// <summary>回收指纹计数 域的 ClawbackLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class ClawbackLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（60 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    ClawbackLeakyBucket(SizeType capacity = 60u, Int64 leakPerTick = 1)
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
/// <summary>回收指纹计数 域的 ClawbackWeightedRoundRobin：加权轮询选择器。</summary>
class ClawbackWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    ClawbackWeightedRoundRobin() noexcept = default;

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
/// <summary>回收指纹计数 域的 ClawbackRingJournal：带序号的环形追加日志。</summary>
class ClawbackRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit ClawbackRingJournal(SizeType capacity = 60u) noexcept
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
/// <summary>回收指纹计数 域的 ClawbackDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class ClawbackDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    ClawbackDeltaEncoder() noexcept = default;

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
/// <summary>回收指纹计数 域的 ClawbackBitPacker：定宽位打包与解包。</summary>
class ClawbackBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    ClawbackBitPacker() noexcept = default;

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
/// <summary>回收指纹计数 域的 ClawbackRunLengthCodec：字节游程编码与解码。</summary>
class ClawbackRunLengthCodec final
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
    ClawbackRunLengthCodec() noexcept = default;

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
/// <summary>回收指纹计数 域的 ClawbackTopKSelector：有界 Top-K 大顶堆。</summary>
class ClawbackTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 60）。</param>
    explicit ClawbackTopKSelector(SizeType k = 8) noexcept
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
/// <summary>回收指纹计数 域的 ClawbackMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class ClawbackMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    ClawbackMovingVariance() noexcept = default;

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
    void Merge(const ClawbackMovingVariance& other)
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
/// <summary>回收指纹计数 域的 ClawbackExponentialSmoother：指数加权滑动平均。</summary>
class ClawbackExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit ClawbackExponentialSmoother(Float64 alpha = 0.5) noexcept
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
/// <summary>回收指纹计数 域的 ClawbackHistogramBuckets：等距分桶直方图。</summary>
class ClawbackHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    ClawbackHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(60))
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
/// <summary>回收指纹计数 域的 ClawbackUniqueCounter：基于指纹表的近似去重计数。</summary>
class ClawbackUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 60）。</param>
    explicit ClawbackUniqueCounter(SizeType capacity = 60u) noexcept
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
/// <summary>回收指纹计数 域的 ClawbackLeaseManager：时间片租约授予与回收。</summary>
class ClawbackLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 60）。</param>
    explicit ClawbackLeaseManager(SizeType maxActive = 60u) noexcept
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
/// <summary>回收指纹计数 域的 ClawbackQuotaTracker：周期配额窗口。</summary>
class ClawbackQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    ClawbackQuotaTracker(Int64 quota = 60, Int64 windowTicks = 100) noexcept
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
/// <summary>回收指纹计数 域的 ClawbackPriorityDeduper：按优先级保留的去重表。</summary>
class ClawbackPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit ClawbackPriorityDeduper(SizeType capacity = 60u) noexcept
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
/// <summary>回收指纹计数 域的 ClawbackShadowBuffer：读写分离双缓冲。</summary>
class ClawbackShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit ClawbackShadowBuffer(SizeType capacity = 60u) noexcept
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
/// <summary>回收指纹计数 域的 ClawbackChunkSplitter：定长分块与余量处理。</summary>
class ClawbackChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit ClawbackChunkSplitter(SizeType chunkSize = 16) noexcept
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
/// <summary>回收指纹计数 域的 ClawbackHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class ClawbackHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    ClawbackHashTree() noexcept = default;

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

// ---------------------------------------------------------------------------
// 批次 277：TicketLease · 工单租约
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0277
{
/// <summary>工单租约 域的 TicketLeaseBatchAggregator：按条数预算聚批。</summary>
class TicketLeaseBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit TicketLeaseBatchAggregator(SizeType batchSize = 93u) noexcept
        : batchSize_(batchSize < 93u ? batchSize : 93u) {}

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
/// <summary>工单租约 域的 TicketLeaseDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class TicketLeaseDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit TicketLeaseDedupWindow(SizeType capacity = 93u) noexcept
        : capacity_(capacity < 93u ? capacity : 93u) {}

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
        std::vector<Int64>(static_cast<SizeType>(93u < 4096u ? 93u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(93u < 4096u ? 93u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>工单租约 域的 TicketLeasePercentileTracker：定宽直方图近似分位数。</summary>
class TicketLeasePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 93)。</summary>
    TicketLeasePercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 93; }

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
        if (normalized >= static_cast<UInt64>(93))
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
        for (SizeType i = 0; i < static_cast<SizeType>(93); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(93) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(93) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(93); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[93] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>工单租约 域的 TicketLeaseLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class TicketLeaseLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（93 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    TicketLeaseLeakyBucket(SizeType capacity = 93u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 93u ? capacity : 93u)),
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
/// <summary>工单租约 域的 TicketLeaseWeightedRoundRobin：加权轮询选择器。</summary>
class TicketLeaseWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    TicketLeaseWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 93u) { return false; }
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
/// <summary>工单租约 域的 TicketLeaseRingJournal：带序号的环形追加日志。</summary>
class TicketLeaseRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit TicketLeaseRingJournal(SizeType capacity = 93u) noexcept
        : capacity_(capacity < 93u ? capacity : 93u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(93u < 4096u ? 93u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>工单租约 域的 TicketLeaseDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class TicketLeaseDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    TicketLeaseDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 93）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 93u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 93u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>工单租约 域的 TicketLeaseBitPacker：定宽位打包与解包。</summary>
class TicketLeaseBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    TicketLeaseBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 93u; }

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
        if (bits == 0 || bits > 32 || values.size() > 93u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 93u) { return false; }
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
/// <summary>工单租约 域的 TicketLeaseRunLengthCodec：字节游程编码与解码。</summary>
class TicketLeaseRunLengthCodec final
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
    TicketLeaseRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 93u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 93u) { return false; }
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
        return output.size() <= 93u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>工单租约 域的 TicketLeaseTopKSelector：有界 Top-K 大顶堆。</summary>
class TicketLeaseTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 93）。</param>
    explicit TicketLeaseTopKSelector(SizeType k = 8) noexcept
        : k_(k < 93u ? k : 93u) {}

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
/// <summary>工单租约 域的 TicketLeaseMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class TicketLeaseMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    TicketLeaseMovingVariance() noexcept = default;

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
    void Merge(const TicketLeaseMovingVariance& other)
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
/// <summary>工单租约 域的 TicketLeaseExponentialSmoother：指数加权滑动平均。</summary>
class TicketLeaseExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit TicketLeaseExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 93 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 93u; }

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
/// <summary>工单租约 域的 TicketLeaseHistogramBuckets：等距分桶直方图。</summary>
class TicketLeaseHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    TicketLeaseHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(93))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(93);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 93u; }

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
        if (index >= 93u) { index = 93u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 93u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 93u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 93u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[93] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>工单租约 域的 TicketLeaseUniqueCounter：基于指纹表的近似去重计数。</summary>
class TicketLeaseUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 93）。</param>
    explicit TicketLeaseUniqueCounter(SizeType capacity = 93u) noexcept
        : capacity_(capacity < 93u ? capacity : 93u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(93u < 4096u ? 93u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(93u < 4096u ? 93u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>工单租约 域的 TicketLeaseLeaseManager：时间片租约授予与回收。</summary>
class TicketLeaseLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 93）。</param>
    explicit TicketLeaseLeaseManager(SizeType maxActive = 93u) noexcept
        : maxActive_(maxActive < 93u ? maxActive : 93u) {}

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
/// <summary>工单租约 域的 TicketLeaseQuotaTracker：周期配额窗口。</summary>
class TicketLeaseQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    TicketLeaseQuotaTracker(Int64 quota = 93, Int64 windowTicks = 100) noexcept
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
/// <summary>工单租约 域的 TicketLeasePriorityDeduper：按优先级保留的去重表。</summary>
class TicketLeasePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit TicketLeasePriorityDeduper(SizeType capacity = 93u) noexcept
        : capacity_(capacity < 93u ? capacity : 93u) {}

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
/// <summary>工单租约 域的 TicketLeaseShadowBuffer：读写分离双缓冲。</summary>
class TicketLeaseShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit TicketLeaseShadowBuffer(SizeType capacity = 93u) noexcept
        : capacity_(capacity < 93u ? capacity : 93u) {}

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
/// <summary>工单租约 域的 TicketLeaseChunkSplitter：定长分块与余量处理。</summary>
class TicketLeaseChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit TicketLeaseChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 93u) { return chunks; }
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
/// <summary>工单租约 域的 TicketLeaseHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class TicketLeaseHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    TicketLeaseHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 93u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 93u) { return false; }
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
        return index < 93u ? leaves_[index] : 0u;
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
    UInt64 leaves_[93] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[93 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 278：PlanQuota · 套餐配额
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0278
{
/// <summary>套餐配额 域的 PlanQuotaBatchAggregator：按条数预算聚批。</summary>
class PlanQuotaBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit PlanQuotaBatchAggregator(SizeType batchSize = 96u) noexcept
        : batchSize_(batchSize < 96u ? batchSize : 96u) {}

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
/// <summary>套餐配额 域的 PlanQuotaDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class PlanQuotaDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit PlanQuotaDedupWindow(SizeType capacity = 96u) noexcept
        : capacity_(capacity < 96u ? capacity : 96u) {}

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
        std::vector<Int64>(static_cast<SizeType>(96u < 4096u ? 96u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(96u < 4096u ? 96u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>套餐配额 域的 PlanQuotaPercentileTracker：定宽直方图近似分位数。</summary>
class PlanQuotaPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 96)。</summary>
    PlanQuotaPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 96; }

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
        if (normalized >= static_cast<UInt64>(96))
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
        for (SizeType i = 0; i < static_cast<SizeType>(96); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(96) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(96) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(96); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[96] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>套餐配额 域的 PlanQuotaLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class PlanQuotaLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（96 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    PlanQuotaLeakyBucket(SizeType capacity = 96u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 96u ? capacity : 96u)),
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
/// <summary>套餐配额 域的 PlanQuotaWeightedRoundRobin：加权轮询选择器。</summary>
class PlanQuotaWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    PlanQuotaWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 96u) { return false; }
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
/// <summary>套餐配额 域的 PlanQuotaRingJournal：带序号的环形追加日志。</summary>
class PlanQuotaRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit PlanQuotaRingJournal(SizeType capacity = 96u) noexcept
        : capacity_(capacity < 96u ? capacity : 96u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(96u < 4096u ? 96u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>套餐配额 域的 PlanQuotaDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class PlanQuotaDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    PlanQuotaDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 96）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 96u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 96u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>套餐配额 域的 PlanQuotaBitPacker：定宽位打包与解包。</summary>
class PlanQuotaBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    PlanQuotaBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 96u; }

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
        if (bits == 0 || bits > 32 || values.size() > 96u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 96u) { return false; }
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
/// <summary>套餐配额 域的 PlanQuotaRunLengthCodec：字节游程编码与解码。</summary>
class PlanQuotaRunLengthCodec final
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
    PlanQuotaRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 96u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 96u) { return false; }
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
        return output.size() <= 96u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>套餐配额 域的 PlanQuotaTopKSelector：有界 Top-K 大顶堆。</summary>
class PlanQuotaTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 96）。</param>
    explicit PlanQuotaTopKSelector(SizeType k = 8) noexcept
        : k_(k < 96u ? k : 96u) {}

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
/// <summary>套餐配额 域的 PlanQuotaMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class PlanQuotaMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    PlanQuotaMovingVariance() noexcept = default;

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
    void Merge(const PlanQuotaMovingVariance& other)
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
/// <summary>套餐配额 域的 PlanQuotaExponentialSmoother：指数加权滑动平均。</summary>
class PlanQuotaExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit PlanQuotaExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 96 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 96u; }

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
/// <summary>套餐配额 域的 PlanQuotaHistogramBuckets：等距分桶直方图。</summary>
class PlanQuotaHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    PlanQuotaHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(96))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(96);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 96u; }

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
        if (index >= 96u) { index = 96u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 96u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 96u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 96u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[96] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>套餐配额 域的 PlanQuotaUniqueCounter：基于指纹表的近似去重计数。</summary>
class PlanQuotaUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 96）。</param>
    explicit PlanQuotaUniqueCounter(SizeType capacity = 96u) noexcept
        : capacity_(capacity < 96u ? capacity : 96u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(96u < 4096u ? 96u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(96u < 4096u ? 96u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>套餐配额 域的 PlanQuotaLeaseManager：时间片租约授予与回收。</summary>
class PlanQuotaLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 96）。</param>
    explicit PlanQuotaLeaseManager(SizeType maxActive = 96u) noexcept
        : maxActive_(maxActive < 96u ? maxActive : 96u) {}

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
/// <summary>套餐配额 域的 PlanQuotaQuotaTracker：周期配额窗口。</summary>
class PlanQuotaQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    PlanQuotaQuotaTracker(Int64 quota = 96, Int64 windowTicks = 100) noexcept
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
/// <summary>套餐配额 域的 PlanQuotaPriorityDeduper：按优先级保留的去重表。</summary>
class PlanQuotaPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit PlanQuotaPriorityDeduper(SizeType capacity = 96u) noexcept
        : capacity_(capacity < 96u ? capacity : 96u) {}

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
/// <summary>套餐配额 域的 PlanQuotaShadowBuffer：读写分离双缓冲。</summary>
class PlanQuotaShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit PlanQuotaShadowBuffer(SizeType capacity = 96u) noexcept
        : capacity_(capacity < 96u ? capacity : 96u) {}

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
/// <summary>套餐配额 域的 PlanQuotaChunkSplitter：定长分块与余量处理。</summary>
class PlanQuotaChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit PlanQuotaChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 96u) { return chunks; }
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
/// <summary>套餐配额 域的 PlanQuotaHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class PlanQuotaHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    PlanQuotaHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 96u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 96u) { return false; }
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
        return index < 96u ? leaves_[index] : 0u;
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
    UInt64 leaves_[96] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[96 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 279：NoiseGate · 噪声抑制去重
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0279
{
/// <summary>噪声抑制去重 域的 NoiseGateBatchAggregator：按条数预算聚批。</summary>
class NoiseGateBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit NoiseGateBatchAggregator(SizeType batchSize = 109u) noexcept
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
/// <summary>噪声抑制去重 域的 NoiseGateDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class NoiseGateDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit NoiseGateDedupWindow(SizeType capacity = 109u) noexcept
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
/// <summary>噪声抑制去重 域的 NoiseGatePercentileTracker：定宽直方图近似分位数。</summary>
class NoiseGatePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 109)。</summary>
    NoiseGatePercentileTracker() noexcept = default;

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
/// <summary>噪声抑制去重 域的 NoiseGateLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class NoiseGateLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（109 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    NoiseGateLeakyBucket(SizeType capacity = 109u, Int64 leakPerTick = 1)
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
/// <summary>噪声抑制去重 域的 NoiseGateWeightedRoundRobin：加权轮询选择器。</summary>
class NoiseGateWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    NoiseGateWeightedRoundRobin() noexcept = default;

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
/// <summary>噪声抑制去重 域的 NoiseGateRingJournal：带序号的环形追加日志。</summary>
class NoiseGateRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit NoiseGateRingJournal(SizeType capacity = 109u) noexcept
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
/// <summary>噪声抑制去重 域的 NoiseGateDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class NoiseGateDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    NoiseGateDeltaEncoder() noexcept = default;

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
/// <summary>噪声抑制去重 域的 NoiseGateBitPacker：定宽位打包与解包。</summary>
class NoiseGateBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    NoiseGateBitPacker() noexcept = default;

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
/// <summary>噪声抑制去重 域的 NoiseGateRunLengthCodec：字节游程编码与解码。</summary>
class NoiseGateRunLengthCodec final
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
    NoiseGateRunLengthCodec() noexcept = default;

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
/// <summary>噪声抑制去重 域的 NoiseGateTopKSelector：有界 Top-K 大顶堆。</summary>
class NoiseGateTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 109）。</param>
    explicit NoiseGateTopKSelector(SizeType k = 8) noexcept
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
/// <summary>噪声抑制去重 域的 NoiseGateMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class NoiseGateMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    NoiseGateMovingVariance() noexcept = default;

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
    void Merge(const NoiseGateMovingVariance& other)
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
/// <summary>噪声抑制去重 域的 NoiseGateExponentialSmoother：指数加权滑动平均。</summary>
class NoiseGateExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit NoiseGateExponentialSmoother(Float64 alpha = 0.5) noexcept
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
/// <summary>噪声抑制去重 域的 NoiseGateHistogramBuckets：等距分桶直方图。</summary>
class NoiseGateHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    NoiseGateHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(109))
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
/// <summary>噪声抑制去重 域的 NoiseGateUniqueCounter：基于指纹表的近似去重计数。</summary>
class NoiseGateUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 109）。</param>
    explicit NoiseGateUniqueCounter(SizeType capacity = 109u) noexcept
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
/// <summary>噪声抑制去重 域的 NoiseGateLeaseManager：时间片租约授予与回收。</summary>
class NoiseGateLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 109）。</param>
    explicit NoiseGateLeaseManager(SizeType maxActive = 109u) noexcept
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
/// <summary>噪声抑制去重 域的 NoiseGateQuotaTracker：周期配额窗口。</summary>
class NoiseGateQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    NoiseGateQuotaTracker(Int64 quota = 109, Int64 windowTicks = 100) noexcept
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
/// <summary>噪声抑制去重 域的 NoiseGatePriorityDeduper：按优先级保留的去重表。</summary>
class NoiseGatePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit NoiseGatePriorityDeduper(SizeType capacity = 109u) noexcept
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
/// <summary>噪声抑制去重 域的 NoiseGateShadowBuffer：读写分离双缓冲。</summary>
class NoiseGateShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit NoiseGateShadowBuffer(SizeType capacity = 109u) noexcept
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
/// <summary>噪声抑制去重 域的 NoiseGateChunkSplitter：定长分块与余量处理。</summary>
class NoiseGateChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit NoiseGateChunkSplitter(SizeType chunkSize = 16) noexcept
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
/// <summary>噪声抑制去重 域的 NoiseGateHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class NoiseGateHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    NoiseGateHashTree() noexcept = default;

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
// 批次 280：FlipBuffer · 翻转双缓冲
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0280
{
/// <summary>翻转双缓冲 域的 FlipBufferBatchAggregator：按条数预算聚批。</summary>
class FlipBufferBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit FlipBufferBatchAggregator(SizeType batchSize = 127u) noexcept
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
/// <summary>翻转双缓冲 域的 FlipBufferDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class FlipBufferDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit FlipBufferDedupWindow(SizeType capacity = 127u) noexcept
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
/// <summary>翻转双缓冲 域的 FlipBufferPercentileTracker：定宽直方图近似分位数。</summary>
class FlipBufferPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 127)。</summary>
    FlipBufferPercentileTracker() noexcept = default;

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
/// <summary>翻转双缓冲 域的 FlipBufferLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class FlipBufferLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（127 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    FlipBufferLeakyBucket(SizeType capacity = 127u, Int64 leakPerTick = 1)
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
/// <summary>翻转双缓冲 域的 FlipBufferWeightedRoundRobin：加权轮询选择器。</summary>
class FlipBufferWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    FlipBufferWeightedRoundRobin() noexcept = default;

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
/// <summary>翻转双缓冲 域的 FlipBufferRingJournal：带序号的环形追加日志。</summary>
class FlipBufferRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit FlipBufferRingJournal(SizeType capacity = 127u) noexcept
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
/// <summary>翻转双缓冲 域的 FlipBufferDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class FlipBufferDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    FlipBufferDeltaEncoder() noexcept = default;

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
/// <summary>翻转双缓冲 域的 FlipBufferBitPacker：定宽位打包与解包。</summary>
class FlipBufferBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    FlipBufferBitPacker() noexcept = default;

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
/// <summary>翻转双缓冲 域的 FlipBufferRunLengthCodec：字节游程编码与解码。</summary>
class FlipBufferRunLengthCodec final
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
    FlipBufferRunLengthCodec() noexcept = default;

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
/// <summary>翻转双缓冲 域的 FlipBufferTopKSelector：有界 Top-K 大顶堆。</summary>
class FlipBufferTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 127）。</param>
    explicit FlipBufferTopKSelector(SizeType k = 8) noexcept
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
/// <summary>翻转双缓冲 域的 FlipBufferMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class FlipBufferMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    FlipBufferMovingVariance() noexcept = default;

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
    void Merge(const FlipBufferMovingVariance& other)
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
/// <summary>翻转双缓冲 域的 FlipBufferExponentialSmoother：指数加权滑动平均。</summary>
class FlipBufferExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit FlipBufferExponentialSmoother(Float64 alpha = 0.5) noexcept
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
/// <summary>翻转双缓冲 域的 FlipBufferHistogramBuckets：等距分桶直方图。</summary>
class FlipBufferHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    FlipBufferHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(127))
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
/// <summary>翻转双缓冲 域的 FlipBufferUniqueCounter：基于指纹表的近似去重计数。</summary>
class FlipBufferUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 127）。</param>
    explicit FlipBufferUniqueCounter(SizeType capacity = 127u) noexcept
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
/// <summary>翻转双缓冲 域的 FlipBufferLeaseManager：时间片租约授予与回收。</summary>
class FlipBufferLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 127）。</param>
    explicit FlipBufferLeaseManager(SizeType maxActive = 127u) noexcept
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
/// <summary>翻转双缓冲 域的 FlipBufferQuotaTracker：周期配额窗口。</summary>
class FlipBufferQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    FlipBufferQuotaTracker(Int64 quota = 127, Int64 windowTicks = 100) noexcept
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
/// <summary>翻转双缓冲 域的 FlipBufferPriorityDeduper：按优先级保留的去重表。</summary>
class FlipBufferPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit FlipBufferPriorityDeduper(SizeType capacity = 127u) noexcept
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
/// <summary>翻转双缓冲 域的 FlipBufferShadowBuffer：读写分离双缓冲。</summary>
class FlipBufferShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit FlipBufferShadowBuffer(SizeType capacity = 127u) noexcept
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
/// <summary>翻转双缓冲 域的 FlipBufferChunkSplitter：定长分块与余量处理。</summary>
class FlipBufferChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit FlipBufferChunkSplitter(SizeType chunkSize = 16) noexcept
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
/// <summary>翻转双缓冲 域的 FlipBufferHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class FlipBufferHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    FlipBufferHashTree() noexcept = default;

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

