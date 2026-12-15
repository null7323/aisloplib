#pragma once

// ============================================================================
//  ASL/Security/ChecksumAlgorithms.h
//  校验与哈希八件套：CRC16-CCITT / Adler-32 / Luhn / Damm / FNV-1a 32 /
//  MurmurHash3 x86_32 / SipHash-2-4 / xxHash32
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Security/ 有 Crc32/Crc32C 与 SHA 系列，但缺：短校验（CRC16 用于串口/Modbus）、
//  Adler-32（zlib 校验和）、十进制校验位（Luhn 信用卡、Damm 防相邻换位）、
//  以及工程上最常用的三种非加密哈希（FNV-1a / Murmur3 / xxHash）与带密钥的
//  SipHash（防哈希洪泛）。这些都有公开测试向量，适合逐字节对拍。
//
//  实现要点
//  * 全部按公开规范的初始值/多项式/轮数实现；
//  * SipHash-2-4 用 64 位无符号运算，键默认为 0；
//  * xxHash32 的 16 字节主循环与尾部处理分开。
//
//  边界
//  --------------------------------------------------------------------------
//  输入为字节序列；空输入也返回规范的初始值（如 CRC16 空串 = 0xFFFF 展开后）。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Security
{
    /// <summary>校验与哈希算法集。</summary>
    class ChecksumAlgorithms final
    {
    public:
        /// <summary>构造 <c>ChecksumAlgorithms</c>：按参数初始化实例。</summary>
        ChecksumAlgorithms() = delete;

        /// <summary>CRC16-CCITT（多项式 0x1021，初值 0xFFFF）。</summary>
        /// <param name="data">字节。</param>
        /// <param name="length">长度。</param>
        /// <returns>16 位 CRC。</returns>
        [[nodiscard]] static UInt16 Crc16(const UInt8* data, SizeType length) noexcept
        {
            UInt16 crc = 0xFFFF;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<UInt16>(static_cast<UInt16>(data[i]) << 8);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = ((crc & 0x8000u) != 0) ? static_cast<UInt16>((crc << 1) ^ 0x1021u)
                                                 : static_cast<UInt16>(crc << 1);
                }
            }
            return crc;
        }

        /// <summary>Adler-32（zlib 校验和，初值 1）。</summary>
        /// <param name="data">字节。</param>
        /// <param name="length">长度。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Adler32(const UInt8* data, SizeType length) noexcept
        {
            constexpr UInt32 Modulus = 65521;
            UInt32 a = 1;
            UInt32 b = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                a = (a + data[i]) % Modulus;
                b = (b + a) % Modulus;
            }
            return (b << 16) | a;
        }

        /// <summary>Luhn 校验（信用卡号）。</summary>
        /// <param name="digits">数字串。</param>
        /// <param name="length">长度。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Luhn(const char* digits, SizeType length) noexcept
        {
            if (digits == nullptr || length == 0) { return false; }
            UInt32 total = 0;
            bool alternate = false;
            for (SizeType i = length; i > 0; --i)
            {
                const char c = digits[i - 1];
                if (c < '0' || c > '9') { return false; }
                UInt32 value = static_cast<UInt32>(c - '0');
                if (alternate)
                {
                    value *= 2;
                    if (value > 9) { value -= 9; }
                }
                total += value;
                alternate = !alternate;
            }
            return (total % 10) == 0;
        }

        /// <summary>Damm 校验（防相邻换位）。</summary>
        /// <param name="digits">数字串。</param>
        /// <param name="length">长度。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Damm(const char* digits, SizeType length) noexcept
        {
            if (digits == nullptr || length == 0) { return false; }
            // 弱全反对称拟群表
            static const UInt8 Table[10][10] = {
                {0,3,1,7,5,9,8,6,4,2}, {7,0,9,2,1,5,4,8,6,3}, {4,2,0,6,8,7,1,3,5,9},
                {1,7,5,0,9,8,3,4,2,6}, {6,1,2,3,0,4,5,9,7,8}, {3,6,7,4,2,0,9,5,8,1},
                {5,8,6,9,7,2,0,1,3,4}, {8,9,4,5,3,6,2,0,1,7}, {9,4,3,8,6,1,7,2,0,5},
                {2,5,8,1,4,3,6,7,9,0}
            };
            UInt8 interim = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const char c = digits[i];
                if (c < '0' || c > '9') { return false; }
                interim = Table[interim][c - '0'];
            }
            return interim == 0;
        }

        /// <summary>FNV-1a 32 位。</summary>
        /// <param name="data">字节。</param>
        /// <param name="length">长度。</param>
        /// <returns>哈希。</returns>
        [[nodiscard]] static UInt32 Fnv1a32(const UInt8* data, SizeType length) noexcept
        {
            UInt32 hash = 0x811C9DC5u;
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= data[i];
                hash *= 0x01000193u;
            }
            return hash;
        }

        /// <summary>MurmurHash3 x86_32。</summary>
        /// <param name="data">字节。</param>
        /// <param name="length">长度。</param>
        /// <param name="seed">种子。</param>
        /// <returns>哈希。</returns>
        [[nodiscard]] static UInt32 Murmur3_32(const UInt8* data, SizeType length, UInt32 seed = 0) noexcept
        {
            constexpr UInt32 C1 = 0xcc9e2d51u;
            constexpr UInt32 C2 = 0x1b873593u;
            UInt32 hash = seed;
            const SizeType blocks = length / 4;
            for (SizeType i = 0; i < blocks; ++i)
            {
                UInt32 lane = static_cast<UInt32>(data[i * 4])
                    | (static_cast<UInt32>(data[i * 4 + 1]) << 8)
                    | (static_cast<UInt32>(data[i * 4 + 2]) << 16)
                    | (static_cast<UInt32>(data[i * 4 + 3]) << 24);
                lane *= C1;
                lane = (lane << 15) | (lane >> 17);
                lane *= C2;
                hash ^= lane;
                hash = (hash << 13) | (hash >> 19);
                hash = hash * 5 + 0xe6546b64u;
            }
            const SizeType tail = blocks * 4;
            UInt32 remainder = 0;
            if (length - tail >= 3) { remainder ^= static_cast<UInt32>(data[tail + 2]) << 16; }
            if (length - tail >= 2) { remainder ^= static_cast<UInt32>(data[tail + 1]) << 8; }
            if (length - tail >= 1)
            {
                remainder ^= data[tail];
                remainder *= C1;
                remainder = (remainder << 15) | (remainder >> 17);
                remainder *= C2;
                hash ^= remainder;
            }
            hash ^= static_cast<UInt32>(length);
            hash ^= hash >> 16;
            hash *= 0x85ebca6bu;
            hash ^= hash >> 13;
            hash *= 0xc2b2ae35u;
            hash ^= hash >> 16;
            return hash;
        }

        /// <summary>SipHash-2-4（带密钥，默认键 0）。</summary>
        /// <param name="data">字节。</param>
        /// <param name="length">长度。</param>
        /// <param name="key0">密钥 0。</param>
        /// <param name="key1">密钥 1。</param>
        /// <returns>64 位哈希。</returns>
        [[nodiscard]] static UInt64 SipHash24(const UInt8* data, SizeType length,
                                              UInt64 key0 = 0, UInt64 key1 = 0) noexcept
        {
            UInt64 v0 = key0 ^ 0x736f6d6570736575ull;
            UInt64 v1 = key1 ^ 0x646f72616e646f6dull;
            UInt64 v2 = key0 ^ 0x6c7967656e657261ull;
            UInt64 v3 = key1 ^ 0x7465646279746573ull;
            auto sipRound = [&v0, &v1, &v2, &v3]()
            {
                v0 += v1; v1 = RotateLeft(v1, 13); v1 ^= v0; v0 = RotateLeft(v0, 32);
                v2 += v3; v3 = RotateLeft(v3, 16); v3 ^= v2;
                v0 += v3; v3 = RotateLeft(v3, 21); v3 ^= v0;
                v2 += v1; v1 = RotateLeft(v1, 17); v1 ^= v2; v2 = RotateLeft(v2, 32);
            };
            const SizeType blocks = length / 8;
            for (SizeType i = 0; i < blocks; ++i)
            {
                UInt64 lane = 0;
                for (SizeType k = 0; k < 8; ++k)
                {
                    lane |= static_cast<UInt64>(data[i * 8 + k]) << (8 * k);
                }
                v3 ^= lane;
                sipRound();
                sipRound();
                v0 ^= lane;
            }
            UInt64 last = static_cast<UInt64>(length & 0xFF) << 56;
            const SizeType tail = blocks * 8;
            for (SizeType k = 0; k < length - tail; ++k)
            {
                last |= static_cast<UInt64>(data[tail + k]) << (8 * k);
            }
            v3 ^= last;
            sipRound();
            sipRound();
            v0 ^= last;
            v2 ^= 0xFF;
            sipRound();
            sipRound();
            sipRound();
            sipRound();
            return v0 ^ v1 ^ v2 ^ v3;
        }

        /// <summary>xxHash32。</summary>
        /// <param name="data">字节。</param>
        /// <param name="length">长度。</param>
        /// <param name="seed">种子。</param>
        /// <returns>哈希。</returns>
        [[nodiscard]] static UInt32 XxHash32(const UInt8* data, SizeType length, UInt32 seed = 0) noexcept
        {
            constexpr UInt32 P1 = 0x9E3779B1u;
            constexpr UInt32 P2 = 0x85EBCA77u;
            constexpr UInt32 P3 = 0xC2B2AE3Du;
            constexpr UInt32 P4 = 0x27D4EB2Fu;
            constexpr UInt32 P5 = 0x165667B1u;
            SizeType position = 0;
            UInt32 hash = 0;
            if (length >= 16)
            {
                UInt32 v1 = seed + P1 + P2;
                UInt32 v2 = seed + P2;
                UInt32 v3 = seed;
                UInt32 v4 = seed - P1;
                while (position + 16 <= length)
                {
                    auto round = [](UInt32 accumulator, UInt32 lane) -> UInt32
                    {
                        accumulator += lane * P2;
                        accumulator = RotateLeft(accumulator, 13);
                        accumulator *= P1;
                        return accumulator;
                    };
                    const UInt32 lane0 = ReadLittle32(data + position);
                    const UInt32 lane1 = ReadLittle32(data + position + 4);
                    const UInt32 lane2 = ReadLittle32(data + position + 8);
                    const UInt32 lane3 = ReadLittle32(data + position + 12);
                    v1 = round(v1, lane0);
                    v2 = round(v2, lane1);
                    v3 = round(v3, lane2);
                    v4 = round(v4, lane3);
                    position += 16;
                }
                hash = RotateLeft(v1, 1) + RotateLeft(v2, 7) + RotateLeft(v3, 12) + RotateLeft(v4, 18);
            }
            else
            {
                hash = seed + P5;
            }
            hash += static_cast<UInt32>(length);
            // 注意：不能写 position <= length - 4 —— length<4 时无符号下溢成巨大数，
            // 循环会立刻越界读。用加法比较是安全的。
            while (position + 4 <= length)
            {
                hash += ReadLittle32(data + position) * P3;
                hash = RotateLeft(hash, 17) * P4;
                position += 4;
            }
            while (position < length)
            {
                hash += data[position] * P5;
                hash = RotateLeft(hash, 11) * P1;
                ++position;
            }
            hash ^= hash >> 15;
            hash *= P2;
            hash ^= hash >> 13;
            hash *= P3;
            hash ^= hash >> 16;
            return hash;
        }

    private:
        /// <summary>32 位循环左移。</summary>
        [[nodiscard]] static UInt32 RotateLeft(UInt32 value, UInt32 bits) noexcept
        {
            return (value << bits) | (value >> (32 - bits));
        }

        /// <summary>64 位循环左移。</summary>
        [[nodiscard]] static UInt64 RotateLeft(UInt64 value, UInt32 bits) noexcept
        {
            return (value << bits) | (value >> (64 - bits));
        }

        /// <summary>读小端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadLittle32(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0])
                | (static_cast<UInt32>(data[1]) << 8)
                | (static_cast<UInt32>(data[2]) << 16)
                | (static_cast<UInt32>(data[3]) << 24);
        }
    };
}  // namespace ASL::Security
