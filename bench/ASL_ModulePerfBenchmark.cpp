// ============================================================================
//  bench/ASL_ModulePerfBenchmark.cpp
//  54 模块逐模块性能内核 A/B 基准（基线参考实现 vs 优化内核）
//
//  用法：./build.sh moduleperfbench [ > Docs/Benchmarks/MODULE_PERF.tsv ]
//  输出：module\tmethod\tbaseline_us\topt_us\tspeedup
// ============================================================================

#include "../ASL/ASL.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

using namespace ASL;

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
    double BestMilliseconds(Function&& function, int repetitions)
    {
        double best = 1.0e300;
        for (int i = 0; i < repetitions; ++i)
        {
            const std::uint64_t begin = NowNanoseconds();
            function();
            const std::uint64_t end = NowNanoseconds();
            const double milliseconds = static_cast<double>(end - begin) / 1.0e6;
            if (milliseconds < best) { best = milliseconds; }
        }
        return best;
    }

    void FillBenchBytes(UInt8* data, SizeType n, UInt8 seed)
    {
        for (SizeType i = 0; i < n; ++i)
        {
            data[i] = static_cast<UInt8>((i * 31 + seed + (i >> 3)) & 0xFF);
        }
    }
}

inline SizeType ToolArgKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline SizeType ToolArgKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline UInt64 ToolArgKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 ToolArgKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void SequencePerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline int SequencePerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline SizeType SequencePerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline SizeType GenomePerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline UInt64 GenomePerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 GenomePerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline SizeType GenomePerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline SizeType BufferPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline void BufferPerfKernelsEncodeHexReference(const UInt8* src, SizeType length, char* dst)
{
if (src == nullptr || dst == nullptr || length == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    std::snprintf(dst + 2 * i, 3, "%02X", static_cast<unsigned>(src[i]));
}}

inline UInt64 BufferPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 BufferPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline UInt64 CacheKeyPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 CacheKeyPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void CacheKeyPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline SizeType CacheKeyPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline SizeType ChannelPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline int ChannelPerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline UInt64 ChannelPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 ChannelPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void CodeTextPerfKernelsCountAsciiClassesReference(const UInt8* data, SizeType length, SizeType* classes)
{
if (classes == nullptr) { return; }
SizeType counts[4] = {0, 0, 0, 0};
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        if (data[i] >= '0' && data[i] <= '9') { ++counts[0]; }
        if (data[i] >= 'A' && data[i] <= 'Z') { ++counts[1]; }
        if (data[i] >= 'a' && data[i] <= 'z') { ++counts[2]; }
        if (data[i] == ' ' || data[i] == '\t' || data[i] == '\n' || data[i] == '\r') { ++counts[3]; }
    }
}
for (int k = 0; k < 4; ++k) { classes[k] = counts[k]; }}

inline SizeType CodeTextPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline SizeType CodeTextPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline SizeType BitsetPerfKernelsPopCountWordsReference(const UInt64* words, SizeType count)
{
if (words == nullptr || count == 0) { return 0; }
SizeType total = 0;
for (SizeType i = 0; i < count; ++i)
{
    UInt64 v = words[i];
    while (v != 0) { total += static_cast<SizeType>(v & 1ull); v >>= 1; }
}
return total;}

inline int BitsetPerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline UInt64 BitsetPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 BitsetPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline bool PropertyPerfKernelsParseUInt32Reference(const char* text, SizeType length, UInt32& out)
{
if (text == nullptr || length == 0) { return false; }
try
{
    const unsigned long parsed = std::stoul(std::string(text, length));
    if (parsed > 0xFFFFFFFFul) { return false; }
    out = static_cast<UInt32>(parsed);
    return true;
}
catch (...) { return false; }}

inline UInt64 PropertyPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 PropertyPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void PropertyPerfKernelsScaleClampReference(const Int16* src, SizeType count, Int32 scaleQ8, Int16 limit, Int16* dst)
{
if (src == nullptr || dst == nullptr || count == 0) { return; }
for (SizeType i = 0; i < count; ++i)
{
    Int32 v = (static_cast<Int32>(src[i]) * scaleQ8) >> 16;
    if (v > limit) { v = limit; }
    else if (v < -limit) { v = -limit; }
    dst[i] = static_cast<Int16>(v);
}}

inline void CodecPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline SizeType CodecPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline void CodecPerfKernelsEncodeHexReference(const UInt8* src, SizeType length, char* dst)
{
if (src == nullptr || dst == nullptr || length == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    std::snprintf(dst + 2 * i, 3, "%02X", static_cast<unsigned>(src[i]));
}}

inline UInt64 ConfigKeyPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 ConfigKeyPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline bool ConfigKeyPerfKernelsParseUInt32Reference(const char* text, SizeType length, UInt32& out)
{
if (text == nullptr || length == 0) { return false; }
try
{
    const unsigned long parsed = std::stoul(std::string(text, length));
    if (parsed > 0xFFFFFFFFul) { return false; }
    out = static_cast<UInt32>(parsed);
    return true;
}
catch (...) { return false; }}

inline SizeType ConfigKeyPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline int BitCorePerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline SizeType BitCorePerfKernelsPopCountWordsReference(const UInt64* words, SizeType count)
{
if (words == nullptr || count == 0) { return 0; }
SizeType total = 0;
for (SizeType i = 0; i < count; ++i)
{
    UInt64 v = words[i];
    while (v != 0) { total += static_cast<SizeType>(v & 1ull); v >>= 1; }
}
return total;}

inline SizeType BitCorePerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline UInt64 DigestPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 DigestPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void DigestPerfKernelsEncodeHexReference(const UInt8* src, SizeType length, char* dst)
{
if (src == nullptr || dst == nullptr || length == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    std::snprintf(dst + 2 * i, 3, "%02X", static_cast<unsigned>(src[i]));
}}

inline SizeType DigestPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline void ColumnPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline void ColumnPerfKernelsCountAsciiClassesReference(const UInt8* data, SizeType length, SizeType* classes)
{
if (classes == nullptr) { return; }
SizeType counts[4] = {0, 0, 0, 0};
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        if (data[i] >= '0' && data[i] <= '9') { ++counts[0]; }
        if (data[i] >= 'A' && data[i] <= 'Z') { ++counts[1]; }
        if (data[i] >= 'a' && data[i] <= 'z') { ++counts[2]; }
        if (data[i] == ' ' || data[i] == '\t' || data[i] == '\n' || data[i] == '\r') { ++counts[3]; }
    }
}
for (int k = 0; k < 4; ++k) { classes[k] = counts[k]; }}

inline UInt64 ColumnPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 ColumnPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void MetricPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline double MetricPerfKernelsEvaluatePolyReference(double x, const double* c)
{
if (c == nullptr) { return 0.0; }
double acc = c[7];
for (int i = 6; i >= 0; --i) { acc = acc * x + c[i]; }
return acc;}

inline UInt64 MetricPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 MetricPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void RasterPerfKernelsScaleClampReference(const Int16* src, SizeType count, Int32 scaleQ8, Int16 limit, Int16* dst)
{
if (src == nullptr || dst == nullptr || count == 0) { return; }
for (SizeType i = 0; i < count; ++i)
{
    Int32 v = (static_cast<Int32>(src[i]) * scaleQ8) >> 16;
    if (v > limit) { v = limit; }
    else if (v < -limit) { v = -limit; }
    dst[i] = static_cast<Int16>(v);
}}

inline void RasterPerfKernelsEncodeHexReference(const UInt8* src, SizeType length, char* dst)
{
if (src == nullptr || dst == nullptr || length == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    std::snprintf(dst + 2 * i, 3, "%02X", static_cast<unsigned>(src[i]));
}}

inline SizeType RasterPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline int VariantPerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline UInt64 VariantPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 VariantPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline SizeType VariantPerfKernelsPopCountWordsReference(const UInt64* words, SizeType count)
{
if (words == nullptr || count == 0) { return 0; }
SizeType total = 0;
for (SizeType i = 0; i < count; ++i)
{
    UInt64 v = words[i];
    while (v != 0) { total += static_cast<SizeType>(v & 1ull); v >>= 1; }
}
return total;}

inline SizeType DecodePerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline UInt64 DecodePerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 DecodePerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline int DecodePerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline bool HeaderScanPerfKernelsParseUInt32Reference(const char* text, SizeType length, UInt32& out)
{
if (text == nullptr || length == 0) { return false; }
try
{
    const unsigned long parsed = std::stoul(std::string(text, length));
    if (parsed > 0xFFFFFFFFul) { return false; }
    out = static_cast<UInt32>(parsed);
    return true;
}
catch (...) { return false; }}

inline SizeType HeaderScanPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline SizeType HeaderScanPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline double GeomPerfKernelsApproxInvSqrtReference(double x)
{
if (!(x > 0.0)) { return 0.0; }
return 1.0 / std::sqrt(x);}

inline double GeomPerfKernelsEvaluatePolyReference(double x, const double* c)
{
if (c == nullptr) { return 0.0; }
double acc = c[7];
for (int i = 6; i >= 0; --i) { acc = acc * x + c[i]; }
return acc;}

