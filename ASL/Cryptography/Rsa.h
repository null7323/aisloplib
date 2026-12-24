#pragma once

// ============================================================================
//  ASL/Cryptography/Rsa.h
//  RSA 公钥密码（基于 BigInt）
//
//  提供：
//    * 密钥生成（随机素数 + Miller-Rabin 素性检测 + 扩展欧几里得求逆）
//    * 教科书式加 / 解密（明文必须小于模数）
//    * PKCS#1 v1.5 填充（EME-PKCS1-v1_5），使加密具备随机性
//    * 数字签名（对消息摘要做私钥运算，配合 SHA-256）
//
//  安全提示：
//    * 生产环境请使用 OAEP 填充与 ≥ 2048 位密钥；这里实现 v1.5 仅作示例与互操作。
//    * 素数搜索耗时随位数增长，测试建议使用 512 / 768 位。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Mathematics/BigInt.h"
#include "Hash.h"
#include "Random.h"

#include <cstring>

namespace ASL::Cryptography
{
    // ========================================================================
    //  字节 ↔ 大整数（OS2IP / I2OSP）
    // ========================================================================
    /// <summary>类型 <c>RsaPrimitives</c>：职责与用法见下列公开成员。</summary>
    class RsaPrimitives
    {
    public:
        /// <summary>大端字节串 → 非负大整数</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Mathematics::BigInt BytesToInteger(const Byte* data, SizeType length)
        {
            Mathematics::BigInt result;
            for (SizeType i = 0; i < length; ++i)
            {
                result = result * Mathematics::BigInt(256);
                result = result + Mathematics::BigInt(static_cast<UInt32>(data[i]));
            }
            return result;
        }

        /// <summary>非负大整数 → 定长大端字节串</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void IntegerToBytes(const Mathematics::BigInt& value, Byte* output, SizeType length)
        {
            std::memset(output, 0, length);

            Mathematics::BigInt remaining = value;
            for (SizeType i = length; i > 0; --i)
            {
                Mathematics::BigInt quotient;
                Mathematics::BigInt remainder;
                Mathematics::BigInt::DivRem(remaining, Mathematics::BigInt(256), quotient, remainder);

                UInt64 digit = 0;
                if (!remainder.TryToInt64(reinterpret_cast<Int64&>(digit)))
                {
                    digit = 0;
                }
                output[i - 1] = static_cast<Byte>(digit);
                remaining = quotient;
                if (remaining.IsZero())
                {
                    break;
                }
            }
        }
    };

    // ========================================================================
    //  RSA 公钥
    // ========================================================================
    /// <summary>类型 <c>RsaPublicKey</c>：职责与用法见下列公开成员。</summary>
    class RsaPublicKey
    {
    public:
        /// <summary>字段 <c>n</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt Modulus;      // n
        /// <summary>字段 <c>e</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt Exponent;     // e

        /// <summary>提供 <c>RsaPublicKey</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RsaPublicKey() = default;

        /// <summary>提供 <c>RsaPublicKey</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="modulus">其类型与用途由方法签名决定。</param>
        /// <param name="exponent">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RsaPublicKey(Mathematics::BigInt modulus, Mathematics::BigInt exponent)
            : Modulus(std::move(modulus))
            , Exponent(std::move(exponent))
        {}

        /// <summary>模长（字节）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ModulusSize() const
        {
            return (Modulus.BitLength() + 7) / 8;
        }

        /// <summary>原始 RSA 运算：c = m^e mod n</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt EncryptInteger(const Mathematics::BigInt& message) const
        {
            return Mathematics::BigInt::ModPower(message, Exponent, Modulus);
        }

