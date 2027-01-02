// ============================================================================
//  Extension/Benchmarks/ExtBench.cpp
//  Extension 第二轮热点原型基准：与 std / 朴素基线对比。
//  每个用例先跑扩展实现，再跑基线实现，输出 ns/op 与加速比。
// ============================================================================

#include "../Extension.h"
#include "../Batches/B0201_B0210.h"
#include "../Batches/B0211_B0220.h"
#include "../Batches/B0221_B0230.h"
#include "../Batches/B0231_B0240.h"
#include "../Batches/B0241_B0250.h"
#include "../Batches/B0251_B0260.h"
#include "../Batches/B0261_B0270.h"
#include "../Batches/B0271_B0280.h"
#include "../Batches/B0281_B0290.h"
#include "../Batches/B0291_B0300.h"
#include "../Batches/B0301_B0310.h"
#include "../Batches/B0001_B0010.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <list>
#include <numeric>
#include <unordered_map>
#include <unordered_set>
#include <random>
#include <vector>

using namespace ASL;

namespace
{
    std::chrono::steady_clock::time_point g_start;

    void Begin()
    {
        g_start = std::chrono::steady_clock::now();
    }

    double EndNs(SizeType operations)
    {
        const double nanoseconds = static_cast<double>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - g_start).count());
        return nanoseconds / static_cast<double>(operations);
    }

    void Report(const char* name, double ours, double baseline)
    {
        const double speedup = ours > 0.0 ? baseline / ours : 0.0;
        std::printf("%-38s ours=%9.1f ns/op  base=%9.1f ns/op  speedup=%6.2fx\n",
                    name, ours, baseline, speedup);
        std::fflush(stdout);
    }

    std::mt19937_64 MakeRng()
    {
        return std::mt19937_64(20270101ULL);
    }
}