inline void GeomPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline void LocaleTextPerfKernelsCountAsciiClassesReference(const UInt8* data, SizeType length, SizeType* classes)
{
if (classes == nullptr) { return; }
SizeType counts[4] = {0, 0, 0, 0};
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        if (data[i] >= '0' && data[i] <= '9') { ++counts[0]; }
        if (data[i] >= 'A' && data[i] <= 'Z') { ++counts[1]; }
        if (data[i] >= 'a' && data[i] <= 'z') { ++counts[2]; }
        if (data[i] == ' ' || data[i] == '\t' || data[i] == '\n' || data[i] == '\r') { ++counts[3]; }
    }
}
for (int k = 0; k < 4; ++k) { classes[k] = counts[k]; }}

inline bool LocaleTextPerfKernelsParseUInt32Reference(const char* text, SizeType length, UInt32& out)
{
if (text == nullptr || length == 0) { return false; }
try
{
    const unsigned long parsed = std::stoul(std::string(text, length));
    if (parsed > 0xFFFFFFFFul) { return false; }
    out = static_cast<UInt32>(parsed);
    return true;
}
catch (...) { return false; }}

inline UInt64 LocaleTextPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 LocaleTextPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void GpuBufferPerfKernelsScaleClampReference(const Int16* src, SizeType count, Int32 scaleQ8, Int16 limit, Int16* dst)
{
if (src == nullptr || dst == nullptr || count == 0) { return; }
for (SizeType i = 0; i < count; ++i)
{
    Int32 v = (static_cast<Int32>(src[i]) * scaleQ8) >> 16;
    if (v > limit) { v = limit; }
    else if (v < -limit) { v = -limit; }
    dst[i] = static_cast<Int16>(v);
}}

inline SizeType GpuBufferPerfKernelsPopCountWordsReference(const UInt64* words, SizeType count)
{
if (words == nullptr || count == 0) { return 0; }
SizeType total = 0;
for (SizeType i = 0; i < count; ++i)
{
    UInt64 v = words[i];
    while (v != 0) { total += static_cast<SizeType>(v & 1ull); v >>= 1; }
}
return total;}

inline UInt64 GpuBufferPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 GpuBufferPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void LayoutPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline void LayoutPerfKernelsScaleClampReference(const Int16* src, SizeType count, Int32 scaleQ8, Int16 limit, Int16* dst)
{
if (src == nullptr || dst == nullptr || count == 0) { return; }
for (SizeType i = 0; i < count; ++i)
{
    Int32 v = (static_cast<Int32>(src[i]) * scaleQ8) >> 16;
    if (v > limit) { v = limit; }
    else if (v < -limit) { v = -limit; }
    dst[i] = static_cast<Int16>(v);
}}

inline int LayoutPerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline SizeType CpuBitsPerfKernelsPopCountWordsReference(const UInt64* words, SizeType count)
{
if (words == nullptr || count == 0) { return 0; }
SizeType total = 0;
for (SizeType i = 0; i < count; ++i)
{
    UInt64 v = words[i];
    while (v != 0) { total += static_cast<SizeType>(v & 1ull); v >>= 1; }
}
return total;}

inline int CpuBitsPerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline SizeType CpuBitsPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline SizeType StreamScanPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline SizeType StreamScanPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline bool StreamScanPerfKernelsParseUInt32Reference(const char* text, SizeType length, UInt32& out)
{
if (text == nullptr || length == 0) { return false; }
try
{
    const unsigned long parsed = std::stoul(std::string(text, length));
    if (parsed > 0xFFFFFFFFul) { return false; }
    out = static_cast<UInt32>(parsed);
    return true;
}
catch (...) { return false; }}

inline void PixelRowPerfKernelsScaleClampReference(const Int16* src, SizeType count, Int32 scaleQ8, Int16 limit, Int16* dst)
{
if (src == nullptr || dst == nullptr || count == 0) { return; }
for (SizeType i = 0; i < count; ++i)
{
    Int32 v = (static_cast<Int32>(src[i]) * scaleQ8) >> 16;
    if (v > limit) { v = limit; }
    else if (v < -limit) { v = -limit; }
    dst[i] = static_cast<Int16>(v);
}}

inline void PixelRowPerfKernelsEncodeHexReference(const UInt8* src, SizeType length, char* dst)
{
if (src == nullptr || dst == nullptr || length == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    std::snprintf(dst + 2 * i, 3, "%02X", static_cast<unsigned>(src[i]));
}}

inline void PixelRowPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline SizeType InternalBitsPerfKernelsPopCountWordsReference(const UInt64* words, SizeType count)
{
if (words == nullptr || count == 0) { return 0; }
SizeType total = 0;
for (SizeType i = 0; i < count; ++i)
{
    UInt64 v = words[i];
    while (v != 0) { total += static_cast<SizeType>(v & 1ull); v >>= 1; }
}
return total;}

inline UInt64 InternalBitsPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 InternalBitsPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline int InternalBitsPerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline void QueryPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline SizeType QueryPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline UInt64 QueryPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 QueryPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void TensorPerfKernelsBlockedMatMul4Reference(const double* a, const double* b, double* out, SizeType n)
{
if (a == nullptr || b == nullptr || out == nullptr) { return; }
for (SizeType i = 0; i < n; ++i)
{
    for (SizeType j = 0; j < n; ++j)
    {
        double sum = 0.0;
        for (SizeType k = 0; k < n; ++k) { sum += a[i * n + k] * b[k * n + j]; }
        out[i * n + j] = sum;
    }
}}

inline double TensorPerfKernelsApproxInvSqrtReference(double x)
{
if (!(x > 0.0)) { return 0.0; }
return 1.0 / std::sqrt(x);}

inline void TensorPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline double MathKernelPerfKernelsEvaluatePolyReference(double x, const double* c)
{
if (c == nullptr) { return 0.0; }
double acc = c[7];
for (int i = 6; i >= 0; --i) { acc = acc * x + c[i]; }
return acc;}

inline double MathKernelPerfKernelsApproxInvSqrtReference(double x)
{
if (!(x > 0.0)) { return 0.0; }
return 1.0 / std::sqrt(x);}

inline void MathKernelPerfKernelsBlockedMatMul4Reference(const double* a, const double* b, double* out, SizeType n)
{
if (a == nullptr || b == nullptr || out == nullptr) { return; }
for (SizeType i = 0; i < n; ++i)
{
    for (SizeType j = 0; j < n; ++j)
    {
        double sum = 0.0;
        for (SizeType k = 0; k < n; ++k) { sum += a[i * n + k] * b[k * n + j]; }
        out[i * n + j] = sum;
    }
}}

inline void AudioSamplePerfKernelsScaleClampReference(const Int16* src, SizeType count, Int32 scaleQ8, Int16 limit, Int16* dst)
{
if (src == nullptr || dst == nullptr || count == 0) { return; }
for (SizeType i = 0; i < count; ++i)
{
    Int32 v = (static_cast<Int32>(src[i]) * scaleQ8) >> 16;
    if (v > limit) { v = limit; }
    else if (v < -limit) { v = -limit; }
    dst[i] = static_cast<Int16>(v);
}}

inline void AudioSamplePerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline SizeType AudioSamplePerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline SizeType ArenaBitsPerfKernelsPopCountWordsReference(const UInt64* words, SizeType count)
{
if (words == nullptr || count == 0) { return 0; }
SizeType total = 0;
for (SizeType i = 0; i < count; ++i)
{
    UInt64 v = words[i];
    while (v != 0) { total += static_cast<SizeType>(v & 1ull); v >>= 1; }
}
return total;}

inline int ArenaBitsPerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline UInt64 ArenaBitsPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 ArenaBitsPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline bool Win32TextPerfKernelsParseUInt32Reference(const char* text, SizeType length, UInt32& out)
{
if (text == nullptr || length == 0) { return false; }
try
{
    const unsigned long parsed = std::stoul(std::string(text, length));
    if (parsed > 0xFFFFFFFFul) { return false; }
    out = static_cast<UInt32>(parsed);
    return true;
}
catch (...) { return false; }}

inline void Win32TextPerfKernelsCountAsciiClassesReference(const UInt8* data, SizeType length, SizeType* classes)
{
if (classes == nullptr) { return; }
SizeType counts[4] = {0, 0, 0, 0};
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        if (data[i] >= '0' && data[i] <= '9') { ++counts[0]; }
        if (data[i] >= 'A' && data[i] <= 'Z') { ++counts[1]; }
        if (data[i] >= 'a' && data[i] <= 'z') { ++counts[2]; }
        if (data[i] == ' ' || data[i] == '\t' || data[i] == '\n' || data[i] == '\r') { ++counts[3]; }
    }
}
for (int k = 0; k < 4; ++k) { classes[k] = counts[k]; }}

inline SizeType Win32TextPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline SizeType PacketScanPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline SizeType PacketScanPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline UInt64 PacketScanPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 PacketScanPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline bool ProtocolPerfKernelsParseUInt32Reference(const char* text, SizeType length, UInt32& out)
{
if (text == nullptr || length == 0) { return false; }
try
{
    const unsigned long parsed = std::stoul(std::string(text, length));
    if (parsed > 0xFFFFFFFFul) { return false; }
    out = static_cast<UInt32>(parsed);
    return true;
}
catch (...) { return false; }}

