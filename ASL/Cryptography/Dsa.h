#pragma once

// ============================================================================
//  ASL/Cryptography/Dsa.h
//  DSA（FIPS 186-4）—— 对应 System.Security.Cryptography.DSA
//
//  为什么还留着它
//  --------------------------------------------------------------------------
//  DSA 在 TLS 1.3 里已经不允许（只认 RSA-PSS / ECDSA / EdDSA），新系统也不该
//  再选它。但 XmlDsig、老式代码签名、部分政务/金融报文仍在用，而 .NET 也
//  保留着 DSA 类——作为“.NET 兼容库”，缺了它这些旧代码就没法搬过来。
//
//  实现
//  --------------------------------------------------------------------------
//  * 签名：r = (g^k mod p) mod q，s = k⁻¹(z + x·r) mod q（FIPS 186-4 §4.6）
//  * 验证：w = s⁻¹ mod q，u1 = z·w，u2 = r·w，
//          v = ((g^u1 · y^u2) mod p) mod q，v == r
//  * 摘要按 §4.6 截断：只取左侧 min(bitlen(q), bitlen(hash)) 位
//  * 两种签名格式：DER 的 SEQUENCE{r,s}（.NET 在 Unix/OpenSSL 下用）
//    与 P1363 定长 r||s（.NET 在 Windows CNG 下用）
//
//  密钥生成很慢
//  --------------------------------------------------------------------------
//  GenerateKey 需要在 2048 位空间里找 p = k·q + 1 的素数，2048 位模幂的
//  Miller-Rabin 每次要几十毫秒，实测可能要几十秒——它只适合“一次生成、
//  长期复用”的场景。批量使用请从外部导入参数（ImportParameters）。
//
//  安全边界
//  --------------------------------------------------------------------------
//  * 标量/模幂运算都非常数时间，随机数 k 直接来自 SystemRandom；
//  * 不校验导入参数是否满足 FIPS 186-4 的全部约束（只做基本范围检查）。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Mathematics/BigInt.h"
#include "Hash.h"
#include "Random.h"
#include "Asn1.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>DSA 参数（对应 .NET 的 DSAParameters）</summary>
    struct DsaParameters
    {
        Mathematics::BigInt P;   // 素数模
        Mathematics::BigInt Q;   // 160/224/256 位素因子（q | p-1）
        Mathematics::BigInt G;   // 生成元
        /// <summary>字段 <c>y</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt Y;   // 公钥 y = g^x mod p
        Mathematics::BigInt X;   // 私钥（导出公钥时为空）
    };

    /// <summary>类型 <c>Dsa</c>：职责与用法见下列公开成员。</summary>
    class Dsa
    {
    private:
        /// <summary>保存 <c>parameters</c> 的状态；类型与取值范围见声明。</summary>
        DsaParameters parameters;
        /// <summary>保存 <c>hasPrivateKey</c> 的状态；类型与取值范围见声明。</summary>
        bool hasPrivateKey = false;

        /// <summary>提供 <c>ModQ</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt ModQ(const Mathematics::BigInt& value) const
        {
            Mathematics::BigInt result = value.Modulo(parameters.Q);
            if (result.Sign() < 0)
            {
                result = result + parameters.Q;
            }
            return result;
        }

        /// <summary>FIPS 186-4 §4.6：取摘要最左侧 min(bitlen(q), bitlen(hash)) 位</summary>
        /// <param name="hash">其类型与用途由方法签名决定。</param>
        /// <param name="hashLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt HashToInteger(const Byte* hash, SizeType hashLength) const
        {
            const SizeType qBits = static_cast<SizeType>(parameters.Q.BitLength());
            const SizeType takeBytes = (qBits + 7) / 8;
            const SizeType useBytes = hashLength < takeBytes ? hashLength : takeBytes;

            Mathematics::BigInt value;
            for (SizeType i = 0; i < useBytes; ++i)
            {
                value = (value << 8) + Mathematics::BigInt(static_cast<UInt32>(hash[i]));
            }
            const SizeType valueBits = useBytes * 8;
            if (valueBits > qBits)
            {
                value = value >> (valueBits - qBits);
            }
            return value;
        }

        /// <summary>提供 <c>RandomScalar</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt RandomScalar() const
        {
            const SizeType bytes = (static_cast<SizeType>(parameters.Q.BitLength()) + 7) / 8;
            Byte buffer[64] = {};
            for (;;)
            {
                SystemRandom::FillBytes(buffer, bytes);
                Mathematics::BigInt candidate;
                for (SizeType i = 0; i < bytes; ++i)
                {
                    candidate = (candidate << 8) +
                                Mathematics::BigInt(static_cast<UInt32>(buffer[i]));
                }
                candidate = ModQ(candidate);
                if (!candidate.IsZero())
                {
                    return candidate;
                }
            }
        }

        [[nodiscard]] static Mathematics::BigInt ModInverse(const Mathematics::BigInt& value,
                                                            const Mathematics::BigInt& modulus)
        {
            Mathematics::BigInt inverse;
            if (!Mathematics::BigInt::TryModularInverse(value, modulus, inverse))
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("DSA: modular inverse does not exist."));
            }
            inverse = inverse.Modulo(modulus);
            if (inverse.Sign() < 0)
            {
                inverse = inverse + modulus;
            }
            return inverse;
        }

    public:
        /// <summary>提供 <c>Dsa</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Dsa() = default;

        /// <summary>提供 <c>Dsa</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Dsa(const DsaParameters& source)
        {
            ImportParameters(source);
        }

        // ---- 构造 ----------------------------------------------------------

        /// <summary>用私钥 x 与公开参数构造（公钥 y 由 g^x 算出）</summary>
        [[nodiscard]] static Dsa FromPrivateKey(const Mathematics::BigInt& p,
                                                const Mathematics::BigInt& q,
                                                const Mathematics::BigInt& g,
                                                const Mathematics::BigInt& x)
        {
            Dsa result;
            result.parameters.P = p;
            result.parameters.Q = q;
            result.parameters.G = g;
            result.parameters.X = x;
            result.parameters.Y = Mathematics::BigInt::ModPower(g, x, p);
            result.hasPrivateKey = true;
            return result;
        }

        /// <summary>只用公钥构造（验证签名用）</summary>
        [[nodiscard]] static Dsa FromPublicKey(const Mathematics::BigInt& p,
                                               const Mathematics::BigInt& q,
                                               const Mathematics::BigInt& g,
                                               const Mathematics::BigInt& y)
        {
            Dsa result;
            result.parameters.P = p;
            result.parameters.Q = q;
            result.parameters.G = g;
            result.parameters.Y = y;
            result.hasPrivateKey = false;
            return result;
        }

        /// <summary>提供 <c>ImportParameters</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ImportParameters(const DsaParameters& source)
        {
            if (source.P.IsZero() || source.Q.IsZero() || source.G.IsZero())
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(String("DSA: p, q and g are required."));
            }
            parameters = source;
            hasPrivateKey = !source.X.IsZero();
        }

        /// <summary>提供 <c>ExportParameters</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="includePrivateKey">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DsaParameters ExportParameters(bool includePrivateKey) const
        {
            DsaParameters result = parameters;
            if (!includePrivateKey)
            {
                result.X = Mathematics::BigInt();
            }
            return result;
        }

        /// <summary>判断当前对象是否具有 <c>HasPrivateKey</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasPrivateKey() const noexcept { return hasPrivateKey; }

        /// <summary>密钥位数（p 的位数）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] SizeType KeySize() const
        {
            return static_cast<SizeType>(parameters.P.BitLength());
        }

        // ---- 密钥生成（慢，见文件头）---------------------------------------

        /// <summary>构造并返回 <c>GenerateKey</c> 描述的新实例或结果。</summary>
        /// <param name="keySizeBits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Dsa GenerateKey(SizeType keySizeBits = 2048)
        {
            // q 的位长按 FIPS 186-4 的表选：1024 -> 160，2048/3072 -> 256
            const SizeType qBits = (keySizeBits <= 1024) ? 160 : 256;
            if (keySizeBits < 512 || keySizeBits > 4096)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(
                    String("DSA key size must be within [512, 4096]."));
            }

            // 1) 找一个 qBits 位的素数 q（最高位置 1，保证长度）
            Mathematics::BigInt q;
            for (;;)
            {
                Byte buffer[64] = {};
                const SizeType bytes = qBits / 8;
                SystemRandom::FillBytes(buffer, bytes);
                buffer[0] = static_cast<Byte>(buffer[0] | 0x80);
                q = Mathematics::BigInt(0);
                for (SizeType i = 0; i < bytes; ++i)
                {
                    q = (q << 8) + Mathematics::BigInt(static_cast<UInt32>(buffer[i]));
                }
                q = q | Mathematics::BigInt(1);   // 置为奇数
                if (q.IsProbablePrime(16))
                {
                    break;
                }
            }

            // 2) 找 p = k·q + 1，使 p 恰为 keySizeBits 位且为素数
            Mathematics::BigInt p;
            for (;;)
            {
                Byte buffer[512] = {};
                const SizeType kBytes = (keySizeBits - qBits) / 8;
                SystemRandom::FillBytes(buffer, kBytes);
                buffer[0] = static_cast<Byte>(buffer[0] | 0x80);
                Mathematics::BigInt k(0);
                for (SizeType i = 0; i < kBytes; ++i)
                {
                    k = (k << 8) + Mathematics::BigInt(static_cast<UInt32>(buffer[i]));
                }
                k = k | Mathematics::BigInt(1);
                p = k * q + Mathematics::BigInt(1);
                if (static_cast<SizeType>(p.BitLength()) != keySizeBits)
                {
                    continue;
                }
                if (p.IsProbablePrime(16))
                {
                    break;
                }
            }

            // 3) g = h^((p-1)/q) mod p，h 从 2 递增
            const Mathematics::BigInt exponent = (p - Mathematics::BigInt(1)) / q;
            Mathematics::BigInt g(1);
            for (UInt32 h = 2; h < 1000; ++h)
            {
                const Mathematics::BigInt candidate =
                    Mathematics::BigInt::ModPower(Mathematics::BigInt(h), exponent, p);
                if (candidate > Mathematics::BigInt(1))
                {
                    g = candidate;
                    break;
                }
            }
            if (g == Mathematics::BigInt(1))
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("DSA: failed to find a generator."));
            }

            // 4) 私钥 x ∈ [1, q-1]，公钥 y = g^x mod p
            Dsa result;
            result.parameters.P = p;
            result.parameters.Q = q;
            result.parameters.G = g;
            result.parameters.X = result.RandomScalar();
            result.parameters.Y =
                Mathematics::BigInt::ModPower(g, result.parameters.X, p);
            result.hasPrivateKey = true;
            return result;
        }

        // ---- 签名 / 验证 ---------------------------------------------------

        /// <summary>DER 编码（SEQUENCE{r,s}）</summary>
        /// <param name="hash">其类型与用途由方法签名决定。</param>
        /// <param name="hashLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> SignHash(const Byte* hash, SizeType hashLength) const
        {
            Mathematics::BigInt r;
            Mathematics::BigInt s;
            if (!TrySignHash(hash, hashLength, r, s))
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("DSA: signing failed."));
            }

            Asn1::DerWriter writer;
            writer.WriteSequence([&r, &s](Asn1::DerWriter& sequence) {
                sequence.WriteInteger(r);
                sequence.WriteInteger(s);
            });
            return writer.Encode();
        }

        /// <summary>P1363 定长 r||s（.NET 在 Windows CNG 下用的格式）</summary>
        /// <param name="hash">其类型与用途由方法签名决定。</param>
        /// <param name="hashLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> SignHashP1363(const Byte* hash, SizeType hashLength) const
        {
            Mathematics::BigInt r;
            Mathematics::BigInt s;
            if (!TrySignHash(hash, hashLength, r, s))
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("DSA: signing failed."));
            }

            const SizeType partSize = (static_cast<SizeType>(parameters.Q.BitLength()) + 7) / 8;
            Collections::List<Byte> signature;
            signature.Resize(partSize * 2, static_cast<Byte>(0));
            WriteFixed(r, signature.Data(), partSize);
            WriteFixed(s, signature.Data() + partSize, partSize);
            return signature;
        }

        /// <summary>函数 <c>TrySignHash</c>：按参数完成对应操作。</summary>
        /// <param name="hash">输入参数 <c>hash</c>。</param>
        /// <param name="hashLength">输入参数 <c>hashLength</c>。</param>
        /// <param name="r">输入参数 <c>r</c>。</param>
        /// <param name="s">输入参数 <c>s</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TrySignHash(const Byte* hash, SizeType hashLength, Mathematics::BigInt& r,
                                       Mathematics::BigInt& s) const
        {
            if (!hasPrivateKey)
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("DSA: private key is missing."));
            }

            const Mathematics::BigInt z = HashToInteger(hash, hashLength);
            for (Int32 attempt = 0; attempt < 64; ++attempt)
            {
                const Mathematics::BigInt k = RandomScalar();
                const Mathematics::BigInt candidateR =
                    Mathematics::BigInt::ModPower(parameters.G, k, parameters.P) % parameters.Q;
                if (candidateR.IsZero())
                {
                    continue;
                }

                const Mathematics::BigInt kInverse = ModInverse(k, parameters.Q);
                const Mathematics::BigInt sum = ModQ(z + parameters.X * candidateR);
                const Mathematics::BigInt candidateS = (kInverse * sum) % parameters.Q;
                if (candidateS.IsZero())
                {
                    continue;
                }

                r = candidateR;
                s = candidateS;
                return true;
            }
            return false;
        }

        /// <summary>函数 <c>VerifyHash</c>：按参数完成对应操作。</summary>
        /// <param name="hash">输入参数 <c>hash</c>。</param>
        /// <param name="hashLength">输入参数 <c>hashLength</c>。</param>
        /// <param name="signature">输入参数 <c>signature</c>。</param>
        /// <param name="signatureLength">输入参数 <c>signatureLength</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool VerifyHash(const Byte* hash, SizeType hashLength, const Byte* signature,
                                      SizeType signatureLength) const
        {
            Asn1::DerReader reader(signature, signatureLength);
            Asn1::DerReader sequence = reader.ReadSequence();
            if (!sequence.HasData())
            {
                return false;
            }
            const Mathematics::BigInt r = sequence.ReadInteger();
            const Mathematics::BigInt s = sequence.ReadInteger();
            return VerifyHash(hash, hashLength, r, s);
        }

        /// <summary>函数 <c>VerifyHashP1363</c>：按参数完成对应操作。</summary>
        /// <param name="hash">输入参数 <c>hash</c>。</param>
        /// <param name="hashLength">输入参数 <c>hashLength</c>。</param>
        /// <param name="signature">输入参数 <c>signature</c>。</param>
        /// <param name="signatureLength">输入参数 <c>signatureLength</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool VerifyHashP1363(const Byte* hash, SizeType hashLength, const Byte* signature,
                                           SizeType signatureLength) const
        {
            const SizeType partSize = (static_cast<SizeType>(parameters.Q.BitLength()) + 7) / 8;
            if (signatureLength != partSize * 2)
            {
                return false;
            }
            const Mathematics::BigInt r = ReadFixed(signature, partSize);
            const Mathematics::BigInt s = ReadFixed(signature + partSize, partSize);
            return VerifyHash(hash, hashLength, r, s);
        }

        /// <summary>函数 <c>VerifyHash</c>：按参数完成对应操作。</summary>
        /// <param name="hash">输入参数 <c>hash</c>。</param>
        /// <param name="hashLength">输入参数 <c>hashLength</c>。</param>
        /// <param name="r">输入参数 <c>r</c>。</param>
        /// <param name="s">输入参数 <c>s</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool VerifyHash(const Byte* hash, SizeType hashLength, const Mathematics::BigInt& r,
                                      const Mathematics::BigInt& s) const
        {
            if (r.IsZero() || s.IsZero() || r >= parameters.Q || s >= parameters.Q)
            {
                return false;
            }

            const Mathematics::BigInt z = HashToInteger(hash, hashLength);
            const Mathematics::BigInt w = ModInverse(s, parameters.Q);
            const Mathematics::BigInt u1 = (z * w) % parameters.Q;
            const Mathematics::BigInt u2 = (r * w) % parameters.Q;

            const Mathematics::BigInt v =
                ((Mathematics::BigInt::ModPower(parameters.G, u1, parameters.P) *
                  Mathematics::BigInt::ModPower(parameters.Y, u2, parameters.P)) %
                 parameters.P) %
                parameters.Q;
            return v == r;
        }

        // ---- 定长大端坐标 --------------------------------------------------

        /// <summary>执行 <c>WriteFixed</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="size">大小（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteFixed(const Mathematics::BigInt& value, Byte* output, SizeType size) noexcept
        {
            std::memset(output, 0, size);
            Mathematics::BigInt remaining = value;
            for (SizeType i = size; i > 0; --i)
            {
                Mathematics::BigInt quotient;
                Mathematics::BigInt remainder;
                Mathematics::BigInt::DivRem(remaining, Mathematics::BigInt(256), quotient,
                                            remainder);
                Int64 digit = 0;
                (void)remainder.TryToInt64(digit);
                output[i - 1] = static_cast<Byte>(digit & 0xFF);
                remaining = quotient;
                if (remaining.IsZero())
                {
                    break;
                }
            }
        }

        /// <summary>执行 <c>ReadFixed</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="size">大小（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Mathematics::BigInt ReadFixed(const Byte* data, SizeType size)
        {
            Mathematics::BigInt value;
            for (SizeType i = 0; i < size; ++i)
            {
                value = (value << 8) + Mathematics::BigInt(static_cast<UInt32>(data[i]));
            }
            return value;
        }
    };
}  // namespace ASL::Cryptography
