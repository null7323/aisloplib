// ============================================================================
//  bench/ASL_InfraBenchmark.cpp
//  基础设施微基准：SplitView / 自然序排序 / 整数转文本
//
//  用法：./build.sh infrabench
//
//  说明
//  --------------------------------------------------------------------------
//  * 每个优化都带一个同语义的本地基线实现，先校验输出一致再计时；
//  * SplitView：逐字节扫描 vs memchr 跳跃；
//  * NaturalSort：比较器排序 vs 预生成键排序（大/小列表各一组）；
//  * LexicalCast：snprintf vs to_chars；
//  * 只用于同机相对比较。
// ============================================================================

#include "../ASL/String.h"
#include "../ASL/Text/NaturalSort.h"
#include "../ASL/Text/LexicalCast.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <vector>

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

    /// <summary>逐字节切分（SplitView 优化前的做法）。</summary>
    Collections::List<StringView> SplitSlow(StringView text, char separator)
    {
        Collections::List<StringView> parts;
        SizeType start = 0;
        for (SizeType i = 0; i <= text.Length(); ++i)
        {
            if (i != text.Length() && text[i] != separator) { continue; }
            parts.PushBack(StringView(text.Data() + start, i - start));
            start = i + 1;
        }
        return parts;
    }

    /// <summary>多分隔符逐字节切分（SplitAny 优化前的做法：每个字符线性查分隔符集合）。</summary>
    Collections::List<StringView> SplitAnySlow(StringView text, StringView separators)
    {
        Collections::List<StringView> parts;
        SizeType start = 0;
        for (SizeType i = 0; i <= text.Length(); ++i)
        {
            if (i != text.Length() && !separators.Contains(text[i])) { continue; }
            parts.PushBack(StringView(text.Data() + start, i - start));
            start = i + 1;
        }
        return parts;
    }

    String MakeName(int index, bool zeroPad)
    {
        char buffer[64];
        if (zeroPad)
        {
            std::snprintf(buffer, sizeof(buffer), "image-%06d-layer.txt", index);
        }
        else
        {
            std::snprintf(buffer, sizeof(buffer), "image-%d-layer.txt", index);
        }
        return String(buffer);
    }
}  // namespace