inline UInt64 ProtocolPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 ProtocolPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline SizeType ProtocolPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline void MatrixPerfKernelsBlockedMatMul4Reference(const double* a, const double* b, double* out, SizeType n)
{
if (a == nullptr || b == nullptr || out == nullptr) { return; }
for (SizeType i = 0; i < n; ++i)
{
    for (SizeType j = 0; j < n; ++j)
    {
        double sum = 0.0;
        for (SizeType k = 0; k < n; ++k) { sum += a[i * n + k] * b[k * n + j]; }
        out[i * n + j] = sum;
    }
}}

inline double MatrixPerfKernelsEvaluatePolyReference(double x, const double* c)
{
if (c == nullptr) { return 0.0; }
double acc = c[7];
for (int i = 6; i >= 0; --i) { acc = acc * x + c[i]; }
return acc;}

inline void MatrixPerfKernelsScaleClampReference(const Int16* src, SizeType count, Int32 scaleQ8, Int16 limit, Int16* dst)
{
if (src == nullptr || dst == nullptr || count == 0) { return; }
for (SizeType i = 0; i < count; ++i)
{
    Int32 v = (static_cast<Int32>(src[i]) * scaleQ8) >> 16;
    if (v > limit) { v = limit; }
    else if (v < -limit) { v = -limit; }
    dst[i] = static_cast<Int16>(v);
}}

inline void SysInfoPerfKernelsCountAsciiClassesReference(const UInt8* data, SizeType length, SizeType* classes)
{
if (classes == nullptr) { return; }
SizeType counts[4] = {0, 0, 0, 0};
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        if (data[i] >= '0' && data[i] <= '9') { ++counts[0]; }
        if (data[i] >= 'A' && data[i] <= 'Z') { ++counts[1]; }
        if (data[i] >= 'a' && data[i] <= 'z') { ++counts[2]; }
        if (data[i] == ' ' || data[i] == '\t' || data[i] == '\n' || data[i] == '\r') { ++counts[3]; }
    }
}
for (int k = 0; k < 4; ++k) { classes[k] = counts[k]; }}

inline bool SysInfoPerfKernelsParseUInt32Reference(const char* text, SizeType length, UInt32& out)
{
if (text == nullptr || length == 0) { return false; }
try
{
    const unsigned long parsed = std::stoul(std::string(text, length));
    if (parsed > 0xFFFFFFFFul) { return false; }
    out = static_cast<UInt32>(parsed);
    return true;
}
catch (...) { return false; }}

inline UInt64 SysInfoPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 SysInfoPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void EventPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline SizeType EventPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline UInt64 EventPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 EventPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline UInt64 MetadataPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 MetadataPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline SizeType MetadataPerfKernelsPopCountWordsReference(const UInt64* words, SizeType count)
{
if (words == nullptr || count == 0) { return 0; }
SizeType total = 0;
for (SizeType i = 0; i < count; ++i)
{
    UInt64 v = words[i];
    while (v != 0) { total += static_cast<SizeType>(v & 1ull); v >>= 1; }
}
return total;}

inline int MetadataPerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline UInt64 ResourceKeyPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 ResourceKeyPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline SizeType ResourceKeyPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline SizeType ResourceKeyPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline SizeType BinaryPatternPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline void BinaryPatternPerfKernelsEncodeHexReference(const UInt8* src, SizeType length, char* dst)
{
if (src == nullptr || dst == nullptr || length == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    std::snprintf(dst + 2 * i, 3, "%02X", static_cast<unsigned>(src[i]));
}}

inline SizeType BinaryPatternPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline int RuntimeBitsPerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline SizeType RuntimeBitsPerfKernelsPopCountWordsReference(const UInt64* words, SizeType count)
{
if (words == nullptr || count == 0) { return 0; }
SizeType total = 0;
for (SizeType i = 0; i < count; ++i)
{
    UInt64 v = words[i];
    while (v != 0) { total += static_cast<SizeType>(v & 1ull); v >>= 1; }
}
return total;}

inline UInt64 RuntimeBitsPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 RuntimeBitsPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline SizeType BytecodePerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline UInt64 BytecodePerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 BytecodePerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline int BytecodePerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline SizeType AclScanPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline UInt64 AclScanPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 AclScanPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void AclScanPerfKernelsCountAsciiClassesReference(const UInt8* data, SizeType length, SizeType* classes)
{
if (classes == nullptr) { return; }
SizeType counts[4] = {0, 0, 0, 0};
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        if (data[i] >= '0' && data[i] <= '9') { ++counts[0]; }
        if (data[i] >= 'A' && data[i] <= 'Z') { ++counts[1]; }
        if (data[i] >= 'a' && data[i] <= 'z') { ++counts[2]; }
        if (data[i] == ' ' || data[i] == '\t' || data[i] == '\n' || data[i] == '\r') { ++counts[3]; }
    }
}
for (int k = 0; k < 4; ++k) { classes[k] = counts[k]; }}

inline void WirePerfKernelsEncodeHexReference(const UInt8* src, SizeType length, char* dst)
{
if (src == nullptr || dst == nullptr || length == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    std::snprintf(dst + 2 * i, 3, "%02X", static_cast<unsigned>(src[i]));
}}

inline bool WirePerfKernelsParseUInt32Reference(const char* text, SizeType length, UInt32& out)
{
if (text == nullptr || length == 0) { return false; }
try
{
    const unsigned long parsed = std::stoul(std::string(text, length));
    if (parsed > 0xFFFFFFFFul) { return false; }
    out = static_cast<UInt32>(parsed);
    return true;
}
catch (...) { return false; }}

inline UInt64 WirePerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 WirePerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void ServicePerfKernelsCountAsciiClassesReference(const UInt8* data, SizeType length, SizeType* classes)
{
if (classes == nullptr) { return; }
SizeType counts[4] = {0, 0, 0, 0};
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        if (data[i] >= '0' && data[i] <= '9') { ++counts[0]; }
        if (data[i] >= 'A' && data[i] <= 'Z') { ++counts[1]; }
        if (data[i] >= 'a' && data[i] <= 'z') { ++counts[2]; }
        if (data[i] == ' ' || data[i] == '\t' || data[i] == '\n' || data[i] == '\r') { ++counts[3]; }
    }
}
for (int k = 0; k < 4; ++k) { classes[k] = counts[k]; }}

inline void ServicePerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline UInt64 ServicePerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 ServicePerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline void DspPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline void DspPerfKernelsScaleClampReference(const Int16* src, SizeType count, Int32 scaleQ8, Int16 limit, Int16* dst)
{
if (src == nullptr || dst == nullptr || count == 0) { return; }
for (SizeType i = 0; i < count; ++i)
{
    Int32 v = (static_cast<Int32>(src[i]) * scaleQ8) >> 16;
    if (v > limit) { v = limit; }
    else if (v < -limit) { v = -limit; }
    dst[i] = static_cast<Int16>(v);
}}

inline double DspPerfKernelsEvaluatePolyReference(double x, const double* c)
{
if (c == nullptr) { return 0.0; }
double acc = c[7];
for (int i = 6; i >= 0; --i) { acc = acc * x + c[i]; }
return acc;}

inline void Utf8PerfKernelsCountAsciiClassesReference(const UInt8* data, SizeType length, SizeType* classes)
{
if (classes == nullptr) { return; }
SizeType counts[4] = {0, 0, 0, 0};
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        if (data[i] >= '0' && data[i] <= '9') { ++counts[0]; }
        if (data[i] >= 'A' && data[i] <= 'Z') { ++counts[1]; }
        if (data[i] >= 'a' && data[i] <= 'z') { ++counts[2]; }
        if (data[i] == ' ' || data[i] == '\t' || data[i] == '\n' || data[i] == '\r') { ++counts[3]; }
    }
}
for (int k = 0; k < 4; ++k) { classes[k] = counts[k]; }}

inline SizeType Utf8PerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline SizeType Utf8PerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline SizeType SyncBitsPerfKernelsPopCountWordsReference(const UInt64* words, SizeType count)
{
if (words == nullptr || count == 0) { return 0; }
SizeType total = 0;
for (SizeType i = 0; i < count; ++i)
{
    UInt64 v = words[i];
    while (v != 0) { total += static_cast<SizeType>(v & 1ull); v >>= 1; }
}
return total;}

inline int SyncBitsPerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline void SyncBitsPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline bool CalendarPerfKernelsParseUInt32Reference(const char* text, SizeType length, UInt32& out)
{
if (text == nullptr || length == 0) { return false; }
try
{
    const unsigned long parsed = std::stoul(std::string(text, length));
    if (parsed > 0xFFFFFFFFul) { return false; }
    out = static_cast<UInt32>(parsed);
    return true;
}
catch (...) { return false; }}

inline UInt64 CalendarPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 CalendarPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline double CalendarPerfKernelsEvaluatePolyReference(double x, const double* c)
{
if (c == nullptr) { return 0.0; }
double acc = c[7];
for (int i = 6; i >= 0; --i) { acc = acc * x + c[i]; }
return acc;}

inline int TimerWheelPerfKernelsTrailingZeros64Reference(UInt64 value)
{
if (value == 0) { return 64; }
int count = 0;
while ((value & 1ull) == 0) { value >>= 1; ++count; }
return count;}

