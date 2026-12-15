#pragma once

// ============================================================================
//  Extension/Utility/UuidV7.h
//  UUIDv7 —— RFC 9562 §5.7 时间有序 UUID（毫秒时间戳 + 单调计数）
//
//  位布局（Guid 内部字节即「文本顺序」，也就是 RFC 的网络字节序）
//  --------------------------------------------------------------------------
//    octet  0..5   unix_ts_ms   48 bit  Unix 毫秒时间戳（大端）
//    octet  6      ver          4 bit  固定 0x7
//    octet  6..7   rand_a      12 bit  同毫秒内的单调计数器（推荐用法）
//    octet  8      var          2 bit  固定 0b10
//    octet  8..15  rand_b      62 bit  随机数 / 计数器低位
//
//  因为最高 48 位是时间、其后按计数器递增，**按字节序比较即为生成顺序**，
//  适合做数据库主键（B 树局部性远好于 UUIDv4）。与 Utility::Ulid 的分工：
//  ULID 是 26 字符 Crockford Base32 自定义格式，UUIDv7 是标准 UUID，
//  可直接用 Runtime::Guid 的 D/N/B/P/X 格式化与任意语言 / 数据库互操作。
//
//  单调性（RFC 9562 §6.2 Method 2）
//  --------------------------------------------------------------------------
//  * `Generate()` / `GenerateAt()` 每次都取新随机数，同毫秒内不保证有序；
//  * `MonotonicUuidV7Generator` 在同一毫秒内递增 62 位 rand_b，溢出进位到
//    12 位 rand_a，再溢出则借用下一毫秒；**时钟回拨时保持上次时间戳并继续
//    递增**，保证输出严格不倒退（不保证时间戳等于真实墙钟）。
//  * 生成器不是线程安全的，多线程请各自持有实例（与 Ulid 生成器一致）。
//
//  随机源是 Cryptography::RandomNumberGenerator（系统 CSPRNG），不是 rand()。
//
//  用法
//  --------------------------------------------------------------------------
//      using ASL::Utility::UuidV7;
//      auto id = UuidV7::Generate();                  // Runtime::Guid
//      ASL::String text = id.ToString('D');           // 标准小写形式
//      ASL::UInt64 ms = UuidV7::TimestampMilliseconds(id);
//
//      ASL::Utility::MonotonicUuidV7Generator ids;
//      auto a = ids.Next(); auto b = ids.Next();      // a < b（按字节）
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/Cryptography/Operations.h"
#include "../../ASL/Runtime/Guid.h"
#include "../../ASL/String.h"

#include <chrono>
#include <cstring>

namespace ASL::Utility
{
    /// <summary>UUIDv7 构造、解析与时间戳提取。</summary>
    class UuidV7 final
    {
    public:
        /// <summary>生成一个新的 UUIDv7。</summary>
        UuidV7() = delete;

        /// <summary>rand_b 有效位掩码（62 位）。</summary>
        static constexpr UInt64 RandBMask = (static_cast<UInt64>(1) << 62) - 1;

        /// <summary>rand_a 有效位掩码（12 位）。</summary>
        static constexpr UInt16 RandAMask = 0x0FFFu;

        /// <summary>当前 Unix 毫秒时间戳。</summary>
        [[nodiscard]] static UInt64 CurrentTimestampMilliseconds() noexcept
        {
            using namespace std::chrono;
            const auto value = duration_cast<milliseconds>(
                system_clock::now().time_since_epoch()).count();
            return static_cast<UInt64>(value < 0 ? 0 : value);
        }

        /// <summary>由显式字段构造（用于测试向量与确定性重放）。</summary>
        /// <param name="unixTsMs">48 位 Unix 毫秒时间戳，超出部分被截断。</param>
        /// <param name="randA">12 位 rand_a。</param>
        /// <param name="randB">62 位 rand_b，超出部分被截断。</param>
        [[nodiscard]] static Runtime::Guid FromFields(UInt64 unixTsMs,
                                                      UInt16 randA,
                                                      UInt64 randB) noexcept
        {
            Byte bytes[16] = {};
            const UInt64 timestamp = unixTsMs & ((static_cast<UInt64>(1) << 48) - 1);
            const UInt16 a = static_cast<UInt16>(randA & RandAMask);
            const UInt64 b = randB & RandBMask;

            for (int i = 0; i < 6; ++i)
            {
                bytes[i] = static_cast<Byte>((timestamp >> ((5 - i) * 8)) & 0xFFu);
            }
            bytes[6] = static_cast<Byte>(0x70u | ((a >> 8) & 0x0Fu));
            bytes[7] = static_cast<Byte>(a & 0xFFu);
            bytes[8] = static_cast<Byte>(0x80u | ((b >> 56) & 0x3Fu));
            for (int i = 0; i < 7; ++i)
            {
                bytes[9 + i] = static_cast<Byte>((b >> ((6 - i) * 8)) & 0xFFu);
            }
            return Runtime::Guid(bytes);
        }

        /// <summary>用系统 CSPRNG 生成随机段。</summary>
        [[nodiscard]] static UInt16 RandomA() noexcept
        {
            Byte buffer[2] = {};
            Cryptography::RandomNumberGenerator::Fill(buffer, sizeof(buffer));
            return static_cast<UInt16>(((static_cast<UInt16>(buffer[0]) << 8) |
                                        buffer[1]) & RandAMask);
        }

