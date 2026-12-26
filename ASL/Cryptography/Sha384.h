#pragma once

// ============================================================================
//  ASL/Cryptography/Sha384.h
//  SHA-384（FIPS 180-4）—— SHA-512 的 384 位变体
//
//  与 Sha512 共用压缩函数结构（80 轮 64 位），仅初始向量不同，
//  摘要取前 6 个 64 位字（48 字节）。补齐 SHA-2 家族：
//  SHA-224/256/384/512 中此前缺 384。
//
//  测试向量：SHA-384("") 与 SHA-384("abc") 取自 FIPS 180-4 / NIST CAVP；
//  HMAC-SHA-384 向量取自 RFC 4231（经 Hmac<Sha384> 泛型组合验证）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Hash.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>SHA-384：流式（Reset → Update → Final）+ 一次性 Compute。</summary>
    class Sha384
    {
    public:
        /// <summary>摘要字节数（48）。</summary>
        static constexpr SizeType DigestSize = 48;
        /// <summary>分组字节数（128）。</summary>
        static constexpr SizeType BlockSize = 128;

    private:
        /// <summary>字段 <c>state</c>（8 个 64 位字；输出取前 6 个）。</summary>
        UInt64 state[8];
        /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
        Byte buffer[128];
        /// <summary>保存 <c>bufferedBytes</c> 的状态；类型与取值范围见声明。</summary>
        SizeType bufferedBytes;
        /// <summary>保存 <c>totalBytes</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 totalBytes;

        /// <summary>循环右移。</summary>
        /// <param name="value">值。</param>
        /// <param name="bits">位数。</param>
        /// <returns>移位结果。</returns>
        [[nodiscard]] static UInt64 RotateRight(UInt64 value, int bits) noexcept
        {
            return (value >> bits) | (value << (64 - bits));
        }

        /// <summary>80 个轮常数（与 SHA-512 相同）。</summary>
        /// <returns>常数表指针。</returns>
        [[nodiscard]] static const UInt64* Constants() noexcept
        {
            return Detail::Sha512RoundConstants();
        }

        /// <summary>处理一个 128 字节分组（与 SHA-512 压缩函数一致）。</summary>
        /// <param name="block">分组起点。</param>
        void ProcessBlock(const Byte* block) noexcept
        {
            UInt64 w[80];
            for (int i = 0; i < 16; ++i)
            {
                w[i] = (static_cast<UInt64>(block[i * 8]) << 56) |
                       (static_cast<UInt64>(block[i * 8 + 1]) << 48) |
                       (static_cast<UInt64>(block[i * 8 + 2]) << 40) |
                       (static_cast<UInt64>(block[i * 8 + 3]) << 32) |
                       (static_cast<UInt64>(block[i * 8 + 4]) << 24) |
                       (static_cast<UInt64>(block[i * 8 + 5]) << 16) |
                       (static_cast<UInt64>(block[i * 8 + 6]) << 8) |
                       static_cast<UInt64>(block[i * 8 + 7]);
            }
            for (int i = 16; i < 80; ++i)
            {
                const UInt64 s0 = RotateRight(w[i - 15], 1) ^ RotateRight(w[i - 15], 8) ^ (w[i - 15] >> 7);
                const UInt64 s1 = RotateRight(w[i - 2], 19) ^ RotateRight(w[i - 2], 61) ^ (w[i - 2] >> 6);
                w[i] = w[i - 16] + s0 + w[i - 7] + s1;
            }

            const UInt64* k = Constants();
            UInt64 a = state[0];
            UInt64 b = state[1];
            UInt64 c = state[2];
            UInt64 d = state[3];
            UInt64 e = state[4];
            UInt64 f = state[5];
            UInt64 g = state[6];
            UInt64 h = state[7];

            for (int i = 0; i < 80; ++i)
            {
                const UInt64 sigma1 = RotateRight(e, 14) ^ RotateRight(e, 18) ^ RotateRight(e, 41);
                const UInt64 ch = (e & f) ^ (~e & g);
                const UInt64 temp1 = h + sigma1 + ch + k[i] + w[i];
                const UInt64 sigma0 = RotateRight(a, 28) ^ RotateRight(a, 34) ^ RotateRight(a, 39);
                const UInt64 maj = (a & b) ^ (a & c) ^ (b & c);
                const UInt64 temp2 = sigma0 + maj;

                h = g;
                g = f;
                f = e;
                e = d + temp1;
                d = c;
                c = b;
                b = a;
                a = temp1 + temp2;
            }

            state[0] += a;
            state[1] += b;
            state[2] += c;
            state[3] += d;
            state[4] += e;
            state[5] += f;
            state[6] += g;
            state[7] += h;
        }

    public:
        /// <summary>提供 <c>Sha384</c> 相关的功能；具体语义见实现。</summary>
        Sha384() noexcept
        {
            Reset();
        }

        /// <summary>重置到初始向量（FIPS 180-4 的 SHA-384 IV）。</summary>
        void Reset() noexcept
        {
            state[0] = 0xCBBB9D5DC1059ED8ull;
            state[1] = 0x629A292A367CD507ull;
            state[2] = 0x9159015A3070DD17ull;
            state[3] = 0x152FECD8F70E5939ull;
            state[4] = 0x67332667FFC00B31ull;
            state[5] = 0x8EB44A8768581511ull;
            state[6] = 0xDB0C2E0D64F98FA7ull;
            state[7] = 0x47B5481DBEFA4FA4ull;
            bufferedBytes = 0;
            totalBytes = 0;
            std::memset(buffer, 0, sizeof(buffer));
        }

        /// <summary>追加消息字节。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        void Update(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            totalBytes += length;

            if (bufferedBytes != 0)
            {
                const SizeType need = BlockSize - bufferedBytes;
                const SizeType take = (length < need) ? length : need;
                std::memcpy(buffer + bufferedBytes, bytes, take);
                bufferedBytes += take;
                bytes += take;
                length -= take;
                if (bufferedBytes == BlockSize)
                {
                    ProcessBlock(buffer);
                    bufferedBytes = 0;
                }
            }
            while (length >= BlockSize)
            {
                ProcessBlock(bytes);
                bytes += BlockSize;
                length -= BlockSize;
            }
            if (length != 0)
            {
                std::memcpy(buffer + bufferedBytes, bytes, length);
                bufferedBytes += length;
            }
        }

        /// <summary>输出摘要（48 字节 = 前 6 个状态字的大端拼接）。</summary>
        /// <param name="digest">输出缓冲（48 字节）。</param>
        void Final(Byte digest[DigestSize]) noexcept
        {
            Byte padding[144];
            std::memset(padding, 0, sizeof(padding));
            padding[0] = 0x80;

            // SHA-512 族的长度字段是 128 位：高 8 字节为 0，低 8 字节为位长度（大端）
            const SizeType padLength = (bufferedBytes < 112) ? (112 - bufferedBytes)
                                                             : (240 - bufferedBytes);
            const UInt64 bitLength = totalBytes * 8;
            for (int i = 0; i < 8; ++i)
            {
                padding[padLength + 8 + static_cast<SizeType>(i)] =
                    static_cast<Byte>((bitLength >> ((7 - i) * 8)) & 0xFFu);
            }
            Update(padding, padLength + 16);

            // SHA-384 = 前 6 个状态字的大端拼接（48 字节）
            for (int i = 0; i < 6; ++i)
            {
                for (int j = 0; j < 8; ++j)
                {
                    digest[i * 8 + j] = static_cast<Byte>((state[i] >> ((7 - j) * 8)) & 0xFFu);
                }
            }
        }

        /// <summary>一次性计算。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>48 字节摘要。</returns>
        [[nodiscard]] static Collections::List<Byte> Compute(const void* data, SizeType length)
        {
            Sha384 hasher;
            hasher.Update(data, length);
            Collections::List<Byte> digest;
            digest.Resize(DigestSize);
            hasher.Final(digest.Data());
            return digest;
        }

        /// <summary>一次性计算（返回十六进制文本）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>96 个十六进制字符。</returns>
        [[nodiscard]] static String ComputeHex(const void* data, SizeType length)
        {
            const Collections::List<Byte> digest = Compute(data, length);
            static const char* hex = "0123456789abcdef";
            String result;
            for (SizeType index = 0; index < digest.Count(); ++index)
            {
                result.Append(hex[(digest[index] >> 4) & 0x0F]);
                result.Append(hex[digest[index] & 0x0F]);
            }
            return result;
        }
    };
}  // namespace ASL::Cryptography
