// ============================================================================
//  tests/NewModulesStressTest.cpp
//  本轮新增模块的内存安全压力测试：
//      IO::Hashing  —— XXH3-64 / XXH3-128 与 CRTP 统一基类
//      Text::Encoding —— .NET 10 的 BOM / 计数 / 编解码表面
//      Core::Expected —— Boost.Outcome 风格 monadic 链
//      IO::RandomAccess + SafeFileHandle —— 同步偏移读写
//
//  关键点：所有输入/输出缓冲都按**精确长度**在堆上分配，ASAN 的红区能捕捉
//  XXH3 短输入路径（source + length - 8 之类）与 256 字节流式缓冲的任何越界读。
//
//  编译（clang + MSVC 头文件）：
//      clang -std=c++20 -O1 -g -fsanitize=address,undefined \
//            -I. -I<msvc include> --rtlib=compiler-rt \
//            -o build/NewModulesStressTest.exe tests/NewModulesStressTest.cpp
// ============================================================================

#include "../ASL/ASL.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <random>
#include <utility>
#include <vector>

using namespace ASL;
using namespace ASL::Collections;

namespace
{
    long long g_checks = 0;
    int g_failures = 0;

    void Expect(bool condition, const char* what, int step)
    {
        ++g_checks;
        if (!condition)
        {
            ++g_failures;
            if (g_failures <= 30) { std::printf("FAIL step=%d %s\n", step, what); }
        }
    }

    // 精确长度的堆缓冲：任何越界读写都会命中 ASAN 红区。
    class ExactBuffer
    {
    public:
        explicit ExactBuffer(SizeType length)
            : data_(length ? new Byte[length] : nullptr), length_(length)
        {}

        [[nodiscard]] Byte* Data() const noexcept { return data_.get(); }
        [[nodiscard]] SizeType Length() const noexcept { return length_; }

    private:
        std::unique_ptr<Byte[]> data_;
        SizeType length_;
    };

    // 供 CRTP 基类 Append(TStream&) 约束使用的最小同步流。
    class MemoryReadStream
    {
    public:
        MemoryReadStream(const Byte* data, SizeType length) noexcept
            : data_(data), length_(length)
        {}

        [[nodiscard]] Int64 Read(Byte* destination, SizeType capacity) noexcept
        {
            if (position_ >= length_ || capacity == 0) { return 0; }
            SizeType chunk = length_ - position_;
            if (chunk > capacity) { chunk = capacity; }
            std::memcpy(destination, data_ + position_, chunk);
            position_ += chunk;
            return static_cast<Int64>(chunk);
        }

    private:
        const Byte* data_;
        SizeType length_;
        SizeType position_ = 0;
    };

    void FillRandom(ExactBuffer& buffer, std::mt19937_64& rng)
    {
        for (SizeType i = 0; i < buffer.Length(); ++i)
        {
            buffer.Data()[i] = static_cast<Byte>(rng() & 0xFFull);
        }
    }

    // ------------------------------------------------------------------------
    //  XXH3 家族：一次性 / 流式 / 克隆 / 复位 / Span 输出
    // ------------------------------------------------------------------------
    void StressHashing(std::mt19937_64& rng)
    {
        using namespace ASL::IO::Hashing;

        std::vector<SizeType> lengths;
        for (SizeType n = 0; n <= 260; ++n) { lengths.push_back(n); }
        for (SizeType n : { 261u, 511u, 512u, 513u, 1023u, 1024u, 1025u,
                            2048u, 4095u, 4096u, 4097u, 8192u, 16384u })
        {
            lengths.push_back(n);
        }
        for (int i = 0; i < 40; ++i)
        {
            lengths.push_back(static_cast<SizeType>(rng() % 20000ull));
        }

        for (int step = 0; step < static_cast<int>(lengths.size()); ++step)
        {
            const SizeType length = lengths[step];
            ExactBuffer input(length);
            FillRandom(input, rng);
            const Int64 seed = static_cast<Int64>(rng() % 200001ull) - 100000;

            const UInt64 expected64 = XxHash3::Hash(input.Data(), length, seed);
            const Hash128 expected128 = XxHash128::Hash(input.Data(), length, seed);

            // 1) 随机分块增量追加 == 一次性；覆盖 256 字节内部缓冲的所有边界。
            {
                XxHash3 h64(seed);
                XxHash128 h128(seed);
                SizeType offset = 0;
                while (offset < length)
                {
                    SizeType chunk = 1 + static_cast<SizeType>(rng() % 131ull);
                    if (chunk > length - offset) { chunk = length - offset; }
                    h64.Append(input.Data() + offset, chunk);
                    h128.Append(input.Data() + offset, chunk);
                    offset += chunk;
                }
                Expect(h64.GetCurrentHash() == expected64, "xxh3 incremental", step);
                Expect(h128.GetCurrentHash() == expected128, "xxh128 incremental", step);

                // 克隆：值相同，且后续追加互不影响。
                XxHash3 clone = h64.Clone();
                Expect(clone.GetCurrentHash() == expected64, "xxh3 clone", step);
                Byte extra = 0x5A;
                clone.Append(&extra, 1);
                Expect(h64.GetCurrentHash() == expected64, "xxh3 clone isolation", step);

                // CRTP 基类的字节输出接口。
                const auto bytes64 = h64.GetCurrentHashBytes();
                const auto bytes128 = h128.GetCurrentHashBytes();
                Expect(bytes64.size() == 8 && bytes128.size() == 16, "hash byte sizes", step);

                ExactBuffer out64(8);
                ExactBuffer out128(16);
                SizeType written = 0;
                Expect(h64.TryGetCurrentHash(Collections::Span<Byte>(out64.Data(), 8), written) && written == 8,
                       "xxh3 TryGetCurrentHash", step);
                Expect(h128.TryGetCurrentHash(Collections::Span<Byte>(out128.Data(), 16), written) && written == 16,
                       "xxh128 TryGetCurrentHash", step);
                Expect(std::memcmp(out64.Data(), bytes64.data(), 8) == 0, "xxh3 hash bytes", step);
                Expect(std::memcmp(out128.Data(), bytes128.data(), 16) == 0, "xxh128 hash bytes", step);

                // 目标不足时不得写入、不得复位。
                ExactBuffer tooSmall(7);
                written = 999;
                Expect(!h64.TryGetHashAndReset(Collections::Span<Byte>(tooSmall.Data(), 7), written),
                       "xxh3 TryGetHashAndReset short", step);
                Expect(h64.GetCurrentHash() == expected64, "xxh3 short dest keeps state", step);

                // WriteHashBytes 写入精确 8 / 16 字节的堆缓冲。
                ExactBuffer direct64(8);
                ExactBuffer direct128(16);
                h64.WriteHashBytes(direct64.Data());
                h128.WriteHashBytes(direct128.Data());
                Expect(std::memcmp(direct64.Data(), bytes64.data(), 8) == 0, "xxh3 WriteHashBytes", step);
                Expect(std::memcmp(direct128.Data(), bytes128.data(), 16) == 0, "xxh128 WriteHashBytes", step);
            }

            // 2) 静态 TryHash：精确长度目标、短目标、基类数值读取。
            {
                ExactBuffer dest64(8);
                ExactBuffer dest128(16);
                SizeType written = 0;
                Expect(XxHash3::TryHash(input.Data(), length,
                                        Collections::Span<Byte>(dest64.Data(), 8), written, seed) && written == 8,
                       "xxh3 static TryHash", step);
                Expect(XxHash128::TryHash(input.Data(), length,
                                          Collections::Span<Byte>(dest128.Data(), 16), written, seed) && written == 16,
                        "xxh128 static TryHash", step);

                ExactBuffer short64(7);
                ExactBuffer short128(15);
                written = 999;
                Expect(!XxHash3::TryHash(input.Data(), length,
                                         Collections::Span<Byte>(short64.Data(), 7), written, seed) && written == 0,
                        "xxh3 short TryHash", step);
                written = 999;
                Expect(!XxHash128::TryHash(input.Data(), length,
                                           Collections::Span<Byte>(short128.Data(), 15), written, seed) && written == 0,
                        "xxh128 short TryHash", step);

                Expect(XxHash3::HashToUInt64(input.Data(), length, seed) == expected64,
                       "xxh3 HashToUInt64", step);
                Expect(XxHash128::HashToHash128(input.Data(), length, seed) == expected128,
                       "xxh128 HashToHash128", step);
            }

            // 3) Reset / GetHashAndReset 与空输入的同一 seed 一致。
            {
                XxHash3 h64(seed);
                XxHash128 h128(seed);
                h64.Append(input.Data(), length);
                h128.Append(input.Data(), length);
                Expect(h64.GetHashAndReset() == expected64, "xxh3 GetHashAndReset", step);
                Expect(h128.GetHashAndReset() == expected128, "xxh128 GetHashAndReset", step);
                Byte dummy = 0;
                Expect(h64.GetCurrentHash() == XxHash3::Hash(&dummy, 0, seed), "xxh3 reset", step);
                Expect(h128.GetCurrentHash() == XxHash128::Hash(&dummy, 0, seed), "xxh128 reset", step);
                h64.Reset();
                h128.Reset();
                Expect(h64.GetCurrentHash() == XxHash3::Hash(&dummy, 0, seed), "xxh3 Reset", step);
                Expect(h128.GetCurrentHash() == XxHash128::Hash(&dummy, 0, seed), "xxh128 Reset", step);
            }

            // 4) 同步流 Append(TStream&)：4096 字节分块读。
            {
                MemoryReadStream stream(input.Data(), length);
                XxHash3 h64(seed);
                XxHash128 h128(seed);
                h64.Append(stream);
                MemoryReadStream stream128(input.Data(), length);
                h128.Append(stream128);
                Expect(h64.GetCurrentHash() == expected64, "xxh3 stream append", step);
                Expect(h128.GetCurrentHash() == expected128, "xxh128 stream append", step);
            }

            // 5) 继承同一 CRTP 基类的旧哈希器：确认改造后字节输出仍正确。
            {
                Crc32 crc32;
                Crc64 crc64;
                XxHash32 xx32;
                XxHash64 xx64;
                Crc32C crc32c;
                crc32.Append(input.Data(), length);
                crc64.Append(input.Data(), length);
                xx32.Append(input.Data(), length);
                xx64.Append(input.Data(), length);
                crc32c.Append(input.Data(), length);
                Expect(crc32.GetCurrentHashBytes().size() == 4, "crc32 base bytes", step);
                Expect(crc64.GetCurrentHashBytes().size() == 8, "crc64 base bytes", step);
                Expect(xx32.GetCurrentHashBytes().size() == 4, "xx32 base bytes", step);
                Expect(xx64.GetCurrentHashBytes().size() == 8, "xx64 base bytes", step);
                Expect(crc32c.GetCurrentHashBytes().size() == 4, "crc32c base bytes", step);
                Expect(crc32.GetCurrentHashAsUInt32() == Crc32::Hash(input.Data(), length),
                       "crc32 one-shot", step);
                Expect(crc32c.GetCurrentHashAsUInt32() == Crc32C::Hash(input.Data(), length),
                       "crc32c one-shot", step);
            }
        }
    }