int main()
{
    // 1) SplitView：8 个字段
    const String line("alpha,beta,gamma,delta,epsilon,zeta,eta,theta");
    {
        const auto slow = SplitSlow(StringView(line), ',');
        const auto fast = StringView(line).Split(',');
        const auto bulk = StringView(line).SplitBulk(',');
        if (slow.Count() != fast.Count() || slow.Count() != bulk.Count())
        {
            std::printf("[infrabench] SplitView 段数不一致\n");
            return 1;
        }
        for (SizeType i = 0; i < slow.Count(); ++i)
        {
            if (!(slow[i] == fast[i]) || !(slow[i] == bulk[i]))
            {
                std::printf("[infrabench] SplitView 第 %zu 段不一致\n",
                            static_cast<size_t>(i));
                return 1;
            }
        }
        constexpr int Iterations = 500000;
        const double slowNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                g_sink += SplitSlow(StringView(line), ',').Count();
            }
        }, 3) * 1.0e6 / Iterations;
        const double fastNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                g_sink += StringView(line).Split(',').Count();
            }
        }, 3) * 1.0e6 / Iterations;
        const double bulkNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                g_sink += StringView(line).SplitBulk(',').Count();
            }
        }, 3) * 1.0e6 / Iterations;
        std::printf("Split 8 短字段        : 逐字节 %6.1f ns | Split %6.1f ns | Bulk %6.1f ns\n",
                    slowNs, fastNs, bulkNs);
    }

    // 1b) SplitView：8 个长字段（每个 128 字节），验证长段收益
    {
        StringBuilder builder;
        for (int field = 0; field < 8; ++field)
        {
            if (field != 0) { builder.Append(','); }
            for (int i = 0; i < 128; ++i)
            {
                builder.Append(static_cast<char>('a' + (field + i) % 26));
            }
        }
        const String longLine = builder.ToString();
        const auto slow = SplitSlow(StringView(longLine), ',');
        const auto fast = StringView(longLine).Split(',');
        const auto bulk = StringView(longLine).SplitBulk(',');
        if (slow.Count() != fast.Count() || slow.Count() != bulk.Count())
        {
            std::printf("[infrabench] 长字段 SplitView 段数不一致\n");
            return 1;
        }
        for (SizeType i = 0; i < slow.Count(); ++i)
        {
            if (!(slow[i] == fast[i]) || !(slow[i] == bulk[i]))
            {
                std::printf("[infrabench] 长字段 SplitView 第 %zu 段不一致\n",
                            static_cast<size_t>(i));
                return 1;
            }
        }
        constexpr int Iterations = 200000;
        const double slowNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                g_sink += SplitSlow(StringView(longLine), ',').Count();
            }
        }, 3) * 1.0e6 / Iterations;
        const double fastNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                g_sink += StringView(longLine).Split(',').Count();
            }
        }, 3) * 1.0e6 / Iterations;
        const double bulkNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                g_sink += StringView(longLine).SplitBulk(',').Count();
            }
        }, 3) * 1.0e6 / Iterations;
        std::printf("Split 8 长字段(128)   : 逐字节 %6.1f ns | Split %6.1f ns | Bulk %6.1f ns  %5.2fx\n",
                    slowNs, fastNs, bulkNs, bulkNs > 0.0 ? fastNs / bulkNs : 0.0);
    }

    // 1c) SplitAny：单分隔符 / 多分隔符
    {
        StringBuilder builder;
        for (int field = 0; field < 16; ++field)
        {
            if (field != 0) { builder.Append(field % 2 == 0 ? ',' : ';'); }
            for (int i = 0; i < 64; ++i)
            {
                builder.Append(static_cast<char>('a' + (field * 7 + i) % 26));
            }
        }
        const String anyLine = builder.ToString();
        const StringView single(",");
        const StringView multi(",;");
        const auto singleSlow = SplitAnySlow(StringView(anyLine), single);
        const auto singleFast = StringView(anyLine).SplitAny(single);
        const auto multiSlow = SplitAnySlow(StringView(anyLine), multi);
        const auto multiFast = StringView(anyLine).SplitAny(multi);
        if (singleSlow.Count() != singleFast.Count()
            || multiSlow.Count() != multiFast.Count())
        {
            std::printf("[infrabench] SplitAny 段数不一致\n");
            return 1;
        }
        for (SizeType i = 0; i < singleSlow.Count(); ++i)
        {
            if (!(singleSlow[i] == singleFast[i]))
            {
                std::printf("[infrabench] SplitAny 单分隔符第 %zu 段不一致\n",
                            static_cast<size_t>(i));
                return 1;
            }
        }
        for (SizeType i = 0; i < multiSlow.Count(); ++i)
        {
            if (!(multiSlow[i] == multiFast[i]))
            {
                std::printf("[infrabench] SplitAny 多分隔符第 %zu 段不一致\n",
                            static_cast<size_t>(i));
                return 1;
            }
        }
        constexpr int Iterations = 100000;
        const double singleSlowNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                g_sink += SplitAnySlow(StringView(anyLine), single).Count();
            }
        }, 3) * 1.0e6 / Iterations;
        const double singleFastNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                g_sink += StringView(anyLine).SplitAny(single).Count();
            }
        }, 3) * 1.0e6 / Iterations;
        const double multiSlowNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                g_sink += SplitAnySlow(StringView(anyLine), multi).Count();
            }
        }, 3) * 1.0e6 / Iterations;
        const double multiFastNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                g_sink += StringView(anyLine).SplitAny(multi).Count();
            }
        }, 3) * 1.0e6 / Iterations;
        std::printf("SplitAny 16x64 单分隔 : 逐字节 %6.1f ns -> 新 %6.1f ns  %5.2fx\n",
                    singleSlowNs, singleFastNs,
                    singleFastNs > 0.0 ? singleSlowNs / singleFastNs : 0.0);
        std::printf("SplitAny 16x64 双分隔 : 逐字节 %6.1f ns -> 新 %6.1f ns  %5.2fx\n",
                    multiSlowNs, multiFastNs,
                    multiFastNs > 0.0 ? multiSlowNs / multiFastNs : 0.0);
    }

    // 2) 自然序：比较器 vs 预生成键
    {
        const auto runSort = [](Collections::List<String>& values, bool byKey)
        {
            if (byKey) { Text::NaturalSort::SortByKey(values); }
            else { Text::NaturalSort::Sort(values); }
        };
        for (int size : {200, 20000})
        {
            Collections::List<String> originals;
            originals.Reserve(static_cast<SizeType>(size));
            for (int i = 0; i < size; ++i)
            {
                originals.PushBack(MakeName((i * 7919) % 100000, (i % 3) == 0));
            }
            Collections::List<String> comparator = originals;
            Collections::List<String> keyed = originals;
            runSort(comparator, false);
            runSort(keyed, true);
            if (comparator.Count() != keyed.Count())
            {
                std::printf("[infrabench] 排序长度不一致\n");
                return 1;
            }
            for (SizeType i = 0; i < comparator.Count(); ++i)
            {
                if (!(comparator[i] == keyed[i]))
                {
                    std::printf("[infrabench] 两种排序顺序不一致（%d，下标 %zu）\n",
                                size, static_cast<size_t>(i));
                    return 1;
                }
            }
            const double comparatorMs = BestMilliseconds([&]()
            {
                Collections::List<String> copy = originals;
                runSort(copy, false);
                g_sink += copy.Count();
            }, 3);
            const double keyedMs = BestMilliseconds([&]()
            {
                Collections::List<String> copy = originals;
                runSort(copy, true);
                g_sink += copy.Count();
            }, 3);
            std::printf("NaturalSort %6d 项      : 比较器 %8.3f ms -> 键 %8.3f ms  %5.2fx\n",
                        size, comparatorMs, keyedMs,
                        keyedMs > 0.0 ? comparatorMs / keyedMs : 0.0);
        }
    }

    // 3) 整数转文本：snprintf vs to_chars
    {
        constexpr int Iterations = 400000;
        const double snprintfNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                char buffer[32];
                const long long value = static_cast<long long>(i) * 2654435761LL;
                const int written = std::snprintf(buffer, sizeof(buffer), "%lld", value);
                g_sink += static_cast<std::uint64_t>(written);
            }
        }, 3) * 1.0e6 / Iterations;
        const double toCharsNs = BestMilliseconds([&]()
        {
            for (int i = 0; i < Iterations; ++i)
            {
                const long long value = static_cast<long long>(i) * 2654435761LL;
                g_sink += Text::LexicalCastDetail::ToText(value).Length();
            }
        }, 3) * 1.0e6 / Iterations;
        // 断言若干样本文本一致。
        for (int i = 0; i < 1000; ++i)
        {
            const long long value = static_cast<long long>(i) * 2654435761LL - 123456789;
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer), "%lld", value);
            if (!(Text::LexicalCastDetail::ToText(value) == StringView(buffer)))
            {
                std::printf("[infrabench] 整数文本不一致\n");
                return 1;
            }
        }
        std::printf("ToText(int64)          : snprintf %6.1f ns -> to_chars %6.1f ns  %5.2fx\n",
                    snprintfNs, toCharsNs, toCharsNs > 0.0 ? snprintfNs / toCharsNs : 0.0);

        constexpr unsigned IterationsU = 400000;
        const double snprintfUNs = BestMilliseconds([&]()
        {
            for (unsigned i = 0; i < IterationsU; ++i)
            {
                char buffer[32];
                const int written = std::snprintf(buffer, sizeof(buffer), "%u", i * 2654435761u);
                g_sink += static_cast<std::uint64_t>(written);
            }
        }, 3) * 1.0e6 / IterationsU;
        const double toCharsUNs = BestMilliseconds([&]()
        {
            for (unsigned i = 0; i < IterationsU; ++i)
            {
                g_sink += Text::LexicalCastDetail::ToText(i * 2654435761u).Length();
            }
        }, 3) * 1.0e6 / IterationsU;
        std::printf("ToText(uint32)         : snprintf %6.1f ns -> to_chars %6.1f ns  %5.2fx\n",
                    snprintfUNs, toCharsUNs,
                    toCharsUNs > 0.0 ? snprintfUNs / toCharsUNs : 0.0);
    }

    std::printf("sink=%llu\n", static_cast<unsigned long long>(g_sink));
    return 0;
}
