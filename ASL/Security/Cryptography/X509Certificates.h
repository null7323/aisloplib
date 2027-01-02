#pragma once

// ============================================================================
//  ASL/Security/Cryptography/X509Certificates.h
//  X.509 证书 —— 对应 System.Security.Cryptography.X509Certificates
//
//  内容
//  --------------------------------------------------------------------------
//    CryptographicException（System.Security.Cryptography）
//    X500DistinguishedName
//    X509Certificate2
//    X509Certificate2Collection
//
//  能力
//  --------------------------------------------------------------------------
//  * DER / PEM 解析（PEM 支持单证书与整包 —— 取第一张或全部）
//  * 字段：版本、序列号、颁发者、主体、有效期、签名算法、公钥（RSA）
//  * 指纹：SHA-1（与 Windows 证书管理器的"指纹"一致，大写十六进制）
//  * 验签：用颁发者（或自身）公钥验证 PKCS#1 v1.5 签名（SHA-1/256/384/512）
//  * 支持算法：rsaEncryption / shaXWithRSAEncryption
//
//  限制
//  --------------------------------------------------------------------------
//  * 不做证书链构建 / 吊销检查 / 策略校验（没有 PKI 信任库）
//  * 不支持 ECDSA / Ed25519 证书的公钥提取（能解析字段，但不能验签）
//  * 私钥相关 API 不存在（本库不管理密钥容器）
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Utility.h"
#include "../../Runtime/Exceptions.h"
#include "../../Runtime/Convert.h"
#include "../../Time/DateTime.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../../IO/File.h"
#include "../../Mathematics/BigInt.h"
#include "../../Cryptography/Asn1.h"
#include "../../Cryptography/Encoding.h"
#include "../../Cryptography/Hash.h"
#include "../../Cryptography/Rsa.h"

#include <utility>

namespace ASL::Security::Cryptography
{
    /// <summary>类型 <c>CryptographicException</c>：职责与用法见下列公开成员。</summary>
    class CryptographicException : public Runtime::SystemException
    {
    public:
        /// <summary>提供 <c>CryptographicException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CryptographicException() noexcept
            : Runtime::SystemException(String("Cryptographic operation failed"))
        {}

        /// <summary>提供 <c>CryptographicException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit CryptographicException(String text) noexcept
            : Runtime::SystemException(std::move(text))
        {}
    };

    namespace X509Certificates
    {
        namespace Implementation
        {
            /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
            /// <param name="bytes">其类型与用途由方法签名决定。</param>
            /// <param name="upperCase">其类型与用途由方法签名决定。</param>
            /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
            [[nodiscard]] inline String ToHex(const Collections::List<Byte>& bytes, bool upperCase)
            {
                StringBuilder builder;
                static const char* lower = "0123456789abcdef";
                static const char* upper = "0123456789ABCDEF";
                const char* digits = upperCase ? upper : lower;
                for (SizeType i = 0; i < bytes.Count(); ++i)
                {
                    builder.Append(digits[(bytes[i] >> 4) & 0x0F]);
                    builder.Append(digits[bytes[i] & 0x0F]);
                }
                return builder.ToStringMove();
            }

            /// <summary>OID -&gt; 短名（RFC 4514 / RFC 5280）</summary>
            /// <param name="oid">其类型与用途由方法签名决定。</param>
            /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
            [[nodiscard]] inline String AttributeShortName(const String& oid)
            {
                if (oid == "2.5.4.3") { return String("CN"); }
                if (oid == "2.5.4.4") { return String("SN"); }
                if (oid == "2.5.4.5") { return String("serialNumber"); }
                if (oid == "2.5.4.6") { return String("C"); }
                if (oid == "2.5.4.7") { return String("L"); }
                if (oid == "2.5.4.8") { return String("S"); }
                if (oid == "2.5.4.9") { return String("STREET"); }
                if (oid == "2.5.4.10") { return String("O"); }
                if (oid == "2.5.4.11") { return String("OU"); }
                if (oid == "2.5.4.12") { return String("T"); }
                if (oid == "2.5.4.42") { return String("G"); }
                if (oid == "1.2.840.113549.1.9.1") { return String("E"); }
                if (oid == "0.9.2342.19200300.100.1.25") { return String("DC"); }
                if (oid == "1.2.840.113549.1.9.2") { return String("unstructuredName"); }
                return oid;
            }

