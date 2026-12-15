// ============================================================================
//  第 350 批：DHCPv4 / Varint-G8IU / 最小平均环（3 文件 / 10 能力）
//  oracle：DHCP 用手工 BOOTP 头与选项 TLV；Varint-G8IU 用手算控制字；
//  最小平均环与小图所有简单环暴力对拍。
// ============================================================================
#include "../ASL/Net/DhcpPacket.h"
#include "../ASL/Compression/VarintG8iu.h"
#include "../ASL/Algorithms/MinimumMeanCycle.h"

#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <vector>

namespace
{
    /// <summary>小图所有简单环的最小平均值（起点取环中最小顶点）。</summary>
    double BruteMinMean350(const std::vector<std::vector<double>>& weight,
                           ASL::SizeType current,
                           ASL::SizeType origin,
                           std::vector<ASL::UInt8>& visited,
                           double cost,
                           ASL::SizeType depth,
                           double& best)
    {
        const ASL::SizeType vertices = weight.size();
        for (ASL::SizeType next = 0; next < vertices; ++next)
        {
            if (!std::isfinite(weight[current][next]))
            {
                continue;
            }
            if (next == origin)
            {
                const double mean =
                    (cost + weight[current][next])
                    / static_cast<double>(depth + 1);
                if (mean < best)
                {
                    best = mean;
                }
                continue;
            }
            if (next > origin && visited[next] == 0)
            {
                visited[next] = 1;
                BruteMinMean350(weight, next, origin, visited,
                                cost + weight[current][next], depth + 1, best);
                visited[next] = 0;
            }
        }
        return best;
    }

    /// <summary>对每个可能的最小顶点启动枚举。</summary>
    double BruteMinMeanAll350(const std::vector<std::vector<double>>& weight)
    {
        const ASL::SizeType vertices = weight.size();
        double best = std::numeric_limits<double>::infinity();
        for (ASL::SizeType start = 0; start < vertices; ++start)
        {
            std::vector<ASL::UInt8> visited(vertices, 0);
            visited[start] = 1;
            BruteMinMean350(weight, start, start, visited, 0.0, 0, best);
        }
        return best;
    }
}

