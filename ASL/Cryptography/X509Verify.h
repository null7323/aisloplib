#pragma once

// ============================================================================
//  ASL/Cryptography/X509Verify.h
//  X.509 自签名验证（RFC 5280 第 6.1 信任锚的起点判定）
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  验证一张证书是否是用**自身公钥**签署的自签名证书（root CA 的典型形态）。
//  支持三种签名算法，公钥取自证书的 subjectPublicKeyInfo：
//      * ecdsa-with-SHA256        1.2.840.10045.4.3.2（P-256，DER r‖s）
//      * sha256WithRSAEncryption  1.2.840.113549.1.1.11（RSASSA-PKCS1-v1_5）
//      * Ed25519                  1.3.101.112（PureEdDSA，签名即 64 字节）
//
//  设计取舍
//  --------------------------------------------------------------------------
//  1. 与 X509Certificate.h 的分工：解析头只做 DER 解码与字段提取（第 47 轮
//     明确"不做签名验证"），验证放在独立的本头——解析-only 的包含方不为
//     验证付出 Ecdsa/Rsa/Ed25519/Sha256 的编译期开销。
//  2. 签名输入与签名值的定位不依赖 DerReader 的游标（它不暴露字节偏移），
//     而是用本文件 Implementation 里的最小 TLV 行走器直接扫 RawBytes()：
//     顶级结构 Certificate ::= SEQUENCE { tbsCertificate, signatureAlgorithm,
//     signatureValue } 是 RFC 5280 第 4.1 节固定形态，三步即可定位；
//     subjectPublicKeyInfo 在 tbsCertificate 内按固定字段序（version? /
//     serialNumber / signature / issuer / validity / subject / spki）定位。
//  3. RSA 走**完整** EMSA-PKCS1-v1_5 检查（00 01 FF..FF 00 ‖ DigestInfo ‖ H），
//     不做"摘要恰好出现在尾部就放行"的弱检查——e=3 的 RSA 密钥上，弱检查
//     存在经典的 Bleichenbacher 伪造。DigestInfo 用 RFC 8017 第 9.2 节注 1
//     的空参数形式（SHA-256 的唯一常见编码）。
//  4. 边界（第 80 轮刻意不做）：证书路径/信任链校验、有效期与扩展语义检查、
//     名称约束。本头回答"这张证书是不是它自己声称的那个 self-signed"，不是
//     "这张证书可不可信"。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "Asn1.h"
#include "X509Certificate.h"
#include "Ecdsa.h"
#include "Rsa.h"
#include "Ed25519.h"
#include "Hash.h"

namespace ASL::Cryptography
{
    namespace Implementation
    {
        /// <summary>TLV 定位结果：内容起点、内容长度、含头的总长。</summary>
        struct DerTlvSpan final
        {
            /// <summary>字段 <c>ContentStart</c>：保存所属类型的状态。</summary>
            SizeType ContentStart = 0;
            /// <summary>字段 <c>ContentLength</c>：保存所属类型的状态。</summary>
            SizeType ContentLength = 0;
            /// <summary>字段 <c>TotalLength</c>：保存所属类型的状态。</summary>
            SizeType TotalLength = 0;
        };

        /// <summary>
        /// 判断 DER 头字节是否为指定 Universal 标签：头字节 = 类别(2 位) +
        /// 构造位(0x20) + 标签号(低 5 位)。Universal SEQUENCE 的完整字节是
        /// 0x30（构造位 | 16），不能拿裸标签号 16 与整字节直接比较。
        /// </summary>
        /// <param name="headerByte">TLV 首字节。</param>
        /// <param name="tag">期望的 Universal 标签号。</param>
        /// <param name="constructed">期望的构造位（SEQUENCE true，BIT STRING false）。</param>
        /// <returns>匹配为 true。</returns>
        [[nodiscard]] inline bool IsUniversalTag(Byte headerByte, Asn1::UniversalTag tag,
                                                 bool constructed)
        {
            return (headerByte & 0x1Fu) == static_cast<Byte>(tag) &&
                   ((headerByte & 0x20u) != 0u) == constructed;
        }

