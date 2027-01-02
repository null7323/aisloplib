#pragma once

#include "../Runtime/ThrowHelper.h"

/// <summary>
/// X.509 证书解析（RFC 5280 第 4.1 节），ASL::Cryptography::X509Certificate。
/// </summary>
/// <remarks>
/// 设计取舍（为什么这么写）：
/// * 本类型只做 DER 解码与字段提取，**不做签名验证，也不做证书路径/信任链校验**。
///   自签名验证（ECDSA-P256/RSASSA-PKCS1-v1_5/Ed25519 三算法）在配套的
///   ASL/Cryptography/X509Verify.h 里（X509Verifier::VerifySelfSigned），从
///   RawBytes() 直接定位 tbsCertificate / signatureValue / subjectPublicKeyInfo；
///   路径/信任链校验仍未实现，调用方需要信任判定时在验证之外另行构建。
/// * DER TLV 的读取全部复用 <c>ASL::Cryptography::Asn1::DerReader</c>（见
///   ASL/Cryptography/Asn1.h），因此长度、标签、constructed 位、最短形式、越界检查
///   都由设施统一负责；本文件不另写一套 TLV 解析，只在 DerReader 之上做结构化映射。
/// * <c>Validity</c> 的两个字段虽名为 *Ticks，但存放的是 **Unix 秒**（UTC 秒数），
///   而不是 ASL::Time::DateTime 的 100ns tick。选 Unix 秒是因为 RFC 5280 的时间精度
///   只到秒，且 UTCTime/GeneralizedTime 的语义就是 UTC 秒；用 DateTime tick 会凭空
///   引入 1970 年偏移。比较时两端都按 Unix 秒即可。
/// * 时间字符串复用 <c>DerReader::ReadTimeString()</c>：它按 RFC 5280 第 4.1.2.5.1
///   节把 UTCTime 两位年份展开（YY &lt; 50 → 20YY，否则 → 19YY），再输出 ISO 8601；
///   本文件只把 ISO 8601 转成 Unix 秒。
/// * 解析函数是 Try 风格：任何 ASN.1 异常、Unsupported 标签、长度/偏移越界都吞掉并
///   返回 false，绝不把部分解析结果交给调用方，也绝不越界读缓冲区。
/// * 已知 DN OID（RFC 5280 附录）与常见扩展 OID 有短名映射；未知 OID 原样保留点分串。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "Asn1.h"
#include "Encoding.h"

#include <utility>

namespace ASL::Cryptography
{
    namespace Implementation
    {
        /// <summary>
        /// RFC 5280 第 4.1.2.4 节：把已知的属性类型 OID 映射为短名；未知 OID 返回 nullptr。
        /// </summary>
        /// <param name="oid">点分 OID 视图。</param>
        /// <returns>短名或 nullptr。</returns>
        [[nodiscard]] inline const char* ShortAttributeName(StringView oid) noexcept
        {
            /// RFC 5280 附录 A.1：commonName。
            if (oid.Equals("2.5.4.3")) { return "CN"; }
            /// RFC 5280 附录 A.1：organizationName。
            if (oid.Equals("2.5.4.10")) { return "O"; }
            /// RFC 5280 附录 A.1：organizationalUnitName。
            if (oid.Equals("2.5.4.11")) { return "OU"; }
            /// RFC 5280 附录 A.1：countryName。
            if (oid.Equals("2.5.4.6")) { return "C"; }
            /// RFC 5280 附录 A.1：serialNumber。
            if (oid.Equals("2.5.4.5")) { return "SERIALNUMBER"; }
            /// RFC 5280 附录 A.1：localityName。
            if (oid.Equals("2.5.4.7")) { return "L"; }
            /// RFC 5280 附录 A.1：stateOrProvinceName。
            if (oid.Equals("2.5.4.8")) { return "ST"; }
            return nullptr;
        }

