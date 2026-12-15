// ============================================================================
//  第 356 批：RTCP / SGI / SIP（3 文件 / 11 能力）
//  oracle：RTCP 用 RFC 3550 字段手工拼出的 52 字节 SR 与 8 字节空 RR；
//  SGI 用逐字节构造的 512 字节头 + 平面像素 / RLE 表；SIP 用 RFC 3261
//  典型请求、响应与折行头部。
// ============================================================================
#include "../ASL/Net/RtcpPacket.h"
#include "../ASL/Net/SipMessage.h"
#include "../ASL/Imaging/Sgi.h"

#include <cstddef>
#include <string>
#include <vector>

static void TestRound356()
{
    using ASL::SizeType;
    using ASL::Net::RtcpCodec;
    using ASL::Net::RtcpPacket;
    using ASL::Net::RtcpReceiverReport;
    using ASL::Net::RtcpReportBlock;
    using ASL::Net::RtcpSenderInfo;
    using ASL::Net::RtcpSenderReport;
    using ASL::Net::RtcpType;
    using ASL::Net::SipCodec;
    using ASL::Net::SipMessage;
    using ASL::Imaging::SgiCodec;
    using ASL::Imaging::SgiImage;

    CHECK_SECTION("本体356 / RTCP 发送者报告手工字节");
    {
        RtcpSenderReport report;
        report.Ssrc = 0xDEADBEEFu;
        report.Sender.NtpTimestampHigh = 0x83AA7E80u;
        report.Sender.NtpTimestampLow = 0;
        report.Sender.RtpTimestamp = 0x000F4240u;
        report.Sender.PacketCount = 100;
        report.Sender.OctetCount = 8000;
        RtcpReportBlock block;
        block.Ssrc = 0x12345678u;
        block.FractionLost = 25;
        block.CumulativeLost = -5;
        block.ExtendedHighestSequence = 0x00010005u;
        block.Jitter = 80;
        block.LastSenderReport = 0x00020003u;
        block.DelaySinceLastSenderReport = 0x00030004u;
        report.Reports.push_back(block);

        RtcpPacket packet;
        CHECK(RtcpCodec::BuildSenderReport(report, packet));
        CHECK(packet.Type == RtcpType::SenderReport);
        CHECK(packet.Count == 1);
        CHECK(packet.Payload.size() == 48);

        std::vector<UInt8> bytes;
        CHECK(RtcpCodec::Write(packet, bytes));
        const std::vector<UInt8> expected = {
            0x81, 0xC8, 0x00, 0x0C,
            0xDE, 0xAD, 0xBE, 0xEF,
            0x83, 0xAA, 0x7E, 0x80,
            0x00, 0x00, 0x00, 0x00,
            0x00, 0x0F, 0x42, 0x40,
            0x00, 0x00, 0x00, 0x64,
            0x00, 0x00, 0x1F, 0x40,
            0x12, 0x34, 0x56, 0x78,
            0x19, 0xFF, 0xFF, 0xFB,
            0x00, 0x01, 0x00, 0x05,
            0x00, 0x00, 0x00, 0x50,
            0x00, 0x02, 0x00, 0x03,
            0x00, 0x03, 0x00, 0x04};
        CHECK(bytes == expected);

        std::vector<RtcpPacket> parsed;
        CHECK(RtcpCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.size() == 1);
        RtcpSenderReport decoded;
        CHECK(RtcpCodec::ParseSenderReport(parsed[0], decoded));
        CHECK(decoded.Ssrc == report.Ssrc);
        CHECK(decoded.Sender.NtpTimestampHigh == 0x83AA7E80u);
        CHECK(decoded.Sender.OctetCount == 8000);
        CHECK(decoded.Reports.size() == 1);
        CHECK(decoded.Reports[0].Ssrc == 0x12345678u);
        CHECK(decoded.Reports[0].FractionLost == 25);
        CHECK(decoded.Reports[0].CumulativeLost == -5);
        CHECK(decoded.Reports[0].Jitter == 80);
        CHECK(decoded.Reports[0].DelaySinceLastSenderReport == 0x00030004u);
    }

    CHECK_SECTION("本体356 / RTCP 复合报文与填充");
    {
        RtcpReceiverReport receiver;
        receiver.Ssrc = 0x01020304u;
        RtcpPacket emptyReceiver;
        CHECK(RtcpCodec::BuildReceiverReport(receiver, emptyReceiver));
        CHECK(emptyReceiver.Count == 0);
        CHECK(emptyReceiver.Payload.size() == 4);
        std::vector<UInt8> receiverBytes;
        CHECK(RtcpCodec::Write(emptyReceiver, receiverBytes));
        const std::vector<UInt8> expectedReceiver = {
            0x80, 0xC9, 0x00, 0x01, 0x01, 0x02, 0x03, 0x04};
        CHECK(receiverBytes == expectedReceiver);

        RtcpReportBlock first;
        first.Ssrc = 7;
        first.CumulativeLost = 8388607;
        RtcpReportBlock second;
        second.Ssrc = 8;
        second.CumulativeLost = -8388608;
        receiver.Reports = {first, second};
        RtcpPacket twoBlocks;
        CHECK(RtcpCodec::BuildReceiverReport(receiver, twoBlocks));
        CHECK(twoBlocks.Count == 2);
        std::vector<UInt8> twoBytes;
        CHECK(RtcpCodec::Write(twoBlocks, twoBytes));
        CHECK(twoBytes.size() == 4 + 4 + 48);
        CHECK(twoBytes[0] == 0x82 && twoBytes[1] == 0xC9);
        CHECK(twoBytes[2] == 0x00 && twoBytes[3] == 0x0D);

        RtcpPacket parsedPacket;
        std::vector<RtcpPacket> parsed;
        CHECK(RtcpCodec::Parse(twoBytes.data(), twoBytes.size(), parsed));
        CHECK(RtcpCodec::ParseReceiverReport(parsed[0], receiver));
        CHECK(receiver.Reports.size() == 2);
        CHECK(receiver.Reports[0].CumulativeLost == 8388607);
        CHECK(receiver.Reports[1].CumulativeLost == -8388608);

        std::vector<UInt8> compound = receiverBytes;
        compound.insert(compound.end(), twoBytes.begin(), twoBytes.end());
        CHECK(RtcpCodec::Parse(compound.data(), compound.size(), parsed));
        CHECK(parsed.size() == 2);
        CHECK(parsed[0].Type == RtcpType::ReceiverReport);
        CHECK(parsed[0].Count == 0);
        CHECK(parsed[1].Count == 2);

        RtcpPacket padded;
        padded.Type = RtcpType::Application;
        padded.Count = 3;
        padded.Padding = true;
        padded.PaddingCount = 4;
        padded.Payload = {1, 2, 3, 4};
        std::vector<UInt8> paddedBytes;
        CHECK(RtcpCodec::Write(padded, paddedBytes));
        CHECK(paddedBytes.size() == 12);
        CHECK(paddedBytes[0] == 0xA3 && paddedBytes[1] == 0xCC);
        CHECK(paddedBytes[11] == 4);
        CHECK(RtcpCodec::Parse(paddedBytes.data(), paddedBytes.size(), parsed));
        CHECK(parsed[0].Padding && parsed[0].PaddingCount == 4);
        CHECK(parsed[0].Payload == std::vector<UInt8>({1, 2, 3, 4}));
    }

    CHECK_SECTION("本体356 / RTCP 非法输入");
    {
        std::vector<RtcpPacket> packets;
        CHECK(!RtcpCodec::Parse(nullptr, 8, packets));
        const std::vector<UInt8> shortBytes = {0x80, 0xC9, 0x00};
        CHECK(!RtcpCodec::Parse(shortBytes.data(), shortBytes.size(), packets));
        std::vector<UInt8> badVersion = {0x40, 0xC9, 0x00, 0x01,
                                         0, 0, 0, 0};
        CHECK(!RtcpCodec::Parse(badVersion.data(), badVersion.size(), packets));
        std::vector<UInt8> badType = {0x80, 0xC7, 0x00, 0x01, 0, 0, 0, 0};
        CHECK(!RtcpCodec::Parse(badType.data(), badType.size(), packets));
        std::vector<UInt8> truncated = {0x80, 0xC9, 0x00, 0x02, 0, 0, 0, 0};
        CHECK(!RtcpCodec::Parse(truncated.data(), truncated.size(), packets));
        std::vector<UInt8> trailing = {0x80, 0xC9, 0x00, 0x01, 0, 0, 0, 0,
                                       1, 2, 3};
        CHECK(!RtcpCodec::Parse(trailing.data(), trailing.size(), packets));
        std::vector<UInt8> zeroPadding = {0xA0, 0xCA, 0x00, 0x01,
                                          0, 0, 0, 0};
        CHECK(!RtcpCodec::Parse(zeroPadding.data(), zeroPadding.size(),
                                packets));
        std::vector<UInt8> largePadding = {0xA0, 0xCA, 0x00, 0x01,
                                           0, 0, 0, 5};
        CHECK(!RtcpCodec::Parse(largePadding.data(), largePadding.size(),
                                packets));

        RtcpPacket packet;
        packet.Type = RtcpType::SenderReport;
        packet.Count = 1;
        RtcpSenderReport wrongSize;
        CHECK(!RtcpCodec::ParseSenderReport(packet, wrongSize));
        RtcpSenderReport sender;
        RtcpPacket emptySender;
        emptySender.Type = RtcpType::SenderReport;
        CHECK(RtcpCodec::BuildSenderReport(sender, emptySender));
        CHECK(emptySender.Payload.size() == 24);
        sender.Reports.assign(32, RtcpReportBlock{});
        CHECK(!RtcpCodec::BuildSenderReport(sender, packet));
        sender.Reports.assign(1, RtcpReportBlock{});
        sender.Reports[0].CumulativeLost = 8388608;
        CHECK(!RtcpCodec::BuildSenderReport(sender, packet));
        sender.Reports[0].CumulativeLost = -8388609;
        CHECK(!RtcpCodec::BuildSenderReport(sender, packet));

        RtcpPacket invalid;
        invalid.Type = static_cast<RtcpType>(199);
        std::vector<UInt8> bytes;
        CHECK(!RtcpCodec::Write(invalid, bytes));
        invalid.Type = RtcpType::Bye;
        invalid.Count = 32;
        CHECK(!RtcpCodec::Write(invalid, bytes));
        invalid.Count = 0;
        invalid.Payload = {1, 2, 3};
        CHECK(!RtcpCodec::Write(invalid, bytes));
        invalid.Payload.clear();
        invalid.Padding = true;
        CHECK(!RtcpCodec::Write(invalid, bytes));
    }

    CHECK_SECTION("本体356 / SGI 原样 RGB 手工文件");
    {
        auto buildHeader = [](std::vector<UInt8>& file, UInt8 storage,
                              UInt8 bpc, UInt16 dimension, UInt16 width,
                              UInt16 height, UInt16 channels, UInt32 minimum,
                              UInt32 maximum, const std::string& name)
        {
            file.assign(512, 0);
            file[0] = 0x01;
            file[1] = 0xDA;
            file[2] = storage;
            file[3] = bpc;
            file[4] = static_cast<UInt8>(dimension >> 8);
            file[5] = static_cast<UInt8>(dimension);
            file[6] = static_cast<UInt8>(width >> 8);
            file[7] = static_cast<UInt8>(width);
            file[8] = static_cast<UInt8>(height >> 8);
            file[9] = static_cast<UInt8>(height);
            file[10] = static_cast<UInt8>(channels >> 8);
            file[11] = static_cast<UInt8>(channels);
            file[12] = static_cast<UInt8>(minimum >> 24);
            file[13] = static_cast<UInt8>(minimum >> 16);
            file[14] = static_cast<UInt8>(minimum >> 8);
            file[15] = static_cast<UInt8>(minimum);
            file[16] = static_cast<UInt8>(maximum >> 24);
            file[17] = static_cast<UInt8>(maximum >> 16);
            file[18] = static_cast<UInt8>(maximum >> 8);
            file[19] = static_cast<UInt8>(maximum);
            for (SizeType index = 0; index < name.size() && index < 79;
                 ++index)
            {
                file[24 + index] = static_cast<UInt8>(name[index]);
            }
        };

        std::vector<UInt8> file;
        buildHeader(file, 0, 1, 2, 2, 2, 3, 0, 255, "test");
        const std::vector<UInt8> plane = {
            0xFF, 0x00, 0x00, 0xFF,
            0x00, 0xFF, 0xFF, 0x00,
            0x0A, 0x14, 0x1E, 0x28};
        file.insert(file.end(), plane.begin(), plane.end());

        SgiImage image;
        CHECK(SgiCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Width == 2 && image.Height == 2);
        CHECK(image.Channels == 3 && image.BytesPerChannel == 1);
        CHECK(image.MinValue == 0 && image.MaxValue == 255);
        CHECK(image.Name == "test");
        CHECK(image.Pixels == std::vector<UInt16>(
                                    {255, 0, 10, 0, 255, 20,
                                     0, 255, 30, 255, 0, 40}));

        std::vector<UInt8> encoded;
        CHECK(SgiCodec::Encode(image, encoded));
        CHECK(encoded == file);

        std::vector<UInt8> rgba;
        buildHeader(rgba, 0, 2, 3, 1, 1, 4, 0, 65535, "rgba");
        const std::vector<UInt8> pixel = {0x12, 0x34, 0x56, 0x78,
                                          0x9A, 0xBC, 0xDE, 0xF0};
        rgba.insert(rgba.end(), pixel.begin(), pixel.end());
        CHECK(SgiCodec::Decode(rgba.data(), rgba.size(), image));
        CHECK(image.Channels == 4 && image.BytesPerChannel == 2);
        CHECK(image.Pixels == std::vector<UInt16>(
                                    {0x1234, 0x5678, 0x9ABC, 0xDEF0}));
    }

    CHECK_SECTION("本体356 / SGI RLE 行解码");
    {
        std::vector<UInt8> file;
        file.assign(512, 0);
        file[0] = 0x01;
        file[1] = 0xDA;
        file[2] = 1;
        file[3] = 1;
        file[4] = 0x00;
        file[5] = 0x01;
        file[6] = 0x00;
        file[7] = 0x04;
        file[8] = 0x00;
        file[9] = 0x02;
        file[10] = 0x00;
        file[11] = 0x01;
        file[19] = 255;
        for (SizeType index = 0; index < 3; ++index)
        {
            file[24 + index] = static_cast<UInt8>("rle"[index]);
        }
        const SizeType tableStart = 512;
        const SizeType dataStart = tableStart + 16;
        const auto writeUInt32 = [](std::vector<UInt8>& target,
                                    SizeType offset, UInt32 value)
        {
            target[offset] = static_cast<UInt8>(value >> 24);
            target[offset + 1] = static_cast<UInt8>(value >> 16);
            target[offset + 2] = static_cast<UInt8>(value >> 8);
            target[offset + 3] = static_cast<UInt8>(value);
        };
        file.resize(dataStart, 0);
        writeUInt32(file, tableStart, static_cast<UInt32>(dataStart));
        writeUInt32(file, tableStart + 4, 5);
        writeUInt32(file, tableStart + 8, static_cast<UInt32>(dataStart + 5));
        writeUInt32(file, tableStart + 12, 5);
        const std::vector<UInt8> rle = {0x04, 1, 2, 3, 4,
                                        0x82, 9, 0x02, 7, 8};
        file.insert(file.end(), rle.begin(), rle.end());

        SgiImage image;
        CHECK(SgiCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Width == 4 && image.Height == 2);
        CHECK(image.Channels == 1 && image.Name == "rle");
        CHECK(image.Pixels == std::vector<UInt16>(
                                    {1, 2, 3, 4, 9, 9, 7, 8}));

        std::vector<UInt8> relative = file;
        writeUInt32(relative, tableStart, 0);
        writeUInt32(relative, tableStart + 8, 5);
        CHECK(SgiCodec::Decode(relative.data(), relative.size(), image));
        CHECK(image.Pixels == std::vector<UInt16>(
                                    {1, 2, 3, 4, 9, 9, 7, 8}));
    }

    CHECK_SECTION("本体356 / SGI 非法输入");
    {
        SgiImage image;
        std::vector<UInt8> file(512, 0);
        CHECK(!SgiCodec::Decode(nullptr, 512, image));
        CHECK(!SgiCodec::Decode(file.data(), file.size(), image));
        auto good = [](std::vector<UInt8>& data)
        {
            data.assign(512 + 1, 0);
            data[0] = 0x01;
            data[1] = 0xDA;
            data[3] = 1;
            data[5] = 1;
            data[7] = 1;
            data[9] = 1;
            data[11] = 1;
            data[19] = 255;
        };
        good(file);
        CHECK(SgiCodec::Decode(file.data(), file.size(), image));
        file[2] = 2;
        CHECK(!SgiCodec::Decode(file.data(), file.size(), image));
        file[2] = 0;
        file[3] = 3;
        CHECK(!SgiCodec::Decode(file.data(), file.size(), image));
        file[3] = 1;
        file[4] = 0;
        file[5] = 0;
        CHECK(!SgiCodec::Decode(file.data(), file.size(), image));
        file[5] = 4;
        CHECK(!SgiCodec::Decode(file.data(), file.size(), image));
        file[5] = 1;
        file[11] = 3;
        CHECK(!SgiCodec::Decode(file.data(), file.size(), image));
        file[11] = 1;
        file[16] = 0;
        file[17] = 0;
        file[18] = 1;
        file[19] = 0;
        CHECK(!SgiCodec::Decode(file.data(), file.size(), image));
        file[16] = 0;
        file[17] = 0;
        file[18] = 0;
        file[19] = 200;
        file[105] = 1;
        CHECK(!SgiCodec::Decode(file.data(), file.size(), image));
        file[105] = 0;
        good(file);
        file.pop_back();
        CHECK(!SgiCodec::Decode(file.data(), file.size(), image));
        good(file);
        file.push_back(0);
        CHECK(!SgiCodec::Decode(file.data(), file.size(), image));

        SgiImage output;
        output.Width = 1;
        output.Height = 1;
        output.Channels = 3;
        output.Pixels = {1, 2, 3};
        std::vector<UInt8> bytes;
        CHECK(SgiCodec::Encode(output, bytes));
        output.Channels = 5;
        output.Pixels.assign(5, 0);
        CHECK(!SgiCodec::Encode(output, bytes));
        output.Channels = 1;
        output.Pixels = {256};
        CHECK(!SgiCodec::Encode(output, bytes));
        output.Pixels = {255};
        output.Width = 0;
        CHECK(!SgiCodec::Encode(output, bytes));
        output.Width = 1;
        output.BytesPerChannel = 3;
        CHECK(!SgiCodec::Encode(output, bytes));
        output.BytesPerChannel = 1;
        output.Pixels = {1, 2};
        CHECK(!SgiCodec::Encode(output, bytes));
    }

    CHECK_SECTION("本体356 / SIP 典型请求与响应");
    {
        const std::string request =
            "REGISTER sip:registrar.example.com SIP/2.0\r\n"
            "Via: SIP/2.0/UDP 192.0.2.1:5060;branch=z9hG4bK776\r\n"
            "Max-Forwards: 70\r\n"
            "From: Alice <sip:alice@example.com>;tag=1928301774\r\n"
            "To: Alice <sip:alice@example.com>\r\n"
            "Call-ID: a84b4c76e66710\r\n"
            "CSeq: 314159 REGISTER\r\n"
            "Contact: <sip:alice@192.0.2.1>\r\n"
            "Content-Length: 0\r\n"
            "\r\n";
        SipMessage message;
        CHECK(SipCodec::Parse(request, message));
        CHECK(message.IsRequest);
        CHECK(message.Method == "REGISTER");
        CHECK(message.RequestUri == "sip:registrar.example.com");
        CHECK(message.Version == "SIP/2.0");
        CHECK(message.Headers.size() == 8);
        CHECK(message.Body.empty());
        const std::string* callId = SipCodec::FindHeader(message, "call-id");
        CHECK(callId != nullptr && *callId == "a84b4c76e66710");
        CHECK(SipCodec::FindHeader(message, "Content-length") != nullptr);
        CHECK(SipCodec::FindHeader(message, "Expires") == nullptr);
        const std::string* from = SipCodec::FindHeader(message, "FROM");
        CHECK(from != nullptr
              && from->find("tag=1928301774") != std::string::npos);

        const std::string response =
            "SIP/2.0 200 OK\r\n"
            "Via: SIP/2.0/UDP 192.0.2.1:5060;branch=z9hG4bK776\r\n"
            "Via: SIP/2.0/TCP 198.51.100.2:5070;branch=z9hG4bK777\r\n"
            "From: Alice <sip:alice@example.com>;tag=1928301774\r\n"
            "To: Alice <sip:alice@example.com>;tag=314159265\r\n"
            "Call-ID: a84b4c76e66710\r\n"
            "CSeq: 314159 REGISTER\r\n"
            "Content-Length: 0\r\n"
            "\r\n";
        CHECK(SipCodec::Parse(response, message));
        CHECK(!message.IsRequest);
        CHECK(message.StatusCode == 200);
        CHECK(message.ReasonPhrase == "OK");
        CHECK(SipCodec::FindHeaders(message, "via").size() == 2);
        CHECK(SipCodec::FindHeader(message, "to")->find("tag=314159265")
              != std::string::npos);

        std::string formatted;
        CHECK(SipCodec::Format(message, formatted));
        SipMessage again;
        CHECK(SipCodec::Parse(formatted, again));
        CHECK(!again.IsRequest && again.StatusCode == 200);
        CHECK(again.ReasonPhrase == "OK");
        CHECK(again.Headers.size() == message.Headers.size());

        SipMessage requestAgain;
        CHECK(SipCodec::Parse(request, requestAgain));
        CHECK(SipCodec::Format(requestAgain, formatted));
        CHECK(SipCodec::Parse(formatted, again));
        CHECK(again.IsRequest && again.Method == "REGISTER");
        CHECK(again.RequestUri == "sip:registrar.example.com");
        CHECK(again.Headers.size() == 8);
    }

    CHECK_SECTION("本体356 / SIP 正文与折行");
    {
        const std::string messageText =
            "MESSAGE sip:bob@example.com SIP/2.0\r\n"
            "Content-Type: text/plain\r\n"
            "Subject: I know you're\r\n"
            "\tthere\r\n"
            "Content-Length: 5\r\n"
            "\r\n"
            "hello";
        SipMessage message;
        CHECK(SipCodec::Parse(messageText, message));
        CHECK(message.Body
              == std::vector<UInt8>({'h', 'e', 'l', 'l', 'o'}));
        const std::string* subject = SipCodec::FindHeader(message, "subject");
        CHECK(subject != nullptr && *subject == "I know you're there");

        SipMessage outgoing;
        outgoing.Method = "MESSAGE";
        outgoing.RequestUri = "sip:bob@example.com";
        outgoing.Headers.push_back({"Content-Type", "text/plain"});
        outgoing.Body = {'o', 'k'};
        std::string formatted;
        CHECK(SipCodec::Format(outgoing, formatted));
        CHECK(formatted.find("Content-Length: 2\r\n") != std::string::npos);
        SipMessage parsed;
        CHECK(SipCodec::Parse(formatted, parsed));
        CHECK(parsed.Body == std::vector<UInt8>({'o', 'k'}));

        SipMessage emptyReason;
        CHECK(SipCodec::Parse("SIP/2.0 481\r\n\r\n", emptyReason));
        CHECK(emptyReason.StatusCode == 481);
        CHECK(emptyReason.ReasonPhrase.empty());
    }

    CHECK_SECTION("本体356 / SIP 非法输入");
    {
        SipMessage message;
        CHECK(!SipCodec::Parse("", message));
        CHECK(!SipCodec::Parse(std::string(65536, 'A'), message));
        CHECK(!SipCodec::Parse("REGISTER sip:x\r\n\r\n", message));
        CHECK(!SipCodec::Parse("REGISTER sip:x HTTP/1.1\r\n\r\n", message));
        CHECK(!SipCodec::Parse("REGISTER  sip:x SIP/2.0\r\n\r\n", message));
        CHECK(!SipCodec::Parse(" SIP/2.0 200 OK\r\n\r\n", message));
        CHECK(!SipCodec::Parse("SIP/2.0 99 Bad\r\n\r\n", message));
        CHECK(!SipCodec::Parse("SIP/2.0 700 Bad\r\n\r\n", message));
        CHECK(!SipCodec::Parse("SIP/2.0 2000 Bad\r\n\r\n", message));
        CHECK(!SipCodec::Parse("INVITE sip:x SIP/2.0\r\nBadHeader\r\n\r\n",
                               message));
        CHECK(!SipCodec::Parse("INVITE sip:x SIP/2.0\r\n: value\r\n\r\n",
                               message));
        CHECK(!SipCodec::Parse(
            "INVITE sip:x SIP/2.0\r\nBad Name: value\r\n\r\n", message));
        CHECK(!SipCodec::Parse("INVITE sip:x SIP/2.0\r\nVia: y\r\n",
                               message));
        CHECK(!SipCodec::Parse("INVITE sip:x SIP/2.0\r\n\r\nbody", message));
        CHECK(!SipCodec::Parse(
            "INVITE sip:x SIP/2.0\r\nContent-Length: 3\r\n\r\nhi",
            message));
        CHECK(!SipCodec::Parse(
            "INVITE sip:x SIP/2.0\r\nContent-Length: -1\r\n\r\n", message));
        CHECK(!SipCodec::Parse(
            "INVITE sip:x SIP/2.0\r\nContent-Length: 65536\r\n\r\n",
            message));
        std::string manyHeaders = "INVITE sip:x SIP/2.0\r\n";
        for (SizeType index = 0; index < 101; ++index)
        {
            manyHeaders += "X-Head: v\r\n";
        }
        manyHeaders += "\r\n";
        CHECK(!SipCodec::Parse(manyHeaders, message));

        std::string formatted;
        SipMessage invalid;
        CHECK(!SipCodec::Format(invalid, formatted));
        invalid.Method = "INVITE";
        invalid.RequestUri = "sip:a b";
        CHECK(!SipCodec::Format(invalid, formatted));
        invalid.RequestUri = "sip:a";
        CHECK(SipCodec::Format(invalid, formatted));
        invalid.Headers.push_back({"Bad Name", "v"});
        CHECK(!SipCodec::Format(invalid, formatted));
        invalid.Headers[0].Name = "Via";
        invalid.Headers[0].Value = "bad\nvalue";
        CHECK(!SipCodec::Format(invalid, formatted));
        invalid.Headers[0].Value = "ok";
        invalid.Body = {1};
        invalid.Headers.push_back({"Content-Length", "2"});
        CHECK(!SipCodec::Format(invalid, formatted));
        invalid.IsRequest = false;
        invalid.StatusCode = 99;
        CHECK(!SipCodec::Format(invalid, formatted));
        invalid.StatusCode = 200;
        invalid.ReasonPhrase = "bad\nreason";
        CHECK(!SipCodec::Format(invalid, formatted));
    }
}
