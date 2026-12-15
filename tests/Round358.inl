// ============================================================================
//  第 358 批：ICMPv6 / pcap / XWD（3 文件 / 11 能力）
//  oracle：ICMPv6 校验和用离线伪首部计算值 0x5F7B；pcap 用 libpcap 2.4
//  小端微秒与大端纳秒手工文件；XWD 用 100 字节大端头与手工调色板。
// ============================================================================
#include "../ASL/Net/Icmpv6Packet.h"
#include "../ASL/Formats/Pcap.h"
#include "../ASL/Imaging/Xwd.h"

#include <cstddef>
#include <vector>

static void TestRound358()
{
    using ASL::SizeType;
    using ASL::Net::Icmpv6Codec;
    using ASL::Net::Icmpv6Echo;
    using ASL::Formats::PcapCodec;
    using ASL::Formats::PcapFile;
    using ASL::Formats::PcapRecord;
    using ASL::Imaging::XwdCodec;
    using ASL::Imaging::XwdImage;

    CHECK_SECTION("本体358 / ICMPv6 伪首部校验和与手工回显");
    {
        const std::vector<UInt8> source = {
            0x20, 0x01, 0x0D, 0xB8, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 1};
        const std::vector<UInt8> destination = {
            0x20, 0x01, 0x0D, 0xB8, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 2};
        const std::vector<UInt8> expected = {
            0x80, 0x00, 0x5F, 0x7B, 0x00, 0x01,
            0x00, 0x01, 'a', 'b', 'c', 'd'};
        std::vector<UInt8> packet;
        CHECK(Icmpv6Codec::BuildEcho(false, 1, 1,
                                     reinterpret_cast<const UInt8*>("abcd"), 4,
                                     source.data(), destination.data(),
                                     packet));
        CHECK(packet == expected);
        std::vector<UInt8> zeroed = packet;
        zeroed[2] = 0;
        zeroed[3] = 0;
        CHECK(Icmpv6Codec::ComputeChecksum(source.data(),
                                           destination.data(),
                                           zeroed.data(), zeroed.size())
              == 0x5F7B);

        Icmpv6Echo echo;
        CHECK(Icmpv6Codec::ParseEcho(packet.data(), packet.size(),
                                     source.data(), destination.data(),
                                     echo));
        CHECK(echo.Type == 128 && echo.Code == 0);
        CHECK(echo.ChecksumValid);
        CHECK(echo.Identifier == 1 && echo.Sequence == 1);
        CHECK(echo.Data == std::vector<UInt8>({'a', 'b', 'c', 'd'}));

        std::vector<UInt8> reply;
        CHECK(Icmpv6Codec::BuildEcho(true, 7, 9, nullptr, 0, source.data(),
                                     destination.data(), reply));
        CHECK(reply.size() == 8 && reply[0] == 129);
        CHECK(Icmpv6Codec::ParseEcho(reply.data(), reply.size(),
                                     source.data(), destination.data(),
                                     echo));
        CHECK(echo.Type == 129 && echo.Data.empty());

        const UInt8 odd[3] = {'x', 'y', 'z'};
        CHECK(Icmpv6Codec::BuildEcho(false, 2, 3, odd, 3, source.data(),
                                     destination.data(), reply));
        CHECK(Icmpv6Codec::ParseEcho(reply.data(), reply.size(),
                                     source.data(), destination.data(),
                                     echo));
        CHECK(echo.Data == std::vector<UInt8>({'x', 'y', 'z'}));
    }

    CHECK_SECTION("本体358 / ICMPv6 非法输入");
    {
        const std::vector<UInt8> source(16, 1);
        const std::vector<UInt8> destination(16, 2);
        Icmpv6Echo echo;
        std::vector<UInt8> packet;
        CHECK(Icmpv6Codec::BuildEcho(false, 1, 1, nullptr, 0, source.data(),
                                     destination.data(), packet));
        CHECK(!Icmpv6Codec::ParseEcho(nullptr, 8, source.data(),
                                      destination.data(), echo));
        CHECK(!Icmpv6Codec::ParseEcho(packet.data(), 7, source.data(),
                                      destination.data(), echo));
        CHECK(!Icmpv6Codec::ParseEcho(packet.data(), packet.size(), nullptr,
                                      destination.data(), echo));
        std::vector<UInt8> bad = packet;
        bad[0] = 130;
        CHECK(!Icmpv6Codec::ParseEcho(bad.data(), bad.size(), source.data(),
                                      destination.data(), echo));
        bad = packet;
        bad[1] = 1;
        CHECK(!Icmpv6Codec::ParseEcho(bad.data(), bad.size(), source.data(),
                                      destination.data(), echo));
        bad = packet;
        bad[2] ^= 0xFF;
        CHECK(!Icmpv6Codec::ParseEcho(bad.data(), bad.size(), source.data(),
                                      destination.data(), echo));
        const UInt8 dummy = 0;
        CHECK(!Icmpv6Codec::BuildEcho(false, 0, 0, &dummy, 65528,
                                      source.data(), destination.data(),
                                      packet));
        CHECK(!Icmpv6Codec::BuildEcho(false, 0, 0, nullptr, 1, source.data(),
                                      destination.data(), packet));
        CHECK(Icmpv6Codec::ComputeChecksum(nullptr, destination.data(),
                                           packet.data(), 8) == 0);
    }

    CHECK_SECTION("本体358 / pcap 小端微秒");
    {
        const std::vector<UInt8> file = {
            0xD4, 0xC3, 0xB2, 0xA1, 0x02, 0x00, 0x04, 0x00,
            0, 0, 0, 0, 0, 0, 0, 0,
            0xFF, 0xFF, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
            0xE8, 0x03, 0x00, 0x00, 0x20, 0xA1, 0x07, 0x00,
            0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
            0xDE, 0xAD, 0xBE, 0xEF,
            0xE9, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x02, 0x00, 0x00, 0x00, 0x3C, 0x00, 0x00, 0x00,
            0x01, 0x02};
        PcapFile parsed;
        CHECK(PcapCodec::Parse(file.data(), file.size(), parsed));
        CHECK(!parsed.Nanosecond);
        CHECK(parsed.SnapLength == 65535);
        CHECK(parsed.LinkType == 1);
        CHECK(parsed.Records.size() == 2);
        CHECK(parsed.Records[0].TimestampSeconds == 1000);
        CHECK(parsed.Records[0].TimestampFraction == 500000);
        CHECK(parsed.Records[0].OriginalLength == 4);
        CHECK(parsed.Records[0].Data
              == std::vector<UInt8>({0xDE, 0xAD, 0xBE, 0xEF}));
        CHECK(parsed.Records[1].TimestampSeconds == 1001);
        CHECK(parsed.Records[1].OriginalLength == 60);
        CHECK(parsed.Records[1].Data == std::vector<UInt8>({1, 2}));
        const double timestamp =
            PcapCodec::Timestamp(parsed.Records[0], false);
        CHECK(timestamp > 1000.49 && timestamp < 1000.51);
    }

    CHECK_SECTION("本体358 / pcap 大端纳秒与写出往返");
    {
        const std::vector<UInt8> nano = {
            0xA1, 0xB2, 0x3C, 0x4D, 0x00, 0x02, 0x00, 0x04,
            0, 0, 0, 0, 0, 0, 0, 0,
            0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x65,
            0x00, 0x00, 0x00, 0x0A, 0x07, 0x5B, 0xCD, 0x15,
            0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x05,
            0xAA, 0xBB, 0xCC};
        PcapFile parsed;
        CHECK(PcapCodec::Parse(nano.data(), nano.size(), parsed));
        CHECK(parsed.Nanosecond);
        CHECK(parsed.SnapLength == 65536);
        CHECK(parsed.LinkType == 101);
        CHECK(parsed.Records.size() == 1);
        CHECK(parsed.Records[0].TimestampFraction == 123456789);
        CHECK(parsed.Records[0].OriginalLength == 5);
        const double timestamp =
            PcapCodec::Timestamp(parsed.Records[0], true);
        CHECK(timestamp > 10.123 && timestamp < 10.124);

        std::vector<UInt8> written;
        CHECK(PcapCodec::Write(parsed, written));
        CHECK(written.size() == 43);
        CHECK(written[0] == 0x4D && written[1] == 0x3C);
        PcapFile again;
        CHECK(PcapCodec::Parse(written.data(), written.size(), again));
        CHECK(again.Nanosecond && again.Records.size() == 1);
        CHECK(again.Records[0].Data == parsed.Records[0].Data);
        CHECK(again.Records[0].OriginalLength == 5);

        PcapFile empty;
        empty.SnapLength = 262144;
        empty.LinkType = 1;
        CHECK(PcapCodec::Write(empty, written));
        CHECK(written.size() == 24);
        CHECK(PcapCodec::Parse(written.data(), written.size(), again));
        CHECK(again.Records.empty());
    }

    CHECK_SECTION("本体358 / pcap 非法输入");
    {
        PcapFile file;
        const std::vector<UInt8> good = {
            0xD4, 0xC3, 0xB2, 0xA1, 0x02, 0x00, 0x04, 0x00,
            0, 0, 0, 0, 0, 0, 0, 0,
            0xFF, 0xFF, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
            0xAA};
        CHECK(!PcapCodec::Parse(nullptr, 24, file));
        CHECK(!PcapCodec::Parse(good.data(), 23, file));
        std::vector<UInt8> bad = good;
        bad[0] = 0;
        CHECK(!PcapCodec::Parse(bad.data(), bad.size(), file));
        bad = good;
        bad[6] = 3;
        CHECK(!PcapCodec::Parse(bad.data(), bad.size(), file));
        bad = good;
        bad[16] = 0;
        bad[17] = 0;
        bad[18] = 0;
        bad[19] = 0;
        CHECK(!PcapCodec::Parse(bad.data(), bad.size(), file));
        bad = good;
        bad[32] = 100;
        CHECK(!PcapCodec::Parse(bad.data(), bad.size(), file));
        bad = good;
        bad[36] = 0;
        CHECK(!PcapCodec::Parse(bad.data(), bad.size(), file));
        bad = good;
        bad[28] = 0x40;
        bad[29] = 0x42;
        bad[30] = 0x0F;
        CHECK(!PcapCodec::Parse(bad.data(), bad.size(), file));
        bad = good;
        bad.push_back(0);
        bad.resize(39);
        CHECK(!PcapCodec::Parse(bad.data(), bad.size(), file));

        PcapFile output;
        output.SnapLength = 0;
        std::vector<UInt8> bytes;
        CHECK(!PcapCodec::Write(output, bytes));
        output.SnapLength = 65535;
        PcapRecord record;
        record.Data = {1, 2, 3};
        record.OriginalLength = 2;
        output.Records.push_back(record);
        CHECK(!PcapCodec::Write(output, bytes));
        output.Records[0].OriginalLength = 3;
        output.Records[0].TimestampFraction = 1000000;
        CHECK(!PcapCodec::Write(output, bytes));
        output.Records[0].TimestampFraction = 0;
        output.Nanosecond = true;
        output.Records[0].TimestampFraction = 1000000000;
        CHECK(!PcapCodec::Write(output, bytes));
    }

    CHECK_SECTION("本体358 / XWD 32 位真彩手工文件");
    {
        const auto writeUInt32 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value >> 24);
            out[offset + 1] = static_cast<UInt8>(value >> 16);
            out[offset + 2] = static_cast<UInt8>(value >> 8);
            out[offset + 3] = static_cast<UInt8>(value);
        };
        auto makeHeader = [&](UInt32 width, UInt32 height, UInt32 depth,
                              UInt32 bitsPerPixel, UInt32 byteOrder,
                              UInt32 bytesPerLine, UInt32 visualClass,
                              UInt32 redMask, UInt32 greenMask,
                              UInt32 blueMask, UInt32 colorCount)
        {
            std::vector<UInt8> file(100, 0);
            writeUInt32(file, 0, 100);
            writeUInt32(file, 4, 7);
            writeUInt32(file, 8, 2);
            writeUInt32(file, 12, depth);
            writeUInt32(file, 16, width);
            writeUInt32(file, 20, height);
            writeUInt32(file, 24, 0);
            writeUInt32(file, 28, byteOrder);
            writeUInt32(file, 32, 32);
            writeUInt32(file, 36, 1);
            writeUInt32(file, 40, 32);
            writeUInt32(file, 44, bitsPerPixel);
            writeUInt32(file, 48, bytesPerLine);
            writeUInt32(file, 52, visualClass);
            writeUInt32(file, 56, redMask);
            writeUInt32(file, 60, greenMask);
            writeUInt32(file, 64, blueMask);
            writeUInt32(file, 68, 8);
            writeUInt32(file, 72, 0);
            writeUInt32(file, 76, colorCount);
            writeUInt32(file, 80, width);
            writeUInt32(file, 84, height);
            return file;
        };

        std::vector<UInt8> file = makeHeader(
            2, 2, 24, 32, 1, 8, 4, 0x00FF0000u, 0x0000FF00u, 0x000000FFu, 0);
        const std::vector<UInt8> pixels = {
            0x00, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0x00,
            0x00, 0x00, 0x00, 0xFF, 0x00, 0xFF, 0xFF, 0xFF};
        file.insert(file.end(), pixels.begin(), pixels.end());
        CHECK(file.size() == 116);

        XwdImage image;
        CHECK(XwdCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Width == 2 && image.Height == 2);
        CHECK(image.Rgba == std::vector<UInt8>(
                                {255, 0, 0, 255, 0, 255, 0, 255,
                                 0, 0, 255, 255, 255, 255, 255, 255}));

        std::vector<UInt8> encoded;
        CHECK(XwdCodec::Encode(image, encoded));
        CHECK(encoded == file);
    }

    CHECK_SECTION("本体358 / XWD 索引色 / 16 位 / 24 位灰度");
    {
        const auto writeUInt32 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value >> 24);
            out[offset + 1] = static_cast<UInt8>(value >> 16);
            out[offset + 2] = static_cast<UInt8>(value >> 8);
            out[offset + 3] = static_cast<UInt8>(value);
        };
        auto makeHeader = [&](UInt32 width, UInt32 height, UInt32 depth,
                              UInt32 bitsPerPixel, UInt32 byteOrder,
                              UInt32 bytesPerLine, UInt32 visualClass,
                              UInt32 redMask, UInt32 greenMask,
                              UInt32 blueMask, UInt32 colorCount)
        {
            std::vector<UInt8> file(100, 0);
            writeUInt32(file, 0, 100);
            writeUInt32(file, 4, 7);
            writeUInt32(file, 8, 2);
            writeUInt32(file, 12, depth);
            writeUInt32(file, 16, width);
            writeUInt32(file, 20, height);
            writeUInt32(file, 28, byteOrder);
            writeUInt32(file, 32, 32);
            writeUInt32(file, 36, 1);
            writeUInt32(file, 40, 32);
            writeUInt32(file, 44, bitsPerPixel);
            writeUInt32(file, 48, bytesPerLine);
            writeUInt32(file, 52, visualClass);
            writeUInt32(file, 56, redMask);
            writeUInt32(file, 60, greenMask);
            writeUInt32(file, 64, blueMask);
            writeUInt32(file, 68, 8);
            writeUInt32(file, 72, colorCount);
            writeUInt32(file, 76, colorCount);
            writeUInt32(file, 80, width);
            writeUInt32(file, 84, height);
            return file;
        };

        std::vector<UInt8> file = makeHeader(2, 1, 8, 8, 1, 2, 3, 0, 0, 0, 2);
        const std::vector<UInt8> cmap(24, 0);
        file.insert(file.end(), cmap.begin(), cmap.end());
        writeUInt32(file, 112, 1);
        writeUInt32(file, 116, 0xFFFF0000u);
        file.push_back(0);
        file.push_back(1);
        XwdImage image;
        CHECK(XwdCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Rgba == std::vector<UInt8>(
                                {0, 0, 0, 255, 255, 0, 0, 255}));

        std::vector<UInt8> gray = makeHeader(2, 1, 8, 8, 1, 2, 1, 0, 0, 0, 0);
        gray.push_back(0x00);
        gray.push_back(0x80);
        CHECK(XwdCodec::Decode(gray.data(), gray.size(), image));
        CHECK(image.Rgba == std::vector<UInt8>(
                                {0, 0, 0, 255, 128, 128, 128, 255}));

        std::vector<UInt8> rgb16 = makeHeader(3, 1, 16, 16, 1, 6, 4,
                                              0xF800u, 0x07E0u, 0x001Fu, 0);
        const std::vector<UInt8> pixels16 = {
            0xF8, 0x00, 0x07, 0xE0, 0x00, 0x1F};
        rgb16.insert(rgb16.end(), pixels16.begin(), pixels16.end());
        CHECK(XwdCodec::Decode(rgb16.data(), rgb16.size(), image));
        CHECK(image.Rgba == std::vector<UInt8>(
                                {255, 0, 0, 255, 0, 255, 0, 255,
                                 0, 0, 255, 255}));

        std::vector<UInt8> rgb24 = makeHeader(1, 1, 24, 24, 1, 3, 4,
                                              0x00FF0000u, 0x0000FF00u,
                                              0x000000FFu, 0);
        rgb24.push_back(0x00);
        rgb24.push_back(0xFF);
        rgb24.push_back(0x00);
        CHECK(XwdCodec::Decode(rgb24.data(), rgb24.size(), image));
        CHECK(image.Rgba == std::vector<UInt8>({0, 255, 0, 255}));
    }

    CHECK_SECTION("本体358 / XWD 非法输入");
    {
        const auto writeUInt32 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value >> 24);
            out[offset + 1] = static_cast<UInt8>(value >> 16);
            out[offset + 2] = static_cast<UInt8>(value >> 8);
            out[offset + 3] = static_cast<UInt8>(value);
        };
        std::vector<UInt8> good(100, 0);
        writeUInt32(good, 0, 100);
        writeUInt32(good, 4, 7);
        writeUInt32(good, 8, 2);
        writeUInt32(good, 12, 24);
        writeUInt32(good, 16, 1);
        writeUInt32(good, 20, 1);
        writeUInt32(good, 28, 1);
        writeUInt32(good, 32, 32);
        writeUInt32(good, 36, 1);
        writeUInt32(good, 40, 32);
        writeUInt32(good, 44, 32);
        writeUInt32(good, 48, 4);
        writeUInt32(good, 52, 4);
        writeUInt32(good, 56, 0x00FF0000u);
        writeUInt32(good, 60, 0x0000FF00u);
        writeUInt32(good, 64, 0x000000FFu);
        writeUInt32(good, 68, 8);
        writeUInt32(good, 80, 1);
        writeUInt32(good, 84, 1);
        good.insert(good.end(), {0x00, 0xFF, 0x00, 0x00});
        XwdImage image;
        CHECK(XwdCodec::Decode(good.data(), good.size(), image));

        CHECK(!XwdCodec::Decode(nullptr, 100, image));
        CHECK(!XwdCodec::Decode(good.data(), 99, image));
        std::vector<UInt8> bad = good;
        writeUInt32(bad, 4, 6);
        CHECK(!XwdCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        writeUInt32(bad, 8, 1);
        CHECK(!XwdCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        writeUInt32(bad, 44, 12);
        CHECK(!XwdCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        writeUInt32(bad, 16, 0);
        CHECK(!XwdCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        writeUInt32(bad, 48, 2);
        CHECK(!XwdCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad.push_back(0);
        CHECK(!XwdCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        writeUInt32(bad, 76, 257);
        CHECK(!XwdCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        writeUInt32(bad, 56, 0);
        writeUInt32(bad, 60, 0);
        writeUInt32(bad, 64, 0);
        CHECK(!XwdCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        writeUInt32(bad, 16, 0xFFFFFFFFu);
        CHECK(!XwdCodec::Decode(bad.data(), bad.size(), image));

        std::vector<UInt8> encoded;
        XwdImage invalid;
        CHECK(!XwdCodec::Encode(invalid, encoded));
        invalid.Width = 1;
        invalid.Height = 1;
        invalid.Rgba = {0, 0, 0};
        CHECK(!XwdCodec::Encode(invalid, encoded));
        invalid.Rgba = {1, 2, 3, 4};
        CHECK(XwdCodec::Encode(invalid, encoded));
    }
}
