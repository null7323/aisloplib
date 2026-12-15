#pragma once

// ============================================================================
//  ASL/Security/Srp.h
//  SRP-6a（Secure Remote Password，RFC 2945 / RFC 5054）
//
//    * SrpGroup  —— 素数群（N, g）；内置 RFC 5054 附录 B 向量对应的
//                   1024 位群（其余群可按 RFC 5054 附录 A 自行注入）
//    * Srp6a     —— 三步流程的静态门面（模板参数为哈希类）：
//        1) 注册：GenerateVerifier(I, P, salt) → v = g^x mod N
//           （x = H(s | H(I ":" P))）
//        2) 握手：客户端 a→A = g^a；服务端 v,b→B = k·v + g^b
//           （k = H(N | PAD(g))，u = H(PAD(A) | PAD(B))）
//        3) 会话：S_client = (B − k·g^x)^(a + u·x) mod N
//                  S_server = (A · v^u)^b mod N；K = H(S)
//
//  模板参数 Hasher 决定 H（SRP-6a 现代部署常用 Sha256；RFC 5054 附录 B
//  的测试向量基于 Sha1，测试即用 Sha1 复现）。
// ============================================================================

#include "../Cryptography/Hash.h"
#include "../Cryptography/Rsa.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Memory/Memory.h"
#include "../String.h"

#include <cstring>

namespace ASL::Security
{
    /// <summary>SRP 素数群。</summary>
    struct SrpGroup
    {
        /// <summary>群名称（如 "RFC5054-1024"）。</summary>
        String Name;
        /// <summary>素数模数 N。</summary>
        ASL::Mathematics::BigInt Modulus;
        /// <summary>生成元 g。</summary>
        ASL::Mathematics::BigInt Generator;
    };

    /// <summary>RFC 5054 附录 A 推荐群。</summary>
    class SrpGroups final
    {
    public:
        /// <summary>禁用实例化，只提供内置群参数。</summary>
        SrpGroups() = delete;

        /// <summary>1024 位群（测试与兼容旧实现；新部署建议 2048+）。</summary>
        /// <returns>1024 位 SRP 群。</returns>
        [[nodiscard]] static SrpGroup Rfc5054_1024()
        {
            SrpGroup group;
            group.Name = String("RFC5054-1024");
            group.Modulus = FromHex(String(
                "EEAF0AB9ADB38DD69C33F80AFA8FC5E86072618775FF3C0B9EA2314C"
                "9C256576D674DF7496EA81D3383B4813D692C6E0E0D5D8E250B98BE4"
                "8E495C1D6089DAD15DC7D7B46154D6B6CE8EF4AD69B15D4982559B29"
                "7BCF1885C529F566660E57EC68EDBC3C05726CC02FD4CBF4976EAA9A"
                "FD5138FE8376435B9FC61D2FC0EB06E3"));
            group.Generator = ASL::Mathematics::BigInt(static_cast<UInt32>(2));
            return group;
        }

    private:
        /// <summary>把大端十六进制文本转成 BigInt。</summary>
        /// <param name="hex">十六进制文本（大小写均可）。</param>
        /// <returns>对应整数。</returns>
        [[nodiscard]] static ASL::Mathematics::BigInt FromHex(const String& hex)
        {
            Collections::List<Byte> bytes;
            bytes.Resize(hex.Length() / 2);
            for (SizeType index = 0; index < bytes.Count(); ++index)
            {
                const auto nibble = [](char c) -> int {
                    if (c >= '0' && c <= '9') { return c - '0'; }
                    if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
                    if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
                    return 0;
                };
                bytes[index] = static_cast<Byte>((nibble(hex[index * 2]) << 4) |
                                                 nibble(hex[index * 2 + 1]));
            }
            return ASL::Cryptography::RsaPrimitives::BytesToInteger(bytes.Data(), bytes.Count());
        }
    };

    /// <summary>SRP-6a 会话（Hasher 决定 H）。</summary>
    template <typename Hasher>
    class Srp6a
    {
    public:
        /// <summary>禁用实例化，协议步骤都是静态函数。</summary>
        Srp6a() = delete;

        /// <summary>生成随机临时私钥（256 位随机数）。</summary>
        /// <returns>私钥标量 a / b。</returns>
        [[nodiscard]] static ASL::Mathematics::BigInt GeneratePrivateScalar()
        {
            Byte random[32];
            ASL::Cryptography::SystemRandom::FillBytes(random, sizeof(random));
            random[0] = static_cast<Byte>(random[0] | 0x80u);   // 保证非零
            return ASL::Cryptography::RsaPrimitives::BytesToInteger(random, sizeof(random));
        }

