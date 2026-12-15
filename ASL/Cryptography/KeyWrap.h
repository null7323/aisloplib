#pragma once

// ============================================================================
//  ASL/Cryptography/KeyWrap.h
//  AES 密钥包装（RFC 3394 AES-KW 与 RFC 5649 AES-KWP）
//
//  用途
//  --------------------------------------------------------------------------
//  把"密钥材料"用另一个密钥（KEK）加密，要求密文长度只比明文多 8 字节
//  （或 16 字节，带填充时），并且能检测篡改。与 AES-CBC 相比，KW 不需要
//  IV、不需要额外 MAC，是 JOSE / PKCS#11 / 云 KMS 的标准做法。
//
//  .NET 10 的对应 API
//  --------------------------------------------------------------------------
//  .NET 10 在 Aes 上新增了 WrapKey / UnwrapKey（AES KeyWrap with Padding），
//  这里的 AesKeyWrap::WrapWithPadding / UnwrapWithPadding 就是同一功能；
//  Wrap / Unwrap 对应不带填充的 RFC 3394 版本。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 全程只调用 Aes::EncryptBlock / DecryptBlock（单分组），不引入新的分组模式；
//  * 解包时严格校验完整性向量（AIV）与 MLI 长度，任何不一致都返回 false，
//    调用方不会拿到"部分解密"的数据。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "Symmetric.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>类型 <c>AesKeyWrap</c>：职责与用法见下列公开成员。</summary>
    class AesKeyWrap
    {
    private:
        static constexpr Byte DefaultIv[8] = { 0xA6, 0xA6, 0xA6, 0xA6, 0xA6, 0xA6, 0xA6, 0xA6 };
        static constexpr UInt32 IvPrefix = 0xA65959A6u;   // RFC 5649 的 AIV 前缀

        static void XorUInt64(Byte block[8], UInt64 value) noexcept
        {
            for (Int32 i = 7; i >= 0; --i)
            {
                block[i] ^= static_cast<Byte>(value & 0xFF);
                value >>= 8;
            }
        }

        static UInt64 ReadUInt64(const Byte block[8]) noexcept
        {
            UInt64 value = 0;
            for (Int32 i = 0; i < 8; ++i)
            {
                value = (value << 8) | block[i];
            }
            return value;
        }

        static void WriteUInt64(Byte block[8], UInt64 value) noexcept
        {
            for (Int32 i = 7; i >= 0; --i)
            {
                block[i] = static_cast<Byte>(value & 0xFF);
                value >>= 8;
            }
        }

        /// <summary>RFC 3394 的包装核心：A 为完整性向量，R 为 n 个 64 位块</summary>
        static void WrapCore(const Aes& key, const Byte initialVector[8], Byte* blocks,
                             SizeType blockCount) noexcept
        {
            Byte a[16];
            Byte b[16];
            std::memcpy(a, initialVector, 8);

            for (Int32 round = 0; round < 6; ++round)
            {
                for (SizeType i = 0; i < blockCount; ++i)
                {
                    std::memcpy(a + 8, blocks + i * 8, 8);
                    key.EncryptBlock(a, b);
                    UInt64 counter = static_cast<UInt64>(blockCount) * static_cast<UInt64>(round) +
                                     static_cast<UInt64>(i) + 1;
                    std::memcpy(a, b, 8);
                    XorUInt64(a, counter);
                    std::memcpy(blocks + i * 8, b + 8, 8);
                }
            }
            std::memcpy(blocks - 8, a, 8);
        }

        /// <summary>
        /// 逆运算。expectedIv 非空时做完整性向量比对；否则把恢复出的 A 写入
        /// recoveredIv（RFC 5649 的 AIV 里带 MLI，事先无法预知）
        /// </summary>
        static bool UnwrapCore(const Aes& key, const Byte* expectedIv, Byte* blocks,
                              SizeType blockCount, Byte* recoveredIv = nullptr) noexcept
        {
            Byte a[16];
            Byte b[16];
            std::memcpy(a, blocks - 8, 8);

            for (Int32 round = 5; round >= 0; --round)
            {
                for (SizeType i = blockCount; i-- > 0;)
                {
                    UInt64 counter = static_cast<UInt64>(blockCount) * static_cast<UInt64>(round) +
                                     static_cast<UInt64>(i) + 1;
                    std::memcpy(b, a, 8);
                    XorUInt64(b, counter);
                    std::memcpy(b + 8, blocks + i * 8, 8);
                    key.DecryptBlock(b, a);
                    std::memcpy(blocks + i * 8, a + 8, 8);
                }
            }
            if (expectedIv != nullptr)
            {
                return std::memcmp(a, expectedIv, 8) == 0;
            }
            if (recoveredIv != nullptr)
            {
                std::memcpy(recoveredIv, a, 8);
            }
            return true;
        }

    public:
        /// <summary>RFC 3394：明文必须是 8 字节的整数倍且至少 16 字节</summary>
        static bool Wrap(const Aes& key, const Byte* plaintext, SizeType length,
                         Collections::List<Byte>& output)
        {
            output.Clear();
            if (plaintext == nullptr || length < 16 || (length % 8) != 0)
            {
                return false;
            }

            SizeType blockCount = length / 8;
            // 预留 8 字节 A 的空间，方便 WrapCore 直接回写
            output.Resize(length + 8);
            std::memcpy(output.Data() + 8, plaintext, length);
            WrapCore(key, DefaultIv, output.Data() + 8, blockCount);
            return true;
        }

        /// <summary>RFC 3394 解包</summary>
        static bool Unwrap(const Aes& key, const Byte* ciphertext, SizeType length,
                           Collections::List<Byte>& output)
        {
            output.Clear();
            if (ciphertext == nullptr || length < 24 || (length % 8) != 0)
            {
                return false;
            }

            SizeType blockCount = length / 8 - 1;
            output.Resize(length);
            std::memcpy(output.Data(), ciphertext, length);
            if (!UnwrapCore(key, DefaultIv, output.Data() + 8, blockCount))
            {
                output.Clear();
                return false;
            }
            // 去掉前 8 字节的 A
            std::memmove(output.Data(), output.Data() + 8, length - 8);
            output.Resize(length - 8);
            return true;
        }

        /// <summary>RFC 5649：任意长度（≥ 1 字节），用零填充到 8 的倍数</summary>
        static bool WrapWithPadding(const Aes& key, const Byte* plaintext, SizeType length,
                                    Collections::List<Byte>& output)
        {
            output.Clear();
            if (plaintext == nullptr || length == 0)
            {
                return false;
            }

            SizeType paddedLength = (length + 7) / 8 * 8;
            SizeType blockCount = paddedLength / 8;

            Byte aiv[8];
            aiv[0] = static_cast<Byte>((IvPrefix >> 24) & 0xFF);
            aiv[1] = static_cast<Byte>((IvPrefix >> 16) & 0xFF);
            aiv[2] = static_cast<Byte>((IvPrefix >> 8) & 0xFF);
            aiv[3] = static_cast<Byte>(IvPrefix & 0xFF);
            aiv[4] = static_cast<Byte>((length >> 24) & 0xFF);
            aiv[5] = static_cast<Byte>((length >> 16) & 0xFF);
            aiv[6] = static_cast<Byte>((length >> 8) & 0xFF);
            aiv[7] = static_cast<Byte>(length & 0xFF);

            if (blockCount == 1)
            {
                // 单块：直接 AES(AIV | P)，密文 16 字节
                Byte block[16];
                std::memcpy(block, aiv, 8);
                std::memset(block + 8, 0, 8);
                std::memcpy(block + 8, plaintext, length);
                output.Resize(16);
                key.EncryptBlock(block, output.Data());
                return true;
            }

            output.Resize(paddedLength + 8);
            std::memset(output.Data() + 8, 0, paddedLength);
            std::memcpy(output.Data() + 8, plaintext, length);
            WrapCore(key, aiv, output.Data() + 8, blockCount);
            return true;
        }

        /// <summary>RFC 5649 解包；校验 AIV 前缀与 MLI 的合法性</summary>
        static bool UnwrapWithPadding(const Aes& key, const Byte* ciphertext, SizeType length,
                                      Collections::List<Byte>& output)
        {
            output.Clear();
            if (ciphertext == nullptr || length < 16 || (length % 8) != 0)
            {
                return false;
            }

            // R 的块数：密文 = 8 字节 A + R，因此 blockCount = length/8 - 1
            SizeType blockCount = length / 8 - 1;
            if (blockCount == 1)
            {
                Byte block[16];
                key.DecryptBlock(ciphertext, block);
                UInt32 prefix = (static_cast<UInt32>(block[0]) << 24) |
                                (static_cast<UInt32>(block[1]) << 16) |
                                (static_cast<UInt32>(block[2]) << 8) |
                                static_cast<UInt32>(block[3]);
                UInt32 messageLength = (static_cast<UInt32>(block[4]) << 24) |
                                       (static_cast<UInt32>(block[5]) << 16) |
                                       (static_cast<UInt32>(block[6]) << 8) |
                                       static_cast<UInt32>(block[7]);
                if (prefix != IvPrefix || messageLength == 0 || messageLength > 8)
                {
                    return false;
                }
                output.Resize(messageLength);
                std::memcpy(output.Data(), block + 8, messageLength);
                return true;
            }

            output.Resize(length);
            std::memcpy(output.Data(), ciphertext, length);
            Byte aiv[8] = {};
            if (!UnwrapCore(key, nullptr, output.Data() + 8, blockCount, aiv))
            {
                output.Clear();
                return false;
            }

            UInt32 prefix = (static_cast<UInt32>(aiv[0]) << 24) |
                            (static_cast<UInt32>(aiv[1]) << 16) |
                            (static_cast<UInt32>(aiv[2]) << 8) |
                            static_cast<UInt32>(aiv[3]);
            UInt32 messageLength = (static_cast<UInt32>(aiv[4]) << 24) |
                                   (static_cast<UInt32>(aiv[5]) << 16) |
                                   (static_cast<UInt32>(aiv[6]) << 8) |
                                   static_cast<UInt32>(aiv[7]);
            SizeType paddedLength = blockCount * 8;
            if (prefix != IvPrefix || messageLength == 0 ||
                messageLength > paddedLength || messageLength <= paddedLength - 8)
            {
                output.Clear();
                return false;
            }

            std::memmove(output.Data(), output.Data() + 8, paddedLength);
            output.Resize(messageLength);
            return true;
        }
    };
}  // namespace ASL::Cryptography