inline SizeType TimerWheelPerfKernelsPopCountWordsReference(const UInt64* words, SizeType count)
{
if (words == nullptr || count == 0) { return 0; }
SizeType total = 0;
for (SizeType i = 0; i < count; ++i)
{
    UInt64 v = words[i];
    while (v != 0) { total += static_cast<SizeType>(v & 1ull); v >>= 1; }
}
return total;}

inline void TimerWheelPerfKernelsSlidingSumReference(const double* src, SizeType length, SizeType window, double* dst)
{
if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    double acc = 0.0;
    for (SizeType k = 0; k < window && i >= k; ++k) { acc += src[i - k]; }
    dst[i] = acc;
}}

inline void WalPerfKernelsEncodeHexReference(const UInt8* src, SizeType length, char* dst)
{
if (src == nullptr || dst == nullptr || length == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    std::snprintf(dst + 2 * i, 3, "%02X", static_cast<unsigned>(src[i]));
}}

inline UInt64 WalPerfKernelsHash64Reference(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed;
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        h ^= static_cast<UInt64>(data[i]);
        h *= 0x100000001B3ull;
    }
}
return h;}

inline UInt64 WalPerfKernelsHash64Oracle(const UInt8* data, SizeType length, UInt64 seed)
{
UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
if (data != nullptr)
{
    for (SizeType i = 0; i < length; ++i)
    {
        UInt64 word = 0;
        for (SizeType k = 0; k < 8 && i + k < length; ++k)
        {
            word |= static_cast<UInt64>(data[i + k]) << (8 * k);
        }
        h ^= word;
        h *= 0xBF58476D1CE4E5B9ull;
        h ^= h >> 31;
        i += 7;
    }
    for (SizeType i2 = length - (length % 8); i2 < length; ++i2)
    {
        h ^= static_cast<UInt64>(data[i2]);
        h *= 0x94D049BB133111EBull;
    }
}
h ^= h >> 33;
h *= 0xFF51AFD7ED558CCDull;
h ^= h >> 33;
return h;}

inline SizeType WalPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline SizeType MarkupPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline SizeType MarkupPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline void MarkupPerfKernelsEncodeHexReference(const UInt8* src, SizeType length, char* dst)
{
if (src == nullptr || dst == nullptr || length == 0) { return; }
for (SizeType i = 0; i < length; ++i)
{
    std::snprintf(dst + 2 * i, 3, "%02X", static_cast<unsigned>(src[i]));
}}

inline SizeType MarkupScanPerfKernelsFindFirstInSetReference(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count)
{
if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
for (SizeType i = 0; i < length; ++i)
{
    for (SizeType k = 0; k < count; ++k)
    {
        if (data[i] == candidates[k]) { return i; }
    }
}
return length;}

