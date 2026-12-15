// ============================================================================
//  bench/ASL_CompressionBenchmark.cpp
//  第319批压缩基准：rANS / LZ4 块 / 自适应算术编码
//
//  用法：./build.sh compressbench
// ============================================================================

#include "../ASL/Compression/RansCoder.h"
#include "../ASL/Compression/Lz4Block.h"
#include "../ASL/Compression/RangeCoder.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace ASL;
using namespace ASL::Compression;

namespace
{
    using Clock = std::chrono::high_resolution_clock;
    std::uint64_t g_sink = 0;

    std::uint64_t NowNanoseconds()
    {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                Clock::now().time_since_epoch()).count());
    }

    template <typename Function>
    double MeasureMilliseconds(Function&& function, int iterations)
    {
        for (int i = 0; i < 2; ++i) { function(); }
        const std::uint64_t begin = NowNanoseconds();
        for (int i = 0; i < iterations; ++i) { function(); }
        const std::uint64_t end = NowNanoseconds();
        return static_cast<double>(end - begin) / 1.0e6 / static_cast<double>(iterations);
    }

    std::vector<UInt8> MakeText(size_t size)
    {
        const char* words[] = {"the ", "quick ", "brown ", "fox ", "jumps ",
                               "over ", "lazy ", "dog ", "compression ", "entropy "};
        std::vector<UInt8> data;
        data.reserve(size);
        unsigned state = 12345;
        while (data.size() < size)
        {
            state = state * 1664525u + 1013904223u;
            const char* word = words[(state >> 16) % 10];
            const size_t length = std::strlen(word);
            for (size_t i = 0; i < length && data.size() < size; ++i)
            {
                data.push_back(static_cast<UInt8>(word[i]));
            }
        }
        return data;
    }
}  // namespace

int main()
{
    const std::vector<UInt8> text = MakeText(1 << 20);
    const double megabytes = static_cast<double>(text.size()) / 1.0e6;

    {
        RansModel model;
        if (!RansCoder::BuildModel(text.data(), text.size(), model)) { return 1; }
        const auto encoded = RansCoder::Encode(text.data(), text.size(), model);
        std::vector<UInt8> decoded;
        if (!RansCoder::Decode(encoded.data(), encoded.size(), text.size(), model, decoded)
            || decoded != text)
        {
            std::printf("[compressbench] rANS 往返失败\n");
            return 1;
        }
        const double encodeMs = MeasureMilliseconds([&]()
        {
            g_sink += RansCoder::Encode(text.data(), text.size(), model).size();
        }, 8);
        const double decodeMs = MeasureMilliseconds([&]()
        {
            if (!RansCoder::Decode(encoded.data(), encoded.size(), text.size(), model,
                                   decoded))
            {
                g_sink += 1;
            }
            g_sink += decoded.size();
        }, 8);
        std::printf("rANS 1MB : 压缩 %7.1f MB/s | 解压 %7.1f MB/s | 比率 %5.2f%%\n",
                    megabytes / (encodeMs / 1000.0), megabytes / (decodeMs / 1000.0),
                    100.0 * static_cast<double>(encoded.size()) / text.size());
    }

    {
        const auto encoded = Lz4Block::Compress(text.data(), text.size());
        std::vector<UInt8> decoded;
        if (!Lz4Block::Decompress(encoded.data(), encoded.size(), text.size(), decoded)
            || decoded != text)
        {
            std::printf("[compressbench] LZ4 往返失败\n");
            return 1;
        }
        const double encodeMs = MeasureMilliseconds([&]()
        {
            g_sink += Lz4Block::Compress(text.data(), text.size()).size();
        }, 8);
        const double decodeMs = MeasureMilliseconds([&]()
        {
            if (!Lz4Block::Decompress(encoded.data(), encoded.size(), text.size(), decoded))
            {
                g_sink += 1;
            }
            g_sink += decoded.size();
        }, 8);
        std::printf("LZ4  1MB : 压缩 %7.1f MB/s | 解压 %7.1f MB/s | 比率 %5.2f%%\n",
                    megabytes / (encodeMs / 1000.0), megabytes / (decodeMs / 1000.0),
                    100.0 * static_cast<double>(encoded.size()) / text.size());
    }

    {
        const auto encoded = RangeCoder::Encode(text.data(), text.size());
        std::vector<UInt8> decoded;
        if (!RangeCoder::Decode(encoded.data(), encoded.size(), text.size(), decoded)
            || decoded != text)
        {
            std::printf("[compressbench] 算术编码往返失败\n");
            return 1;
        }
        const double encodeMs = MeasureMilliseconds([&]()
        {
            g_sink += RangeCoder::Encode(text.data(), text.size()).size();
        }, 4);
        const double decodeMs = MeasureMilliseconds([&]()
        {
            if (!RangeCoder::Decode(encoded.data(), encoded.size(), text.size(), decoded))
            {
                g_sink += 1;
            }
            g_sink += decoded.size();
        }, 4);
        std::printf("Range 1MB: 压缩 %7.1f MB/s | 解压 %7.1f MB/s | 比率 %5.2f%%\n",
                    megabytes / (encodeMs / 1000.0), megabytes / (decodeMs / 1000.0),
                    100.0 * static_cast<double>(encoded.size()) / text.size());
    }

    std::printf("sink=%llu\n", static_cast<unsigned long long>(g_sink));
    return 0;
}