            /// <summary>签名算法 OID -&gt; 友好名 + 摘要 OID</summary>
            struct SignatureAlgorithmInfo
            {
                /// <summary>保存 <c>friendlyName</c> 的状态；类型与取值范围见声明。</summary>
                String friendlyName;
                /// <summary>保存 <c>digestOid</c> 的状态；类型与取值范围见声明。</summary>
                String digestOid;
                /// <summary>保存 <c>supported</c> 的状态；类型与取值范围见声明。</summary>
                bool supported = false;
            };

            /// <summary>执行 <c>DescribeSignatureAlgorithm</c> 定义的操作；具体语义见实现。</summary>
            /// <param name="oid">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] inline SignatureAlgorithmInfo DescribeSignatureAlgorithm(const String& oid)
            {
                SignatureAlgorithmInfo info;
                if (oid == "1.2.840.113549.1.1.5")
                {
                    info.friendlyName = String("sha1RSA");
                    info.digestOid = String("1.3.14.3.2.26");
                    info.supported = true;
                }
                else if (oid == "1.2.840.113549.1.1.11")
                {
                    info.friendlyName = String("sha256RSA");
                    info.digestOid = String("2.16.840.1.101.3.4.2.1");
                    info.supported = true;
                }
                else if (oid == "1.2.840.113549.1.1.12")
                {
                    // 本库没有 SHA-384 实现：能识别算法名，但验签会返回 false
                    info.friendlyName = String("sha384RSA");
                    info.digestOid = String();
                    info.supported = false;
                }
                else if (oid == "1.2.840.113549.1.1.13")
                {
                    info.friendlyName = String("sha512RSA");
                    info.digestOid = String("2.16.840.1.101.3.4.2.3");
                    info.supported = true;
                }
                else
                {
                    info.friendlyName = oid;
                }
                return info;
            }

            /// <summary>函数 <c>HashByOid</c>：按参数完成对应操作。</summary>
            /// <param name="digestOid">输入参数 <c>digestOid</c>。</param>
            /// <param name="data">输入参数 <c>data</c>。</param>
            /// <param name="length">输入参数 <c>length</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] inline Collections::List<Byte> HashByOid(const String& digestOid,
                                                                  const void* data, SizeType length)
            {
                if (digestOid == "1.3.14.3.2.26")
                {
                    return ASL::Cryptography::Sha1::Compute(data, length);
                }
                if (digestOid == "2.16.840.1.101.3.4.2.1")
                {
                    return ASL::Cryptography::Sha256::Compute(data, length);
                }
                if (digestOid == "2.16.840.1.101.3.4.2.3")
                {
                    return ASL::Cryptography::Sha512::Compute(data, length);
                }
                Runtime::ThrowHelper::Throw<CryptographicException>(String("Unsupported digest algorithm OID: ") + digestOid);
            }

            /// <summary>PKCS#1 v1.5 DigestInfo 的 DER 前缀（00 01 FF..FF 00 之后的部分）</summary>
            /// <param name="digestOid">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] inline Collections::List<Byte> DigestInfoPrefix(const String& digestOid)
            {
                Collections::List<Byte> prefix;
                if (digestOid == "1.3.14.3.2.26")
                {
                    const Byte bytes[] = { 0x30, 0x21, 0x30, 0x09, 0x06, 0x05, 0x2B, 0x0E,
                                           0x03, 0x02, 0x1A, 0x05, 0x00, 0x04, 0x14 };
                    for (Byte value : bytes) { prefix.PushBack(value); }
                }
                else if (digestOid == "2.16.840.1.101.3.4.2.1")
                {
                    const Byte bytes[] = { 0x30, 0x31, 0x30, 0x0D, 0x06, 0x09, 0x60, 0x86,
                                           0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05,
                                           0x00, 0x04, 0x20 };
                    for (Byte value : bytes) { prefix.PushBack(value); }
                }
                else if (digestOid == "2.16.840.1.101.3.4.2.3")
                {
                    const Byte bytes[] = { 0x30, 0x51, 0x30, 0x0D, 0x06, 0x09, 0x60, 0x86,
                                           0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x03, 0x05,
                                           0x00, 0x04, 0x40 };
                    for (Byte value : bytes) { prefix.PushBack(value); }
                }
                else
                {
                    Runtime::ThrowHelper::Throw<CryptographicException>(String("Unsupported digest OID: ") + digestOid);
                }
                return prefix;
            }

