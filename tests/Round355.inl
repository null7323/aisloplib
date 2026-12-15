// ============================================================================
//  第 355 批：CoAP / IRC / M3U（3 文件 / 10 能力）
//  oracle：CoAP 用 RFC 7252 GET 手工字节；IRC 用典型协议行；M3U 用 HLS
//  播放列表与格式往返。
// ============================================================================
#include "../ASL/Net/CoapMessage.h"
#include "../ASL/Net/IrcMessage.h"
#include "../ASL/Formats/M3u.h"

#include <cstddef>
#include <string>
#include <vector>

static void TestRound355()
{
    using ASL::SizeType;
    using ASL::Net::CoapCodec;
    using ASL::Net::CoapMessage;
    using ASL::Net::CoapOption;
    using ASL::Net::CoapType;
    using ASL::Net::IrcCodec;
    using ASL::Net::IrcMessage;
    using ASL::Formats::M3uCodec;
    using ASL::Formats::M3uEntry;
    using ASL::Formats::M3uPlaylist;

    CHECK_SECTION("本体355 / CoAP RFC 7252 手工报文");
    {
        const std::vector<UInt8> request = {
            0x40, 0x01, 0x7D, 0x34,
            0xB4, 'w', 'e', 'l', 'l',
            0x06, '-', 'k', 'n', 'o', 'w', 'n',
            0x04, 'c', 'o', 'r', 'e'};
        CoapMessage message;
        CHECK(CoapCodec::Parse(request.data(), request.size(), message));
        CHECK(message.Type == CoapType::Confirmable);
        CHECK(message.Code == 1);
        CHECK(message.MessageId == 0x7D34);
        CHECK(message.Token.empty());
        CHECK(message.Options.size() == 3);
        CHECK(message.Options[0].Number == 11);
        CHECK(message.Options[0].Value
              == std::vector<UInt8>({'w', 'e', 'l', 'l'}));
        CHECK(message.Options[1].Value.size() == 6);
        CHECK(message.Options[2].Value
              == std::vector<UInt8>({'c', 'o', 'r', 'e'}));
        CHECK(message.Payload.empty());
        std::vector<UInt8> written;
        CHECK(CoapCodec::Write(message, written));
        CHECK(written == request);

        const CoapOption* option = nullptr;
        CHECK(CoapCodec::FindOption(message, 11, option));
        CHECK(option->Value[0] == 'w');
        CHECK(!CoapCodec::FindOption(message, 12, option));
    }

    CHECK_SECTION("本体355 / CoAP 令牌、扩展与负载");
    {
        CoapMessage message;
        message.Type = CoapType::NonConfirmable;
        message.Code = 0x45;
        message.MessageId = 0x7D35;
        message.Payload = {'h', 'i'};
        std::vector<UInt8> bytes;
        CHECK(CoapCodec::Write(message, bytes));
        CHECK(bytes.size() == 7);
        CHECK(bytes[0] == 0x50 && bytes[1] == 0x45);
        CHECK(bytes[4] == 0xFF && bytes[5] == 'h' && bytes[6] == 'i');
        CoapMessage parsed;
        CHECK(CoapCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Payload == std::vector<UInt8>({'h', 'i'}));

        CoapMessage extended;
        extended.Type = CoapType::Acknowledgment;
        extended.Code = 0x45;
        extended.MessageId = 1;
        extended.Token = {1, 2, 3, 4, 5, 6, 7, 8};
        CoapOption first;
        first.Number = 300;
        first.Value.assign(20, 0x5A);
        CoapOption second;
        second.Number = 12;
        second.Value = {9, 8};
        extended.Options = {first, second};
        CHECK(CoapCodec::Write(extended, bytes));
        CHECK(bytes[0] == 0x68);
        CHECK(bytes[4] == 1 && bytes[11] == 8);
        CHECK(bytes[12] == 0xC2);  // 排序后首选项 12、长度 2
        CHECK(CoapCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Type == CoapType::Acknowledgment);
        CHECK(parsed.Token.size() == 8);
        CHECK(parsed.Options.size() == 2);
        CHECK(parsed.Options[0].Number == 12);
        CHECK(parsed.Options[1].Number == 300);
        CHECK(parsed.Options[1].Value.size() == 20);
        CHECK(parsed.Options[1].Value[19] == 0x5A);

        CoapMessage empty;
        empty.Type = CoapType::Reset;
        empty.Code = 0;
        empty.MessageId = 9;
        CHECK(CoapCodec::Write(empty, bytes));
        CHECK(bytes.size() == 4 && bytes[0] == 0x70);
        CHECK(CoapCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Code == 0 && parsed.MessageId == 9);
    }

    CHECK_SECTION("本体355 / CoAP 非法报文");
    {
        CoapMessage message;
        CHECK(!CoapCodec::Parse(nullptr, 4, message));
        const std::vector<UInt8> shortHeader = {0x40, 0x01, 0x00};
        CHECK(!CoapCodec::Parse(shortHeader.data(), shortHeader.size(),
                                message));
        std::vector<UInt8> badVersion = {0x80, 0x01, 0x00, 0x01};
        CHECK(!CoapCodec::Parse(badVersion.data(), badVersion.size(), message));
        std::vector<UInt8> badTokenLength = {0x49, 0x01, 0x00, 0x01};
        CHECK(!CoapCodec::Parse(badTokenLength.data(), badTokenLength.size(),
                                message));
        std::vector<UInt8> truncatedToken = {0x41, 0x01, 0x00, 0x01};
        CHECK(!CoapCodec::Parse(truncatedToken.data(),
                                truncatedToken.size(), message));
        std::vector<UInt8> deltaReserved = {0x40, 0x01, 0x00, 0x01, 0xF0};
        CHECK(!CoapCodec::Parse(deltaReserved.data(), deltaReserved.size(),
                                message));
        std::vector<UInt8> lengthReserved = {0x40, 0x01, 0x00, 0x01, 0x0F};
        CHECK(!CoapCodec::Parse(lengthReserved.data(), lengthReserved.size(),
                                message));
        std::vector<UInt8> deltaTruncated = {0x40, 0x01, 0x00, 0x01, 0xD0};
        CHECK(!CoapCodec::Parse(deltaTruncated.data(),
                                deltaTruncated.size(), message));
        std::vector<UInt8> lengthTruncated = {0x40, 0x01, 0x00, 0x01, 0x0D};
        CHECK(!CoapCodec::Parse(lengthTruncated.data(),
                                lengthTruncated.size(), message));
        std::vector<UInt8> markerOnly = {0x40, 0x01, 0x00, 0x01, 0xFF};
        CHECK(!CoapCodec::Parse(markerOnly.data(), markerOnly.size(), message));
        std::vector<UInt8> emptyWithPayload = {
            0x40, 0x00, 0x00, 0x01, 0xFF, 1};
        CHECK(!CoapCodec::Parse(emptyWithPayload.data(),
                                emptyWithPayload.size(), message));
        std::vector<UInt8> emptyWithToken = {0x41, 0x00, 0x00, 0x01, 0xAA};
        CHECK(!CoapCodec::Parse(emptyWithToken.data(),
                                emptyWithToken.size(), message));

        std::vector<UInt8> bytes;
        CoapMessage invalid;
        invalid.Token.assign(9, 0);
        CHECK(!CoapCodec::Write(invalid, bytes));
        invalid.Token.clear();
        invalid.Payload = {1};
        CHECK(!CoapCodec::Write(invalid, bytes));
        invalid.Payload.clear();
        invalid.Code = 1;
        CoapOption huge;
        huge.Number = 0x10000;
        invalid.Options = {huge};
        CHECK(!CoapCodec::Write(invalid, bytes));
        huge.Number = 1;
        huge.Value.assign(65805, 0);
        invalid.Options = {huge};
        CHECK(!CoapCodec::Write(invalid, bytes));
        invalid.Options.clear();
        invalid.Type = static_cast<CoapType>(4);
        CHECK(!CoapCodec::Write(invalid, bytes));
    }

    CHECK_SECTION("本体355 / IRC 行解析");
    {
        IrcMessage message;
        CHECK(IrcCodec::Parse(
            ":nick!user@host PRIVMSG #chan :Hello world\r\n", message));
        CHECK(message.Prefix == "nick!user@host");
        CHECK(message.Command == "PRIVMSG");
        CHECK(message.Params.size() == 1 && message.Params[0] == "#chan");
        CHECK(message.HasTrailing);
        CHECK(message.Trailing == "Hello world");

        CHECK(IrcCodec::Parse("PING :token", message));
        CHECK(message.Prefix.empty());
        CHECK(message.Command == "PING");
        CHECK(message.Params.empty());
        CHECK(message.HasTrailing && message.Trailing == "token");

        CHECK(IrcCodec::Parse(":server 001 nick :Welcome to the network",
                              message));
        CHECK(message.Command == "001");
        CHECK(message.Params == std::vector<std::string>({"nick"}));
        CHECK(message.Trailing == "Welcome to the network");

        CHECK(IrcCodec::Parse("JOIN #a,#b", message));
        CHECK(message.Params.size() == 1);
        CHECK(!message.HasTrailing);

        CHECK(IrcCodec::Parse("PRIVMSG #c :", message));
        CHECK(message.HasTrailing && message.Trailing.empty());

        std::string formatted;
        CHECK(IrcCodec::Format(message, formatted));
        CHECK(formatted == "PRIVMSG #c :\r\n");
        IrcMessage again;
        CHECK(IrcCodec::Parse(formatted, again));
        CHECK(again.Command == "PRIVMSG");
        CHECK(again.HasTrailing && again.Trailing.empty());
    }

    CHECK_SECTION("本体355 / IRC 非法输入");
    {
        IrcMessage message;
        const char* invalid[] = {
            "",
            ":prefix",
            ": prefix cmd",
            "PRIVMSG  #c",
            " ",
            "CMD   :trailing"};
        for (const char* line : invalid)
        {
            CHECK(!IrcCodec::Parse(line, message));
        }

        const std::string longLine(513, 'A');
        CHECK(!IrcCodec::Parse(longLine, message));

        std::string formatted;
        IrcMessage output;
        output.Command = "BAD CMD";
        CHECK(!IrcCodec::Format(output, formatted));
        output.Command = "CMD";
        output.Prefix = ":bad";
        CHECK(!IrcCodec::Format(output, formatted));
        output.Prefix.clear();
        output.Params.assign(15, "p");
        output.HasTrailing = true;
        output.Trailing = "t";
        CHECK(!IrcCodec::Format(output, formatted));
        output.HasTrailing = false;
        CHECK(IrcCodec::Format(output, formatted));
        output.Params.assign(1, ":bad");
        CHECK(!IrcCodec::Format(output, formatted));
        output.Params.assign(1, "ok");
        output.HasTrailing = true;
        output.Trailing = "bad\nline";
        CHECK(!IrcCodec::Format(output, formatted));
        output.Trailing = "ok";
        output.Command.assign(511, 'C');
        CHECK(!IrcCodec::Format(output, formatted));
    }

    CHECK_SECTION("本体355 / M3U 播放列表");
    {
        const std::string text =
            "#EXTM3U\r\n"
            "#EXT-X-VERSION:3\r\n"
            "#EXT-X-TARGETDURATION:10\r\n"
            "#EXTINF:9.9,First\r\n"
            "#EXT-X-BYTERANGE:100@0\r\n"
            "seg0.ts\r\n"
            "#EXTINF:10,Second\r\n"
            "seg1.ts\r\n"
            "#EXT-X-ENDLIST\r\n";
        M3uPlaylist playlist;
        CHECK(M3uCodec::Parse(text, playlist));
        CHECK(playlist.Extended);
        CHECK(playlist.Headers.size() == 3);
        CHECK(playlist.Headers[0] == "EXT-X-VERSION:3");
        CHECK(playlist.Entries.size() == 2);
        CHECK(playlist.Entries[0].Uri == "seg0.ts");
        CHECK(playlist.Entries[0].HasDuration);
        CHECK(playlist.Entries[0].Duration > 9.89
              && playlist.Entries[0].Duration < 9.91);
        CHECK(playlist.Entries[0].Title == "First");
        CHECK(playlist.Entries[0].Tags.size() == 1);
        CHECK(playlist.Entries[0].Tags[0] == "EXT-X-BYTERANGE:100@0");
        CHECK(playlist.Entries[1].Duration == 10.0);
        CHECK(playlist.Entries[1].Title == "Second");
        CHECK(playlist.Entries[1].Tags.empty());

        std::string formatted;
        CHECK(M3uCodec::Format(playlist, formatted));
        M3uPlaylist again;
        CHECK(M3uCodec::Parse(formatted, again));
        CHECK(again.Extended);
        CHECK(again.Headers.size() == 3);
        CHECK(again.Entries.size() == 2);
        CHECK(again.Entries[0].Uri == "seg0.ts");
        CHECK(again.Entries[0].Title == "First");
        CHECK(again.Entries[0].Tags.size() == 1);
        CHECK(again.Entries[1].Duration == 10.0);

        const std::string simple = "song1.mp3\nsong2.mp3\n";
        CHECK(M3uCodec::Parse(simple, playlist));
        CHECK(!playlist.Extended);
        CHECK(playlist.Headers.empty());
        CHECK(playlist.Entries.size() == 2);
        CHECK(!playlist.Entries[0].HasDuration);
        CHECK(playlist.Entries[1].Uri == "song2.mp3");
    }

    CHECK_SECTION("本体355 / M3U 非法输入");
    {
        M3uPlaylist playlist;
        const char* invalid[] = {
            "#EXTINF:9.9,A\r\n#EXTINF:10,B\r\nuri.ts\r\n",
            "#EXTINF:9.9,A\r\n",
            "#EXTINF:,A\r\nuri.ts\r\n",
            "#EXTINF:abc,A\r\nuri.ts\r\n",
            "#EXTINF:1e3,A\r\nuri.ts\r\n",
            "#EXTINF:1.A\r\nuri.ts\r\n"};
        for (const char* text : invalid)
        {
            CHECK(!M3uCodec::Parse(text, playlist));
        }

        std::string formatted;
        M3uPlaylist output;
        output.Entries.push_back({"", false, 0.0, "", {}});
        CHECK(!M3uCodec::Format(output, formatted));
        output.Entries[0].Uri = "a.ts";
        CHECK(M3uCodec::Format(output, formatted));
        output.Entries[0].Uri = "bad\nuri";
        CHECK(!M3uCodec::Format(output, formatted));
        output.Entries[0].Uri = "a.ts";
        output.Entries[0].HasDuration = true;
        output.Entries[0].Title = "bad\ntitle";
        CHECK(!M3uCodec::Format(output, formatted));
        output.Entries[0].Title = "ok";
        output.Headers.push_back("");
        CHECK(!M3uCodec::Format(output, formatted));
        output.Headers[0] = "EXT-X-ENDLIST";
        output.Entries[0].Duration = 1.5;
        CHECK(M3uCodec::Format(output, formatted));
        CHECK(formatted.find("#EXTINF:1.5,ok") != std::string::npos);
    }
}