        /// <summary>用系统 CSPRNG 生成 62 位 rand_b。</summary>
        [[nodiscard]] static UInt64 RandomB() noexcept
        {
            Byte buffer[8] = {};
            Cryptography::RandomNumberGenerator::Fill(buffer, sizeof(buffer));
            UInt64 value = 0;
            for (int i = 0; i < 8; ++i)
            {
                value = (value << 8) | static_cast<UInt64>(buffer[i]);
            }
            return value & RandBMask;
        }

        /// <summary>以当前时间生成一个 UUIDv7。</summary>
        [[nodiscard]] static Runtime::Guid Generate()
        {
            return GenerateAt(CurrentTimestampMilliseconds());
        }

        /// <summary>以指定时间戳生成一个 UUIDv7（随机段不保证同毫秒有序）。</summary>
        [[nodiscard]] static Runtime::Guid GenerateAt(UInt64 unixTsMs)
        {
            return FromFields(unixTsMs, RandomA(), RandomB());
        }

        /// <summary>版本号（合法 UUIDv7 恒为 7）。</summary>
        [[nodiscard]] static UInt32 Version(const Runtime::Guid& id) noexcept
        {
            return static_cast<UInt32>(id.Data()[6] >> 4);
        }

        /// <summary>变体字段（合法 UUID 恒为 2，即 0b10）。</summary>
        [[nodiscard]] static UInt32 Variant(const Runtime::Guid& id) noexcept
        {
            return static_cast<UInt32>(id.Data()[8] >> 6);
        }

        /// <summary>是否为合法 UUIDv7（版本 7 + RFC 4122 变体）。</summary>
        [[nodiscard]] static bool IsValid(const Runtime::Guid& id) noexcept
        {
            return Version(id) == 7u && Variant(id) == 2u;
        }

        /// <summary>提取 48 位 Unix 毫秒时间戳（不校验版本）。</summary>
        [[nodiscard]] static UInt64 TimestampMilliseconds(const Runtime::Guid& id) noexcept
        {
            const Byte* bytes = id.Data();
            UInt64 value = 0;
            for (int i = 0; i < 6; ++i)
            {
                value = (value << 8) | static_cast<UInt64>(bytes[i]);
            }
            return value;
        }

        /// <summary>解析文本，校验版本/变体，成功后输出 Guid 与时间戳。</summary>
        /// <param name="text">任意 Guid 支持的格式（D/N/B/P/X + 首尾空白）。</param>
        /// <param name="result">解析结果。</param>
        /// <param name="timestampMs">时间戳输出。</param>
        /// <returns>格式合法且确为 UUIDv7 时 true；失败不修改 result。</returns>
        [[nodiscard]] static bool TryParse(StringView text, Runtime::Guid& result,
                                           UInt64& timestampMs)
        {
            Runtime::Guid parsed;
            if (!Runtime::Guid::TryParse(text, parsed))
            {
                return false;
            }
            if (!IsValid(parsed))
            {
                return false;
            }
            result = parsed;
            timestampMs = TimestampMilliseconds(parsed);
            return true;
        }
    };

    /// <summary>同毫秒内严格单调的 UUIDv7 生成器。</summary>
    class MonotonicUuidV7Generator final
    {
    public:
        /// <summary>构造单调 UUIDv7 生成器。</summary>
        MonotonicUuidV7Generator() = default;

        /// <summary>以当前时间生成下一个 UUIDv7。</summary>
        [[nodiscard]] Runtime::Guid Next()
        {
            return NextAt(UuidV7::CurrentTimestampMilliseconds());
        }

        /// <summary>以指定时间戳生成下一个 UUIDv7（便于测试与确定性重放）。</summary>
        [[nodiscard]] Runtime::Guid NextAt(UInt64 unixTsMs)
        {
            const UInt64 requested = unixTsMs & ((static_cast<UInt64>(1) << 48) - 1);
            if (!initialized)
            {
                timestamp = requested;
                randA = UuidV7::RandomA();
                randB = UuidV7::RandomB();
                initialized = true;
            }
            else if (requested > timestamp)
            {
                timestamp = requested;
                randA = UuidV7::RandomA();
                randB = UuidV7::RandomB();
            }
            else
            {
                // 同一毫秒（或时钟回拨）：保持时间戳，按 rand_b → rand_a → 时间戳进位
                if (randB < UuidV7::RandBMask)
                {
                    ++randB;
                }
                else
                {
                    randB = 0;
                    if (randA < UuidV7::RandAMask)
                    {
                        ++randA;
                    }
                    else
                    {
                        randA = 0;
                        ++timestamp;
                    }
                }
            }
            return UuidV7::FromFields(timestamp, randA, randB);
        }

        /// <summary>当前生成器使用的时间戳（回拨时为借用的未来毫秒）。</summary>
        [[nodiscard]] UInt64 LastTimestamp() const noexcept { return timestamp; }

        /// <summary>重置内部时钟与序列状态，使后续生成重新基于当前时间。</summary>
        void Reset() noexcept
        {
            initialized = false;
            timestamp = 0;
            randA = 0;
            randB = 0;
        }

    private:
        UInt64 timestamp = 0;
        UInt64 randB = 0;
        UInt16 randA = 0;
        bool initialized = false;
    };
}  // namespace ASL::Utility