            /// <summary>从 start 起查找子串（String 没有带起点的 IndexOf(String)）</summary>
            /// <param name="text">输入文本（UTF-8 编码）。</param>
            /// <param name="pattern">其类型与用途由方法签名决定。</param>
            /// <param name="start">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] inline SizeType FindText(const String& text, const String& pattern, SizeType start)
            {
                if (pattern.IsEmpty() || start >= text.Length())
                {
                    return InvalidIndex;
                }
                const String tail = text.SubString(start, text.Length() - start);
                const SizeType index = tail.IndexOf(pattern);
                return index == InvalidIndex ? InvalidIndex : start + index;
            }

            /// <summary>执行 <c>FormatName</c> 定义的操作；具体语义见实现。</summary>
            /// <param name="nameReader">其类型与用途由方法签名决定。</param>
            /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
            [[nodiscard]] inline String FormatName(ASL::Cryptography::Asn1::DerReader nameReader)
            {
                StringBuilder builder;
                bool first = true;
                while (nameReader.HasData())
                {
                    ASL::Cryptography::Asn1::DerReader rdn = nameReader.ReadSet();
                    while (rdn.HasData())
                    {
                        ASL::Cryptography::Asn1::DerReader attribute = rdn.ReadSequence();
                        const String oid = attribute.ReadObjectIdentifier();
                        const String value = attribute.ReadCharacterString();
                        if (!first)
                        {
                            builder.Append(", ");
                        }
                        builder.Append(AttributeShortName(oid));
                        builder.Append('=');
                        builder.Append(value);
                        first = false;
                    }
                }
                return builder.ToStringMove();
            }

            /// <summary>执行 <c>ReadCertificateTime</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
            /// <param name="reader">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] inline DateTime ReadCertificateTime(ASL::Cryptography::Asn1::DerReader& reader)
            {
                const String iso = reader.ReadTimeString();
                DateTime parsed;
                if (!DateTime::TryParse(iso.CStr(), parsed))
                {
                    Runtime::ThrowHelper::Throw<CryptographicException>(String("Invalid certificate time: ") + iso);
                }
                return parsed;
            }
        }  // namespace Implementation

        // ====================================================================
        //  X500DistinguishedName
        // ====================================================================
        /// <summary>类型 <c>X500DistinguishedName</c>：职责与用法见下列公开成员。</summary>
        class X500DistinguishedName
        {
        public:
            /// <summary>提供 <c>X500DistinguishedName</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            X500DistinguishedName() = default;
            /// <summary>提供 <c>X500DistinguishedName</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit X500DistinguishedName(String value) : nameText(std::move(value)) {}

            /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] const String& Name() const noexcept { return nameText; }

            /// <summary>提供 <c>Format</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
            [[nodiscard]] String Format() const { return nameText; }

