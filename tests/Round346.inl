// ============================================================================
//  第 346 批：Simple-8b / NTP 报文 / CHIP-8 虚拟机（3 文件 / 10 能力）
//  oracle：Simple-8b 用手算位模式与随机往返；NTP 用 RFC 5905 字段布局与
//  纪元换算；CHIP-8 用小程序逐指令检查寄存器、显示与栈。
// ============================================================================
#include "../ASL/Compression/Simple8b.h"
#include "../ASL/Net/NtpPacket.h"
#include "../ASL/Emulation/Chip8.h"

#include <cmath>
#include <cstddef>
#include <vector>

namespace
{
    /// <summary>确定性 LCG，供 Simple-8b 随机往返。</summary>
    struct Lcg346 final
    {
        UInt64 State = 0x3461346134613461ull;

        UInt64 Next() noexcept
        {
            State = State * 6364136223846793005ull + 1442695040888963407ull;
            return State;
        }

        UInt32 NextUInt32() noexcept
        {
            return static_cast<UInt32>(Next() >> 32);
        }
    };
}

static void TestRound346()
{
    using ASL::Compression::Simple8b;
    using ASL::Net::NtpPacket;
    using ASL::Net::NtpTimestamp;
    using ASL::Emulation::Chip8;

    CHECK_SECTION("本体346 / Simple-8b 位模式");
    {
        std::vector<UInt64> values = {0};
        std::vector<UInt64> words;
        CHECK(Simple8b::Encode(values, words));
        CHECK(words.size() == 1);
        CHECK((words[0] >> 60) == 0);
        CHECK(words[0] == 0);

        values = {123456789};
        CHECK(Simple8b::Encode(values, words));
        CHECK(words.size() == 1);
        CHECK(words[0] == 123456789);

        // 4 个 15 位值：selector 3，载荷 3 | 2<<15 | 1<<30
        values = {3, 2, 1, 0};
        CHECK(Simple8b::Encode(values, words));
        CHECK(words.size() == 1);
        CHECK((words[0] >> 60) == 3);
        CHECK(words[0] == ((static_cast<UInt64>(3) << 60) | 0x40010003ull));

        CHECK(Simple8b::SlotCount(3) == 4);
        CHECK(Simple8b::BitWidth(3) == 15);
        CHECK(Simple8b::SlotCount(13) == 60);
        CHECK(Simple8b::SlotCount(14) == 0);
        CHECK(Simple8b::BitWidth(15) == 0);

        // 60 个 1 位值恰好一字
        values.assign(60, 1);
        CHECK(Simple8b::Encode(values, words));
        CHECK(words.size() == 1);
        CHECK((words[0] >> 60) == 13);
        CHECK((words[0] & ((static_cast<UInt64>(1) << 60) - 1))
              == ((static_cast<UInt64>(1) << 60) - 1));

        // 61 个 1 位值：满字 + 单值字
        values.assign(61, 1);
        CHECK(Simple8b::Encode(values, words));
        CHECK(words.size() == 2);
        CHECK((words[0] >> 60) == 13);
        CHECK((words[1] >> 60) == 0);
        CHECK(words[1] == 1);

        // 最大值与越界
        values = {(static_cast<UInt64>(1) << 60) - 1};
        CHECK(Simple8b::Encode(values, words));
        CHECK((words[0] >> 60) == 0);
        CHECK(words[0] == (static_cast<UInt64>(1) << 60) - 1);
        values = {static_cast<UInt64>(1) << 60};
        std::vector<UInt64> sink = {1, 2};
        CHECK(!Simple8b::Encode(values, sink));
        CHECK(sink.empty());
    }

    CHECK_SECTION("本体346 / Simple-8b 随机往返与截断");
    {
        Lcg346 random;
        for (int round = 0; round < 60; ++round)
        {
            const ASL::SizeType count =
                static_cast<ASL::SizeType>(random.Next() % 200);
            std::vector<UInt64> values(count);
            for (ASL::SizeType i = 0; i < count; ++i)
            {
                const UInt32 mode = random.NextUInt32() % 4u;
                UInt64 value = random.Next();
                if (mode == 0)
                {
                    value &= 0x1;
                }
                else if (mode == 1)
                {
                    value &= 0x3FF;
                }
                else if (mode == 2)
                {
                    value &= 0xFFFFFF;
                }
                else
                {
                    value &= Simple8b::MaximumValue;
                }
                values[i] = value;
            }
            std::vector<UInt64> words;
            CHECK(Simple8b::Encode(values, words));
            std::vector<UInt64> decoded;
            CHECK(Simple8b::Decode(words, values.size(), decoded));
            CHECK(decoded == values);
        }

        std::vector<UInt64> empty;
        std::vector<UInt64> words;
        CHECK(Simple8b::Encode(empty, words));
        CHECK(words.empty());
        std::vector<UInt64> decoded;
        CHECK(Simple8b::Decode(words, 0, decoded));
        CHECK(!Simple8b::Decode(words, 1, decoded));

        // 期望值多于实际槽位
        std::vector<UInt64> values = {1, 2, 3};
        CHECK(Simple8b::Encode(values, words));
        CHECK(!Simple8b::Decode(words, 4, decoded));
        CHECK(decoded.empty());

        // 保留 selector 14 / 15
        const std::vector<UInt64> reserved14 = {static_cast<UInt64>(14) << 60};
        CHECK(!Simple8b::Decode(reserved14, 1, decoded));
        const std::vector<UInt64> reserved15 = {static_cast<UInt64>(15) << 60};
        CHECK(!Simple8b::Decode(reserved15, 1, decoded));

        // 单字内按 valueCount 截断
        values = {7, 8, 9};
        CHECK(Simple8b::Encode(values, words));
        CHECK(Simple8b::Decode(words, 2, decoded));
        CHECK(decoded.size() == 2 && decoded[0] == 7 && decoded[1] == 8);
    }

    CHECK_SECTION("本体346 / NTP 报文布局与往返");
    {
        NtpPacket packet;
        packet.LeapIndicator = 0;
        packet.Version = 4;
        packet.Mode = 3;
        packet.Stratum = 2;
        packet.Poll = 6;
        packet.Precision = -20;
        packet.SetRootDelaySeconds(1.0);
        packet.SetRootDispersionSeconds(0.5);
        packet.ReferenceId = 0xC0000201u;
        packet.TransmitTime.Seconds = 0x83AA7E80u;
        packet.TransmitTime.Fraction = 0x80000000u;

        CHECK(packet.RootDelayRaw == 0x00010000u);
        CHECK(packet.RootDispersionRaw == 0x00008000u);
        CHECK(std::fabs(NtpPacket::ToUnixSeconds(packet.TransmitTime) - 0.5)
              < 1e-9);

        UInt8 bytes[NtpPacket::Size] = {};
        packet.Write(bytes);
        CHECK(bytes[0] == 0x23);
        CHECK(bytes[1] == 2);
        CHECK(bytes[2] == 6);
        CHECK(bytes[3] == 0xEC);
        CHECK(bytes[4] == 0x00 && bytes[5] == 0x01 && bytes[6] == 0x00
              && bytes[7] == 0x00);
        CHECK(bytes[8] == 0x00 && bytes[9] == 0x00 && bytes[10] == 0x80
              && bytes[11] == 0x00);
        CHECK(bytes[12] == 0xC0 && bytes[13] == 0x00 && bytes[14] == 0x02
              && bytes[15] == 0x01);
        CHECK(bytes[40] == 0x83 && bytes[41] == 0xAA && bytes[42] == 0x7E
              && bytes[43] == 0x80);
        CHECK(bytes[44] == 0x80);

        NtpPacket parsed;
        CHECK(NtpPacket::Parse(bytes, sizeof(bytes), parsed));
        CHECK(parsed.Version == 4 && parsed.Mode == 3);
        CHECK(parsed.LeapIndicator == 0);
        CHECK(parsed.Stratum == 2 && parsed.Poll == 6);
        CHECK(parsed.Precision == -20);
        CHECK(parsed.RootDelayRaw == 0x00010000u);
        CHECK(parsed.RootDispersionRaw == 0x00008000u);
        CHECK(parsed.ReferenceId == 0xC0000201u);
        CHECK(parsed.TransmitTime.Seconds == 0x83AA7E80u);
        CHECK(parsed.TransmitTime.Fraction == 0x80000000u);
        CHECK(std::fabs(parsed.RootDelaySeconds() - 1.0) < 1e-12);
        CHECK(std::fabs(parsed.RootDispersionSeconds() - 0.5) < 1e-12);
    }

    CHECK_SECTION("本体346 / NTP 纪元换算与非法报文");
    {
        // Unix 0 → NTP 2208988800
        NtpTimestamp stamp = NtpPacket::FromUnixSeconds(0.0);
        CHECK(stamp.Seconds == 2208988800u && stamp.Fraction == 0);
        CHECK(std::fabs(NtpPacket::ToUnixSeconds(stamp)) < 1e-9);

        // 0.5 秒
        stamp = NtpPacket::FromUnixSeconds(0.5);
        CHECK(stamp.Seconds == 2208988800u);
        CHECK(stamp.Fraction == 0x80000000u);
        CHECK(std::fabs(NtpPacket::ToUnixSeconds(stamp) - 0.5) < 1e-9);

        // 纳秒路径
        NtpTimestamp nano;
        CHECK(NtpPacket::FromUnixTime(0, 500000000u, nano));
        CHECK(nano.Seconds == 2208988800u && nano.Fraction == 0x80000000u);
        CHECK(!NtpPacket::FromUnixTime(0, 1000000000u, nano));

        // 负 Unix 秒
        const NtpTimestamp negative = NtpPacket::FromUnixSeconds(-1.0);
        CHECK(negative.Seconds == 2208988799u && negative.Fraction == 0);
        CHECK(std::fabs(NtpPacket::ToUnixSeconds(negative) + 1.0) < 1e-9);

        // 负根延迟
        NtpPacket packet;
        packet.SetRootDelaySeconds(-0.25);
        CHECK(packet.RootDelayRaw == 0xFFFFC000u);
        CHECK(std::fabs(packet.RootDelaySeconds() + 0.25) < 1e-12);
        packet.SetRootDispersionSeconds(-1.0);
        CHECK(packet.RootDispersionRaw == 0);

        // 非法报文
        UInt8 bytes[NtpPacket::Size] = {};
        bytes[0] = 0x23;
        NtpPacket parsed;
        CHECK(!NtpPacket::Parse(bytes, 47, parsed));
        CHECK(!NtpPacket::Parse(nullptr, 48, parsed));
        bytes[0] = 0x03;  // VN=0
        CHECK(!NtpPacket::Parse(bytes, 48, parsed));
        bytes[0] = 0x2B;  // VN=5
        CHECK(!NtpPacket::Parse(bytes, 48, parsed));
        bytes[0] = 0x20;  // Mode=0
        CHECK(!NtpPacket::Parse(bytes, 48, parsed));
        bytes[0] = 0x27;  // Mode=7
        CHECK(!NtpPacket::Parse(bytes, 48, parsed));
        CHECK(NtpTimestamp{}.IsZero());
    }

    CHECK_SECTION("本体346 / CHIP-8 算术与逻辑");
    {
        Chip8 cpu;
        const std::vector<UInt8> program = {
            0x60, 0x05,  // V0=5
            0x61, 0x03,  // V1=3
            0x80, 0x14,  // V0+=V1 → 8，VF=0
            0x80, 0x15,  // V0-=V1 → 5，VF=1
            0x80, 0x17,  // V0=V1-V0 → 0xFE，VF=0
            0x80, 0x1E,  // V0<<=1 → 0xFC，VF=1
            0x80, 0x16,  // V0>>=1 → 0x7E，VF=0
            0x81, 0x04}; // V1+=V0 → 0x81，VF=0
        CHECK(cpu.LoadProgram(program));
        for (int step = 0; step < 3; ++step)
        {
            CHECK(cpu.Step());
        }
        CHECK(cpu.Register(0) == 8);
        CHECK(cpu.Register(15) == 0);
        CHECK(cpu.Step());
        CHECK(cpu.Register(0) == 5 && cpu.Register(15) == 1);
        CHECK(cpu.Step());
        CHECK(cpu.Register(0) == 0xFE && cpu.Register(15) == 0);
        CHECK(cpu.Step());
        CHECK(cpu.Register(0) == 0xFC && cpu.Register(15) == 1);
        CHECK(cpu.Step());
        CHECK(cpu.Register(0) == 0x7E && cpu.Register(15) == 0);
        CHECK(cpu.Step());
        CHECK(cpu.Register(1) == 0x81 && cpu.Register(15) == 0);
        CHECK(cpu.ProgramCounter() == 0x200 + program.size());

        // 非法 8XYn 与未知 FX
        Chip8 bad;
        const std::vector<UInt8> illegal = {0x80, 0x08};
        CHECK(bad.LoadProgram(illegal));
        const UInt16 before = bad.ProgramCounter();
        CHECK(!bad.Step());
        CHECK(bad.ProgramCounter() == before);
    }

    CHECK_SECTION("本体346 / CHIP-8 精灵绘制与碰撞");
    {
        Chip8 cpu;
        const std::vector<UInt8> program = {
            0xA3, 0x00,  // I=0x300
            0x60, 0x00,  // V0=0
            0x61, 0x00,  // V1=0
            0xD0, 0x14,  // 画 4 行
            0xD0, 0x14}; // 再画一次：碰撞并恢复空白
        CHECK(cpu.LoadProgram(program));
        const UInt8 sprite[4] = {0xFF, 0x81, 0x81, 0xFF};
        CHECK(cpu.LoadProgram(sprite, 4, 0x300));
        CHECK(cpu.Step());
        CHECK(cpu.Step());
        CHECK(cpu.Step());
        CHECK(cpu.Step());
        CHECK(cpu.Pixel(0, 0) && cpu.Pixel(7, 0));
        CHECK(cpu.Pixel(0, 1) && !cpu.Pixel(1, 1) && cpu.Pixel(7, 1));
        CHECK(cpu.Pixel(0, 3) && cpu.Pixel(7, 3));
        CHECK(!cpu.Pixel(8, 0));
        CHECK(cpu.Register(15) == 0);
        CHECK(cpu.Step());
        CHECK(cpu.Register(15) == 1);
        CHECK(!cpu.Pixel(0, 0) && !cpu.Pixel(7, 3));
    }

    CHECK_SECTION("本体346 / CHIP-8 跳转、栈与 BCD");
    {
        Chip8 cpu;
        const std::vector<UInt8> program = {
            0x22, 0x08,  // 0x200: call 0x208
            0x60, 0x2A,  // 0x202: V0=42
            0x61, 0x07,  // 0x204: V1=7
            0x12, 0x0A,  // 0x206: jump 0x20A
            0x00, 0xEE,  // 0x208: return
            0x62, 0x09}; // 0x20A: V2=9
        CHECK(cpu.LoadProgram(program));
        CHECK(cpu.Step());  // call
        CHECK(cpu.StackPointer() == 1);
        CHECK(cpu.Step());  // return
        CHECK(cpu.StackPointer() == 0);
        CHECK(cpu.ProgramCounter() == 0x202);
        CHECK(cpu.Step());  // V0=42
        CHECK(cpu.Step());  // V1=7
        CHECK(cpu.Step());  // jump
        CHECK(cpu.ProgramCounter() == 0x20A);
        CHECK(cpu.Step());  // V2=9
        CHECK(cpu.Register(0) == 42 && cpu.Register(1) == 7);
        CHECK(cpu.Register(2) == 9);

        // 空栈返回
        Chip8 underflow;
        const std::vector<UInt8> emptyReturn = {0x00, 0xEE};
        CHECK(underflow.LoadProgram(emptyReturn));
        CHECK(!underflow.Step());

        // BCD 与 FX55/FX65
        Chip8 bcd;
        const std::vector<UInt8> bcdProgram = {
            0x6A, 0xEA,  // VA=234
            0xA3, 0x00,  // I=0x300
            0xFA, 0x33,  // BCD → 2,3,4
            0xA3, 0x10,  // I=0x310
            0xFA, 0x55,  // 存 V0..VA
            0x60, 0x00,  // V0=0
            0xA3, 0x10,  // I=0x310
            0xFA, 0x65}; // 读回 V0..VA
        CHECK(bcd.LoadProgram(bcdProgram));
        for (int step = 0; step < 8; ++step)
        {
            CHECK(bcd.Step());
        }
        CHECK(bcd.ReadMemory(0x300) == 2);
        CHECK(bcd.ReadMemory(0x301) == 3);
        CHECK(bcd.ReadMemory(0x302) == 4);
        CHECK(bcd.ReadMemory(0x310) == 0);
        CHECK(bcd.ReadMemory(0x31A) == 234);
        CHECK(bcd.Register(10) == 234);
    }

    CHECK_SECTION("本体346 / CHIP-8 键盘、定时器与字体");
    {
        Chip8 cpu;
        const std::vector<UInt8> program = {
            0x60, 0x03,  // V0=3
            0xE0, 0x9E,  // 若键 3 按下则跳过下一条
            0x60, 0x01,  // V0=1（未按下的路径）
            0x60, 0x02,  // V0=2（跳过的落点）
            0xFA, 0x0A,  // VA=等待按键
            0x61, 0x05,  // V1=5
            0x62, 0x0A,  // V2=10
            0xF2, 0x15,  // DT=10
            0xF2, 0x18,  // ST=10
            0xF3, 0x07}; // V3=DT
        CHECK(cpu.LoadProgram(program));
        CHECK(cpu.Step());  // V0=3
        CHECK(cpu.Step());  // 键未按下
        CHECK(cpu.ProgramCounter() == 0x204);
        CHECK(cpu.Step());  // V0=1
        CHECK(cpu.Step());  // V0=2
        CHECK(cpu.Step());  // FX0A 进入等待
        CHECK(cpu.IsWaitingForKey());
        CHECK(!cpu.Key(7));
        cpu.SetKey(7, true);
        CHECK(!cpu.IsWaitingForKey());
        CHECK(cpu.Register(10) == 7);
        CHECK(cpu.ProgramCounter() == 0x20A);
        CHECK(cpu.Step());  // V1=5
        CHECK(cpu.Step());  // V2=10
        CHECK(cpu.Step());  // DT=10
        CHECK(cpu.Step());  // ST=10
        CHECK(cpu.DelayTimer() == 10 && cpu.SoundTimer() == 10);
        CHECK(cpu.SoundActive());
        cpu.TickTimers();
        CHECK(cpu.DelayTimer() == 9 && cpu.SoundTimer() == 9);
        for (int tick = 0; tick < 9; ++tick)
        {
            cpu.TickTimers();
        }
        CHECK(cpu.DelayTimer() == 0 && cpu.SoundTimer() == 0);
        CHECK(!cpu.SoundActive());
        CHECK(cpu.Step());  // V3=DT=0
        CHECK(cpu.Register(3) == 0);

        // 按下键 3 的跳过路径
        Chip8 pressed;
        const std::vector<UInt8> skipProgram = {
            0x60, 0x03,  // V0=3
            0xE0, 0x9E,  // 跳过
            0x60, 0x01,
            0x60, 0x02};
        CHECK(pressed.LoadProgram(skipProgram));
        pressed.SetKey(3, true);
        CHECK(pressed.Step());
        CHECK(pressed.Step());
        CHECK(pressed.ProgramCounter() == 0x206);
        CHECK(pressed.Step());
        CHECK(pressed.Register(0) == 2);

        // 字体：F 字形位于 0x50 + 15×5
        Chip8 font;
        const std::vector<UInt8> fontProgram = {0x6F, 0x0F, 0xFF, 0x29};
        CHECK(font.LoadProgram(fontProgram));
        CHECK(font.Step());
        CHECK(font.Step());
        CHECK(font.Index() == 0x50 + 15 * 5);
        CHECK(font.ReadMemory(font.Index()) == 0xF0);
        CHECK(font.ReadMemory(font.Index() + 4) == 0x80);

        // CXNN 可复现
        Chip8 first;
        Chip8 second;
        first.SetRandomSeed(1234567u);
        second.SetRandomSeed(1234567u);
        const std::vector<UInt8> randomProgram = {0xC0, 0xFF};
        CHECK(first.LoadProgram(randomProgram));
        CHECK(second.LoadProgram(randomProgram));
        CHECK(first.Step());
        CHECK(second.Step());
        CHECK(first.Register(0) == second.Register(0));

        // 加载越界
        Chip8 loader;
        const UInt8 tail[2] = {0x00, 0x00};
        CHECK(!loader.LoadProgram(tail, 2, 0xFFF));
        CHECK(loader.LoadProgram(tail, 2, 0xFFE));
    }
}