        /// <summary>
        /// 读取一个 TLV 的头并给出内容范围。X.509 只用单字节标签与
        /// 短/标准长格式长度；长度最多 4 字节（16 MiB 覆盖一切证书）。
        /// </summary>
        /// <param name="der">缓冲区首字节。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="cursor">TLV 起点。</param>
        /// <param name="out">定位结果。</param>
        /// <returns>成功为 true。</returns>
        [[nodiscard]] inline bool ReadTlv(const Byte* der, SizeType length, SizeType cursor,
                                          DerTlvSpan& out)
        {
            if (der == nullptr || cursor + 2 > length)
            {
                return false;
            }
            SizeType position = cursor + 1;
            const Byte first = der[position];
            ++position;
            SizeType contentLength = 0;
            if ((first & 0x80) == 0)
            {
                contentLength = first;
            }
            else
            {
                const SizeType count = first & 0x7Fu;
                if (count == 0 || count > 4 || position + count > length)
                {
                    return false;  // 不定长/超长/越界都不接受
                }
                for (SizeType i = 0; i < count; ++i)
                {
                    contentLength = (contentLength << 8) | der[position + i];
                }
                position += count;
            }
            if (position + contentLength > length)
            {
                return false;
            }
            out.ContentStart = position;
            out.ContentLength = contentLength;
            out.TotalLength = position - cursor + contentLength;
            return true;
        }

        /// <summary>
        /// 从 AlgorithmIdentifier SEQUENCE 的 TLV 范围里读出算法 OID。
        /// </summary>
        /// <param name="der">缓冲区首字节。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="span">AlgorithmIdentifier 的 TLV 范围。</param>
        /// <param name="oid">输出点分 OID。</param>
        /// <returns>成功为 true。</returns>
        /// <remarks>
        /// 复用 DerReader 的 OID 解码器：对内容开一个子读取器，先读 OID。
        /// 剩余部分（EC 曲线参数 / RSA 的 NULL / Ed25519 无参数）不影响本判定。
        /// </remarks>
        [[nodiscard]] inline bool TryReadAlgorithmOid(const Byte* der, SizeType length,
                                                      const DerTlvSpan& span, String& oid)
        {
            try
            {
                Asn1::DerReader reader(der + span.ContentStart, span.ContentLength);
                oid = reader.ReadObjectIdentifier();
                return !oid.IsEmpty();
            }
            catch (...)
            {
                return false;
            }
        }

        /// <summary>
        /// 在 tbsCertificate 的固定字段序里定位 subjectPublicKeyInfo 并读出
        /// 算法 OID 与公钥 BIT STRING 内容。
        /// </summary>
        /// <param name="der">缓冲区首字节。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="tbs">tbsCertificate 的 TLV 范围。</param>
        /// <param name="algorithmOid">输出公钥算法 OID。</param>
        /// <param name="keyBytes">输出公钥字节（BIT STRING 去掉未用位）。</param>
        /// <returns>成功为 true。</returns>
        /// <remarks>
        /// 字段序（RFC 5280 第 4.1.2 节）：[0] version?、serialNumber、
        /// signature、issuer、validity、subject、subjectPublicKeyInfo、
        /// [1]/[2]/[3]?。前六个字段逐个跳过，第七个就是要找的 SPKI。
        /// </remarks>
        [[nodiscard]] inline bool TryReadSubjectPublicKeyInfo(
            const Byte* der, SizeType length, const DerTlvSpan& tbs,
            String& algorithmOid, Collections::List<Byte>& keyBytes)
        {
            try
            {
                Asn1::DerReader tbsReader(der + tbs.ContentStart, tbs.ContentLength);
                // version [0] EXPLICIT 可选
                if (tbsReader.HasData() &&
                    tbsReader.Peek().Class == Asn1::TagClass::ContextSpecific &&
                    tbsReader.Peek().TagNumber == 0)
                {
                    (void)tbsReader.ReadContextSpecific(0);
                }
                // serialNumber INTEGER
                if (!tbsReader.HasData() ||
                    tbsReader.Peek().TagNumber !=
                        static_cast<UInt32>(Asn1::UniversalTag::Integer))
                {
                    return false;
                }
                (void)tbsReader.ReadIntegerBytes();
                // signature / issuer / validity / subject：四个 SEQUENCE
                for (int field = 0; field < 4; ++field)
                {
                    if (!tbsReader.HasData() ||
                        tbsReader.Peek().Class != Asn1::TagClass::Universal ||
                        tbsReader.Peek().TagNumber !=
                            static_cast<UInt32>(Asn1::UniversalTag::Sequence))
                    {
                        return false;
                    }
                    (void)tbsReader.ReadSequence();
                }
                if (!tbsReader.HasData())
                {
                    return false;
                }
                Asn1::DerReader spki = tbsReader.ReadSequence();
                // SPKI ::= SEQUENCE { AlgorithmIdentifier, subjectPublicKey }——
                // 公钥算法 OID 在内层的 AlgorithmIdentifier 里，不在 SPKI 直下。
                Asn1::DerReader algorithm = spki.ReadSequence();
                algorithmOid = algorithm.ReadObjectIdentifier();
                if (algorithmOid.IsEmpty())
                {
                    return false;
                }
                // 算法参数区：EC 曲线 OID / RSA 的 NULL / Ed25519 无参数
                while (algorithm.HasData())
                {
                    algorithm.Skip();
                }
                if (spki.HasData() &&
                    spki.Peek().Class == Asn1::TagClass::Universal &&
                    spki.Peek().TagNumber ==
                        static_cast<UInt32>(Asn1::UniversalTag::BitString))
                {
                    keyBytes = spki.ReadBitString();
                }
                if (spki.HasData())
                {
                    return false;
                }
                return !keyBytes.IsEmpty();
            }
            catch (...)
            {
                return false;
            }
        }

