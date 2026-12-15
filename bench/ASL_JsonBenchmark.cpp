// ============================================================================
//  bench/ASL_JsonBenchmark.cpp
//  JSON 转义字符串解码吞吐（Utf8JsonReader::GetString）
//
//  用法：./build.sh jsonbench
//
//  说明
//  --------------------------------------------------------------------------
//  构造一个包含大量转义序列的字符串数组，逐 token 解析并取字符串；
//  计时只包含 Read + GetString，不包含 JSON 文本构造。
// ============================================================================

#include "../ASL/Serialization/Utf8JsonReader.h"

#include <chrono>
#include <cstdint>
#include <cstdio>

using namespace ASL;
using namespace ASL::Serialization;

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
        for (int i = 0; i < 3; ++i) { function(); }
        const std::uint64_t begin = NowNanoseconds();
        for (int i = 0; i < iterations; ++i) { function(); }
        const std::uint64_t end = NowNanoseconds();
        return static_cast<double>(end - begin) / 1.0e6 / static_cast<double>(iterations);
    }

    // 第315轮及以前的 GetString 实现（逐字节 List<Byte>）作为对照基线：
    // 用来量化「按转义密度分流 + 直接写入 String 缓冲」的收益。
    std::uint32_t LegacyHex4(const ASL::Byte* text)
    {
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i)
        {
            const ASL::Byte c = text[i];
            value <<= 4;
            if (c >= '0' && c <= '9') { value |= static_cast<std::uint32_t>(c - '0'); }
            else if (c >= 'a' && c <= 'f') { value |= static_cast<std::uint32_t>(c - 'a' + 10); }
            else { value |= static_cast<std::uint32_t>(c - 'A' + 10); }
        }
        return value;
    }

    String LegacyDecode(const ASL::Byte* span, ASL::SizeType length)
    {
        Collections::List<ASL::Byte> dense;
        dense.Reserve(length);
        ASL::SizeType index = 0;
        while (index < length)
        {
            const ASL::Byte current = span[index];
            if (current != '\\')
            {
                dense.PushBack(current);
                ++index;
                continue;
            }
            const ASL::Byte escape = span[index + 1];
            index += 2;
            switch (escape)
            {
            case '"': dense.PushBack(static_cast<ASL::Byte>('"')); break;
            case '\\': dense.PushBack(static_cast<ASL::Byte>('\\')); break;
            case '/': dense.PushBack(static_cast<ASL::Byte>('/')); break;
            case 'b': dense.PushBack(static_cast<ASL::Byte>('\b')); break;
            case 'f': dense.PushBack(static_cast<ASL::Byte>('\f')); break;
            case 'n': dense.PushBack(static_cast<ASL::Byte>('\n')); break;
            case 'r': dense.PushBack(static_cast<ASL::Byte>('\r')); break;
            case 't': dense.PushBack(static_cast<ASL::Byte>('\t')); break;
            case 'u':
            {
                std::uint32_t codePoint = LegacyHex4(span + index);
                index += 4;
                if (codePoint >= 0xD800 && codePoint <= 0xDBFF)
                {
                    const std::uint32_t low = LegacyHex4(span + index + 2);
                    index += 6;
                    codePoint = 0x10000u + ((codePoint - 0xD800u) << 10)
                        + (low - 0xDC00u);
                }
                ASL::Byte encoded[4] = {};
                const ASL::SizeType written =
                    Unicode::EncodeCodePoint<ASL::Byte>(codePoint, encoded);
                for (ASL::SizeType i = 0; i < written; ++i) { dense.PushBack(encoded[i]); }
                break;
            }
            default: break;
            }
        }
        return String(reinterpret_cast<const char*>(dense.Data()), dense.Count());
    }

    double MeasureLegacyDecode(const ASL::Byte* data, ASL::SizeType length, int iterations)
    {
        return MeasureMilliseconds([&]()
        {
            Utf8JsonReader reader(data, length);
            while (reader.Read())
            {
                if (reader.TokenType() == JsonTokenType::String)
                {
                    const auto span = reader.ValueSpan();
                    const auto inner = span.SubSpan(1, span.Count() - 2);
                    g_sink += LegacyDecode(inner.Data(), inner.Count()).Length();
                }
            }
        }, iterations);
    }
}  // namespace