    // ------------------------------------------------------------------------
    //  Encoding：BOM 截断前缀、畸形字节、计数、转换
    // ------------------------------------------------------------------------
    void StressEncoding(std::mt19937_64& rng)
    {
        using ASL::Text::Encoding;

        const Encoding encodings[] = {
            Encoding::Utf8(), Encoding::Utf8Bom(), Encoding::Utf16(), Encoding::Utf16Be(),
            Encoding::Utf32(), Encoding::Utf32Be(), Encoding::Ascii(), Encoding::Latin1()
        };

        // 所有可能的 BOM 截断前缀：检查 DetectBomLength 不会越过缓冲尾部。
        const Byte utf8Bom[] = { 0xEF, 0xBB, 0xBF };
        const Byte utf16LeBom[] = { 0xFF, 0xFE };
        const Byte utf16BeBom[] = { 0xFE, 0xFF };
        const Byte utf32LeBom[] = { 0xFF, 0xFE, 0x00, 0x00 };
        const Byte utf32BeBom[] = { 0x00, 0x00, 0xFE, 0xFF };
        struct BomProbe { const Byte* bytes; SizeType size; };
        const BomProbe probes[] = {
            { utf8Bom, 3 }, { utf16LeBom, 2 }, { utf16BeBom, 2 },
            { utf32LeBom, 4 }, { utf32BeBom, 4 }
        };
        for (const BomProbe& probe : probes)
        {
            for (SizeType length = 0; length <= probe.size; ++length)
            {
                ExactBuffer truncated(length);
                if (length > 0) { std::memcpy(truncated.Data(), probe.bytes, length); }
                Encoding detected = Encoding::Utf8();
                const SizeType bom = Encoding::DetectBomLength(truncated.Data(), length, detected);
                Expect(bom <= length, "bom length within buffer", static_cast<int>(length));
                const String text = Encoding::Utf8().GetStringSkippingBom(truncated.Data(), length);
                Expect(text.Length() <= length, "skip bom result", static_cast<int>(length));
            }
        }

        for (int step = 0; step < 400; ++step)
        {
            const SizeType length = static_cast<SizeType>(rng() % 512ull);
            ExactBuffer input(length);
            FillRandom(input, rng);

            for (const Encoding& enc : encodings)
            {
                const String decoded = enc.GetString(input.Data(), length);
                const String decodedSpan = enc.GetString(Collections::Span<const Byte>(input.Data(), length));
                Expect(decoded.Length() == decodedSpan.Length() &&
                       (decoded.Length() == 0 ||
                        std::memcmp(decoded.CStr(), decodedSpan.CStr(), decoded.Length()) == 0),
                       "encoding GetString span", step);

                const SizeType charCount = enc.GetCharCount(input.Data(), length);
                const SizeType charCountSpan = enc.GetCharCount(Collections::Span<const Byte>(input.Data(), length));
                Expect(charCount == charCountSpan, "encoding GetCharCount", step);

                const SizeType byteCount = enc.GetByteCount(decoded.CStr(), decoded.Length());
                const Collections::List<Byte> reencoded = enc.GetBytes(decoded.CStr(), decoded.Length());
                Expect(byteCount == reencoded.Count(), "encoding GetByteCount", step);
                Expect(enc.GetMaxByteCount(decoded.Length()) >= byteCount, "encoding GetMaxByteCount", step);
                Expect(enc.GetMaxCharCount(reencoded.Count()) >= 0, "encoding GetMaxCharCount", step);
                Expect(enc.GetMaxCharCountForBytes(reencoded.Count()) >= 0,
                       "encoding GetMaxCharCountForBytes", step);

                const Collections::List<Byte> preamble = enc.GetPreamble();
                Expect(preamble.Count() == enc.GetPreambleLength(), "encoding preamble", step);

                const Collections::List<Byte> converted =
                    Encoding::Convert(enc, Encoding::Utf8(), input.Data(), length);
                Expect(converted.Count() <= length * 3 + 3, "encoding Convert", step);

                Expect(enc.CodePage() > 0, "encoding code page", step);
                Expect(enc.WebName() != nullptr && enc.EncodingName() != nullptr,
                       "encoding names", step);
            }
        }

        // 名称 / 代码页查找（含未知输入）。
        Expect(Encoding::GetEncoding("utf-8").CodePage() == 65001, "GetEncoding name", 0);
        Expect(Encoding::GetEncoding(1200).CodePage() == 1200, "GetEncoding codepage", 0);
        Encoding result = Encoding::Utf8();
        Expect(Encoding::TryGetEncoding("utf-16", result) && result.CodePage() == 1200,
               "TryGetEncoding", 0);
        Expect(!Encoding::TryGetEncoding("no-such-encoding", result), "TryGetEncoding unknown", 0);
    }