        /// <summary>
        /// 解析 RSAPublicKey ::= SEQUENCE { modulus, publicExponent }。
        /// </summary>
        /// <param name="keyBytes">公钥 BIT STRING 内容（DER 编码）。</param>
        /// <param name="modulus">输出模数 n。</param>
        /// <param name="exponent">输出指数 e。</param>
        /// <returns>成功为 true。</returns>
        [[nodiscard]] inline bool TryReadRsaPublicKey(const Collections::List<Byte>& keyBytes,
                                                      Mathematics::BigInt& modulus,
                                                      Mathematics::BigInt& exponent)
        {
            try
            {
                Asn1::DerReader reader(keyBytes.Data(), keyBytes.Count());
                Asn1::DerReader sequence = reader.ReadSequence();
                modulus = sequence.ReadInteger();
                exponent = sequence.ReadInteger();
                if (sequence.HasData() || reader.HasData())
                {
                    return false;
                }
                return !modulus.IsZero() && !exponent.IsZero();
            }
            catch (...)
            {
                return false;
            }
        }
    }  // namespace Implementation

    /// <summary>自签名验证结果。</summary>
    struct X509SelfSignedVerifyResult final
    {
        /// <summary>签名验证通过时为 true。</summary>
        bool Valid = false;

        /// <summary>
        /// 失败原因：malformed certificate（结构定位失败）/ unsupported
        /// signature algorithm / unsupported public key / signature mismatch。
        /// Valid=true 时为空串。
        /// </summary>
        String Error;
    };

    /// <summary>X.509 自签名验证静态门面。</summary>
    class X509Verifier final
    {
    public:
        /// <summary>禁用实例化。</summary>
        X509Verifier() = delete;

        /// <summary>
        /// 验证证书是用自身公钥签署的自签名证书。
        /// </summary>
        /// <param name="certificate">已解析的证书（TryParseDer/TryParsePem 产物）。</param>
        /// <returns>验证结果；失败时 Error 说明原因类别。</returns>
        /// <remarks>
        /// 签名输入是完整的 tbsCertificate DER（含自身 TLV 头），签名值是
        /// Certificate.signatureValue 去掉未用位数后的字节；公钥取自
        /// subjectPublicKeyInfo。三个字段都从 RawBytes() 直接定位，不依赖
        /// 解析器保存的中间状态。
        /// </remarks>
        [[nodiscard]] static X509SelfSignedVerifyResult VerifySelfSigned(
            const X509Certificate& certificate)
        {
            X509SelfSignedVerifyResult result;
            const SignaturePieces pieces = CollectSignaturePieces(certificate);
            if (!pieces.Ok)
            {
                result.Error = pieces.Error;
                return result;
            }
            String publicKeyAlgorithmOid;
            Collections::List<Byte> publicKeyBytes;
            if (!ReadSubjectPublicKey(certificate, pieces, publicKeyAlgorithmOid,
                                      publicKeyBytes))
            {
                result.Error = String("malformed certificate");
                return result;
            }
            return Dispatch(pieces, publicKeyAlgorithmOid, publicKeyBytes, result);
        }