static void TestRound350()
{
    using ASL::SizeType;
    using ASL::Net::DhcpCodec;
    using ASL::Net::DhcpMessageType;
    using ASL::Net::DhcpOption;
    using ASL::Net::DhcpPacket;
    using ASL::Compression::VarintG8iu;
    using ASL::Algorithms::MinimumMeanCycle;
    using ASL::Algorithms::MinimumMeanCycleResult;

    CHECK_SECTION("本体350 / DHCP 手工 DISCOVER");
    {
        std::vector<UInt8> bytes(240, 0);
        bytes[0] = 1;  // BOOTREQUEST
        bytes[1] = 1;  // Ethernet
        bytes[2] = 6;  // hlen
        bytes[3] = 0;
        bytes[4] = 0x39;
        bytes[5] = 0x03;
        bytes[6] = 0xF3;
        bytes[7] = 0x26;
        bytes[9] = 0;  // secs
        bytes[10] = 0x80;
        bytes[11] = 0x00;
        for (SizeType index = 0; index < 6; ++index)
        {
            bytes[28 + index] = static_cast<UInt8>(index + 1);
        }
        bytes[236] = 0x63;
        bytes[237] = 0x82;
        bytes[238] = 0x53;
        bytes[239] = 0x63;
        const UInt8 options[] = {53, 1, 1, 55, 3, 1, 3, 6, 255};
        bytes.insert(bytes.end(), options, options + sizeof(options));

        DhcpPacket packet;
        CHECK(DhcpCodec::Parse(bytes.data(), bytes.size(), packet));
        CHECK(packet.Op == 1);
        CHECK(packet.HardwareType == 1 && packet.HardwareLength == 6);
        CHECK(packet.TransactionId == 0x3903F326u);
        CHECK(packet.Flags == 0x8000);
        CHECK(packet.ClientHardware[0] == 1 && packet.ClientHardware[5] == 6);
        CHECK(packet.ServerName.empty() && packet.BootFile.empty());
        CHECK(packet.Options.size() == 2);

        DhcpMessageType type = DhcpMessageType::Inform;
        CHECK(DhcpCodec::FindMessageType(packet, type));
        CHECK(type == DhcpMessageType::Discover);
        const DhcpOption* option = nullptr;
        CHECK(DhcpCodec::FindOption(packet, 55, option));
        CHECK(option->Value.size() == 3);
        CHECK(option->Value[0] == 1 && option->Value[2] == 6);
        CHECK(!DhcpCodec::FindOption(packet, 54, option));
    }

    CHECK_SECTION("本体350 / DHCP 编码与往返");
    {
        DhcpPacket offer;
        offer.Op = 2;
        offer.TransactionId = 0x11223344u;
        offer.Seconds = 3;
        offer.Flags = 0x8000;
        offer.YourAddress = {192, 168, 1, 10};
        offer.ServerAddress = {192, 168, 1, 1};
        offer.ClientHardware[0] = 0xAA;
        offer.ClientHardware[5] = 0xBB;
        offer.ServerName = "dhcp";
        offer.BootFile = "pxelinux.0";
        CHECK(DhcpCodec::AddOption(offer, 53, {2}));
        CHECK(DhcpCodec::AddAddress(offer, 54, {192, 168, 1, 1}));
        CHECK(DhcpCodec::AddOption(offer, 51, {0, 0, 0x0E, 0x10}));
        std::vector<UInt8> bytes;
        CHECK(DhcpCodec::Write(offer, bytes));
        CHECK(bytes.size() == 240 + 3 + 6 + 6 + 1);
        CHECK(bytes[236] == 0x63 && bytes[239] == 0x63);

        DhcpPacket parsed;
        CHECK(DhcpCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Op == 2);
        CHECK(parsed.TransactionId == 0x11223344u);
        CHECK(parsed.Seconds == 3 && parsed.Flags == 0x8000);
        CHECK(parsed.YourAddress[3] == 10);
        CHECK(parsed.ServerAddress[2] == 1);
        CHECK(parsed.ClientHardware[0] == 0xAA);
        CHECK(parsed.ServerName == "dhcp");
        CHECK(parsed.BootFile == "pxelinux.0");
        CHECK(parsed.Options.size() == 3);
        DhcpMessageType type = DhcpMessageType::Request;
        CHECK(DhcpCodec::FindMessageType(parsed, type));
        CHECK(type == DhcpMessageType::Offer);

        // 空选项值与 255 字节值
        DhcpPacket edge;
        edge.Op = 1;
        CHECK(DhcpCodec::AddOption(edge, 12, {}));
        CHECK(DhcpCodec::AddOption(edge, 43, std::vector<UInt8>(255, 0x5A)));
        CHECK(DhcpCodec::Write(edge, bytes));
        CHECK(DhcpCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Options.size() == 2);
        CHECK(parsed.Options[0].Value.empty());
        CHECK(parsed.Options[1].Value.size() == 255);
        CHECK(!DhcpCodec::AddOption(edge, 12, std::vector<UInt8>(256, 0)));

        // 过长与非法字段
        DhcpPacket tooLarge;
        tooLarge.Op = 1;
        for (int index = 0; index < 17; ++index)
        {
            CHECK(DhcpCodec::AddOption(tooLarge, 43,
                                       std::vector<UInt8>(255, index)));
        }
        CHECK(!DhcpCodec::Write(tooLarge, bytes));
        DhcpPacket longName;
        longName.Op = 1;
        longName.ServerName.assign(64, 'a');
        CHECK(!DhcpCodec::Write(longName, bytes));
        longName.ServerName.assign(63, 'a');
        CHECK(DhcpCodec::Write(longName, bytes));
        DhcpPacket badOp;
        badOp.Op = 0;
        CHECK(!DhcpCodec::Write(badOp, bytes));
        CHECK(!DhcpCodec::AddOption(badOp, 0, {}));
        CHECK(!DhcpCodec::AddOption(badOp, 255, {}));
    }

    CHECK_SECTION("本体350 / DHCP 非法报文");
    {
        std::vector<UInt8> base(240, 0);
        base[0] = 1;
        base[1] = 1;
        base[2] = 6;
        base[236] = 0x63;
        base[237] = 0x82;
        base[238] = 0x53;
        base[239] = 0x63;
        DhcpPacket packet;
        CHECK(!DhcpCodec::Parse(nullptr, 240, packet));
        CHECK(!DhcpCodec::Parse(base.data(), 239, packet));
        CHECK(!DhcpCodec::Parse(base.data(), base.size(), packet));  // 缺 END
        std::vector<UInt8> endOnly = base;
        endOnly.push_back(255);
        CHECK(DhcpCodec::Parse(endOnly.data(), endOnly.size(), packet));

        std::vector<UInt8> badOp = endOnly;
        badOp[0] = 0;
        CHECK(!DhcpCodec::Parse(badOp.data(), badOp.size(), packet));
        badOp[0] = 3;
        CHECK(!DhcpCodec::Parse(badOp.data(), badOp.size(), packet));
        std::vector<UInt8> badHlen = endOnly;
        badHlen[2] = 17;
        CHECK(!DhcpCodec::Parse(badHlen.data(), badHlen.size(), packet));
        std::vector<UInt8> badCookie = endOnly;
        badCookie[236] = 0;
        CHECK(!DhcpCodec::Parse(badCookie.data(), badCookie.size(), packet));
        std::vector<UInt8> badLength = endOnly;
        badLength.push_back(53);
        badLength.push_back(5);
        badLength.push_back(1);
        CHECK(!DhcpCodec::Parse(badLength.data(), badLength.size(), packet));
        std::vector<UInt8> trailing = endOnly;
        trailing.push_back(1);
        CHECK(!DhcpCodec::Parse(trailing.data(), trailing.size(), packet));
        std::vector<UInt8> padded = endOnly;
        padded.push_back(0);
        padded.push_back(0);
        CHECK(DhcpCodec::Parse(padded.data(), padded.size(), packet));
        std::vector<UInt8> leadingPad = endOnly;
        leadingPad.insert(leadingPad.begin() + 240, {0, 0});
        CHECK(DhcpCodec::Parse(leadingPad.data(), leadingPad.size(), packet));
    }

    CHECK_SECTION("本体350 / Varint-G8IU 位模式");
    {
        std::vector<UInt32> values;
        std::vector<UInt8> bytes;
        CHECK(VarintG8iu::Encode(values, bytes));
        CHECK(bytes.empty());

        values = {0};
        CHECK(VarintG8iu::Encode(values, bytes));
        CHECK(bytes.size() == 3);
        CHECK(bytes[0] == 0x00 && bytes[1] == 0x00 && bytes[2] == 0x00);

        values = {127};
        CHECK(VarintG8iu::Encode(values, bytes));
        CHECK(bytes.size() == 3);
        CHECK(bytes[0] == 0x00 && bytes[1] == 0x00 && bytes[2] == 0x7F);

        values = {128};
        CHECK(VarintG8iu::Encode(values, bytes));
        CHECK(bytes.size() == 4);
        CHECK(bytes[0] == 0x01 && bytes[1] == 0x00);
        CHECK(bytes[2] == 0x80 && bytes[3] == 0x01);

        values = {VarintG8iu::MaximumValue};
        CHECK(VarintG8iu::Encode(values, bytes));
        CHECK(bytes.size() == 6);
        CHECK(bytes[0] == 0x03 && bytes[1] == 0x00);
        CHECK(bytes[2] == 0xFF && bytes[3] == 0xFF && bytes[4] == 0xFF);
        CHECK(bytes[5] == 0x7F);

        values = {1, 2, 3, 4, 5, 6, 7, 8};
        CHECK(VarintG8iu::Encode(values, bytes));
        CHECK(bytes.size() == 10);
        CHECK(bytes[0] == 0x00 && bytes[1] == 0x00);

        values = {0, 1, 2, 3, 4, 5, 6, 7, 8};
        CHECK(VarintG8iu::Encode(values, bytes));
        CHECK(bytes.size() == 13);
        CHECK(bytes[10] == 0x00 && bytes[11] == 0x00 && bytes[12] == 8);

        values = {static_cast<UInt32>(1) << 28};
        CHECK(!VarintG8iu::Encode(values, bytes));
        CHECK(bytes.empty());
    }

    CHECK_SECTION("本体350 / Varint-G8IU 往返与截断");
    {
        UInt32 state = 0x35003500u;
        auto next = [&state]() {
            state = state * 1664525u + 1013904223u;
            return state;
        };
        for (int round = 0; round < 200; ++round)
        {
            const SizeType count = next() % 100u;
            std::vector<UInt32> values(count);
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt32 mode = next() % 4u;
                UInt32 value = next();
                if (mode == 0)
                {
                    value &= 0x7F;
                }
                else if (mode == 1)
                {
                    value &= 0x3FFF;
                }
                else if (mode == 2)
                {
                    value &= 0x1FFFFF;
                }
                else
                {
                    value &= VarintG8iu::MaximumValue;
                }
                values[index] = value;
            }
            std::vector<UInt8> bytes;
            CHECK(VarintG8iu::Encode(values, bytes));
            std::vector<UInt32> decoded;
            CHECK(VarintG8iu::Decode(bytes, values.size(), decoded));
            CHECK(decoded == values);
        }

        const std::vector<UInt8> empty;
        std::vector<UInt32> decoded;
        CHECK(VarintG8iu::Decode(empty, 0, decoded));
        CHECK(!VarintG8iu::Decode(empty, 1, decoded));

        // 控制说 1 字节，但字节带续位
        const std::vector<UInt8> continued = {0x00, 0x00, 0x80};
        CHECK(!VarintG8iu::Decode(continued, 1, decoded));
        // 控制说 2 字节，却只有 1 字节数据
        const std::vector<UInt8> truncated = {0x01, 0x00, 0x80};
        CHECK(!VarintG8iu::Decode(truncated, 1, decoded));
        // 2 字节的最后一字节仍带续位
        const std::vector<UInt8> unterminated = {0x01, 0x00, 0x80, 0x80};
        CHECK(!VarintG8iu::Decode(unterminated, 1, decoded));
        // 多余字节
        const std::vector<UInt8> extra = {0x00, 0x00, 0x01, 0x00};
        CHECK(!VarintG8iu::Decode(extra, 1, decoded));
        // 期望值少于编码值
        const std::vector<UInt8> two = {0x00, 0x00, 0x01, 0x02};
        CHECK(!VarintG8iu::Decode(two, 1, decoded));
        // 期望值多于编码值
        CHECK(!VarintG8iu::Decode(two, 3, decoded));
    }

    CHECK_SECTION("本体350 / 最小平均环手工用例");
    {
        const double infinity = std::numeric_limits<double>::infinity();
        const std::vector<std::vector<double>> twoCycle = {
            {infinity, 1.0},
            {3.0, infinity}};
        MinimumMeanCycleResult result;
        CHECK(MinimumMeanCycle::Solve(twoCycle, result));
        CHECK(result.HasCycle);
        CHECK(std::fabs(result.Mean - 2.0) < 1e-12);

        const std::vector<std::vector<double>> triangle = {
            {infinity, 2.0, infinity},
            {infinity, infinity, 2.0},
            {2.0, infinity, infinity}};
        CHECK(MinimumMeanCycle::Solve(triangle, result));
        CHECK(std::fabs(result.Mean - 2.0) < 1e-12);

        const std::vector<std::vector<double>> negative = {
            {infinity, -2.0},
            {-1.0, infinity}};
        CHECK(MinimumMeanCycle::Solve(negative, result));
        CHECK(std::fabs(result.Mean + 1.5) < 1e-12);

        const std::vector<std::vector<double>> selfLoop = {
            {-3.0, infinity},
            {infinity, 10.0}};
        CHECK(MinimumMeanCycle::Solve(selfLoop, result));
        CHECK(std::fabs(result.Mean + 3.0) < 1e-12);

        const std::vector<std::vector<double>> dag = {
            {infinity, 1.0, infinity},
            {infinity, infinity, 1.0},
            {infinity, infinity, infinity}};
        CHECK(MinimumMeanCycle::Solve(dag, result));
        CHECK(!result.HasCycle);

        const std::vector<std::vector<double>> mixed = {
            {infinity, 1.0, 5.0},
            {1.0, infinity, 0.0},
            {5.0, 0.0, infinity}};
        CHECK(MinimumMeanCycle::Solve(mixed, result));
        CHECK(result.HasCycle);
        CHECK(std::fabs(result.Mean) < 1e-12);

        // 非法输入
        const std::vector<std::vector<double>> empty;
        CHECK(!MinimumMeanCycle::Solve(empty, result));
        const std::vector<std::vector<double>> ragged = {{0.0, 1.0}};
        CHECK(!MinimumMeanCycle::Solve(ragged, result));
        const std::vector<std::vector<double>> nan = {
            {std::numeric_limits<double>::quiet_NaN(), 1.0},
            {1.0, 0.0}};
        CHECK(!MinimumMeanCycle::Solve(nan, result));
        const std::vector<std::vector<double>> negInf = {
            {-std::numeric_limits<double>::infinity()}};
        CHECK(!MinimumMeanCycle::Solve(negInf, result));
        std::vector<std::vector<double>> huge(
            MinimumMeanCycle::MaximumVertices + 1,
            std::vector<double>(MinimumMeanCycle::MaximumVertices + 1,
                                infinity));
        CHECK(!MinimumMeanCycle::Solve(huge, result));
    }

    CHECK_SECTION("本体350 / 最小平均环暴力对拍");
    {
        UInt32 state = 0x35013501u;
        auto next = [&state]() {
            state = state * 1664525u + 1013904223u;
            return state;
        };
        const double infinity = std::numeric_limits<double>::infinity();
        for (int round = 0; round < 30; ++round)
        {
            const SizeType vertices = 5;
            std::vector<std::vector<double>> weight(
                vertices, std::vector<double>(vertices, infinity));
            for (SizeType row = 0; row < vertices; ++row)
            {
                for (SizeType column = 0; column < vertices; ++column)
                {
                    if (next() % 10u < 3u)
                    {
                        continue;
                    }
                    weight[row][column] =
                        static_cast<double>(next() % 26u) - 5.0;
                }
            }
            MinimumMeanCycleResult result;
            CHECK(MinimumMeanCycle::Solve(weight, result));
            const double brute = BruteMinMeanAll350(weight);
            if (std::isfinite(brute))
            {
                CHECK(result.HasCycle);
                CHECK(std::fabs(result.Mean - brute)
                      <= 1e-9 * (1.0 + std::fabs(brute)));
            }
            else
            {
                CHECK(!result.HasCycle);
            }
        }
    }
}