        private:
            /// <summary>保存 <c>nameText</c> 的状态；类型与取值范围见声明。</summary>
            String nameText;
        };

        // ====================================================================
        //  X509Certificate2
        // ====================================================================
        /// <summary>类型 <c>X509Certificate2</c>：职责与用法见下列公开成员。</summary>
        class X509Certificate2
        {
        public:
            /// <summary>提供 <c>X509Certificate2</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            X509Certificate2() = default;

            // ---- 创建 ------------------------------------------------------
            /// <summary>构造并返回 <c>CreateFromDer</c> 描述的新实例或结果。</summary>
            /// <param name="data">其类型与用途由方法签名决定。</param>
            /// <param name="length">长度（元素个数或字节数）。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static X509Certificate2 CreateFromDer(const Byte* data, SizeType length)
            {
                if (data == nullptr || length == 0)
                {
                    Runtime::ThrowHelper::Throw<CryptographicException>(String("Certificate data is empty."));
                }
                X509Certificate2 certificate;
                certificate.rawData.Assign(data, length);
                certificate.Parse();
                return certificate;
            }

            /// <summary>构造并返回 <c>CreateFromDer</c> 描述的新实例或结果。</summary>
            /// <param name="data">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static X509Certificate2 CreateFromDer(const Collections::List<Byte>& data)
            {
                return CreateFromDer(data.Data(), data.Count());
            }

            /// <summary>函数 <c>TryCreateFromDer</c>：按参数完成对应操作。</summary>
            /// <param name="data">输入参数 <c>data</c>。</param>
            /// <param name="certificate">输入参数 <c>certificate</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static bool TryCreateFromDer(const Collections::List<Byte>& data,
                                                       X509Certificate2& certificate) noexcept
            {
                try
                {
                    certificate = CreateFromDer(data);
                    return true;
                }
                catch (...)
                {
                    return false;
                }
            }

            /// <summary>构造并返回 <c>CreateFromPem</c> 描述的新实例或结果。</summary>
            /// <param name="pem">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static X509Certificate2 CreateFromPem(const String& pem)
            {
                const Collections::List<Byte> der = DecodePem(pem);
                if (der.IsEmpty())
                {
                    Runtime::ThrowHelper::Throw<CryptographicException>(String("No certificate found in PEM text."));
                }
                return CreateFromDer(der);
            }

            /// <summary>尝试完成 <c>TryCreateFromPem</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
            /// <param name="pem">其类型与用途由方法签名决定。</param>
            /// <param name="certificate">其类型与用途由方法签名决定。</param>
            /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
            [[nodiscard]] static bool TryCreateFromPem(const String& pem, X509Certificate2& certificate)
            {
                try
                {
                    const Collections::List<Byte> der = DecodePem(pem);
                    if (der.IsEmpty())
                    {
                        return false;
                    }
                    certificate = CreateFromDer(der);
                    return true;
                }
                catch (...)
                {
                    return false;
                }
            }

            /// <summary>构造并返回 <c>CreateFromFile</c> 描述的新实例或结果。</summary>
            /// <param name="path">文件或路径字符串。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static X509Certificate2 CreateFromFile(const String& path)
            {
                const Collections::List<Byte> content = IO::File::ReadAllBytes(path);
                if (content.IsEmpty())
                {
                    Runtime::ThrowHelper::Throw<CryptographicException>(String("Certificate file is empty: ") + path);
                }
                // 先按 PEM 尝试，失败再按 DER
                X509Certificate2 certificate;
                const String text(reinterpret_cast<const char*>(content.Data()), content.Count());
                if (text.Contains("-----BEGIN"))
                {
                    if (TryCreateFromPem(text, certificate))
                    {
                        return certificate;
                    }
                }
                return CreateFromDer(content);
            }

            /// <summary>从 PEM 文本里解析出全部证书（"-----BEGIN CERTIFICATE-----" 块）</summary>
            /// <param name="pem">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static Collections::List<X509Certificate2> FromPemBundle(const String& pem)
            {
                Collections::List<X509Certificate2> certificates;
                const String beginMarker("-----BEGIN CERTIFICATE-----");
                const String endMarker("-----END CERTIFICATE-----");
                SizeType cursor = 0;
                while (true)
                {
                    const SizeType begin = Implementation::FindText(pem, beginMarker, cursor);
                    if (begin == InvalidIndex)
                    {
                        break;
                    }
                    const SizeType end = Implementation::FindText(pem, endMarker, begin);
                    if (end == InvalidIndex)
                    {
                        break;
                    }
                    const SizeType bodyStart = begin + beginMarker.Length();
                    const String body = pem.SubString(bodyStart, end - bodyStart);
                    const Collections::List<Byte> der =
                        ASL::Cryptography::Base64::Decode(body.CStr(), body.Length());
                    if (!der.IsEmpty())
                    {
                        certificates.PushBack(CreateFromDer(der));
                    }
                    cursor = end + endMarker.Length();
                }
                return certificates;
            }

            // ---- 字段 ------------------------------------------------------
            /// <summary>提供 <c>Version</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Int32 Version() const noexcept { return version; }
            /// <summary>提供 <c>Subject</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] const String& Subject() const noexcept { return subject; }
            /// <summary>提供 <c>Issuer</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] const String& Issuer() const noexcept { return issuer; }
            /// <summary>提供 <c>NotBefore</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] const DateTime& NotBefore() const noexcept { return notBefore; }
            /// <summary>提供 <c>NotAfter</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] const DateTime& NotAfter() const noexcept { return notAfter; }
            /// <summary>提供 <c>SignatureAlgorithm</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] const String& SignatureAlgorithm() const noexcept { return signatureName; }
            /// <summary>提供 <c>SerialNumber</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] const String& SerialNumber() const noexcept { return serialNumber; }
            /// <summary>提供 <c>Thumbprint</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] const String& Thumbprint() const noexcept { return thumbprint; }

            /// <summary>提供 <c>RawData</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] const Collections::List<Byte>& RawData() const noexcept { return rawData; }
            /// <summary>获取 <c>GetRawCertData</c> 对应的值；只读，不改变对象状态。</summary>
            /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
            [[nodiscard]] Collections::List<Byte> GetRawCertData() const { return rawData; }

            /// <summary>判断当前对象是否具有 <c>HasPrivateKey</c> 描述的特征或成员。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool HasPrivateKey() const noexcept { return false; }
            /// <summary>判断当前对象是否具有 <c>HasRsaPublicKey</c> 描述的特征或成员。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool HasRsaPublicKey() const noexcept { return hasPublicKey; }

            /// <summary>提供 <c>SubjectName</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] X500DistinguishedName SubjectName() const
            {
                return X500DistinguishedName(subject);
            }

            /// <summary>提供 <c>IssuerName</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] X500DistinguishedName IssuerName() const
            {
                return X500DistinguishedName(issuer);
            }

            /// <summary>获取 <c>GetRSAPublicKey</c> 对应的值；只读，不改变对象状态。</summary>
            /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
            [[nodiscard]] ASL::Cryptography::RsaPublicKey GetRSAPublicKey() const
            {
                if (!hasPublicKey)
                {
                    Runtime::ThrowHelper::Throw<CryptographicException>(String("Certificate has no RSA public key."));
                }
                return publicKey;
            }

            /// <summary>当前时间是否落在有效期内</summary>
            /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
            [[nodiscard]] bool IsValidNow() const
            {
                const DateTime now = DateTime::UtcNow();
                return now.Ticks() >= notBefore.Ticks() && now.Ticks() <= notAfter.Ticks();
            }

            /// <summary>判断 <c>IsSelfSigned</c> 描述的条件是否成立。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool IsSelfSigned() const
            {
                return !subject.IsEmpty() && subject.CompareTo(issuer) == 0;
            }

            /// <summary>自签名证书验签（主体 == 颁发者）</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool Verify() const
            {
                if (!hasPublicKey)
                {
                    return false;
                }
                return VerifySignatureWith(publicKey, signatureDigestOid);
            }

            /// <summary>用颁发者证书的公钥验签</summary>
            /// <param name="issuerCertificate">其类型与用途由方法签名决定。</param>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool VerifySignature(const X509Certificate2& issuerCertificate) const
            {
                if (!issuerCertificate.hasPublicKey)
                {
                    return false;
                }
                return VerifySignatureWith(issuerCertificate.publicKey, signatureDigestOid);
            }

            /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
            /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
            [[nodiscard]] String ToString() const
            {
                if (subject.IsEmpty())
                {
                    return String("[Unknown]");
                }
                return subject;
            }

        private:
            // ---- PEM --------------------------------------------------------
            /// <summary>提供 <c>DecodePem</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="pem">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static Collections::List<Byte> DecodePem(const String& pem)
            {
                const String beginMarker("-----BEGIN CERTIFICATE-----");
                const String endMarker("-----END CERTIFICATE-----");
                const SizeType begin = pem.IndexOf(beginMarker);
                if (begin == InvalidIndex)
                {
                    return Collections::List<Byte>();
                }
                const SizeType end = Implementation::FindText(pem, endMarker, begin);
                if (end == InvalidIndex)
                {
                    return Collections::List<Byte>();
                }
                const SizeType bodyStart = begin + beginMarker.Length();
                const String body = pem.SubString(bodyStart, end - bodyStart);
                return ASL::Cryptography::Base64::Decode(body.CStr(), body.Length());
            }

            // ---- 验签 ------------------------------------------------------
            [[nodiscard]] bool VerifySignatureWith(const ASL::Cryptography::RsaPublicKey& key,
                                                   const String& digestOid) const
            {
                try
                {
                    if (signature.IsEmpty() || tbsCertificate.IsEmpty() || digestOid.IsEmpty())
                    {
                        return false;
                    }
                    const Collections::List<Byte> digest =
                        Implementation::HashByOid(digestOid, tbsCertificate.Data(),
                                                  tbsCertificate.Count());
                    const Collections::List<Byte> prefix = Implementation::DigestInfoPrefix(digestOid);

                    const Mathematics::BigInt signatureInteger =
                        ASL::Cryptography::RsaPrimitives::BytesToInteger(signature.Data(),
                                                                         signature.Count());
                    const Mathematics::BigInt recovered = key.EncryptInteger(signatureInteger);
                    const SizeType modulusBytes = key.ModulusSize();
                    Collections::List<Byte> block;
                    block.Resize(modulusBytes, static_cast<Byte>(0));
                    ASL::Cryptography::RsaPrimitives::IntegerToBytes(recovered, block.Data(),
                                                                     block.Count());

                    // 00 01 FF ... FF 00 DigestInfo
                    if (block.Count() < 3 + prefix.Count() + digest.Count())
                    {
                        return false;
                    }
                    if (block[0] != 0x00 || block[1] != 0x01)
                    {
                        return false;
                    }
                    SizeType index = 2;
                    while (index < block.Count() && block[index] == 0xFF)
                    {
                        ++index;
                    }
                    if (index >= block.Count() || block[index] != 0x00)
                    {
                        return false;
                    }
                    ++index;
                    if (index + prefix.Count() + digest.Count() != block.Count())
                    {
                        return false;
                    }
                    for (SizeType i = 0; i < prefix.Count(); ++i)
                    {
                        if (block[index + i] != prefix[i])
                        {
                            return false;
                        }
                    }
                    index += prefix.Count();
                    for (SizeType i = 0; i < digest.Count(); ++i)
                    {
                        if (block[index + i] != digest[i])
                        {
                            return false;
                        }
                    }
                    return true;
                }
                catch (...)
                {
                    return false;
                }
            }

            // ---- 解析 ------------------------------------------------------
            /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Parse()
            {
                stage = String("certificate envelope");
                try
                {
                    ParseCore();
                }
                catch (const CryptographicException&)
                {
                    throw;
                }
                catch (const std::exception& error)
                {
                    Runtime::ThrowHelper::Throw<CryptographicException>(String("Certificate parse failed at ") + stage +
                                                 String(": ") + String(error.what()));
                }
            }

            /// <summary>从输入构造或解析出 <c>ParseCore</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void ParseCore()
            {
                using namespace ASL::Cryptography::Asn1;

                DerReader outer(rawData);
                DerReader certificate = outer.ReadSequence();

                stage = String("tbsCertificate");
                tbsCertificate = certificate.ReadEncodedValue();
                // tbsCertificate 是完整 TLV，先进入 SEQUENCE 内容再读字段
                DerReader tbsWrapper(tbsCertificate);
                DerReader tbs = tbsWrapper.ReadSequence();

                // signatureAlgorithm（外层，用于展示与选择摘要）
                stage = String("signatureAlgorithm");
                DerReader outerAlgorithm = certificate.ReadSequence();
                signatureOid = outerAlgorithm.ReadObjectIdentifier();
                while (outerAlgorithm.HasData())
                {
                    outerAlgorithm.Skip();
                }
                const Implementation::SignatureAlgorithmInfo outerInfo =
                    Implementation::DescribeSignatureAlgorithm(signatureOid);
                signatureName = outerInfo.friendlyName;
                signatureDigestOid = outerInfo.digestOid;

                stage = String("signatureValue");
                signature = certificate.ReadBitString();

                // ---- TBSCertificate ----
                stage = String("version");
                if (tbs.HasData() && tbs.Peek().Class == TagClass::ContextSpecific &&
                    tbs.Peek().TagNumber == 0)
                {
                    DerReader versionField = tbs.ReadContextSpecific(0);
                    Int64 versionValue = 0;
                    if (!versionField.ReadInteger().TryToInt64(versionValue))
                    {
                        Runtime::ThrowHelper::Throw<CryptographicException>(String("Invalid certificate version."));
                    }
                    version = static_cast<Int32>(versionValue) + 1;
                }

                stage = String("serialNumber");
                serialBytes = tbs.ReadIntegerBytes();
                serialNumber = Implementation::ToHex(serialBytes, true);

                // 内层 signature AlgorithmIdentifier（与外层必须一致，这里只消费）
                stage = String("innerSignatureAlgorithm");
                DerReader innerAlgorithm = tbs.ReadSequence();
                (void)innerAlgorithm.ReadObjectIdentifier();
                while (innerAlgorithm.HasData())
                {
                    innerAlgorithm.Skip();
                }

                stage = String("issuerName");
                const ASL::Cryptography::Asn1::DerReader issuerReader = tbs.ReadSequence();
                issuer = Implementation::FormatName(issuerReader);
                stage = String("validity");
                DerReader validity = tbs.ReadSequence();
                notBefore = Implementation::ReadCertificateTime(validity);
                notAfter = Implementation::ReadCertificateTime(validity);
                stage = String("subject");
                subject = Implementation::FormatName(tbs.ReadSequence());

                // SubjectPublicKeyInfo
                stage = String("subjectPublicKeyInfo");
                DerReader publicKeyInfo = tbs.ReadSequence();
                DerReader algorithm = publicKeyInfo.ReadSequence();
                publicKeyAlgorithmOid = algorithm.ReadObjectIdentifier();
                const Collections::List<Byte> keyBits = publicKeyInfo.ReadBitString();
                if (publicKeyAlgorithmOid == "1.2.840.113549.1.1.1")
                {
                    DerReader rsaKey(keyBits);
                    DerReader rsa = rsaKey.ReadSequence();
                    const Mathematics::BigInt modulus = rsa.ReadInteger();
                    const Mathematics::BigInt exponent = rsa.ReadInteger();
                    publicKey = ASL::Cryptography::RsaPublicKey(modulus, exponent);
                    hasPublicKey = true;
                }

                // 扩展（[3]）暂时只消费，不参与校验
                stage = String("extensions");
                while (tbs.HasData())
                {
                    tbs.Skip();
                }

                stage = String("thumbprint");
                const Collections::List<Byte> sha1 =
                    ASL::Cryptography::Sha1::Compute(rawData.Data(), rawData.Count());
                thumbprint = Implementation::ToHex(sha1, true);
            }

            /// <summary>保存 <c>rawData</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> rawData;
            /// <summary>保存 <c>tbsCertificate</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> tbsCertificate;
            /// <summary>保存 <c>signature</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> signature;
            /// <summary>保存 <c>serialBytes</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> serialBytes;
            /// <summary>保存 <c>serialNumber</c> 的状态；类型与取值范围见声明。</summary>
            String serialNumber;
            /// <summary>保存 <c>issuer</c> 的状态；类型与取值范围见声明。</summary>
            String issuer;
            /// <summary>保存 <c>subject</c> 的状态；类型与取值范围见声明。</summary>
            String subject;
            /// <summary>保存 <c>signatureOid</c> 的状态；类型与取值范围见声明。</summary>
            String signatureOid;
            /// <summary>保存 <c>signatureName</c> 的状态；类型与取值范围见声明。</summary>
            String signatureName;
            /// <summary>保存 <c>signatureDigestOid</c> 的状态；类型与取值范围见声明。</summary>
            String signatureDigestOid;
            /// <summary>保存 <c>publicKeyAlgorithmOid</c> 的状态；类型与取值范围见声明。</summary>
            String publicKeyAlgorithmOid;
            /// <summary>保存 <c>thumbprint</c> 的状态；类型与取值范围见声明。</summary>
            String thumbprint;
            /// <summary>保存 <c>stage</c> 的状态；类型与取值范围见声明。</summary>
            String stage;
            /// <summary>保存 <c>notBefore</c> 的状态；类型与取值范围见声明。</summary>
            DateTime notBefore;
            /// <summary>保存 <c>notAfter</c> 的状态；类型与取值范围见声明。</summary>
            DateTime notAfter;
            /// <summary>保存 <c>publicKey</c> 的状态；类型与取值范围见声明。</summary>
            ASL::Cryptography::RsaPublicKey publicKey;
            /// <summary>保存 <c>version</c> 的状态；类型与取值范围见声明。</summary>
            Int32 version = 1;
            /// <summary>保存 <c>hasPublicKey</c> 的状态；类型与取值范围见声明。</summary>
            bool hasPublicKey = false;
        };

        // ====================================================================
        //  X509Certificate2Collection
        // ====================================================================
        /// <summary>类型 <c>X509Certificate2Collection</c>：职责与用法见下列公开成员。</summary>
        class X509Certificate2Collection
        {
        public:
            /// <summary>提供 <c>X509Certificate2Collection</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            X509Certificate2Collection() = default;

            /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
            /// <param name="certificate">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Add(const X509Certificate2& certificate) { items.PushBack(certificate); }

            /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
            /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
            [[nodiscard]] SizeType Count() const noexcept { return items.Count(); }
            /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool IsEmpty() const noexcept { return items.IsEmpty(); }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="index">输入参数 <c>index</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] X509Certificate2& operator[](SizeType index) { return items[index]; }
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="index">输入参数 <c>index</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] const X509Certificate2& operator[](SizeType index) const { return items[index]; }

            /// <summary>按主体名查找</summary>
            /// <param name="subject">其类型与用途由方法签名决定。</param>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] X509Certificate2* FindBySubject(const String& subject)
            {
                for (SizeType i = 0; i < items.Count(); ++i)
                {
                    if (items[i].Subject().CompareTo(subject) == 0)
                    {
                        return &items[i];
                    }
                }
                return nullptr;
            }

            /// <summary>按指纹查找（大小写不敏感）</summary>
            /// <param name="thumbprint">其类型与用途由方法签名决定。</param>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] X509Certificate2* FindByThumbprint(const String& thumbprint)
            {
                for (SizeType i = 0; i < items.Count(); ++i)
                {
                    const String& candidate = items[i].Thumbprint();
                    if (candidate.Length() != thumbprint.Length())
                    {
                        continue;
                    }
                    bool equal = true;
                    for (SizeType c = 0; c < candidate.Length(); ++c)
                    {
                        char left = candidate[c];
                        char right = thumbprint[c];
                        if (left >= 'a' && left <= 'f') { left = static_cast<char>(left - 'a' + 'A'); }
                        if (right >= 'a' && right <= 'f') { right = static_cast<char>(right - 'a' + 'A'); }
                        if (left != right)
                        {
                            equal = false;
                            break;
                        }
                    }
                    if (equal)
                    {
                        return &items[i];
                    }
                }
                return nullptr;
            }

            /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Clear() { items.Clear(); }

        private:
            /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<X509Certificate2> items;
        };

    }  // namespace X509Certificates
}  // namespace ASL::Security::Cryptography
