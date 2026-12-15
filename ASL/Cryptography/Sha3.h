#pragma once

// ============================================================================
//  ASL/Cryptography/Sha3.h
//  SHA-3 / SHAKE —— 对应 .NET 8+ 的 SHA3_256 / SHA3_384 / SHA3_512 /
//  Shake128 / Shake256（FIPS 202，Keccak-f[1600] 海绵结构）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 一个 KeccakSponge<Rate, Suffix, DigestSize> 模板覆盖全部变体：
//     SHA3 用 0x06 域分隔符 + 固定摘要长度；SHAKE 用 0x1F + 任意长度输出
//     （XOF，可跨多个 rate 块 squeeze）。
//  2. 状态是 25 个 UInt64 lane，吸收/挤出都按小端字节序；pad10*1 的
//     最后一字节与域分隔符做 OR，符合 FIPS 202 的字节级填充。
//  3. 流式 Reset → Update* → Final，与库里 Md5 / Sha256 的口径一致；
//     同时提供一次性 HashData。Update 在 rate 边界上分块，支持任意长度。
//  4. 不依赖 __int128、不依赖平台字节序函数，MSVC 与 clang 同一份代码。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

#include <cstring>

namespace ASL::Cryptography
{
    namespace Implementation
    {
        /// <summary>执行 <c>KeccakRotateLeft</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt64 KeccakRotateLeft(UInt64 value, int bits) noexcept
        {
            if (bits == 0) { return value; }
            return (value << bits) | (value >> (64 - bits));
        }

        /// <summary>执行 <c>LoadLittleEndian64</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt64 LoadLittleEndian64(const Byte* source) noexcept
        {
            UInt64 value = 0;
            for (int i = 7; i >= 0; --i)
            {
                value = (value << 8) | source[i];
            }
            return value;
        }

        /// <summary>执行 <c>StoreLittleEndian64</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void StoreLittleEndian64(Byte* destination, UInt64 value) noexcept
        {
            for (int i = 0; i < 8; ++i)
            {
                destination[i] = static_cast<Byte>(value & 0xFFu);
                value >>= 8;
            }
        }

        /// <summary>Keccak-f[1600]：24 轮 theta / rho+pi / chi / iota</summary>
        inline void KeccakPermute(UInt64 state[25]) noexcept
        {
            static constexpr UInt64 RoundConstants[24] =
            {
                0x0000000000000001ull, 0x0000000000008082ull,
                0x800000000000808Aull, 0x8000000080008000ull,
                0x000000000000808Bull, 0x0000000080000001ull,
                0x8000000080008081ull, 0x8000000000008009ull,
                0x000000000000008Aull, 0x0000000000000088ull,
                0x0000000080008009ull, 0x000000008000000Aull,
                0x000000008000808Bull, 0x800000000000008Bull,
                0x8000000000008089ull, 0x8000000000008003ull,
                0x8000000000008002ull, 0x8000000000000080ull,
                0x000000000000800Aull, 0x800000008000000Aull,
                0x8000000080008081ull, 0x8000000000008080ull,
                0x0000000080000001ull, 0x8000000080008008ull,
            };

            // r[x][y]，按 x + 5*y 索引
            static constexpr int RotationOffsets[25] =
            {
                 0,  1, 62, 28, 27,
                36, 44,  6, 55, 20,
                 3, 10, 43, 25, 39,
                41, 45, 15, 21,  8,
                18,  2, 61, 56, 14,
            };

            for (int round = 0; round < 24; ++round)
            {
                // theta
                UInt64 column[5];
                for (int x = 0; x < 5; ++x)
                {
                    column[x] = state[x] ^ state[x + 5] ^ state[x + 10]
                              ^ state[x + 15] ^ state[x + 20];
                }
                for (int x = 0; x < 5; ++x)
                {
                    const UInt64 delta = column[(x + 4) % 5]
                                      ^ KeccakRotateLeft(column[(x + 1) % 5], 1);
                    for (int y = 0; y < 5; ++y)
                    {
                        state[x + 5 * y] ^= delta;
                    }
                }

                // rho + pi
                UInt64 rotated[25];
                for (int x = 0; x < 5; ++x)
                {
                    for (int y = 0; y < 5; ++y)
                    {
                        const int destination = y + 5 * ((2 * x + 3 * y) % 5);
                        rotated[destination] = KeccakRotateLeft(
                            state[x + 5 * y], RotationOffsets[x + 5 * y]);
                    }
                }

                // chi
                for (int x = 0; x < 5; ++x)
                {
                    for (int y = 0; y < 5; ++y)
                    {
                        const int row = 5 * y;
                        state[x + row] = rotated[x + row]
                            ^ ((~rotated[(x + 1) % 5 + row]) & rotated[(x + 2) % 5 + row]);
                    }
                }

                // iota
                state[0] ^= RoundConstants[round];
            }
        }
    }  // namespace Implementation