int main()
{
    constexpr int StringCount = 20000;
    StringBuilder builder;
    builder.Append('[');
    for (int i = 0; i < StringCount; ++i)
    {
        if (i != 0) { builder.Append(','); }
        builder.Append("\"line-");
        for (int k = 0; k < 8; ++k)
        {
            // 每段都包含转义，覆盖普通字符 + \n + \" + \\ 的混合。
            builder.Append("segment-").Append(k).Append("\\n\\\"quoted\\\"\\\\-");
        }
        builder.Append('"');
    }
    builder.Append(']');
    const String json = builder.ToString();
    const auto* bytes = reinterpret_cast<const Byte*>(json.Data());

    const double denseMs = MeasureMilliseconds([&]()
    {
        Utf8JsonReader reader(bytes, json.Length());
        while (reader.Read())
        {
            if (reader.TokenType() == JsonTokenType::String)
            {
                g_sink += reader.GetString().Length();
            }
        }
        if (reader.HasError()) { g_sink += 1; }
    }, 20);

    // 同一份输入的旧实现对照（第315轮及以前：逐字节 List<Byte> 解码）。
    const double denseLegacyMs = MeasureLegacyDecode(bytes, json.Length(), 20);

    // 稀疏转义：每个字符串 400 字节，仅一个 \n。
    StringBuilder sparseBuilder;
    sparseBuilder.Append('[');
    for (int i = 0; i < 8000; ++i)
    {
        if (i != 0) { sparseBuilder.Append(','); }
        sparseBuilder.Append('"');
        for (int k = 0; k < 200; ++k) { sparseBuilder.Append('a'); }
        sparseBuilder.Append("\\n");
        for (int k = 0; k < 200; ++k) { sparseBuilder.Append('b'); }
        sparseBuilder.Append('"');
    }
    sparseBuilder.Append(']');
    const String sparseJson = sparseBuilder.ToString();
    const auto* sparseBytes = reinterpret_cast<const Byte*>(sparseJson.Data());
    const double sparseMs = MeasureMilliseconds([&]()
    {
        Utf8JsonReader reader(sparseBytes, sparseJson.Length());
        while (reader.Read())
        {
            if (reader.TokenType() == JsonTokenType::String)
            {
                g_sink += reader.GetString().Length();
            }
        }
        if (reader.HasError()) { g_sink += 1; }
    }, 20);
    const double sparseLegacyMs = MeasureLegacyDecode(sparseBytes, sparseJson.Length(), 20);

    std::printf("ASL JSON 转义字符串解码（密集 %d 串 %.1f KB / 稀疏 8000 串 %.1f KB）\n",
                StringCount, static_cast<double>(json.Length()) / 1024.0,
                static_cast<double>(sparseJson.Length()) / 1024.0);
    std::printf("--------------------------------------------------------------\n");
    std::printf("密集转义 新实现 : %9.3f ms/次  %8.2f MB/s\n",
                denseMs, static_cast<double>(json.Length()) / 1.0e6
                / (denseMs / 1000.0));
    std::printf("密集转义 旧基线 : %9.3f ms/次  %8.2f MB/s  加速 %.2fx\n",
                denseLegacyMs, static_cast<double>(json.Length()) / 1.0e6
                / (denseLegacyMs / 1000.0), denseLegacyMs / denseMs);
    std::printf("稀疏转义 新实现 : %9.3f ms/次  %8.2f MB/s\n",
                sparseMs, static_cast<double>(sparseJson.Length()) / 1.0e6
                / (sparseMs / 1000.0));
    std::printf("稀疏转义 旧基线 : %9.3f ms/次  %8.2f MB/s  加速 %.2fx\n",
                sparseLegacyMs, static_cast<double>(sparseJson.Length()) / 1.0e6
                / (sparseLegacyMs / 1000.0), sparseLegacyMs / sparseMs);
    std::printf("sink=%llu\n", static_cast<unsigned long long>(g_sink));
    return 0;
}
