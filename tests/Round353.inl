// ============================================================================
//  第 353 批：SNMP 报文 / 差分约束 / PCX（3 文件 / 10 能力）
//  oracle：SNMP 用 RFC 1157 GetRequest 手工字节；差分约束用随机可行解
//  生成与约束回验；PCX 用手写 1/3 平面与 RLE 转义。
// ============================================================================
#include "../ASL/Net/SnmpMessage.h"
#include "../ASL/Algorithms/DifferenceConstraints.h"
#include "../ASL/Imaging/Pcx.h"

#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace
{
    /// <summary>追加一个短长度 TLV（测试专用）。</summary>
    void AppendTlv353(std::vector<UInt8>& output, UInt8 tag,
                      const std::vector<UInt8>& content)
    {
        output.push_back(tag);
        output.push_back(static_cast<UInt8>(content.size()));
        output.insert(output.end(), content.begin(), content.end());
    }

    /// <summary>构造一个带任意值 TLV 的最小 SNMP 报文。</summary>
    std::vector<UInt8> BuildSnmp353(const std::vector<UInt8>& valueTlv,
                                    UInt8 entryTag = 0x30)
    {
        std::vector<UInt8> entry;
        AppendTlv353(entry, 0x06, {0x2B, 0x06});
        entry.insert(entry.end(), valueTlv.begin(), valueTlv.end());
        std::vector<UInt8> entryTlv;
        AppendTlv353(entryTlv, entryTag, entry);
        std::vector<UInt8> list;
        AppendTlv353(list, 0x30, entryTlv);
        std::vector<UInt8> pdu = {0x02, 0x01, 0x01, 0x02, 0x01, 0x00,
                                  0x02, 0x01, 0x00};
        pdu.insert(pdu.end(), list.begin(), list.end());
        std::vector<UInt8> pduTlv;
        AppendTlv353(pduTlv, 0xA0, pdu);
        std::vector<UInt8> body = {0x02, 0x01, 0x00, 0x04, 0x00};
        body.insert(body.end(), pduTlv.begin(), pduTlv.end());
        std::vector<UInt8> packet;
        AppendTlv353(packet, 0x30, body);
        return packet;
    }

    /// <summary>构造一个 VarBind。</summary>
    ASL::Net::SnmpVarBind MakeVarBind353(std::vector<UInt32> arcs,
                                         ASL::Net::SnmpValue value)
    {
        ASL::Net::SnmpVarBind varBind;
        varBind.Oid.Arcs = std::move(arcs);
        varBind.Value = std::move(value);
        return varBind;
    }

    /// <summary>检查一组值是否满足全部差分约束。</summary>
    bool Satisfies353(const std::vector<double>& values,
                      const std::vector<ASL::Algorithms::DifferenceConstraint>&
                          constraints)
    {
        for (const auto& constraint : constraints)
        {
            const double difference =
                values[constraint.To] - values[constraint.From];
            if (difference > constraint.Bound + 1e-9)
            {
                return false;
            }
        }
        return true;
    }
}

