// ============================================================================
//  第 352 批：TFTP / 内容定义分块 / ASS 字幕（3 文件 / 10 能力）
//  oracle：TFTP 用 RFC 1350 手写字节；CDC 用覆盖/边界/确定性不变量；
//  ASS 用标准样例、文本尾逗号与格式化往返。
// ============================================================================
#include "../ASL/Net/TftpPacket.h"
#include "../ASL/Data/ContentDefinedChunking.h"
#include "../ASL/Formats/SubStationAlpha.h"

#include <cstddef>
#include <string>
#include <vector>

static void TestRound352()
{
    using ASL::SizeType;
    using ASL::Net::TftpCodec;
    using ASL::Net::TftpOpcode;
    using ASL::Net::TftpPacket;
    using ASL::Data::ContentDefinedChunk;
    using ASL::Data::ContentDefinedChunker;
    using ASL::Formats::AssCodec;
    using ASL::Formats::AssDocument;

    CHECK_SECTION("本体352 / TFTP 手工报文");
    {
        const std::vector<UInt8> rrq = {
            0, 1, 'f', 'i', 'l', 'e', 0, 'o', 'c', 't', 'e', 't', 0};
        TftpPacket packet;
        CHECK(TftpCodec::Parse(rrq.data(), rrq.size(), packet));
        CHECK(packet.Opcode == TftpOpcode::ReadRequest);
        CHECK(packet.FileName == "file");
        CHECK(packet.Mode == "octet");
        CHECK(packet.Options.empty());

        const std::vector<UInt8> ack = {0, 4, 0, 7};
        CHECK(TftpCodec::Parse(ack.data(), ack.size(), packet));
        CHECK(packet.Opcode == TftpOpcode::Acknowledge);
        CHECK(packet.Block == 7);

        const std::vector<UInt8> data = {0, 3, 0x12, 0x34, 1, 2, 3};
        CHECK(TftpCodec::Parse(data.data(), data.size(), packet));
        CHECK(packet.Opcode == TftpOpcode::Data);
        CHECK(packet.Block == 0x1234);
        CHECK(packet.Data.size() == 3);
        CHECK(packet.Data[0] == 1 && packet.Data[2] == 3);

        const std::vector<UInt8> error = {
            0, 5, 0, 2, 'f', 'i', 'l', 'e', ' ', 'n', 'o', 't', ' ', 'f',
            'o', 'u', 'n', 'd', 0};
        CHECK(TftpCodec::Parse(error.data(), error.size(), packet));
        CHECK(packet.Opcode == TftpOpcode::Error);
        CHECK(packet.ErrorCode == 2);
        CHECK(packet.ErrorMessage == "file not found");
    }

    CHECK_SECTION("本体352 / TFTP 选项与编码");
    {
        TftpPacket request;
        request.Opcode = TftpOpcode::WriteRequest;
        request.FileName = "upload.bin";
        request.Mode = "octet";
        request.Options = {{"blksize", "1024"}, {"timeout", "3"}};
        std::vector<UInt8> bytes;
        CHECK(TftpCodec::Write(request, bytes));
        TftpPacket parsed;
        CHECK(TftpCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Opcode == TftpOpcode::WriteRequest);
        CHECK(parsed.FileName == "upload.bin");
        CHECK(parsed.Options.size() == 2);
        CHECK(parsed.Options[0].first == "blksize");
        CHECK(parsed.Options[1].second == "3");

        TftpPacket data;
        data.Opcode = TftpOpcode::Data;
        data.Block = 0xABCD;
        data.Data.assign(512, 0x5A);
        CHECK(TftpCodec::Write(data, bytes));
        CHECK(bytes.size() == 516);
        CHECK(TftpCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Block == 0xABCD);
        CHECK(parsed.Data.size() == 512);

        // 空数据的 DATA 与空消息的 ERROR
        data.Data.clear();
        CHECK(TftpCodec::Write(data, bytes));
        CHECK(bytes.size() == 4);
        CHECK(TftpCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Data.empty());

        TftpPacket error;
        error.Opcode = TftpOpcode::Error;
        error.ErrorCode = 8;
        CHECK(TftpCodec::Write(error, bytes));
        CHECK(bytes.size() == 5);
        CHECK(TftpCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.ErrorMessage.empty());
    }

    CHECK_SECTION("本体352 / TFTP 非法报文");
    {
        TftpPacket packet;
        CHECK(!TftpCodec::Parse(nullptr, 4, packet));
        const UInt8 oneByte[] = {0};
        CHECK(!TftpCodec::Parse(oneByte, 1, packet));
        const UInt8 unknown[] = {0, 6, 0, 0};
        CHECK(!TftpCodec::Parse(unknown, 4, packet));
        const std::vector<UInt8> noMode = {0, 1, 'f', 0};
        CHECK(!TftpCodec::Parse(noMode.data(), noMode.size(), packet));
        const std::vector<UInt8> unterminated = {0, 1, 'f', 'i', 'l', 'e'};
        CHECK(!TftpCodec::Parse(unterminated.data(), unterminated.size(),
                                packet));
        const std::vector<UInt8> orphanOption = {
            0, 1, 'f', 0, 'o', 'c', 't', 'e', 't', 0, 'b', 'l', 'k', 0};
        CHECK(!TftpCodec::Parse(orphanOption.data(), orphanOption.size(),
                                packet));
        const std::vector<UInt8> shortAck = {0, 4, 0};
        CHECK(!TftpCodec::Parse(shortAck.data(), shortAck.size(), packet));
        const std::vector<UInt8> longAck = {0, 4, 0, 1, 0};
        CHECK(!TftpCodec::Parse(longAck.data(), longAck.size(), packet));
        const std::vector<UInt8> badErrorCode = {0, 5, 0, 0, 'x', 0};
        CHECK(!TftpCodec::Parse(badErrorCode.data(), badErrorCode.size(),
                                packet));
        const std::vector<UInt8> missingTerminator = {0, 5, 0, 1, 'x'};
        CHECK(!TftpCodec::Parse(missingTerminator.data(),
                                missingTerminator.size(), packet));

        TftpPacket output;
        output.Opcode = static_cast<TftpOpcode>(9);
        std::vector<UInt8> bytes;
        CHECK(!TftpCodec::Write(output, bytes));
        output.Opcode = TftpOpcode::ReadRequest;
        output.FileName.clear();
        CHECK(!TftpCodec::Write(output, bytes));
        output.Opcode = TftpOpcode::Error;
        output.ErrorCode = 0;
        CHECK(!TftpCodec::Write(output, bytes));
        output.ErrorCode = 9;
        CHECK(!TftpCodec::Write(output, bytes));
    }

    CHECK_SECTION("本体352 / CDC 覆盖与边界");
    {
        ContentDefinedChunker::Options options;
        options.MinimumSize = 256;
        options.AverageSize = 1024;
        options.MaximumSize = 4096;
        const ContentDefinedChunker chunker(options);
        CHECK(chunker.Configuration().MinimumSize == 256);
        CHECK(chunker.Configuration().AverageSize == 1024);
        CHECK(chunker.Configuration().MaximumSize == 4096);

        std::vector<ContentDefinedChunk> chunks;
        chunker.Chunk(nullptr, 0, chunks);
        CHECK(chunks.empty());

        std::vector<UInt8> small(100, 7);
        chunker.Chunk(small.data(), small.size(), chunks);
        CHECK(chunks.size() == 1);
        CHECK(chunks[0].Offset == 0 && chunks[0].Size == 100);

        UInt32 state = 0x35203520u;
        auto next = [&state]() {
            state = state * 1664525u + 1013904223u;
            return static_cast<UInt8>(state >> 24);
        };
        std::vector<UInt8> payload(1u << 20);
        for (UInt8& byte : payload)
        {
            byte = next();
        }
        chunker.Chunk(payload.data(), payload.size(), chunks);
        CHECK(chunks.size() > 100);
        SizeType total = 0;
        for (SizeType index = 0; index < chunks.size(); ++index)
        {
            CHECK(chunks[index].Offset == total);
            CHECK(chunks[index].Size <= options.MaximumSize);
            if (index + 1 < chunks.size())
            {
                CHECK(chunks[index].Size >= options.MinimumSize);
            }
            else
            {
                CHECK(chunks[index].Size > 0);
            }
            total += chunks[index].Size;
        }
        CHECK(total == payload.size());
        const SizeType average = payload.size() / chunks.size();
        CHECK(average >= 512 && average <= 2048);

        // 确定性
        std::vector<ContentDefinedChunk> repeat;
        chunker.Chunk(payload.data(), payload.size(), repeat);
        CHECK(repeat.size() == chunks.size());
        CHECK(repeat[0].Offset == chunks[0].Offset
              && repeat[0].Size == chunks[0].Size);

        // 截断到前 64 KiB 时，前缀块与完整数据的前缀一致
        std::vector<ContentDefinedChunk> prefixChunks;
        chunker.Chunk(payload.data(), 65536, prefixChunks);
        CHECK(prefixChunks.size() > 1);
        const SizeType comparable = prefixChunks.size() - 1;
        for (SizeType index = 0; index < comparable; ++index)
        {
            CHECK(prefixChunks[index].Offset == chunks[index].Offset);
            CHECK(prefixChunks[index].Size == chunks[index].Size);
        }
    }

    CHECK_SECTION("本体352 / CDC 重复内容与参数夹取");
    {
        ContentDefinedChunker::Options low;
        low.MinimumSize = 1;
        low.AverageSize = 1;
        low.MaximumSize = 1;
        const ContentDefinedChunker clamped(low);
        CHECK(clamped.Configuration().MinimumSize == 64);
        CHECK(clamped.Configuration().AverageSize == 64);
        CHECK(clamped.Configuration().MaximumSize == 64);

        ContentDefinedChunker::Options options;
        options.MinimumSize = 128;
        options.AverageSize = 512;
        options.MaximumSize = 2048;
        const ContentDefinedChunker chunker(options);
        UInt32 state = 0x35213521u;
        std::vector<UInt8> block(16384);
        for (UInt8& byte : block)
        {
            state = state * 1664525u + 1013904223u;
            byte = static_cast<UInt8>(state >> 24);
        }
        std::vector<UInt8> doubled = block;
        doubled.insert(doubled.end(), block.begin(), block.end());
        std::vector<ContentDefinedChunk> single;
        std::vector<ContentDefinedChunk> twice;
        chunker.Chunk(block.data(), block.size(), single);
        chunker.Chunk(doubled.data(), doubled.size(), twice);
        CHECK(single.size() >= 3);
        // 完整数据中除最后一块外的边界在双份数据中同样出现
        for (SizeType index = 0; index + 1 < single.size(); ++index)
        {
            CHECK(twice[index].Offset == single[index].Offset);
            CHECK(twice[index].Size == single[index].Size);
        }
    }

    CHECK_SECTION("本体352 / ASS 解析");
    {
        const std::string text =
            "\xEF\xBB\xBF"
            "[Script Info]\r\n"
            "Title: Demo\r\n"
            "ScriptType: v4.00+\r\n"
            "\r\n"
            "[V4+ Styles]\r\n"
            "Format: Name, Fontname, Fontsize\r\n"
            "Style: Default, Arial, 20\r\n"
            "Style: Big, Times, 40\r\n"
            "\r\n"
            "[Events]\r\n"
            "Format: Layer, Start, End, Style, Name, MarginL, MarginR, "
            "MarginV, Effect, Text\r\n"
            "Dialogue: 0,0:00:01.00,0:00:04.00,Default,Bob,0,0,0,,"
            "Hello, world\r\n"
            "Comment: 0,0:00:05.00,0:00:06.00,Default,,0,0,0,,ignored\r\n";
        AssDocument document;
        CHECK(AssCodec::Parse(text, document));
        CHECK(document.ScriptInfo.size() == 2);
        CHECK(document.ScriptInfo[0].first == "Title");
        CHECK(document.ScriptInfo[0].second == "Demo");
        CHECK(document.StyleFormat.size() == 3);
        CHECK(document.StyleFormat[2] == "Fontsize");
        CHECK(document.Styles.size() == 2);
        CHECK(document.Styles[0][0] == "Default");
        CHECK(document.Styles[1][1] == "Times");
        CHECK(document.EventFormat.size() == 10);
        CHECK(document.Events.size() == 1);
        CHECK(document.Events[0][0] == "0");
        CHECK(document.Events[0][3] == "Default");
        CHECK(document.Events[0][9] == "Hello, world");

        std::string value;
        SizeType fieldIndex = 0;
        CHECK(AssCodec::FindField(document.EventFormat, "start", fieldIndex));
        CHECK(fieldIndex == 1);
        CHECK(AssCodec::Field(document.EventFormat, document.Events[0],
                              "Text", value));
        CHECK(value == "Hello, world");
        CHECK(!AssCodec::Field(document.EventFormat, document.Events[0],
                               "Missing", value));

        // 往返
        std::string formatted;
        CHECK(AssCodec::Format(document, formatted));
        AssDocument again;
        CHECK(AssCodec::Parse(formatted, again));
        CHECK(again.ScriptInfo.size() == document.ScriptInfo.size());
        CHECK(again.Styles.size() == document.Styles.size());
        CHECK(again.Events.size() == document.Events.size());
        CHECK(again.Events[0][9] == document.Events[0][9]);

        // SSA [V4 Styles] 同样接受
        const std::string ssa =
            "[Script Info]\nTitle: Old\n\n[V4 Styles]\n"
            "Format: Name, Fontname\nStyle: Default, Arial\n";
        CHECK(AssCodec::Parse(ssa, document));
        CHECK(document.StyleFormat.size() == 2);
        CHECK(document.Styles.size() == 1);
    }

    CHECK_SECTION("本体352 / ASS 非法输入");
    {
        AssDocument document;
        const char* invalid[] = {
            "[Script Info]\nNoColonHere\n",
            "[V4+ Styles]\nStyle: Default,Arial\n",
            "[V4+ Styles]\nFormat: Name, Fontname\nStyle: OnlyOne\n",
            "[Events]\nDialogue: 0,0:00:01.00\n",
            "[Events]\nFormat: Layer, Text\nDialogue: 0\n",
            "[Events]\nFormat: \nDialogue: 0\n",
            "[V4+ Styles]\nFormat: Name\nStyle: Default,Extra\n"};
        for (const char* text : invalid)
        {
            CHECK(!AssCodec::Parse(text, document));
        }

        AssDocument output;
        output.ScriptInfo.push_back({"Title", "bad\nvalue"});
        std::string formatted;
        CHECK(!AssCodec::Format(output, formatted));
        output.ScriptInfo[0].second = "ok";
        output.StyleFormat = {"Name", "Fontname"};
        output.Styles.push_back({"Default,Arial", "Arial"});
        CHECK(!AssCodec::Format(output, formatted));
        output.Styles[0][0] = "Default";
        output.EventFormat = {"Layer", "Text"};
        output.Events.push_back({"0"});
        CHECK(!AssCodec::Format(output, formatted));
        output.Events[0].push_back("Hello, world");
        CHECK(AssCodec::Format(output, formatted));
    }
}
