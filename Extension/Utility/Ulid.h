#pragma once

// ============================================================================
//  Extension/Ulid.h
//  ULID —— 26 字符、按时间可排序的 128 位标识符（ulid/spec）
//
//  布局
//  --------------------------------------------------------------------------
//      128 bit = 48 bit Unix 毫秒时间戳 + 80 bit 随机数
//      用 Crockford Base32 编码成 26 个字符，字母表为
//      0123456789ABCDEFGHJKMNPQRSTVWXYZ（去掉易混淆的 I / L / O / U）
//      最高 2 位恒为 0，所以首字符只会是 0..7。
//
//  特性
//  --------------------------------------------------------------------------
//  * 同一个毫秒内字典序仍然等于生成顺序时，请用 MonotonicUlidGenerator：
//    它复用上一个随机段并做 80 位自增，避免同毫秒内乱序；
//  * 静态 Ulid::Generate() 每次都取新随机数，同毫秒内不保证有序；
//  * 不依赖 __int128，用 16 字节 + 逐 5-bit 取位实现，MSVC / clang 通用；
//  * 随机源是 Cryptography::RandomNumberGenerator（系统 CSPRNG），不是 rand()。
//
//  用法
//  --------------------------------------------------------------------------
//      ASL::Utility::MonotonicUlidGenerator ids;
//      ASL::String a = ids.Next();
//      ASL::String b = ids.Next();
//      CHECK(a <= b);   // 字典序不倒退
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/Cryptography/Operations.h"
#include "../../ASL/String.h"

#include <chrono>
#include <cstring>

namespace ASL::Utility
{
    namespace UlidDetail
    {
        /// <summary>Crockford Base32 字母表。</summary>
        /// <returns>字母表常量指针。</returns>
        [[nodiscard]] inline const char* Alphabet() noexcept
        {
            return "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
        }

        /// <summary>把一个 ULID 字符解码成 5 位值；非法字符返回 -1。</summary>
        /// <param name="value">输入字符。</param>
        /// <returns>0..31 的值，或 -1。</returns>
        [[nodiscard]] inline int DecodeCharacter(char value) noexcept
        {
            char c = value;
            if (c >= 'a' && c <= 'z')
            {
                c = static_cast<char>(c - 'a' + 'A');
            }
            if (c >= '0' && c <= '9')
            {
                return c - '0';
            }
            if (c >= 'A' && c <= 'Z')
            {
                // Crockford 的宽容解码：I/L 视作 1，O 视作 0，U 视作 V
                if (c == 'I' || c == 'L') { return 1; }
                if (c == 'O') { return 0; }
                if (c == 'U') { c = 'V'; }
                const char* alphabet = Alphabet();
                for (int i = 0; i < 32; ++i)
                {
                    if (alphabet[i] == c)
                    {
                        return i;
                    }
                }
            }
            return -1;
        }

        /// <summary>把 48 位时间戳与 80 位随机段编码成 26 个字符。</summary>
        /// <param name="timestampMs">Unix 毫秒时间戳（只用低 48 位）。</param>
        /// <param name="randomness">10 字节随机段。</param>
        /// <param name="output">至少 26 字节的输出缓冲。</param>
        inline void Encode(UInt64 timestampMs, const UInt8* randomness, char* output) noexcept
        {
            UInt8 bytes[16];
            const UInt64 timestamp = timestampMs & 0xFFFFFFFFFFFFULL;
            for (int i = 0; i < 6; ++i)
            {
                bytes[i] = static_cast<UInt8>((timestamp >> (8 * (5 - i))) & 0xFFU);
            }
            for (int i = 0; i < 10; ++i)
            {
                bytes[6 + i] = randomness[i];
            }
            const char* alphabet = Alphabet();
            for (int group = 25; group >= 0; --group)
            {
                UInt32 value = 0;
                for (int bit = 0; bit < 5; ++bit)
                {
                    const int globalBit = group * 5 + bit;
                    UInt8 one = 0;
                    if (globalBit < 128)
                    {
                        const int byteIndex = 15 - globalBit / 8;
                        one = static_cast<UInt8>((bytes[byteIndex] >> (globalBit % 8)) & 1U);
                    }
                    value |= static_cast<UInt32>(one) << bit;
                }
                // 文本是从高位到低位：group 25（最高组）写在 output[0]。
                // 写反了会把时间戳放到串尾，跨毫秒时字典序就会倒退。
                output[25 - group] = alphabet[value];
            }
        }

        /// <summary>把 26 个 ULID 字符解码回 16 字节；同时校验高 2 位为 0。</summary>
        /// <param name="input">ULID 文本。</param>
        /// <param name="length">文本长度。</param>
        /// <param name="bytes">16 字节输出缓冲。</param>
        /// <returns>合法时返回 true。</returns>
        [[nodiscard]] inline bool Decode(const char* input, SizeType length, UInt8* bytes) noexcept
        {
            if (length != 26)
            {
                return false;
            }
            std::memset(bytes, 0, 16);
            for (int group = 25; group >= 0; --group)
            {
                const int value = DecodeCharacter(input[25 - group]);
                if (value < 0)
                {
                    return false;
                }
                for (int bit = 0; bit < 5; ++bit)
                {
                    const int globalBit = group * 5 + bit;
                    const UInt32 one = static_cast<UInt32>((value >> bit) & 1);
                    if (globalBit >= 128)
                    {
                        if (one != 0)
                        {
                            return false;
                        }
                        continue;
                    }
                    if (one != 0)
                    {
                        const int byteIndex = 15 - globalBit / 8;
                        bytes[byteIndex] |= static_cast<UInt8>(1U << (globalBit % 8));
                    }
                }
            }
            return true;
        }