        /// <summary>验证签名：恢复摘要并比对</summary>
        [[nodiscard]] bool VerifyHash(const Byte* digest, SizeType digestLength,
                                      const Mathematics::BigInt& signature) const
        {
            Mathematics::BigInt recovered = Mathematics::BigInt::ModPower(signature, Exponent, Modulus);
            Collections::List<Byte> buffer;
            buffer.Resize(ModulusSize());
            RsaPrimitives::IntegerToBytes(recovered, buffer.Data(), buffer.Count());

            // DER 前缀后的摘要应出现在末尾
            if (digestLength > buffer.Count())
            {
                return false;
            }
            SizeType offset = buffer.Count() - digestLength;
            for (SizeType i = 0; i < digestLength; ++i)
            {
                if (buffer[offset + i] != digest[i])
                {
                    return false;
                }
            }
            return true;
        }
    };

    // ========================================================================
    //  RSA 私钥
    // ========================================================================
    /// <summary>类型 <c>RsaPrivateKey</c>：职责与用法见下列公开成员。</summary>
    class RsaPrivateKey
    {
    public:
        /// <summary>字段 <c>n</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt Modulus;        // n = p·q
        /// <summary>字段 <c>e</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt PublicExponent; // e
        /// <summary>字段 <c>d</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt PrivateExponent;// d
        /// <summary>字段 <c>p</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt Prime1;         // p
        /// <summary>字段 <c>q</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt Prime2;         // q

        /// <summary>提供 <c>RsaPrivateKey</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RsaPrivateKey() = default;

        /// <summary>提供 <c>ModulusSize</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ModulusSize() const
        {
            return (Modulus.BitLength() + 7) / 8;
        }

        /// <summary>原始 RSA 运算：m = c^d mod n（带 CRT 加速）</summary>
        /// <param name="cipher">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt DecryptInteger(const Mathematics::BigInt& cipher) const
        {
            if (Prime1.IsZero() || Prime2.IsZero())
            {
                return Mathematics::BigInt::ModPower(cipher, PrivateExponent, Modulus);
            }

            // 中国剩余定理：两次半长模幂，比一次全长快约 3~4 倍
            Mathematics::BigInt dP = PrivateExponent.Modulo(Prime1 - Mathematics::BigInt(1));
            Mathematics::BigInt dQ = PrivateExponent.Modulo(Prime2 - Mathematics::BigInt(1));
            Mathematics::BigInt qInverse;

            if (!Mathematics::BigInt::TryModularInverse(Prime2, Prime1, qInverse))
            {
                return Mathematics::BigInt::ModPower(cipher, PrivateExponent, Modulus);
            }

            Mathematics::BigInt m1 = Mathematics::BigInt::ModPower(cipher, dP, Prime1);
            Mathematics::BigInt m2 = Mathematics::BigInt::ModPower(cipher, dQ, Prime2);

            // Modulo 的符号跟随被除数，m1 - m2 为负时余数也是负的，
            // 必须手工搬回 [0, p) 区间，否则 CRT 结果会落到负数上。
            Mathematics::BigInt difference = (m1 - m2).Modulo(Prime1);
            if (difference.Sign() < 0)
            {
                difference = difference + Prime1;
            }
            Mathematics::BigInt h = (difference * qInverse).Modulo(Prime1);
            if (h.Sign() < 0)
            {
                h = h + Prime1;
            }

            Mathematics::BigInt result = m2 + (h * Prime2);
            if (result >= Modulus)
            {
                result = result.Modulo(Modulus);
            }
            return result;
        }

        /// <summary>对摘要签名（PKCS#1 v1.5：0x00 01 FF..FF 00 || DigestInfo）</summary>
        /// <param name="digest">其类型与用途由方法签名决定。</param>
        /// <param name="digestLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt SignHash(const Byte* digest, SizeType digestLength) const
        {
            SizeType modulusBytes = ModulusSize();

            // SHA-256 的 DigestInfo 前缀（DER 编码）
            static const Byte sha256Prefix[19] = {
                0x30, 0x31, 0x30, 0x0D, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01,
                0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20
            };

            Collections::List<Byte> block;
            block.Resize(modulusBytes);
            std::memset(block.Data(), 0xFF, modulusBytes);

            block[0] = 0x00;
            block[1] = 0x01;

            SizeType payloadLength = sizeof(sha256Prefix) + digestLength;
            SizeType dataStart = modulusBytes - payloadLength;
            block[modulusBytes - payloadLength - 1] = 0x00;
            std::memcpy(block.Data() + dataStart, sha256Prefix, sizeof(sha256Prefix));
            std::memcpy(block.Data() + dataStart + sizeof(sha256Prefix), digest, digestLength);

            Mathematics::BigInt message = RsaPrimitives::BytesToInteger(block.Data(), modulusBytes);
            return DecryptInteger(message);
        }