        /// <summary>
        /// RFC 5280 第 4.2 节：已知扩展短名。仅用于让 TryGetExtension 同时接受短名，
        /// 点分 OID 永远原样保存，绝不改写证书里的真实 OID。
        /// </summary>
        /// <param name="name">短名视图。</param>
        /// <returns>点分 OID 或 nullptr。</returns>
        [[nodiscard]] inline const char* KnownExtensionOid(StringView name) noexcept
        {
            if (name.Equals("subjectKeyIdentifier")) { return "2.5.29.14"; }
            if (name.Equals("keyUsage")) { return "2.5.29.15"; }
            if (name.Equals("subjectAltName")) { return "2.5.29.17"; }
            if (name.Equals("basicConstraints")) { return "2.5.29.19"; }
            if (name.Equals("extKeyUsage")) { return "2.5.29.37"; }
            return nullptr;
        }

        /// <summary>
        /// 把 DerReader::ReadTimeString() 产生的 "YYYY-MM-DDTHH:MM:SSZ" 转成 Unix 秒。
        /// </summary>
        /// <remarks>
        /// 用 civil-date → days-since-epoch 的整数算法，避免 <c>mktime</c> 的本地时区依赖；
        /// strict 校验每个分隔符与数字位，畸形输入返回 false 而不是读出脏值。
        /// </remarks>
        /// <param name="text">ISO 8601 UTC 文本。</param>
        /// <param name="seconds">输出 Unix 秒。</param>
        /// <returns>解析成功为 true。</returns>
        [[nodiscard]] inline bool TryParseIso8601Utc(StringView text, Int64& seconds) noexcept
        {
            ///"YYYY-MM-DDTHH:MM:SSZ" 恰好 20 个字符。
            if (text.Length() != 20)
            {
                return false;
            }
            if (text[4] != '-' || text[7] != '-' || text[10] != 'T' ||
                text[13] != ':' || text[16] != ':' || text[19] != 'Z')
            {
                return false;
            }
            const SizeType digitPositions[] = {0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 17, 18};
            for (SizeType position : digitPositions)
            {
                const char c = text[position];
                if (c < '0' || c > '9')
                {
                    return false;
                }
            }
            const auto number = [text](SizeType start, SizeType count) noexcept -> Int64
            {
                Int64 value = 0;
                for (SizeType i = 0; i < count; ++i)
                {
                    value = value * 10 + static_cast<Int64>(text[start + i] - '0');
                }
                return value;
            };

            const Int64 year = number(0, 4);
            const Int64 month = number(5, 2);
            const Int64 day = number(8, 2);
            const Int64 hour = number(11, 2);
            const Int64 minute = number(14, 2);
            const Int64 second = number(17, 2);
            if (month < 1 || month > 12 || day < 1 || day > 31 ||
                hour > 23 || minute > 59 || second > 59)
            {
                return false;
            }

            ///Howard Hinnant 的 days_from_civil：全部用 Int64，避开 unsigned 回绕。
            Int64 y = year - (month <= 2 ? 1 : 0);
            const Int64 era = (y >= 0 ? y : y - 399) / 400;
            const Int64 yearOfEra = y - era * 400;
            const Int64 shiftedMonth = month + (month > 2 ? -3 : 9);
            const Int64 dayOfYear = (153 * shiftedMonth + 2) / 5 + day - 1;
            const Int64 dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
            const Int64 daysSinceEpoch = era * 146097 + dayOfEra - 719468;

            seconds = daysSinceEpoch * 86400 + hour * 3600 + minute * 60 + second;
            return true;
        }

        /// <summary>
        /// RFC 5280 第 4.1.2.2 节：序列号的 INTEGER 原始补码字节 → 大写十六进制。
        /// </summary>
        /// <remarks>
        /// 只剥掉 DER 为正数添加的那 **一个** 0x00 填充字节（后一字节最高位为 1 时）；
        /// 其余前导零原样保留，因为它们是序列号的一部分，转成整数再格式化会丢信息。
        /// </remarks>
        /// <param name="bytes">INTEGER 内容字节（大端补码）。</param>
        /// <returns>大写十六进制串。</returns>
        [[nodiscard]] inline String SerialNumberToHex(const Collections::List<Byte>& bytes)
        {
            if (bytes.IsEmpty())
            {
                return String();
            }
            SizeType start = 0;
            if (bytes.Count() > 1 && bytes[0] == 0 && (bytes[1] & 0x80) != 0)
            {
                start = 1;
            }
            return Hex::Encode(bytes.Data() + start, bytes.Count() - start, true);
        }
    }  /// namespace Implementation

