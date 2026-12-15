// String 存储模型基准：新模型（自持可变缓冲 + SSO + 值语义）与 std::string 对照。
//
// 关注点：
//   * 短串构造是否免分配（SSO）
//   * 追加是否摊销 O(1)（旧模型每次改动都要重建整串）
//   * 拷贝/切片变成 O(n)（值语义的代价），与 std::string 同量级即为合格
#include "../ASL/ASL.h"
#include <chrono>
#include <cstdio>
#include <string>

using namespace ASL;
using ClockType = std::chrono::steady_clock;

static volatile unsigned long long g_sink = 0;

template <class F>
static double Measure(F&& body, int iterations)
{
    body();
    double best = 1e300;
    for (int round = 0; round < 5; ++round)
    {
        const ClockType::time_point start = ClockType::now();
        for (int i = 0; i < iterations; ++i) { body(); }
        const ClockType::time_point stop = ClockType::now();
        const double perCall = std::chrono::duration<double, std::nano>(stop - start).count()
                               / static_cast<double>(iterations);
        best = (std::min)(best, perCall);
    }
    return best;
}

static void Row(const char* label, double stringNs, double stdNs)
{
    std::printf("  %-42s %8.1f ns %9.1f ns   %5.2fx\n", label, stringNs, stdNs,
                stringNs / stdNs);
}

int main()
{
    std::printf("%-44s %8s %10s   %6s\n", "scenario", "ASL", "std::string", "ratio");

    const int kSmall = 1000000;
    const int kLarge = 200000;

    // 1) 短串构造（SSO 生效则不该有分配）
    {
        const double xcl = Measure([&]() { g_sink += String("id-4711").Length(); }, kSmall);
        const double stdStr = Measure([&]() { g_sink += std::string("id-4711").size(); }, kSmall);
        Row("construct short (7 chars)", xcl, stdStr);
    }

    // 2) 长串构造
    {
        const char* text = "0123456789abcdefghijklmnopqrstuvwxyz-ABCDEFGHIJKLMNOPQRSTUVWXYZ-0123";
        const double xcl = Measure([&]() { g_sink += String(text).Length(); }, kLarge);
        const double stdStr = Measure([&]() { g_sink += std::string(text).size(); }, kLarge);
        Row("construct long (68 chars)", xcl, stdStr);
    }

    // 3) 拷贝（值语义，必须是 O(n)）
    {
        const String owned("0123456789abcdefghijklmnopqrstuvwxyz-ABCDEFGHIJKLMNOPQRST");
        const std::string stdOwned(owned.CStr());
        const double xcl = Measure([&]() { String copy = owned; g_sink += copy.Length(); }, kLarge);
        const double stdStr = Measure([&]()
        {
            std::string copy = stdOwned;
            g_sink += copy.size();
        }, kLarge);
        Row("copy (58 chars)", xcl, stdStr);
    }

    // 4) 追加循环：摊销 O(1) vs 旧模型的重建
    {
        const double xcl = Measure([&]()
        {
            String built;
            for (int i = 0; i < 16; ++i) { built.Append("ab"); }
            g_sink += built.Length();
        }, kLarge);
        const double stdStr = Measure([&]()
        {
            std::string built;
            for (int i = 0; i < 16; ++i) { built += "ab"; }
            g_sink += built.size();
        }, kLarge);
        Row("append 16 times", xcl, stdStr);
    }

    // 5) 切片（新模型复制，std::string 也复制）
    {
        const String owned("0123456789abcdefghijklmnopqrstuvwxyz");
        const std::string stdOwned(owned.CStr());
        const double xcl = Measure([&]() { g_sink += owned.SubString(5, 10).Length(); }, kLarge);
        const double stdStr = Measure([&]() { g_sink += stdOwned.substr(5, 10).size(); }, kLarge);
        Row("substring (10 of 36)", xcl, stdStr);
    }

    // 6) 零拷贝子视图（新模型独有）
    {
        const String owned("0123456789abcdefghijklmnopqrstuvwxyz");
        const double view = Measure([&]() { g_sink += owned.SubView(5, 10).Length(); }, kSmall);
        std::printf("  %-42s %8.1f ns\n", "SubView (zero copy)", view);
    }

    // 7) 大小写转换（1 KB）
    {
        String owner;
        for (int i = 0; i < 40; ++i) { owner.Append("The quick brown fox jumps over the lazy dog! "); }
        std::string stdOwned(owner.CStr());
        const double xcl = Measure([&]() { g_sink += owner.ToUpper().Length(); }, 2000);
        const double stdStr = Measure([&]()
        {
            std::string copy = stdOwned;
            for (char& c : copy)
            {
                if (c >= 'a' && c <= 'z') { c = static_cast<char>(c - 'a' + 'A'); }
            }
            g_sink += copy.size();
        }, 2000);
        Row("ToUpper (1760 chars)", xcl, stdStr);

        const double inPlace = Measure([&]()
        {
            String copy = owner;
            copy.ToUpperInPlace();
            g_sink += copy.Length();
        }, 2000);
        std::printf("  %-42s %8.1f ns\n", "copy + ToUpperInPlace (1760 chars)", inPlace);
    }

    // 8) Split（返回 List<String>）
    {
        const String line("alpha,beta,gamma,delta,epsilon,zeta,eta,theta");
        const double xcl = Measure([&]() { g_sink += line.Split(',').Count(); }, 50000);
        std::printf("  %-42s %8.1f ns\n", "Split 8 fields (owned strings)", xcl);
        const double view = Measure([&]() { g_sink += line.SplitView(',').Count(); }, 50000);
        std::printf("  %-42s %8.1f ns\n", "SplitView 8 fields (zero copy)", view);
    }

    // 9) Join：O(n^2) 累加 vs 单次分配
    {
        Collections::List<String> parts;
        for (int i = 0; i < 64; ++i) { parts.PushBack(String("part")); }

        // 旧写法：result = result + part，每轮重新分配并整段拷贝
        const double legacy = Measure([&]()
        {
            String result;
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                if (i > 0) { result = result + String(","); }
                result = result + parts[i];
            }
            g_sink += result.Length();
        }, 2000);

        const double current = Measure([&]()
        {
            g_sink += String::Join(StringView(","), parts).Length();
        }, 2000);
        Row("Join 64 parts (O(n^2) -> O(n))", legacy, current);
    }

    // 10) StringBuilder：直接写可变缓冲 vs List 中转
    {
        const int kBuilds = 100000;
        const double builder = Measure([&]()
        {
            StringBuilder text;
            for (int i = 0; i < 12; ++i) { text.Append("item").Append(i).Append(','); }
            g_sink += text.Length();
        }, kBuilds);
        std::printf("  %-42s %8.1f ns\n", "StringBuilder 12 fields", builder);

        const double retained = Measure([&]()
        {
            StringBuilder text;
            text.Append("payload-payload-payload");
            g_sink += text.ToString().Length();
        }, kBuilds);
        const double moved = Measure([&]()
        {
            StringBuilder text;
            text.Append("payload-payload-payload");
            g_sink += text.ToStringMove().Length();
        }, kBuilds);
        std::printf("  %-42s %8.1f ns   move: %6.1f ns\n",
                    "StringBuilder ToString vs ToStringMove", retained, moved);
    }

    std::printf("\n  (sink=%llu)\n", g_sink);
    return 0;
}