        /// <summary>提取公钥</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] RsaPublicKey GetPublicKey() const
        {
            return RsaPublicKey(Modulus, PublicExponent);
        }
    };

    // ========================================================================
    //  RSA-PSS（RSASSA-PSS，PKCS#1 v2.1 §8 / §9.1）
    //
    //  为什么需要它
    //  -----------------------------------------------------------------------
    //  TLS 1.3 的 CertificateVerify 禁止使用 PKCS#1 v1.5，
    //  只能走 rsa_pss_rsae_sha256（RFC 8446 §4.4.3）。没有 PSS 就没有
    //  TLS 1.3 客户端，所以这里把 EMSA-PSS 的编码/校验补齐。
    //
    //  结构
    //  -----------------------------------------------------------------------
    //      EM = maskedDB || H || 0xbc
    //      maskedDB = DB xor MGF1(H, emLen - hLen - 1)
    //      DB = PS(0x00 …) || 0x01 || salt
    //    emBits = modBits - 1，emLen = ceil(emBits / 8)，最高位必须为 0。
    // ========================================================================
    /// <summary>类型 <c>RsaPss</c>：职责与用法见下列公开成员。</summary>
    class RsaPss
    {
    public:
        /// <summary>MGF1（掩码生成函数）：T = Hash(seed || counter)，counter 为 4 字节大端</summary>
        [[nodiscard]] static Collections::List<Byte> MaskGenerate(const Byte* seed, SizeType seedLength,
                                                                  SizeType maskLength)
        {
            Collections::List<Byte> mask;
            mask.Resize(maskLength);
            Collections::List<Byte> input;
            for (SizeType i = 0; i < seedLength; ++i)
            {
                input.PushBack(seed[i]);
            }
            const SizeType inputLength = seedLength;
            input.Resize(inputLength + 4);

            SizeType offset = 0;
            UInt32 counter = 0;
            while (offset < maskLength)
            {
                input[inputLength + 0] = static_cast<Byte>((counter >> 24) & 0xFF);
                input[inputLength + 1] = static_cast<Byte>((counter >> 16) & 0xFF);
                input[inputLength + 2] = static_cast<Byte>((counter >> 8) & 0xFF);
                input[inputLength + 3] = static_cast<Byte>(counter & 0xFF);

                const Collections::List<Byte> block =
                    Sha256::Compute(input.Data(), input.Count());
                for (SizeType i = 0; i < block.Count() && offset < maskLength; ++i)
                {
                    mask[offset++] = block[i];
                }
                ++counter;
            }
            return mask;
        }