static void TestRound353()
{
    using ASL::SizeType;
    using ASL::Net::SnmpCodec;
    using ASL::Net::SnmpMessage;
    using ASL::Net::SnmpOid;
    using ASL::Net::SnmpPduType;
    using ASL::Net::SnmpValue;
    using ASL::Net::SnmpValueType;
    using ASL::Algorithms::DifferenceConstraint;
    using ASL::Algorithms::DifferenceConstraints;
    using ASL::Algorithms::DifferenceConstraintsResult;
    using ASL::Imaging::PcxCodec;
    using ASL::Imaging::PcxImage;

    CHECK_SECTION("本体353 / SNMP 手工 GetRequest");
    {
        const std::vector<UInt8> packet = {
            0x30, 0x26,
            0x02, 0x01, 0x00,
            0x04, 0x06, 'p', 'u', 'b', 'l', 'i', 'c',
            0xA0, 0x19,
            0x02, 0x01, 0x01,
            0x02, 0x01, 0x00,
            0x02, 0x01, 0x00,
            0x30, 0x0E,
            0x30, 0x0C,
            0x06, 0x08, 0x2B, 0x06, 0x01, 0x02, 0x01, 0x01, 0x01, 0x00,
            0x05, 0x00};
        SnmpMessage message;
        CHECK(SnmpCodec::Parse(packet.data(), packet.size(), message));
        CHECK(message.Version == 0);
        CHECK(message.Community == "public");
        CHECK(message.Pdu == SnmpPduType::GetRequest);
        CHECK(message.RequestId == 1);
        CHECK(message.ErrorStatus == 0 && message.ErrorIndex == 0);
        CHECK(message.VarBinds.size() == 1);
        CHECK(message.VarBinds[0].Oid.Arcs
              == std::vector<UInt32>({1, 3, 6, 1, 2, 1, 1, 1, 0}));
        CHECK(message.VarBinds[0].Value.Type == SnmpValueType::Null);

        std::vector<UInt8> written;
        CHECK(SnmpCodec::Write(message, written));
        CHECK(written == packet);
    }

    CHECK_SECTION("本体353 / SNMP 多种值往返");
    {
        SnmpMessage message;
        message.Version = 1;
        message.Community = "private";
        message.Pdu = SnmpPduType::Response;
        message.RequestId = 12345;
        message.ErrorStatus = 0;
        message.ErrorIndex = 0;
        SnmpValue integer;
        integer.Type = SnmpValueType::Integer;
        integer.Integer = -5;
        SnmpValue text;
        text.Type = SnmpValueType::OctetString;
        text.Bytes = {'a', 'b', 'c'};
        SnmpValue oid;
        oid.Type = SnmpValueType::ObjectIdentifier;
        oid.Oid.Arcs = {1, 3, 6, 1, 4, 1, 9};
        SnmpValue address;
        address.Type = SnmpValueType::IpAddress;
        address.Bytes = {192, 0, 2, 1};
        SnmpValue counter;
        counter.Type = SnmpValueType::Counter32;
        counter.Unsigned = 0xFFFFFFFFull;
        SnmpValue gauge;
        gauge.Type = SnmpValueType::Gauge32;
        gauge.Unsigned = 100;
        SnmpValue ticks;
        ticks.Type = SnmpValueType::TimeTicks;
        ticks.Unsigned = 123456;
        SnmpValue opaque;
        opaque.Type = SnmpValueType::Opaque;
        opaque.Bytes = {0xDE, 0xAD};
        SnmpValue big;
        big.Type = SnmpValueType::Counter64;
        big.Unsigned = 0xFFFFFFFFFFFFFFFFull;
        SnmpValue nullValue;
        nullValue.Type = SnmpValueType::Null;
        message.VarBinds = {
            MakeVarBind353({1, 3, 6, 1, 2, 1, 1, 1, 0}, integer),
            MakeVarBind353({1, 3, 6, 1, 2, 1, 1, 2, 0}, text),
            MakeVarBind353({1, 3, 6, 1, 2, 1, 1, 3, 0}, oid),
            MakeVarBind353({1, 3, 6, 1, 2, 1, 1, 4, 0}, address),
            MakeVarBind353({1, 3, 6, 1, 2, 1, 1, 5, 0}, counter),
            MakeVarBind353({1, 3, 6, 1, 2, 1, 1, 6, 0}, gauge),
            MakeVarBind353({1, 3, 6, 1, 2, 1, 1, 7, 0}, ticks),
            MakeVarBind353({1, 3, 6, 1, 2, 1, 1, 8, 0}, opaque),
            MakeVarBind353({1, 3, 6, 1, 2, 1, 1, 9, 0}, big),
            MakeVarBind353({1, 3, 6, 1, 2, 1, 1, 10, 0}, nullValue)};
        std::vector<UInt8> bytes;
        CHECK(SnmpCodec::Write(message, bytes));
        SnmpMessage parsed;
        CHECK(SnmpCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Version == 1 && parsed.Community == "private");
        CHECK(parsed.RequestId == 12345);
        CHECK(parsed.VarBinds.size() == 10);
        CHECK(parsed.VarBinds[0].Value.Integer == -5);
        CHECK(parsed.VarBinds[1].Value.Bytes
              == std::vector<UInt8>({'a', 'b', 'c'}));
        CHECK(parsed.VarBinds[2].Value.Oid.Arcs
              == std::vector<UInt32>({1, 3, 6, 1, 4, 1, 9}));
        CHECK(parsed.VarBinds[3].Value.Bytes[0] == 192);
        CHECK(parsed.VarBinds[4].Value.Unsigned == 0xFFFFFFFFull);
        CHECK(parsed.VarBinds[7].Value.Bytes ==
              std::vector<UInt8>({0xDE, 0xAD}));
        CHECK(parsed.VarBinds[8].Value.Unsigned == 0xFFFFFFFFFFFFFFFFull);
        CHECK(parsed.VarBinds[9].Value.Type == SnmpValueType::Null);
    }

    CHECK_SECTION("本体353 / SNMP Trap 与 GetBulk");
    {
        SnmpMessage trap;
        trap.Version = 0;
        trap.Community = "public";
        trap.Pdu = SnmpPduType::TrapV1;
        trap.Enterprise.Arcs = {1, 3, 6, 1, 4, 1, 9};
        trap.AgentAddress = {10, 0, 0, 1};
        trap.GenericTrap = 6;
        trap.SpecificTrap = 7;
        trap.TimeStamp = 999;
        SnmpValue ticks;
        ticks.Type = SnmpValueType::TimeTicks;
        ticks.Unsigned = 42;
        trap.VarBinds = {
            MakeVarBind353({1, 3, 6, 1, 2, 1, 1, 3, 0}, ticks)};
        std::vector<UInt8> bytes;
        CHECK(SnmpCodec::Write(trap, bytes));
        SnmpMessage parsed;
        CHECK(SnmpCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Pdu == SnmpPduType::TrapV1);
        CHECK(parsed.Enterprise.Arcs
              == std::vector<UInt32>({1, 3, 6, 1, 4, 1, 9}));
        CHECK(parsed.AgentAddress[0] == 10 && parsed.AgentAddress[3] == 1);
        CHECK(parsed.GenericTrap == 6 && parsed.SpecificTrap == 7);
        CHECK(parsed.TimeStamp == 999);
        CHECK(parsed.VarBinds.size() == 1);

        SnmpMessage bulk;
        bulk.Version = 1;
        bulk.Community = "public";
        bulk.Pdu = SnmpPduType::GetBulkRequest;
        bulk.RequestId = 7;
        bulk.ErrorStatus = 2;
        bulk.ErrorIndex = 10;
        CHECK(SnmpCodec::Write(bulk, bytes));
        CHECK(SnmpCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Pdu == SnmpPduType::GetBulkRequest);
        CHECK(parsed.ErrorStatus == 2 && parsed.ErrorIndex == 10);
        CHECK(parsed.VarBinds.empty());

        // 长团体名触发长长度形式；大 OID 弧
        SnmpMessage longMessage;
        longMessage.Version = 1;
        longMessage.Community.assign(200, 'c');
        longMessage.Pdu = SnmpPduType::GetNextRequest;
        ASL::Net::SnmpVarBind largeOid;
        largeOid.Oid.Arcs = {2, 4294967295u};
        longMessage.VarBinds.push_back(largeOid);
        CHECK(SnmpCodec::Write(longMessage, bytes));
        CHECK(SnmpCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Community.size() == 200);
        CHECK(parsed.VarBinds[0].Oid.Arcs[0] == 2);
        CHECK(parsed.VarBinds[0].Oid.Arcs[1] == 4294967295u);
    }

    CHECK_SECTION("本体353 / SNMP 非法报文");
    {
        SnmpMessage message;
        CHECK(!SnmpCodec::Parse(nullptr, 10, message));
        const std::vector<UInt8> empty;
        CHECK(!SnmpCodec::Parse(empty.data(), 0, message));
        std::vector<UInt8> packet = BuildSnmp353({0x05, 0x00});
        std::vector<UInt8> wrongTag = packet;
        wrongTag[0] = 0x31;
        CHECK(!SnmpCodec::Parse(wrongTag.data(), wrongTag.size(), message));
        std::vector<UInt8> indefinite = {0x30, 0x80, 0x02, 0x01, 0x00};
        CHECK(!SnmpCodec::Parse(indefinite.data(), indefinite.size(), message));
        std::vector<UInt8> trailing = packet;
        trailing.push_back(0);
        CHECK(!SnmpCodec::Parse(trailing.data(), trailing.size(), message));
        std::vector<UInt8> version = packet;
        version[4] = 3;
        CHECK(!SnmpCodec::Parse(version.data(), version.size(), message));

        const std::vector<std::vector<UInt8>> badValues = {
            {0x40, 0x05, 1, 2, 3, 4, 5},
            {0x05, 0x01, 0x00},
            {0x02, 0x00},
            {0x07, 0x01, 0x00},
            {0x06, 0x00},
            {0x46, 0x0A, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
        for (const std::vector<UInt8>& value : badValues)
        {
            const std::vector<UInt8> bad = BuildSnmp353(value);
            CHECK(!SnmpCodec::Parse(bad.data(), bad.size(), message));
        }
        const std::vector<UInt8> badEntry = BuildSnmp353({0x05, 0x00}, 0x31);
        CHECK(!SnmpCodec::Parse(badEntry.data(), badEntry.size(), message));

        std::vector<UInt8> output;
        SnmpMessage invalid;
        invalid.Pdu = static_cast<SnmpPduType>(9);
        CHECK(!SnmpCodec::Write(invalid, output));
        invalid.Pdu = SnmpPduType::GetRequest;
        invalid.Version = 3;
        CHECK(!SnmpCodec::Write(invalid, output));
        invalid.Version = 1;
        SnmpMessage badOid;
        ASL::Net::SnmpVarBind badVarBind;
        badVarBind.Oid.Arcs = {1, 40};
        badOid.VarBinds.push_back(badVarBind);
        CHECK(!SnmpCodec::Write(badOid, output));
        badOid.VarBinds[0].Oid.Arcs = {3, 1};
        CHECK(!SnmpCodec::Write(badOid, output));
        badOid.VarBinds[0].Oid.Arcs = {1};
        CHECK(!SnmpCodec::Write(badOid, output));
        badOid.VarBinds[0].Oid.Arcs = {1, 3, 6};
        badOid.VarBinds[0].Value.Type = SnmpValueType::IpAddress;
        badOid.VarBinds[0].Value.Bytes = {1, 2, 3};
        CHECK(!SnmpCodec::Write(badOid, output));
        badOid.VarBinds[0].Value.Type = SnmpValueType::Counter32;
        badOid.VarBinds[0].Value.Unsigned = 0x100000000ull;
        CHECK(!SnmpCodec::Write(badOid, output));
    }

    CHECK_SECTION("本体353 / 差分约束基础");
    {
        DifferenceConstraintsResult result;
        CHECK(DifferenceConstraints::Solve(
            2, {{0, 1, 3.0}, {1, 0, -1.0}}, result));
        CHECK(result.Feasible);
        CHECK(result.Values.size() == 2);
        CHECK(Satisfies353(result.Values, {{0, 1, 3.0}, {1, 0, -1.0}}));

        CHECK(DifferenceConstraints::Solve(
            2, {{0, 1, -1.0}, {1, 0, -1.0}}, result));
        CHECK(!result.Feasible);

        CHECK(DifferenceConstraints::Solve(3, {}, result));
        CHECK(result.Feasible);
        CHECK(result.Values == std::vector<double>({0.0, 0.0, 0.0}));

        CHECK(DifferenceConstraints::Solve(
            1, {{0, 0, -0.5}}, result));
        CHECK(!result.Feasible);

        CHECK(DifferenceConstraints::Solve(
            5, {{0, 1, 1}, {1, 2, 1}, {2, 3, 1}, {3, 4, 1}, {4, 0, -4}},
            result));
        CHECK(result.Feasible);
        CHECK(Satisfies353(result.Values,
                           {{0, 1, 1}, {1, 2, 1}, {2, 3, 1}, {3, 4, 1},
                            {4, 0, -4}}));

        CHECK(!DifferenceConstraints::Solve(0, {}, result));
        CHECK(!DifferenceConstraints::Solve(
            DifferenceConstraints::MaximumVariables + 1, {}, result));
        CHECK(!DifferenceConstraints::Solve(
            2, {{0, 2, 1.0}}, result));
        CHECK(!DifferenceConstraints::Solve(
            2, {{0, 1, std::numeric_limits<double>::infinity()}}, result));
        CHECK(!DifferenceConstraints::Solve(
            2, {{0, 1, std::numeric_limits<double>::quiet_NaN()}}, result));
    }

    CHECK_SECTION("本体353 / 差分约束随机回验");
    {
        UInt32 state = 0x35303530u;
        auto next = [&state]() {
            state = state * 1664525u + 1013904223u;
            return state;
        };
        for (int round = 0; round < 40; ++round)
        {
            const SizeType variables = 3 + next() % 5u;
            std::vector<double> witness(variables);
            for (double& value : witness)
            {
                value = static_cast<double>(next() % 41u) - 20.0;
            }
            std::vector<DifferenceConstraint> constraints;
            const SizeType count = next() % 12u;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType from = next() % variables;
                const SizeType to = next() % variables;
                const double slack =
                    static_cast<double>(next() % 6u);
                constraints.push_back(
                    {from, to, witness[to] - witness[from] + slack});
            }
            DifferenceConstraintsResult result;
            CHECK(DifferenceConstraints::Solve(variables, constraints,
                                               result));
            CHECK(result.Feasible);
            CHECK(result.Values.size() == variables);
            CHECK(Satisfies353(result.Values, constraints));
        }
    }

    CHECK_SECTION("本体353 / PCX 单平面与调色板");
    {
        std::vector<UInt8> bytes(128, 0);
        bytes[0] = 0x0A;
        bytes[1] = 5;
        bytes[2] = 1;
        bytes[3] = 8;
        bytes[8] = 1;   // xmax = 1
        bytes[10] = 1;  // ymax = 1
        bytes[65] = 1;  // 1 plane
        bytes[66] = 2;  // bytesPerLine = 2
        bytes[68] = 1;  // 彩色
        bytes.push_back(0);
        bytes.push_back(1);
        bytes.push_back(1);
        bytes.push_back(0);
        bytes.push_back(0x0C);
        const SizeType paletteStart = bytes.size();
        bytes.resize(paletteStart + 768, 0);
        bytes[paletteStart + 3] = 255;  // 索引 1 的红色分量

        PcxImage image;
        CHECK(PcxCodec::Decode(bytes.data(), bytes.size(), image));
        CHECK(image.Width == 2 && image.Height == 2);
        CHECK(image.Pixels.size() == 12);
        CHECK(image.Pixels[0] == 0 && image.Pixels[1] == 0
              && image.Pixels[2] == 0);
        CHECK(image.Pixels[3] == 255 && image.Pixels[4] == 0);
        CHECK(image.Pixels[6] == 255);
        CHECK(image.Pixels[9] == 0 && image.Pixels[10] == 0);

        // RLE 行：4 个 0x41
        std::vector<UInt8> run = bytes;
        run.resize(128);
        run[8] = 3;   // xmax = 3
        run[10] = 0;  // ymax = 0
        run[66] = 4;  // bytesPerLine = 4
        run.push_back(0xC4);
        run.push_back(0x41);
        run.push_back(0x0C);
        const SizeType runPalette = run.size();
        run.resize(runPalette + 768, 0);
        run[runPalette + 3 * 0x41 + 1] = 0x33;
        PcxImage decoded;
        CHECK(PcxCodec::Decode(run.data(), run.size(), decoded));
        CHECK(decoded.Width == 4 && decoded.Height == 1);
        CHECK(decoded.Pixels[1] == 0x33);
        CHECK(decoded.Pixels[10] == 0x33);
    }

    CHECK_SECTION("本体353 / PCX 三平面与往返");
    {
        std::vector<UInt8> bytes(128, 0);
        bytes[0] = 0x0A;
        bytes[1] = 5;
        bytes[2] = 1;
        bytes[3] = 8;
        bytes[65] = 3;  // 3 planes
        bytes[66] = 2;  // bytesPerLine = 2
        bytes.push_back(0x11);
        bytes.push_back(0x00);
        bytes.push_back(0x22);
        bytes.push_back(0x00);
        bytes.push_back(0x33);
        bytes.push_back(0x00);
        PcxImage image;
        CHECK(PcxCodec::Decode(bytes.data(), bytes.size(), image));
        CHECK(image.Width == 1 && image.Height == 1);
        CHECK(image.Pixels == std::vector<UInt8>({0x11, 0x22, 0x33}));

        PcxImage source;
        source.Width = 3;
        source.Height = 2;
        source.Pixels = {1, 2, 3, 4, 5, 6, 7, 8, 9,
                         0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8};
        std::vector<UInt8> encoded;
        CHECK(PcxCodec::Encode(source, encoded));
        PcxImage parsed;
        CHECK(PcxCodec::Decode(encoded.data(), encoded.size(), parsed));
        CHECK(parsed.Width == 3 && parsed.Height == 2);
        CHECK(parsed.Pixels == source.Pixels);

        PcxImage empty;
        CHECK(!PcxCodec::Encode(empty, encoded));
        PcxImage mismatch;
        mismatch.Width = 2;
        mismatch.Height = 2;
        mismatch.Pixels = {0, 1, 2};
        CHECK(!PcxCodec::Encode(mismatch, encoded));
    }

    CHECK_SECTION("本体353 / PCX 非法输入");
    {
        std::vector<UInt8> base(128, 0);
        base[0] = 0x0A;
        base[1] = 5;
        base[2] = 1;
        base[3] = 8;
        base[65] = 3;
        base[66] = 1;
        base.push_back(1);
        base.push_back(2);
        base.push_back(3);
        PcxImage image;
        CHECK(PcxCodec::Decode(base.data(), base.size(), image));

        std::vector<UInt8> bad = base;
        bad[0] = 0x0B;
        CHECK(!PcxCodec::Decode(bad.data(), bad.size(), image));
        bad = base;
        bad[2] = 0;
        CHECK(!PcxCodec::Decode(bad.data(), bad.size(), image));
        bad = base;
        bad[3] = 4;
        CHECK(!PcxCodec::Decode(bad.data(), bad.size(), image));
        bad = base;
        bad[65] = 2;
        CHECK(!PcxCodec::Decode(bad.data(), bad.size(), image));
        bad = base;
        bad[4] = 1;
        CHECK(!PcxCodec::Decode(bad.data(), bad.size(), image));
        bad = base;
        bad[66] = 0;
        CHECK(!PcxCodec::Decode(bad.data(), bad.size(), image));
        bad = base;
        bad.resize(129);
        CHECK(!PcxCodec::Decode(bad.data(), bad.size(), image));
        bad = base;
        bad.push_back(0);
        CHECK(!PcxCodec::Decode(bad.data(), bad.size(), image));
        CHECK(!PcxCodec::Decode(base.data(), base.size() - 1, image));

        // RLE 越界与截断
        std::vector<UInt8> overrun = base;
        overrun[66] = 2;
        overrun.push_back(0xC3);
        overrun.push_back(0x11);
        CHECK(!PcxCodec::Decode(overrun.data(), overrun.size(), image));
        std::vector<UInt8> truncated = base;
        truncated[66] = 2;
        truncated.push_back(0xC2);
        CHECK(!PcxCodec::Decode(truncated.data(), truncated.size(), image));

        // 单平面缺调色板
        std::vector<UInt8> noPalette(128, 0);
        noPalette[0] = 0x0A;
        noPalette[1] = 5;
        noPalette[2] = 1;
        noPalette[3] = 8;
        noPalette[65] = 1;
        noPalette[66] = 1;
        noPalette.push_back(0);
        CHECK(!PcxCodec::Decode(noPalette.data(), noPalette.size(), image));
    }
}
