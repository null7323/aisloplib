// ============================================================================
//  第 349 批：RADIUS / 顺序锁 / SubRip（3 文件 / 10 能力）
//  oracle：RADIUS 用 RFC 2865 风格手工字节与属性边界；顺序锁用单写多读
//  一致性压力；SubRip 用标准两段、LF/BOM/点号与格式化往返。
// ============================================================================
#include "../ASL/Net/RadiusPacket.h"
#include "../ASL/Threading/SequenceLock.h"
#include "../ASL/Formats/SubRip.h"

#include <atomic>
#include <cstddef>
#include <string>
#include <thread>
#include <vector>

namespace
{
    /// <summary>顺序锁测试用的成对数据。</summary>
    struct SnapshotPair349 final
    {
        ASL::UInt64 First;
        ASL::UInt64 Second;
    };
}

static void TestRound349()
{
    using ASL::SizeType;
    using ASL::Net::RadiusAttribute;
    using ASL::Net::RadiusCodec;
    using ASL::Net::RadiusPacket;
    using ASL::Threading::SequenceLock;
    using ASL::Formats::SubRipCodec;
    using ASL::Formats::SubRipCue;

    CHECK_SECTION("本体349 / RADIUS 报文解析");
    {
        std::vector<UInt8> bytes = {
            1, 7, 0, 38,  // Code=Access-Request, ID=7, Length=38
            1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
            1, 6, 'n', 'e', 'm', 'o',
            4, 6, 192, 0, 2, 1,
            5, 6, 0, 0, 4, 210};
        RadiusPacket packet;
        CHECK(RadiusCodec::Parse(bytes.data(), bytes.size(), packet));
        CHECK(packet.Code == 1);
        CHECK(packet.Identifier == 7);
        CHECK(packet.Authenticator[0] == 1);
        CHECK(packet.Authenticator[15] == 16);
        CHECK(packet.Attributes.size() == 3);
        CHECK(packet.Attributes[0].Type == 1);
        CHECK(packet.Attributes[0].Value.size() == 4);

        std::string name;
        CHECK(RadiusCodec::FindString(packet, 1, name));
        CHECK(name == "nemo");
        UInt32 value = 0;
        CHECK(RadiusCodec::FindUInt32(packet, 4, value));
        CHECK(value == 0xC0000201u);
        CHECK(RadiusCodec::FindUInt32(packet, 5, value));
        CHECK(value == 1234);
        CHECK(!RadiusCodec::FindString(packet, 2, name));

        // 多个同类型属性时取第一个
        CHECK(RadiusCodec::AddString(packet, 1, "second"));
        CHECK(RadiusCodec::FindString(packet, 1, name));
        CHECK(name == "nemo");
    }

    CHECK_SECTION("本体349 / RADIUS 编码与边界");
    {
        RadiusPacket packet;
        packet.Code = 2;
        packet.Identifier = 9;
        packet.Authenticator.fill(0xA5);
        CHECK(RadiusCodec::AddString(packet, 1, "alice"));
        CHECK(RadiusCodec::AddUInt32(packet, 5, 0x01020304u));
        std::vector<UInt8> bytes;
        CHECK(RadiusCodec::Write(packet, bytes));
        CHECK(bytes.size() == 20 + 7 + 6);
        CHECK(bytes[0] == 2 && bytes[1] == 9);
        CHECK(bytes[2] == 0 && bytes[3] == 33);
        CHECK(bytes[4] == 0xA5);
        RadiusPacket parsed;
        CHECK(RadiusCodec::Parse(bytes.data(), bytes.size(), parsed));
        CHECK(parsed.Attributes.size() == 2);
        CHECK(parsed.Attributes[0].Type == 1);
        CHECK(parsed.Attributes[1].Value.size() == 4);
        CHECK(parsed.Attributes[1].Value[0] == 1
              && parsed.Attributes[1].Value[3] == 4);

        // 253 字节值可编码，254 字节拒绝
        RadiusPacket large;
        large.Code = 1;
        CHECK(RadiusCodec::AddString(large, 33, std::string(253, 'x')));
        CHECK(RadiusCodec::Write(large, bytes));
        CHECK(bytes.size() == 20 + 255);
        RadiusPacket full;
        full.Code = 1;
        CHECK(!RadiusCodec::AddString(full, 33, std::string(254, 'x')));
        CHECK(!RadiusCodec::AddString(full, 0, "x"));
        CHECK(!RadiusCodec::AddUInt32(full, 0, 1));

        // 空值属性
        RadiusPacket empty;
        empty.Code = 1;
        CHECK(RadiusCodec::AddString(empty, 33, ""));
        CHECK(RadiusCodec::Write(empty, bytes));
        CHECK(bytes.size() == 22);
        CHECK(bytes[20] == 33 && bytes[21] == 2);
        CHECK(RadiusCodec::Parse(bytes.data(), bytes.size(), parsed));

        // 非法报文
        const std::vector<UInt8> header = {
            1, 1, 0, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            1, 2};
        CHECK(!RadiusCodec::Parse(nullptr, 22, parsed));
        CHECK(!RadiusCodec::Parse(header.data(), 19, parsed));
        std::vector<UInt8> wrongLength = header;
        wrongLength[3] = 23;
        CHECK(!RadiusCodec::Parse(wrongLength.data(), wrongLength.size(),
                                  parsed));
        std::vector<UInt8> zeroCode = header;
        zeroCode[0] = 0;
        CHECK(!RadiusCodec::Parse(zeroCode.data(), zeroCode.size(), parsed));
        std::vector<UInt8> zeroType = header;
        zeroType[20] = 0;
        CHECK(!RadiusCodec::Parse(zeroType.data(), zeroType.size(), parsed));
        std::vector<UInt8> shortAttribute = header;
        shortAttribute[21] = 1;
        CHECK(!RadiusCodec::Parse(shortAttribute.data(),
                                  shortAttribute.size(), parsed));
        std::vector<UInt8> longAttribute = header;
        longAttribute[21] = 5;
        CHECK(!RadiusCodec::Parse(longAttribute.data(), longAttribute.size(),
                                  parsed));
        std::vector<UInt8> extra = header;
        extra.push_back(9);
        extra[2] = 0;
        extra[3] = 23;
        CHECK(!RadiusCodec::Parse(extra.data(), extra.size(), parsed));

        RadiusPacket invalid;
        invalid.Code = 0;
        CHECK(!RadiusCodec::Write(invalid, bytes));
    }

    CHECK_SECTION("本体349 / 顺序锁单线程");
    {
        SequenceLock<UInt64> lock;
        UInt64 value = 12345;
        CHECK(lock.TryLoad(value));
        CHECK(value == 0);
        CHECK(!lock.IsWriting());
        lock.Store(42);
        CHECK(lock.TryLoad(value));
        CHECK(value == 42);
        CHECK(lock.Load() == 42);

        SequenceLock<UInt64> initialized(777);
        CHECK(initialized.TryLoad(value));
        CHECK(value == 777);
        CHECK(!initialized.TryLoad(value, 0));
    }

    CHECK_SECTION("本体349 / 顺序锁多线程快照");
    {
        constexpr UInt64 Total = 1000000ull;
        SequenceLock<SnapshotPair349> lock(SnapshotPair349{0, Total});
        SnapshotPair349 initial{};
        CHECK(lock.TryLoad(initial));
        CHECK(initial.First == 0 && initial.Second == Total);

        std::atomic<bool> stop{false};
        std::atomic<UInt64> reads{0};
        std::atomic<UInt64> torn{0};
        std::thread writer([&lock, &stop]() {
            for (UInt64 index = 1; index <= 50000; ++index)
            {
                lock.Store(SnapshotPair349{index, Total - index});
                if ((index % 64) == 0)
                {
                    std::this_thread::yield();
                }
            }
            stop.store(true, std::memory_order_relaxed);
        });
        auto reader = [&lock, &stop, &reads, &torn]() {
            SnapshotPair349 snapshot{};
            while (!stop.load(std::memory_order_relaxed))
            {
                if (lock.TryLoad(snapshot, 1024))
                {
                    reads.fetch_add(1, std::memory_order_relaxed);
                    if (snapshot.First + snapshot.Second != Total)
                    {
                        torn.fetch_add(1, std::memory_order_relaxed);
                    }
                }
            }
            if (lock.TryLoad(snapshot, 1024))
            {
                reads.fetch_add(1, std::memory_order_relaxed);
                if (snapshot.First + snapshot.Second != Total)
                {
                    torn.fetch_add(1, std::memory_order_relaxed);
                }
            }
        };
        std::thread first(reader);
        std::thread second(reader);
        writer.join();
        first.join();
        second.join();
        CHECK(torn.load() == 0);
        CHECK(reads.load() > 0);
        SnapshotPair349 final{};
        CHECK(lock.TryLoad(final));
        CHECK(final.First == 50000 && final.Second == Total - 50000);
    }

    CHECK_SECTION("本体349 / SubRip 解析与格式化");
    {
        const std::string text =
            "1\r\n00:00:01,000 --> 00:00:04,000\r\nHello\r\nWorld\r\n\r\n"
            "2\r\n00:00:05,500 --> 00:00:08,000\r\nSecond\r\n";
        std::vector<SubRipCue> cues;
        CHECK(SubRipCodec::Parse(text, cues));
        CHECK(cues.size() == 2);
        CHECK(cues[0].Index == 1);
        CHECK(cues[0].StartMilliseconds == 1000);
        CHECK(cues[0].EndMilliseconds == 4000);
        CHECK(cues[0].Text == "Hello\nWorld");
        CHECK(cues[1].Index == 2);
        CHECK(cues[1].StartMilliseconds == 5500);
        CHECK(cues[1].EndMilliseconds == 8000);
        CHECK(cues[1].Text == "Second");

        std::string formatted;
        CHECK(SubRipCodec::Format(cues, formatted));
        std::vector<SubRipCue> again;
        CHECK(SubRipCodec::Parse(formatted, again));
        CHECK(again.size() == 2);
        CHECK(again[0].Text == cues[0].Text);
        CHECK(again[1].StartMilliseconds == 5500);

        // LF、BOM 与点号毫秒
        const std::string lf =
            "\xEF\xBB\xBF"
            "1\n00:00:00.5 --> 00:10:00,000\nA\n";
        CHECK(SubRipCodec::Parse(lf, cues));
        CHECK(cues.size() == 1);
        CHECK(cues[0].StartMilliseconds == 500);
        CHECK(cues[0].EndMilliseconds == 600000);

        CHECK(SubRipCodec::FormatTime(0) == "00:00:00,000");
        CHECK(SubRipCodec::FormatTime(3723004) == "01:02:03,004");
        CHECK(SubRipCodec::FormatTime(360000000) == "100:00:00,000");

        // 空文件合法
        CHECK(SubRipCodec::Parse("", cues));
        CHECK(cues.empty());
    }

    CHECK_SECTION("本体349 / SubRip 非法输入");
    {
        std::vector<SubRipCue> cues;
        const char* invalid[] = {
            "1\r\n00:00:01,000 --> 00:00:02,000\r\n",
            "0\r\n00:00:01,000 --> 00:00:02,000\r\nA\r\n",
            "x\r\n00:00:01,000 --> 00:00:02,000\r\nA\r\n",
            "1\r\n00:00:01 --> 00:00:02,000\r\nA\r\n",
            "1\r\n00:00:05,000 --> 00:00:01,000\r\nA\r\n",
            "1\r\n00:61:00,000 --> 01:00:00,000\r\nA\r\n",
            "1\r\n00:00:00,000 --> 00:00:01,000\r\nA\r\n\r\n"
            "2\r\n00:00:02,000 --> 00:00:03,000\r\nB\r\n\r\n"
            "x\r\n"};
        for (const char* text : invalid)
        {
            CHECK(!SubRipCodec::Parse(text, cues));
        }

        std::vector<SubRipCue> output;
        output.push_back({0, 0, 1000, "A"});
        std::string formatted;
        CHECK(!SubRipCodec::Format(output, formatted));
        output[0].Index = 1;
        output[0].StartMilliseconds = 2000;
        CHECK(!SubRipCodec::Format(output, formatted));
        output[0].StartMilliseconds = 0;
        output[0].Text.clear();
        CHECK(!SubRipCodec::Format(output, formatted));
    }
}
