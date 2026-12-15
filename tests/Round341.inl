// ============================================================================
//  第 341 批：Golomb-Rice / PROXY protocol / 中位数流（3 文件 / 11 能力）
//  oracle：Rice 位串手工向量与随机往返；PROXY 文本/二进制手工向量；
//  中位数流与 std::sort 结果逐次对拍。
// ============================================================================
#include "../ASL/Compression/GolombRice.h"
#include "../ASL/Net/ProxyProtocol.h"
#include "../ASL/Algorithms/MedianStream.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器。</summary>
    struct Lcg341 final
    {
        UInt32 State = 0x34113411u;

        UInt32 Next() noexcept
        {
            State = State * 1664525u + 1013904223u;
            return State;
        }

        int NextInt(int limit) noexcept
        {
            return static_cast<int>(Next() % static_cast<UInt32>(limit));
        }
    };

    /// <summary>构造字节向量。</summary>
    std::vector<UInt8> Bytes341(std::initializer_list<int> values)
    {
        std::vector<UInt8> bytes;
        bytes.reserve(values.size());
        for (const int value : values)
        {
            bytes.push_back(static_cast<UInt8>(value));
        }
        return bytes;
    }

    /// <summary>字节向量转字符串。</summary>
    std::string Text341(const std::vector<UInt8>& bytes)
    {
        return std::string(reinterpret_cast<const char*>(bytes.data()),
                           bytes.size());
    }
}  // namespace

