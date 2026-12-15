// ============================================================================
//  bench/ASL_HotSweepBenchmark.cpp
//  「高频路径扫描」基准：一次量出哪些常用设施真的慢，再决定改哪里
//
//  为什么要先扫一遍
//  --------------------------------------------------------------------------
//  库已经过 370 余轮打磨，很多头文件里直接写着「试过 X，实测更慢，已回退」。
//  在这种状态下凭直觉挑优化点，很可能重复踩别人已经排除的方案。所以这里
//  先做一次**带 std 基线**的横向扫描：凡能与标准库对照的，都同时跑一份
//  std 实现，直接给出比值；标准库没有对应物的（自有容器、编码转换），
//  报绝对吞吐，用来判断是否已到「memcpy 级别」的上限。
//
//  一个必须踩过的坑：临时对象会被整段消掉
//  --------------------------------------------------------------------------
//  最初写成 `total += Convert::ToString(v).Length()`，clang 会把 String 的堆
//  分配连内容一起消除（malloc/free 对被证明不逃逸时可以直接删掉），于是量到
//  「3.9 ns 完成一次 16 位整数格式化 + 一次分配」这种不可能的数，还把不同
//  重载之间的相对关系完全弄反。现在统一用 ConsumeText / ConsumeBytes 把每个
//  字节真读一遍并累加，强制保留全部工作。
//
//  口径
//  --------------------------------------------------------------------------
//  * 每项重复多轮取**最小值**：最小值对调度噪声最不敏感，反映可达下界；
//  * 所有键/数据在测量前生成好，生成开销不计入计时；
//  * 比值列 = ASL 耗时 / std 耗时，> 1.20 表示 ASL 更慢（需要看的行）。
// ============================================================================

