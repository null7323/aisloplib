#pragma once
// Extension/Batches/B0291_B0300.h
// 第二轮批次 291..300，每批 20 个扩展类型，合计 200 个类型。
// 由 Bridge/Tools/gen_extension100.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 291：Sprite · 精灵游程
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0291
{
/// <summary>精灵游程 域的 SpriteBatchAggregator：按条数预算聚批。</summary>
class SpriteBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit SpriteBatchAggregator(SizeType batchSize = 41u) noexcept
        : batchSize_(batchSize < 41u ? batchSize : 41u) {}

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
/// <summary>精灵游程 域的 SpriteDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class SpriteDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit SpriteDedupWindow(SizeType capacity = 41u) noexcept
        : capacity_(capacity < 41u ? capacity : 41u) {}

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
        std::vector<Int64>(static_cast<SizeType>(41u < 4096u ? 41u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(41u < 4096u ? 41u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>精灵游程 域的 SpritePercentileTracker：定宽直方图近似分位数。</summary>
class SpritePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 41)。</summary>
    SpritePercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 41; }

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
        if (normalized >= static_cast<UInt64>(41))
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
        for (SizeType i = 0; i < static_cast<SizeType>(41); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(41) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(41) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(41); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[41] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>精灵游程 域的 SpriteLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class SpriteLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（41 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    SpriteLeakyBucket(SizeType capacity = 41u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 41u ? capacity : 41u)),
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
/// <summary>精灵游程 域的 SpriteWeightedRoundRobin：加权轮询选择器。</summary>
class SpriteWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    SpriteWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 41u) { return false; }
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
/// <summary>精灵游程 域的 SpriteRingJournal：带序号的环形追加日志。</summary>
class SpriteRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit SpriteRingJournal(SizeType capacity = 41u) noexcept
        : capacity_(capacity < 41u ? capacity : 41u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(41u < 4096u ? 41u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>精灵游程 域的 SpriteDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class SpriteDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    SpriteDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 41）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 41u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 41u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>精灵游程 域的 SpriteBitPacker：定宽位打包与解包。</summary>
class SpriteBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    SpriteBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 41u; }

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
        if (bits == 0 || bits > 32 || values.size() > 41u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 41u) { return false; }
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
/// <summary>精灵游程 域的 SpriteRunLengthCodec：字节游程编码与解码。</summary>
class SpriteRunLengthCodec final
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
    SpriteRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 41u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 41u) { return false; }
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
        return output.size() <= 41u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>精灵游程 域的 SpriteTopKSelector：有界 Top-K 大顶堆。</summary>
class SpriteTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 41）。</param>
    explicit SpriteTopKSelector(SizeType k = 8) noexcept
        : k_(k < 41u ? k : 41u) {}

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
/// <summary>精灵游程 域的 SpriteMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class SpriteMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    SpriteMovingVariance() noexcept = default;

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
    void Merge(const SpriteMovingVariance& other)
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
/// <summary>精灵游程 域的 SpriteExponentialSmoother：指数加权滑动平均。</summary>
class SpriteExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit SpriteExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 41 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 41u; }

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
/// <summary>精灵游程 域的 SpriteHistogramBuckets：等距分桶直方图。</summary>
class SpriteHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    SpriteHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(41))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(41);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 41u; }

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
        if (index >= 41u) { index = 41u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 41u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 41u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 41u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[41] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>精灵游程 域的 SpriteUniqueCounter：基于指纹表的近似去重计数。</summary>
class SpriteUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 41）。</param>
    explicit SpriteUniqueCounter(SizeType capacity = 41u) noexcept
        : capacity_(capacity < 41u ? capacity : 41u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(41u < 4096u ? 41u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(41u < 4096u ? 41u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>精灵游程 域的 SpriteLeaseManager：时间片租约授予与回收。</summary>
class SpriteLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 41）。</param>
    explicit SpriteLeaseManager(SizeType maxActive = 41u) noexcept
        : maxActive_(maxActive < 41u ? maxActive : 41u) {}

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
/// <summary>精灵游程 域的 SpriteQuotaTracker：周期配额窗口。</summary>
class SpriteQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    SpriteQuotaTracker(Int64 quota = 41, Int64 windowTicks = 100) noexcept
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
/// <summary>精灵游程 域的 SpritePriorityDeduper：按优先级保留的去重表。</summary>
class SpritePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit SpritePriorityDeduper(SizeType capacity = 41u) noexcept
        : capacity_(capacity < 41u ? capacity : 41u) {}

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
/// <summary>精灵游程 域的 SpriteShadowBuffer：读写分离双缓冲。</summary>
class SpriteShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit SpriteShadowBuffer(SizeType capacity = 41u) noexcept
        : capacity_(capacity < 41u ? capacity : 41u) {}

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
/// <summary>精灵游程 域的 SpriteChunkSplitter：定长分块与余量处理。</summary>
class SpriteChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit SpriteChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 41u) { return chunks; }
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
/// <summary>精灵游程 域的 SpriteHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class SpriteHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    SpriteHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 41u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 41u) { return false; }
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
        return index < 41u ? leaves_[index] : 0u;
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
    UInt64 leaves_[41] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[41 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 292：Contest · 竞赛 Top-K
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0292
{
/// <summary>竞赛 Top-K 域的 ContestBatchAggregator：按条数预算聚批。</summary>
class ContestBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit ContestBatchAggregator(SizeType batchSize = 39u) noexcept
        : batchSize_(batchSize < 39u ? batchSize : 39u) {}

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
/// <summary>竞赛 Top-K 域的 ContestDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class ContestDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit ContestDedupWindow(SizeType capacity = 39u) noexcept
        : capacity_(capacity < 39u ? capacity : 39u) {}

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
        std::vector<Int64>(static_cast<SizeType>(39u < 4096u ? 39u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(39u < 4096u ? 39u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>竞赛 Top-K 域的 ContestPercentileTracker：定宽直方图近似分位数。</summary>
class ContestPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 39)。</summary>
    ContestPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 39; }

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
        if (normalized >= static_cast<UInt64>(39))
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
        for (SizeType i = 0; i < static_cast<SizeType>(39); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(39) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(39) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(39); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[39] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>竞赛 Top-K 域的 ContestLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class ContestLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（39 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    ContestLeakyBucket(SizeType capacity = 39u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 39u ? capacity : 39u)),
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
/// <summary>竞赛 Top-K 域的 ContestWeightedRoundRobin：加权轮询选择器。</summary>
class ContestWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    ContestWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 39u) { return false; }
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
/// <summary>竞赛 Top-K 域的 ContestRingJournal：带序号的环形追加日志。</summary>
class ContestRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit ContestRingJournal(SizeType capacity = 39u) noexcept
        : capacity_(capacity < 39u ? capacity : 39u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(39u < 4096u ? 39u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>竞赛 Top-K 域的 ContestDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class ContestDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    ContestDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 39）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 39u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 39u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>竞赛 Top-K 域的 ContestBitPacker：定宽位打包与解包。</summary>
class ContestBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    ContestBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 39u; }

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
        if (bits == 0 || bits > 32 || values.size() > 39u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 39u) { return false; }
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
/// <summary>竞赛 Top-K 域的 ContestRunLengthCodec：字节游程编码与解码。</summary>
class ContestRunLengthCodec final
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
    ContestRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 39u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 39u) { return false; }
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
        return output.size() <= 39u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>竞赛 Top-K 域的 ContestTopKSelector：有界 Top-K 大顶堆。</summary>
class ContestTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 39）。</param>
    explicit ContestTopKSelector(SizeType k = 8) noexcept
        : k_(k < 39u ? k : 39u) {}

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
/// <summary>竞赛 Top-K 域的 ContestMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class ContestMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    ContestMovingVariance() noexcept = default;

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
    void Merge(const ContestMovingVariance& other)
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
/// <summary>竞赛 Top-K 域的 ContestExponentialSmoother：指数加权滑动平均。</summary>
class ContestExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit ContestExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 39 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 39u; }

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
/// <summary>竞赛 Top-K 域的 ContestHistogramBuckets：等距分桶直方图。</summary>
class ContestHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    ContestHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(39))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(39);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 39u; }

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
        if (index >= 39u) { index = 39u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 39u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 39u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 39u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[39] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>竞赛 Top-K 域的 ContestUniqueCounter：基于指纹表的近似去重计数。</summary>
class ContestUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 39）。</param>
    explicit ContestUniqueCounter(SizeType capacity = 39u) noexcept
        : capacity_(capacity < 39u ? capacity : 39u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(39u < 4096u ? 39u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(39u < 4096u ? 39u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>竞赛 Top-K 域的 ContestLeaseManager：时间片租约授予与回收。</summary>
class ContestLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 39）。</param>
    explicit ContestLeaseManager(SizeType maxActive = 39u) noexcept
        : maxActive_(maxActive < 39u ? maxActive : 39u) {}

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
/// <summary>竞赛 Top-K 域的 ContestQuotaTracker：周期配额窗口。</summary>
class ContestQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    ContestQuotaTracker(Int64 quota = 39, Int64 windowTicks = 100) noexcept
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
/// <summary>竞赛 Top-K 域的 ContestPriorityDeduper：按优先级保留的去重表。</summary>
class ContestPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit ContestPriorityDeduper(SizeType capacity = 39u) noexcept
        : capacity_(capacity < 39u ? capacity : 39u) {}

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
/// <summary>竞赛 Top-K 域的 ContestShadowBuffer：读写分离双缓冲。</summary>
class ContestShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit ContestShadowBuffer(SizeType capacity = 39u) noexcept
        : capacity_(capacity < 39u ? capacity : 39u) {}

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
/// <summary>竞赛 Top-K 域的 ContestChunkSplitter：定长分块与余量处理。</summary>
class ContestChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit ContestChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 39u) { return chunks; }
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
/// <summary>竞赛 Top-K 域的 ContestHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class ContestHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    ContestHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 39u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 39u) { return false; }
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
        return index < 39u ? leaves_[index] : 0u;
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
    UInt64 leaves_[39] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[39 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 293：Spread · 离散度方差
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0293
{
/// <summary>离散度方差 域的 SpreadBatchAggregator：按条数预算聚批。</summary>
class SpreadBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit SpreadBatchAggregator(SizeType batchSize = 67u) noexcept
        : batchSize_(batchSize < 67u ? batchSize : 67u) {}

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
/// <summary>离散度方差 域的 SpreadDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class SpreadDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit SpreadDedupWindow(SizeType capacity = 67u) noexcept
        : capacity_(capacity < 67u ? capacity : 67u) {}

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
        std::vector<Int64>(static_cast<SizeType>(67u < 4096u ? 67u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(67u < 4096u ? 67u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>离散度方差 域的 SpreadPercentileTracker：定宽直方图近似分位数。</summary>
class SpreadPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 67)。</summary>
    SpreadPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 67; }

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
        if (normalized >= static_cast<UInt64>(67))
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
        for (SizeType i = 0; i < static_cast<SizeType>(67); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(67) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(67) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(67); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[67] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>离散度方差 域的 SpreadLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class SpreadLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（67 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    SpreadLeakyBucket(SizeType capacity = 67u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 67u ? capacity : 67u)),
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
/// <summary>离散度方差 域的 SpreadWeightedRoundRobin：加权轮询选择器。</summary>
class SpreadWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    SpreadWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 67u) { return false; }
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
/// <summary>离散度方差 域的 SpreadRingJournal：带序号的环形追加日志。</summary>
class SpreadRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit SpreadRingJournal(SizeType capacity = 67u) noexcept
        : capacity_(capacity < 67u ? capacity : 67u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(67u < 4096u ? 67u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>离散度方差 域的 SpreadDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class SpreadDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    SpreadDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 67）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 67u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 67u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>离散度方差 域的 SpreadBitPacker：定宽位打包与解包。</summary>
class SpreadBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    SpreadBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 67u; }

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
        if (bits == 0 || bits > 32 || values.size() > 67u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 67u) { return false; }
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
/// <summary>离散度方差 域的 SpreadRunLengthCodec：字节游程编码与解码。</summary>
class SpreadRunLengthCodec final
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
    SpreadRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 67u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 67u) { return false; }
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
        return output.size() <= 67u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>离散度方差 域的 SpreadTopKSelector：有界 Top-K 大顶堆。</summary>
class SpreadTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 67）。</param>
    explicit SpreadTopKSelector(SizeType k = 8) noexcept
        : k_(k < 67u ? k : 67u) {}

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
/// <summary>离散度方差 域的 SpreadMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class SpreadMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    SpreadMovingVariance() noexcept = default;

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
    void Merge(const SpreadMovingVariance& other)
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
/// <summary>离散度方差 域的 SpreadExponentialSmoother：指数加权滑动平均。</summary>
class SpreadExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit SpreadExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 67 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 67u; }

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
/// <summary>离散度方差 域的 SpreadHistogramBuckets：等距分桶直方图。</summary>
class SpreadHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    SpreadHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(67))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(67);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 67u; }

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
        if (index >= 67u) { index = 67u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 67u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 67u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 67u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[67] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>离散度方差 域的 SpreadUniqueCounter：基于指纹表的近似去重计数。</summary>
class SpreadUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 67）。</param>
    explicit SpreadUniqueCounter(SizeType capacity = 67u) noexcept
        : capacity_(capacity < 67u ? capacity : 67u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(67u < 4096u ? 67u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(67u < 4096u ? 67u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>离散度方差 域的 SpreadLeaseManager：时间片租约授予与回收。</summary>
class SpreadLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 67）。</param>
    explicit SpreadLeaseManager(SizeType maxActive = 67u) noexcept
        : maxActive_(maxActive < 67u ? maxActive : 67u) {}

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
/// <summary>离散度方差 域的 SpreadQuotaTracker：周期配额窗口。</summary>
class SpreadQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    SpreadQuotaTracker(Int64 quota = 67, Int64 windowTicks = 100) noexcept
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
/// <summary>离散度方差 域的 SpreadPriorityDeduper：按优先级保留的去重表。</summary>
class SpreadPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit SpreadPriorityDeduper(SizeType capacity = 67u) noexcept
        : capacity_(capacity < 67u ? capacity : 67u) {}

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
/// <summary>离散度方差 域的 SpreadShadowBuffer：读写分离双缓冲。</summary>
class SpreadShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit SpreadShadowBuffer(SizeType capacity = 67u) noexcept
        : capacity_(capacity < 67u ? capacity : 67u) {}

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
/// <summary>离散度方差 域的 SpreadChunkSplitter：定长分块与余量处理。</summary>
class SpreadChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit SpreadChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 67u) { return chunks; }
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
/// <summary>离散度方差 域的 SpreadHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class SpreadHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    SpreadHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 67u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 67u) { return false; }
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
        return index < 67u ? leaves_[index] : 0u;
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
    UInt64 leaves_[67] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[67 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 294：Bias · 偏差平滑
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0294
{
/// <summary>偏差平滑 域的 BiasBatchAggregator：按条数预算聚批。</summary>
class BiasBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit BiasBatchAggregator(SizeType batchSize = 85u) noexcept
        : batchSize_(batchSize < 85u ? batchSize : 85u) {}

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
/// <summary>偏差平滑 域的 BiasDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class BiasDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit BiasDedupWindow(SizeType capacity = 85u) noexcept
        : capacity_(capacity < 85u ? capacity : 85u) {}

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
        std::vector<Int64>(static_cast<SizeType>(85u < 4096u ? 85u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(85u < 4096u ? 85u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>偏差平滑 域的 BiasPercentileTracker：定宽直方图近似分位数。</summary>
class BiasPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 85)。</summary>
    BiasPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 85; }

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
        if (normalized >= static_cast<UInt64>(85))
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
        for (SizeType i = 0; i < static_cast<SizeType>(85); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(85) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(85) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(85); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[85] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>偏差平滑 域的 BiasLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class BiasLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（85 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    BiasLeakyBucket(SizeType capacity = 85u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 85u ? capacity : 85u)),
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
/// <summary>偏差平滑 域的 BiasWeightedRoundRobin：加权轮询选择器。</summary>
class BiasWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    BiasWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 85u) { return false; }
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
/// <summary>偏差平滑 域的 BiasRingJournal：带序号的环形追加日志。</summary>
class BiasRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit BiasRingJournal(SizeType capacity = 85u) noexcept
        : capacity_(capacity < 85u ? capacity : 85u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(85u < 4096u ? 85u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>偏差平滑 域的 BiasDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class BiasDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    BiasDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 85）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 85u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 85u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>偏差平滑 域的 BiasBitPacker：定宽位打包与解包。</summary>
class BiasBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    BiasBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 85u; }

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
        if (bits == 0 || bits > 32 || values.size() > 85u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 85u) { return false; }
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
/// <summary>偏差平滑 域的 BiasRunLengthCodec：字节游程编码与解码。</summary>
class BiasRunLengthCodec final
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
    BiasRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 85u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 85u) { return false; }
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
        return output.size() <= 85u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>偏差平滑 域的 BiasTopKSelector：有界 Top-K 大顶堆。</summary>
class BiasTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 85）。</param>
    explicit BiasTopKSelector(SizeType k = 8) noexcept
        : k_(k < 85u ? k : 85u) {}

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
/// <summary>偏差平滑 域的 BiasMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class BiasMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    BiasMovingVariance() noexcept = default;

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
    void Merge(const BiasMovingVariance& other)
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
/// <summary>偏差平滑 域的 BiasExponentialSmoother：指数加权滑动平均。</summary>
class BiasExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit BiasExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 85 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 85u; }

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
/// <summary>偏差平滑 域的 BiasHistogramBuckets：等距分桶直方图。</summary>
class BiasHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    BiasHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(85))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(85);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 85u; }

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
        if (index >= 85u) { index = 85u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 85u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 85u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 85u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[85] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>偏差平滑 域的 BiasUniqueCounter：基于指纹表的近似去重计数。</summary>
class BiasUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 85）。</param>
    explicit BiasUniqueCounter(SizeType capacity = 85u) noexcept
        : capacity_(capacity < 85u ? capacity : 85u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(85u < 4096u ? 85u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(85u < 4096u ? 85u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>偏差平滑 域的 BiasLeaseManager：时间片租约授予与回收。</summary>
class BiasLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 85）。</param>
    explicit BiasLeaseManager(SizeType maxActive = 85u) noexcept
        : maxActive_(maxActive < 85u ? maxActive : 85u) {}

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
/// <summary>偏差平滑 域的 BiasQuotaTracker：周期配额窗口。</summary>
class BiasQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    BiasQuotaTracker(Int64 quota = 85, Int64 windowTicks = 100) noexcept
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
/// <summary>偏差平滑 域的 BiasPriorityDeduper：按优先级保留的去重表。</summary>
class BiasPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit BiasPriorityDeduper(SizeType capacity = 85u) noexcept
        : capacity_(capacity < 85u ? capacity : 85u) {}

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
/// <summary>偏差平滑 域的 BiasShadowBuffer：读写分离双缓冲。</summary>
class BiasShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit BiasShadowBuffer(SizeType capacity = 85u) noexcept
        : capacity_(capacity < 85u ? capacity : 85u) {}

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
/// <summary>偏差平滑 域的 BiasChunkSplitter：定长分块与余量处理。</summary>
class BiasChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit BiasChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 85u) { return chunks; }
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
/// <summary>偏差平滑 域的 BiasHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class BiasHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    BiasHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 85u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 85u) { return false; }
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
        return index < 85u ? leaves_[index] : 0u;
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
    UInt64 leaves_[85] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[85 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 295：Binning · 分箱直方图
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0295
{
/// <summary>分箱直方图 域的 BinningBatchAggregator：按条数预算聚批。</summary>
class BinningBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit BinningBatchAggregator(SizeType batchSize = 78u) noexcept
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
/// <summary>分箱直方图 域的 BinningDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class BinningDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit BinningDedupWindow(SizeType capacity = 78u) noexcept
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
/// <summary>分箱直方图 域的 BinningPercentileTracker：定宽直方图近似分位数。</summary>
class BinningPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 78)。</summary>
    BinningPercentileTracker() noexcept = default;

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
/// <summary>分箱直方图 域的 BinningLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class BinningLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（78 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    BinningLeakyBucket(SizeType capacity = 78u, Int64 leakPerTick = 1)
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
/// <summary>分箱直方图 域的 BinningWeightedRoundRobin：加权轮询选择器。</summary>
class BinningWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    BinningWeightedRoundRobin() noexcept = default;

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
/// <summary>分箱直方图 域的 BinningRingJournal：带序号的环形追加日志。</summary>
class BinningRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit BinningRingJournal(SizeType capacity = 78u) noexcept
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
/// <summary>分箱直方图 域的 BinningDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class BinningDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    BinningDeltaEncoder() noexcept = default;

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
/// <summary>分箱直方图 域的 BinningBitPacker：定宽位打包与解包。</summary>
class BinningBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    BinningBitPacker() noexcept = default;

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
/// <summary>分箱直方图 域的 BinningRunLengthCodec：字节游程编码与解码。</summary>
class BinningRunLengthCodec final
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
    BinningRunLengthCodec() noexcept = default;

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
/// <summary>分箱直方图 域的 BinningTopKSelector：有界 Top-K 大顶堆。</summary>
class BinningTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 78）。</param>
    explicit BinningTopKSelector(SizeType k = 8) noexcept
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
/// <summary>分箱直方图 域的 BinningMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class BinningMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    BinningMovingVariance() noexcept = default;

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
    void Merge(const BinningMovingVariance& other)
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
/// <summary>分箱直方图 域的 BinningExponentialSmoother：指数加权滑动平均。</summary>
class BinningExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit BinningExponentialSmoother(Float64 alpha = 0.5) noexcept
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
/// <summary>分箱直方图 域的 BinningHistogramBuckets：等距分桶直方图。</summary>
class BinningHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    BinningHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(78))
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
/// <summary>分箱直方图 域的 BinningUniqueCounter：基于指纹表的近似去重计数。</summary>
class BinningUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 78）。</param>
    explicit BinningUniqueCounter(SizeType capacity = 78u) noexcept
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
/// <summary>分箱直方图 域的 BinningLeaseManager：时间片租约授予与回收。</summary>
class BinningLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 78）。</param>
    explicit BinningLeaseManager(SizeType maxActive = 78u) noexcept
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
/// <summary>分箱直方图 域的 BinningQuotaTracker：周期配额窗口。</summary>
class BinningQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    BinningQuotaTracker(Int64 quota = 78, Int64 windowTicks = 100) noexcept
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
/// <summary>分箱直方图 域的 BinningPriorityDeduper：按优先级保留的去重表。</summary>
class BinningPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit BinningPriorityDeduper(SizeType capacity = 78u) noexcept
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
/// <summary>分箱直方图 域的 BinningShadowBuffer：读写分离双缓冲。</summary>
class BinningShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit BinningShadowBuffer(SizeType capacity = 78u) noexcept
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
/// <summary>分箱直方图 域的 BinningChunkSplitter：定长分块与余量处理。</summary>
class BinningChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit BinningChunkSplitter(SizeType chunkSize = 16) noexcept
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
/// <summary>分箱直方图 域的 BinningHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class BinningHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    BinningHashTree() noexcept = default;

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
// 批次 296：BloomLite · 轻量指纹集
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0296
{
/// <summary>轻量指纹集 域的 BloomLiteBatchAggregator：按条数预算聚批。</summary>
class BloomLiteBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit BloomLiteBatchAggregator(SizeType batchSize = 106u) noexcept
        : batchSize_(batchSize < 106u ? batchSize : 106u) {}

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
/// <summary>轻量指纹集 域的 BloomLiteDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class BloomLiteDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit BloomLiteDedupWindow(SizeType capacity = 106u) noexcept
        : capacity_(capacity < 106u ? capacity : 106u) {}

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
        std::vector<Int64>(static_cast<SizeType>(106u < 4096u ? 106u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(106u < 4096u ? 106u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>轻量指纹集 域的 BloomLitePercentileTracker：定宽直方图近似分位数。</summary>
class BloomLitePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 106)。</summary>
    BloomLitePercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 106; }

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
        if (normalized >= static_cast<UInt64>(106))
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
        for (SizeType i = 0; i < static_cast<SizeType>(106); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(106) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(106) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(106); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[106] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>轻量指纹集 域的 BloomLiteLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class BloomLiteLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（106 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    BloomLiteLeakyBucket(SizeType capacity = 106u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 106u ? capacity : 106u)),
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
/// <summary>轻量指纹集 域的 BloomLiteWeightedRoundRobin：加权轮询选择器。</summary>
class BloomLiteWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    BloomLiteWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 106u) { return false; }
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
/// <summary>轻量指纹集 域的 BloomLiteRingJournal：带序号的环形追加日志。</summary>
class BloomLiteRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit BloomLiteRingJournal(SizeType capacity = 106u) noexcept
        : capacity_(capacity < 106u ? capacity : 106u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(106u < 4096u ? 106u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>轻量指纹集 域的 BloomLiteDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class BloomLiteDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    BloomLiteDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 106）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 106u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 106u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>轻量指纹集 域的 BloomLiteBitPacker：定宽位打包与解包。</summary>
class BloomLiteBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    BloomLiteBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 106u; }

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
        if (bits == 0 || bits > 32 || values.size() > 106u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 106u) { return false; }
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
/// <summary>轻量指纹集 域的 BloomLiteRunLengthCodec：字节游程编码与解码。</summary>
class BloomLiteRunLengthCodec final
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
    BloomLiteRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 106u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 106u) { return false; }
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
        return output.size() <= 106u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>轻量指纹集 域的 BloomLiteTopKSelector：有界 Top-K 大顶堆。</summary>
class BloomLiteTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 106）。</param>
    explicit BloomLiteTopKSelector(SizeType k = 8) noexcept
        : k_(k < 106u ? k : 106u) {}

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
/// <summary>轻量指纹集 域的 BloomLiteMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class BloomLiteMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    BloomLiteMovingVariance() noexcept = default;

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
    void Merge(const BloomLiteMovingVariance& other)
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
/// <summary>轻量指纹集 域的 BloomLiteExponentialSmoother：指数加权滑动平均。</summary>
class BloomLiteExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit BloomLiteExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 106 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 106u; }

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
/// <summary>轻量指纹集 域的 BloomLiteHistogramBuckets：等距分桶直方图。</summary>
class BloomLiteHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    BloomLiteHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(106))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(106);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 106u; }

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
        if (index >= 106u) { index = 106u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 106u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 106u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 106u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[106] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>轻量指纹集 域的 BloomLiteUniqueCounter：基于指纹表的近似去重计数。</summary>
class BloomLiteUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 106）。</param>
    explicit BloomLiteUniqueCounter(SizeType capacity = 106u) noexcept
        : capacity_(capacity < 106u ? capacity : 106u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(106u < 4096u ? 106u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(106u < 4096u ? 106u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>轻量指纹集 域的 BloomLiteLeaseManager：时间片租约授予与回收。</summary>
class BloomLiteLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 106）。</param>
    explicit BloomLiteLeaseManager(SizeType maxActive = 106u) noexcept
        : maxActive_(maxActive < 106u ? maxActive : 106u) {}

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
/// <summary>轻量指纹集 域的 BloomLiteQuotaTracker：周期配额窗口。</summary>
class BloomLiteQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    BloomLiteQuotaTracker(Int64 quota = 106, Int64 windowTicks = 100) noexcept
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
/// <summary>轻量指纹集 域的 BloomLitePriorityDeduper：按优先级保留的去重表。</summary>
class BloomLitePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit BloomLitePriorityDeduper(SizeType capacity = 106u) noexcept
        : capacity_(capacity < 106u ? capacity : 106u) {}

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
/// <summary>轻量指纹集 域的 BloomLiteShadowBuffer：读写分离双缓冲。</summary>
class BloomLiteShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit BloomLiteShadowBuffer(SizeType capacity = 106u) noexcept
        : capacity_(capacity < 106u ? capacity : 106u) {}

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
/// <summary>轻量指纹集 域的 BloomLiteChunkSplitter：定长分块与余量处理。</summary>
class BloomLiteChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit BloomLiteChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 106u) { return chunks; }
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
/// <summary>轻量指纹集 域的 BloomLiteHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class BloomLiteHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    BloomLiteHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 106u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 106u) { return false; }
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
        return index < 106u ? leaves_[index] : 0u;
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
    UInt64 leaves_[106] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[106 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 297：TokenLease · 令牌租约
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0297
{
/// <summary>令牌租约 域的 TokenLeaseBatchAggregator：按条数预算聚批。</summary>
class TokenLeaseBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit TokenLeaseBatchAggregator(SizeType batchSize = 124u) noexcept
        : batchSize_(batchSize < 124u ? batchSize : 124u) {}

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
/// <summary>令牌租约 域的 TokenLeaseDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class TokenLeaseDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit TokenLeaseDedupWindow(SizeType capacity = 124u) noexcept
        : capacity_(capacity < 124u ? capacity : 124u) {}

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
        std::vector<Int64>(static_cast<SizeType>(124u < 4096u ? 124u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(124u < 4096u ? 124u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>令牌租约 域的 TokenLeasePercentileTracker：定宽直方图近似分位数。</summary>
class TokenLeasePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 124)。</summary>
    TokenLeasePercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 124; }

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
        if (normalized >= static_cast<UInt64>(124))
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
        for (SizeType i = 0; i < static_cast<SizeType>(124); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(124) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(124) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(124); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[124] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>令牌租约 域的 TokenLeaseLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class TokenLeaseLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（124 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    TokenLeaseLeakyBucket(SizeType capacity = 124u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 124u ? capacity : 124u)),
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
/// <summary>令牌租约 域的 TokenLeaseWeightedRoundRobin：加权轮询选择器。</summary>
class TokenLeaseWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    TokenLeaseWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 124u) { return false; }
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
/// <summary>令牌租约 域的 TokenLeaseRingJournal：带序号的环形追加日志。</summary>
class TokenLeaseRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit TokenLeaseRingJournal(SizeType capacity = 124u) noexcept
        : capacity_(capacity < 124u ? capacity : 124u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(124u < 4096u ? 124u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>令牌租约 域的 TokenLeaseDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class TokenLeaseDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    TokenLeaseDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 124）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 124u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 124u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>令牌租约 域的 TokenLeaseBitPacker：定宽位打包与解包。</summary>
class TokenLeaseBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    TokenLeaseBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 124u; }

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
        if (bits == 0 || bits > 32 || values.size() > 124u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 124u) { return false; }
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
/// <summary>令牌租约 域的 TokenLeaseRunLengthCodec：字节游程编码与解码。</summary>
class TokenLeaseRunLengthCodec final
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
    TokenLeaseRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 124u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 124u) { return false; }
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
        return output.size() <= 124u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>令牌租约 域的 TokenLeaseTopKSelector：有界 Top-K 大顶堆。</summary>
class TokenLeaseTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 124）。</param>
    explicit TokenLeaseTopKSelector(SizeType k = 8) noexcept
        : k_(k < 124u ? k : 124u) {}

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
/// <summary>令牌租约 域的 TokenLeaseMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class TokenLeaseMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    TokenLeaseMovingVariance() noexcept = default;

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
    void Merge(const TokenLeaseMovingVariance& other)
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
/// <summary>令牌租约 域的 TokenLeaseExponentialSmoother：指数加权滑动平均。</summary>
class TokenLeaseExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit TokenLeaseExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 124 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 124u; }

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
/// <summary>令牌租约 域的 TokenLeaseHistogramBuckets：等距分桶直方图。</summary>
class TokenLeaseHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    TokenLeaseHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(124))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(124);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 124u; }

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
        if (index >= 124u) { index = 124u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 124u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 124u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 124u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[124] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>令牌租约 域的 TokenLeaseUniqueCounter：基于指纹表的近似去重计数。</summary>
class TokenLeaseUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 124）。</param>
    explicit TokenLeaseUniqueCounter(SizeType capacity = 124u) noexcept
        : capacity_(capacity < 124u ? capacity : 124u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(124u < 4096u ? 124u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(124u < 4096u ? 124u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>令牌租约 域的 TokenLeaseLeaseManager：时间片租约授予与回收。</summary>
class TokenLeaseLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 124）。</param>
    explicit TokenLeaseLeaseManager(SizeType maxActive = 124u) noexcept
        : maxActive_(maxActive < 124u ? maxActive : 124u) {}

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
/// <summary>令牌租约 域的 TokenLeaseQuotaTracker：周期配额窗口。</summary>
class TokenLeaseQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    TokenLeaseQuotaTracker(Int64 quota = 124, Int64 windowTicks = 100) noexcept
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
/// <summary>令牌租约 域的 TokenLeasePriorityDeduper：按优先级保留的去重表。</summary>
class TokenLeasePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit TokenLeasePriorityDeduper(SizeType capacity = 124u) noexcept
        : capacity_(capacity < 124u ? capacity : 124u) {}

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
/// <summary>令牌租约 域的 TokenLeaseShadowBuffer：读写分离双缓冲。</summary>
class TokenLeaseShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit TokenLeaseShadowBuffer(SizeType capacity = 124u) noexcept
        : capacity_(capacity < 124u ? capacity : 124u) {}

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
/// <summary>令牌租约 域的 TokenLeaseChunkSplitter：定长分块与余量处理。</summary>
class TokenLeaseChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit TokenLeaseChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 124u) { return chunks; }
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
/// <summary>令牌租约 域的 TokenLeaseHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class TokenLeaseHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    TokenLeaseHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 124u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 124u) { return false; }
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
        return index < 124u ? leaves_[index] : 0u;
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
    UInt64 leaves_[124] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[124 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 298：FairShare · 公平配额
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0298
{
/// <summary>公平配额 域的 FairShareBatchAggregator：按条数预算聚批。</summary>
class FairShareBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit FairShareBatchAggregator(SizeType batchSize = 20u) noexcept
        : batchSize_(batchSize < 20u ? batchSize : 20u) {}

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
/// <summary>公平配额 域的 FairShareDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class FairShareDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit FairShareDedupWindow(SizeType capacity = 20u) noexcept
        : capacity_(capacity < 20u ? capacity : 20u) {}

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
        std::vector<Int64>(static_cast<SizeType>(20u < 4096u ? 20u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(20u < 4096u ? 20u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>公平配额 域的 FairSharePercentileTracker：定宽直方图近似分位数。</summary>
class FairSharePercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 20)。</summary>
    FairSharePercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 20; }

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
        if (normalized >= static_cast<UInt64>(20))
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
        for (SizeType i = 0; i < static_cast<SizeType>(20); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(20) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(20) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(20); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[20] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>公平配额 域的 FairShareLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class FairShareLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（20 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    FairShareLeakyBucket(SizeType capacity = 20u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 20u ? capacity : 20u)),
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
/// <summary>公平配额 域的 FairShareWeightedRoundRobin：加权轮询选择器。</summary>
class FairShareWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    FairShareWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 20u) { return false; }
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
/// <summary>公平配额 域的 FairShareRingJournal：带序号的环形追加日志。</summary>
class FairShareRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit FairShareRingJournal(SizeType capacity = 20u) noexcept
        : capacity_(capacity < 20u ? capacity : 20u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(20u < 4096u ? 20u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>公平配额 域的 FairShareDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class FairShareDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    FairShareDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 20）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 20u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 20u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>公平配额 域的 FairShareBitPacker：定宽位打包与解包。</summary>
class FairShareBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    FairShareBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 20u; }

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
        if (bits == 0 || bits > 32 || values.size() > 20u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 20u) { return false; }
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
/// <summary>公平配额 域的 FairShareRunLengthCodec：字节游程编码与解码。</summary>
class FairShareRunLengthCodec final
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
    FairShareRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 20u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 20u) { return false; }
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
        return output.size() <= 20u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>公平配额 域的 FairShareTopKSelector：有界 Top-K 大顶堆。</summary>
class FairShareTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 20）。</param>
    explicit FairShareTopKSelector(SizeType k = 8) noexcept
        : k_(k < 20u ? k : 20u) {}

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
/// <summary>公平配额 域的 FairShareMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class FairShareMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    FairShareMovingVariance() noexcept = default;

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
    void Merge(const FairShareMovingVariance& other)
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
/// <summary>公平配额 域的 FairShareExponentialSmoother：指数加权滑动平均。</summary>
class FairShareExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit FairShareExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 20 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 20u; }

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
/// <summary>公平配额 域的 FairShareHistogramBuckets：等距分桶直方图。</summary>
class FairShareHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    FairShareHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(20))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(20);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 20u; }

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
        if (index >= 20u) { index = 20u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 20u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 20u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 20u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[20] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>公平配额 域的 FairShareUniqueCounter：基于指纹表的近似去重计数。</summary>
class FairShareUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 20）。</param>
    explicit FairShareUniqueCounter(SizeType capacity = 20u) noexcept
        : capacity_(capacity < 20u ? capacity : 20u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(20u < 4096u ? 20u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(20u < 4096u ? 20u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>公平配额 域的 FairShareLeaseManager：时间片租约授予与回收。</summary>
class FairShareLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 20）。</param>
    explicit FairShareLeaseManager(SizeType maxActive = 20u) noexcept
        : maxActive_(maxActive < 20u ? maxActive : 20u) {}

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
/// <summary>公平配额 域的 FairShareQuotaTracker：周期配额窗口。</summary>
class FairShareQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    FairShareQuotaTracker(Int64 quota = 20, Int64 windowTicks = 100) noexcept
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
/// <summary>公平配额 域的 FairSharePriorityDeduper：按优先级保留的去重表。</summary>
class FairSharePriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit FairSharePriorityDeduper(SizeType capacity = 20u) noexcept
        : capacity_(capacity < 20u ? capacity : 20u) {}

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
/// <summary>公平配额 域的 FairShareShadowBuffer：读写分离双缓冲。</summary>
class FairShareShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit FairShareShadowBuffer(SizeType capacity = 20u) noexcept
        : capacity_(capacity < 20u ? capacity : 20u) {}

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
/// <summary>公平配额 域的 FairShareChunkSplitter：定长分块与余量处理。</summary>
class FairShareChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit FairShareChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 20u) { return chunks; }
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
/// <summary>公平配额 域的 FairShareHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class FairShareHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    FairShareHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 20u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 20u) { return false; }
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
        return index < 20u ? leaves_[index] : 0u;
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
    UInt64 leaves_[20] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[20 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

// ---------------------------------------------------------------------------
// 批次 299：Ingest · 数据摄入批处理
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0299
{
/// <summary>数据摄入批处理 域的 IngestBatchAggregator：按条数预算聚批。</summary>
class IngestBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit IngestBatchAggregator(SizeType batchSize = 125u) noexcept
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
/// <summary>数据摄入批处理 域的 IngestDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class IngestDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit IngestDedupWindow(SizeType capacity = 125u) noexcept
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
/// <summary>数据摄入批处理 域的 IngestPercentileTracker：定宽直方图近似分位数。</summary>
class IngestPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 125)。</summary>
    IngestPercentileTracker() noexcept = default;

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
/// <summary>数据摄入批处理 域的 IngestLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class IngestLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（125 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    IngestLeakyBucket(SizeType capacity = 125u, Int64 leakPerTick = 1)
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
/// <summary>数据摄入批处理 域的 IngestWeightedRoundRobin：加权轮询选择器。</summary>
class IngestWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    IngestWeightedRoundRobin() noexcept = default;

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
/// <summary>数据摄入批处理 域的 IngestRingJournal：带序号的环形追加日志。</summary>
class IngestRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit IngestRingJournal(SizeType capacity = 125u) noexcept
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
/// <summary>数据摄入批处理 域的 IngestDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class IngestDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    IngestDeltaEncoder() noexcept = default;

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
/// <summary>数据摄入批处理 域的 IngestBitPacker：定宽位打包与解包。</summary>
class IngestBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    IngestBitPacker() noexcept = default;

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
/// <summary>数据摄入批处理 域的 IngestRunLengthCodec：字节游程编码与解码。</summary>
class IngestRunLengthCodec final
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
    IngestRunLengthCodec() noexcept = default;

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
/// <summary>数据摄入批处理 域的 IngestTopKSelector：有界 Top-K 大顶堆。</summary>
class IngestTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 125）。</param>
    explicit IngestTopKSelector(SizeType k = 8) noexcept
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
/// <summary>数据摄入批处理 域的 IngestMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class IngestMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    IngestMovingVariance() noexcept = default;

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
    void Merge(const IngestMovingVariance& other)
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
/// <summary>数据摄入批处理 域的 IngestExponentialSmoother：指数加权滑动平均。</summary>
class IngestExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit IngestExponentialSmoother(Float64 alpha = 0.5) noexcept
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
/// <summary>数据摄入批处理 域的 IngestHistogramBuckets：等距分桶直方图。</summary>
class IngestHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    IngestHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(125))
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
/// <summary>数据摄入批处理 域的 IngestUniqueCounter：基于指纹表的近似去重计数。</summary>
class IngestUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 125）。</param>
    explicit IngestUniqueCounter(SizeType capacity = 125u) noexcept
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
/// <summary>数据摄入批处理 域的 IngestLeaseManager：时间片租约授予与回收。</summary>
class IngestLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 125）。</param>
    explicit IngestLeaseManager(SizeType maxActive = 125u) noexcept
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
/// <summary>数据摄入批处理 域的 IngestQuotaTracker：周期配额窗口。</summary>
class IngestQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    IngestQuotaTracker(Int64 quota = 125, Int64 windowTicks = 100) noexcept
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
/// <summary>数据摄入批处理 域的 IngestPriorityDeduper：按优先级保留的去重表。</summary>
class IngestPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit IngestPriorityDeduper(SizeType capacity = 125u) noexcept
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
/// <summary>数据摄入批处理 域的 IngestShadowBuffer：读写分离双缓冲。</summary>
class IngestShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit IngestShadowBuffer(SizeType capacity = 125u) noexcept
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
/// <summary>数据摄入批处理 域的 IngestChunkSplitter：定长分块与余量处理。</summary>
class IngestChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit IngestChunkSplitter(SizeType chunkSize = 16) noexcept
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
/// <summary>数据摄入批处理 域的 IngestHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class IngestHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    IngestHashTree() noexcept = default;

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
// 批次 300：Telemetry · 遥测采样统计
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0300
{
/// <summary>遥测采样统计 域的 TelemetryBatchAggregator：按条数预算聚批。</summary>
class TelemetryBatchAggregator final
{
public:
    /// <summary>构造聚批器并指定单批上限。</summary>
    /// <param name="batchSize">单批最大条数。</param>
    explicit TelemetryBatchAggregator(SizeType batchSize = 41u) noexcept
        : batchSize_(batchSize < 41u ? batchSize : 41u) {}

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
/// <summary>遥测采样统计 域的 TelemetryDedupWindow：滑动窗口去重（指纹索引 + 环形淘汰）。</summary>
class TelemetryDedupWindow final
{
public:
    /// <summary>构造去重窗口。</summary>
    /// <param name="capacity">窗口容量。</param>
    explicit TelemetryDedupWindow(SizeType capacity = 41u) noexcept
        : capacity_(capacity < 41u ? capacity : 41u) {}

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
        std::vector<Int64>(static_cast<SizeType>(41u < 4096u ? 41u : 4096u), 0);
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
        std::vector<SizeType>(static_cast<SizeType>(41u < 4096u ? 41u : 4096u), 0);
    /// <summary>窗口起始下标。</summary>
    SizeType head_ = 0;
    /// <summary>当前键数。</summary>
    SizeType count_ = 0;
    /// <summary>重复计数。</summary>
    SizeType duplicates_ = 0;
    /// <summary>唯一计数。</summary>
    SizeType uniques_ = 0;
};
/// <summary>遥测采样统计 域的 TelemetryPercentileTracker：定宽直方图近似分位数。</summary>
class TelemetryPercentileTracker final
{
public:
    /// <summary>构造分位数跟踪器，值域为 [0, 41)。</summary>
    TelemetryPercentileTracker() noexcept = default;

    /// <summary>取得值域上限。</summary>
    /// <returns>最大可统计值。</returns>
    [[nodiscard]] static constexpr Int64 Range() noexcept { return 41; }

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
        if (normalized >= static_cast<UInt64>(41))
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
        for (SizeType i = 0; i < static_cast<SizeType>(41); ++i)
        {
            cumulative += buckets_[i];
            if (cumulative >= target) { return static_cast<Int64>(i); }
        }
        return static_cast<Int64>(41) - 1;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < static_cast<SizeType>(41) ? buckets_[index] : 0u;
    }

    /// <summary>清空全部桶与计数。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < static_cast<SizeType>(41); ++i) { buckets_[i] = 0; }
        total_ = 0;
        overflow_ = 0;
    }

private:
    /// <summary>每个值的计数桶。</summary>
    SizeType buckets_[41] = {};
    /// <summary>总样本数。</summary>
    SizeType total_ = 0;
    /// <summary>溢出样本数。</summary>
    SizeType overflow_ = 0;
};
/// <summary>遥测采样统计 域的 TelemetryLeakyBucket：漏桶整形（按时间滴漏）。</summary>
class TelemetryLeakyBucket final
{
public:
    /// <summary>构造漏桶。</summary>
    /// <param name="capacity">桶容量（41 为上限）。</param>
    /// <param name="leakPerTick">每次 Tick 漏掉的量。</param>
    TelemetryLeakyBucket(SizeType capacity = 41u, Int64 leakPerTick = 1)
        : capacity_(static_cast<Int64>(capacity < 41u ? capacity : 41u)),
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
/// <summary>遥测采样统计 域的 TelemetryWeightedRoundRobin：加权轮询选择器。</summary>
class TelemetryWeightedRoundRobin final
{
public:
    /// <summary>构造空选择器。</summary>
    TelemetryWeightedRoundRobin() noexcept = default;

    /// <summary>登记一个候选及其权重；超过上限返回 false。</summary>
    /// <param name="weight">正整数权重。</param>
    /// <returns>登记成功返回 true。</returns>
    bool Add(SizeType weight)
    {
        if (weight == 0 || candidates_.size() >= 41u) { return false; }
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
/// <summary>遥测采样统计 域的 TelemetryRingJournal：带序号的环形追加日志。</summary>
class TelemetryRingJournal final
{
public:
    /// <summary>构造环形日志。</summary>
    /// <param name="capacity">环形槽数。</param>
    explicit TelemetryRingJournal(SizeType capacity = 41u) noexcept
        : capacity_(capacity < 41u ? capacity : 41u) {}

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
    std::vector<Int64> slots_ = std::vector<Int64>(static_cast<SizeType>(41u < 4096u ? 41u : 4096u), 0);
    /// <summary>最新序号。</summary>
    UInt64 latest_ = 0;
    /// <summary>已填充槽数。</summary>
    SizeType filled_ = 0;
    /// <summary>覆盖计数。</summary>
    SizeType overwritten_ = 0;
};
/// <summary>遥测采样统计 域的 TelemetryDeltaEncoder：Delta + ZigZag 变长字节流编解码。</summary>
class TelemetryDeltaEncoder final
{
public:
    /// <summary>构造编解码器。</summary>
    TelemetryDeltaEncoder() noexcept = default;

    /// <summary>取得编码输出字节数（上次 Encode 的结果长度）。</summary>
    /// <returns>字节长度。</returns>
    [[nodiscard]] SizeType LastEncodedBytes() const noexcept { return lastBytes_; }

    /// <summary>把整数序列编码为 delta + zigzag + varint 字节流。</summary>
    /// <param name="values">输入序列（长度不超过 41）。</param>
    /// <param name="output">输出字节容器。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] bool Encode(const std::vector<Int64>& values,
                              std::vector<UInt8>& output) const
    {
        output.clear();
        if (values.size() > 41u) { return false; }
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
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 41u; }

private:
    /// <summary>上次编码字节长度。</summary>
    SizeType lastBytes_ = 0;
};
/// <summary>遥测采样统计 域的 TelemetryBitPacker：定宽位打包与解包。</summary>
class TelemetryBitPacker final
{
public:
    /// <summary>构造位打包器。</summary>
    TelemetryBitPacker() noexcept = default;

    /// <summary>取得单批元素上限。</summary>
    /// <returns>元素上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxElements() noexcept { return 41u; }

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
        if (bits == 0 || bits > 32 || values.size() > 41u) { return false; }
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
        if (bits == 0 || bits > 32 || count > 41u) { return false; }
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
/// <summary>遥测采样统计 域的 TelemetryRunLengthCodec：字节游程编码与解码。</summary>
class TelemetryRunLengthCodec final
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
    TelemetryRunLengthCodec() noexcept = default;

    /// <summary>取得输入长度上限。</summary>
    /// <returns>长度上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxInput() noexcept { return 41u; }

    /// <summary>对字节序列做游程编码。</summary>
    /// <param name="data">输入字节。</param>
    /// <param name="runs">输出游程列表。</param>
    /// <returns>编码成功返回 true。</returns>
    [[nodiscard]] static bool Encode(const std::vector<UInt8>& data,
                                     std::vector<Run>& runs)
    {
        runs.clear();
        if (data.size() > 41u) { return false; }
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
        return output.size() <= 41u;
    }

    /// <summary>计算压缩后的游程条目数。</summary>
    /// <param name="runs">游程列表。</param>
    /// <returns>条目数。</returns>
    [[nodiscard]] static SizeType EncodedSize(const std::vector<Run>& runs) noexcept
    {
        return runs.size() * 2u;
    }
};
/// <summary>遥测采样统计 域的 TelemetryTopKSelector：有界 Top-K 大顶堆。</summary>
class TelemetryTopKSelector final
{
public:
    /// <summary>构造 Top-K 选择器。</summary>
    /// <param name="k">保留的最大条数（不超过 41）。</param>
    explicit TelemetryTopKSelector(SizeType k = 8) noexcept
        : k_(k < 41u ? k : 41u) {}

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
/// <summary>遥测采样统计 域的 TelemetryMovingVariance：流式均值与方差（sum/sumSq 单遍累加）。</summary>
class TelemetryMovingVariance final
{
public:
    /// <summary>构造统计器。</summary>
    TelemetryMovingVariance() noexcept = default;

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
    void Merge(const TelemetryMovingVariance& other)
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
/// <summary>遥测采样统计 域的 TelemetryExponentialSmoother：指数加权滑动平均。</summary>
class TelemetryExponentialSmoother final
{
public:
    /// <summary>构造平滑器。</summary>
    /// <param name="alpha">平滑系数（0..1，越大越跟随新样本）。</param>
    explicit TelemetryExponentialSmoother(Float64 alpha = 0.5) noexcept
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

    /// <summary>取得平滑上限（与 41 对齐的文档常量）。</summary>
    /// <returns>名义上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxSamples() noexcept { return 41u; }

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
/// <summary>遥测采样统计 域的 TelemetryHistogramBuckets：等距分桶直方图。</summary>
class TelemetryHistogramBuckets final
{
public:
    /// <summary>构造直方图。</summary>
    /// <param name="lower">下界（含）。</param>
    /// <param name="upper">上界（不含）。</param>
    TelemetryHistogramBuckets(Float64 lower = 0.0, Float64 upper = static_cast<Float64>(41))
        : lower_(lower), upper_(upper > lower ? upper : lower + 1.0)
    {
        width_ = (upper_ - lower_) / static_cast<Float64>(41);
    }

    /// <summary>取得桶数量。</summary>
    /// <returns>桶数。</returns>
    [[nodiscard]] static constexpr SizeType BucketCount() noexcept { return 41u; }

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
        if (index >= 41u) { index = 41u - 1u; }
        ++buckets_[index];
        ++inner_;
    }

    /// <summary>取得指定桶计数。</summary>
    /// <param name="index">桶下标。</param>
    /// <returns>计数；越界返回 0。</returns>
    [[nodiscard]] SizeType BucketAt(SizeType index) const noexcept
    {
        return index < 41u ? buckets_[index] : 0u;
    }

    /// <summary>取得最高桶计数。</summary>
    /// <returns>峰值计数。</returns>
    [[nodiscard]] SizeType Peak() const noexcept
    {
        SizeType best = 0;
        for (SizeType i = 0; i < 41u; ++i)
        {
            if (buckets_[i] > best) { best = buckets_[i]; }
        }
        return best;
    }

    /// <summary>清空直方图。</summary>
    void Clear() noexcept
    {
        for (SizeType i = 0; i < 41u; ++i) { buckets_[i] = 0; }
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
    SizeType buckets_[41] = {};
    /// <summary>桶内样本数。</summary>
    SizeType inner_ = 0;
    /// <summary>下溢样本数。</summary>
    SizeType under_ = 0;
    /// <summary>上溢样本数。</summary>
    SizeType over_ = 0;
};
/// <summary>遥测采样统计 域的 TelemetryUniqueCounter：基于指纹表的近似去重计数。</summary>
class TelemetryUniqueCounter final
{
public:
    /// <summary>构造去重计数器。</summary>
    /// <param name="capacity">指纹槽数（不超过 41）。</param>
    explicit TelemetryUniqueCounter(SizeType capacity = 41u) noexcept
        : capacity_(capacity < 41u ? capacity : 41u) {}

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
    std::vector<UInt64> slots_ = std::vector<UInt64>(41u < 4096u ? 41u : 4096u, 0);
    /// <summary>占用标记。</summary>
    std::vector<UInt8> used_ = std::vector<UInt8>(41u < 4096u ? 41u : 4096u, 0);
    /// <summary>唯一指纹数。</summary>
    SizeType unique_ = 0;
    /// <summary>喂入总数。</summary>
    SizeType total_ = 0;
    /// <summary>饱和标记。</summary>
    bool saturated_ = false;
};
/// <summary>遥测采样统计 域的 TelemetryLeaseManager：时间片租约授予与回收。</summary>
class TelemetryLeaseManager final
{
public:
    /// <summary>构造租约管理器。</summary>
    /// <param name="maxActive">最大并发租约数（不超过 41）。</param>
    explicit TelemetryLeaseManager(SizeType maxActive = 41u) noexcept
        : maxActive_(maxActive < 41u ? maxActive : 41u) {}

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
/// <summary>遥测采样统计 域的 TelemetryQuotaTracker：周期配额窗口。</summary>
class TelemetryQuotaTracker final
{
public:
    /// <summary>构造配额跟踪器。</summary>
    /// <param name="quota">每窗口配额。</param>
    /// <param name="windowTicks">窗口长度（tick 数）。</param>
    TelemetryQuotaTracker(Int64 quota = 41, Int64 windowTicks = 100) noexcept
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
/// <summary>遥测采样统计 域的 TelemetryPriorityDeduper：按优先级保留的去重表。</summary>
class TelemetryPriorityDeduper final
{
public:
    /// <summary>构造去重表。</summary>
    /// <param name="capacity">容量上限。</param>
    explicit TelemetryPriorityDeduper(SizeType capacity = 41u) noexcept
        : capacity_(capacity < 41u ? capacity : 41u) {}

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
/// <summary>遥测采样统计 域的 TelemetryShadowBuffer：读写分离双缓冲。</summary>
class TelemetryShadowBuffer final
{
public:
    /// <summary>构造双缓冲。</summary>
    /// <param name="capacity">单侧容量。</param>
    explicit TelemetryShadowBuffer(SizeType capacity = 41u) noexcept
        : capacity_(capacity < 41u ? capacity : 41u) {}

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
/// <summary>遥测采样统计 域的 TelemetryChunkSplitter：定长分块与余量处理。</summary>
class TelemetryChunkSplitter final
{
public:
    /// <summary>构造分块器。</summary>
    /// <param name="chunkSize">块大小。</param>
    explicit TelemetryChunkSplitter(SizeType chunkSize = 16) noexcept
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
        if (text.Length() > 41u) { return chunks; }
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
/// <summary>遥测采样统计 域的 TelemetryHashTree：FNV 二叉哈希树（16 叶内）。</summary>
class TelemetryHashTree final
{
public:
    /// <summary>构造哈希树。</summary>
    TelemetryHashTree() noexcept = default;

    /// <summary>取得最大叶子数。</summary>
    /// <returns>叶子上限。</returns>
    [[nodiscard]] static constexpr SizeType MaxLeaves() noexcept { return 41u; }

    /// <summary>设置叶子数据并计算其指纹。</summary>
    /// <param name="index">叶子下标。</param>
    /// <param name="value">整数值。</param>
    /// <returns>设置成功返回 true。</returns>
    bool SetLeaf(SizeType index, Int64 value)
    {
        if (index >= 41u) { return false; }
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
        return index < 41u ? leaves_[index] : 0u;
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
    UInt64 leaves_[41] = {};
    /// <summary>内部节点缓冲（分层存放）。</summary>
    UInt64 nodes_[41 * 2u] = {};
    /// <summary>叶子数。</summary>
    SizeType leafCount_ = 0;
    /// <summary>根指纹。</summary>
    UInt64 root_ = 0;
    /// <summary>是否已构建。</summary>
    bool built_ = false;
};
}