        /// <summary>从解码后的 16 字节里取出 48 位时间戳。</summary>
        /// <param name="bytes">16 字节缓冲。</param>
        /// <returns>Unix 毫秒时间戳。</returns>
        [[nodiscard]] inline UInt64 Timestamp(const UInt8* bytes) noexcept
        {
            UInt64 value = 0;
            for (int i = 0; i < 6; ++i)
            {
                value = (value << 8) | bytes[i];
            }
            return value;
        }

        /// <summary>取当前 Unix 毫秒时间戳。</summary>
        /// <returns>自 1970-01-01 起的毫秒数。</returns>
        [[nodiscard]] inline UInt64 NowMilliseconds() noexcept
        {
            const auto now = std::chrono::system_clock::now();
            return static_cast<UInt64>(
                std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
        }
    }  // namespace UlidDetail

    /// <summary>ULID 的编解码与生成。</summary>
    class Ulid final
    {
    public:
        /// <summary>生成一个新的 ULID（同毫秒内不保证有序）。</summary>
        /// <returns>26 字符 ULID。</returns>
        [[nodiscard]] static String Generate()
        {
            UInt8 randomness[10] = {};
            Cryptography::RandomNumberGenerator::Fill(randomness, 10);
            char output[27] = {};
            UlidDetail::Encode(UlidDetail::NowMilliseconds(), randomness, output);
            return String(output, 26);
        }

        /// <summary>用给定的时间戳与随机段编码（便于构造确定性测试向量）。</summary>
        /// <param name="timestampMs">Unix 毫秒时间戳。</param>
        /// <param name="randomness">10 字节随机段。</param>
        /// <returns>26 字符 ULID。</returns>
        [[nodiscard]] static String FromParts(UInt64 timestampMs, const UInt8* randomness)
        {
            char output[27] = {};
            UlidDetail::Encode(timestampMs, randomness, output);
            return String(output, 26);
        }

        /// <summary>校验 ULID 文本是否合法（长度、字符集、高 2 位）。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>合法时返回 true。</returns>
        [[nodiscard]] static bool IsValid(const String& text)
        {
            UInt8 bytes[16] = {};
            return UlidDetail::Decode(text.CStr(), text.Length(), bytes);
        }

        /// <summary>从 ULID 中取出时间戳。</summary>
        /// <param name="text">ULID 文本。</param>
        /// <returns>Unix 毫秒时间戳；非法文本返回 0。</returns>
        [[nodiscard]] static UInt64 TimestampMilliseconds(const String& text)
        {
            UInt8 bytes[16] = {};
            if (!UlidDetail::Decode(text.CStr(), text.Length(), bytes))
            {
                return 0;
            }
            return UlidDetail::Timestamp(bytes);
        }

        /// <summary>解析 ULID，同时取出时间戳与 16 字节原始位。</summary>
        /// <param name="text">ULID 文本。</param>
        /// <param name="timestampMs">输出时间戳。</param>
        /// <param name="rawBytes">输出 16 字节原始位。</param>
        /// <returns>合法时返回 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, UInt64& timestampMs,
                                           UInt8* rawBytes)
        {
            if (!UlidDetail::Decode(text.CStr(), text.Length(), rawBytes))
            {
                return false;
            }
            timestampMs = UlidDetail::Timestamp(rawBytes);
            return true;
        }
    };

    /// <summary>单调 ULID 生成器：同一毫秒内字典序严格递增。</summary>
    class MonotonicUlidGenerator final
    {
    private:
        /// <summary>保存 <c>lastMilliseconds_</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 lastMilliseconds_ = 0;
        /// <summary>保存 <c>randomness_</c> 的状态；类型与取值范围见声明。</summary>
        UInt8 randomness_[10] = {};
        /// <summary>保存 <c>hasLast_</c> 的状态；类型与取值范围见声明。</summary>
        bool hasLast_ = false;

    public:
        /// <summary>生成下一个 ULID。</summary>
        /// <returns>26 字符 ULID，字典序不小于上一次结果。</returns>
        [[nodiscard]] String Next()
        {
            const UInt64 now = UlidDetail::NowMilliseconds();
            if (hasLast_ && now == lastMilliseconds_)
            {
                // 80 位随机段自增（低位在数组末尾，按大端进位）
                for (int i = 9; i >= 0; --i)
                {
                    if (++randomness_[i] != 0)
                    {
                        break;
                    }
                }
            }
            else
            {
                Cryptography::RandomNumberGenerator::Fill(randomness_, 10);
                lastMilliseconds_ = now;
                hasLast_ = true;
            }
            char output[27] = {};
            UlidDetail::Encode(lastMilliseconds_, randomness_, output);
            return String(output, 26);
        }
    };
}  // namespace ASL::Utility