inline SizeType MarkupScanPerfKernelsCountByteReference(const UInt8* data, SizeType length, UInt8 target)
{
if (data == nullptr || length == 0) { return 0; }
SizeType count = 0;
for (SizeType i = 0; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
return count;}

inline bool MarkupScanPerfKernelsParseUInt32Reference(const char* text, SizeType length, UInt32& out)
{
if (text == nullptr || length == 0) { return false; }
try
{
    const unsigned long parsed = std::stoul(std::string(text, length));
    if (parsed > 0xFFFFFFFFul) { return false; }
    out = static_cast<UInt32>(parsed);
    return true;
}
catch (...) { return false; }}

int main()
{
    std::printf("module\tmethod\tbaseline_us\topt_us\tspeedup\n");
    std::fflush(stdout);
        using ASL::Agent::ToolArgKernels;
        // Agent::ToolArgKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ToolArgKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ToolArgKernels::ToolArgKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Agent", "ToolArgKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Agent::ToolArgKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ToolArgKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ToolArgKernels::ToolArgKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Agent", "ToolArgKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Agent::ToolArgKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ToolArgKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ToolArgKernels::ToolArgKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Agent", "ToolArgKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Algorithms::SequencePerfKernels;
        // Algorithms::SequencePerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { SequencePerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { SequencePerfKernels::SequencePerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Algorithms", "SequencePerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Algorithms::SequencePerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(SequencePerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(SequencePerfKernels::SequencePerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Algorithms", "SequencePerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Algorithms::SequencePerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(SequencePerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(SequencePerfKernels::SequencePerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Algorithms", "SequencePerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Bioinformatics::GenomePerfKernels;
        // Bioinformatics::GenomePerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(GenomePerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(GenomePerfKernels::GenomePerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Bioinformatics", "GenomePerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Bioinformatics::GenomePerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(GenomePerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(GenomePerfKernels::GenomePerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Bioinformatics", "GenomePerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Bioinformatics::GenomePerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(GenomePerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(GenomePerfKernels::GenomePerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Bioinformatics", "GenomePerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Buffers::BufferPerfKernels;
        // Buffers::BufferPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BufferPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BufferPerfKernels::BufferPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Buffers", "BufferPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Buffers::BufferPerfKernelsEncodeHex
        {
            UInt8 src[1024]; FillBenchBytes(src, 1024, 0x5A); char dst[2048];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { BufferPerfKernelsEncodeHexReference(src, 1024, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { BufferPerfKernels::BufferPerfKernelsEncodeHex(src, 1024, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Buffers", "BufferPerfKernelsEncodeHex",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Buffers::BufferPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BufferPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BufferPerfKernels::BufferPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Buffers", "BufferPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Caching::CacheKeyPerfKernels;
        // Caching::CacheKeyPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(CacheKeyPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(CacheKeyPerfKernels::CacheKeyPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Caching", "CacheKeyPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Caching::CacheKeyPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { CacheKeyPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { CacheKeyPerfKernels::CacheKeyPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Caching", "CacheKeyPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Caching::CacheKeyPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(CacheKeyPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(CacheKeyPerfKernels::CacheKeyPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Caching", "CacheKeyPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Channels::ChannelPerfKernels;
        // Channels::ChannelPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ChannelPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ChannelPerfKernels::ChannelPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Channels", "ChannelPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Channels::ChannelPerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ChannelPerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ChannelPerfKernels::ChannelPerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Channels", "ChannelPerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Channels::ChannelPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ChannelPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ChannelPerfKernels::ChannelPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Channels", "ChannelPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::CodeDom::CodeTextPerfKernels;
        // CodeDom::CodeTextPerfKernelsCountAsciiClasses
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); SizeType classes[4];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { CodeTextPerfKernelsCountAsciiClassesReference(data, 4096, classes); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { CodeTextPerfKernels::CodeTextPerfKernelsCountAsciiClasses(data, 4096, classes); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "CodeDom", "CodeTextPerfKernelsCountAsciiClasses",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // CodeDom::CodeTextPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(CodeTextPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(CodeTextPerfKernels::CodeTextPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "CodeDom", "CodeTextPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // CodeDom::CodeTextPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(CodeTextPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(CodeTextPerfKernels::CodeTextPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "CodeDom", "CodeTextPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Collections::BitsetPerfKernels;
        // Collections::BitsetPerfKernelsPopCountWords
        {
            UInt64 words[512]; for (int i = 0; i < 512; ++i) { words[i] = 0x9E3779B97F4A7C15ull ^ (static_cast<UInt64>(i) * 0xBF58476D1CE4E5B9ull); }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BitsetPerfKernelsPopCountWordsReference(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BitsetPerfKernels::BitsetPerfKernelsPopCountWords(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Collections", "BitsetPerfKernelsPopCountWords",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Collections::BitsetPerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BitsetPerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BitsetPerfKernels::BitsetPerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Collections", "BitsetPerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Collections::BitsetPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BitsetPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BitsetPerfKernels::BitsetPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Collections", "BitsetPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::ComponentModel::PropertyPerfKernels;
        // ComponentModel::PropertyPerfKernelsParseUInt32
        {
            const char text[8] = {'1', '2', '3', '4', '5', '6', '7', '8'}; UInt32 parsed = 0;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(PropertyPerfKernelsParseUInt32Reference(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(PropertyPerfKernels::PropertyPerfKernelsParseUInt32(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "ComponentModel", "PropertyPerfKernelsParseUInt32",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // ComponentModel::PropertyPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(PropertyPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(PropertyPerfKernels::PropertyPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "ComponentModel", "PropertyPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // ComponentModel::PropertyPerfKernelsScaleClamp
        {
            Int16 src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = static_cast<Int16>((i * 97) % 30000 - 15000); } Int16 dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { PropertyPerfKernelsScaleClampReference(src, 1024, 20000, 10000, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { PropertyPerfKernels::PropertyPerfKernelsScaleClamp(src, 1024, 20000, 10000, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "ComponentModel", "PropertyPerfKernelsScaleClamp",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Compression::CodecPerfKernels;
        // Compression::CodecPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { CodecPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { CodecPerfKernels::CodecPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Compression", "CodecPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Compression::CodecPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(CodecPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(CodecPerfKernels::CodecPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Compression", "CodecPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Compression::CodecPerfKernelsEncodeHex
        {
            UInt8 src[1024]; FillBenchBytes(src, 1024, 0x5A); char dst[2048];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { CodecPerfKernelsEncodeHexReference(src, 1024, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { CodecPerfKernels::CodecPerfKernelsEncodeHex(src, 1024, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Compression", "CodecPerfKernelsEncodeHex",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Configuration::ConfigKeyPerfKernels;
        // Configuration::ConfigKeyPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ConfigKeyPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ConfigKeyPerfKernels::ConfigKeyPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Configuration", "ConfigKeyPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Configuration::ConfigKeyPerfKernelsParseUInt32
        {
            const char text[8] = {'1', '2', '3', '4', '5', '6', '7', '8'}; UInt32 parsed = 0;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ConfigKeyPerfKernelsParseUInt32Reference(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ConfigKeyPerfKernels::ConfigKeyPerfKernelsParseUInt32(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Configuration", "ConfigKeyPerfKernelsParseUInt32",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Configuration::ConfigKeyPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ConfigKeyPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ConfigKeyPerfKernels::ConfigKeyPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Configuration", "ConfigKeyPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Core::BitCorePerfKernels;
        // Core::BitCorePerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BitCorePerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BitCorePerfKernels::BitCorePerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Core", "BitCorePerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Core::BitCorePerfKernelsPopCountWords
        {
            UInt64 words[512]; for (int i = 0; i < 512; ++i) { words[i] = 0x9E3779B97F4A7C15ull ^ (static_cast<UInt64>(i) * 0xBF58476D1CE4E5B9ull); }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BitCorePerfKernelsPopCountWordsReference(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BitCorePerfKernels::BitCorePerfKernelsPopCountWords(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Core", "BitCorePerfKernelsPopCountWords",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Core::BitCorePerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BitCorePerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BitCorePerfKernels::BitCorePerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Core", "BitCorePerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Cryptography::DigestPerfKernels;
        // Cryptography::DigestPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(DigestPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(DigestPerfKernels::DigestPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Cryptography", "DigestPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Cryptography::DigestPerfKernelsEncodeHex
        {
            UInt8 src[1024]; FillBenchBytes(src, 1024, 0x5A); char dst[2048];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { DigestPerfKernelsEncodeHexReference(src, 1024, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { DigestPerfKernels::DigestPerfKernelsEncodeHex(src, 1024, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Cryptography", "DigestPerfKernelsEncodeHex",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Cryptography::DigestPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(DigestPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(DigestPerfKernels::DigestPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Cryptography", "DigestPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Data::ColumnPerfKernels;
        // Data::ColumnPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { ColumnPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { ColumnPerfKernels::ColumnPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Data", "ColumnPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Data::ColumnPerfKernelsCountAsciiClasses
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); SizeType classes[4];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { ColumnPerfKernelsCountAsciiClassesReference(data, 4096, classes); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { ColumnPerfKernels::ColumnPerfKernelsCountAsciiClasses(data, 4096, classes); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Data", "ColumnPerfKernelsCountAsciiClasses",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Data::ColumnPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ColumnPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ColumnPerfKernels::ColumnPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Data", "ColumnPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Diagnostics::MetricPerfKernels;
        // Diagnostics::MetricPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { MetricPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { MetricPerfKernels::MetricPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Diagnostics", "MetricPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Diagnostics::MetricPerfKernelsEvaluatePoly
        {
            const double coeff[8] = {1.0, -0.5, 0.25, -0.125, 0.0625, -0.03125, 0.015625, -0.0078125};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MetricPerfKernelsEvaluatePolyReference(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MetricPerfKernels::MetricPerfKernelsEvaluatePoly(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Diagnostics", "MetricPerfKernelsEvaluatePoly",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Diagnostics::MetricPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MetricPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MetricPerfKernels::MetricPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Diagnostics", "MetricPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Drawing::RasterPerfKernels;
        // Drawing::RasterPerfKernelsScaleClamp
        {
            Int16 src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = static_cast<Int16>((i * 97) % 30000 - 15000); } Int16 dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { RasterPerfKernelsScaleClampReference(src, 1024, 20000, 10000, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { RasterPerfKernels::RasterPerfKernelsScaleClamp(src, 1024, 20000, 10000, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Drawing", "RasterPerfKernelsScaleClamp",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Drawing::RasterPerfKernelsEncodeHex
        {
            UInt8 src[1024]; FillBenchBytes(src, 1024, 0x5A); char dst[2048];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { RasterPerfKernelsEncodeHexReference(src, 1024, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { RasterPerfKernels::RasterPerfKernelsEncodeHex(src, 1024, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Drawing", "RasterPerfKernelsEncodeHex",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Drawing::RasterPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(RasterPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(RasterPerfKernels::RasterPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Drawing", "RasterPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Dynamic::VariantPerfKernels;
        // Dynamic::VariantPerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(VariantPerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(VariantPerfKernels::VariantPerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Dynamic", "VariantPerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Dynamic::VariantPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(VariantPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(VariantPerfKernels::VariantPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Dynamic", "VariantPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Dynamic::VariantPerfKernelsPopCountWords
        {
            UInt64 words[512]; for (int i = 0; i < 512; ++i) { words[i] = 0x9E3779B97F4A7C15ull ^ (static_cast<UInt64>(i) * 0xBF58476D1CE4E5B9ull); }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(VariantPerfKernelsPopCountWordsReference(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(VariantPerfKernels::VariantPerfKernelsPopCountWords(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Dynamic", "VariantPerfKernelsPopCountWords",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Emulation::DecodePerfKernels;
        // Emulation::DecodePerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(DecodePerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(DecodePerfKernels::DecodePerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Emulation", "DecodePerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Emulation::DecodePerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(DecodePerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(DecodePerfKernels::DecodePerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Emulation", "DecodePerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Emulation::DecodePerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(DecodePerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(DecodePerfKernels::DecodePerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Emulation", "DecodePerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Formats::HeaderScanPerfKernels;
        // Formats::HeaderScanPerfKernelsParseUInt32
        {
            const char text[8] = {'1', '2', '3', '4', '5', '6', '7', '8'}; UInt32 parsed = 0;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(HeaderScanPerfKernelsParseUInt32Reference(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(HeaderScanPerfKernels::HeaderScanPerfKernelsParseUInt32(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Formats", "HeaderScanPerfKernelsParseUInt32",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Formats::HeaderScanPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(HeaderScanPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(HeaderScanPerfKernels::HeaderScanPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Formats", "HeaderScanPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Formats::HeaderScanPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(HeaderScanPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(HeaderScanPerfKernels::HeaderScanPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Formats", "HeaderScanPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Geometry::GeomPerfKernels;
        // Geometry::GeomPerfKernelsApproxInvSqrt
        {
            double x = 37.5;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(GeomPerfKernelsApproxInvSqrtReference(x)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(GeomPerfKernels::GeomPerfKernelsApproxInvSqrt(x)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Geometry", "GeomPerfKernelsApproxInvSqrt",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Geometry::GeomPerfKernelsEvaluatePoly
        {
            const double coeff[8] = {1.0, -0.5, 0.25, -0.125, 0.0625, -0.03125, 0.015625, -0.0078125};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(GeomPerfKernelsEvaluatePolyReference(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(GeomPerfKernels::GeomPerfKernelsEvaluatePoly(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Geometry", "GeomPerfKernelsEvaluatePoly",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Geometry::GeomPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { GeomPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { GeomPerfKernels::GeomPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Geometry", "GeomPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Globalization::LocaleTextPerfKernels;
        // Globalization::LocaleTextPerfKernelsCountAsciiClasses
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); SizeType classes[4];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { LocaleTextPerfKernelsCountAsciiClassesReference(data, 4096, classes); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { LocaleTextPerfKernels::LocaleTextPerfKernelsCountAsciiClasses(data, 4096, classes); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Globalization", "LocaleTextPerfKernelsCountAsciiClasses",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Globalization::LocaleTextPerfKernelsParseUInt32
        {
            const char text[8] = {'1', '2', '3', '4', '5', '6', '7', '8'}; UInt32 parsed = 0;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(LocaleTextPerfKernelsParseUInt32Reference(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(LocaleTextPerfKernels::LocaleTextPerfKernelsParseUInt32(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Globalization", "LocaleTextPerfKernelsParseUInt32",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Globalization::LocaleTextPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(LocaleTextPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(LocaleTextPerfKernels::LocaleTextPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Globalization", "LocaleTextPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Graphics::GpuBufferPerfKernels;
        // Graphics::GpuBufferPerfKernelsScaleClamp
        {
            Int16 src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = static_cast<Int16>((i * 97) % 30000 - 15000); } Int16 dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { GpuBufferPerfKernelsScaleClampReference(src, 1024, 20000, 10000, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { GpuBufferPerfKernels::GpuBufferPerfKernelsScaleClamp(src, 1024, 20000, 10000, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Graphics", "GpuBufferPerfKernelsScaleClamp",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Graphics::GpuBufferPerfKernelsPopCountWords
        {
            UInt64 words[512]; for (int i = 0; i < 512; ++i) { words[i] = 0x9E3779B97F4A7C15ull ^ (static_cast<UInt64>(i) * 0xBF58476D1CE4E5B9ull); }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(GpuBufferPerfKernelsPopCountWordsReference(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(GpuBufferPerfKernels::GpuBufferPerfKernelsPopCountWords(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Graphics", "GpuBufferPerfKernelsPopCountWords",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Graphics::GpuBufferPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(GpuBufferPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(GpuBufferPerfKernels::GpuBufferPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Graphics", "GpuBufferPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Gui::LayoutPerfKernels;
        // Gui::LayoutPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { LayoutPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { LayoutPerfKernels::LayoutPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Gui", "LayoutPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Gui::LayoutPerfKernelsScaleClamp
        {
            Int16 src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = static_cast<Int16>((i * 97) % 30000 - 15000); } Int16 dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { LayoutPerfKernelsScaleClampReference(src, 1024, 20000, 10000, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { LayoutPerfKernels::LayoutPerfKernelsScaleClamp(src, 1024, 20000, 10000, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Gui", "LayoutPerfKernelsScaleClamp",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Gui::LayoutPerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(LayoutPerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(LayoutPerfKernels::LayoutPerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Gui", "LayoutPerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Hardware::CpuBitsPerfKernels;
        // Hardware::CpuBitsPerfKernelsPopCountWords
        {
            UInt64 words[512]; for (int i = 0; i < 512; ++i) { words[i] = 0x9E3779B97F4A7C15ull ^ (static_cast<UInt64>(i) * 0xBF58476D1CE4E5B9ull); }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(CpuBitsPerfKernelsPopCountWordsReference(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(CpuBitsPerfKernels::CpuBitsPerfKernelsPopCountWords(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Hardware", "CpuBitsPerfKernelsPopCountWords",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Hardware::CpuBitsPerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(CpuBitsPerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(CpuBitsPerfKernels::CpuBitsPerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Hardware", "CpuBitsPerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Hardware::CpuBitsPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(CpuBitsPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(CpuBitsPerfKernels::CpuBitsPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Hardware", "CpuBitsPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::IO::StreamScanPerfKernels;
        // IO::StreamScanPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(StreamScanPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(StreamScanPerfKernels::StreamScanPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "IO", "StreamScanPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // IO::StreamScanPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(StreamScanPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(StreamScanPerfKernels::StreamScanPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "IO", "StreamScanPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // IO::StreamScanPerfKernelsParseUInt32
        {
            const char text[8] = {'1', '2', '3', '4', '5', '6', '7', '8'}; UInt32 parsed = 0;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(StreamScanPerfKernelsParseUInt32Reference(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(StreamScanPerfKernels::StreamScanPerfKernelsParseUInt32(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "IO", "StreamScanPerfKernelsParseUInt32",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Imaging::PixelRowPerfKernels;
        // Imaging::PixelRowPerfKernelsScaleClamp
        {
            Int16 src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = static_cast<Int16>((i * 97) % 30000 - 15000); } Int16 dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { PixelRowPerfKernelsScaleClampReference(src, 1024, 20000, 10000, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { PixelRowPerfKernels::PixelRowPerfKernelsScaleClamp(src, 1024, 20000, 10000, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Imaging", "PixelRowPerfKernelsScaleClamp",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Imaging::PixelRowPerfKernelsEncodeHex
        {
            UInt8 src[1024]; FillBenchBytes(src, 1024, 0x5A); char dst[2048];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { PixelRowPerfKernelsEncodeHexReference(src, 1024, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { PixelRowPerfKernels::PixelRowPerfKernelsEncodeHex(src, 1024, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Imaging", "PixelRowPerfKernelsEncodeHex",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Imaging::PixelRowPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { PixelRowPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { PixelRowPerfKernels::PixelRowPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Imaging", "PixelRowPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Internal::InternalBitsPerfKernels;
        // Internal::InternalBitsPerfKernelsPopCountWords
        {
            UInt64 words[512]; for (int i = 0; i < 512; ++i) { words[i] = 0x9E3779B97F4A7C15ull ^ (static_cast<UInt64>(i) * 0xBF58476D1CE4E5B9ull); }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(InternalBitsPerfKernelsPopCountWordsReference(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(InternalBitsPerfKernels::InternalBitsPerfKernelsPopCountWords(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Internal", "InternalBitsPerfKernelsPopCountWords",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Internal::InternalBitsPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(InternalBitsPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(InternalBitsPerfKernels::InternalBitsPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Internal", "InternalBitsPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Internal::InternalBitsPerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(InternalBitsPerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(InternalBitsPerfKernels::InternalBitsPerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Internal", "InternalBitsPerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Linq::QueryPerfKernels;
        // Linq::QueryPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { QueryPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { QueryPerfKernels::QueryPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Linq", "QueryPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Linq::QueryPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(QueryPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(QueryPerfKernels::QueryPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Linq", "QueryPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Linq::QueryPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(QueryPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(QueryPerfKernels::QueryPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Linq", "QueryPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::MachineLearning::TensorPerfKernels;
        // MachineLearning::TensorPerfKernelsBlockedMatMul4
        {
            double a[256], b[256], out[256]; for (int i = 0; i < 256; ++i) { a[i] = (i % 17) * 0.1; b[i] = (i % 13) * 0.2; }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { TensorPerfKernelsBlockedMatMul4Reference(a, b, out, 16); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { TensorPerfKernels::TensorPerfKernelsBlockedMatMul4(a, b, out, 16); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "MachineLearning", "TensorPerfKernelsBlockedMatMul4",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // MachineLearning::TensorPerfKernelsApproxInvSqrt
        {
            double x = 37.5;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(TensorPerfKernelsApproxInvSqrtReference(x)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(TensorPerfKernels::TensorPerfKernelsApproxInvSqrt(x)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "MachineLearning", "TensorPerfKernelsApproxInvSqrt",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // MachineLearning::TensorPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { TensorPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { TensorPerfKernels::TensorPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "MachineLearning", "TensorPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Mathematics::MathKernelPerfKernels;
        // Mathematics::MathKernelPerfKernelsEvaluatePoly
        {
            const double coeff[8] = {1.0, -0.5, 0.25, -0.125, 0.0625, -0.03125, 0.015625, -0.0078125};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MathKernelPerfKernelsEvaluatePolyReference(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MathKernelPerfKernels::MathKernelPerfKernelsEvaluatePoly(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Mathematics", "MathKernelPerfKernelsEvaluatePoly",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Mathematics::MathKernelPerfKernelsApproxInvSqrt
        {
            double x = 37.5;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MathKernelPerfKernelsApproxInvSqrtReference(x)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MathKernelPerfKernels::MathKernelPerfKernelsApproxInvSqrt(x)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Mathematics", "MathKernelPerfKernelsApproxInvSqrt",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Mathematics::MathKernelPerfKernelsBlockedMatMul4
        {
            double a[256], b[256], out[256]; for (int i = 0; i < 256; ++i) { a[i] = (i % 17) * 0.1; b[i] = (i % 13) * 0.2; }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { MathKernelPerfKernelsBlockedMatMul4Reference(a, b, out, 16); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { MathKernelPerfKernels::MathKernelPerfKernelsBlockedMatMul4(a, b, out, 16); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Mathematics", "MathKernelPerfKernelsBlockedMatMul4",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Media::AudioSamplePerfKernels;
        // Media::AudioSamplePerfKernelsScaleClamp
        {
            Int16 src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = static_cast<Int16>((i * 97) % 30000 - 15000); } Int16 dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { AudioSamplePerfKernelsScaleClampReference(src, 1024, 20000, 10000, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { AudioSamplePerfKernels::AudioSamplePerfKernelsScaleClamp(src, 1024, 20000, 10000, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Media", "AudioSamplePerfKernelsScaleClamp",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Media::AudioSamplePerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { AudioSamplePerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { AudioSamplePerfKernels::AudioSamplePerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Media", "AudioSamplePerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Media::AudioSamplePerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(AudioSamplePerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(AudioSamplePerfKernels::AudioSamplePerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Media", "AudioSamplePerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Memory::ArenaBitsPerfKernels;
        // Memory::ArenaBitsPerfKernelsPopCountWords
        {
            UInt64 words[512]; for (int i = 0; i < 512; ++i) { words[i] = 0x9E3779B97F4A7C15ull ^ (static_cast<UInt64>(i) * 0xBF58476D1CE4E5B9ull); }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ArenaBitsPerfKernelsPopCountWordsReference(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ArenaBitsPerfKernels::ArenaBitsPerfKernelsPopCountWords(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Memory", "ArenaBitsPerfKernelsPopCountWords",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Memory::ArenaBitsPerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ArenaBitsPerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ArenaBitsPerfKernels::ArenaBitsPerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Memory", "ArenaBitsPerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Memory::ArenaBitsPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ArenaBitsPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ArenaBitsPerfKernels::ArenaBitsPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Memory", "ArenaBitsPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Microsoft::Win32TextPerfKernels;
        // Microsoft::Win32TextPerfKernelsParseUInt32
        {
            const char text[8] = {'1', '2', '3', '4', '5', '6', '7', '8'}; UInt32 parsed = 0;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(Win32TextPerfKernelsParseUInt32Reference(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(Win32TextPerfKernels::Win32TextPerfKernelsParseUInt32(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Microsoft", "Win32TextPerfKernelsParseUInt32",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Microsoft::Win32TextPerfKernelsCountAsciiClasses
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); SizeType classes[4];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { Win32TextPerfKernelsCountAsciiClassesReference(data, 4096, classes); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { Win32TextPerfKernels::Win32TextPerfKernelsCountAsciiClasses(data, 4096, classes); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Microsoft", "Win32TextPerfKernelsCountAsciiClasses",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Microsoft::Win32TextPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(Win32TextPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(Win32TextPerfKernels::Win32TextPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Microsoft", "Win32TextPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Net::PacketScanPerfKernels;
        // Net::PacketScanPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(PacketScanPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(PacketScanPerfKernels::PacketScanPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Net", "PacketScanPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Net::PacketScanPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(PacketScanPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(PacketScanPerfKernels::PacketScanPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Net", "PacketScanPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Net::PacketScanPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(PacketScanPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(PacketScanPerfKernels::PacketScanPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Net", "PacketScanPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Network::ProtocolPerfKernels;
        // Network::ProtocolPerfKernelsParseUInt32
        {
            const char text[8] = {'1', '2', '3', '4', '5', '6', '7', '8'}; UInt32 parsed = 0;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ProtocolPerfKernelsParseUInt32Reference(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ProtocolPerfKernels::ProtocolPerfKernelsParseUInt32(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Network", "ProtocolPerfKernelsParseUInt32",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Network::ProtocolPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ProtocolPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ProtocolPerfKernels::ProtocolPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Network", "ProtocolPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Network::ProtocolPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ProtocolPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ProtocolPerfKernels::ProtocolPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Network", "ProtocolPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Numerics::MatrixPerfKernels;
        // Numerics::MatrixPerfKernelsBlockedMatMul4
        {
            double a[256], b[256], out[256]; for (int i = 0; i < 256; ++i) { a[i] = (i % 17) * 0.1; b[i] = (i % 13) * 0.2; }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { MatrixPerfKernelsBlockedMatMul4Reference(a, b, out, 16); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { MatrixPerfKernels::MatrixPerfKernelsBlockedMatMul4(a, b, out, 16); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Numerics", "MatrixPerfKernelsBlockedMatMul4",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Numerics::MatrixPerfKernelsEvaluatePoly
        {
            const double coeff[8] = {1.0, -0.5, 0.25, -0.125, 0.0625, -0.03125, 0.015625, -0.0078125};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MatrixPerfKernelsEvaluatePolyReference(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MatrixPerfKernels::MatrixPerfKernelsEvaluatePoly(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Numerics", "MatrixPerfKernelsEvaluatePoly",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Numerics::MatrixPerfKernelsScaleClamp
        {
            Int16 src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = static_cast<Int16>((i * 97) % 30000 - 15000); } Int16 dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { MatrixPerfKernelsScaleClampReference(src, 1024, 20000, 10000, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { MatrixPerfKernels::MatrixPerfKernelsScaleClamp(src, 1024, 20000, 10000, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Numerics", "MatrixPerfKernelsScaleClamp",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::OSLibrary::SysInfoPerfKernels;
        // OSLibrary::SysInfoPerfKernelsCountAsciiClasses
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); SizeType classes[4];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { SysInfoPerfKernelsCountAsciiClassesReference(data, 4096, classes); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { SysInfoPerfKernels::SysInfoPerfKernelsCountAsciiClasses(data, 4096, classes); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "OSLibrary", "SysInfoPerfKernelsCountAsciiClasses",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // OSLibrary::SysInfoPerfKernelsParseUInt32
        {
            const char text[8] = {'1', '2', '3', '4', '5', '6', '7', '8'}; UInt32 parsed = 0;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(SysInfoPerfKernelsParseUInt32Reference(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(SysInfoPerfKernels::SysInfoPerfKernelsParseUInt32(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "OSLibrary", "SysInfoPerfKernelsParseUInt32",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // OSLibrary::SysInfoPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(SysInfoPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(SysInfoPerfKernels::SysInfoPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "OSLibrary", "SysInfoPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Reactive::EventPerfKernels;
        // Reactive::EventPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { EventPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { EventPerfKernels::EventPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Reactive", "EventPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Reactive::EventPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(EventPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(EventPerfKernels::EventPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Reactive", "EventPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Reactive::EventPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(EventPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(EventPerfKernels::EventPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Reactive", "EventPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Reflection::MetadataPerfKernels;
        // Reflection::MetadataPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MetadataPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MetadataPerfKernels::MetadataPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Reflection", "MetadataPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Reflection::MetadataPerfKernelsPopCountWords
        {
            UInt64 words[512]; for (int i = 0; i < 512; ++i) { words[i] = 0x9E3779B97F4A7C15ull ^ (static_cast<UInt64>(i) * 0xBF58476D1CE4E5B9ull); }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MetadataPerfKernelsPopCountWordsReference(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MetadataPerfKernels::MetadataPerfKernelsPopCountWords(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Reflection", "MetadataPerfKernelsPopCountWords",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Reflection::MetadataPerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MetadataPerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MetadataPerfKernels::MetadataPerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Reflection", "MetadataPerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Resources::ResourceKeyPerfKernels;
        // Resources::ResourceKeyPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ResourceKeyPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ResourceKeyPerfKernels::ResourceKeyPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Resources", "ResourceKeyPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Resources::ResourceKeyPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ResourceKeyPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ResourceKeyPerfKernels::ResourceKeyPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Resources", "ResourceKeyPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Resources::ResourceKeyPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ResourceKeyPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ResourceKeyPerfKernels::ResourceKeyPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Resources", "ResourceKeyPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::ReverseEngineering::BinaryPatternPerfKernels;
        // ReverseEngineering::BinaryPatternPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BinaryPatternPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BinaryPatternPerfKernels::BinaryPatternPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "ReverseEngineering", "BinaryPatternPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // ReverseEngineering::BinaryPatternPerfKernelsEncodeHex
        {
            UInt8 src[1024]; FillBenchBytes(src, 1024, 0x5A); char dst[2048];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { BinaryPatternPerfKernelsEncodeHexReference(src, 1024, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { BinaryPatternPerfKernels::BinaryPatternPerfKernelsEncodeHex(src, 1024, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "ReverseEngineering", "BinaryPatternPerfKernelsEncodeHex",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // ReverseEngineering::BinaryPatternPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BinaryPatternPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BinaryPatternPerfKernels::BinaryPatternPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "ReverseEngineering", "BinaryPatternPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Runtime::RuntimeBitsPerfKernels;
        // Runtime::RuntimeBitsPerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(RuntimeBitsPerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(RuntimeBitsPerfKernels::RuntimeBitsPerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Runtime", "RuntimeBitsPerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Runtime::RuntimeBitsPerfKernelsPopCountWords
        {
            UInt64 words[512]; for (int i = 0; i < 512; ++i) { words[i] = 0x9E3779B97F4A7C15ull ^ (static_cast<UInt64>(i) * 0xBF58476D1CE4E5B9ull); }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(RuntimeBitsPerfKernelsPopCountWordsReference(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(RuntimeBitsPerfKernels::RuntimeBitsPerfKernelsPopCountWords(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Runtime", "RuntimeBitsPerfKernelsPopCountWords",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Runtime::RuntimeBitsPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(RuntimeBitsPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(RuntimeBitsPerfKernels::RuntimeBitsPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Runtime", "RuntimeBitsPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Scripting::BytecodePerfKernels;
        // Scripting::BytecodePerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BytecodePerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BytecodePerfKernels::BytecodePerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Scripting", "BytecodePerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Scripting::BytecodePerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BytecodePerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BytecodePerfKernels::BytecodePerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Scripting", "BytecodePerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Scripting::BytecodePerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(BytecodePerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(BytecodePerfKernels::BytecodePerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Scripting", "BytecodePerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Security::AclScanPerfKernels;
        // Security::AclScanPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(AclScanPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(AclScanPerfKernels::AclScanPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Security", "AclScanPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Security::AclScanPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(AclScanPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(AclScanPerfKernels::AclScanPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Security", "AclScanPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Security::AclScanPerfKernelsCountAsciiClasses
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); SizeType classes[4];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { AclScanPerfKernelsCountAsciiClassesReference(data, 4096, classes); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { AclScanPerfKernels::AclScanPerfKernelsCountAsciiClasses(data, 4096, classes); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Security", "AclScanPerfKernelsCountAsciiClasses",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Serialization::WirePerfKernels;
        // Serialization::WirePerfKernelsEncodeHex
        {
            UInt8 src[1024]; FillBenchBytes(src, 1024, 0x5A); char dst[2048];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { WirePerfKernelsEncodeHexReference(src, 1024, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { WirePerfKernels::WirePerfKernelsEncodeHex(src, 1024, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Serialization", "WirePerfKernelsEncodeHex",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Serialization::WirePerfKernelsParseUInt32
        {
            const char text[8] = {'1', '2', '3', '4', '5', '6', '7', '8'}; UInt32 parsed = 0;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(WirePerfKernelsParseUInt32Reference(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(WirePerfKernels::WirePerfKernelsParseUInt32(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Serialization", "WirePerfKernelsParseUInt32",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Serialization::WirePerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(WirePerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(WirePerfKernels::WirePerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Serialization", "WirePerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::ServiceProcess::ServicePerfKernels;
        // ServiceProcess::ServicePerfKernelsCountAsciiClasses
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); SizeType classes[4];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { ServicePerfKernelsCountAsciiClassesReference(data, 4096, classes); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { ServicePerfKernels::ServicePerfKernelsCountAsciiClasses(data, 4096, classes); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "ServiceProcess", "ServicePerfKernelsCountAsciiClasses",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // ServiceProcess::ServicePerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { ServicePerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { ServicePerfKernels::ServicePerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "ServiceProcess", "ServicePerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // ServiceProcess::ServicePerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(ServicePerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(ServicePerfKernels::ServicePerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "ServiceProcess", "ServicePerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::SignalProcessing::DspPerfKernels;
        // SignalProcessing::DspPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { DspPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { DspPerfKernels::DspPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "SignalProcessing", "DspPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // SignalProcessing::DspPerfKernelsScaleClamp
        {
            Int16 src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = static_cast<Int16>((i * 97) % 30000 - 15000); } Int16 dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { DspPerfKernelsScaleClampReference(src, 1024, 20000, 10000, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { DspPerfKernels::DspPerfKernelsScaleClamp(src, 1024, 20000, 10000, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "SignalProcessing", "DspPerfKernelsScaleClamp",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // SignalProcessing::DspPerfKernelsEvaluatePoly
        {
            const double coeff[8] = {1.0, -0.5, 0.25, -0.125, 0.0625, -0.03125, 0.015625, -0.0078125};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(DspPerfKernelsEvaluatePolyReference(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(DspPerfKernels::DspPerfKernelsEvaluatePoly(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "SignalProcessing", "DspPerfKernelsEvaluatePoly",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Text::Utf8PerfKernels;
        // Text::Utf8PerfKernelsCountAsciiClasses
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); SizeType classes[4];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { Utf8PerfKernelsCountAsciiClassesReference(data, 4096, classes); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { Utf8PerfKernels::Utf8PerfKernelsCountAsciiClasses(data, 4096, classes); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Text", "Utf8PerfKernelsCountAsciiClasses",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Text::Utf8PerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(Utf8PerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(Utf8PerfKernels::Utf8PerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Text", "Utf8PerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Text::Utf8PerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(Utf8PerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(Utf8PerfKernels::Utf8PerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Text", "Utf8PerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Threading::SyncBitsPerfKernels;
        // Threading::SyncBitsPerfKernelsPopCountWords
        {
            UInt64 words[512]; for (int i = 0; i < 512; ++i) { words[i] = 0x9E3779B97F4A7C15ull ^ (static_cast<UInt64>(i) * 0xBF58476D1CE4E5B9ull); }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(SyncBitsPerfKernelsPopCountWordsReference(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(SyncBitsPerfKernels::SyncBitsPerfKernelsPopCountWords(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Threading", "SyncBitsPerfKernelsPopCountWords",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Threading::SyncBitsPerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(SyncBitsPerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(SyncBitsPerfKernels::SyncBitsPerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Threading", "SyncBitsPerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Threading::SyncBitsPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { SyncBitsPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { SyncBitsPerfKernels::SyncBitsPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Threading", "SyncBitsPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Time::CalendarPerfKernels;
        // Time::CalendarPerfKernelsParseUInt32
        {
            const char text[8] = {'1', '2', '3', '4', '5', '6', '7', '8'}; UInt32 parsed = 0;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(CalendarPerfKernelsParseUInt32Reference(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(CalendarPerfKernels::CalendarPerfKernelsParseUInt32(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Time", "CalendarPerfKernelsParseUInt32",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Time::CalendarPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(CalendarPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(CalendarPerfKernels::CalendarPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Time", "CalendarPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Time::CalendarPerfKernelsEvaluatePoly
        {
            const double coeff[8] = {1.0, -0.5, 0.25, -0.125, 0.0625, -0.03125, 0.015625, -0.0078125};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(CalendarPerfKernelsEvaluatePolyReference(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(CalendarPerfKernels::CalendarPerfKernelsEvaluatePoly(0.375, coeff)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Time", "CalendarPerfKernelsEvaluatePoly",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Timers::TimerWheelPerfKernels;
        // Timers::TimerWheelPerfKernelsTrailingZeros64
        {
            UInt64 value = 0x8000000000000000ull;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(TimerWheelPerfKernelsTrailingZeros64Reference(value)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(TimerWheelPerfKernels::TimerWheelPerfKernelsTrailingZeros64(value)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Timers", "TimerWheelPerfKernelsTrailingZeros64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Timers::TimerWheelPerfKernelsPopCountWords
        {
            UInt64 words[512]; for (int i = 0; i < 512; ++i) { words[i] = 0x9E3779B97F4A7C15ull ^ (static_cast<UInt64>(i) * 0xBF58476D1CE4E5B9ull); }
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(TimerWheelPerfKernelsPopCountWordsReference(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(TimerWheelPerfKernels::TimerWheelPerfKernelsPopCountWords(words, 512)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Timers", "TimerWheelPerfKernelsPopCountWords",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Timers::TimerWheelPerfKernelsSlidingSum
        {
            double src[1024]; for (int i = 0; i < 1024; ++i) { src[i] = (i & 15) * 0.25; } double dst[1024];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { TimerWheelPerfKernelsSlidingSumReference(src, 1024, 16, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { TimerWheelPerfKernels::TimerWheelPerfKernelsSlidingSum(src, 1024, 16, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Timers", "TimerWheelPerfKernelsSlidingSum",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Transactions::WalPerfKernels;
        // Transactions::WalPerfKernelsEncodeHex
        {
            UInt8 src[1024]; FillBenchBytes(src, 1024, 0x5A); char dst[2048];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { WalPerfKernelsEncodeHexReference(src, 1024, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { WalPerfKernels::WalPerfKernelsEncodeHex(src, 1024, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Transactions", "WalPerfKernelsEncodeHex",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Transactions::WalPerfKernelsHash64
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(WalPerfKernelsHash64Reference(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(WalPerfKernels::WalPerfKernelsHash64(data, 4096, 0x123456789ABCDEF0ull)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Transactions", "WalPerfKernelsHash64",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Transactions::WalPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(WalPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(WalPerfKernels::WalPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Transactions", "WalPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::WebUi::MarkupPerfKernels;
        // WebUi::MarkupPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MarkupPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MarkupPerfKernels::MarkupPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "WebUi", "MarkupPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // WebUi::MarkupPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MarkupPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MarkupPerfKernels::MarkupPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "WebUi", "MarkupPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // WebUi::MarkupPerfKernelsEncodeHex
        {
            UInt8 src[1024]; FillBenchBytes(src, 1024, 0x5A); char dst[2048];
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { MarkupPerfKernelsEncodeHexReference(src, 1024, dst); naiveSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { MarkupPerfKernels::MarkupPerfKernelsEncodeHex(src, 1024, dst); optSink += 1; }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "WebUi", "MarkupPerfKernelsEncodeHex",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        using ASL::Xml::MarkupScanPerfKernels;
        // Xml::MarkupScanPerfKernelsFindFirstInSet
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B); const UInt8 set[8] = {0x3A, 0x3B, 0x3C, 0x3D, 0x0A, 0x0D, 0x09, 0x20};
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MarkupScanPerfKernelsFindFirstInSetReference(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MarkupScanPerfKernels::MarkupScanPerfKernelsFindFirstInSet(data, 4096, set, 8)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Xml", "MarkupScanPerfKernelsFindFirstInSet",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Xml::MarkupScanPerfKernelsCountByte
        {
            UInt8 data[4096]; FillBenchBytes(data, 4096, 0x3B);
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MarkupScanPerfKernelsCountByteReference(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MarkupScanPerfKernels::MarkupScanPerfKernelsCountByte(data, 4096, 0x3B)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Xml", "MarkupScanPerfKernelsCountByte",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
        // Xml::MarkupScanPerfKernelsParseUInt32
        {
            const char text[8] = {'1', '2', '3', '4', '5', '6', '7', '8'}; UInt32 parsed = 0;
            volatile UInt64 naiveSink = 0, optSink = 0;
            const double naiveUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { naiveSink += static_cast<UInt64>(MarkupScanPerfKernelsParseUInt32Reference(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            const double optUs = BestMilliseconds([&]()
            {
                for (int rep = 0; rep < 1000; ++rep) { optSink += static_cast<UInt64>(MarkupScanPerfKernels::MarkupScanPerfKernelsParseUInt32(text, 8, parsed)); }
            }, 5) * 1000.0 / 1000.0;
            g_sink += naiveSink + optSink;
            std::printf("%s\t%s\t%.4f\t%.4f\t%.2fx\n", "Xml", "MarkupScanPerfKernelsParseUInt32",
                        naiveUs, optUs, naiveUs / (optUs > 1e-9 ? optUs : 1e-9));
        }
    std::printf("sink=%llu\n", static_cast<unsigned long long>(g_sink));
    return 0;
}