    /// <summary>
    /// 一张 DER/PEM 编码的 X.509 证书（RFC 5280 第 4.1 节）。
    /// </summary>
    /// <remarks>
    /// 注意：本类只解析结构、提取字段；**不验证签名，不验证有效期策略之外的路径/信任关系**。
    /// </remarks>
    class X509Certificate final
    {
    public:
        /// <summary>
        /// RFC 5280 第 4.1.2.4 节：Name（RDNSequence）。
        /// </summary>
        /// <remarks>Attributes 按 DER 里的编码顺序保存（从根到叶，如 C → O → CN）；ToString 反向展示。</remarks>
        struct DistinguishedName final
        {
            /// <summary>OID 短名（或未知 OID 的点分串）→ 属性值。</summary>
            Collections::List<std::pair<String, String>> Attributes;

            /// <summary>
            /// 反向拼成 "CN=example.com,O=Test" 形式（与常见证书展示顺序一致，RFC 5280 第 4.1.2.4 节）。
            /// </summary>
            /// <returns>逗号分隔、无空格的展示串。</returns>
            [[nodiscard]] String ToString() const
            {
                StringBuilder builder;
                for (SizeType i = Attributes.Count(); i > 0; --i)
                {
                    if (i != Attributes.Count())
                    {
                        builder.Append(',');
                    }
                    builder.Append(Attributes[i - 1].first);
                    builder.Append('=');
                    builder.Append(Attributes[i - 1].second);
                }
                return builder.ToStringMove();
            }

            /// <summary>按短名（或点分 OID）查找属性值。</summary>
            /// <param name="name">短名或点分 OID。</param>
            /// <param name="value">命中时写入属性值。</param>
            /// <returns>找到为 true。</returns>
            [[nodiscard]] bool TryGet(const StringView& name, String& value) const
            {
                for (SizeType i = 0; i < Attributes.Count(); ++i)
                {
                    if (Attributes[i].first.Equals(name))
                    {
                        value = Attributes[i].second;
                        return true;
                    }
                }
                return false;
            }
        };

        /// <summary>
        /// RFC 5280 第 4.1.2.5 节：Validity。
        /// </summary>
        /// <remarks>两个字段都是 Unix 秒（不是 DateTime tick）；IsValidAt 用闭区间 [NotBefore, NotAfter]。</remarks>
        struct Validity final
        {
            /// <summary>notBefore，Unix 秒。</summary>
            Int64 NotBeforeTicks = 0;
            /// <summary>notAfter，Unix 秒。</summary>
            Int64 NotAfterTicks = 0;

            /// <summary>给定 Unix 秒是否落在有效期内（RFC 5280 第 4.1.2.5 节）。</summary>
            /// <param name="ticks">Unix 秒。</param>
            /// <returns>闭区间内为 true。</returns>
            [[nodiscard]] bool IsValidAt(Int64 ticks) const noexcept
            {
                return ticks >= NotBeforeTicks && ticks <= NotAfterTicks;
            }
        };

        /// <summary>
        /// RFC 5280 第 4.2 节：单个扩展。
        /// </summary>
        struct Extension final
        {
            /// <summary>点分 OID（如 "2.5.29.19"）。</summary>
            String Oid;
            /// <summary>critical 缺省为 false（RFC 5280 第 4.2 节）。</summary>
            bool Critical = false;
            /// <summary>extnValue 的 OCTET STRING 原始内容（未进一步解析）。</summary>
            Collections::List<Byte> Value;
        };

