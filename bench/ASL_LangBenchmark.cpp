// ============================================================================
//  bench/ASL_LangBenchmark.cpp
//  ASL 跨语言对照基准（ASL C++ vs C#/.NET 11 vs CPython 3.13）
//  --------------------------------------------------------------------------
//  与 tools/langbench/csharp/Program.cs、tools/langbench/python/lang_bench.py
//  逐项同工作负载：StringBuilder、整数/浮点格式化、切分、字典、拼接、子串、
//  大小写、查找、Join、解析。输出格式与 C# 基准一致，便于并排比表。
//
//  用法：./build.sh langbench
// ============================================================================

#include "../ASL/Core/Core.h"
#include "../ASL/Collections/Dictionary.h"
#include "../ASL/Collections/List.h"
#include "../ASL/Runtime/Convert.h"
#include "../ASL/String.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
    using namespace ASL;
    using Clock = std::chrono::steady_clock;
    double g_sink = 0.0;
    long long g_lenSink = 0;
    unsigned char g_consumeSink = 0;

    /// <summary>真读一遍字节，阻止编译器消除临时对象。</summary>
    void ConsumeText(const String& text)
    {
        const char* data = text.Data();
        const SizeType length = text.Length();
        UInt64 sum = 0;
        for (SizeType i = 0; i < length; ++i)
        {
            sum += static_cast<unsigned char>(data[i]);
        }
        g_consumeSink = static_cast<unsigned char>(g_consumeSink ^ static_cast<unsigned char>(sum));
    }

    double BestMs(int rounds, const std::function<void()>& body)
    {
        body();
        double best = 1.0e300;
        for (int round = 0; round < rounds; ++round)
        {
            const auto started = Clock::now();
            body();
            const auto finished = Clock::now();
            const double ms = std::chrono::duration<double, std::milli>(finished - started).count();
            if (ms < best) { best = ms; }
        }
        return best;
    }

    void Row(const char* name, double ms, long long operations)
    {
        const double ns = operations > 0 ? ms * 1.0e6 / static_cast<double>(operations) : 0.0;
        std::printf("%-42s %9.3f ms %10.1f ns/op\n", name, ms, ns);
    }

    /// <summary>与 C# 基准同分布的 xorshift 64 位键（17 字符十六进制）。</summary>
    Collections::List<String> MakeKeys(int count)
    {
        Collections::List<String> keys;
        keys.Reserve(count);
        UInt64 state = 0x9E3779B97F4A7C15ull;
        char buffer[24];
        for (int i = 0; i < count; ++i)
        {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            std::snprintf(buffer, sizeof(buffer), "k%016llx", static_cast<unsigned long long>(state));
            keys.PushBack(String(buffer));
        }
        return keys;
    }
}

