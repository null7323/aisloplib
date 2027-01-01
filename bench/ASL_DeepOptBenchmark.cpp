// ============================================================================
//  bench/ASL_DeepOptBenchmark.cpp
//  主库常用函数深度优化基准：逐组对比 ASL 与 std 基线（或绝对吞吐）。
//  比值列 = ASL / std；> 1.05 视为有优化空间，< 1 表示 ASL 更快。
// ============================================================================

#include "../ASL/Core/Core.h"
#include "../ASL/String.h"
#include "../ASL/Collections/List.h"
#include "../ASL/Collections/Dictionary.h"
#include "../ASL/Buffers/MemoryExtensions.h"
#include "../ASL/Runtime/Convert.h"
#include "../ASL/Serialization/Json.h"
#include "../ASL/Text/Encoding.h"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    using Clock = std::chrono::steady_clock;
    using namespace ASL;
    using namespace ASL::Collections;
    using ConvertApi = ASL::Runtime::Convert;

    double g_sink = 0.0;

    template <typename Fn>
    double MeasureNs(Fn&& fn, int rounds, SizeType operations)
    {
        double best = 1e300;
        for (int r = 0; r < rounds; ++r)
        {
            const auto start = Clock::now();
            fn();
            const auto end = Clock::now();
            const double ns = std::chrono::duration<double, std::nano>(end - start).count();
            if (ns < best) { best = ns; }
        }
        return best / static_cast<double>(operations);
    }

    void Report(const char* name, double ours, double baseline)
    {
        const double ratio = baseline > 0.0 ? ours / baseline : 0.0;
        std::printf("%-46s %9.2f ns/op  base=%9.2f  ratio=%5.2fx\n",
                    name, ours, baseline, ratio);
    }

    void ConsumeText(const String& text)
    {
        UInt64 sum = 0;
        const char* data = text.Data();
        for (SizeType i = 0; i < text.Length(); ++i)
        {
            sum += static_cast<unsigned char>(data[i]);
        }
        g_sink += static_cast<double>(sum) + static_cast<double>(text.Length());
    }

    std::mt19937_64 MakeRng() { return std::mt19937_64(20270101ULL); }
}