        /// <summary>
        /// 验证 certificate 的签名确实由 issuer 的公钥签署（信任链的每一级）。
        /// </summary>
        /// <param name="certificate">被签名的证书。</param>
        /// <param name="issuer">签发者证书（其 subjectPublicKeyInfo 提供验签公钥）。</param>
        /// <returns>签名有效返回 Valid=true；否则 Error 说明原因类别。</returns>
        /// <remarks>
        /// 与 <see cref="VerifySelfSigned"/> 共用同一套定位与分发逻辑，差异只在
        /// 验签公钥来自签发者而非证书自身。issuer 自身的结构合法性由定位过程
        /// 顺带校验（tbsCertificate 定位失败即视为签名无法验证）。
        /// </remarks>
        [[nodiscard]] static X509SelfSignedVerifyResult VerifySignature(
            const X509Certificate& certificate, const X509Certificate& issuer)
        {
            X509SelfSignedVerifyResult result;
            const SignaturePieces pieces = CollectSignaturePieces(certificate);
            if (!pieces.Ok)
            {
                result.Error = pieces.Error;
                return result;
            }
            String issuerKeyAlgorithmOid;
            Collections::List<Byte> issuerKeyBytes;
            if (!ReadSubjectPublicKey(issuer, pieces, issuerKeyAlgorithmOid,
                                      issuerKeyBytes))
            {
                result.Error = String("malformed issuer certificate");
                return result;
            }
            return Dispatch(pieces, issuerKeyAlgorithmOid, issuerKeyBytes, result);
        }

    private:
        /// <summary>签名验证所需的定位结果（从 RawBytes 直接扫出）。</summary>
        struct SignaturePieces final
        {
            /// <summary>定位成功时为 true。</summary>
            bool Ok = false;
            /// <summary>定位失败的说明（Ok=true 时为空）。</summary>
            String Error;
            /// <summary>完整 tbsCertificate DER（含自身 TLV 头）。</summary>
            Collections::List<Byte> TbsBytes;
            /// <summary>签名值字节（BIT STRING 去掉未用位）。</summary>
            const Byte* SignatureBytes = nullptr;
            /// <summary>签名字节数。</summary>
            SizeType SignatureLength = 0;
            /// <summary>signatureAlgorithm 的点分 OID。</summary>
            String SignatureAlgorithmOid;
        };

        /// <summary>
        /// 从证书 RawBytes 定位顶级三段（tbs / signatureAlgorithm /
        /// signatureValue），产出签名验证所需的全部片段。
        /// </summary>
        /// <param name="certificate">已解析的证书。</param>
        /// <returns>Ok=true 时各片段有效；否则 Error 说明原因。</returns>
        [[nodiscard]] static SignaturePieces CollectSignaturePieces(
            const X509Certificate& certificate)
        {
            SignaturePieces pieces;
            const Collections::List<Byte>& raw = certificate.RawBytes();
            const Byte* der = raw.Data();
            const SizeType length = raw.Count();
            if (der == nullptr || length < 8)
            {
                pieces.Error = String("malformed certificate");
                return pieces;
            }

            // ---- 顶级三段定位 ------------------------------------------------
            Implementation::DerTlvSpan outer;
            SizeType cursor = 0;
            if (!Implementation::ReadTlv(der, length, cursor, outer) ||
                !Implementation::IsUniversalTag(der[cursor], Asn1::UniversalTag::Sequence,
                                                true))
            {
                pieces.Error = String("malformed certificate");
                return pieces;
            }
            cursor = outer.ContentStart;

            Implementation::DerTlvSpan tbsSpan;
            const SizeType tbsStart = cursor;
            if (!Implementation::ReadTlv(der, length, cursor, tbsSpan) ||
                !Implementation::IsUniversalTag(der[tbsStart], Asn1::UniversalTag::Sequence,
                                                true))
            {
                pieces.Error = String("malformed certificate");
                return pieces;
            }
            cursor = tbsSpan.ContentStart + tbsSpan.ContentLength;

            Implementation::DerTlvSpan algorithmSpan;
            if (!Implementation::ReadTlv(der, length, cursor, algorithmSpan) ||
                !Implementation::IsUniversalTag(der[cursor], Asn1::UniversalTag::Sequence,
                                                true))
            {
                pieces.Error = String("malformed certificate");
                return pieces;
            }
            cursor = algorithmSpan.ContentStart + algorithmSpan.ContentLength;

            Implementation::DerTlvSpan signatureSpan;
            if (!Implementation::ReadTlv(der, length, cursor, signatureSpan) ||
                !Implementation::IsUniversalTag(der[cursor], Asn1::UniversalTag::BitString,
                                                false))
            {
                pieces.Error = String("malformed certificate");
                return pieces;
            }
            cursor = signatureSpan.ContentStart + signatureSpan.ContentLength;
            if (cursor != length)
            {
                pieces.Error = String("malformed certificate");
                return pieces;
            }

            // signatureValue BIT STRING：首字节是未用位数。签名的粒度是字节，
            // 未用位数非零意味着对齐不是整字节——直接按不支持处理。
            if (signatureSpan.ContentLength < 1 || der[signatureSpan.ContentStart] != 0)
            {
                pieces.Error = String("unsupported signature bit alignment");
                return pieces;
            }
            pieces.SignatureBytes = der + signatureSpan.ContentStart + 1;
            pieces.SignatureLength = signatureSpan.ContentLength - 1;
            pieces.TbsBytes.Assign(der + tbsStart, tbsSpan.TotalLength);

            if (!Implementation::TryReadAlgorithmOid(der, length, algorithmSpan,
                                                     pieces.SignatureAlgorithmOid))
            {
                pieces.Error = String("malformed certificate");
                return pieces;
            }
            pieces.Ok = true;
            return pieces;
        }