        /// <summary>
        /// 从 DER 缓冲区解析证书。任何错误都返回 false，result 保持不变。
        /// </summary>
        /// <param name="der">DER 首字节。</param>
        /// <param name="length">DER 字节数。</param>
        /// <param name="result">成功时写入解析结果。</param>
        /// <returns>成功为 true。</returns>
        [[nodiscard]] static bool TryParseDer(const Byte* der, SizeType length, X509Certificate& result)
        {
            if (der == nullptr || length == 0)
            {
                return false;
            }

            X509Certificate parsed;
            parsed.rawBytes_.Reserve(length);
            for (SizeType i = 0; i < length; ++i)
            {
                parsed.rawBytes_.PushBack(der[i]);
            }

            try
            {
                Asn1::DerReader top(der, length);
                Asn1::DerReader certificate = top.ReadSequence();
                if (top.HasData())
                {
                    ///缓冲区里还有多余 TLV：这不是“一张证书”，严格拒绝。
                    return false;
                }

                Asn1::DerReader tbs = certificate.ReadSequence();

                ///version [0] EXPLICIT INTEGER DEFAULT v1（RFC 5280 第 4.1.2.1 节）。
                if (tbs.HasData() && tbs.Peek().Class == Asn1::TagClass::ContextSpecific &&
                    tbs.Peek().TagNumber == 0)
                {
                    Asn1::DerReader wrappedVersion = tbs.ReadContextSpecific(0);
                    Int64 rawVersion = 0;
                    if (!wrappedVersion.ReadInteger().TryToInt64(rawVersion) ||
                        rawVersion < 0 || rawVersion > 2 || wrappedVersion.HasData())
                    {
                        return false;
                    }
                    parsed.version_ = static_cast<Int32>(rawVersion);
                }

                ///serialNumber INTEGER（RFC 5280 第 4.1.2.2 节）。
                parsed.serialNumberHex_ = Implementation::SerialNumberToHex(tbs.ReadIntegerBytes());
                if (parsed.serialNumberHex_.IsEmpty())
                {
                    return false;
                }

                ///TBSCertificate.signature AlgorithmIdentifier：本类不验证签名，跳过其参数。
                Asn1::DerReader innerAlgorithm = tbs.ReadSequence();
                (void)innerAlgorithm.ReadObjectIdentifier();
                while (innerAlgorithm.HasData())
                {
                    innerAlgorithm.Skip();
                }

                ///issuer / validity / subject（RFC 5280 第 4.1.2.3/4/5 节）。
                Asn1::DerReader issuerContent = tbs.ReadSequence();
                if (!TryParseName(issuerContent, parsed.issuer_))
                {
                    return false;
                }
                Asn1::DerReader validityContent = tbs.ReadSequence();
                ParseValidity(validityContent, parsed.validity_);
                Asn1::DerReader subjectContent = tbs.ReadSequence();
                if (!TryParseName(subjectContent, parsed.subject_))
                {
                    return false;
                }

                ///subjectPublicKeyInfo：本类不解析公钥结构，整体跳过。
                tbs.Skip();

                ///可选字段 [1]/[2] 是 IMPLICIT BIT STRING，[3] 是 EXPLICIT Extensions。
                while (tbs.HasData())
                {
                    const Asn1::DerReader::Header header = tbs.Peek();
                    if (header.Class != Asn1::TagClass::ContextSpecific)
                    {
                        return false;
                    }
                    if (header.TagNumber == 1 || header.TagNumber == 2)
                    {
                        ///issuerUniqueID / subjectUniqueID：不参与本模块的字段提取。
                        (void)tbs.ReadContextSpecific(static_cast<UInt32>(header.TagNumber));
                        continue;
                    }
                    if (header.TagNumber == 3)
                    {
                        Asn1::DerReader extensionWrapper = tbs.ReadContextSpecific(3);
                        Asn1::DerReader extensionList = extensionWrapper.ReadSequence();
                        while (extensionList.HasData())
                        {
                            Extension extension;
                            Asn1::DerReader single = extensionList.ReadSequence();
                            extension.Oid = single.ReadObjectIdentifier();
                            if (single.HasData() &&
                                single.Peek().Class == Asn1::TagClass::Universal &&
                                single.Peek().TagNumber ==
                                    static_cast<UInt32>(Asn1::UniversalTag::Boolean))
                            {
                                extension.Critical = single.ReadBoolean();
                            }
                            extension.Value = single.ReadOctetString();
                            if (single.HasData())
                            {
                                return false;
                            }
                            parsed.extensions_.PushBack(std::move(extension));
                        }
                        if (extensionWrapper.HasData())
                        {
                            return false;
                        }
                        continue;
                    }
                    return false;  /// 未知上下文标签：拒绝而不是猜测结构。
                }

                ///Certificate.signatureAlgorithm / signatureValue（RFC 5280 第 4.1.1.2/3 节）。
                parsed.signatureAlgorithmOid_ = ParseAlgorithmIdentifier(certificate);
                (void)certificate.ReadBitString();
                if (certificate.HasData())
                {
                    return false;
                }
            }
            catch (...)
            {
                ///DerReader 抛出的 Asn1Exception（或其派生）以及任何分配失败都归为解析失败。
                return false;
            }

            result = std::move(parsed);
            return true;
        }