    // ------------------------------------------------------------------------
    //  Expected：monadic 链、同型 T/E、void 特化、生命周期
    // ------------------------------------------------------------------------
    void StressExpected(std::mt19937_64& rng)
    {
        using IntExpected = Expected<int, String>;
        using SameType = Expected<int, int>;
        using VoidExpected = Expected<void, String>;

        for (int step = 0; step < 3000; ++step)
        {
            const int value = static_cast<int>(rng() % 1000ull);
            const bool success = (rng() & 1ull) != 0;

            IntExpected subject = success ? IntExpected::Success(value)
                                          : IntExpected::Failure(String("error"));
            Expect(subject.HasValue() == success, "Expected state", step);
            Expect(static_cast<bool>(subject) == success, "Expected bool", step);

            if (success)
            {
                Expect(subject.Value() == value, "Expected value", step);
                IntExpected copy = subject;
                Expect(copy.Value() == value, "Expected copy", step);
                const auto doubled = subject.Transform([](const int& v) { return v * 2; });
                Expect(doubled.HasValue() && doubled.Value() == value * 2, "Expected Transform", step);
                const auto bound = subject.AndThen([](const int& v) { return IntExpected::Success(v + 1); });
                Expect(bound.HasValue() && bound.Value() == value + 1, "Expected AndThen", step);
                const auto untouched = subject.OrElse([](const String&) { return IntExpected::Success(-1); });
                Expect(untouched.Value() == value, "Expected OrElse on success", step);
                Expect(subject.ValueOr(-1) == value, "Expected ValueOr", step);
                int extracted = -1;
                Expect(subject.TryGetValue(extracted) && extracted == value, "Expected TryGetValue", step);
            }
            else
            {
                Expect(!subject.Error().IsEmpty(), "Expected error", step);
                const auto untouched = subject.Transform([](const int& v) { return v * 2; });
                Expect(!untouched.HasValue(), "Expected Transform on error", step);
                const auto recovered = subject.OrElse([](const String&) { return IntExpected::Success(7); });
                Expect(recovered.HasValue() && recovered.Value() == 7, "Expected OrElse", step);
                const auto remapped = subject.TransformError([](const String& e) { return e.Length(); });
                Expect(!remapped.HasValue() && remapped.Error() == String("error").Length(),
                       "Expected TransformError", step);
                String extracted;
                Expect(subject.TryGetError(extracted), "Expected TryGetError", step);
                Expect(subject.ValueOr(-1) == -1, "Expected ValueOr on error", step);
            }

            SameType same = (rng() & 1ull) != 0 ? SameType::Success(value) : SameType(MakeUnexpected(value));
            Expect(same.HasValue() ? same.Value() == value : same.Error() == value,
                   "Expected same-type T/E", step);

            VoidExpected voidResult = (rng() & 1ull) != 0
                ? VoidExpected::Success()
                : VoidExpected::Failure(String("void error"));
            Expect(voidResult.HasValue() || !voidResult.Error().IsEmpty(), "Expected void state", step);
            const auto voidMapped = voidResult.Transform([]() { return 42; });
            Expect(voidMapped.HasValue() == voidResult.HasValue(), "Expected void Transform", step);
            const auto voidRecovered = voidResult.OrElse([](const String&)
            {
                return VoidExpected::Success();
            });
            Expect(voidRecovered.HasValue(), "Expected void OrElse", step);
        }

        // 状态不匹配时抛异常（而非返回未定义值）。
        bool threw = false;
        try
        {
            const IntExpected bad = IntExpected::Failure(String("x"));
            (void)bad.Value();
        }
        catch (...) { threw = true; }
        Expect(threw, "Expected bad value access throws", 0);

        threw = false;
        try
        {
            const IntExpected good = IntExpected::Success(1);
            (void)good.Error();
        }
        catch (...) { threw = true; }
        Expect(threw, "Expected bad error access throws", 0);
    }

    // ------------------------------------------------------------------------
    //  RandomAccess：精确长度堆缓冲上的偏移读写 / 分散聚集 / EOF / 长度
    // ------------------------------------------------------------------------
    void StressRandomAccess(std::mt19937_64& rng)
    {
        const String path = String("ASL_NewModules_RandomAccess.bin");

        for (int step = 0; step < 200; ++step)
        {
            auto file = IO::RandomAccess::OpenHandle(StringView(path), IO::FileMode::Create,
                                                     IO::FileAccess::ReadWrite);
            Expect(file.IsOpen() && !file.IsInvalid(), "RandomAccess open", step);

            const SizeType length = 1 + static_cast<SizeType>(rng() % 4096ull);
            ExactBuffer source(length);
            ExactBuffer destination(length);
            FillRandom(source, rng);

            const Int64 offset = static_cast<Int64>(rng() % 8192ull);
            Expect(IO::RandomAccess::Write(file,
                                           Collections::Span<const Byte>(source.Data(), length), offset) ==
                       static_cast<Int64>(length),
                   "RandomAccess write", step);
            Expect(IO::RandomAccess::Read(file,
                                          Collections::Span<Byte>(destination.Data(), length), offset) ==
                       static_cast<Int64>(length),
                   "RandomAccess read", step);
            Expect(std::memcmp(source.Data(), destination.Data(), length) == 0,
                   "RandomAccess roundtrip", step);

            // 负偏移、越过 EOF、非法句柄。
            Expect(IO::RandomAccess::Read(file, Collections::Span<Byte>(destination.Data(), 1), -1) == -1,
                   "RandomAccess negative offset", step);
            Expect(IO::RandomAccess::Read(file, destination.Data(), 1, offset + static_cast<Int64>(length) + 4096) == 0,
                   "RandomAccess EOF", step);

            // 聚集写 / 分散读到精确长度的三段堆缓冲。
            const SizeType first = length / 3;
            const SizeType second = length / 3;
            const SizeType third = length - first - second;
            ExactBuffer out1(first);
            ExactBuffer out2(second);
            ExactBuffer out3(third);
            std::array<Collections::Span<const Byte>, 3> sources = {
                Collections::Span<const Byte>(source.Data(), first),
                Collections::Span<const Byte>(source.Data() + first, second),
                Collections::Span<const Byte>(source.Data() + first + second, third)
            };
            std::array<Collections::Span<Byte>, 3> destinations = {
                Collections::Span<Byte>(out1.Data(), first),
                Collections::Span<Byte>(out2.Data(), second),
                Collections::Span<Byte>(out3.Data(), third)
            };
            const Int64 gatherOffset = offset + static_cast<Int64>(length);
            Expect(IO::RandomAccess::Write(file,
                       Collections::Span<Collections::Span<const Byte>>(sources.data(), sources.size()),
                       gatherOffset) == static_cast<Int64>(length),
                   "RandomAccess gather write", step);
            Expect(IO::RandomAccess::Read(file,
                       Collections::Span<Collections::Span<Byte>>(destinations.data(), destinations.size()),
                       gatherOffset) == static_cast<Int64>(length),
                   "RandomAccess scatter read", step);
            Expect((first == 0 || std::memcmp(out1.Data(), source.Data(), first) == 0) &&
                   (second == 0 || std::memcmp(out2.Data(), source.Data() + first, second) == 0) &&
                   (third == 0 || std::memcmp(out3.Data(), source.Data() + first + second, third) == 0),
                   "RandomAccess gather roundtrip", step);

            Expect(IO::RandomAccess::SetLength(file, 64), "RandomAccess SetLength", step);
            Expect(IO::RandomAccess::GetLength(file) == 64, "RandomAccess GetLength", step);
            Expect(IO::RandomAccess::FlushToDisk(file), "RandomAccess FlushToDisk", step);

            auto moved = std::move(file);
            Expect(file.IsClosed() && moved.IsOpen(), "SafeFileHandle move", step);
            moved.Close();
        }

        IO::SafeFileHandle invalid;
        Expect(invalid.IsInvalid() && invalid.IsClosed(), "SafeFileHandle default", 0);
        Byte one = 0;
        Expect(IO::RandomAccess::Read(invalid, Collections::Span<Byte>(&one, 1), 0) == -1,
               "RandomAccess invalid handle", 0);
        Expect(!IO::RandomAccess::SetLength(invalid, 1), "RandomAccess invalid SetLength", 0);
        Expect(!IO::RandomAccess::FlushToDisk(invalid), "RandomAccess invalid flush", 0);
        (void)IO::File::Delete(path);
    }
    // ------------------------------------------------------------------------
    //  Formats::Toml：字节变异模糊测试（只要求"不崩、不越界"）
    // ------------------------------------------------------------------------
    void WalkTomlTable(const Formats::Toml::Table& table, SizeType depth);

