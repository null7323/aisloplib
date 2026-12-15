#pragma once

// ============================================================================
//  ASL/Cryptography/Blake2.h
//  BLAKE2b（RFC 7693）—— 64 位平台的快速密码学哈希
//
//  能力边界
//  --------------------------------------------------------------------------
//    * 增量哈希（Reset / Update / Final），与其它 Hasher 的调用形状一致；
//    * 可变摘要长度 1..64 字节（BLAKE2b-256 / BLAKE2b-384 等只是参数不同）；
//    * 密钥模式（key 最长 64 字节），即 MAC/PRF 用法；
//    * 一次性便捷入口 HashData（含带密钥重载）。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 末块判定依赖「缓冲区在收到下一段数据前不压缩」这一技巧：Update 只有在
//     确认后面还有数据时才压缩满块，因此 Final 时缓冲区里的一定是最后一块，
//     不需要额外保存总长度——这是 BLAKE2 与 SHA 系列最大的实现差异；
//  2. 计数器是 128 位（t[0] / t[1]），超过 2^64 字节也不会回绕；
//  3. 参数块用 h[0] ^= 0x01010000 ^ (keyLength << 8) ^ digestLength 一次性注入，
//     不构造独立的 parameter block 缓冲；
//  4. 不实现 BLAKE2s（32 位版本）：本库的目标平台是 64 位，BLAKE2b 更快；
//     Argon2 也只用 BLAKE2b。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>BLAKE2b 哈希（RFC 7693）。</summary>
    class Blake2b final
    {
    public:
        /// <summary>最大摘要长度（字节）。</summary>
        static constexpr SizeType MaxDigestSize = 64;
        /// <summary>压缩函数的分组长度（字节）。</summary>
        static constexpr SizeType BlockSize = 128;
        /// <summary>最大密钥长度（字节）。</summary>
        static constexpr SizeType MaxKeySize = 64;

    private:
        /// <summary>链值（8 个 64 位字）。</summary>
        UInt64 h[8] = {};
        /// <summary>已压缩的字节数（低 64 位）。</summary>
        UInt64 counterLow = 0;
        /// <summary>已压缩的字节数（高 64 位）。</summary>
        UInt64 counterHigh = 0;
        /// <summary>待压缩的最后一个分组。</summary>
        Byte buffer[BlockSize] = {};
        /// <summary>缓冲区中已有的字节数。</summary>
        SizeType bufferLength = 0;
        /// <summary>摘要长度（1..64）。</summary>
        SizeType digestLength = MaxDigestSize;

        /// <summary>循环右移。</summary>
        /// <param name="value">输入。</param>
        /// <param name="bits">位数。</param>
        /// <returns>移位结果。</returns>
        [[nodiscard]] static UInt64 RotateRight(UInt64 value, Int32 bits) noexcept
        {
            return (value >> bits) | (value << (64 - bits));
        }

        /// <summary>从内存按小端读 64 位。</summary>
        /// <param name="data">数据起点。</param>
        /// <returns>读出的值。</returns>
        [[nodiscard]] static UInt64 LoadLittleEndian(const Byte* data) noexcept
        {
            UInt64 value = 0;
            for (Int32 index = 0; index < 8; ++index)
            {
                value |= static_cast<UInt64>(data[index]) << (index * 8);
            }
            return value;
        }

        /// <summary>按小端写 64 位。</summary>
        /// <param name="data">目标起点。</param>
        /// <param name="value">写入值。</param>
        static void StoreLittleEndian(Byte* data, UInt64 value) noexcept
        {
            for (Int32 index = 0; index < 8; ++index)
            {
                data[index] = static_cast<Byte>((value >> (index * 8)) & 0xFFu);
            }
        }

        /// <summary>BLAKE2b 的 G 函数。</summary>
        /// <param name="a">状态字 a。</param>
        /// <param name="b">状态字 b。</param>
        /// <param name="c">状态字 c。</param>
        /// <param name="d">状态字 d。</param>
        /// <param name="x">消息字 x。</param>
        /// <param name="y">消息字 y。</param>
        static void Mix(UInt64& a, UInt64& b, UInt64& c, UInt64& d, UInt64 x, UInt64 y) noexcept
        {
            a = a + b + x;
            d = RotateRight(d ^ a, 32);
            c = c + d;
            b = RotateRight(b ^ c, 24);
            a = a + b + y;
            d = RotateRight(d ^ a, 16);
            c = c + d;
            b = RotateRight(b ^ c, 63);
        }

        /// <summary>BLAKE2b 的初始向量（等于 SHA-512 的 IV）。</summary>
        /// <returns>8 个 64 位常量。</returns>
        [[nodiscard]] static const UInt64* InitialVector() noexcept
        {
            static const UInt64 iv[8] = {
                0x6A09E667F3BCC908ull, 0xBB67AE8584CAA73Bull,
                0x3C6EF372FE94F82Bull, 0xA54FF53A5F1D36F1ull,
                0x510E527FADE682D1ull, 0x9B05688C2B3E6C1Full,
                0x1F83D9ABFB41BD6Bull, 0x5BE0CD19137E2179ull
            };
            return iv;
        }

        /// <summary>压缩一个 128 字节分组。</summary>
        /// <param name="block">分组数据。</param>
        /// <param name="last">是否为最后一块。</param>
        void Compress(const Byte* block, bool last) noexcept
        {
            // 消息调度表：12 轮，第 10/11 轮与第 0/1 轮相同
            static const Byte sigma[12][16] = {
                {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15},
                {14, 10, 4, 8, 9, 15, 13, 6, 1, 12, 0, 2, 11, 7, 5, 3},
                {11, 8, 12, 0, 5, 2, 15, 13, 10, 14, 3, 6, 7, 1, 9, 4},
                {7, 9, 3, 1, 13, 12, 11, 14, 2, 6, 5, 10, 4, 0, 15, 8},
                {9, 0, 5, 7, 2, 4, 10, 15, 14, 1, 11, 12, 6, 8, 3, 13},
                {2, 12, 6, 10, 0, 11, 8, 3, 4, 13, 7, 5, 15, 14, 1, 9},
                {12, 5, 1, 15, 14, 13, 4, 10, 0, 7, 6, 3, 9, 2, 8, 11},
                {13, 11, 7, 14, 12, 1, 3, 9, 5, 0, 15, 4, 8, 6, 2, 10},
                {6, 15, 14, 9, 11, 3, 0, 8, 12, 2, 13, 7, 1, 4, 10, 5},
                {10, 2, 8, 4, 7, 6, 1, 5, 15, 11, 9, 14, 3, 12, 13, 0},
                {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15},
                {14, 10, 4, 8, 9, 15, 13, 6, 1, 12, 0, 2, 11, 7, 5, 3}
            };
            UInt64 message[16];
            for (Int32 index = 0; index < 16; ++index)
            {
                message[index] = LoadLittleEndian(block + index * 8);
            }
            UInt64 v[16];
            const UInt64* iv = InitialVector();
            for (Int32 index = 0; index < 8; ++index)
            {
                v[index] = h[index];
                v[index + 8] = iv[index];
            }
            v[12] ^= counterLow;
            v[13] ^= counterHigh;
            if (last)
            {
                v[14] = ~v[14];
            }
            for (Int32 round = 0; round < 12; ++round)
            {
                const Byte* s = sigma[round];
                Mix(v[0], v[4], v[8], v[12], message[s[0]], message[s[1]]);
                Mix(v[1], v[5], v[9], v[13], message[s[2]], message[s[3]]);
                Mix(v[2], v[6], v[10], v[14], message[s[4]], message[s[5]]);
                Mix(v[3], v[7], v[11], v[15], message[s[6]], message[s[7]]);
                Mix(v[0], v[5], v[10], v[15], message[s[8]], message[s[9]]);
                Mix(v[1], v[6], v[11], v[12], message[s[10]], message[s[11]]);
                Mix(v[2], v[7], v[8], v[13], message[s[12]], message[s[13]]);
                Mix(v[3], v[4], v[9], v[14], message[s[14]], message[s[15]]);
            }
            for (Int32 index = 0; index < 8; ++index)
            {
                h[index] ^= v[index] ^ v[index + 8];
            }
        }

    public:
        /// <summary>构造 64 字节摘要、无密钥的哈希器。</summary>
        Blake2b() noexcept
        {
            Reset();
        }

        /// <summary>构造指定摘要长度的哈希器。</summary>
        /// <param name="length">摘要长度，1..64；越界按 64 处理。</param>
        explicit Blake2b(SizeType length) noexcept
        {
            Reset(length, nullptr, 0);
        }

        /// <summary>构造带密钥的哈希器（MAC 用法）。</summary>
        /// <param name="length">摘要长度，1..64。</param>
        /// <param name="key">密钥；为空表示无密钥。</param>
        /// <param name="keyLength">密钥长度，最多 64 字节。</param>
        Blake2b(SizeType length, const void* key, SizeType keyLength) noexcept
        {
            Reset(length, key, keyLength);
        }

        /// <summary>当前摘要长度。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType DigestLength() const noexcept { return digestLength; }

        /// <summary>复位为 64 字节、无密钥状态。</summary>
        void Reset() noexcept { Reset(MaxDigestSize, nullptr, 0); }

        /// <summary>复位为指定摘要长度、无密钥状态。</summary>
        /// <param name="length">摘要长度，1..64。</param>
        void Reset(SizeType length) noexcept { Reset(length, nullptr, 0); }

        /// <summary>复位并可选设置密钥。</summary>
        /// <param name="length">摘要长度，1..64；越界按 64 处理。</param>
        /// <param name="key">密钥；为空表示无密钥。</param>
        /// <param name="keyLength">密钥长度，超过 64 会被截断为 64。</param>
        void Reset(SizeType length, const void* key, SizeType keyLength) noexcept
        {
            const UInt64* iv = InitialVector();
            for (Int32 index = 0; index < 8; ++index)
            {
                h[index] = iv[index];
            }
            digestLength = (length == 0 || length > MaxDigestSize) ? MaxDigestSize : length;
            SizeType actualKey = keyLength;
            if (actualKey > MaxKeySize)
            {
                actualKey = MaxKeySize;
            }
            // 参数块：digestLength | keyLength << 8 | fanout << 16 | depth << 24
            h[0] ^= 0x01010000ull ^ (static_cast<UInt64>(actualKey) << 8) ^
                    static_cast<UInt64>(digestLength);
            counterLow = 0;
            counterHigh = 0;
            bufferLength = 0;
            std::memset(buffer, 0, sizeof(buffer));
            if (actualKey > 0 && key != nullptr)
            {
                // 密钥补齐到整块，作为第 0 块先压缩
                std::memcpy(buffer, key, actualKey);
                bufferLength = BlockSize;
            }
        }

        /// <summary>追加数据。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        void Update(const void* data, SizeType length) noexcept
        {
            const Byte* input = static_cast<const Byte*>(data);
            if (input == nullptr || length == 0)
            {
                return;
            }
            while (length > 0)
            {
                // 关键：满块先不压缩，等到确认后面还有数据再压缩；
                // 这样 Final 时缓冲区里的一定是最后一块
                if (bufferLength == BlockSize)
                {
                    counterLow += BlockSize;
                    if (counterLow < BlockSize)
                    {
                        ++counterHigh;
                    }
                    Compress(buffer, false);
                    bufferLength = 0;
                }
                SizeType take = BlockSize - bufferLength;
                if (take > length)
                {
                    take = length;
                }
                std::memcpy(buffer + bufferLength, input, take);
                bufferLength += take;
                input += take;
                length -= take;
            }
        }

        /// <summary>结束并输出摘要。</summary>
        /// <param name="output">输出缓冲，至少 <c>DigestLength()</c> 字节。</param>
        void Final(Byte* output) noexcept
        {
            if (output == nullptr)
            {
                return;
            }
            counterLow += bufferLength;
            if (counterLow < bufferLength)
            {
                ++counterHigh;
            }
            // 末块不足整块时补零（buffer 中未使用区域在 Reset 后就是 0，
            // 但多次 Update 后可能残留旧数据，这里显式清零）
            for (SizeType index = bufferLength; index < BlockSize; ++index)
            {
                buffer[index] = 0;
            }
            Compress(buffer, true);
            Byte full[MaxDigestSize] = {};
            for (Int32 index = 0; index < 8; ++index)
            {
                StoreLittleEndian(full + index * 8, h[index]);
            }
            std::memcpy(output, full, digestLength);
        }

        /// <summary>结束并返回摘要。</summary>
        /// <returns>长度等于 <c>DigestLength()</c> 的字节列表。</returns>
        [[nodiscard]] Collections::List<Byte> Final()
        {
            Collections::List<Byte> digest;
            digest.Resize(digestLength, 0);
            Final(digest.Data());
            return digest;
        }

        /// <summary>一次性计算摘要。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <param name="digestLength">摘要长度，1..64。</param>
        /// <returns>摘要。</returns>
        [[nodiscard]] static Collections::List<Byte> HashData(const void* data, SizeType length,
                                                              SizeType digestLength = MaxDigestSize)
        {
            Blake2b hasher(digestLength);
            hasher.Update(data, length);
            return hasher.Final();
        }

        /// <summary>一次性计算带密钥的摘要（MAC）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <param name="key">密钥。</param>
        /// <param name="keyLength">密钥长度。</param>
        /// <param name="digestLength">摘要长度，1..64。</param>
        /// <returns>摘要。</returns>
        [[nodiscard]] static Collections::List<Byte> HashData(const void* data, SizeType length,
                                                              const void* key, SizeType keyLength,
                                                              SizeType digestLength = MaxDigestSize)
        {
            Blake2b hasher(digestLength, key, keyLength);
            hasher.Update(data, length);
            return hasher.Final();
        }
    };
}  // namespace ASL::Cryptography