        /// <summary>
        /// 从 PEM 文本解析证书：定位 BEGIN/END CERTIFICATE 之间的 Base64 再走 TryParseDer。
        /// </summary>
        /// <param name="pem">PEM 文本。</param>
        /// <param name="result">成功时写入解析结果。</param>
        /// <returns>成功为 true。</returns>
        [[nodiscard]] static bool TryParsePem(StringView pem, X509Certificate& result)
        {
            const StringView beginMarker = "-----BEGIN CERTIFICATE-----";
            const StringView endMarker = "-----END CERTIFICATE-----";
            const SizeType begin = pem.IndexOf(beginMarker);
            if (begin == StringView::NPos)
            {
                return false;
            }
            const StringView afterBegin = pem.SubString(begin + beginMarker.Length());
            const SizeType relativeEnd = afterBegin.IndexOf(endMarker);
            if (relativeEnd == StringView::NPos)
            {
                return false;
            }
            const StringView body = afterBegin.SubString(0, relativeEnd);
            Collections::List<Byte> der;
            ///Base64::Decode 会忽略 CR/LF、空格、制表符与 '='，正好适配 PEM 的换行。
            if (!Base64::Decode(body.Data(), body.Length(), der))
            {
                return false;
            }
            return TryParseDer(der.Data(), der.Count(), result);
        }

        /// <summary>获取 subject（RFC 5280 第 4.1.2.6 节）。</summary>
        /// <returns>subject 的副本。</returns>
        [[nodiscard]] DistinguishedName Subject() const { return subject_; }

        /// <summary>获取 issuer（RFC 5280 第 4.1.2.4 节）。</summary>
        /// <returns>issuer 的副本。</returns>
        [[nodiscard]] DistinguishedName Issuer() const { return issuer_; }

        /// <summary>获取序列号的大写十六进制串（RFC 5280 第 4.1.2.2 节）。</summary>
        /// <returns>序列号字符串。</returns>
        [[nodiscard]] const String& SerialNumberHex() const noexcept { return serialNumberHex_; }

        /// <summary>获取版本号：0=v1，1=v2，2=v3（RFC 5280 第 4.1.2.1 节）。</summary>
        /// <returns>版本号。</returns>
        [[nodiscard]] Int32 Version() const noexcept { return version_; }

        /// <summary>获取 Certificate.signatureAlgorithm 的 OID（RFC 5280 第 4.1.1.2 节）。</summary>
        /// <returns>点分 OID。</returns>
        [[nodiscard]] String SignatureAlgorithmOid() const { return signatureAlgorithmOid_; }

        /// <summary>获取有效期，字段为 Unix 秒（RFC 5280 第 4.1.2.5 节）。</summary>
        /// <returns>有效期副本。</returns>
        [[nodiscard]] Validity GetValidity() const noexcept { return validity_; }

        /// <summary>获取全部扩展（RFC 5280 第 4.2 节）。</summary>
        /// <returns>扩展列表常量引用。</returns>
        [[nodiscard]] const Collections::List<Extension>& Extensions() const noexcept
        {
            return extensions_;
        }

        /// <summary>按点分 OID（或已知短名）查找扩展。</summary>
        /// <param name="oid">点分 OID 或已知扩展短名。</param>
        /// <param name="result">命中时写入扩展副本。</param>
        /// <returns>找到为 true。</returns>
        [[nodiscard]] bool TryGetExtension(const StringView& oid, Extension& result) const
        {
            StringView normalized = oid;
            const char* known = Implementation::KnownExtensionOid(oid);
            if (known != nullptr)
            {
                normalized = StringView(known);
            }
            const SizeType extensions_Count = extensions_.Count();
            for (SizeType i = 0; i < extensions_Count; ++i)
            {
                if (extensions_[i].Oid.Equals(normalized))
                {
                    result = extensions_[i];
                    return true;
                }
            }
            return false;
        }