    void WalkTomlValue(const Formats::Toml::Value& value, SizeType depth)
    {
        if (depth > 32) { return; }
        switch (value.Kind())
        {
        case Formats::Toml::Type::Table:
            WalkTomlTable(value.AsTable(), depth + 1);
            break;
        case Formats::Toml::Type::Array:
        {
            const Formats::Toml::Array& array = value.AsArray();
            for (SizeType i = 0; i < array.Count(); ++i) { WalkTomlValue(array[i], depth + 1); }
            break;
        }
        case Formats::Toml::Type::String: (void)value.AsString().Length(); break;
        case Formats::Toml::Type::Integer: (void)value.AsInteger(); break;
        case Formats::Toml::Type::Float: (void)value.AsFloat(); break;
        case Formats::Toml::Type::Boolean: (void)value.AsBoolean(); break;
        case Formats::Toml::Type::DateTime: (void)value.AsDateTime().Text.Length(); break;
        }
    }

    void WalkTomlTable(const Formats::Toml::Table& table, SizeType depth)
    {
        if (depth > 32) { return; }
        for (SizeType i = 0; i < table.Count(); ++i)
        {
            (void)table.KeyAt(i).Length();
            WalkTomlValue(table.ValueAt(i), depth + 1);
        }
    }

    void StressToml(std::mt19937_64& rng)
    {
        const char* seeds[] = {
            "title = \"x\"\n[a.b]\nn = 1\narr = [1, 2, [3]]\nd = 1979-05-27T07:32:00Z\n",
            "[[p]]\nname = \"a\"\n[[p]]\nname = \"b\"\ninline = { x = 1, y = { z = 2 } }\n",
            "s = \"\"\"\nmulti\nline\"\"\"\nlit = 'raw\\n'\nf = 1.5e-3\nh = 0x10\no = 0o7\nb = 0b1\n"
        };

        SizeType parsedCount = 0;
        for (const char* seed : seeds)
        {
            const auto original = Formats::Toml::Parse(StringView(seed));
            Expect(original.HasValue(), "toml seed parses", 0);
            if (original.HasValue())
            {
                ++parsedCount;
                WalkTomlTable(original.Value().Root, 0);
            }

            const SizeType baseLength = std::strlen(seed);
            for (int iteration = 0; iteration < 300; ++iteration)
            {
                std::vector<char> mutated(baseLength);
                std::memcpy(mutated.data(), seed, baseLength);

                const int edits = 1 + static_cast<int>(rng() % 4ull);
                for (int edit = 0; edit < edits; ++edit)
                {
                    if (baseLength == 0) { break; }
                    const SizeType position = static_cast<SizeType>(rng() % baseLength);
                    mutated[position] = static_cast<char>(rng() & 0xFFull);
                }

                const auto parsed = Formats::Toml::Parse(
                    StringView(mutated.data(), mutated.size()));
                if (parsed.HasValue())
                {
                    ++parsedCount;
                    WalkTomlTable(parsed.Value().Root, 0);
                }
            }
        }
        Expect(parsedCount > 0, "toml mutation fuzz parsed something", 0);
    }

    // ------------------------------------------------------------------------
    //  Mathematics::Matrix：随机矩阵的行列式 / 逆 / 解方程一致性
    // ------------------------------------------------------------------------
    void StressMatrix(std::mt19937_64& rng)
    {
        using Matrix = Mathematics::Matrix<double>;
        for (int step = 0; step < 120; ++step)
        {
            const SizeType n = 1 + static_cast<SizeType>(rng() % 8ull);
            Matrix matrix(n, n);
            for (SizeType row = 0; row < n; ++row)
            {
                for (SizeType column = 0; column < n; ++column)
                {
                    matrix(row, column) = (static_cast<double>(rng() % 2001ull) - 1000.0) / 500.0;
                }
            }

            Matrix inverse;
            if (!matrix.TryInverse(inverse))
            {
                Expect(std::abs(matrix.Determinant()) < 1e-9, "singular matrix has tiny determinant", step);
                continue;
            }
            Expect(!(std::abs(matrix.Determinant()) < 1e-12), "invertible matrix has nonzero determinant", step);
            Expect((matrix * inverse).ApproximatelyEquals(Matrix::Identity(n), 1e-8),
                   "A * inv(A) == I", step);

            // 构造已知解，回代检查残差
            Matrix expected(n, 1);
            for (SizeType row = 0; row < n; ++row)
            {
                expected(row, 0) = static_cast<double>(static_cast<int>(rng() % 21ull) - 10);
            }
            const Matrix rhs = matrix * expected;
            Matrix solved;
            if (matrix.TrySolve(rhs, solved))
            {
                Expect(solved.ApproximatelyEquals(expected, 1e-8), "solve residual", step);
            }
        }
    }

    // ------------------------------------------------------------------------
    //  Mathematics::Numerical：积分/微分方法之间的一致性
    // ------------------------------------------------------------------------
    void StressNumerical(std::mt19937_64& rng)
    {
        using namespace ASL::Mathematics::Numerical;

        for (int step = 0; step < 200; ++step)
        {
            const double lower = static_cast<double>(rng() % 101ull) / 100.0 - 0.5;
            const double upper = lower + 0.1 + static_cast<double>(rng() % 100ull) / 100.0;

            // 同一个光滑函数：不同积分方法应互相吻合
            const double simpson = Simpson([](double x) { return x * x + 2.0 * x + 1.0; }, lower, upper, 200);
            const double gauss = GaussLegendre([](double x) { return x * x + 2.0 * x + 1.0; },
                                               lower, upper, 10);
            Expect(std::abs(simpson - gauss) < 1e-8, "Simpson vs Gauss-Legendre", step);

            const double adaptive = AdaptiveSimpson([](double x) { return x * x + 2.0 * x + 1.0; },
                                                    lower, upper, 1e-12);
            Expect(std::abs(adaptive - gauss) < 1e-7, "AdaptiveSimpson vs Gauss-Legendre", step);

            // 微分：中心差分与 Richardson 外推（按相对误差比较，绝对值随 exp(x) 增长）
            const double point = static_cast<double>(rng() % 100ull) / 10.0;
            const double exact = std::exp(point);
            const double central = DerivativeCentral([](double x) { return std::exp(x); }, point);
            const double richardson = RichardsonDerivative([](double x) { return std::exp(x); }, point);
            Expect(std::abs(central - richardson) <= 1e-6 * exact, "central vs Richardson", step);
            Expect(std::abs(richardson - exact) <= 1e-8 * exact, "Richardson vs exact", step);
            Expect(std::abs(central - exact) <= 1e-6 * exact, "central vs exact", step);
        }

        // ODE：自适应步长必须真的自适应（粗容差步数更少）
        const auto exponential = [](double, double y) { return y; };
        const auto loose = DormandPrince(exponential, 0.0, 1.0, 1.0, 1e-4);
        const auto tight = DormandPrince(exponential, 0.0, 1.0, 1.0, 1e-10);
        Expect(loose.Count() <= tight.Count(), "adaptive step count monotonic", 0);
        Expect(std::abs(tight[tight.Count() - 1].Value - std::exp(1.0)) < 1e-8, "tight ODE accuracy", 0);
    }
    // ------------------------------------------------------------------------
    //  Mathematics::Statistics / Distributions / Numerics::Complex
    // ------------------------------------------------------------------------
    double Larger(double left, double right) noexcept { return left > right ? left : right; }