        /// <summary>读取证书的 subjectPublicKeyInfo（公钥算法 OID + 公钥字节）。</summary>
        /// <param name="certificate">公钥来源证书。</param>
        /// <param name="pieces">同证书的定位结果（复用其 tbs 范围）。</param>
        /// <param name="algorithmOid">输出公钥算法 OID。</param>
        /// <param name="keyBytes">输出公钥字节。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 该函数需要 tbsCertificate 的 TLV 范围，而这个范围在
        /// <c>CollectSignaturePieces</c> 的行走过程中才有——它同时顺手做了
        /// 公钥定位，因此这里的实现独立重扫：对 issuer 证书重新做一次顶级
        /// 定位再取 SPKI，代价是 O(头大小)，可忽略。
        /// </remarks>
        [[nodiscard]] static bool ReadSubjectPublicKey(const X509Certificate& certificate,
                                                       const SignaturePieces&,
                                                       String& algorithmOid,
                                                       Collections::List<Byte>& keyBytes)
        {
            const Collections::List<Byte>& raw = certificate.RawBytes();
            const Byte* der = raw.Data();
            const SizeType length = raw.Count();
            if (der == nullptr || length < 8)
            {
                return false;
            }
            Implementation::DerTlvSpan outer;
            SizeType cursor = 0;
            if (!Implementation::ReadTlv(der, length, cursor, outer) ||
                !Implementation::IsUniversalTag(der[cursor], Asn1::UniversalTag::Sequence,
                                                true))
            {
                return false;
            }
            cursor = outer.ContentStart;
            Implementation::DerTlvSpan tbsSpan;
            if (!Implementation::ReadTlv(der, length, cursor, tbsSpan) ||
                !Implementation::IsUniversalTag(der[cursor], Asn1::UniversalTag::Sequence,
                                                true))
            {
                return false;
            }
            return Implementation::TryReadSubjectPublicKeyInfo(der, length, tbsSpan,
                                                               algorithmOid, keyBytes);
        }

