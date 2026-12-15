// ============================================================================
//  第 364 批：头文件合并 + 整数编码优化
//  1) Compression 七个编码器合并为 IntegerCodecs.h（原文件为转发头）；
//  2) Text 四个进制编码器合并为 BaseEncoding.h（反查表编译期化）；
//  3) Gamma 批量 API、EliasFano 真位压缩与 O(1) At、RLE memset 解码。
// ============================================================================
#include "../ASL/Compression/IntegerCodecs.h"
#include "../ASL/Text/BaseEncoding.h"

// 转发头必须仍可用（既有 include 路径不受影响）
#include "../ASL/Compression/DeltaEncoding.h"
#include "../ASL/Compression/RleEncoding.h"
#include "../ASL/Compression/GammaCoding.h"
#include "../ASL/Compression/GolombRice.h"
#include "../ASL/Compression/EliasFano.h"
#include "../ASL/Compression/Simple8b.h"
#include "../ASL/Compression/StreamVByte.h"
#include "../ASL/Text/Base32Encoding.h"
#include "../ASL/Text/Base58.h"
#include "../ASL/Text/Base85Encoding.h"
#include "../ASL/Text/Base91.h"

void TestRound364()
{
    using namespace ::ASL;

    CHECK_SECTION("本体364 / Gamma 单值与批量");
    {
        using Compression::GammaCoding;
        CHECK(GammaCoding::BitLength(0) == 0);
        CHECK(GammaCoding::BitLength(1) == 1);
        CHECK(GammaCoding::BitLength(2) == 3);
        CHECK(GammaCoding::BitLength(5) == 5);
        CHECK(GammaCoding::Encode(0).empty());

        // 已知码字：gamma(1)=1, gamma(2)=010, gamma(3)=011, gamma(5)=00101
        const auto s1 = GammaCoding::Encode(1);
        CHECK(s1.size() == 1 && s1[0] == 0x80);
        const auto s2 = GammaCoding::Encode(2);
        CHECK(s2.size() == 1 && s2[0] == 0x40);
        const auto s3 = GammaCoding::Encode(3);
        CHECK(s3.size() == 1 && s3[0] == 0x60);
        const auto s5 = GammaCoding::Encode(5);
        CHECK(s5.size() == 1 && s5[0] == 0x28);

        // 单值解码
        for (UInt64 value = 1; value <= 40; ++value)
        {
            const auto stream = GammaCoding::Encode(value);
            SizeType position = 0;
            UInt64 decoded = 0;
            CHECK(GammaCoding::Decode(stream, position, decoded));
            CHECK(decoded == value);
        }

        // 批量：一条流里连续编码，字节数应少于逐值编码（无逐值填充）
        std::vector<UInt64> source;
        SizeType singleBytes = 0;
        for (UInt64 value = 1; value <= 40; ++value)
        {
            source.push_back(value);
            singleBytes += GammaCoding::Encode(value).size();
        }
        std::vector<UInt8> batch;
        SizeType bits = 0;
        CHECK(GammaCoding::EncodeAll(source, batch, &bits) == bits);
        CHECK(bits > 0);
        CHECK(batch.size() <= singleBytes);
        std::vector<UInt64> back;
        SizeType consumed = 0;
        CHECK(GammaCoding::DecodeAll(batch, source.size(), back, &consumed));
        CHECK(back == source);
        CHECK(consumed == bits);

        // 批量边界
        std::vector<UInt64> empty;
        std::vector<UInt8> emptyStream;
        CHECK(GammaCoding::EncodeAll(empty, emptyStream) == 0);
        CHECK(emptyStream.empty());
        CHECK(GammaCoding::DecodeAll(emptyStream, 0, back));
        CHECK(back.empty());
        CHECK(!GammaCoding::DecodeAll(emptyStream, 1, back));
    }

    CHECK_SECTION("本体364 / GolombRice 往返与 k=0");
    {
        using Compression::GolombRice;
        std::vector<UInt64> values;
        for (UInt32 i = 0; i < 300; ++i) { values.push_back((i * 37u) % 1000u); }
        std::vector<UInt8> bytes;
        SizeType bits = 0;
        CHECK(GolombRice::Encode(values, 6, bytes, &bits));
        std::vector<UInt64> back;
        SizeType consumed = 0;
        CHECK(GolombRice::Decode(bytes, values.size(), 6, back, &consumed));
        CHECK(back == values);
        CHECK(consumed == bits);

        // k = 0：没有余数位，只有一元商 + 分隔 0
        std::vector<UInt64> small{0, 1, 2, 3};
        CHECK(GolombRice::Encode(small, 0, bytes, &bits));
        CHECK(GolombRice::Decode(bytes, small.size(), 0, back, &consumed));
        CHECK(back == small);

        // zigzag 双向
        for (Int64 v = -50; v <= 50; ++v)
        {
            CHECK(GolombRice::ZigZagDecode(GolombRice::ZigZagEncode(v)) == v);
        }
        CHECK(GolombRice::ZigZagEncode(-1) == 1);
        CHECK(GolombRice::ZigZagEncode(0) == 0);
    }

    CHECK_SECTION("本体364 / EliasFano 真位压缩与 O(1) 访问");
    {
        using Compression::EliasFano;
        std::vector<UInt64> values;
        UInt64 cursor = 0;
        for (UInt32 i = 0; i < 2000; ++i)
        {
            cursor += (i % 17u) + 1u;
            values.push_back(cursor);
        }
        EliasFano ef(values.data(), values.size());
        CHECK(ef.Count() == values.size());
        CHECK(ef.Decode() == values);
        for (SizeType i = 0; i < values.size(); ++i)
        {
            CHECK(ef.At(i) == values[i]);
        }
        CHECK(ef.At(values.size()) == 0);   // 越界返回 0

        // BitLength 与理论值一致
        const UInt64 maximum = values.back();
        UInt32 lowBits = 0;
        UInt64 quotient = (maximum + 1) / values.size();
        while (quotient > 1)
        {
            quotient >>= 1;
            ++lowBits;
        }
        const UInt64 expected = (maximum >> lowBits) + values.size()
                                + static_cast<UInt64>(values.size()) * lowBits;
        CHECK(ef.BitLength() == expected);

        // 实际占用应接近理论值（原实现低位每值一个 UInt64，会大出一个量级）
        const SizeType theoreticalBytes = static_cast<SizeType>(ef.BitLength() / 8);
        CHECK(ef.StorageBytes() <= theoreticalBytes + values.size() / 8 + 64);
        CHECK(ef.StorageBytes() < values.size() * sizeof(UInt64));

        // 空构造
        EliasFano empty(nullptr, 0);
        CHECK(empty.Count() == 0);
        CHECK(empty.Decode().empty());
        CHECK(empty.At(0) == 0);
        CHECK(empty.StorageBytes() == 0);
    }

    CHECK_SECTION("本体364 / Simple8b、StreamVByte、RLE、Delta 往返");
    {
        using namespace Compression;
        std::vector<UInt64> values;
        for (UInt32 i = 0; i < 300; ++i) { values.push_back(i % 5u); }
        std::vector<UInt64> words;
        CHECK(Simple8b::Encode(values, words));
        std::vector<UInt64> back;
        CHECK(Simple8b::Decode(words, values.size(), back));
        CHECK(back == values);
        CHECK(!Simple8b::Encode(std::vector<UInt64>{Simple8b::MaximumValue + 1}, words));

        std::vector<UInt32> integers;
        for (UInt32 i = 0; i < 301; ++i) { integers.push_back(i * 65537u); }
        const auto bytes = StreamVByte::Encode(integers);
        CHECK(bytes.size() == StreamVByte::EncodedSize(integers));
        std::vector<UInt32> decoded;
        CHECK(StreamVByte::Decode(bytes, integers.size(), decoded));
        CHECK(decoded == integers);

        std::vector<UInt8> data;
        for (UInt32 i = 0; i < 200; ++i) { data.push_back(static_cast<UInt8>(i / 50)); }
        const auto pairs = RleEncoding::Encode(data);
        CHECK(RleEncoding::Decode(pairs) == data);
        CHECK(RleEncoding::Encode({}).empty());
        CHECK(RleEncoding::Decode({}).empty());

        const std::vector<Int64> series{5, 7, 10, 100, -3};
        CHECK(DeltaEncoding::Decode(DeltaEncoding::Encode(series)) == series);
        CHECK(DeltaEncoding::Encode({}).empty());
    }

    CHECK_SECTION("本体364 / 进制编码已知向量");
    {
        using namespace Text;
        // Base32（RFC 4648）
        const std::vector<UInt8> f{'f'};
        CHECK(Base32Encoding::Encode(f) == String("MY======"));
        const std::vector<UInt8> foobar{'f', 'o', 'o', 'b', 'a', 'r'};
        CHECK(Base32Encoding::Encode(foobar) == String("MZXW6YTBOI======"));
        std::vector<UInt8> back;
        CHECK(Base32Encoding::Decode(StringView("MZXW6YTBOI======"), back));
        CHECK(back == foobar);
        CHECK(Base32Encoding::Decode(StringView("mzxw6ytboi======"), back));  // 小写
        CHECK(back == foobar);
        CHECK(!Base32Encoding::Decode(StringView("!!!!"), back));

        // Base58（比特币字母表）
        const std::vector<UInt8> helloWorld{'h', 'e', 'l', 'l', 'o', ' ', 'w', 'o',
                                            'r', 'l', 'd'};
        CHECK(Base58::Encode(helloWorld) == String("StV1DL6CwTryKyV"));
        CHECK(Base58::Decode(StringView("StV1DL6CwTryKyV"), back));
        CHECK(back == helloWorld);
        CHECK(!Base58::Decode(StringView("0OIl"), back));   // 字母表外字符

        // Base85（Z85）：0x864FD26F -> "Hello"
        const std::vector<UInt8> z85{0x86, 0x4F, 0xD2, 0x6F};
        CHECK(Base85Encoding::Encode(z85) == String("Hello"));
        CHECK(Base85Encoding::Decode(StringView("Hello"), back));
        CHECK(back == z85);
        CHECK(!Base85Encoding::Decode(StringView("abc"), back));   // 长度非 5 倍数

        // Base91 往返
        std::vector<UInt8> payload;
        for (int i = 0; i < 200; ++i) { payload.push_back(static_cast<UInt8>(i * 31)); }
        std::string text;
        CHECK(Base91::Encode(payload, text));
        CHECK(Base91::Decode(text, back));
        CHECK(back == payload);
        CHECK(!Base91::Decode(std::string("A B"), back));
    }

    CHECK_SECTION("本体364 / 合并后的容量与边界");
    {
        using namespace Compression;
        // Gamma 批量：0 值被跳过（gamma 无 0 编码），长度应只按非零计
        std::vector<UInt64> withZero{0, 0, 0};
        std::vector<UInt8> stream;
        SizeType bits = 0;
        CHECK(GammaCoding::EncodeAll(withZero, stream, &bits) == 0);
        CHECK(stream.empty());
        CHECK(bits == 0);

        // RLE 单段长度上限 255，超过要拆段
        std::vector<UInt8> longRun(600, 9);
        const auto pairs = RleEncoding::Encode(longRun);
        CHECK(pairs.size() == 6);   // 255,255,90 三段
        CHECK(RleEncoding::Decode(pairs) == longRun);

        // EliasFano 单元素
        const UInt64 single[1] = {42};
        EliasFano one(single, 1);
        CHECK(one.Count() == 1);
        CHECK(one.At(0) == 42);
        CHECK(one.Decode().size() == 1);
    }
}
