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
#include "../Batches/B0001_B0010.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <numeric>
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
        Begin();
        for (SizeType i = 0; i < Count; ++i)
        {
            ++buckets[static_cast<SizeType>(rng() & 0xFFu)];
        }
        const double base = EndNs(Count);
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

    std::printf("=== done ===\n");
    return 0;
}