    void StressStatistics(std::mt19937_64& rng)
    {
        namespace Stats = ASL::Mathematics::Statistics;
        namespace Dist = ASL::Mathematics::Distributions;

        for (int step = 0; step < 120; ++step)
        {
            const SizeType size = 2 + static_cast<SizeType>(rng() % 40ull);
            std::vector<double> values(size);
            for (SizeType i = 0; i < size; ++i)
            {
                values[i] = (static_cast<double>(rng() % 20001ull) - 10000.0) / 100.0;
            }
            const Collections::Span<const double> span(values.data(), values.size());

            // 单遍累加器 vs 两遍算法
            Stats::RunningStatistics<double> running;
            running.AddRange(span);
            Expect(std::abs(running.Mean() - static_cast<double>(Stats::Mean(span))) <= 1e-10,
                   "running mean", step);
            Expect(std::abs(running.Variance(true) - static_cast<double>(Stats::Variance(span, true))) <=
                   1e-9 * Larger(1.0, std::abs(static_cast<double>(Stats::Variance(span, true)))),
                   "running variance", step);

            // 分块合并 == 一次性
            Stats::RunningStatistics<double> left;
            Stats::RunningStatistics<double> right;
            for (SizeType i = 0; i < size; ++i)
            {
                if (i < size / 2) { left.Add(values[i]); } else { right.Add(values[i]); }
            }
            left.Merge(right);
            Expect(std::abs(left.Variance(false) - static_cast<double>(Stats::Variance(span, false))) <=
                   1e-9 * Larger(1.0, std::abs(static_cast<double>(Stats::Variance(span, false)))),
                   "merge variance", step);

            // 分位数单调 + 端点
            const double low = Stats::Quantile(span, 0.0);
            const double high = Stats::Quantile(span, 1.0);
            Expect(low <= high, "quantile endpoints ordered", step);
            Expect(std::abs(low - static_cast<double>(Stats::MinValue(span))) < 1e-12,
                   "quantile 0 is min", step);
            Expect(std::abs(high - static_cast<double>(Stats::MaxValue(span))) < 1e-12,
                   "quantile 1 is max", step);
            double previous = low;
            for (int q = 1; q <= 20; ++q)
            {
                const double current = Stats::Quantile(span, q / 20.0);
                Expect(current >= previous - 1e-12, "quantile monotonic", step);
                previous = current;
            }

            // 分布：CDF 单调、Quantile 与 CDF 互逆、PDF 积分为 1
            const Dist::NormalDistribution<double> normal(Stats::Mean(span), Stats::StandardDeviation(span) + 0.5);
            const double mean = static_cast<double>(normal.Mean());
            const double deviation = static_cast<double>(normal.StandardDeviation());
            for (int i = 0; i < 8; ++i)
            {
                const double x = mean + deviation * (static_cast<double>(i) - 4.0) * 0.5;
                const double cdf = normal.Cdf(x);
                Expect(cdf >= 0.0 && cdf <= 1.0, "normal cdf range", step);
                if (cdf > 0.01 && cdf < 0.99)
                {
                    Expect(std::abs(normal.Quantile(cdf) - x) <= 1e-8 * (1.0 + std::abs(x)),
                           "normal cdf/quantile inverse", step);
                }
            }
            const double area = ASL::Mathematics::Numerical::AdaptiveSimpson(
                [&normal](double x) { return normal.Pdf(x); },
                mean - 8.0 * deviation, mean + 8.0 * deviation, 1e-10);
            Expect(std::abs(area - 1.0) <= 1e-6, "normal pdf integrates to one", step);
        }

        // 复数恒等式（随机点）
        using ASL::Numerics::Complex;
        for (int step = 0; step < 200; ++step)
        {
            const Complex value((static_cast<double>(rng() % 2001ull) - 1000.0) / 200.0,
                                (static_cast<double>(rng() % 2001ull) - 1000.0) / 200.0);
            const Complex sine = Complex::Sin(value);
            const Complex cosine = Complex::Cos(value);
            const Complex unit = sine * sine + cosine * cosine;
            Expect(std::abs(unit.Real - 1.0) < 1e-10 && std::abs(unit.Imaginary) < 1e-10,
                   "sin^2 + cos^2 == 1", step);

            const Complex hyperbolicSine = Complex::Sinh(value);
            const Complex hyperbolicCosine = Complex::Cosh(value);
            const Complex difference = hyperbolicCosine * hyperbolicCosine - hyperbolicSine * hyperbolicSine;
            Expect(std::abs(difference.Real - 1.0) < 1e-10 && std::abs(difference.Imaginary) < 1e-10,
                   "cosh^2 - sinh^2 == 1", step);
        }
    }
    // ------------------------------------------------------------------------
    //  数值格式串：随机位模式下把每种格式都跑一遍
    //    这些路径里全是手写的定长缓冲（RenderFixed / ShiftDecimalPointRight 之类），
    //    所以重点是"任意 double × 任意精度都不越界、输出非空、可被 strtod 读回"。
    // ------------------------------------------------------------------------
    void StressNumberFormat(std::mt19937_64& rng)
    {
        const char codes[] = { 'D', 'X', 'N', 'F', 'E', 'G', 'P', 'R', 'd', 'x', 'n', 'f', 'e', 'g', 'p', 'r', '\0' };
        const int precisions[] = { -1, 0, 1, 2, 5, 15, 17, 30 };

        for (int step = 0; step < 20000; ++step)
        {
            // 位模式随机：能命中 denormal、±0、inf、nan 与各量级
            const UInt64 bits = rng();
            double value = 0.0;
            std::memcpy(&value, &bits, sizeof(value));

            const char code = codes[rng() % (sizeof(codes) / sizeof(codes[0]))];
            const int precision = precisions[rng() % (sizeof(precisions) / sizeof(precisions[0]))];

            String pattern("{0");
            if (code != '\0')
            {
                pattern.PushBack(':');
                pattern.PushBack(code);
                if (precision >= 0)
                {
                    if (precision >= 10)
                    {
                        pattern.PushBack(static_cast<char>('0' + precision / 10));
                    }
                    pattern.PushBack(static_cast<char>('0' + precision % 10));
                }
            }
            pattern.PushBack('}');

            const String text = String::Format(pattern.View(), value);
            Expect(text.Length() > 0, "format produced text", step);
            Expect(text.Length() < 2048, "format output bounded", step);

            // F0 的整数结果必须能被 strtod 读回：误差不超过"半个末位"（0.5）
            if (code == 'F' && precision == 0 && std::isfinite(value) && std::abs(value) < 1e17)
            {
                const double parsed = std::strtod(text.CStr(), nullptr);
                const double tolerance = 0.5 + 1e-9 * Larger(1.0, std::abs(value));
                Expect(std::abs(parsed - value) <= tolerance, "F0 round-trips through strtod", step);
            }

            // P 与"F 的同值百分比"必须同量级（P 不经过 double 乘法，这里只比量级）
            if ((code == 'P' || code == 'p') && std::isfinite(value) && std::abs(value) < 1e300)
            {
                // 分组逗号与末尾的 " %" 要先去掉，否则 strtod 会在逗号处停下
                char plain[512];
                SizeType written = 0;
                for (SizeType i = 0; i < text.Length() && written + 1 < sizeof(plain); ++i)
                {
                    const char c = text[i];
                    if (c == ',' || c == ' ') { continue; }
                    if (c == '%') { break; }
                    plain[written++] = c;
                }
                plain[written] = '\0';
                const double parsed = std::strtod(plain, nullptr);
                const double expected = value * 100.0;
                // 输出保留了 p 位小数，所以误差界是半个末位
                const int shownPrecision = (precision < 0) ? 2 : precision;
                const double tolerance = 0.5 * std::pow(10.0, -shownPrecision) +
                                         1e-12 * Larger(1.0, std::abs(expected));
                Expect(std::abs(parsed - expected) <= tolerance, "P matches value*100", step);
            }
        }

        // 整数侧：全格式 × 边界值
        const Int64 intValues[] = { 0, 1, -1, 7, -7, 1250, -1250, 999999999,
                                    INT64_MAX, INT64_MIN, 1000000000000000LL };
        const int intPrecisions[] = { -1, 0, 1, 4, 8, 20 };
        for (Int64 value : intValues)
        {
            for (char code : codes)
            {
                if (code == '\0' || code == 'R' || code == 'r') { continue; }
                for (int precision : intPrecisions)
                {
                    String pattern("{0:");
                    pattern.PushBack(code);
                    if (precision >= 0)
                    {
                        if (precision >= 10)
                        {
                            pattern.PushBack(static_cast<char>('0' + precision / 10));
                        }
                        pattern.PushBack(static_cast<char>('0' + precision % 10));
                    }
                    pattern.PushBack('}');
                    const String text = String::Format(pattern.View(), value);
                    Expect(text.Length() > 0, "integer format produced text", 0);
                    Expect(text.Length() < 512, "integer format output bounded", 0);
                }
            }
        }

        // 十进制往返：D / X 的相互印证，避免位宽补码路径写错
        for (int step = 0; step < 2000; ++step)
        {
            const UInt64 value = rng() & 0xFFFFFFFFull;
            const String hex = String::Format(StringView("{0:X}"), static_cast<UInt32>(value));
            const String back = String::Format(StringView("{0}"), value);
            const unsigned long parsed = std::strtoul(hex.CStr(), nullptr, 16);
            Expect(static_cast<UInt64>(parsed) == value, "X round-trips via strtoul", step);
            Expect(static_cast<UInt64>(std::strtoull(back.CStr(), nullptr, 10)) == value,
                   "decimal round-trips via strtoull", step);
        }
    }