        /// <summary>EMSA-PSS 编码。emBits = 模数位数 - 1；失败（盐放不下）返回 false</summary>
        [[nodiscard]] static bool Encode(const Byte* hash, SizeType hashLength, SizeType emBits,
                                         const Byte* salt, SizeType saltLength,
                                         Collections::List<Byte>& encoded)
        {
            const SizeType emLength = (emBits + 7) / 8;
            if (hashLength == 0 || saltLength > emLength || emLength < hashLength + saltLength + 2)
            {
                return false;
            }

            Collections::List<Byte> dataBlock;   // DB = PS || 0x01 || salt
            dataBlock.Resize(emLength - hashLength - 1, static_cast<Byte>(0));
            const SizeType psLength = emLength - saltLength - hashLength - 2;
            dataBlock[psLength] = 0x01;
            for (SizeType i = 0; i < saltLength; ++i)
            {
                dataBlock[psLength + 1 + i] = salt[i];
            }

            // H = Hash(0x00 * 8 || mHash || salt)
            Collections::List<Byte> hashInput;
            hashInput.Resize(8, static_cast<Byte>(0));
            for (SizeType i = 0; i < hashLength; ++i)
            {
                hashInput.PushBack(hash[i]);
            }
            for (SizeType i = 0; i < saltLength; ++i)
            {
                hashInput.PushBack(salt[i]);
            }
            const Collections::List<Byte> digest = Sha256::Compute(hashInput.Data(), hashInput.Count());

            const Collections::List<Byte> mask =
                MaskGenerate(digest.Data(), digest.Count(), dataBlock.Count());
            for (SizeType i = 0; i < dataBlock.Count(); ++i)
            {
                dataBlock[i] = static_cast<Byte>(dataBlock[i] ^ mask[i]);
            }
            // 最高位必须清零（modBits-1 位）
            const SizeType unusedBits = emLength * 8 - emBits;
            if (unusedBits > 0)
            {
                dataBlock[0] &= static_cast<Byte>(0xFF >> unusedBits);
            }

            encoded.Clear();
            for (SizeType i = 0; i < dataBlock.Count(); ++i)
            {
                encoded.PushBack(dataBlock[i]);
            }
            for (SizeType i = 0; i < digest.Count(); ++i)
            {
                encoded.PushBack(digest[i]);
            }
            encoded.PushBack(0xBC);
            return true;
        }

        /// <summary>EMSA-PSS 校验（saltLength 为期望的盐长度，SHA-256 下通常 32）</summary>
        [[nodiscard]] static bool Verify(const Byte* hash, SizeType hashLength, SizeType emBits,
                                         const Byte* encoded, SizeType encodedLength,
                                         SizeType saltLength = 32)
        {
            const SizeType emLength = (emBits + 7) / 8;
            if (encodedLength != emLength || hashLength == 0 || emLength < hashLength + saltLength + 2)
            {
                return false;
            }
            if (encoded[emLength - 1] != 0xBC)
            {
                return false;
            }

            const SizeType dbLength = emLength - hashLength - 1;
            Collections::List<Byte> dataBlock;
            dataBlock.Resize(dbLength);
            for (SizeType i = 0; i < dbLength; ++i)
            {
                dataBlock[i] = encoded[i];
            }
            const Collections::List<Byte> mask =
                MaskGenerate(encoded + dbLength, hashLength, dbLength);
            for (SizeType i = 0; i < dbLength; ++i)
            {
                dataBlock[i] = static_cast<Byte>(dataBlock[i] ^ mask[i]);
            }

            const SizeType unusedBits = emLength * 8 - emBits;
            if (unusedBits > 0)
            {
                dataBlock[0] &= static_cast<Byte>(0xFF >> unusedBits);
            }

            // DB 必须是 0x00…0x00 0x01 salt
            const SizeType psLength = emLength - saltLength - hashLength - 2;
            for (SizeType i = 0; i < psLength; ++i)
            {
                if (dataBlock[i] != 0)
                {
                    return false;
                }
            }
            if (dataBlock[psLength] != 0x01)
            {
                return false;
            }

            Collections::List<Byte> hashInput;
            hashInput.Resize(8, static_cast<Byte>(0));
            for (SizeType i = 0; i < hashLength; ++i)
            {
                hashInput.PushBack(hash[i]);
            }
            for (SizeType i = 0; i < saltLength; ++i)
            {
                hashInput.PushBack(dataBlock[psLength + 1 + i]);
            }
            const Collections::List<Byte> digest = Sha256::Compute(hashInput.Data(), hashInput.Count());

            Byte difference = 0;
            for (SizeType i = 0; i < digest.Count(); ++i)
            {
                difference = static_cast<Byte>(difference | (digest[i] ^ encoded[dbLength + i]));
            }
            return difference == 0;
        }