void TestRound341()
{
    using namespace ::ASL;
    using namespace ::ASL::Compression;
    using namespace ::ASL::Net;
    using namespace ::ASL::Algorithms;

    CHECK_SECTION("本体341 / Golomb-Rice 位串与往返");
    {
        std::vector<UInt8> bytes;
        SizeType bits = 0;
        const std::vector<UInt64> low = {0, 1, 2};
        CHECK(GolombRice::Encode(low, 0, bytes, &bits));
        CHECK(bits == 6);
        CHECK(bytes == Bytes341({0x58}));
        std::vector<UInt64> decoded;
        SizeType consumed = 0;
        CHECK(GolombRice::Decode(bytes, low.size(), 0, decoded, &consumed));
        CHECK(decoded == low);
        CHECK(consumed == 6);

        const std::vector<UInt64> single = {5};
        CHECK(GolombRice::Encode(single, 2, bytes, &bits));
        CHECK(bits == 4);
        CHECK(bytes == Bytes341({0x90}));
        CHECK(GolombRice::Decode(bytes, 1, 2, decoded));
        CHECK(decoded == single);

        CHECK(GolombRice::Encode({}, 3, bytes, &bits));
        CHECK(bytes.empty() && bits == 0);
        CHECK(GolombRice::Decode(std::vector<UInt8>{}, 0, 3, decoded));
        CHECK(decoded.empty());

        Lcg341 random;
        for (UInt8 k = 0; k <= 8; ++k)
        {
            for (int round = 0; round < 10; ++round)
            {
                const SizeType count =
                    static_cast<SizeType>(random.NextInt(40));
                std::vector<UInt64> values;
                values.reserve(count);
                SizeType expectedBits = 0;
                for (SizeType index = 0; index < count; ++index)
                {
                    UInt64 value = static_cast<UInt64>(random.Next());
                    if (k > 0)
                    {
                        value &= (1ull << (k + 5)) - 1ull;
                    }
                    else
                    {
                        value &= 0xFFull;
                    }
                    values.push_back(value);
                    expectedBits += GolombRice::BitLength(value, k);
                }
                CHECK(GolombRice::Encode(values, k, bytes, &bits));
                CHECK(bits == expectedBits);
                CHECK(GolombRice::Decode(bytes, count, k, decoded, &consumed));
                CHECK(decoded == values);
                CHECK(consumed == expectedBits);
            }
        }

        CHECK(GolombRice::ZigZagEncode(0) == 0);
        CHECK(GolombRice::ZigZagEncode(-1) == 1);
        CHECK(GolombRice::ZigZagEncode(1) == 2);
        CHECK(GolombRice::ZigZagDecode(1) == -1);
        CHECK(GolombRice::ZigZagDecode(2) == 1);

        const std::vector<UInt8> truncated = Bytes341({0x80});
        CHECK(!GolombRice::Decode(truncated, 9, 0, decoded));
        CHECK(!GolombRice::Encode({1}, 64, bytes));
        const std::vector<UInt8> allOnes = Bytes341({0xFF, 0xFF, 0xFF});
        CHECK(!GolombRice::Decode(allOnes, 1, 0, decoded));
    }

    CHECK_SECTION("本体341 / PROXY v1");
    {
        ProxyHeader header;
        header.Command = ProxyCommand::Proxy;
        header.Family = ProxyFamily::Tcp4;
        header.Address.Source = {192, 168, 0, 1};
        header.Address.Destination = {192, 168, 0, 11};
        header.Address.SourcePort = 56324;
        header.Address.DestinationPort = 443;
        const std::vector<UInt8> line = ProxyProtocol::BuildV1(header);
        CHECK(Text341(line)
              == "PROXY TCP4 192.168.0.1 192.168.0.11 56324 443\r\n");

        ProxyHeader parsed;
        SizeType consumed = 0;
        CHECK(ProxyProtocol::ParseV1(line.data(), line.size(), parsed, consumed));
        CHECK(consumed == line.size());
        CHECK(parsed.Command == ProxyCommand::Proxy);
        CHECK(parsed.Family == ProxyFamily::Tcp4);
        CHECK(parsed.Address.Source[0] == 192 && parsed.Address.Source[3] == 1);
        CHECK(parsed.Address.SourcePort == 56324);
        CHECK(parsed.Address.DestinationPort == 443);

        ProxyHeader local;
        local.Command = ProxyCommand::Local;
        const std::vector<UInt8> unknown = ProxyProtocol::BuildV1(local);
        CHECK(Text341(unknown) == "PROXY UNKNOWN\r\n");
        CHECK(ProxyProtocol::ParseV1(unknown.data(), unknown.size(), parsed,
                                     consumed));
        CHECK(parsed.Command == ProxyCommand::Local);
        CHECK(parsed.Family == ProxyFamily::Unspec);

        ProxyHeader ipv6;
        ipv6.Family = ProxyFamily::Tcp6;
        const UInt8 source6[16] = {0x20, 0x01, 0x0D, 0xB8, 0, 0, 0, 0,
                                   0, 0, 0, 0, 0, 0, 0, 1};
        const UInt8 destination6[16] = {0x20, 0x01, 0x0D, 0xB8, 0, 0, 0, 0,
                                        0, 0, 0, 0, 0, 0, 0, 2};
        std::copy(source6, source6 + 16, ipv6.Address.Source.begin());
        std::copy(destination6, destination6 + 16,
                  ipv6.Address.Destination.begin());
        ipv6.Address.SourcePort = 1234;
        ipv6.Address.DestinationPort = 80;
        const std::vector<UInt8> line6 = ProxyProtocol::BuildV1(ipv6);
        CHECK(ProxyProtocol::ParseV1(line6.data(), line6.size(), parsed,
                                     consumed));
        CHECK(parsed.Family == ProxyFamily::Tcp6);
        CHECK(parsed.Address.Source[15] == 1);
        CHECK(parsed.Address.SourcePort == 1234);
        CHECK(parsed.Address.DestinationPort == 80);

        const std::vector<UInt8> badLine = Bytes341({'P', 'R', 'O', 'X', 'Y'});
        CHECK(!ProxyProtocol::ParseV1(badLine.data(), badLine.size(), parsed,
                                      consumed));
        const std::vector<UInt8> badPort = Bytes341({
            'P', 'R', 'O', 'X', 'Y', ' ', 'T', 'C', 'P', '4', ' ',
            '1', '.', '2', '.', '3', '.', '4', ' ', '5', '.', '6', '.', '7',
            '.', '8', ' ', '7', '0', '0', '0', '0', ' ', '4', '4', '3',
            '\r', '\n'});
        CHECK(!ProxyProtocol::ParseV1(badPort.data(), badPort.size(), parsed,
                                      consumed));
    }

    CHECK_SECTION("本体341 / PROXY v2");
    {
        ProxyHeader header;
        header.Command = ProxyCommand::Proxy;
        header.Family = ProxyFamily::Tcp4;
        header.Address.Source = {10, 0, 0, 1};
        header.Address.Destination = {10, 0, 0, 2};
        header.Address.SourcePort = 12345;
        header.Address.DestinationPort = 443;
        header.Tlvs.push_back(ProxyTlv{0x01, {0x02, 'h', '2'}});
        header.Tlvs.push_back(ProxyTlv{0x02, {'e', 'x', 'a', 'm', 'p', 'l', 'e'}});
        const std::vector<UInt8> bytes = ProxyProtocol::BuildV2(header);
        CHECK(bytes.size() == 16 + 12 + 6 + 10);
        CHECK(ProxyProtocol::HasV2Signature(bytes.data(), bytes.size()));
        CHECK(bytes[12] == 0x21);
        CHECK(bytes[13] == 0x11);
        CHECK(bytes[14] == 0x00);
        CHECK(bytes[15] == 28);

        ProxyHeader parsed;
        SizeType consumed = 0;
        CHECK(ProxyProtocol::ParseV2(bytes.data(), bytes.size(), parsed,
                                     consumed));
        CHECK(consumed == bytes.size());
        CHECK(parsed.Command == ProxyCommand::Proxy);
        CHECK(parsed.Family == ProxyFamily::Tcp4);
        CHECK(parsed.Address.Source[0] == 10 && parsed.Address.Source[3] == 1);
        CHECK(parsed.Address.SourcePort == 12345);
        CHECK(parsed.Address.DestinationPort == 443);
        CHECK(parsed.Tlvs.size() == 2);
        CHECK(parsed.Tlvs[0].Type == 0x01);
        CHECK(parsed.Tlvs[0].Value == Bytes341({0x02, 'h', '2'}));
        CHECK(parsed.Tlvs[1].Value == Bytes341({'e', 'x', 'a', 'm', 'p', 'l', 'e'}));

        ProxyHeader ipv6;
        ipv6.Family = ProxyFamily::Tcp6;
        const UInt8 source6[16] = {0x20, 0x01, 0x0D, 0xB8, 0, 0, 0, 0,
                                   0, 0, 0, 0, 0, 0, 0, 1};
        std::copy(source6, source6 + 16, ipv6.Address.Source.begin());
        std::copy(source6, source6 + 16, ipv6.Address.Destination.begin());
        ipv6.Address.SourcePort = 1;
        ipv6.Address.DestinationPort = 2;
        const std::vector<UInt8> bytes6 = ProxyProtocol::BuildV2(ipv6);
        CHECK(bytes6.size() == 16 + 36);
        CHECK(ProxyProtocol::ParseV2(bytes6.data(), bytes6.size(), parsed,
                                     consumed));
        CHECK(parsed.Family == ProxyFamily::Tcp6);
        CHECK(parsed.Address.Source[15] == 1);
        CHECK(parsed.Address.DestinationPort == 2);

        ProxyHeader unixHeader;
        unixHeader.Family = ProxyFamily::Unix;
        unixHeader.Address.SourcePath = "/tmp/source.sock";
        unixHeader.Address.DestinationPath = "/tmp/dest.sock";
        const std::vector<UInt8> unixBytes = ProxyProtocol::BuildV2(unixHeader);
        CHECK(unixBytes.size() == 16 + 216);
        CHECK(ProxyProtocol::ParseV2(unixBytes.data(), unixBytes.size(), parsed,
                                     consumed));
        CHECK(parsed.Family == ProxyFamily::Unix);
        CHECK(parsed.Address.SourcePath == "/tmp/source.sock");
        CHECK(parsed.Address.DestinationPath == "/tmp/dest.sock");

        ProxyHeader local;
        local.Command = ProxyCommand::Local;
        local.Family = ProxyFamily::Unspec;
        const std::vector<UInt8> localBytes = ProxyProtocol::BuildV2(local);
        CHECK(localBytes.size() == 16);
        CHECK(localBytes[12] == 0x20);
        CHECK(ProxyProtocol::ParseV2(localBytes.data(), localBytes.size(),
                                     parsed, consumed));
        CHECK(parsed.Command == ProxyCommand::Local);
        CHECK(parsed.Family == ProxyFamily::Unspec);

        std::vector<UInt8> badSignature = bytes;
        badSignature[0] = 0;
        CHECK(!ProxyProtocol::ParseV2(badSignature.data(), badSignature.size(),
                                      parsed, consumed));
        std::vector<UInt8> badVersion = bytes;
        badVersion[12] = 0x11;
        CHECK(!ProxyProtocol::ParseV2(badVersion.data(), badVersion.size(),
                                      parsed, consumed));
        std::vector<UInt8> badCommand = bytes;
        badCommand[12] = 0x22;
        CHECK(!ProxyProtocol::ParseV2(badCommand.data(), badCommand.size(),
                                      parsed, consumed));
        std::vector<UInt8> badLength = bytes;
        badLength.pop_back();
        CHECK(!ProxyProtocol::ParseV2(badLength.data(), badLength.size(),
                                      parsed, consumed));
        std::vector<UInt8> badTlv = bytes;
        badTlv[35] = 0x7F;  // 第二个 TLV 长度字段高位
        CHECK(!ProxyProtocol::ParseV2(badTlv.data(), badTlv.size(), parsed,
                                      consumed));
        CHECK(!ProxyProtocol::HasV2Signature(badSignature.data(),
                                             badSignature.size()));
    }

    CHECK_SECTION("本体341 / 中位数流基础");
    {
        MedianStream stream;
        Float64 median = 0.0;
        CHECK(!stream.Median(median));
        CHECK(stream.Empty());
        CHECK(!stream.Remove(1));

        stream.Add(5);
        CHECK(stream.Median(median) && median == 5.0);
        stream.Add(1);
        CHECK(stream.Median(median) && median == 3.0);
        stream.Add(9);
        CHECK(stream.Median(median) && median == 5.0);
        stream.Add(3);
        CHECK(stream.Median(median) && median == 4.0);
        stream.Add(7);
        CHECK(stream.Median(median) && median == 5.0);
        CHECK(stream.Size() == 5);

        CHECK(stream.Remove(9));
        CHECK(stream.Median(median) && median == 4.0);
        CHECK(!stream.Remove(9));
        CHECK(stream.Remove(1));
        CHECK(stream.Median(median) && median == 5.0);

        stream.Clear();
        CHECK(stream.Empty());
        CHECK(!stream.Median(median));

        MedianStream duplicates;
        duplicates.Add(2);
        duplicates.Add(2);
        duplicates.Add(2);
        CHECK(duplicates.Median(median) && median == 2.0);
        CHECK(duplicates.Remove(2));
        CHECK(duplicates.Size() == 2);
        CHECK(duplicates.Median(median) && median == 2.0);
        CHECK(duplicates.Remove(2));
        CHECK(duplicates.Remove(2));
        CHECK(duplicates.Empty());
        CHECK(!duplicates.Remove(2));

        MedianStream extremes;
        extremes.Add(-9000000000000000000ll);
        extremes.Add(9000000000000000000ll);
        CHECK(extremes.Median(median) && std::fabs(median) < 1.0);
    }

    CHECK_SECTION("本体341 / 中位数流随机对拍");
    {
        Lcg341 random;
        MedianStream stream;
        std::vector<Int64> model;
        for (int operation = 0; operation < 5000; ++operation)
        {
            const bool add = model.empty() || (random.Next() % 2) == 0;
            if (add)
            {
                const Int64 value =
                    static_cast<Int64>(random.NextInt(2001) - 1000);
                stream.Add(value);
                model.push_back(value);
            }
            else
            {
                const SizeType index = static_cast<SizeType>(
                    random.NextInt(static_cast<int>(model.size())));
                const Int64 value = model[index];
                CHECK(stream.Remove(value));
                model.erase(model.begin() + static_cast<std::ptrdiff_t>(index));
            }
            CHECK(stream.Size() == model.size());
            if (!model.empty())
            {
                std::vector<Int64> sorted = model;
                std::sort(sorted.begin(), sorted.end());
                Float64 expected = 0.0;
                if (sorted.size() % 2 == 1)
                {
                    expected = static_cast<Float64>(
                        sorted[sorted.size() / 2]);
                }
                else
                {
                    expected = 0.5
                               * (static_cast<Float64>(
                                      sorted[sorted.size() / 2 - 1])
                                  + static_cast<Float64>(
                                      sorted[sorted.size() / 2]));
                }
                Float64 actual = 0.0;
                CHECK(stream.Median(actual));
                CHECK(actual == expected);
            }
        }

        // 滑窗：保留最近 10 个。
        MedianStream window;
        std::vector<Int64> windowModel;
        for (int index = 0; index < 200; ++index)
        {
            const Int64 value =
                static_cast<Int64>(random.NextInt(1000));
            window.Add(value);
            windowModel.push_back(value);
            if (windowModel.size() > 10)
            {
                CHECK(window.Remove(windowModel.front()));
                windowModel.erase(windowModel.begin());
            }
            std::vector<Int64> sorted = windowModel;
            std::sort(sorted.begin(), sorted.end());
            Float64 expected = 0.0;
            if (sorted.size() % 2 == 1)
            {
                expected = static_cast<Float64>(sorted[sorted.size() / 2]);
            }
            else
            {
                expected = 0.5 * (static_cast<Float64>(sorted[sorted.size() / 2 - 1])
                                  + static_cast<Float64>(sorted[sorted.size() / 2]));
            }
            Float64 actual = 0.0;
            CHECK(window.Median(actual));
            CHECK(actual == expected);
        }
    }
}