    /// <summary>RateBytes 是海绵的速率（字节）；Suffix 是域分隔符；DigestBytes=0 表示 XOF</summary>
    template <SizeType RateBytes, Byte Suffix, SizeType DigestBytes = 0>
    class KeccakSponge
    {
        static_assert(RateBytes > 0 && RateBytes <= 200 && RateBytes % 8 == 0,
                      "Keccak rate must be a positive multiple of 8 bytes, at most 200.");

    public:
        /// <summary>保存 <c>Rate</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType Rate = RateBytes;
        /// <summary>保存 <c>DigestSizeBytes</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType DigestSizeBytes = DigestBytes;
        /// <summary>保存 <c>IsXof</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsXof = (DigestBytes == 0);

        /// <summary>
        /// 与 Hash.h 系列一致的静态常量，使 Hmac&lt;KeccakSponge&gt; 与
        /// IncrementalHash / PBKDF2 的泛型模板都能直接复用（HMAC 块大小 = rate）
        /// </summary>
        static constexpr SizeType DigestSize = DigestBytes;
        /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BlockSize = RateBytes;

    private:
        UInt64 state[25];
        Byte buffer[RateBytes];
        Byte outputBlock[RateBytes];
        /// <summary>保存 <c>buffered</c> 的状态；类型与取值范围见声明。</summary>
        SizeType buffered = 0;
        /// <summary>保存 <c>squeezeOffset</c> 的状态；类型与取值范围见声明。</summary>
        SizeType squeezeOffset = 0;
        /// <summary>保存 <c>absorbing</c> 的状态；类型与取值范围见声明。</summary>
        bool absorbing = true;

        /// <summary>提供 <c>AbsorbBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="block">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AbsorbBlock(const Byte* block) noexcept
        {
            for (SizeType i = 0; i < RateBytes / 8; ++i)
            {
                state[i] ^= Implementation::LoadLittleEndian64(block + i * 8);
            }
            Implementation::KeccakPermute(state);
        }

        /// <summary>构造并返回 <c>GenerateOutputBlock</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void GenerateOutputBlock() noexcept
        {
            for (SizeType i = 0; i < RateBytes / 8; ++i)
            {
                Implementation::StoreLittleEndian64(outputBlock + i * 8, state[i]);
            }
        }

        /// <summary>提供 <c>FinishAbsorbing</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void FinishAbsorbing() noexcept
        {
            if (!absorbing) { return; }

            Byte finalBlock[RateBytes];
            std::memset(finalBlock, 0, sizeof(finalBlock));
            std::memcpy(finalBlock, buffer, buffered);
            finalBlock[buffered] = static_cast<Byte>(finalBlock[buffered] | Suffix);
            finalBlock[RateBytes - 1] = static_cast<Byte>(finalBlock[RateBytes - 1] | 0x80u);
            AbsorbBlock(finalBlock);

            GenerateOutputBlock();
            absorbing = false;
            squeezeOffset = 0;
            buffered = 0;
        }

    public:
        /// <summary>提供 <c>KeccakSponge</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        KeccakSponge() noexcept { Reset(); }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            std::memset(state, 0, sizeof(state));
            std::memset(buffer, 0, sizeof(buffer));
            std::memset(outputBlock, 0, sizeof(outputBlock));
            buffered = 0;
            squeezeOffset = 0;
            absorbing = true;
        }

        /// <summary>提供 <c>Update</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Update(const void* data, SizeType length) noexcept
        {
            if (!absorbing || data == nullptr || length == 0) { return; }
            const Byte* input = static_cast<const Byte*>(data);

            if (buffered != 0)
            {
                const SizeType needed = RateBytes - buffered;
                const SizeType take = length < needed ? length : needed;
                std::memcpy(buffer + buffered, input, take);
                buffered += take;
                input += take;
                length -= take;
                if (buffered == RateBytes)
                {
                    AbsorbBlock(buffer);
                    buffered = 0;
                }
            }
            while (length >= RateBytes)
            {
                AbsorbBlock(input);
                input += RateBytes;
                length -= RateBytes;
            }
            if (length != 0)
            {
                std::memcpy(buffer, input, length);
                buffered = length;
            }
        }

        /// <summary>挤出任意长度的输出（XOF 可跨多个 rate 块，多次调用可继续）</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Squeeze(Byte* output, SizeType length) noexcept
        {
            if (output == nullptr) { return; }
            FinishAbsorbing();
            while (length != 0)
            {
                if (squeezeOffset == RateBytes)
                {
                    Implementation::KeccakPermute(state);
                    GenerateOutputBlock();
                    squeezeOffset = 0;
                }
                const SizeType available = RateBytes - squeezeOffset;
                const SizeType take = length < available ? length : available;
                std::memcpy(output, outputBlock + squeezeOffset, take);
                output += take;
                length -= take;
                squeezeOffset += take;
            }
        }