int main()
{
    const int Count = 200000;
    const Collections::List<String> keys = MakeKeys(Count);
    std::vector<Int64> ints(static_cast<std::size_t>(Count));
    std::vector<double> doubles(static_cast<std::size_t>(Count));
    for (int i = 0; i < Count; ++i)
    {
        ints[static_cast<std::size_t>(i)] = static_cast<Int64>(i) * 104729 - 9000000000LL;
        doubles[static_cast<std::size_t>(i)] = (i % 10000) * 0.375 + 0.125;
    }

    // 1) StringBuilder 1000 appends x200
    {
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int r = 0; r < 200; ++r)
            {
                StringBuilder builder;
                for (int i = 0; i < 1000; ++i) { builder.Append(StringView("chunk_of_text_")); }
                total += static_cast<long long>(builder.Length());
            }
            g_lenSink += total;
        });
        Row("StringBuilder 1000 appends x200", ms, 200);
    }

    // 2) StringBuilder 12 fields x100k
    {
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int r = 0; r < 100000; ++r)
            {
                StringBuilder builder;
                for (int i = 0; i < 12; ++i)
                {
                    builder.Append("item").Append(i).Append(',');
                }
                total += static_cast<long long>(builder.Length());
            }
            g_lenSink += total;
        });
        Row("StringBuilder 12 fields x100k", ms, 100000);
    }

    // 3) StringBuilder 1000x abcd x1000
    {
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int r = 0; r < 1000; ++r)
            {
                StringBuilder builder;
                for (int i = 0; i < 1000; ++i) { builder.Append("abcd"); }
                total += static_cast<long long>(builder.Length());
            }
            g_lenSink += total;
        });
        Row("StringBuilder 1000x abcd x1000", ms, 1000);
    }

    // 4) Int64 -> 文本 200k
    {
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int i = 0; i < Count; ++i)
            {
                total += static_cast<long long>(
                    Runtime::Convert::ToString(ints[static_cast<std::size_t>(i)]).Length());
            }
            g_lenSink += total;
        });
        Row("Int64.ToString 200k", ms, Count);
    }

    // 5) double -> 文本 200k
    {
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int i = 0; i < Count; ++i)
            {
                total += static_cast<long long>(
                    Runtime::Convert::ToString(doubles[static_cast<std::size_t>(i)]).Length());
            }
            g_lenSink += total;
        });
        Row("Double.ToString G15 200k", ms, Count);
    }

    // 6) Split(',') 64 fields x50k
    {
        StringBuilder lineBuilder;
        for (int field = 0; field < 64; ++field)
        {
            if (field != 0) { lineBuilder.Append(','); }
            lineBuilder.Append("field_value_0123456789");
        }
        const String line = lineBuilder.ToString();
        const StringView lineView = line.View();
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int r = 0; r < 50000; ++r)
            {
                total += static_cast<long long>(lineView.Split(',').Count());
            }
            g_lenSink += total;
        });
        Row("Split(',') 64 fields x50k", ms, 50000);
    }

    // 7) Dictionary<String,int> insert 200k
    {
        const double ms = BestMs(5, [&]() {
            Collections::Dictionary<String, int> dictionary;
            dictionary.Reserve(Count);
            for (int i = 0; i < Count; ++i) { dictionary.Insert(keys[static_cast<SizeType>(i)], i); }
            g_lenSink += static_cast<long long>(dictionary.Count());
        });
        Row("Dictionary<String,int> insert 200k", ms, Count);
    }

    // 8) Dictionary<String,int> lookup 200k
    {
        Collections::Dictionary<String, int> dictionary;
        dictionary.Reserve(Count);
        for (int i = 0; i < Count; ++i) { dictionary.Insert(keys[static_cast<SizeType>(i)], i); }
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int i = 0; i < Count; ++i)
            {
                const int* found =
                    dictionary.TryGetValue(StringView(keys[static_cast<SizeType>(i)]));
                total += found != nullptr ? *found : -1;
            }
            g_lenSink += total;
        });
        Row("Dictionary<String,int> lookup 200k", ms, Count);
    }

    // 9) Dictionary<int,int> insert 200k
    {
        const double ms = BestMs(5, [&]() {
            Collections::Dictionary<int, int> dictionary;
            dictionary.Reserve(Count);
            for (int i = 0; i < Count; ++i) { dictionary.Insert(i, i); }
            g_lenSink += static_cast<long long>(dictionary.Count());
        });
        Row("Dictionary<int,int> insert 200k", ms, Count);
    }

    // 10) Dictionary<int,int> lookup 200k
    {
        Collections::Dictionary<int, int> dictionary;
        dictionary.Reserve(Count);
        for (int i = 0; i < Count; ++i) { dictionary.Insert(i, i); }
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int i = 0; i < Count; ++i)
            {
                const int* found = dictionary.TryGetValue(i);
                total += found != nullptr ? *found : -1;
            }
            g_lenSink += total;
        });
        Row("Dictionary<int,int> lookup 200k", ms, Count);
    }

    // 11) String concat 200k
    {
        const String prefix = keys[0];
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int i = 0; i < Count; ++i)
            {
                const String text = prefix + "_suffix_value";
                total += static_cast<long long>(text.Length());
            }
            g_lenSink += total;
        });
        Row("String concat 200k", ms, Count);
    }

    // 12) Substring(4,8) 200k
    {
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int i = 0; i < Count; ++i)
            {
                ConsumeText(keys[static_cast<SizeType>(i)].SubString(4, 8));
                total += 8;
            }
            g_lenSink += total;
        });
        Row("Substring(4,8) 200k", ms, Count);
    }

    // 13) ToUpper 1MB
    {
        StringBuilder textBuilder;
        for (int r = 0; r < 25000; ++r)
        {
            textBuilder.Append("The Quick Brown Fox Jumps Over 1234567890. ");
        }
        const String text = textBuilder.ToString();
        const double ms = BestMs(5, [&]() {
            ConsumeText(text.ToUpper());
            g_lenSink += 1;
        });
        Row("ToUpper 1MB", ms, 1);
    }

    // 14) IndexOf('7') 320k
    {
        Collections::List<String> small;
        small.Reserve(64);
        for (int i = 0; i < 64; ++i) { small.PushBack(keys[static_cast<SizeType>(i)]); }
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int r = 0; r < 5000; ++r)
            {
                for (int i = 0; i < 64; ++i)
                {
                    total += static_cast<long long>(small[static_cast<SizeType>(i)].IndexOf('7'));
                }
            }
            g_lenSink += total;
        });
        Row("IndexOf(char) 320k", ms, 320000);
    }

    // 15) Join 64 parts x1000
    {
        Collections::List<String> parts;
        parts.Reserve(64);
        for (int i = 0; i < 64; ++i) { parts.PushBack(String("part")); }
        const double ms = BestMs(5, [&]() {
            long long total = 0;
            for (int r = 0; r < 1000; ++r)
            {
                total += static_cast<long long>(
                    String::Join(StringView(","), parts).Length());
            }
            g_lenSink += total;
        });
        Row("String.Join 64 parts x1000", ms, 1000);
    }

    // 16) Int64.Parse / Double.Parse 200k
    {
        Collections::List<String> texts;
        Collections::List<String> doubleTexts;
        texts.Reserve(Count);
        doubleTexts.Reserve(Count);
        for (int i = 0; i < Count; ++i)
        {
            texts.PushBack(Runtime::Convert::ToString(ints[static_cast<std::size_t>(i)]));
            doubleTexts.PushBack(Runtime::Convert::ToString(doubles[static_cast<std::size_t>(i)]));
        }
        const double intMs = BestMs(5, [&]() {
            long long total = 0;
            for (int i = 0; i < Count; ++i)
            {
                total += Runtime::Convert::ToInt64(StringView(texts[static_cast<SizeType>(i)]));
            }
            g_lenSink += total;
        });
        Row("Int64.Parse 200k", intMs, Count);
        const double doubleMs = BestMs(5, [&]() {
            double total = 0;
            for (int i = 0; i < Count; ++i)
            {
                total += Runtime::Convert::ToDouble(StringView(doubleTexts[static_cast<SizeType>(i)]));
            }
            g_sink += total;
        });
        Row("Double.Parse 200k", doubleMs, Count);
    }

    std::printf("sink=%g\n", g_sink + static_cast<double>(g_lenSink) +
              static_cast<double>(g_consumeSink));
    return 0;
}