    // ------------------------------------------------------------------------
    //  日期时间格式串：随机格式串 + 随机时间点
    //    格式引擎里全是手写的定长缓冲与游标推进，重点验证"任意格式串都不越界"，
    //    以及 TryFormat 的两种结局（够放 / 不够放）与 ToString 一致。
    // ------------------------------------------------------------------------
    void StressTimeFormat(std::mt19937_64& rng)
    {
        const char alphabet[] = { 'y', 'M', 'd', 'H', 'h', 'm', 's', 'f', 'F', 't', 'z', 'K',
                                  ':', '/', '-', ' ', '"', '\'', '\\', '%', 'a', 'Z', '0' };
        const Int64 lowest = -621355968000000000LL;    // 0001-01-01
        const Int64 highest = 2534023007999999999LL;   // 9999-12-31T23:59:59.9999999

        SizeType produced = 0;
        for (int step = 0; step < 12000; ++step)
        {
            const Int64 span = highest - lowest;
            const Int64 ticks = lowest + static_cast<Int64>(rng() % static_cast<UInt64>(span));
            const bool utc = (rng() & 1ull) != 0;
            const Time::DateTime value = Time::DateTime::FromTicks(
                ticks, utc ? Time::DateTimeKind::Utc : Time::DateTimeKind::Unspecified);

            char pattern[32];
            const SizeType patternLength = static_cast<SizeType>(rng() % 24ull);
            for (SizeType i = 0; i < patternLength; ++i)
            {
                pattern[i] = alphabet[rng() % (sizeof(alphabet) / sizeof(alphabet[0]))];
            }
            const StringView format(pattern, patternLength);

            String text;
            bool threw = false;
            try
            {
                text = value.ToString(format);
            }
            catch (const Runtime::FormatException&)
            {
                threw = true;
            }
            if (threw)
            {
                // 抛异常的格式串在 TryFormat 里也必须失败（不是返回半截结果）
                char dummy[64];
                SizeType throwWritten = 99;
                Expect(!value.TryFormat(Collections::Span<char>(dummy, sizeof(dummy)), throwWritten, format),
                       "throwing format also fails TryFormat", step);
                continue;
            }
            ++produced;
            Expect(text.Length() <= 512, "datetime format output bounded", step);

            // 恰好够放时 TryFormat 应产出与 ToString 相同的字节
            char exact[512];
            SizeType written = 0;
            const bool fits = value.TryFormat(Collections::Span<char>(exact, sizeof(exact)), written, format);
            Expect(fits, "TryFormat succeeds with a large enough buffer", step);
            Expect(written == text.Length(), "TryFormat reports the right length", step);
            Expect(std::memcmp(exact, text.Data(), written) == 0, "TryFormat bytes match ToString", step);

            // 差一个字符时必须失败且不写入
            if (text.Length() > 0)
            {
                char tight[511];
                SizeType tightWritten = 12345;
                const bool tightFits = value.TryFormat(
                    Collections::Span<char>(tight, text.Length() - 1), tightWritten, format);
                Expect(!tightFits, "TryFormat fails when buffer is one short", step);
                Expect(tightWritten == 0, "TryFormat clears written on failure", step);
            }
        }
        Expect(produced > 0, "time format fuzz produced output", 0);

        // DateTimeOffset：偏移必须精确回显，且 O 格式能往返
        for (int step = 0; step < 4000; ++step)
        {
            const Int64 ticks = lowest + static_cast<Int64>(rng() % static_cast<UInt64>(highest - lowest));
            const int minutes = static_cast<int>(rng() % 1681ull) - 840;   // -14:00 .. +14:00
            Time::DateTimeOffset value;
            bool constructed = true;
            try
            {
                value = Time::DateTimeOffset(ticks, Time::TimeSpan::FromMinutes(minutes));
            }
            catch (...)
            {
                constructed = false;
            }
            if (!constructed) { continue; }

            const String offset = value.ToString(StringView("zzz"));
            Expect(offset.Length() == 6, "offset text is +hh:mm", step);
            Expect(offset[0] == (minutes < 0 ? '-' : '+'), "offset sign", step);

            const String roundTrip = value.ToString(StringView("O"));
            Time::DateTimeOffset parsed;
            Expect(Time::DateTimeOffset::TryParse(roundTrip, parsed), "O format round-trips", step);
            Expect(parsed.UtcTicks() == value.UtcTicks(), "O round-trip keeps the instant", step);
            Expect(parsed.OffsetMinutes() == value.OffsetMinutes(), "O round-trip keeps the offset", step);
        }
    }

    // ------------------------------------------------------------------------
    //  TimeSpan 格式串：随机 tick + 随机格式串
    //    TimeSpan 的自定义格式规则比 DateTime 严得多（未转义字面量直接判非法），
    //    所以这里除了"不越界"，还要验证三件事：
    //      1. 参数化 ToString() 必须与 ToString("c") 完全一致；
    //      2. "c" 的输出必须能被 TryParse 读回同一个 tick（含 MinValue）；
    //      3. 抛异常的格式串在 TryFormat 里也必须失败。
    // ------------------------------------------------------------------------
    void StressTimeSpanFormat(std::mt19937_64& rng)
    {
        const char alphabet[] = { 'd', 'h', 'm', 's', 'f', 'F', '%', '\\', '\'', '"',
                                  ':', '.', 'a', '0', ' ' };

        const Int64 spanValues[] = {
            0LL, 1LL, -1LL, 10000000LL, -10000000LL,
            Time::TimeSpan::TicksPerDay, Time::TimeSpan::TicksPerDay * 5 + 1234567,
            INT64_MAX, INT64_MIN, -INT64_MAX
        };
        for (Int64 ticks : spanValues)
        {
            const Time::TimeSpan value = Time::TimeSpan::FromTicks(ticks);
            // 默认 ToString 与 "c" 必须一致（两条代码路径不能分叉）
            const String plain = value.ToString();
            const String standard = value.ToString(StringView("c"));
            Expect(plain.Length() == standard.Length(), "default ToString matches \"c\"", 0);
            Expect(std::memcmp(plain.Data(), standard.Data(), plain.Length()) == 0,
                   "default ToString bytes match \"c\"", 0);

            // "c" 必须能往返（TryParse 认这个格式）
            Time::TimeSpan parsed;
            Expect(Time::TimeSpan::TryParse(plain, parsed), "\"c\" round-trips through TryParse", 0);
            Expect(parsed.Ticks() == ticks, "\"c\" round-trip keeps ticks", 0);
        }

        SizeType produced = 0;
        for (int step = 0; step < 10000; ++step)
        {
            const UInt64 bits = rng();
            Int64 ticks = 0;
            std::memcpy(&ticks, &bits, sizeof(ticks));
            const Time::TimeSpan value = Time::TimeSpan::FromTicks(ticks);

            char pattern[24];
            const SizeType patternLength = static_cast<SizeType>(rng() % 20ull);
            for (SizeType i = 0; i < patternLength; ++i)
            {
                pattern[i] = alphabet[rng() % (sizeof(alphabet) / sizeof(alphabet[0]))];
            }
            const StringView format(pattern, patternLength);

            String text;
            bool threw = false;
            try
            {
                text = value.ToString(format);
            }
            catch (const Runtime::FormatException&)
            {
                threw = true;
            }
            if (threw)
            {
                char dummy[64];
                SizeType throwWritten = 99;
                Expect(!value.TryFormat(Collections::Span<char>(dummy, sizeof(dummy)), throwWritten, format),
                       "throwing timespan format also fails TryFormat", step);
                continue;
            }
            ++produced;
            Expect(text.Length() <= 512, "timespan format output bounded", step);

            char exact[512];
            SizeType written = 0;
            Expect(value.TryFormat(Collections::Span<char>(exact, sizeof(exact)), written, format),
                   "TryFormat succeeds with a large enough buffer", step);
            Expect(written == text.Length(), "TryFormat reports the right timespan length", step);
            Expect(std::memcmp(exact, text.Data(), written) == 0, "TryFormat bytes match ToString", step);
        }
        Expect(produced > 0, "timespan format fuzz produced output", 0);
    }

