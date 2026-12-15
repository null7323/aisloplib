// ============================================================================
//  第 354 批：RTP / SDP / PAM（3 文件 / 10 能力）
//  oracle：RTP 用手工头与位段；SDP 用 RFC 4566 风格会话；PAM 用手写
//  RGB_ALPHA 头与数据长度边界。
// ============================================================================
#include "../ASL/Net/RtpPacket.h"
#include "../ASL/Formats/Sdp.h"
#include "../ASL/Imaging/Pam.h"

#include <cstddef>
#include <string>
#include <vector>

static void TestRound354()
{
    using ASL::SizeType;
    using ASL::Net::RtpCodec;
    using ASL::Net::RtpPacket;
    using ASL::Formats::SdpCodec;
    using ASL::Formats::SdpDocument;
    using ASL::Formats::SdpMedia;
    using ASL::Imaging::PamCodec;
    using ASL::Imaging::PamImage;

    CHECK_SECTION("本体354 / RTP 固定头");
    {
        const std::vector<UInt8> packet = {
            0x80, 0x60, 0x12, 0x34, 0x00, 0x00, 0x00, 0x01,
            0x00, 0x00, 0x00, 0x02};
        RtpPacket parsed;
        CHECK(RtpCodec::Parse(packet.data(), packet.size(), parsed));
        CHECK(!parsed.Marker && !parsed.Padding);
        CHECK(parsed.PayloadType == 96);
        CHECK(parsed.Sequence == 0x1234);
        CHECK(parsed.Timestamp == 1);
        CHECK(parsed.Ssrc == 2);
        CHECK(parsed.Csrc.empty() && parsed.Payload.empty());
        std::vector<UInt8> written;
        CHECK(RtpCodec::Write(parsed, written));
        CHECK(written == packet);

        const std::vector<UInt8> marked = {
            0x82, 0xE0, 0x00, 0x01, 0x00, 0x00, 0x00, 0x64,
            0xDE, 0xAD, 0xBE, 0xEF, 0x11, 0x11, 0x11, 0x11,
            0x22, 0x22, 0x22, 0x22, 0x68, 0x69};
        CHECK(RtpCodec::Parse(marked.data(), marked.size(), parsed));
        CHECK(parsed.Marker);
        CHECK(parsed.PayloadType == 96);
        CHECK(parsed.Ssrc == 0xDEADBEEFu);
        CHECK(parsed.Csrc.size() == 2);
        CHECK(parsed.Csrc[0] == 0x11111111u);
        CHECK(parsed.Csrc[1] == 0x22222222u);
        CHECK(parsed.Payload == std::vector<UInt8>({'h', 'i'}));
        CHECK(RtpCodec::Write(parsed, written));
        CHECK(written == marked);
    }

    CHECK_SECTION("本体354 / RTP 扩展与填充");
    {
        const std::vector<UInt8> extended = {
            0x90, 0x60, 0x00, 0x07, 0x00, 0x00, 0x00, 0x08,
            0x00, 0x00, 0x00, 0x09, 0xBE, 0xDE, 0x00, 0x01,
            0x12, 0x34, 0x56, 0x78};
        RtpPacket parsed;
        CHECK(RtpCodec::Parse(extended.data(), extended.size(), parsed));
        CHECK(parsed.ExtensionProfile == 0xBEDE);
        CHECK(parsed.ExtensionData.size() == 1);
        CHECK(parsed.ExtensionData[0] == 0x12345678u);
        CHECK(parsed.Payload.empty());
        std::vector<UInt8> written;
        CHECK(RtpCodec::Write(parsed, written));
        CHECK(written == extended);

        const std::vector<UInt8> padded = {
            0xA0, 0x60, 0x01, 0x02, 0x00, 0x00, 0x00, 0x03,
            0x00, 0x00, 0x00, 0x04, 'a', 'b', 0x03, 0x03, 0x03};
        CHECK(RtpCodec::Parse(padded.data(), padded.size(), parsed));
        CHECK(parsed.Padding && parsed.PaddingCount == 3);
        CHECK(parsed.Payload == std::vector<UInt8>({'a', 'b'}));
        CHECK(RtpCodec::Write(parsed, written));
        CHECK(written == padded);
    }

    CHECK_SECTION("本体354 / RTP 非法报文");
    {
        RtpPacket packet;
        CHECK(!RtpCodec::Parse(nullptr, 12, packet));
        const std::vector<UInt8> shortPacket(11, 0);
        CHECK(!RtpCodec::Parse(shortPacket.data(), shortPacket.size(), packet));
        const std::vector<UInt8> badVersion = {
            0x40, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        CHECK(!RtpCodec::Parse(badVersion.data(), badVersion.size(), packet));
        const std::vector<UInt8> missingCsrc = {
            0x81, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        CHECK(!RtpCodec::Parse(missingCsrc.data(), missingCsrc.size(), packet));
        const std::vector<UInt8> badExtension = {
            0x90, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xBE, 0xDE, 0x00};
        CHECK(!RtpCodec::Parse(badExtension.data(), badExtension.size(),
                               packet));
        const std::vector<UInt8> longExtension = {
            0x90, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xBE, 0xDE, 0x00,
            0x02};
        CHECK(!RtpCodec::Parse(longExtension.data(), longExtension.size(),
                               packet));
        const std::vector<UInt8> zeroPadding = {
            0xA0, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x00};
        CHECK(!RtpCodec::Parse(zeroPadding.data(), zeroPadding.size(), packet));
        const std::vector<UInt8> overPadding = {
            0xA0, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'a', 0x05};
        CHECK(!RtpCodec::Parse(overPadding.data(), overPadding.size(), packet));

        std::vector<UInt8> output;
        RtpPacket invalid;
        invalid.PayloadType = 128;
        CHECK(!RtpCodec::Write(invalid, output));
        invalid.PayloadType = 0;
        invalid.Csrc.assign(16, 1);
        CHECK(!RtpCodec::Write(invalid, output));
        invalid.Csrc.clear();
        invalid.Padding = true;
        CHECK(!RtpCodec::Write(invalid, output));
        invalid.Padding = false;
        invalid.Payload.assign(65535, 0);
        CHECK(!RtpCodec::Write(invalid, output));
    }

    CHECK_SECTION("本体354 / SDP 会话解析");
    {
        const std::string text =
            "v=0\r\n"
            "o=jdoe 2890844526 2890842807 IN IP4 10.47.16.5\r\n"
            "s=SDP Seminar\r\n"
            "c=IN IP4 224.2.1.1/127\r\n"
            "t=0 0\r\n"
            "m=audio 49170 RTP/AVP 0\r\n"
            "a=rtpmap:0 PCMU/8000\r\n"
            "m=video 51372/2 RTP/AVP 99 100\r\n"
            "a=rtpmap:99 H263-2000/90000\r\n";
        SdpDocument document;
        CHECK(SdpCodec::Parse(text, document));
        CHECK(document.SessionLines.size() == 4);
        CHECK(document.SessionLines[0].first == 'o');
        CHECK(document.SessionLines[2].first == 'c');
        CHECK(document.Media.size() == 2);
        CHECK(document.Media[0].Type == "audio");
        CHECK(document.Media[0].Port == 49170);
        CHECK(document.Media[0].PortCount == 1);
        CHECK(document.Media[0].Protocol == "RTP/AVP");
        CHECK(document.Media[0].Formats == std::vector<std::string>({"0"}));
        CHECK(document.Media[0].Lines.size() == 1);
        CHECK(document.Media[0].Lines[0].first == 'a');
        CHECK(document.Media[1].Type == "video");
        CHECK(document.Media[1].PortCount == 2);
        CHECK(document.Media[1].Formats
              == std::vector<std::string>({"99", "100"}));

        std::string formatted;
        CHECK(SdpCodec::Format(document, formatted));
        SdpDocument again;
        CHECK(SdpCodec::Parse(formatted, again));
        CHECK(again.SessionLines.size() == document.SessionLines.size());
        CHECK(again.Media.size() == 2);
        CHECK(again.Media[1].PortCount == 2);
        CHECK(again.Media[0].Lines[0].second
              == document.Media[0].Lines[0].second);
    }

    CHECK_SECTION("本体354 / SDP 非法输入");
    {
        SdpDocument document;
        const char* invalid[] = {
            "",
            "s=NoVersion\r\n",
            "v=1\r\ns=x\r\n",
            "v=0\r\nbroken\r\n",
            "v=0\r\nV=0\r\n",
            "v=0\r\ns=x\r\nv=0\r\n",
            "v=0\r\ns=\r\n",
            "v=0\r\nm=audio 1\r\n",
            "v=0\r\nm=audio 65536 RTP/AVP 0\r\n",
            "v=0\r\nm=audio 1/0 RTP/AVP 0\r\n",
            "v=0\r\nm=audio 1 RTP/AVP\r\n",
            "v=0\r\nm=audio  1 RTP/AVP 0\r\n",
            "s=x\r\nv=0\r\n"};
        for (const char* text : invalid)
        {
            CHECK(!SdpCodec::Parse(text, document));
        }

        SdpDocument output;
        output.SessionLines.push_back({'O', "x"});
        std::string formatted;
        CHECK(!SdpCodec::Format(output, formatted));
        output.SessionLines[0] = {'o', "x\r\nbad"};
        CHECK(!SdpCodec::Format(output, formatted));
        output.SessionLines[0] = {'o', "x"};
        SdpMedia media;
        media.Type = "audio";
        media.PortCount = 0;
        output.Media.push_back(media);
        CHECK(!SdpCodec::Format(output, formatted));
        output.Media[0].PortCount = 1;
        CHECK(!SdpCodec::Format(output, formatted));  // 无格式
        output.Media[0].Formats.push_back("0");
        output.Media[0].Type = "bad type";
        CHECK(!SdpCodec::Format(output, formatted));
        output.Media[0].Type = "audio";
        output.Media[0].Protocol = "RTP/AVP";
        CHECK(SdpCodec::Format(output, formatted));
    }

    CHECK_SECTION("本体354 / PAM 手工头");
    {
        std::vector<UInt8> bytes;
        const std::string header =
            "P7\r\nWIDTH 1\r\nHEIGHT 1\r\nDEPTH 4\r\nMAXVAL 255\r\n"
            "TUPLTYPE RGB_ALPHA\r\nENDHDR\r\n";
        bytes.assign(header.begin(), header.end());
        bytes.insert(bytes.end(), {1, 2, 3, 4});
        PamImage image;
        CHECK(PamCodec::Decode(bytes.data(), bytes.size(), image));
        CHECK(image.Width == 1 && image.Height == 1 && image.Depth == 4);
        CHECK(image.MaxVal == 255);
        CHECK(image.TupleType == "RGB_ALPHA");
        CHECK(image.Data == std::vector<UInt8>({1, 2, 3, 4}));
        std::vector<UInt8> encoded;
        CHECK(PamCodec::Encode(image, encoded));
        CHECK(encoded == bytes);

        // 注释、小写键与 LF
        const std::string mixed =
            "P7\n# a comment\nwidth 2\nHEIGHT 1\nDEPTH 3\nmaxval 255\n"
            "ENDHDR\n";
        std::vector<UInt8> mixedBytes(mixed.begin(), mixed.end());
        mixedBytes.insert(mixedBytes.end(), {9, 8, 7, 6, 5, 4});
        CHECK(PamCodec::Decode(mixedBytes.data(), mixedBytes.size(), image));
        CHECK(image.Width == 2 && image.Height == 1 && image.Depth == 3);
        CHECK(image.TupleType.empty());
        CHECK(image.Data[0] == 9 && image.Data[5] == 4);
    }

    CHECK_SECTION("本体354 / PAM 往返与非法输入");
    {
        PamImage image;
        image.Width = 3;
        image.Height = 2;
        image.Depth = 3;
        image.MaxVal = 255;
        image.TupleType = "RGB";
        image.Data = {1, 2, 3, 4, 5, 6, 7, 8, 9,
                      10, 11, 12, 13, 14, 15, 16, 17, 18};
        std::vector<UInt8> bytes;
        CHECK(PamCodec::Encode(image, bytes));
        PamImage parsed;
        CHECK(PamCodec::Decode(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Width == 3 && parsed.Height == 2);
        CHECK(parsed.TupleType == "RGB");
        CHECK(parsed.Data == image.Data);

        std::vector<UInt8> bad = bytes;
        bad[0] = 'Q';
        CHECK(!PamCodec::Decode(bad.data(), bad.size(), parsed));
        CHECK(!PamCodec::Decode(bytes.data(), bytes.size() - 1, parsed));
        bad = bytes;
        bad.push_back(0);
        CHECK(!PamCodec::Decode(bad.data(), bad.size(), parsed));

        const char* headers[] = {
            "P7\r\nHEIGHT 1\r\nDEPTH 3\r\nMAXVAL 255\r\nENDHDR\r\n",
            "P7\r\nWIDTH 1\r\nWIDTH 1\r\nHEIGHT 1\r\nDEPTH 3\r\n"
            "MAXVAL 255\r\nENDHDR\r\n",
            "P7\r\nWIDTH 1\r\nHEIGHT 1\r\nDEPTH 3\r\nMAXVAL 256\r\n"
            "ENDHDR\r\n",
            "P7\r\nWIDTH 1\r\nHEIGHT 1\r\nDEPTH 0\r\nMAXVAL 255\r\n"
            "ENDHDR\r\n",
            "P7\r\nWIDTH 1\r\nHEIGHT 1\r\nDEPTH 17\r\nMAXVAL 255\r\n"
            "ENDHDR\r\n",
            "P7\r\nWIDTH 1\r\nHEIGHT 1\r\nDEPTH 3\r\nMAXVAL 255\r\n"
            "UNKNOWN 1\r\nENDHDR\r\n",
            "P7\r\nWIDTH 1\r\nHEIGHT 1\r\nDEPTH 3\r\nMAXVAL 255\r\n"
            "TUPLTYPE RGB ALPHA\r\nENDHDR\r\n",
            "P7\r\nWIDTH 0\r\nHEIGHT 1\r\nDEPTH 3\r\nMAXVAL 255\r\n"
            "ENDHDR\r\n",
            "P7\r\nWIDTH 1\r\nHEIGHT 1\r\nDEPTH 3\r\nMAXVAL 255\r\n"};
        for (const char* header : headers)
        {
            const std::vector<UInt8> candidate(header,
                                               header + std::char_traits<char>::
                                                            length(header));
            CHECK(!PamCodec::Decode(candidate.data(), candidate.size(),
                                    parsed));
        }

        PamImage empty;
        CHECK(!PamCodec::Encode(empty, bytes));
        PamImage mismatch;
        mismatch.Width = 2;
        mismatch.Height = 2;
        mismatch.Depth = 3;
        mismatch.Data = {1, 2, 3};
        CHECK(!PamCodec::Encode(mismatch, bytes));
        mismatch.Width = 1;
        mismatch.Height = 1;
        mismatch.Depth = 1;
        mismatch.Data = {1};
        mismatch.TupleType = "BAD TYPE";
        CHECK(!PamCodec::Encode(mismatch, bytes));
    }
}