        /// <summary>用私钥对摘要做 PSS 签名（签名值以模长大端字节返回）</summary>
        [[nodiscard]] static Collections::List<Byte> SignHash(const RsaPrivateKey& key,
                                                              const Byte* hash, SizeType hashLength,
                                                              const Byte* salt, SizeType saltLength)
        {
            Collections::List<Byte> signature;
            const SizeType modulusBits = key.Modulus.BitLength();
            if (modulusBits < 8)
            {
                return signature;
            }
            const SizeType emBits = modulusBits - 1;
            Collections::List<Byte> encoded;
            if (!Encode(hash, hashLength, emBits, salt, saltLength, encoded))
            {
                return signature;
            }
            const Mathematics::BigInt message = RsaPrimitives::BytesToInteger(encoded.Data(),
                                                                             encoded.Count());
            const Mathematics::BigInt value = key.DecryptInteger(message);
            signature.Resize(key.ModulusSize());
            RsaPrimitives::IntegerToBytes(value, signature.Data(), signature.Count());
            return signature;
        }

        /// <summary>用公钥验证 PSS 签名</summary>
        [[nodiscard]] static bool VerifyHash(const RsaPublicKey& key, const Byte* hash,
                                             SizeType hashLength, const Byte* signature,
                                             SizeType signatureLength, SizeType saltLength = 32)
        {
            const SizeType modulusBytes = key.ModulusSize();
            if (signatureLength != modulusBytes || modulusBytes == 0)
            {
                return false;
            }
            const Mathematics::BigInt value = RsaPrimitives::BytesToInteger(signature, signatureLength);
            if (value >= key.Modulus)
            {
                return false;
            }
            const Mathematics::BigInt recovered = key.EncryptInteger(value);
            Collections::List<Byte> encoded;
            encoded.Resize(modulusBytes);
            RsaPrimitives::IntegerToBytes(recovered, encoded.Data(), encoded.Count());

            const SizeType emBits = key.Modulus.BitLength() - 1;
            return Verify(hash, hashLength, emBits, encoded.Data(), encoded.Count(), saltLength);
        }
    };

    // ========================================================================
    //  RSA 密钥生成与加解密
    // ========================================================================
    /// <summary>类型 <c>Rsa</c>：职责与用法见下列公开成员。</summary>
    class Rsa
    {
    public:
        /// <summary>PKCS#1 v1.5 加密填充：0x00 02 || 非零随机 PS || 0x00 || M</summary>
        static void ApplyEncryptionPadding(Collections::List<Byte>& block, SizeType modulusBytes,
                                          const Byte* message, SizeType messageLength,
                                          SizeType& dataStart)
        {
            block.Resize(modulusBytes);
            block[0] = 0x00;
            block[1] = 0x02;

            SizeType paddingLength = modulusBytes - messageLength - 3;
            for (SizeType i = 0; i < paddingLength; ++i)
            {
                Byte value = 0;
                while (value == 0)
                {
                    value = static_cast<Byte>(SystemRandom::NextUInt64() & 0xFF);
                }
                block[2 + i] = value;
            }
            block[2 + paddingLength] = 0x00;
            dataStart = modulusBytes - messageLength;
            std::memcpy(block.Data() + dataStart, message, messageLength);
        }