    // ------------------------------------------------------------------------
    //  DateTime::TryParseExact：往返性质 + 随机文本模糊
    //    真正的价值不在"能解析"，而在"解析回来的和格式化出去的是同一个值"，
    //    所以这里用 ToString → TryParseExact → 比较 tick/Kind 的往返断言，
    //    再补随机文本确保任何输入都不会崩溃。
    // ------------------------------------------------------------------------
    void StressDateTimeParse(std::mt19937_64& rng)
    {
        const Int64 lowest = -621355968000000000LL;
        const Int64 highest = 2534023007999999999LL;
        // 只列**不丢精度**的格式：带 .fffffff 才能回到同一个 tick
        const char* exactFormats[] = {
            "yyyy-MM-dd HH:mm:ss.fffffff",
            "O",
            "yyyy-MM-dd hh:mm:ss.fffffff tt"
        };
        // 这些格式只到秒，回读后要按秒截断比较
        const char* secondFormats[] = {
            "yyyyMMddHHmmss",
            "dd MMM yyyy HH:mm:ss",
            "yyyy-MM-dd HH:mm:ss"
        };

        for (int step = 0; step < 6000; ++step)
        {
            const Int64 ticks = lowest + static_cast<Int64>(rng() % static_cast<UInt64>(highest - lowest));
            const bool utc = (rng() & 1ull) != 0;
            const Time::DateTime value = Time::DateTime::FromTicks(
                ticks, utc ? Time::DateTimeKind::Utc : Time::DateTimeKind::Unspecified);

            for (const char* format : exactFormats)
            {
                const StringView pattern(format);
                String text;
                try
                {
                    text = value.ToString(pattern);
                }
                catch (const Runtime::FormatException&)
                {
                    continue;   // 该格式不适用于这个值，跳过
                }

                Time::DateTime parsed;
                const bool ok = Time::DateTime::TryParseExact(text.View(), pattern, parsed);
                Expect(ok, "formatted text parses back", step);
                if (!ok) { continue; }
                Expect(parsed.Ticks() == value.Ticks(), "round-trip keeps ticks", step);
            }

            for (const char* format : secondFormats)
            {
                const StringView pattern(format);
                String text;
                try
                {
                    text = value.ToString(pattern);
                }
                catch (const Runtime::FormatException&)
                {
                    continue;
                }

                Time::DateTime parsed;
                const bool ok = Time::DateTime::TryParseExact(text.View(), pattern, parsed);
                Expect(ok, "second-precision text parses back", step);
                if (!ok) { continue; }
                // 按秒向下取整：负 tick 的 % 是负余数，要先补成一个周期
                Int64 remainder = value.Ticks() % Time::TimeSpan::TicksPerSecond;
                if (remainder < 0) { remainder += Time::TimeSpan::TicksPerSecond; }
                const Int64 truncated = value.Ticks() - remainder;
                Expect(parsed.Ticks() == truncated, "second-precision round-trip keeps seconds", step);
            }
        }

        // 变异文本：从"合法文本"出发改 0~2 个字符，这样既有成功也有失败
        const char alphabet[] = { '0', '1', '9', '-', ':', '.', 'T', 'Z', ' ', 'x', '/', '+', 'M', 'P' };
        const char* patterns[] = {
            "yyyy-MM-dd", "yyyy-MM-dd HH:mm:ss", "O", "s", "dd MMM yyyy", "yyyy-MM-ddK"
        };
        SizeType successes = 0;
        for (int step = 0; step < 12000; ++step)
        {
            const Int64 seedTicks = lowest + static_cast<Int64>(rng() % static_cast<UInt64>(highest - lowest));
            const Time::DateTime seed = Time::DateTime::FromTicks(seedTicks, Time::DateTimeKind::Unspecified);
            const StringView pattern(patterns[rng() % (sizeof(patterns) / sizeof(patterns[0]))]);

            String source;
            try
            {
                source = seed.ToString(pattern);
            }
            catch (const Runtime::FormatException&)
            {
                continue;
            }
            if (source.Length() == 0 || source.Length() >= 40) { continue; }

            char buffer[40];
            std::memcpy(buffer, source.Data(), source.Length());
            SizeType length = source.Length();

            // 0~2 处随机改写
            const int edits = static_cast<int>(rng() % 3ull);
            for (int edit = 0; edit < edits; ++edit)
            {
                buffer[rng() % length] = alphabet[rng() % (sizeof(alphabet) / sizeof(alphabet[0]))];
            }

            Time::DateTime parsed;
            const bool ok = Time::DateTime::TryParseExact(StringView(buffer, length), pattern, parsed);
            if (ok)
            {
                ++successes;
                Expect(parsed.Ticks() >= lowest - Time::TimeSpan::TicksPerDay &&
                       parsed.Ticks() <= highest + Time::TimeSpan::TicksPerDay,
                       "parsed ticks stay in range", step);
            }
        }
        Expect(successes > 0, "mutated fuzz produced some successes", 0);

        // ParseExact 失败必须抛 FormatException，不能静默返回
        bool threw = false;
        try
        {
            (void)Time::DateTime::ParseExact(StringView("not a date"), StringView("yyyy-MM-dd"));
        }
        catch (const Runtime::FormatException&)
        {
            threw = true;
        }
        Expect(threw, "ParseExact throws on invalid input", 0);
    }

    // ------------------------------------------------------------------------
    //  集合运算的代数性质
    //    真值表锁的是"具体输入的具体输出"，这里补的是"无论输入是什么都成立"的
    //    关系式（幂等、包含、基数恒等、对称差定义、自反性），两类测试互补。
    // ------------------------------------------------------------------------
    template <typename SetType>
    void CheckSetAlgebra(const SetType& left, const SetType& right, int step)
    {
        const SetType& a = left;
        const SetType& b = right;

        // 并集包含两边，且幂等
        SetType unioned = a;
        unioned.UnionWith(b);
        Expect(unioned.IsSupersetOf(a), "union contains left", step);
        Expect(unioned.IsSupersetOf(b), "union contains right", step);
        SetType unionAgain = unioned;
        unionAgain.UnionWith(b);
        Expect(unionAgain.SetEquals(unioned), "union is idempotent", step);

        // 交集被两边包含，且幂等
        SetType intersected = a;
        intersected.IntersectWith(b);
        Expect(intersected.IsSubsetOf(a), "intersection inside left", step);
        Expect(intersected.IsSubsetOf(b), "intersection inside right", step);
        SetType intersectAgain = intersected;
        intersectAgain.IntersectWith(b);
        Expect(intersectAgain.SetEquals(intersected), "intersection is idempotent", step);

        // 差集与 b 不相交，且仍在 a 内
        SetType difference = a;
        difference.ExceptWith(b);
        Expect(!difference.Overlaps(b), "difference is disjoint from right", step);
        Expect(difference.IsSubsetOf(a), "difference inside left", step);

        // 对称差 = (A\B) ∪ (B\A)：与交集不相交，包含差集，落在并集里
        SetType symmetric = a;
        symmetric.SymmetricExceptWith(b);
        Expect(!symmetric.Overlaps(intersected), "symmetric difference avoids intersection", step);
        Expect(symmetric.IsSupersetOf(difference), "symmetric difference contains a minus b", step);
        Expect(symmetric.IsSubsetOf(unioned), "symmetric difference inside union", step);

        // 对称差自反：(A△B)△B == A
        SetType restored = symmetric;
        restored.SymmetricExceptWith(b);
        Expect(restored.SetEquals(a), "xor is self-inverse", step);

        // 容斥原理：|A∪B| + |A∩B| == |A| + |B|
        Expect(unioned.Count() + intersected.Count() == a.Count() + b.Count(),
               "inclusion-exclusion on cardinality", step);

        // 自反关系
        Expect(a.IsSubsetOf(a), "subset is reflexive", step);
        Expect(a.IsSupersetOf(a), "superset is reflexive", step);
        Expect(!a.IsProperSubsetOf(a), "self is not a proper subset", step);
        Expect(!a.IsProperSupersetOf(a), "self is not a proper superset", step);
        Expect(a.SetEquals(a), "set equals is reflexive", step);
        Expect(a.Overlaps(a) == (a.Count() > 0), "overlaps self iff non-empty", step);

        // 空集是任何集合的子集，且与任何集合都不相交
        const SetType empty;
        Expect(empty.IsSubsetOf(a), "empty is subset of anything", step);
        Expect(a.IsSupersetOf(empty), "anything is superset of empty", step);
        Expect(!empty.Overlaps(a), "empty does not overlap", step);
        Expect(!a.IsProperSubsetOf(empty) || a.Count() == 0, "empty has no proper supersets", step);
    }