        /// <summary>固定摘要长度的输出（SHA3 用）</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Final(Byte* output) noexcept
        {
            static_assert(DigestSize > 0,
                          "KeccakSponge::Final(output) requires a fixed digest; use Final(output, length) for XOF.");
            Squeeze(output, DigestSize);
        }

        /// <summary>提供 <c>Final</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Final(Byte* output, SizeType length) noexcept { Squeeze(output, length); }

        /// <summary>提供 <c>Final</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="digest">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Final(Collections::List<Byte>& digest, SizeType length) noexcept
        {
            digest.Resize(length);
            if (length != 0) { Squeeze(digest.Data(), length); }
        }

        /// <summary>一次性计算，对应 .NET 的 SHA3_256.HashData / Shake128.HashData</summary>
        [[nodiscard]] static Collections::List<Byte> HashData(const void* data, SizeType length,
                                                              SizeType outputLength = DigestSize)
        {
            KeccakSponge sponge;
            sponge.Update(data, length);
            Collections::List<Byte> result(outputLength);
            if (outputLength != 0) { sponge.Squeeze(result.Data(), outputLength); }
            return result;
        }
    };

    // ---- FIPS 202 固定长度散列 ----
    /// <summary>别名 <c>Sha3_224</c>：等价于声明中的目标类型。</summary>
    using Sha3_224 = KeccakSponge<144, 0x06, 28>;
    /// <summary>别名 <c>Sha3_256</c>：等价于声明中的目标类型。</summary>
    using Sha3_256 = KeccakSponge<136, 0x06, 32>;
    /// <summary>别名 <c>Sha3_384</c>：等价于声明中的目标类型。</summary>
    using Sha3_384 = KeccakSponge<104, 0x06, 48>;
    /// <summary>别名 <c>Sha3_512</c>：等价于声明中的目标类型。</summary>
    using Sha3_512 = KeccakSponge<72,  0x06, 64>;

    // ---- FIPS 202 可扩展输出函数（XOF）----
    /// <summary>别名 <c>Shake128</c>：等价于声明中的目标类型。</summary>
    using Shake128 = KeccakSponge<168, 0x1F, 0>;
    /// <summary>别名 <c>Shake256</c>：等价于声明中的目标类型。</summary>
    using Shake256 = KeccakSponge<136, 0x1F, 0>;

    // 与 .NET 类名一致的别名
    /// <summary>别名 <c>SHA3_224</c>：等价于声明中的目标类型。</summary>
    using SHA3_224 = Sha3_224;
    /// <summary>别名 <c>SHA3_256</c>：等价于声明中的目标类型。</summary>
    using SHA3_256 = Sha3_256;
    /// <summary>别名 <c>SHA3_384</c>：等价于声明中的目标类型。</summary>
    using SHA3_384 = Sha3_384;
    /// <summary>别名 <c>SHA3_512</c>：等价于声明中的目标类型。</summary>
    using SHA3_512 = Sha3_512;
}  // namespace ASL::Cryptography

namespace ASL
{
    /// <summary>别名 <c>Cryptography::Sha3_224</c>：等价于声明中的目标类型。</summary>
    using Cryptography::Sha3_224;
    /// <summary>别名 <c>Cryptography::Sha3_256</c>：等价于声明中的目标类型。</summary>
    using Cryptography::Sha3_256;
    /// <summary>别名 <c>Cryptography::Sha3_384</c>：等价于声明中的目标类型。</summary>
    using Cryptography::Sha3_384;
    /// <summary>别名 <c>Cryptography::Sha3_512</c>：等价于声明中的目标类型。</summary>
    using Cryptography::Sha3_512;
    /// <summary>别名 <c>Cryptography::SHA3_224</c>：等价于声明中的目标类型。</summary>
    using Cryptography::SHA3_224;
    /// <summary>别名 <c>Cryptography::SHA3_256</c>：等价于声明中的目标类型。</summary>
    using Cryptography::SHA3_256;
    /// <summary>别名 <c>Cryptography::SHA3_384</c>：等价于声明中的目标类型。</summary>
    using Cryptography::SHA3_384;
    /// <summary>别名 <c>Cryptography::SHA3_512</c>：等价于声明中的目标类型。</summary>
    using Cryptography::SHA3_512;
    /// <summary>别名 <c>Cryptography::Shake128</c>：等价于声明中的目标类型。</summary>
    using Cryptography::Shake128;
    /// <summary>别名 <c>Cryptography::Shake256</c>：等价于声明中的目标类型。</summary>
    using Cryptography::Shake256;
}  // namespace ASL