        /// <summary>生成密钥对。exponent 通常用 65537。</summary>
        static void GenerateKeyPair(SizeType bitLength, RsaPrivateKey& privateKey,
                                    RsaPublicKey& publicKey, UInt32 exponent = 65537)
        {
            using Mathematics::BigInt;

            SizeType halfBits = bitLength / 2;

            BigInt e(static_cast<UInt32>(exponent));
            BigInt p;
            BigInt q;

            while (true)
            {
                p = GeneratePrime(halfBits);
                if ((p - BigInt(1)).Modulo(e).IsZero())
                {
                    continue;   // p-1 必须与 e 互素
                }
                break;
            }

            while (true)
            {
                q = GeneratePrime(bitLength - halfBits);
                if (q == p || (q - BigInt(1)).Modulo(e).IsZero())
                {
                    continue;
                }
                break;
            }

            BigInt n = p.Multiply(q);
            BigInt phi = (p - BigInt(1)).Multiply(q - BigInt(1));

            BigInt d;
            while (!BigInt::TryModularInverse(e, phi, d))
            {
                q = GeneratePrime(bitLength - halfBits);
                n = p.Multiply(q);
                phi = (p - BigInt(1)).Multiply(q - BigInt(1));
            }

            privateKey.Modulus = n;
            privateKey.PublicExponent = e;
            privateKey.PrivateExponent = d;
            privateKey.Prime1 = p;
            privateKey.Prime2 = q;

            publicKey.Modulus = n;
            publicKey.Exponent = e;
        }

        /// <summary>加密（带 PKCS#1 v1.5 随机填充）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Collections::List<Byte> Encrypt(const RsaPublicKey& key, const Byte* message, SizeType length)
        {
            Collections::List<Byte> block;
            SizeType dataStart = 0;
            ApplyEncryptionPadding(block, key.ModulusSize(), message, length, dataStart);

            Mathematics::BigInt m = RsaPrimitives::BytesToInteger(block.Data(), block.Count());
            Mathematics::BigInt c = key.EncryptInteger(m);

            Collections::List<Byte> output;
            output.Resize(key.ModulusSize());
            RsaPrimitives::IntegerToBytes(c, output.Data(), output.Count());
            return output;
        }

        /// <summary>解密（去掉 PKCS#1 v1.5 填充）</summary>
        static bool Decrypt(const RsaPrivateKey& key, const Byte* cipher, SizeType length,
                            Collections::List<Byte>& message)
        {
            Mathematics::BigInt c = RsaPrimitives::BytesToInteger(cipher, length);
            Mathematics::BigInt m = key.DecryptInteger(c);

            Collections::List<Byte> block;
            block.Resize(key.ModulusSize());
            RsaPrimitives::IntegerToBytes(m, block.Data(), block.Count());

            if (block.Count() < 11 || block[0] != 0x00 || block[1] != 0x02)
            {
                return false;
            }

            SizeType index = 2;
            while (index < block.Count() && block[index] != 0x00)
            {
                ++index;
            }
            if (index >= block.Count() || index < 10)
            {
                return false;
            }
            ++index;

            message.Clear();
            message.Reserve(length);
            for (SizeType i = index; i < block.Count(); ++i)
            {
                message.PushBack(block[i]);
            }
            return true;
        }

    private:
        /// <summary>生成一个 bits 位的随机素数（最高位置 1，末位置 1 保证为奇数）</summary>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Mathematics::BigInt GeneratePrime(SizeType bits)
        {
            using Mathematics::BigInt;

            SizeType bytes = (bits + 7) / 8;
            Collections::List<Byte> buffer;

            while (true)
            {
                buffer.Resize(bytes);
                SystemRandom::FillBytes(buffer.Data(), bytes);

                // 保证位数：最高位置 1；末位置 1 保证奇数
                buffer[0] = static_cast<Byte>(buffer[0] | 0x80);
                buffer[bytes - 1] = static_cast<Byte>(buffer[bytes - 1] | 0x01);

                BigInt candidate = RsaPrimitives::BytesToInteger(buffer.Data(), bytes);

                // 把多余的位裁掉，确保恰好是 bits 位
                if (candidate.BitLength() > bits)
                {
                    candidate = candidate >> (candidate.BitLength() - bits);
                }

                if (candidate.IsProbablePrime(20))
                {
                    return candidate;
                }
            }
        }
    };

}  // namespace ASL::Cryptography