    void StressSetOperations(std::mt19937_64& rng)
    {
        for (int step = 0; step < 400; ++step)
        {
            const int sizeA = static_cast<int>(rng() % 12ull);
            const int sizeB = static_cast<int>(rng() % 12ull);

            HashSet<Int32> hashA;
            HashSet<Int32> hashB;
            SortedSet<Int32> sortedA;
            SortedSet<Int32> sortedB;
            for (int i = 0; i < sizeA; ++i)
            {
                const Int32 value = static_cast<Int32>(rng() % 16ull);
                hashA.Add(value);
                sortedA.Add(value);
            }
            for (int i = 0; i < sizeB; ++i)
            {
                const Int32 value = static_cast<Int32>(rng() % 16ull);
                hashB.Add(value);
                sortedB.Add(value);
            }

            CheckSetAlgebra(hashA, hashB, step);
            CheckSetAlgebra(sortedA, sortedB, step);

            // 两种实现的集合语义必须一致：逐个元素互查
            Expect(hashA.Count() == sortedA.Count(), "hash and sorted have same size", step);
            for (auto it = hashA.Begin(); it != hashA.End(); ++it)
            {
                Expect(sortedA.Contains(*it), "sorted contains every hash element", step);
            }

            HashSet<Int32> hashUnion = hashA;
            hashUnion.UnionWith(hashB);
            SortedSet<Int32> sortedUnion = sortedA;
            sortedUnion.UnionWith(sortedB);
            Expect(hashUnion.Count() == sortedUnion.Count(), "both types union to same size", step);

            HashSet<Int32> hashInter = hashA;
            hashInter.IntersectWith(hashB);
            SortedSet<Int32> sortedInter = sortedA;
            sortedInter.IntersectWith(sortedB);
            Expect(hashInter.Count() == sortedInter.Count(), "both types intersect to same size", step);
        }
    }

    void StressMetadata(std::mt19937_64& rng)
    {
        using namespace ASL::Reflection::Metadata;

        std::ifstream file("tests/assets/MetadataSample.dll", std::ios::binary);
        if (!file.good())
        {
            Expect(false, "metadata sample assembly is available", 0);
            return;
        }
        std::vector<Byte> original((std::istreambuf_iterator<char>(file)),
                                   std::istreambuf_iterator<char>());
        Expect(original.size() > 1024, "metadata sample is not empty",
               static_cast<int>(original.size()));

        SizeType opened = 0;
        SizeType parsed = 0;
        SizeType assemblies = 0;

        for (int step = 0; step < 3000; ++step)
        {
            std::vector<Byte> image = original;

            // 三分之一的情况先随机截断，正好覆盖"头字段指向文件外"的分支
            if ((rng() % 3ull) == 0 && image.size() > 64)
            {
                image.resize(static_cast<size_t>(rng() % image.size()));
            }

            // 再随机改 1..8 个字节
            if (!image.empty())
            {
                const int edits = 1 + static_cast<int>(rng() % 8ull);
                for (int edit = 0; edit < edits; ++edit)
                {
                    image[static_cast<size_t>(rng() % image.size())] =
                        static_cast<Byte>(rng() & 0xFFull);
                }
            }

            PeImage pe;
            String error;
            if (!PeImage::TryOpen(Span<const Byte>(image.data(), image.size()), pe, error))
            {
                continue;
            }
            ++opened;

            MetadataReader reader;
            if (!MetadataReader::TryCreate(pe, reader, error))
            {
                continue;
            }
            ++parsed;

            // 把每张表的前若干行、每一列都读一遍：列宽算错会立刻越界
            for (UInt8 kindIndex = 0; kindIndex < static_cast<UInt8>(TableKind::Count); ++kindIndex)
            {
                const TableKind kind = static_cast<TableKind>(kindIndex);
                const UInt32 rows = reader.RowCount(kind);
                const UInt32 limit = rows < 16 ? rows : 16;
                const TableDef& def = TableDefs[kindIndex];
                for (UInt32 row = 1; row <= limit; ++row)
                {
                    for (UInt8 column = 0; column < def.Count; ++column)
                    {
                        (void)reader.Cell(kind, row, column);
                    }
                }
                // 越界行必须返回 0 而不是崩
                (void)reader.Cell(kind, rows + 1, 0);
            }

            // 堆读取：拿索引 0 与一个远超堆大小的索引，都不得越界
            (void)reader.GetString(0);
            (void)reader.GetString(0xFFFFFFF0u);
            (void)reader.GetBlob(0);
            (void)reader.GetBlob(0xFFFFFFF0u);
            Byte guid[16] = {};
            (void)reader.TryGetGuid(0xFFFFFFF0u, guid);
            (void)reader.Version().Length();

            // 程序集视图：类型全名、成员区间、接口/属性/事件映射都在畸形输入上跑一遍。
            // 它会把 TypeDef 整张表展开成对象，代价远高于前两层，所以每 100 次迭代
            // 只做一次——压测要的是"不崩"，不是覆盖率。
            if ((step % 100) != 0)
            {
                continue;
            }
            MetadataAssembly assembly;
            if (MetadataAssembly::TryOpen(pe, assembly, error))
            {
                ++assemblies;
                const SizeType typeLimit = assembly.TypeCount() < 32 ? assembly.TypeCount() : 32;
                for (SizeType typeIndex = 0; typeIndex < typeLimit; ++typeIndex)
                {
                    const TypeLayout& type = assembly.TypeAt(typeIndex);
                    (void)type.FullName.Length();
                    (void)assembly.MethodNames(typeIndex).Count();
                    (void)assembly.FieldNames(typeIndex).Count();
                    (void)assembly.PropertyNames(typeIndex).Count();
                    (void)assembly.EventNames(typeIndex).Count();
                    (void)assembly.InterfaceNames(typeIndex).Count();
                    (void)assembly.NestedTypeNames(typeIndex).Count();
                    // 每个类型最多探 64 个方法：畸形数据里 LastMethod 可能是天文数字，
                    // 而 TryGetPInvoke 每次都要扫一遍 ImplMap
                    for (UInt32 row = type.FirstMethod;
                         row <= type.LastMethod && row <= reader.RowCount(TableKind::MethodDef) &&
                         row - type.FirstMethod < 64; ++row)
                    {
                        String target;
                        (void)assembly.TryGetPInvoke(row, target);
                    }
                }
                SizeType probe = 0;
                (void)assembly.TryFindType(StringView("No.Such.Type"), probe);
            }
        }

        Expect(opened > 0, "mutated images sometimes parse as PE", static_cast<int>(opened));
        Expect(parsed > 0, "mutated images sometimes yield metadata", static_cast<int>(parsed));
        Expect(assemblies > 0, "mutated images sometimes yield an assembly view",
               static_cast<int>(assemblies));
    }

}  // namespace

int main()
{
    std::mt19937_64 rng(20261106ull);
    StressHashing(rng);
    StressEncoding(rng);
    StressExpected(rng);
    StressRandomAccess(rng);
    StressToml(rng);
    StressMatrix(rng);
    StressNumerical(rng);
    StressStatistics(rng);
    StressNumberFormat(rng);
    StressTimeFormat(rng);
    StressTimeSpanFormat(rng);
    StressDateTimeParse(rng);
    StressSetOperations(rng);
    StressMetadata(rng);

    std::printf("checks: %lld, failures: %d\n", g_checks, g_failures);
    if (g_failures != 0) { return 1; }
    std::printf("NEW MODULES STRESS TEST PASSED\n");
    return 0;
}