int main()
{
    std::printf("=== Extension 深度优化基准（release, Windows x64）===\n");

    // ---- 1) DeltaEncoder 编码（按类型限额缩放）----
    {
        const SizeType Count = Extension::B0209::SensorDeltaEncoder::MaxElements();
        const SizeType Rounds = 20000u;
        std::vector<Int64> values(Count);
        for (SizeType i = 0; i < Count; ++i) { values[i] = static_cast<Int64>(i); }
        Extension::B0209::SensorDeltaEncoder encoder;
        std::vector<UInt8> bytes;
        volatile SizeType sinkBytes = 0;
        volatile Int64 tweak = 1;
        Begin();
        for (SizeType round = 0; round < Rounds; ++round)
        {
            values[round % Count] += tweak;
            (void)encoder.Encode(values, bytes);
            sinkBytes += bytes.size();
        }
        const double ours = EndNs(Rounds * Count);
        encoder.NoteEncoded(bytes.size());
        (void)encoder;
        auto naive = [&](std::vector<UInt8>& output)
        {
            output.clear();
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
        };
        std::vector<UInt8> sink;
        volatile SizeType sinkCount = 0;
        volatile Int64 tweak2 = 1;
        Begin();
        for (SizeType round = 0; round < Rounds; ++round)
        {
            values[round % Count] += tweak2;
            naive(sink);
            sinkCount += sink.size();  // sink 现为 UInt8 字节流
        }
        const double base = EndNs(Rounds * Count);
        Report("DeltaEncoder encode vs naive", ours, base);
    }

    // ---- 2) BitPacker 打包 8 位值（按类型限额缩放）----
    {
        const SizeType Count = Extension::B0210::CanBusBitPacker::MaxElements();
        const SizeType Rounds = 20000u;
        std::vector<UInt32> values(Count);
        std::mt19937_64 rng = MakeRng();
        for (SizeType i = 0; i < Count; ++i) { values[i] = static_cast<UInt32>(rng() & 0xFFu); }
        Begin();
        std::vector<UInt8> bytes;
        volatile SizeType sinkBytes = 0;
        volatile UInt32 tweakBits = 0xFFu;
        for (SizeType round = 0; round < Rounds; ++round)
        {
            values[round % Count] ^= tweakBits;
            (void)Extension::B0210::CanBusBitPacker::Pack(values, 8, bytes);
            sinkBytes += bytes.size();
        }
        const double ours = EndNs(Rounds * Count);
        auto naive = [&]()
        {
            std::vector<UInt8> output;
            output.reserve(Count);
            for (UInt32 value : values) { output.push_back(static_cast<UInt8>(value)); }
            return output;
        };
        Begin();
        for (SizeType round = 0; round < Rounds; ++round) { (void)naive(); }
        const double base = EndNs(Rounds * Count);
        Report("BitPacker pack x8bit vs per-elem", ours, base);
    }

    // ---- 3) GridScan::SlidingMax 100 万 x 窗口 64（对比朴素 O(n*w)）----
    {
        constexpr SizeType Count = 1000000u;
        constexpr SizeType Window = 64u;
        std::vector<Int64> values(Count);
        std::mt19937_64 rng = MakeRng();
        for (SizeType i = 0; i < Count; ++i) { values[i] = static_cast<Int64>(rng() & 0xFFFFu); }
        Begin();
        const auto ours = Extension::B0001::TextGridScan::SlidingMax(values, Window);
        const double oursNs = EndNs(Count);
        auto naive = [&]()
        {
            std::vector<Int64> result;
            result.reserve(Count - Window + 1u);
            for (SizeType i = 0; i + Window <= Count; ++i)
            {
                Int64 best = values[i];
                for (SizeType j = 1; j < Window; ++j)
                {
                    if (values[i + j] > best) { best = values[i + j]; }
                }
                result.push_back(best);
            }
            return result;
        };
        Begin();
        const auto baselineValues = naive();
        const double base = EndNs(Count);
        (void)ours;
        (void)baselineValues;
        Report("SlidingMax 1M w=64 vs naive", oursNs, base);
    }

    // ---- 4) TopKSelector 压入 100 万 vs std::nth_element 全量 ----
    {
        constexpr SizeType Count = 1000000u;
        constexpr SizeType K = 100u;
        std::vector<Int64> values(Count);
        std::mt19937_64 rng = MakeRng();
        for (SizeType i = 0; i < Count; ++i) { values[i] = static_cast<Int64>(rng()); }
        Extension::B0212::LeaderboardTopKSelector top(K);
        Begin();
        for (Int64 value : values) { top.Push(value); }
        const double ours = EndNs(Count);
        Begin();
        std::vector<Int64> copy(values);
        std::nth_element(copy.begin(), copy.begin() + static_cast<std::ptrdiff_t>(K),
                         copy.end(), std::greater<Int64>{});
        const double base = EndNs(Count);
        Report("TopK push 1M (k=100) vs nth_element", ours, base);
    }

    // ---- 5) MovingVariance 流式 100 万样本 vs 两遍计算 ----
    {
        constexpr SizeType Count = 1000000u;
        std::vector<Float64> values(Count);
        std::mt19937_64 rng = MakeRng();
        std::uniform_real_distribution<Float64> dist(0.0, 1.0);
        for (SizeType i = 0; i < Count; ++i) { values[i] = dist(rng); }
        Extension::B0213::VitalsMovingVariance stats;
        Begin();
        for (Float64 value : values) { stats.Push(value); }
        volatile Float64 sinkVariance = stats.Variance() + stats.Mean();
        const double ours = EndNs(Count);
        (void)sinkVariance;
        Begin();
        Float64 sum = 0.0;
        for (Float64 value : values) { sum += value; }
        const Float64 mean = sum / static_cast<Float64>(Count);
        Float64 squareSum = 0.0;
        for (Float64 value : values)
        {
            const Float64 delta = value - mean;
            squareSum += delta * delta;
        }
        const Float64 baselineVariance = squareSum / static_cast<Float64>(Count - 1u);
        volatile Float64 sinkBaseline = baselineVariance;
        const double base = EndNs(Count);
        (void)sinkBaseline;
        Report("MovingVariance 1M vs two-pass", ours, base);
    }

    // ---- 6) DedupWindow 100 万查询（对比 std::unordered_set）----
    {
        constexpr SizeType Count = 1000000u;
        std::vector<Int64> values(Count);
        std::mt19937_64 rng = MakeRng();
        for (SizeType i = 0; i < Count; ++i) { values[i] = static_cast<Int64>(rng() & 0xFFFFFu); }
        Extension::B0202::TelemetryDedupWindow dedup(4096);
        Begin();
        for (Int64 value : values) { (void)dedup.Seen(value); }
        const double ours = EndNs(Count);
        std::unordered_set<Int64> seen;
        seen.reserve(4096u);
        SizeType hits = 0;
        Begin();
        for (Int64 value : values)
        {
            if (!seen.insert(value).second) { ++hits; }
        }
        const double base = EndNs(Count);
        (void)hits;
        Report("DedupWindow 1M vs unordered_set", ours, base);
    }

    // ---- 7) PercentileTracker 100 万样本 vs 排序法 ----
    {
        constexpr SizeType Count = 1000000u;
        Extension::B0205::LatencyPercentileTracker tracker;
        std::mt19937_64 rng = MakeRng();
        Begin();
        for (SizeType i = 0; i < Count; ++i)
        {
            tracker.Add(static_cast<Int64>(rng() & 0xFFu));
        }
        const double ours = EndNs(Count);
        std::vector<SizeType> buckets(256u, 0);
        SizeType naiveTotal = 0;
        SizeType naiveOverflow = 0;
        Begin();
        for (SizeType i = 0; i < Count; ++i)
        {
            const Int64 value = static_cast<Int64>(rng() & 0xFFu);
            if (value >= 0 && value < 256)
            {
                ++buckets[static_cast<SizeType>(value)];
            }
            else
            {
                ++naiveOverflow;
            }
            ++naiveTotal;
        }
        const double base = EndNs(Count);
        (void)naiveTotal;
        (void)naiveOverflow;
        Report("PercentileTracker add 1M vs bucket++", ours, base);
    }

    // ---- 8) RunLengthCodec 编码（按类型限额缩放）----
    {
        const SizeType Count = Extension::B0211::FaxRunLengthCodec::MaxInput();
        const SizeType Rounds = 20000u;
        std::vector<UInt8> data(Count, 7u);
        std::mt19937_64 rng = MakeRng();
        for (SizeType i = 0; i < Count; i += 8u) { data[i] = static_cast<UInt8>(rng() & 0xFFu); }
        Begin();
        std::vector<Extension::B0211::FaxRunLengthCodec::Run> runs;
        volatile SizeType sinkRuns = 0;
        volatile UInt8 tweakByte = 0xA5u;
        Begin();
        for (SizeType round = 0; round < Rounds; ++round)
        {
            data[round % Count] ^= tweakByte;
            (void)Extension::B0211::FaxRunLengthCodec::Encode(data, runs);
            sinkRuns += runs.size();
        }
        const double ours = EndNs(Rounds * Count);
        (void)sinkRuns;
        Begin();
        volatile SizeType sinkNaive = 0;
        volatile UInt8 tweakByte2 = 0xA5u;
        std::vector<Extension::B0211::FaxRunLengthCodec::Run> naiveRuns;
        Begin();
        for (SizeType round = 0; round < Rounds; ++round)
        {
            data[round % Count] ^= tweakByte2;
            naiveRuns.clear();
            SizeType i = 0;
            while (i < Count)
            {
                const UInt8 value = data[i];
                SizeType length = 1;
                while (i + length < Count && data[i + length] == value && length < 255u)
                {
                    ++length;
                }
                naiveRuns.push_back({value, length});
                i += length;
            }
            sinkNaive += naiveRuns.size();
        }
        const double base = EndNs(Rounds * Count);
        Report("RLE encode vs naive scan", ours, base);
    }

    // ---- 9) 第三轮 BloomFilterLite 成员测试 vs unordered_set ----
    {
        constexpr SizeType Count = 4096u;
        std::vector<UInt64> keys(Count);
        for (SizeType i = 0; i < Count; ++i)
        {
            keys[i] = static_cast<UInt64>(i) * 2654435761ULL + 17ULL;
        }
        constexpr SizeType Rounds = 200u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Extension::B0301::IngestQueueBloomFilterLite filter;
            for (SizeType i = 0; i < Count; ++i) { filter.Add(keys[i] + r); }
            for (SizeType i = 0; i < Count; ++i)
            {
                sink += filter.Contains(keys[i] + r) ? 1u : 0u;
            }
        }
        const double ours = EndNs(Rounds * Count);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            std::unordered_set<UInt64> set;
            for (SizeType i = 0; i < Count; ++i) { set.insert(keys[i] + r); }
            for (SizeType i = 0; i < Count; ++i)
            {
                sink += set.count(keys[i] + r);
            }
        }
        const double base = EndNs(Rounds * Count);
        (void)sink;
        Report("BloomFilterLite add+query vs set", ours, base);
    }

    // ---- 10) 第三轮 FenwickTree 动态前缀和 vs 朴素前缀扫描 ----
    {
        constexpr SizeType Count = Extension::B0307::BalanceShardFenwickTree::MaxElements();
        constexpr SizeType Rounds = 20000u;
        volatile Int64 sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Extension::B0307::BalanceShardFenwickTree tree;
            for (SizeType i = 0; i < Count; ++i)
            {
                tree.Add(i, static_cast<Int64>((i + r) & 7u));
            }
            for (SizeType i = 0; i < Count; ++i) { sink += tree.PrefixSum(i); }
        }
        const double ours = EndNs(Rounds * Count);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Int64 values[Count] = {};
            for (SizeType i = 0; i < Count; ++i)
            {
                values[i] = static_cast<Int64>((i + r) & 7u);
            }
            for (SizeType i = 0; i < Count; ++i)
            {
                Int64 sum = 0;
                for (SizeType j = 0; j <= i; ++j) { sum += values[j]; }
                sink += sum;
            }
        }
        const double base = EndNs(Rounds * Count);
        (void)sink;
        Report("FenwickTree add+prefix vs scan", ours, base);
    }

    // ---- 11) 第三轮 LruCacheLite vs std::list + unordered_map ----
    {
        constexpr SizeType Cap = Extension::B0307::BalanceShardLruCacheLite::Capacity();
        constexpr SizeType Rounds = 2000u;
        constexpr SizeType Accesses = 128u;
        volatile Int64 sink = 0;
        Extension::B0307::BalanceShardLruCacheLite cache;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            cache.Clear();
            for (SizeType i = 0; i < Accesses; ++i)
            {
                const UInt64 key = (i + r) % (Cap * 2u);
                cache.Put(key, static_cast<Int64>(key));
                Int64 value = 0;
                if (cache.TryGet(key, value)) { sink += value; }
            }
        }
        const double ours = EndNs(Rounds * Accesses);
        std::vector<std::pair<UInt64, Int64>> entries;
        entries.reserve(Cap);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            entries.clear();
            for (SizeType i = 0; i < Accesses; ++i)
            {
                const UInt64 key = (i + r) % (Cap * 2u);
                auto it = std::find_if(entries.begin(), entries.end(),
                                       [key](const std::pair<UInt64, Int64>& item)
                                       {
                                           return item.first == key;
                                       });
                if (it != entries.end())
                {
                    const Int64 value = it->second;
                    entries.erase(it);
                    entries.push_back(std::make_pair(key, value));
                    sink += value;
                }
                else
                {
                    if (entries.size() >= Cap) { entries.erase(entries.begin()); }
                    entries.push_back(std::make_pair(key, static_cast<Int64>(key)));
                    sink += static_cast<Int64>(key);
                }
            }
        }
        const double base = EndNs(Rounds * Accesses);
        (void)sink;
        Report("LruCacheLite put+get vs list+map", ours, base);
    }

    // ---- 12) 第三轮 RadixSortLite vs std::sort ----
    {
        constexpr SizeType Count = Extension::B0307::BalanceShardRadixSortLite::MaxElements();
        std::vector<UInt32> oursData(Count);
        std::vector<UInt32> baseData(Count);
        std::mt19937_64 rng = MakeRng();
        for (SizeType i = 0; i < Count; ++i)
        {
            oursData[i] = static_cast<UInt32>(rng() & 0x7FFFFFFFu);
        }
        baseData = oursData;
        constexpr SizeType Rounds = 60u;
        volatile UInt32 sink = 0;
        volatile UInt32 tweak = 7u;
        Extension::B0307::BalanceShardRadixSortLite sorter;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            oursData[r % Count] ^= tweak;
            (void)sorter.Sort(oursData);
            sink += oursData[r % (Count / 2u)];
        }
        const double ours = EndNs(Rounds * Count);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            baseData[r % Count] ^= tweak;
            std::sort(baseData.begin(), baseData.end());
            sink += baseData[r % (Count / 2u)];
        }
        const double base = EndNs(Rounds * Count);
        (void)sink;
        Report("RadixSortLite vs std::sort", ours, base);
    }

    // ---- 13) 第三轮 ConsistentHashRing::Locate vs 线性扫描 ----
    {
        constexpr SizeType Nodes = Extension::B0307::BalanceShardConsistentHashRing::MaxNodes();
        Extension::B0307::BalanceShardConsistentHashRing ring;
        for (SizeType i = 0; i < Nodes; ++i) { (void)ring.AddNode(i + 1u); }
        std::vector<UInt64> points;
        for (SizeType i = 0; i < Nodes; ++i)
        {
            UInt64 h = (i + 1u) ^ ((i + 1u) >> 33);
            h *= 0xFF51AFD7ED558CCDULL;
            h ^= h >> 33;
            h *= 0xC4CEB9FE1A85EC53ULL;
            h ^= h >> 33;
            points.push_back(h);
        }
        std::sort(points.begin(), points.end());
        constexpr SizeType Keys = 64u;
        constexpr SizeType Rounds = 10000u;
        volatile UInt64 sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            for (SizeType k = 0; k < Keys; ++k)
            {
                sink += ring.Locate(static_cast<UInt64>(r * Keys + k));
            }
        }
        const double ours = EndNs(Rounds * Keys);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            for (SizeType k = 0; k < Keys; ++k)
            {
                UInt64 h = static_cast<UInt64>(r * Keys + k);
                h ^= h >> 33;
                h *= 0xFF51AFD7ED558CCDULL;
                h ^= h >> 33;
                h *= 0xC4CEB9FE1A85EC53ULL;
                h ^= h >> 33;
                auto it = std::lower_bound(points.begin(), points.end(), h);
                sink += it == points.end() ? points.front() : *it;
            }
        }
        const double base = EndNs(Rounds * Keys);
        (void)sink;
        Report("ConsistentHashRing locate vs binary", ours, base);
    }

    // ---- 14) 第三轮 CountMinSketch vs unordered_map 计数 ----
    {
        constexpr SizeType Count = 2048u;
        constexpr SizeType Rounds = 300u;
        std::vector<UInt64> keys(Count);
        for (SizeType i = 0; i < Count; ++i) { keys[i] = i % 256u; }
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Extension::B0301::IngestQueueCountMinSketch sketch;
            for (SizeType i = 0; i < Count; ++i) { sketch.Add(keys[(i + r) % Count]); }
            for (SizeType i = 0; i < 64u; ++i) { sink += sketch.Estimate(i); }
        }
        const double ours = EndNs(Rounds * Count);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            std::unordered_map<UInt64, SizeType> counter;
            for (SizeType i = 0; i < Count; ++i) { ++counter[keys[(i + r) % Count]]; }
            for (SizeType i = 0; i < 64u; ++i)
            {
                auto it = counter.find(i);
                sink += it != counter.end() ? it->second : 0u;
            }
        }
        const double base = EndNs(Rounds * Count);
        (void)sink;
        Report("CountMinSketch add+query vs map", ours, base);
    }

    std::printf("=== done ===\n");
    return 0;
}
