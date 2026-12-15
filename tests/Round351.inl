// ============================================================================
//  第 351 批：ICMP 回显 / Farbfeld / WebVTT（3 文件 / 10 能力）
//  oracle：ICMP 用反码校验和手算；Farbfeld 用 1×1 手写字节；WebVTT 用
//  标准文档、NOTE/STYLE 与格式化往返。
// ============================================================================
#include "../ASL/Net/IcmpPacket.h"
#include "../ASL/Imaging/Farbfeld.h"
#include "../ASL/Formats/WebVtt.h"

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

static void TestRound351()
{
    using ASL::SizeType;
    using ASL::Net::IcmpCodec;
    using ASL::Net::IcmpEcho;
    using ASL::Imaging::FarbfeldCodec;
    using ASL::Imaging::FarbfeldImage;
    using ASL::Formats::WebVttCodec;
    using ASL::Formats::WebVttCue;
    using ASL::Formats::WebVttDocument;

    CHECK_SECTION("本体351 / ICMP 校验和与回显");
    {
        // 08 00 00 00 00 01 00 01 + "abcd" 的反码校验和为 0x3337
        std::vector<UInt8> packet = {8, 0, 0, 0, 0, 1, 0, 1,
                                     'a', 'b', 'c', 'd'};
        CHECK(IcmpCodec::ComputeChecksum(packet.data(), packet.size())
              == 0x3337);
        const UInt16 checksum =
            IcmpCodec::ComputeChecksum(packet.data(), packet.size());
        packet[2] = static_cast<UInt8>(checksum >> 8);
        packet[3] = static_cast<UInt8>(checksum & 0xFF);
        CHECK(IcmpCodec::VerifyChecksum(packet.data(), packet.size()));

        IcmpEcho echo;
        CHECK(IcmpCodec::ParseEcho(packet.data(), packet.size(), echo));
        CHECK(!echo.Reply);
        CHECK(echo.Identifier == 1 && echo.Sequence == 1);
        CHECK(echo.Data.size() == 4);
        CHECK(echo.Data[0] == 'a' && echo.Data[3] == 'd');

        // 构造往返
        std::vector<UInt8> built;
        const std::vector<UInt8> payload = {1, 2, 3, 4, 5};
        CHECK(IcmpCodec::BuildEcho(false, 0x1234, 7, payload, built));
        CHECK(built.size() == 13);
        CHECK(built[0] == 8 && built[1] == 0);
        CHECK(built[4] == 0x12 && built[5] == 0x34);
        CHECK(IcmpCodec::VerifyChecksum(built.data(), built.size()));
        CHECK(IcmpCodec::ParseEcho(built.data(), built.size(), echo));
        CHECK(echo.Identifier == 0x1234 && echo.Sequence == 7);
        CHECK(echo.Data == payload);

        CHECK(IcmpCodec::BuildEcho(true, 9, 10, {}, built));
        CHECK(built[0] == 0);
        CHECK(IcmpCodec::ParseEcho(built.data(), built.size(), echo));
        CHECK(echo.Reply);
        CHECK(echo.Data.empty());

        // 奇数长度数据（补零参与校验）
        const std::vector<UInt8> odd = {'x', 'y', 'z'};
        CHECK(IcmpCodec::BuildEcho(false, 2, 3, odd, built));
        CHECK(IcmpCodec::VerifyChecksum(built.data(), built.size()));
        CHECK(IcmpCodec::ParseEcho(built.data(), built.size(), echo));
        CHECK(echo.Data == odd);
    }

    CHECK_SECTION("本体351 / ICMP 非法报文");
    {
        std::vector<UInt8> built;
        CHECK(IcmpCodec::BuildEcho(false, 1, 1, {1, 2, 3}, built));

        IcmpEcho echo;
        CHECK(!IcmpCodec::ParseEcho(nullptr, built.size(), echo));
        CHECK(!IcmpCodec::ParseEcho(built.data(), 7, echo));
        std::vector<UInt8> wrongType = built;
        wrongType[0] = 3;
        CHECK(!IcmpCodec::ParseEcho(wrongType.data(), wrongType.size(), echo));
        std::vector<UInt8> wrongCode = built;
        wrongCode[1] = 1;
        CHECK(!IcmpCodec::ParseEcho(wrongCode.data(), wrongCode.size(), echo));
        std::vector<UInt8> corrupt = built;
        corrupt[8] ^= 0x01;
        CHECK(!IcmpCodec::ParseEcho(corrupt.data(), corrupt.size(), echo));
        CHECK(!IcmpCodec::VerifyChecksum(corrupt.data(), corrupt.size()));
        CHECK(!IcmpCodec::VerifyChecksum(nullptr, 8));
    }

    CHECK_SECTION("本体351 / Farbfeld 手工字节");
    {
        const std::vector<UInt8> bytes = {
            'f', 'a', 'r', 'b', 'f', 'e', 'l', 'd',
            0, 0, 0, 1,  // 宽 1
            0, 0, 0, 1,  // 高 1
            0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0};
        FarbfeldImage image;
        CHECK(FarbfeldCodec::Decode(bytes.data(), bytes.size(), image));
        CHECK(image.Width == 1 && image.Height == 1);
        CHECK(image.Pixels.size() == 4);
        CHECK(image.Pixels[0] == 0x1234);
        CHECK(image.Pixels[1] == 0x5678);
        CHECK(image.Pixels[2] == 0x9ABC);
        CHECK(image.Pixels[3] == 0xDEF0);

        std::vector<UInt8> encoded;
        CHECK(FarbfeldCodec::Encode(image, encoded));
        CHECK(encoded == bytes);
    }

    CHECK_SECTION("本体351 / Farbfeld 往返与非法输入");
    {
        FarbfeldImage image;
        image.Width = 3;
        image.Height = 2;
        image.Pixels = {
            0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
            0xFFFF, 0x8000, 0x7FFF, 0, 1, 2, 3, 4, 5, 6, 7, 8};
        std::vector<UInt8> bytes;
        CHECK(FarbfeldCodec::Encode(image, bytes));
        CHECK(bytes.size() == 16 + 3 * 2 * 8);
        FarbfeldImage parsed;
        CHECK(FarbfeldCodec::Decode(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Width == 3 && parsed.Height == 2);
        CHECK(parsed.Pixels == image.Pixels);

        // 非法：坏魔数、截断、多余、零宽高、像素数组不符
        std::vector<UInt8> badMagic = bytes;
        badMagic[0] = 'F';
        CHECK(!FarbfeldCodec::Decode(badMagic.data(), badMagic.size(), parsed));
        CHECK(!FarbfeldCodec::Decode(bytes.data(), bytes.size() - 1, parsed));
        std::vector<UInt8> extra = bytes;
        extra.push_back(0);
        CHECK(!FarbfeldCodec::Decode(extra.data(), extra.size(), parsed));
        std::vector<UInt8> zeroWidth = bytes;
        zeroWidth[11] = 0;
        CHECK(!FarbfeldCodec::Decode(zeroWidth.data(), zeroWidth.size(),
                                     parsed));
        std::vector<UInt8> huge = bytes;
        huge[8] = 0x10;
        CHECK(!FarbfeldCodec::Decode(huge.data(), huge.size(), parsed));

        FarbfeldImage empty;
        CHECK(!FarbfeldCodec::Encode(empty, bytes));
        FarbfeldImage mismatch;
        mismatch.Width = 2;
        mismatch.Height = 2;
        mismatch.Pixels = {0, 1, 2, 3};
        CHECK(!FarbfeldCodec::Encode(mismatch, bytes));
    }

    CHECK_SECTION("本体351 / WebVTT 解析");
    {
        const std::string text =
            "WEBVTT\r\n\r\n"
            "00:00:01.000 --> 00:00:04.000\r\nHello\r\n\r\n"
            "id-2\r\n"
            "00:05.500 --> 00:08.000 line:0 position:20%\r\n"
            "World\r\nSecond Line\r\n";
        WebVttDocument document;
        CHECK(WebVttCodec::Parse(text, document));
        CHECK(document.Header.empty());
        CHECK(document.Notes.empty());
        CHECK(document.Cues.size() == 2);
        CHECK(document.Cues[0].Id.empty());
        CHECK(document.Cues[0].StartMilliseconds == 1000);
        CHECK(document.Cues[0].EndMilliseconds == 4000);
        CHECK(document.Cues[0].Text == "Hello");
        CHECK(document.Cues[1].Id == "id-2");
        CHECK(document.Cues[1].StartMilliseconds == 5500);
        CHECK(document.Cues[1].EndMilliseconds == 8000);
        CHECK(document.Cues[1].Settings == "line:0 position:20%");
        CHECK(document.Cues[1].Text == "World\nSecond Line");

        // NOTE / STYLE / 头部描述
        const std::string mixed =
            "WEBVTT - demo\n\n"
            "NOTE 这是注释\n第二行\n\n"
            "STYLE\n::cue { color: yellow }\n\n"
            "00:00:00.000 --> 00:00:01.000\nA\n";
        CHECK(WebVttCodec::Parse(mixed, document));
        CHECK(document.Header == "- demo");
        CHECK(document.Notes.size() == 1);
        CHECK(document.Notes[0] == "这是注释\n第二行");
        CHECK(document.Cues.size() == 1);
        CHECK(document.Cues[0].Text == "A");

        // 格式化往返
        std::string formatted;
        CHECK(WebVttCodec::Format(document, formatted));
        WebVttDocument again;
        CHECK(WebVttCodec::Parse(formatted, again));
        CHECK(again.Header == document.Header);
        CHECK(again.Notes.size() == document.Notes.size());
        CHECK(again.Cues.size() == document.Cues.size());
        CHECK(again.Cues[0].Text == document.Cues[0].Text);

        CHECK(WebVttCodec::FormatTime(0) == "00:00:00.000");
        CHECK(WebVttCodec::FormatTime(3723004) == "01:02:03.004");
    }

    CHECK_SECTION("本体351 / WebVTT 非法输入");
    {
        WebVttDocument document;
        const char* invalid[] = {
            "",
            "WEBVTTX\n\n",
            "WEBVTT\n\n00:00:01.000\nA\n",
            "WEBVTT\n\n00:00:01,000 --> 00:00:02.000\nA\n",
            "WEBVTT\n\n00:00:01.00 --> 00:00:02.000\nA\n",
            "WEBVTT\n\n0:00:01.000 --> 00:00:02.000\nA\n",
            "WEBVTT\n\n00:00:01.000 --> 00:00:02.000\nA\n\n"
            "id\n",
            "WEBVTT\n\n00:00:05.000 --> 00:00:01.000\nA\n",
            "WEBVTT\n\n00:00:01.000 --> \nA\n",
            "WEBVTT\n\n00:00:01.000 -> 00:00:02.000\nA\n",
            "WEBVTT\n\nid\n\n00:00:01.000 --> 00:00:02.000\nA\n",
            "WEBVTT\n\n00:61:01.000 --> 01:00:02.000\nA\n",
            "WEBVTT\n\n00:00:61.000 --> 00:01:02.000\nA\n"};
        for (const char* text : invalid)
        {
            CHECK(!WebVttCodec::Parse(text, document));
        }

        WebVttDocument output;
        output.Cues.push_back({"", 2000, 1000, "", "A"});
        std::string formatted;
        CHECK(!WebVttCodec::Format(output, formatted));
        output.Cues[0].StartMilliseconds = 0;
        output.Cues[0].Id = "bad-->id";
        CHECK(!WebVttCodec::Format(output, formatted));
        output.Cues[0].Id.clear();
        output.Cues[0].Settings = "line:0\nbad";
        CHECK(!WebVttCodec::Format(output, formatted));
        output.Cues[0].Settings.clear();
        output.Header = "bad\rheader";
        CHECK(!WebVttCodec::Format(output, formatted));
    }
}
