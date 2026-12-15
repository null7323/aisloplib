// 微基准：本轮"消除隐式拷贝"改动的真实前后对比
#include "../ASL/ASL.h"
#include <chrono>
#include <cstdio>

using namespace ASL;
using ASL::Cryptography::Base64;
using ASL::IO::Path;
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

static void Row(const char* label, double before, double after)
{
    std::printf("  %-46s %9.1f ns  %9.1f ns  %6.2fx\n", label, before, after, before / after);
}

/// 旧式 Base64：先攒进 List<char>，再复制成 String（两次分配）
static String LegacyBase64(const Byte* bytes, SizeType length)
{
    static const char* table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    Collections::List<char> output;
    output.Reserve(((length + 2) / 3) * 4);
    SizeType i = 0;
    for (; i + 3 <= length; i += 3)
    {
        const UInt32 triple = (static_cast<UInt32>(bytes[i]) << 16)
                            | (static_cast<UInt32>(bytes[i + 1]) << 8)
                            | static_cast<UInt32>(bytes[i + 2]);
        output.PushBack(table[(triple >> 18) & 0x3F]);
        output.PushBack(table[(triple >> 12) & 0x3F]);
        output.PushBack(table[(triple >> 6) & 0x3F]);
        output.PushBack(table[triple & 0x3F]);
    }
    const SizeType remaining = length - i;
    if (remaining == 1)
    {
        const UInt32 triple = static_cast<UInt32>(bytes[i]) << 16;
        output.PushBack(table[(triple >> 18) & 0x3F]);
        output.PushBack(table[(triple >> 12) & 0x3F]);
        output.PushBack('=');
        output.PushBack('=');
    }
    else if (remaining == 2)
    {
        const UInt32 triple = (static_cast<UInt32>(bytes[i]) << 16)
                            | (static_cast<UInt32>(bytes[i + 1]) << 8);
        output.PushBack(table[(triple >> 18) & 0x3F]);
        output.PushBack(table[(triple >> 12) & 0x3F]);
        output.PushBack(table[(triple >> 6) & 0x3F]);
        output.PushBack('=');
    }
    return String(output.Data(), output.Count());
}

/// 旧式字符替换：List<CharT> 中转 + 复制成 String
static String LegacyReplace(const String& text, char oldValue, char newValue)
{
    Collections::List<char> result;
    result.Resize(text.Length());
    for (SizeType i = 0; i < text.Length(); ++i)
    {
        result[i] = (text[i] == oldValue) ? newValue : text[i];
    }
    return String(result.Data(), text.Length());
}

int main()
{
    std::printf("%-48s %12s  %12s  %6s\n", "scenario", "before", "after", "gain");

    const int kSmall = 200000;
    const int kMedium = 50000;
    const char* kPath = "D:/projects/build/output/release.tar.gz";
    const char* kVersion = "1.23.456.7890";
    const char* kHalf = "  1.2345678  ";

    // 1) Path：调用点直接写字面量
    {
        const double before =
            Measure([&]() { g_sink += Path::GetExtension(String(kPath)).Length(); }, kSmall);
        const double after =
            Measure([&]() { g_sink += Path::GetExtension(kPath).Length(); }, kSmall);
        Row("Path::GetExtension(literal)", before, after);
    }

    // 2) Version::TryParse：字面量
    {
        const double before = Measure([&]()
        {
            Version parsed;
            if (Version::TryParse(String(kVersion), parsed)) { g_sink += parsed.Major(); }
        }, kSmall);
        const double after = Measure([&]()
        {
            Version parsed;
            if (Version::TryParse(kVersion, parsed)) { g_sink += parsed.Major(); }
        }, kSmall);
        Row("Version::TryParse(literal)", before, after);
    }

    // 3) Half::Parse：字面量（旧实现还有 Trim + 三个临时串比较）
    {
        const double before =
            Measure([&]() { g_sink += Half::Parse(String(kHalf)).GetBits(); }, kSmall);
        const double after = Measure([&]() { g_sink += Half::Parse(kHalf).GetBits(); }, kSmall);
        Row("Half::Parse(literal with padding)", before, after);
    }

    // 4) ToLower：输入已全小写（新实现直接共享缓冲）
    {
        const String lower("content-type: application/json; charset=utf-8");
        const double before = Measure([&]() { g_sink += lower.ToUpper().Length(); }, kMedium);
        const double after = Measure([&]() { g_sink += lower.ToLower().Length(); }, kMedium);
        Row("ToLower on already-lowercase (vs ToUpper)", before, after);
    }

    // 5) Split vs SplitView：8 字段 CSV
    {
        const String line("alpha,beta,gamma,delta,epsilon,zeta,eta,theta");
        const double before = Measure([&]() { g_sink += line.Split(',').Count(); }, kMedium);
        const double after = Measure([&]() { g_sink += line.SplitView(',').Count(); }, kMedium);
        Row("Split -> SplitView (8 fields)", before, after);
    }

    // 6) Base64：单次分配 vs List 中转
    {
        Byte payload[96];
        for (SizeType i = 0; i < sizeof(payload); ++i)
        {
            payload[i] = static_cast<Byte>((i * 37) & 0xFF);
        }
        const double before =
            Measure([&]() { g_sink += LegacyBase64(payload, sizeof(payload)).Length(); }, kSmall);
        const double after =
            Measure([&]() { g_sink += Base64::Encode(payload, sizeof(payload)).Length(); }, kSmall);
        Row("Base64::Encode (96 bytes)", before, after);
    }

    // 7) Replace(char,char)：单次分配 vs List 中转
    {
        String text;
        for (int i = 0; i < 24; ++i) { text = text + String("field-value;"); }
        const double before =
            Measure([&]() { g_sink += LegacyReplace(text, ';', '|').Length(); }, kMedium);
        const double after = Measure([&]() { g_sink += text.Replace(';', '|').Length(); }, kMedium);
        Row("Replace(char,char) on 288-char text", before, after);
    }

    std::printf("\n  (sink=%llu, suppress optimizer)\n", g_sink);
    return 0;
}