        /// <summary>计算口令验证器 v = g^x mod N。</summary>
        /// <param name="group">SRP 群。</param>
        /// <param name="identity">用户名 I。</param>
        /// <param name="password">口令 P。</param>
        /// <param name="salt">盐字节。</param>
        /// <param name="saltLength">盐字节数。</param>
        /// <returns>验证器 v。</returns>
        [[nodiscard]] static ASL::Mathematics::BigInt GenerateVerifier(const SrpGroup& group,
                                                                  const StringView& identity,
                                                                  const StringView& password,
                                                                  const Byte* salt, SizeType saltLength)
        {
            const ASL::Mathematics::BigInt x = ComputeX(identity, password, salt, saltLength);
            return ASL::Mathematics::BigInt::ModPower(group.Generator, x, group.Modulus);
        }

        /// <summary>客户端临时公钥 A = g^a mod N。</summary>
        /// <param name="group">SRP 群。</param>
        /// <param name="privateScalar">私钥 a。</param>
        /// <returns>公钥 A。</returns>
        [[nodiscard]] static ASL::Mathematics::BigInt GenerateClientPublic(const SrpGroup& group,
                                                                      const ASL::Mathematics::BigInt& privateScalar)
        {
            return ASL::Mathematics::BigInt::ModPower(group.Generator, privateScalar, group.Modulus);
        }

        /// <summary>服务端临时公钥 B = (k·v + g^b) mod N。</summary>
        /// <param name="group">SRP 群。</param>
        /// <param name="verifier">验证器 v。</param>
        /// <param name="privateScalar">私钥 b。</param>
        /// <returns>公钥 B；非法（B ≡ 0）时返回 0。</returns>
        [[nodiscard]] static ASL::Mathematics::BigInt GenerateServerPublic(const SrpGroup& group,
                                                                      const ASL::Mathematics::BigInt& verifier,
                                                                      const ASL::Mathematics::BigInt& privateScalar)
        {
            const ASL::Mathematics::BigInt k = ComputeK(group);
            const ASL::Mathematics::BigInt generatorPower =
                ASL::Mathematics::BigInt::ModPower(group.Generator, privateScalar, group.Modulus);
            ASL::Mathematics::BigInt value = k.Multiply(verifier).Modulo(group.Modulus) + generatorPower;
            value = value.Modulo(group.Modulus);
            if (value.Modulo(group.Modulus).IsZero())
            {
                return ASL::Mathematics::BigInt(static_cast<UInt32>(0));
            }
            return value;
        }

        /// <summary>客户端会话密钥 S = (B − k·g^x)^(a + u·x) mod N。</summary>
        /// <param name="group">SRP 群。</param>
        /// <param name="identity">用户名。</param>
        /// <param name="password">口令。</param>
        /// <param name="salt">盐。</param>
        /// <param name="saltLength">盐字节数。</param>
        /// <param name="clientPrivate">客户端私钥 a。</param>
        /// <param name="clientPublic">客户端公钥 A。</param>
        /// <param name="serverPublic">服务端公钥 B。</param>
        /// <param name="premasterSecret">输出预共享密钥 S。</param>
        /// <returns>B 非法（≡0 或 ≡1）时 false。</returns>
        [[nodiscard]] static bool TryComputeClientSession(
            const SrpGroup& group,
            const StringView& identity, const StringView& password,
            const Byte* salt, SizeType saltLength,
            const ASL::Mathematics::BigInt& clientPrivate,
            const ASL::Mathematics::BigInt& clientPublic,
            const ASL::Mathematics::BigInt& serverPublic,
            ASL::Mathematics::BigInt& premasterSecret)
        {
            if (serverPublic.IsZero() ||
                serverPublic.Modulo(group.Modulus).IsZero())
            {
                return false;
            }
            const ASL::Mathematics::BigInt k = ComputeK(group);
            const ASL::Mathematics::BigInt x = ComputeX(identity, password, salt, saltLength);
            const ASL::Mathematics::BigInt u = ComputeU(group, clientPublic, serverPublic);

            const ASL::Mathematics::BigInt generatorX =
                ASL::Mathematics::BigInt::ModPower(group.Generator, x, group.Modulus);
            // (B - k*g^x) mod N：结果可能为负，先取模再补 N
            ASL::Mathematics::BigInt base = serverPublic.Subtract(k.Multiply(generatorX));
            base = base.Modulo(group.Modulus);
            if (base.Sign() < 0)
            {
                base = base + group.Modulus;
            }
            const ASL::Mathematics::BigInt exponent = clientPrivate + u.Multiply(x);
            premasterSecret = ASL::Mathematics::BigInt::ModPower(base, exponent, group.Modulus);
            return true;
        }