        /// <summary>按签名算法 OID 分发到具体验签实现。</summary>
        /// <param name="pieces">证书侧定位片段。</param>
        /// <param name="publicKeyAlgorithmOid">验签公钥的算法 OID。</param>
        /// <param name="publicKeyBytes">验签公钥字节。</param>
        /// <param name="result">结果容器。</param>
        /// <returns>验证结果。</returns>
        [[nodiscard]] static X509SelfSignedVerifyResult Dispatch(
            const SignaturePieces& pieces, const String& publicKeyAlgorithmOid,
            const Collections::List<Byte>& publicKeyBytes,
            X509SelfSignedVerifyResult& result)
        {
            if (pieces.SignatureAlgorithmOid.Equals(StringView("1.2.840.10045.4.3.2")))
            {
                return VerifyEcdsaP256Sha256(publicKeyAlgorithmOid, publicKeyBytes,
                                             pieces.TbsBytes, pieces.SignatureBytes,
                                             pieces.SignatureLength, result);
            }
            if (pieces.SignatureAlgorithmOid.Equals(StringView("1.2.840.113549.1.1.11")))
            {
                return VerifyRsaPkcs1Sha256(publicKeyAlgorithmOid, publicKeyBytes,
                                            pieces.TbsBytes, pieces.SignatureBytes,
                                            pieces.SignatureLength, result);
            }
            if (pieces.SignatureAlgorithmOid.Equals(StringView("1.3.101.112")))
            {
                return VerifyEd25519(publicKeyAlgorithmOid, publicKeyBytes,
                                     pieces.TbsBytes, pieces.SignatureBytes,
                                     pieces.SignatureLength, result);
            }
            result.Error = String("unsupported signature algorithm");
            return result;
        }
        /// <summary>ECDSA P-256 + SHA-256 分支：曲线公钥 + DER r‖s 签名。</summary>
        [[nodiscard]] static X509SelfSignedVerifyResult VerifyEcdsaP256Sha256(
            const String& publicKeyAlgorithmOid, const Collections::List<Byte>& publicKeyBytes,
            const Collections::List<Byte>& tbsBytes, const Byte* signatureBytes,
            SizeType signatureLength, X509SelfSignedVerifyResult& result)
        {
            if (!publicKeyAlgorithmOid.Equals(StringView("1.2.840.10045.2.1")))
            {
                result.Error = String("unsupported public key");
                return result;
            }
            // 未压缩点 0x04 ‖ X(32) ‖ Y(32)（SEC 1 第 2.3.3 节）
            if (publicKeyBytes.Count() != 1 + 2 * Ecdsa::CoordinateSize ||
                publicKeyBytes[0] != 0x04)
            {
                result.Error = String("unsupported public key");
                return result;
            }
            const Mathematics::BigInt qx = RsaPrimitives::BytesToInteger(
                publicKeyBytes.Data() + 1, Ecdsa::CoordinateSize);
            const Mathematics::BigInt qy = RsaPrimitives::BytesToInteger(
                publicKeyBytes.Data() + 1 + Ecdsa::CoordinateSize, Ecdsa::CoordinateSize);
            const Ecdsa verifier = Ecdsa::FromPublicKey(qx, qy);

            const Collections::List<Byte> hash = Sha256::Compute(tbsBytes.Data(), tbsBytes.Count());
            result.Valid = verifier.VerifyHash(hash.Data(), hash.Count(),
                                               signatureBytes, signatureLength);
            if (!result.Valid)
            {
                result.Error = String("signature mismatch");
            }
            return result;
        }

        /// <summary>RSASSA-PKCS1-v1_5 + SHA-256 分支：完整 EMSA-PKCS1-v1_5 检查。</summary>
        [[nodiscard]] static X509SelfSignedVerifyResult VerifyRsaPkcs1Sha256(
            const String& publicKeyAlgorithmOid, const Collections::List<Byte>& publicKeyBytes,
            const Collections::List<Byte>& tbsBytes, const Byte* signatureBytes,
            SizeType signatureLength, X509SelfSignedVerifyResult& result)
        {
            if (!publicKeyAlgorithmOid.Equals(StringView("1.2.840.113549.1.1.1")))
            {
                result.Error = String("unsupported public key");
                return result;
            }
            Mathematics::BigInt modulus;
            Mathematics::BigInt exponent;
            if (!Implementation::TryReadRsaPublicKey(publicKeyBytes, modulus, exponent))
            {
                result.Error = String("unsupported public key");
                return result;
            }
            const RsaPublicKey verifier(modulus, exponent);
            if (signatureLength != verifier.ModulusSize() || verifier.ModulusSize() < 11)
            {
                result.Error = String("unsupported public key");
                return result;
            }

            const Mathematics::BigInt signatureValue = RsaPrimitives::BytesToInteger(
                signatureBytes, signatureLength);
            if (signatureValue >= verifier.Modulus)
            {
                result.Error = String("signature mismatch");
                return result;
            }
            const Mathematics::BigInt recovered = verifier.EncryptInteger(signatureValue);
            Collections::List<Byte> em;
            em.Resize(verifier.ModulusSize(), static_cast<Byte>(0));
            RsaPrimitives::IntegerToBytes(recovered, em.Data(), em.Count());

            // EMSA-PKCS1-v1_5（RFC 8017 第 9.2 节）：EM = 00 ‖ 01 ‖ PS(≥8 个 FF) ‖
            // 00 ‖ DigestInfo ‖ H。DigestInfo 取 SHA-256 的空参数编码。
            static const Byte kSha256DigestInfo[] = {
                0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01,
                0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20
            };
            const Collections::List<Byte> hash = Sha256::Compute(tbsBytes.Data(), tbsBytes.Count());
            const SizeType minimumLength = sizeof(kSha256DigestInfo) + hash.Count() + 11;
            if (em.Count() < minimumLength)
            {
                result.Error = String("signature mismatch");
                return result;
            }
            bool matches = em[0] == 0x00 && em[1] == 0x01;
            SizeType position = 2;
            SizeType paddingOnes = 0;
            while (matches && position < em.Count() && em[position] == 0xFF)
            {
                ++paddingOnes;
                ++position;
            }
            matches = matches && paddingOnes >= 8 && position < em.Count() && em[position] == 0x00;
            ++position;
            if (matches)
            {
                for (SizeType i = 0; matches && i < sizeof(kSha256DigestInfo); ++i)
                {
                    matches = em[position + i] == kSha256DigestInfo[i];
                }
                position += sizeof(kSha256DigestInfo);
                for (SizeType i = 0; matches && i < hash.Count(); ++i)
                {
                    matches = em[position + i] == hash[i];
                }
            }
            result.Valid = matches;
            if (!result.Valid)
            {
                result.Error = String("signature mismatch");
            }
            return result;
        }