int main()
{
    std::printf("=== ASL 主库深度优化基准（release, Windows x64）===\n");

    // ---------------- 字符串 ----------------
    {
        const std::string s64(64, 'x');
        const std::string s4k = []()
        {
            std::string s(4096, 'x');
            s[3900] = 'Q';
            return s;
        }();
        const String a64(s64.c_str());
        const String a4k(s4k.c_str());
        constexpr SizeType Rounds = 200000;

        {
            volatile SizeType sink = 0;
            double ours = MeasureNs([&]()
            {
                for (SizeType i = 0; i < Rounds; ++i) { sink += a64.IndexOf('Q'); }
            }, 5, Rounds);
            double base = MeasureNs([&]()
            {
                for (SizeType i = 0; i < Rounds; ++i) { sink += s64.find('Q'); }
            }, 5, Rounds);
            Report("String::IndexOf(char) 64B miss", ours, base);
            ours = MeasureNs([&]()
            {
                for (SizeType i = 0; i < Rounds; ++i) { sink += a4k.IndexOf('Q'); }
            }, 5, Rounds);
            base = MeasureNs([&]()
            {
                for (SizeType i = 0; i < Rounds; ++i) { sink += s4k.find('Q'); }
            }, 5, Rounds);
            Report("String::IndexOf(char) 4KB hit", ours, base);
            (void)sink;
        }
        {
            const std::string needle = "xxxxQ";
            const String aneedle(needle.c_str());
            volatile SizeType sink = 0;
            double ours = MeasureNs([&]()
            {
                for (SizeType i = 0; i < 20000; ++i) { sink += a4k.IndexOf(aneedle.View()); }
            }, 5, 20000);
            double base = MeasureNs([&]()
            {
                for (SizeType i = 0; i < 20000; ++i) { sink += s4k.find(needle); }
            }, 5, 20000);
            Report("String::IndexOf(sub 5B) 4KB", ours, base);
            ours = MeasureNs([&]()
            {
                for (SizeType i = 0; i < 20000; ++i) { sink += a4k.LastIndexOf(aneedle.View()); }
            }, 5, 20000);
            base = MeasureNs([&]()
            {
                for (SizeType i = 0; i < 20000; ++i) { sink += s4k.rfind(needle); }
            }, 5, 20000);
            Report("String::LastIndexOf(sub 5B) 4KB", ours, base);
            (void)sink;
        }
        {
            const String ws(" \t\r\n  hello world \t\n ");
            volatile SizeType sink = 0;
            double ours = MeasureNs([&]()
            {
                for (SizeType i = 0; i < 200000; ++i) { sink += ws.Trim().Length(); }
            }, 5, 200000);
            double base = MeasureNs([&]()
            {
                const std::string raw(ws.Data(), ws.Length());
                for (SizeType i = 0; i < 200000; ++i)
                {
                    const char* b = raw.data();
                    const char* e = b + raw.size();
                    const char* p = b;
                    while (p < e && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) { ++p; }
                    const char* q = e;
                    while (q > p && (q[-1] == ' ' || q[-1] == '\t' || q[-1] == '\r' || q[-1] == '\n')) { --q; }
                    const std::string trimmed(p, static_cast<SizeType>(q - p));
                    sink += trimmed.size();
                }
            }, 5, 200000);
            Report("String::Trim() 27B", ours, base);
            (void)sink;
        }
        {
            const String csv = []()
            {
                StringBuilder b;
                for (int i = 0; i < 63; ++i) { b.Append("f"); b.Append(static_cast<UInt64>(i)); b.Append(','); }
                b.Append("last");
                return b.ToStringMove();
            }();
            volatile SizeType sink = 0;
            double ours = MeasureNs([&]()
            {
                for (SizeType i = 0; i < 50000; ++i)
                {
                    const auto parts = csv.Split(',');
                    sink += parts.Count();
                }
            }, 5, 50000);
            double base = MeasureNs([&]()
            {
                const std::string_view raw(csv.Data(), csv.Length());
                for (SizeType i = 0; i < 50000; ++i)
                {
                    std::vector<std::string> parts;
                    parts.reserve(64);
                    SizeType start = 0;
                    for (SizeType j = 0; j <= raw.size(); ++j)
                    {
                        if (j == raw.size() || raw[j] == ',')
                        {
                            parts.emplace_back(raw.substr(start, j - start));
                            start = j + 1;
                        }
                    }
                    sink += parts.size();
                }
            }, 5, 50000);
            Report("String::Split(',') 64 fields", ours, base);
            (void)sink;
        }
    }

    // ---------------- List ----------------
    {
        constexpr SizeType N = 200000;
        List<Int32> list;
        list.Reserve(N);
        std::vector<Int32> vec;
        vec.reserve(N);
        for (SizeType i = 0; i < N; ++i) { list.Add(static_cast<Int32>(i)); vec.push_back(static_cast<Int32>(i)); }
        volatile SizeType sink = 0;
        double ours = MeasureNs([&]()
        {
            List<Int32> copy;
            for (Int32 v : list) { copy.Add(v); }
            sink += copy.Count();
        }, 5, N);
        double base = MeasureNs([&]()
        {
            std::vector<Int32> copy;
            for (Int32 v : vec) { copy.push_back(v); }
            sink += copy.size();
        }, 5, N);
        Report("List<int>::Add 200k prealloc-like", ours, base);

        ours = MeasureNs([&]()
        {
            List<Int32> copy = list;
            copy.RemoveRange(1000, 1000);
            sink += copy.Count();
        }, 5, 1000);
        base = MeasureNs([&]()
        {
            std::vector<Int32> copy = vec;
            copy.erase(copy.begin() + 1000, copy.begin() + 2000);
            sink += copy.size();
        }, 5, 1000);
        Report("List<int>::RemoveRange(1000,1000)", ours, base);

        ours = MeasureNs([&]()
        {
            List<Int32> copy;
            copy.Add(1);
            for (SizeType i = 0; i < 100; ++i) { copy.Insert(0, static_cast<Int32>(i)); }
            sink += copy.Count();
        }, 5, 100);
        base = MeasureNs([&]()
        {
            std::vector<Int32> copy;
            copy.push_back(1);
            for (SizeType i = 0; i < 100; ++i) { copy.insert(copy.begin(), static_cast<Int32>(i)); }
            sink += copy.size();
        }, 5, 100);
        Report("List<int>::Insert(0) 100 times", ours, base);

        ours = MeasureNs([&]()
        {
            sink += list.Contains(199998) ? 1u : 0u;
        }, 50, N);
        base = MeasureNs([&]()
        {
            sink += std::find(vec.begin(), vec.end(), 199998) != vec.end() ? 1u : 0u;
        }, 50, N);
        Report("List<int>::Contains last of 200k", ours, base);
        (void)sink;
    }

    // ---------------- 位运算 ----------------
    {
        constexpr SizeType Words = 16384;
        std::vector<UInt64> data(Words);
        std::mt19937_64 rng = MakeRng();
        for (SizeType i = 0; i < Words; ++i) { data[i] = rng(); }
        volatile UInt64 sink = 0;
        double ours = MeasureNs([&]()
        {
            UInt64 total = 0;
            for (SizeType i = 0; i < Words; ++i)
            {
                total += static_cast<UInt64>(ASL::BitOperations::PopCount(data[i]));
            }
            sink += total;
        }, 10, Words);
        double base = MeasureNs([&]()
        {
            UInt64 total = 0;
            for (SizeType i = 0; i < Words; ++i)
            {
                total += static_cast<UInt64>(std::popcount(data[i]));
            }
            sink += total;
        }, 10, Words);
        Report("PopCount word loop 16k", ours, base);

        ours = MeasureNs([&]()
        {
            UInt64 total = 0;
            for (SizeType i = 0; i < Words; ++i)
            {
                total += static_cast<UInt64>(ASL::BitOperations::CountTrailingZeros(data[i] | 1u));
                total += static_cast<UInt64>(ASL::BitOperations::CountLeadingZeros(data[i] | 1u));
            }
            sink += total;
        }, 10, Words);
        base = MeasureNs([&]()
        {
            UInt64 total = 0;
            for (SizeType i = 0; i < Words; ++i)
            {
                total += static_cast<UInt64>(std::countr_zero(data[i] | 1u));
                total += static_cast<UInt64>(std::countl_zero(data[i] | 1u));
            }
            sink += total;
        }, 10, Words);
        Report("Ctz+Clz word loop 16k", ours, base);
        (void)sink;
    }

    // ---------------- 数值转换 ----------------
    {
        constexpr SizeType Rounds = 100000;
        std::vector<Int64> ints(Rounds);
        std::vector<double> doubles(Rounds);
        std::mt19937_64 rng = MakeRng();
        for (SizeType i = 0; i < Rounds; ++i)
        {
            ints[i] = static_cast<Int64>(rng() % 1000000000000ULL);
            doubles[i] = static_cast<double>(static_cast<Int64>(rng() % 1000000000ULL)) / 1000.0;
        }
        volatile SizeType sink = 0;
        double ours = MeasureNs([&]()
        {
            for (SizeType i = 0; i < Rounds; ++i) { ConsumeText(ConvertApi::ToString(ints[i])); }
        }, 5, Rounds);
        double base = MeasureNs([&]()
        {
            for (SizeType i = 0; i < Rounds; ++i)
            {
                const std::string text = std::to_string(ints[i]);
                UInt64 sum = 0;
                for (char c : text) { sum += static_cast<unsigned char>(c); }
                sink += sum + text.size();
            }
        }, 5, Rounds);
        Report("ConvertApi::ToString(Int64)", ours, base);

        ours = MeasureNs([&]()
        {
            for (SizeType i = 0; i < Rounds; ++i) { sink += ConvertApi::ToInt64(ConvertApi::ToString(ints[i])); }
        }, 3, Rounds);
        base = MeasureNs([&]()
        {
            for (SizeType i = 0; i < Rounds; ++i) { sink += std::stoll(std::to_string(ints[i])); }
        }, 3, Rounds);
        Report("ToString+ToInt64 roundtrip", ours, base);
        (void)sink;
    }

    // ---------------- 字节与内存操作 ----------------
    {
        constexpr SizeType N = 65536;
        std::vector<UInt8> a(N), b(N);
        std::mt19937_64 rng = MakeRng();
        for (SizeType i = 0; i < N; ++i) { a[i] = static_cast<UInt8>(rng() & 0xFFu); b[i] = a[i]; }
        b[N - 1] ^= 1u;
        volatile SizeType sink = 0;
        double ours = MeasureNs([&]()
        {
            sink += MemoryExtensions::SequenceEqual(Collections::Span<const UInt8>(a.data(), N),
                                                     Collections::Span<const UInt8>(b.data(), N)) ? 1u : 0u;
        }, 200, N);
        double base = MeasureNs([&]()
        {
            sink += std::memcmp(a.data(), b.data(), N) == 0 ? 1u : 0u;
        }, 200, N);
        Report("SequenceEqual bytes 64KB (last diff)", ours, base);

        ours = MeasureNs([&]()
        {
            MemoryExtensions::Fill(Collections::Span<UInt8>(a.data(), N), static_cast<UInt8>(7));
        }, 200, N);
        base = MeasureNs([&]()
        {
            std::memset(a.data(), 7, N);
        }, 200, N);
        Report("MemoryExtensions::Fill bytes 64KB", ours, base);

        constexpr SizeType Ints = 16384;
        std::vector<Int32> ia(Ints), ib(Ints);
        for (SizeType i = 0; i < Ints; ++i) { ia[i] = ib[i] = static_cast<Int32>(i); }
        ours = MeasureNs([&]()
        {
            MemoryExtensions::Reverse(Collections::Span<Int32>(ia.data(), Ints));
        }, 200, Ints);
        base = MeasureNs([&]()
        {
            std::reverse(ib.begin(), ib.end());
        }, 200, Ints);
        Report("MemoryExtensions::Reverse int 64KB", ours, base);

        std::vector<UInt8> ba(N), bb(N);
        for (SizeType i = 0; i < N; ++i) { ba[i] = bb[i] = static_cast<UInt8>(i); }
        ours = MeasureNs([&]()
        {
            MemoryExtensions::Reverse(Collections::Span<UInt8>(ba.data(), N));
        }, 200, N);
        base = MeasureNs([&]()
        {
            std::reverse(bb.begin(), bb.end());
        }, 200, N);
        Report("MemoryExtensions::Reverse bytes 64KB", ours, base);
        (void)sink;
    }

    // ---------------- 哈希表 ----------------
    {
        constexpr SizeType N = 200000;
        std::vector<Int64> keys(N);
        std::mt19937_64 rng = MakeRng();
        for (SizeType i = 0; i < N; ++i) { keys[i] = static_cast<Int64>(rng()); }
        volatile Int64 sink = 0;
        double ours = MeasureNs([&]()
        {
            Collections::Dictionary<Int64, Int64> map;
            for (SizeType i = 0; i < N; ++i) { map[keys[i]] = static_cast<Int64>(i); }
            Int64 sum = 0;
            for (SizeType i = 0; i < N; ++i) { sum += map[keys[i]]; }
            sink += sum;
        }, 5, N * 2);
        double base = MeasureNs([&]()
        {
            std::unordered_map<Int64, Int64> map;
            map.reserve(N);
            for (SizeType i = 0; i < N; ++i) { map[keys[i]] = static_cast<Int64>(i); }
            Int64 sum = 0;
            for (SizeType i = 0; i < N; ++i) { sum += map[keys[i]]; }
            sink += sum;
        }, 5, N * 2);
        Report("Dictionary<Int64,Int64> insert+lookup", ours, base);
        (void)sink;
    }

    std::printf("[sink] %.3f\n", g_sink);
    return 0;
}