        /// <summary>获取解析所使用的原始 DER 字节（含 PEM 解码后的字节）。</summary>
        /// <returns>原始字节常量引用。</returns>
        [[nodiscard]] const Collections::List<Byte>& RawBytes() const noexcept { return rawBytes_; }

    private:
        /// <summary>统一抛出 ASN.1 错误，供 TryParseDer 的 catch(...) 兜底。</summary>
        [[noreturn]] static void Fail()
        {
            Runtime::ThrowHelper::Throw<Asn1::Asn1Exception>(String("Invalid X.509 certificate."));
        }

        /// <summary>RFC 5280 第 4.1.2.4 节：RDNSequence → SET OF AttributeTypeAndValue。</summary>
        /// <param name="reader">Name SEQUENCE 的内容视图。</param>
        /// <param name="name">输出名称。</param>
        /// <returns>成功为 true。</returns>
        [[nodiscard]] static bool TryParseName(Asn1::DerReader reader, DistinguishedName& name)
        {
            name.Attributes.Clear();
            while (reader.HasData())
            {
                Asn1::DerReader rdn = reader.ReadSet();
                while (rdn.HasData())
                {
                    Asn1::DerReader attribute = rdn.ReadSequence();
                    const String oid = attribute.ReadObjectIdentifier();
                    ///DirectoryString 的几种常见形式；其它 ANY 类型按“不支持”拒绝。
                    String value = attribute.ReadCharacterString();
                    if (attribute.HasData())
                    {
                        Fail();
                    }
                    const char* shortName = Implementation::ShortAttributeName(oid);
                    name.Attributes.PushBack(std::make_pair(
                        shortName != nullptr ? String(shortName) : oid, std::move(value)));
                }
            }
            return true;
        }

        /// <summary>RFC 5280 第 4.1.2.5 节：两个 Time → Unix 秒。</summary>
        /// <param name="reader">Validity SEQUENCE 的内容视图。</param>
        /// <param name="validity">输出有效期。</param>
        static void ParseValidity(Asn1::DerReader reader, Validity& validity)
        {
            const String notBeforeIso = reader.ReadTimeString();
            const String notAfterIso = reader.ReadTimeString();
            if (reader.HasData() ||
                !Implementation::TryParseIso8601Utc(notBeforeIso, validity.NotBeforeTicks) ||
                !Implementation::TryParseIso8601Utc(notAfterIso, validity.NotAfterTicks))
            {
                Fail();
            }
        }

        /// <summary>RFC 5280 第 4.1.1.2 节：AlgorithmIdentifier 只取 OID，参数跳过。</summary>
        /// <param name="reader">外层 Certificate 的内容视图。</param>
        /// <returns>算法点分 OID。</returns>
        [[nodiscard]] static String ParseAlgorithmIdentifier(Asn1::DerReader& reader)
        {
            Asn1::DerReader algorithm = reader.ReadSequence();
            const String oid = algorithm.ReadObjectIdentifier();
            while (algorithm.HasData())
            {
                algorithm.Skip();
            }
            return oid;
        }

        /// <summary>字段 subject_。</summary>
        DistinguishedName subject_;
        /// <summary>字段 issuer_。</summary>
        DistinguishedName issuer_;
        /// <summary>字段 serialNumberHex_。</summary>
        String serialNumberHex_;
        /// <summary>字段 version_。</summary>
        Int32 version_ = 0;
        /// <summary>字段 signatureAlgorithmOid_。</summary>
        String signatureAlgorithmOid_;
        /// <summary>字段 validity_。</summary>
        Validity validity_{};
        /// <summary>字段 extensions_。</summary>
        Collections::List<Extension> extensions_;
        /// <summary>字段 rawBytes_。</summary>
        Collections::List<Byte> rawBytes_;
    };
}  /// namespace ASL::Cryptography