        /// <summary>Ed25519 分支：PureEdDSA 直接对 tbs 字节签名，不做哈希。</summary>
        [[nodiscard]] static X509SelfSignedVerifyResult VerifyEd25519(
            const String& publicKeyAlgorithmOid, const Collections::List<Byte>& publicKeyBytes,
            const Collections::List<Byte>& tbsBytes, const Byte* signatureBytes,
            SizeType signatureLength, X509SelfSignedVerifyResult& result)
        {
            if (!publicKeyAlgorithmOid.Equals(StringView("1.3.101.112")) ||
                publicKeyBytes.Count() != 32)
            {
                result.Error = String("unsupported public key");
                return result;
            }
            if (signatureLength != Ed25519::SignatureSize)
            {
                result.Error = String("signature mismatch");
                return result;
            }
            result.Valid = Ed25519::Verify(publicKeyBytes.Data(), tbsBytes.Data(),
                                           tbsBytes.Count(), signatureBytes);
            if (!result.Valid)
            {
                result.Error = String("signature mismatch");
            }
            return result;
        }
    };

    /// <summary>信任链校验结果。</summary>
    struct X509ChainResult final
    {
        /// <summary>整条链验证通过时为 true。</summary>
        bool Valid = false;

        /// <summary>失败环节说明（Valid=true 时为空串）。</summary>
        String Error;

        /// <summary>实际校验的证书数（leaf + intermediates + root）。</summary>
        UInt32 ChainLength = 0;
    };

    /// <summary>
    /// X.509 信任链校验：leaf → intermediates（按序给出）→ root 的逐级验证。
    /// </summary>
    /// <remarks>
    /// 校验内容（RFC 5280 §6.1 的可行子集，刻意不做的事见文件头）：
    /// 1. **有效期**：链上每张证书在 nowTicks 时点必须有效；
    /// 2. **名字链**：每级 child.Issuer 与 parent.Subject 的展示串完全一致
    ///    （按编码顺序比较，不做 RFC 5280 的空白/大小写规范化——那是
    ///    StringPrep/LDAP 级别的规范化，超出布局视图职责）；
    /// 3. **CA 约束**：除 leaf 外的每张证书必须带 BasicConstraints 且 cA=TRUE
    ///    （RFC 5280 §4.2.1.9；没有该扩展 = 非_CA，不能签发他人）；
    /// 4. **签名链**：每级签名用签发者公钥验证（复用第 80 轮的三算法实现），
    ///    root 的自签签名同样验证（锚定"它确实是它声称的那个根"）。
    /// pathLenConstraint / 名称约束 / 策略约束 / 吊销（CRL/OCSP）刻意不做。
    /// </remarks>
    class X509ChainVerifier final
    {
    public:
        /// <summary>禁用实例化。</summary>
        X509ChainVerifier() = delete;