        /// <summary>服务端会话密钥 S = (A · v^u)^b mod N。</summary>
        /// <param name="group">SRP 群。</param>
        /// <param name="verifier">验证器 v。</param>
        /// <param name="clientPublic">客户端公钥 A（必须非 0、非 ≡N）。</param>
        /// <param name="serverPublic">服务端公钥 B。</param>
        /// <param name="serverPrivate">服务端私钥 b。</param>
        /// <param name="premasterSecret">输出预共享密钥 S。</param>
        /// <returns>A 非法时 false（防 N-1 攻击）。</returns>
        [[nodiscard]] static bool TryComputeServerSession(
            const SrpGroup& group,
            const ASL::Mathematics::BigInt& verifier,
            const ASL::Mathematics::BigInt& clientPublic,
            const ASL::Mathematics::BigInt& serverPublic,
            const ASL::Mathematics::BigInt& serverPrivate,
            ASL::Mathematics::BigInt& premasterSecret)
        {
            if (clientPublic.IsZero() ||
                clientPublic.Modulo(group.Modulus).IsZero())
            {
                return false;   // A ≡ 0
            }
            if ((clientPublic + ASL::Mathematics::BigInt(static_cast<UInt32>(1)))
                    .Modulo(group.Modulus)
                    .IsZero())
            {
                return false;   // A ≡ N-1（等价于 ±1 攻击）
            }
            const ASL::Mathematics::BigInt u = ComputeU(group, clientPublic, serverPublic);
            const ASL::Mathematics::BigInt verifierPower =
                ASL::Mathematics::BigInt::ModPower(verifier, u, group.Modulus);
            const ASL::Mathematics::BigInt base =
                clientPublic.Multiply(verifierPower).Modulo(group.Modulus);
            premasterSecret =
                ASL::Mathematics::BigInt::ModPower(base, serverPrivate, group.Modulus);
            return true;
        }

        /// <summary>k = H(N | PAD(g))（PAD 到 N 的字节长度）。</summary>
        /// <param name="group">SRP 群。</param>
        /// <returns>k 值。</returns>
        [[nodiscard]] static ASL::Mathematics::BigInt ComputeK(const SrpGroup& group)
        {
            Hasher hasher;
            AppendBigIntPadded(hasher, group.Modulus, group.Modulus);
            AppendBigIntPadded(hasher, group.Generator, group.Modulus);
            Byte digest[64];
            hasher.Final(digest);
            return ASL::Cryptography::RsaPrimitives::BytesToInteger(digest, Hasher::DigestSize);
        }

        /// <summary>x = H(s | H(I ":" P))。</summary>
        /// <param name="identity">用户名。</param>
        /// <param name="password">口令。</param>
        /// <param name="salt">盐。</param>
        /// <param name="saltLength">盐字节数。</param>
        /// <returns>x 值。</returns>
        [[nodiscard]] static ASL::Mathematics::BigInt ComputeX(const StringView& identity,
                                                          const StringView& password,
                                                          const Byte* salt, SizeType saltLength)
        {
            // 内层：H(I ":" P)
            Hasher inner;
            inner.Update(identity.Data(), identity.Length());
            inner.Update(":", 1);
            inner.Update(password.Data(), password.Length());
            Byte innerDigest[64];
            inner.Final(innerDigest);

            // 外层：H(s | innerDigest)
            Hasher outer;
            if (salt != nullptr && saltLength != 0)
            {
                outer.Update(salt, saltLength);
            }
            outer.Update(innerDigest, Hasher::DigestSize);
            Byte digest[64];
            outer.Final(digest);
            return ASL::Cryptography::RsaPrimitives::BytesToInteger(digest, Hasher::DigestSize);
        }

        /// <summary>u = H(PAD(A) | PAD(B))。</summary>
        /// <param name="group">SRP 群。</param>
        /// <param name="clientPublic">A。</param>
        /// <param name="serverPublic">B。</param>
        /// <returns>u 值。</returns>
        [[nodiscard]] static ASL::Mathematics::BigInt ComputeU(const SrpGroup& group,
                                                          const ASL::Mathematics::BigInt& clientPublic,
                                                          const ASL::Mathematics::BigInt& serverPublic)
        {
            Hasher hasher;
            AppendBigIntPadded(hasher, clientPublic, group.Modulus);
            AppendBigIntPadded(hasher, serverPublic, group.Modulus);
            Byte digest[64];
            hasher.Final(digest);
            return ASL::Cryptography::RsaPrimitives::BytesToInteger(digest, Hasher::DigestSize);
        }

        /// <summary>把 BigInt 以大端定长字节写入哈希（PAD 到 modulus 的字节数）。</summary>
        /// <param name="hasher">哈希实例。</param>
        /// <param name="value">整数。</param>
        /// <param name="modulus">用于确定 PAD 长度的模数。</param>
        static void AppendBigIntPadded(Hasher& hasher, const ASL::Mathematics::BigInt& value,
                                       const ASL::Mathematics::BigInt& modulus)
        {
            const SizeType paddedLength = (modulus.BitLength() + 7) / 8;
            Collections::List<Byte> buffer;
            buffer.Resize(paddedLength);
            ASL::Cryptography::RsaPrimitives::IntegerToBytes(value, buffer.Data(), buffer.Count());
            hasher.Update(buffer.Data(), buffer.Count());
        }
    };
}  // namespace ASL::Security