#include "../ASL/Core/Core.h"
#include "../ASL/String.h"
#include "../ASL/Collections/Dictionary.h"
#include "../ASL/Collections/List.h"
#include "../ASL/Runtime/Convert.h"
#include "../ASL/Text/Encoding.h"
#include "../ASL/Text/StringFormat.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace
{
    using Clock = std::chrono::steady_clock;
    using namespace ASL;

    double g_sink = 0.0;

    /// <summary>真读一遍文本内容，阻止编译器把临时字符串整段消除。</summary>
    void ConsumeText(const String& text)
    {
        // 累加而非 sum*31+byte：后者是串行依赖链（约 3 cycle/字节），
        // 输出上 MB 时消费本身就成了被测对象（2.7MB 要 2.7ms）。累加版可向量化，
        // 既能阻止临时对象被消除，又不遮蔽真实耗时。
        UInt64 sum = 0;
        const char* data = text.Data();
        const SizeType length = text.Length();
        for (SizeType i = 0; i < length; ++i)
        {
            sum += static_cast<unsigned char>(data[i]);
        }
        g_sink += static_cast<double>(sum) + static_cast<double>(length);
    }

    /// <summary>真读一遍字节区间。</summary>
    void ConsumeBytes(const void* data, SizeType length)
    {
        const unsigned char* bytes = static_cast<const unsigned char*>(data);
        UInt64 sum = 0;
        for (SizeType i = 0; i < length; ++i)
        {
            sum += bytes[i];
        }
        g_sink += static_cast<double>(sum) + static_cast<double>(length);
    }

    /// <summary>重复执行动作，返回最小耗时（毫秒）。</summary>
    template <typename Action>
    double MeasureMilliseconds(int rounds, Action action)
    {
        double best = 1e30;
        for (int round = 0; round < rounds; ++round)
        {
            const auto started = Clock::now();
            action();
            const auto finished = Clock::now();
            const double elapsed =
                std::chrono::duration<double, std::milli>(finished - started).count();
            if (elapsed < best)
            {
                best = elapsed;
            }
        }
        return best;
    }

    /// <summary>打印一行结果；baselineMilliseconds 为 0 时比值列显示 n/a。</summary>
    void Report(const char* name, double xclMilliseconds, double baselineMilliseconds,
                long long operations, const char* note = "")
    {
        const double perOperation =
            operations > 0 ? xclMilliseconds * 1e6 / static_cast<double>(operations) : 0.0;
        if (baselineMilliseconds > 0.0)
        {
            std::printf("%-40s %9.2f ms  %8.1f ns/op  vs std %5.2fx  %s\n", name, xclMilliseconds,
                        perOperation, xclMilliseconds / baselineMilliseconds, note);
        }
        else
        {
            std::printf("%-40s %9.2f ms  %8.2f ns/op  vs std   n/a   %s\n", name, xclMilliseconds,
                        perOperation, note);
        }
    }

    /// <summary>生成 keys 个互不相同的 17 字节十六进制键。</summary>
    std::vector<std::string> MakeKeys(int count)
    {
        std::mt19937_64 generator(20261207);
        std::vector<std::string> keys;
        keys.reserve(static_cast<std::size_t>(count));
        char buffer[24];
        for (int i = 0; i < count; ++i)
        {
            const unsigned long long value = generator();
            std::snprintf(buffer, sizeof(buffer), "k%016llx", value);
            keys.emplace_back(buffer);
        }
        return keys;
    }

    // ========================================================================
    //  1. 哈希容器：Dictionary 对照 unordered_map
    // ========================================================================

    void SweepHashContainers()
    {
        std::printf("\n== 哈希容器 ==\n");
        constexpr int KeyCount = 200000;
        const std::vector<std::string> keys = MakeKeys(KeyCount);

        {
            const double xcl = MeasureMilliseconds(3, [&] {
                Collections::Dictionary<String, int> dictionary;
                for (int i = 0; i < KeyCount; ++i)
                {
                    dictionary.Insert(String(keys[static_cast<std::size_t>(i)].c_str()), i);
                }
                g_sink += static_cast<double>(dictionary.Count());
            });
            const double baseline = MeasureMilliseconds(3, [&] {
                std::unordered_map<std::string, int> dictionary;
                dictionary.reserve(KeyCount);
                for (int i = 0; i < KeyCount; ++i)
                {
                    dictionary.emplace(keys[static_cast<std::size_t>(i)], i);
                }
                g_sink += static_cast<double>(dictionary.size());
            });
            Report("Dictionary<String,int> insert 200k", xcl, baseline, KeyCount);
        }

        {
            Collections::Dictionary<String, int> dictionary;
            dictionary.Reserve(KeyCount);
            for (int i = 0; i < KeyCount; ++i)
            {
                dictionary.Insert(String(keys[static_cast<std::size_t>(i)].c_str()), i);
            }
            std::unordered_map<std::string, int> baselineMap;
            baselineMap.reserve(KeyCount);
            for (int i = 0; i < KeyCount; ++i)
            {
                baselineMap.emplace(keys[static_cast<std::size_t>(i)], i);
            }

            const double xcl = MeasureMilliseconds(5, [&] {
                long long total = 0;
                for (int i = 0; i < KeyCount; ++i)
                {
                    const int* found =
                        dictionary.TryGetValue(StringView(keys[static_cast<std::size_t>(i)]));
                    total += found != nullptr ? *found : -1;
                }
                g_sink += static_cast<double>(total);
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                long long total = 0;
                for (int i = 0; i < KeyCount; ++i)
                {
                    const auto iterator = baselineMap.find(keys[static_cast<std::size_t>(i)]);
                    total += iterator != baselineMap.end() ? iterator->second : -1;
                }
                g_sink += static_cast<double>(total);
            });
            Report("Dictionary<String,int> lookup 200k", xcl, baseline, KeyCount,
                   "视图键，零分配");
        }

        {
            std::vector<int> intKeys(static_cast<std::size_t>(KeyCount));
            std::mt19937 generator(4242);
            for (int i = 0; i < KeyCount; ++i)
            {
                intKeys[static_cast<std::size_t>(i)] = static_cast<int>(generator());
            }

            const double xclInsert = MeasureMilliseconds(3, [&] {
                Collections::Dictionary<int, int> dictionary;
                for (int i = 0; i < KeyCount; ++i)
                {
                    dictionary.Insert(intKeys[static_cast<std::size_t>(i)], i);
                }
                g_sink += static_cast<double>(dictionary.Count());
            });
            const double baselineInsert = MeasureMilliseconds(3, [&] {
                std::unordered_map<int, int> dictionary;
                dictionary.reserve(KeyCount);
                for (int i = 0; i < KeyCount; ++i)
                {
                    dictionary.emplace(intKeys[static_cast<std::size_t>(i)], i);
                }
                g_sink += static_cast<double>(dictionary.size());
            });
            Report("Dictionary<int,int> insert 200k", xclInsert, baselineInsert, KeyCount);

            Collections::Dictionary<int, int> dictionary;
            for (int i = 0; i < KeyCount; ++i)
            {
                dictionary.Insert(intKeys[static_cast<std::size_t>(i)], i);
            }
            std::unordered_map<int, int> baselineMap;
            baselineMap.reserve(KeyCount);
            for (int i = 0; i < KeyCount; ++i)
            {
                baselineMap.emplace(intKeys[static_cast<std::size_t>(i)], i);
            }

            const double xclLookup = MeasureMilliseconds(5, [&] {
                long long total = 0;
                for (int i = 0; i < KeyCount; ++i)
                {
                    const int* found =
                        dictionary.TryGetValue(intKeys[static_cast<std::size_t>(i)]);
                    total += found != nullptr ? *found : -1;
                }
                g_sink += static_cast<double>(total);
            });
            const double baselineLookup = MeasureMilliseconds(5, [&] {
                long long total = 0;
                for (int i = 0; i < KeyCount; ++i)
                {
                    const auto iterator =
                        baselineMap.find(intKeys[static_cast<std::size_t>(i)]);
                    total += iterator != baselineMap.end() ? iterator->second : -1;
                }
                g_sink += static_cast<double>(total);
            });
            Report("Dictionary<int,int> lookup 200k", xclLookup, baselineLookup, KeyCount);
        }
    }

    // ========================================================================
    //  2. 字符串：构造 / 拼接 / 子串 / 比较 / 哈希 / 查找 / 大小写 / 切分
    // ========================================================================

    void SweepStrings()
    {
        std::printf("\n== 字符串 ==\n");
        constexpr int Count = 200000;
        const std::vector<std::string> keys = MakeKeys(Count);
        Collections::List<String> xclKeys;
        xclKeys.Reserve(Count);
        for (const std::string& key : keys)
        {
            xclKeys.PushBack(String(key.c_str()));
        }

        // ---- 构造：17 字节 char* -> String ----
        {
            const double xcl = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    ConsumeText(String(keys[static_cast<std::size_t>(i)].c_str()));
                }
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    const std::string text(keys[static_cast<std::size_t>(i)].c_str());
                    ConsumeBytes(text.data(), static_cast<SizeType>(text.size()));
                }
            });
            Report("String(const char*) 200k", xcl, baseline, Count);
        }

        // ---- 拼接：String + 字面量 ----
        {
            const String prefix(keys[0].c_str());
            const double xcl = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    ConsumeText(prefix + "_suffix_value");
                }
            });
            std::string stdPrefix(keys[0]);
            const double baseline = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    const std::string text = stdPrefix + "_suffix_value";
                    ConsumeBytes(text.data(), static_cast<SizeType>(text.size()));
                }
            });
            Report("String concat 200k", xcl, baseline, Count);
        }

        // ---- 子串：中段 8 字节 ----
        {
            const double xcl = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    const String& source = xclKeys[static_cast<std::size_t>(i)];
                    ConsumeText(String(StringView(source.Data(), source.Length()).substr(4, 8)));
                }
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    const std::string text = keys[static_cast<std::size_t>(i)].substr(4, 8);
                    ConsumeBytes(text.data(), static_cast<SizeType>(text.size()));
                }
            });
            Report("Substring(4,8) 200k", xcl, baseline, Count);
        }

        // ---- 相等比较（同长键，最坏情况要读最后一个字节）----
        {
            const double xcl = MeasureMilliseconds(5, [&] {
                long long hits = 0;
                for (int i = 0; i < Count; ++i)
                {
                    const std::size_t index = static_cast<std::size_t>(i);
                    hits += xclKeys[index] == xclKeys[(index + 1) % static_cast<std::size_t>(Count)]
                                ? 1
                                : 0;
                }
                g_sink += static_cast<double>(hits);
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                long long hits = 0;
                for (int i = 0; i < Count; ++i)
                {
                    const std::size_t index = static_cast<std::size_t>(i);
                    hits += keys[index] == keys[(index + 1) % static_cast<std::size_t>(Count)] ? 1 : 0;
                }
                g_sink += static_cast<double>(hits);
            });
            Report("String operator== 200k", xcl, baseline, Count);
        }

        // ---- 哈希 ----
        {
            const double xcl = MeasureMilliseconds(5, [&] {
                UInt64 total = 0;
                for (int i = 0; i < Count; ++i)
                {
                    total += ASL::Hash<String>{}(xclKeys[static_cast<std::size_t>(i)]);
                }
                g_sink += static_cast<double>(total & 0xFF);
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                UInt64 total = 0;
                for (int i = 0; i < Count; ++i)
                {
                    total += std::hash<std::string>{}(keys[static_cast<std::size_t>(i)]);
                }
                g_sink += static_cast<double>(total & 0xFF);
            });
            Report("String hash 200k", xcl, baseline, Count);
        }

        // ---- 查找单个字符（工作集压到几 KB，排除 cache miss 干扰）----
        {
            constexpr int SmallCount = 64;
            Collections::List<String> smallXcl;
            std::vector<std::string> smallStd;
            for (int i = 0; i < SmallCount; ++i)
            {
                smallXcl.PushBack(xclKeys[static_cast<std::size_t>(i)]);
                smallStd.push_back(keys[static_cast<std::size_t>(i)]);
            }
            const double xcl = MeasureMilliseconds(5, [&] {
                long long total = 0;
                for (int repeat = 0; repeat < 5000; ++repeat)
                {
                    for (int i = 0; i < SmallCount; ++i)
                    {
                        total += static_cast<long long>(smallXcl[i].IndexOf('7'));
                    }
                }
                g_sink += static_cast<double>(total);
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                long long total = 0;
                for (int repeat = 0; repeat < 5000; ++repeat)
                {
                    for (int i = 0; i < SmallCount; ++i)
                    {
                        total +=
                            static_cast<long long>(smallStd[static_cast<std::size_t>(i)].find('7'));
                    }
                }
                g_sink += static_cast<double>(total);
            });
            Report("IndexOf(char) 缓存内 320k", xcl, baseline, 5000LL * SmallCount);
        }

        // ---- 大小写转换：1MB ASCII ----
        {
            String text;
            for (int repeat = 0; repeat < 25000; ++repeat)
            {
                text.Append(StringView("The Quick Brown Fox Jumps Over 1234567890. "));
            }
            std::string baselineText(text.Data(), text.Length());

            const double xcl = MeasureMilliseconds(5, [&] {
                ConsumeText(text.ToUpper());
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                std::string upper = baselineText;
                std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char character) {
                    return static_cast<char>(std::toupper(character));
                });
                ConsumeBytes(upper.data(), static_cast<SizeType>(upper.size()));
            });
            Report("ToUpper 1MB", xcl, baseline, 0);
        }

        // ---- 切分：CSV 一行 64 字段 ----
        {
            String line;
            for (int field = 0; field < 64; ++field)
            {
                if (field != 0)
                {
                    line.PushBack(',');
                }
                line.Append(StringView("field_value_0123456789"));
            }
            const StringView lineView(line.Data(), line.Length());
            const double xcl = MeasureMilliseconds(5, [&] {
                long long total = 0;
                for (int repeat = 0; repeat < 50000; ++repeat)
                {
                    const Collections::List<StringView> parts = lineView.Split(',');
                    total += static_cast<long long>(parts.Count());
                }
                g_sink += static_cast<double>(total);
            });
            Report("Split(',') 64 fields x 50k", xcl, 0.0, 50000, "每次 64 个片段");
        }

        // ---- StringBuilder：追加 1000 次短串 ----
        {
            const double xcl = MeasureMilliseconds(5, [&] {
                for (int repeat = 0; repeat < 200; ++repeat)
                {
                    StringBuilder builder;
                    for (int i = 0; i < 1000; ++i)
                    {
                        builder.Append(StringView("chunk_of_text_"));
                    }
                    ConsumeText(builder.ToString());
                }
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                for (int repeat = 0; repeat < 200; ++repeat)
                {
                    std::string builder;
                    for (int i = 0; i < 1000; ++i)
                    {
                        builder.append("chunk_of_text_");
                    }
                    ConsumeBytes(builder.data(), static_cast<SizeType>(builder.size()));
                }
            });
            Report("StringBuilder 1000 appends x200", xcl, baseline, 200);
        }
    }

    // ========================================================================
    //  3. 数字 <-> 文本
    // ========================================================================

    void SweepNumbers()
    {
        std::printf("\n== 数字 <-> 文本 ==\n");
        constexpr int Count = 200000;

        std::vector<long long> integers(static_cast<std::size_t>(Count));
        std::vector<double> doubles(static_cast<std::size_t>(Count));
        std::mt19937_64 generator(777);
        for (int i = 0; i < Count; ++i)
        {
            integers[static_cast<std::size_t>(i)] = static_cast<long long>(generator() >> 12);
            doubles[static_cast<std::size_t>(i)] =
                static_cast<double>(generator() >> 11) * 1.0000001;
        }

        Collections::List<String> xclIntegerTexts;
        xclIntegerTexts.Reserve(Count);
        std::vector<std::string> integerTexts;
        integerTexts.reserve(static_cast<std::size_t>(Count));
        Collections::List<String> xclDoubleTexts;
        xclDoubleTexts.Reserve(Count);
        std::vector<std::string> doubleTexts;
        doubleTexts.reserve(static_cast<std::size_t>(Count));
        char buffer[64];
        for (int i = 0; i < Count; ++i)
        {
            const auto written = std::to_chars(buffer, buffer + sizeof(buffer),
                                               integers[static_cast<std::size_t>(i)]);
            integerTexts.emplace_back(buffer, written.ptr);
            xclIntegerTexts.PushBack(
                String(StringView(buffer, static_cast<SizeType>(written.ptr - buffer))));
            const auto writtenDouble = std::to_chars(buffer, buffer + sizeof(buffer),
                                                     doubles[static_cast<std::size_t>(i)]);
            doubleTexts.emplace_back(buffer, writtenDouble.ptr);
            xclDoubleTexts.PushBack(
                String(StringView(buffer, static_cast<SizeType>(writtenDouble.ptr - buffer))));
        }

        // ---- Int64 -> 文本 ----
        {
            const double xcl = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    ConsumeText(Runtime::Convert::ToString(integers[static_cast<std::size_t>(i)]));
                }
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    const std::string text = std::to_string(integers[static_cast<std::size_t>(i)]);
                    ConsumeBytes(text.data(), static_cast<SizeType>(text.size()));
                }
            });
            Report("Convert::ToString(Int64) 200k", xcl, baseline, Count, "基线 std::to_string");
        }

        // ---- double -> 文本（%.15g 口径）----
        {
            const double xcl = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    ConsumeText(Runtime::Convert::ToString(doubles[static_cast<std::size_t>(i)]));
                }
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    const auto written = std::to_chars(buffer, buffer + sizeof(buffer),
                                                       doubles[static_cast<std::size_t>(i)],
                                                       std::chars_format::general, 15);
                    ConsumeBytes(buffer, static_cast<SizeType>(written.ptr - buffer));
                }
            });
            Report("Convert::ToString(double) 200k", xcl, baseline, Count,
                   "%.15g 口径，含 String 分配");
        }

        // ---- double -> 文本（定点 3 位）----
        {
            const double xcl = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    ConsumeText(
                        Runtime::Convert::ToString(doubles[static_cast<std::size_t>(i)], 3));
                }
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    const auto written = std::to_chars(buffer, buffer + sizeof(buffer),
                                                       doubles[static_cast<std::size_t>(i)],
                                                       std::chars_format::fixed, 3);
                    ConsumeBytes(buffer, static_cast<SizeType>(written.ptr - buffer));
                }
            });
            Report("Convert::ToString(double,F3) 200k", xcl, baseline, Count);
        }

        // ---- UInt64 -> 文本 ----
        {
            const double xcl = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    ConsumeText(Runtime::Convert::ToString(
                        static_cast<UInt64>(integers[static_cast<std::size_t>(i)])));
                }
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                for (int i = 0; i < Count; ++i)
                {
                    const std::string text =
                        std::to_string(static_cast<UInt64>(integers[static_cast<std::size_t>(i)]));
                    ConsumeBytes(text.data(), static_cast<SizeType>(text.size()));
                }
            });
            Report("Convert::ToString(UInt64) 200k", xcl, baseline, Count, "基线 std::to_string");
        }

        // ---- 文本 -> Int64 ----
        {
            const double xcl = MeasureMilliseconds(5, [&] {
                long long total = 0;
                for (int i = 0; i < Count; ++i)
                {
                    total += Runtime::Convert::ToInt64(xclIntegerTexts[static_cast<std::size_t>(i)]);
                }
                g_sink += static_cast<double>(total & 0xFF);
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                long long total = 0;
                for (int i = 0; i < Count; ++i)
                {
                    const std::string& text = integerTexts[static_cast<std::size_t>(i)];
                    long long value = 0;
                    std::from_chars(text.data(), text.data() + text.size(), value);
                    total += value;
                }
                g_sink += static_cast<double>(total & 0xFF);
            });
            Report("Convert::ToInt64 200k", xcl, baseline, Count);
        }

        // ---- 文本 -> double ----
        {
            const double xcl = MeasureMilliseconds(5, [&] {
                double total = 0.0;
                for (int i = 0; i < Count; ++i)
                {
                    total += Runtime::Convert::ToDouble(xclDoubleTexts[static_cast<std::size_t>(i)]);
                }
                g_sink += total;
            });
            const double baseline = MeasureMilliseconds(5, [&] {
                double total = 0.0;
                for (int i = 0; i < Count; ++i)
                {
                    const std::string& text = doubleTexts[static_cast<std::size_t>(i)];
                    double value = 0.0;
                    std::from_chars(text.data(), text.data() + text.size(), value);
                    total += value;
                }
                g_sink += total;
            });
            Report("Convert::ToDouble 200k", xcl, baseline, Count);
        }
    }

    // ========================================================================
    //  4. UTF-8 <-> UTF-16 / UTF-32
    // ========================================================================

    void SweepEncoding()
    {
        std::printf("\n== 编码转换 ==\n");
        String ascii;
        String mixed;
        for (int repeat = 0; repeat < 30000; ++repeat)
        {
            ascii.Append(StringView("The Quick Brown Fox Jumps Over 1234567890. "));
            mixed.Append(StringView("Hello, world! 你好世界 こんにちは Peace. "));
        }
        const Text::Encoding utf8 = Text::Encoding::Utf8();

        {
            const Collections::List<Byte> bytes = utf8.GetBytes(ascii);
            const Collections::Span<const char> source(
                reinterpret_cast<const char*>(bytes.Data()), bytes.Count());
            const double megabytes = static_cast<double>(bytes.Count()) / (1024.0 * 1024.0);
            Collections::List<char16_t> wide;
            wide.Reserve(bytes.Count());
            const double elapsed = MeasureMilliseconds(5, [&] {
                wide.Clear();
                Text::Utf8Codec::ConvertUtf8ToUtf16(source, wide);
                ConsumeBytes(wide.Data(), wide.Count() * 2);
            });
            char note[64];
            std::snprintf(note, sizeof(note), "%.0f MB/s 不含分配", megabytes / (elapsed / 1000.0));
            Report("UTF8 -> UTF16 纯 ASCII", elapsed, 0.0, 0, note);
        }

        {
            const Collections::List<Byte> bytes = utf8.GetBytes(mixed);
            const Collections::Span<const char> source(
                reinterpret_cast<const char*>(bytes.Data()), bytes.Count());
            const double megabytes = static_cast<double>(bytes.Count()) / (1024.0 * 1024.0);
            Collections::List<char16_t> wide;
            wide.Reserve(bytes.Count());
            const double elapsed = MeasureMilliseconds(5, [&] {
                wide.Clear();
                Text::Utf8Codec::ConvertUtf8ToUtf16(source, wide);
                ConsumeBytes(wide.Data(), wide.Count() * 2);
            });
            char note[64];
            std::snprintf(note, sizeof(note), "%.0f MB/s 不含分配", megabytes / (elapsed / 1000.0));
            Report("UTF8 -> UTF16 中英混合", elapsed, 0.0, 0, note);
        }

        {
            const Collections::List<Byte> bytes = utf8.GetBytes(mixed);
            Collections::List<char16_t> wide;
            Text::Utf8Codec::ConvertUtf8ToUtf16(
                Collections::Span<const char>(reinterpret_cast<const char*>(bytes.Data()),
                                              bytes.Count()),
                wide);
            const Collections::Span<const char16_t> source(wide.Data(), wide.Count());
            const double megabytes = static_cast<double>(bytes.Count()) / (1024.0 * 1024.0);
            Collections::List<char32_t> codePoints;
            codePoints.Reserve(source.Count());
            const double elapsed = MeasureMilliseconds(5, [&] {
                codePoints.Clear();
                Text::Utf8Codec::ConvertUtf16ToUtf32(source, codePoints);
                ConsumeBytes(codePoints.Data(), codePoints.Count() * 4);
            });
            char note[64];
            std::snprintf(note, sizeof(note), "%.0f MB/s 不含分配", megabytes / (elapsed / 1000.0));
            Report("UTF16 -> UTF32 中英混合", elapsed, 0.0, 0, note);
        }

        {
            const Collections::List<Byte> bytes = utf8.GetBytes(mixed);
            Collections::List<char16_t> wide;
            Text::Utf8Codec::ConvertUtf8ToUtf16(
                Collections::Span<const char>(reinterpret_cast<const char*>(bytes.Data()),
                                              bytes.Count()),
                wide);
            const Collections::Span<const char16_t> source(wide.Data(), wide.Count());
            const double megabytes = static_cast<double>(bytes.Count()) / (1024.0 * 1024.0);
            Collections::List<char> narrow;
            narrow.Reserve(source.Count() * 3);
            const double elapsed = MeasureMilliseconds(5, [&] {
                narrow.Clear();
                Text::Utf8Codec::ConvertUtf16ToUtf8(source, narrow);
                ConsumeBytes(narrow.Data(), narrow.Count());
            });
            char note[64];
            std::snprintf(note, sizeof(note), "%.0f MB/s 不含分配", megabytes / (elapsed / 1000.0));
            Report("UTF16 -> UTF8 中英混合", elapsed, 0.0, 0, note);
        }
    }

    // ========================================================================
    //  5. 复合格式化
    // ========================================================================

    void SweepFormat()
    {
        std::printf("\n== 复合格式化 ==\n");
        constexpr int Count = 100000;
        const int identifier = 42;
        const double ratio = 3.14159265358979;

        const double xcl = MeasureMilliseconds(5, [&] {
            for (int i = 0; i < Count; ++i)
            {
                ConsumeText(String::Format(StringView("id={0} v={1:F3} tag={2}"), identifier,
                                           ratio, StringView("alpha")));
            }
        });
        const double baseline = MeasureMilliseconds(5, [&] {
            char buffer[128];
            for (int i = 0; i < Count; ++i)
            {
                const int written = std::snprintf(buffer, sizeof(buffer), "id=%d v=%.3f tag=%s",
                                                  identifier, ratio, "alpha");
                ConsumeBytes(buffer, static_cast<SizeType>(written));
            }
        });
        Report("String::Format 3 args 100k", xcl, baseline, Count);
    }
}  // namespace

int main()
{
    std::printf("ASL 高频路径扫描（越小越好；vs std > 1.20x 表示需要关注）\n");
    SweepHashContainers();
    SweepStrings();
    SweepNumbers();
    SweepEncoding();
    SweepFormat();
    std::printf("\n[sink] %.3f\n", g_sink);
    return 0;
}