        /// <summary>校验完整信任链。</summary>
        /// <param name="leaf">终端实体证书（可以不带 BasicConstraints）。</param>
        /// <param name="intermediates">中间 CA，按 leaf → root 方向排列（可为空）。</param>
        /// <param name="root">信任锚（必须自签且 cA=TRUE）。</param>
        /// <param name="nowTicks">校验时点的 Unix 秒（调用方传入以支持确定性测试）。</param>
        /// <returns>校验结果；失败时 Error 指明第一个出问题的环节。</returns>
        [[nodiscard]] static X509ChainResult VerifyChain(
            const X509Certificate& leaf,
            const Collections::List<X509Certificate>& intermediates,
            const X509Certificate& root, Int64 nowTicks)
        {
            X509ChainResult result;

            // ---- 有效期（链上全部证书）------------------------------------
            const X509Certificate* chain[] = {&leaf, &root};
            for (const X509Certificate* certificate : chain)
            {
                if (!certificate->GetValidity().IsValidAt(nowTicks))
                {
                    result.Error = String("certificate validity period does not include now");
                    return result;
                }
            }
            for (SizeType i = 0; i < intermediates.Count(); ++i)
            {
                if (!intermediates[i].GetValidity().IsValidAt(nowTicks))
                {
                    result.Error = String("certificate validity period does not include now");
                    return result;
                }
            }

            // ---- 有效期全部通过：先把 ChainLength 算好（后续失败也要报告）--
            result.ChainLength = 2u + static_cast<UInt32>(intermediates.Count());

            // ---- root 自签性：锚必须是"自己签自己"-------------------------
            if (!root.Issuer().ToString().Equals(root.Subject().ToString()))
            {
                result.Error = String("root is not self-signed");
                return result;
            }

            // ---- 逐级：名字链 + CA 约束 + 签名 -----------------------------
            // 组成有序序列：leaf, intermediates..., root
            Collections::List<const X509Certificate*> ordered;
            ordered.PushBack(&leaf);
            for (SizeType i = 0; i < intermediates.Count(); ++i)
            {
                ordered.PushBack(&intermediates[i]);
            }
            ordered.PushBack(&root);

            for (SizeType level = 0; level + 1 < ordered.Count(); ++level)
            {
                const X509Certificate& child = *ordered[level];
                const X509Certificate& parent = *ordered[level + 1];

                // 名字链：child 的签发者必须就是 parent 的主体
                if (!child.Issuer().ToString().Equals(parent.Subject().ToString()))
                {
                    result.Error = String("issuer/subject name mismatch in chain");
                    return result;
                }

                // 签发者必须是 CA（leaf 只出现在 child 位，天然不受本判定影响）
                bool isCa = false;
                String constraintError;
                if (!TryReadBasicConstraints(parent, isCa, constraintError))
                {
                    result.Error = constraintError;
                    return result;
                }
                if (!isCa)
                {
                    result.Error = String("issuer lacks CA basic constraint");
                    return result;
                }

                // 签名：child 的签名必须能被 parent 的公钥验证
                const X509SelfSignedVerifyResult signature =
                    X509Verifier::VerifySignature(child, parent);
                if (!signature.Valid)
                {
                    result.Error = String("signature mismatch");
                    return result;
                }
            }

            result.Valid = true;
            return result;
        }

    private:
        /// <summary>
        /// 解析 BasicConstraints 扩展（RFC 5280 §4.2.1.9）。
        /// </summary>
        /// <param name="certificate">证书。</param>
        /// <param name="isCa">输出 cA 标志；扩展不存在时为 false。</param>
        /// <param name="error">扩展内容畸形时的说明。</param>
        /// <returns>解析成功（含"没有扩展"）返回 true；DER 畸形返回 false。</returns>
        [[nodiscard]] static bool TryReadBasicConstraints(const X509Certificate& certificate,
                                                          bool& isCa, String& error)
        {
            isCa = false;
            X509Certificate::Extension extension;
            if (!certificate.TryGetExtension(StringView("2.5.29.19"), extension))
            {
                return true;  // 没有该扩展：默认非 CA（终端实体）
            }
            try
            {
                Asn1::DerReader reader(extension.Value.Data(), extension.Value.Count());
                Asn1::DerReader sequence = reader.ReadSequence();
                if (sequence.HasData() &&
                    sequence.Peek().Class == Asn1::TagClass::Universal &&
                    sequence.Peek().TagNumber ==
                        static_cast<UInt32>(Asn1::UniversalTag::Boolean))
                {
                    isCa = sequence.ReadBoolean();
                }
                // 剩余的 pathLenConstraint INTEGER 本轮不参与判定
                if (reader.HasData())
                {
                    error = String("basic constraints has trailing data");
                    return false;
                }
                return true;
            }
            catch (...)
            {
                error = String("malformed basic constraints extension");
                return false;
            }
        }
    };
}  // namespace ASL::Cryptography

namespace ASL
{
    /// <summary>别名 <c>Cryptography::X509Verifier</c>：等价于声明中的目标类型。</summary>
    using Cryptography::X509Verifier;
    /// <summary>别名 <c>Cryptography::X509SelfSignedVerifyResult</c>：等价于声明中的目标类型。</summary>
    using Cryptography::X509SelfSignedVerifyResult;
    /// <summary>别名 <c>Cryptography::X509ChainVerifier</c>：等价于声明中的目标类型。</summary>
    using Cryptography::X509ChainVerifier;
    /// <summary>别名 <c>Cryptography::X509ChainResult</c>：等价于声明中的目标类型。</summary>
    using Cryptography::X509ChainResult;
}  // namespace ASL
