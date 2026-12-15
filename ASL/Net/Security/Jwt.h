#pragma once

// ============================================================================
//  ASL/Net/Security/Jwt.h
//  JSON Web Token（JWS 紧凑序列化，RFC 7515 / 7519）
//
//    * JwtAlgorithm —— HS256 / HS512 / RS256 / PS256 / ES256
//    * JwtHeaderInfo / JwtClaimsView —— 头部与负载的解析视图
//    * JwtValidationOptions —— 过期 / 生效前 / 签发方 / 受众校验与钟差容忍
//    * Jwt —— 三类签名算法的 Encode 与 TryVerify：
//        EncodeHs   / TryVerifyHs    HMAC-SHA-256 / 512
//        EncodeRsa  / TryVerifyRsa   RS256（PKCS#1 v1.5）/ PS256（PSS）
//        EncodeEs   / TryVerifyEs    ES256（P-256，P1363 r||s）
//
//  绑定 ASL 自己的密码学模块：Hmac / Sha256 / Sha512 / Rsa / RsaPss /
//  Ecdsa（P-256）。签名恒定时间比较；验证使用"原始两段"作为签名输入，
//  避免再编码差异。时间校验默认容忍 ±30 秒钟差。
//  测试向量：jwt.io 默认 HS256 样例 + 自生成 RSA / EC 密钥往返。
// ============================================================================

#include "../../Cryptography/Ecdsa.h"
#include "../../Cryptography/Hash.h"
#include "../../Cryptography/Rsa.h"
#include "../../Cryptography/Sha384.h"
#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Serialization/Json.h"
#include "../../String.h"
#include "../../Buffers/Text/Base64Url.h"

#include <cstring>
#include <ctime>

namespace ASL::Net::Security
{
    /// <summary>JWS 签名算法。</summary>
    enum class JwtAlgorithm : UInt8
    {
        /// <summary>HMAC-SHA-256。</summary>
        Hs256,
        /// <summary>HMAC-SHA-384（需要 Cryptography::Sha384）。</summary>
        Hs384,
        /// <summary>HMAC-SHA-512。</summary>
        Hs512,
        /// <summary>RSASSA-PKCS1-v1_5 + SHA-256。</summary>
        Rs256,
        /// <summary>RSASSA-PSS + SHA-256。</summary>
        Ps256,
        /// <summary>ECDSA P-256（P1363 r||s）+ SHA-256。</summary>
        Es256
    };

    /// <summary>JwtAlgorithm 的 JOSE 名称。</summary>
    /// <param name="algorithm">算法。</param>
    /// <returns>"HS256" 等。</returns>
    [[nodiscard]] inline const char* JwtAlgorithmName(JwtAlgorithm algorithm) noexcept
    {
        switch (algorithm)
        {
        case JwtAlgorithm::Hs384:
            return "HS384";
        case JwtAlgorithm::Hs512:
            return "HS512";
        case JwtAlgorithm::Rs256:
            return "RS256";
        case JwtAlgorithm::Ps256:
            return "PS256";
        case JwtAlgorithm::Es256:
            return "ES256";
        case JwtAlgorithm::Hs256:
        default:
            return "HS256";
        }
    }

    /// <summary>从 JOSE 名称解析算法。</summary>
    /// <param name="name">名称（大小写敏感，规范要求精确匹配）。</param>
    /// <param name="algorithm">输出算法。</param>
    /// <returns>是否识别。</returns>
    [[nodiscard]] inline bool TryParseJwtAlgorithm(const StringView& name, JwtAlgorithm& algorithm)
    {
        if (name == "HS256") { algorithm = JwtAlgorithm::Hs256; return true; }
        if (name == "HS384") { algorithm = JwtAlgorithm::Hs384; return true; }
        if (name == "HS512") { algorithm = JwtAlgorithm::Hs512; return true; }
        if (name == "RS256") { algorithm = JwtAlgorithm::Rs256; return true; }
        if (name == "PS256") { algorithm = JwtAlgorithm::Ps256; return true; }
        if (name == "ES256") { algorithm = JwtAlgorithm::Es256; return true; }
        return false;
    }

    /// <summary>解码出的头部。</summary>
    struct JwtHeaderInfo
    {
        /// <summary>算法名称（JOSE "alg"）。</summary>
        String Algorithm;
        /// <summary>类型（"typ"，通常 "JWT"）。</summary>
        String Type;
        /// <summary>密钥标识（"kid"，可为空）。</summary>
        String KeyId;
    };

    /// <summary>解码出的标准声明 + 完整负载对象。</summary>
    struct JwtClaimsView
    {
        /// <summary>签发方（"iss"）。</summary>
        String Issuer;
        /// <summary>主题（"sub"）。</summary>
        String Subject;
        /// <summary>受众（"aud"，单值或数组的第一个值）。</summary>
        String Audience;
        /// <summary>JWT ID（"jti"）。</summary>
        String JwtId;
        /// <summary>过期时间（"exp"，Unix 秒；缺失为 0）。</summary>
        Int64 ExpiresAt = 0;
        /// <summary>生效时间（"nbf"；缺失为 0）。</summary>
        Int64 NotBefore = 0;
        /// <summary>签发时间（"iat"；缺失为 0）。</summary>
        Int64 IssuedAt = 0;
        /// <summary>完整负载 JSON 对象（含所有自定义声明）。</summary>
        Serialization::JsonValue Claims;
    };

    /// <summary>验证选项。</summary>
    struct JwtValidationOptions
    {
        /// <summary>期望签发方（空 = 不校验）。</summary>
        String Issuer;
        /// <summary>期望受众（空 = 不校验；负载 aud 为数组时任一匹配即通过）。</summary>
        String Audience;
        /// <summary>钟差容忍（秒）。</summary>
        Int64 ClockSkewSeconds = 30;
        /// <summary>是否校验 exp。</summary>
        bool ValidateExpiry = true;
        /// <summary>是否校验 nbf。</summary>
        bool ValidateNotBefore = true;
        /// <summary>当前 Unix 时间（秒）；0 表示用系统时间。</summary>
        Int64 CurrentUnixTime = 0;
    };

    // ========================================================================
    //  Jwt —— 编码与校验
    // ========================================================================
    /// <summary>类型 <c>Jwt</c>：职责与用法见下列公开成员。</summary>
    class Jwt final
    {
    public:
        /// <summary>禁用实例化，编解码与校验都是静态函数。</summary>
        Jwt() = delete;

        // ---- HMAC ----------------------------------------------------------

        /// <summary>用 HMAC 签发 JWT（HS256 / HS512）。</summary>
        /// <param name="claimsJson">负载 JSON 文本（对象）。</param>
        /// <param name="key">对称密钥。</param>
        /// <param name="keyLength">密钥字节数。</param>
        /// <param name="algorithm">HS256 或 HS512。</param>
        /// <param name="keyId">可选 kid。</param>
        /// <returns>紧凑 JWT 文本。</returns>
        [[nodiscard]] static String EncodeHs(const StringView& claimsJson,
                                             const Byte* key, SizeType keyLength,
                                             JwtAlgorithm algorithm = JwtAlgorithm::Hs256,
                                             const StringView& keyId = StringView())
        {
            const String header64 = EncodeHeader64(algorithm, keyId);
            const String payload64 = Buffers::Text::Base64Url::Encode(
                claimsJson.Data(), claimsJson.Length());
            const String signingInput = header64 + String(".") + payload64;

            Collections::List<Byte> signature = HmacSign(algorithm, key, keyLength,
                                                         signingInput.Data(),
                                                         signingInput.Length());
            const String signature64 = Buffers::Text::Base64Url::Encode(signature.Data(),
                                                                        signature.Count());
            return signingInput + String(".") + signature64;
        }

        /// <summary>验证 HMAC 签名的 JWT。</summary>
        /// <param name="token">紧凑 JWT 文本。</param>
        /// <param name="key">对称密钥。</param>
        /// <param name="keyLength">密钥字节数。</param>
        /// <param name="output">输出解析结果；失败时不修改。</param>
        /// <param name="options">验证选项。</param>
        /// <returns>签名与声明校验全部通过时 true。</returns>
        [[nodiscard]] static bool TryVerifyHs(const StringView& token,
                                              const Byte* key, SizeType keyLength,
                                              JwtClaimsView& output,
                                              const JwtValidationOptions& options = JwtValidationOptions())
        {
            String headerJson;
            String payloadJson;
            Collections::List<Byte> signature;
            if (!TryParse(token, headerJson, payloadJson, signature))
            {
                return false;
            }
            JwtAlgorithm algorithm = JwtAlgorithm::Hs256;
            if (!TryParseHeader(headerJson, algorithm))
            {
                return false;
            }
            if (algorithm != JwtAlgorithm::Hs256 && algorithm != JwtAlgorithm::Hs384 &&
                algorithm != JwtAlgorithm::Hs512)
            {
                return false;
            }
            // 重新计算签名并做恒定时间比较
            const SizeType dotPosition = token.IndexOf('.');
            const SizeType secondDot = token.SubView(dotPosition + 1).IndexOf('.');
            const String signingInput = String(token.SubView(0, dotPosition + 1 + secondDot));
            const Collections::List<Byte> expected =
                HmacSign(algorithm, key, keyLength, signingInput.Data(), signingInput.Length());
            if (expected.Count() != signature.Count() ||
                !ConstantTimeEquals(expected.Data(), signature.Data(), signature.Count()))
            {
                return false;
            }
            return TryBuildClaims(payloadJson, options, output);
        }

        // ---- RSA（RS256 / PS256） --------------------------------------------

        /// <summary>用 RSA 私钥签发 JWT（RS256 = PKCS#1 v1.5，PS256 = PSS）。</summary>
        /// <param name="claimsJson">负载 JSON 文本。</param>
        /// <param name="privateKey">RSA 私钥。</param>
        /// <param name="algorithm">Rs256 或 Ps256。</param>
        /// <param name="keyId">可选 kid。</param>
        /// <returns>紧凑 JWT 文本。</returns>
        [[nodiscard]] static String EncodeRsa(const StringView& claimsJson,
                                              const Cryptography::RsaPrivateKey& privateKey,
                                              JwtAlgorithm algorithm,
                                              const StringView& keyId = StringView())
        {
            const String header64 = EncodeHeader64(algorithm, keyId);
            const String payload64 = Buffers::Text::Base64Url::Encode(
                claimsJson.Data(), claimsJson.Length());
            const String signingInput = header64 + String(".") + payload64;

            const Collections::List<Byte> hash = Cryptography::Sha256::Compute(
                signingInput.Data(), signingInput.Length());
            Collections::List<Byte> signature = RsaSign(privateKey, algorithm,
                                                        hash.Data(), hash.Count());
            const String signature64 = Buffers::Text::Base64Url::Encode(signature.Data(),
                                                                        signature.Count());
            return signingInput + String(".") + signature64;
        }

        /// <summary>验证 RSA 签名的 JWT。</summary>
        /// <param name="token">紧凑 JWT 文本。</param>
        /// <param name="publicKey">RSA 公钥。</param>
        /// <param name="algorithm">期望算法（Rs256 / Ps256）。</param>
        /// <param name="output">输出解析结果。</param>
        /// <param name="options">验证选项。</param>
        /// <returns>全部通过时 true。</returns>
        [[nodiscard]] static bool TryVerifyRsa(const StringView& token,
                                               const Cryptography::RsaPublicKey& publicKey,
                                               JwtAlgorithm algorithm,
                                               JwtClaimsView& output,
                                               const JwtValidationOptions& options = JwtValidationOptions())
        {
            String headerJson;
            String payloadJson;
            Collections::List<Byte> signature;
            if (!TryParse(token, headerJson, payloadJson, signature))
            {
                return false;
            }
            JwtAlgorithm actualAlgorithm = JwtAlgorithm::Rs256;
            if (!TryParseHeader(headerJson, actualAlgorithm) || actualAlgorithm != algorithm)
            {
                return false;
            }
            if (algorithm != JwtAlgorithm::Rs256 && algorithm != JwtAlgorithm::Ps256)
            {
                return false;
            }
            const SizeType dotPosition = token.IndexOf('.');
            const SizeType secondDot = token.SubView(dotPosition + 1).IndexOf('.');
            const String signingInput = String(token.SubView(0, dotPosition + 1 + secondDot));
            const Collections::List<Byte> hash = Cryptography::Sha256::Compute(
                signingInput.Data(), signingInput.Length());
            if (!RsaVerify(publicKey, algorithm, hash.Data(), hash.Count(),
                           signature.Data(), signature.Count()))
            {
                return false;
            }
            return TryBuildClaims(payloadJson, options, output);
        }

        // ---- ECDSA（ES256） ---------------------------------------------------

        /// <summary>用 P-256 私钥签发 JWT（ES256，P1363 r||s）。</summary>
        /// <param name="claimsJson">负载 JSON 文本。</param>
        /// <param name="privateScalar">私钥标量 d。</param>
        /// <param name="keyId">可选 kid。</param>
        /// <returns>紧凑 JWT 文本。</returns>
        [[nodiscard]] static String EncodeEs(const StringView& claimsJson,
                                             const Mathematics::BigInt& privateScalar,
                                             const StringView& keyId = StringView())
        {
            const String header64 = EncodeHeader64(JwtAlgorithm::Es256, keyId);
            const String payload64 = Buffers::Text::Base64Url::Encode(
                claimsJson.Data(), claimsJson.Length());
            const String signingInput = header64 + String(".") + payload64;

            const Cryptography::Ecdsa signer = Cryptography::Ecdsa::FromPrivateKey(privateScalar);
            const Collections::List<Byte> hash = Cryptography::Sha256::Compute(
                signingInput.Data(), signingInput.Length());
            const Collections::List<Byte> signature =
                signer.SignHashP1363(hash.Data(), hash.Count());
            const String signature64 = Buffers::Text::Base64Url::Encode(signature.Data(),
                                                                        signature.Count());
            return signingInput + String(".") + signature64;
        }

        /// <summary>验证 ES256 签名的 JWT。</summary>
        /// <param name="token">紧凑 JWT 文本。</param>
        /// <param name="publicX">公钥点 X 坐标。</param>
        /// <param name="publicY">公钥点 Y 坐标。</param>
        /// <param name="output">输出解析结果。</param>
        /// <param name="options">验证选项。</param>
        /// <returns>全部通过时 true。</returns>
        [[nodiscard]] static bool TryVerifyEs(const StringView& token,
                                              const Mathematics::BigInt& publicX,
                                              const Mathematics::BigInt& publicY,
                                              JwtClaimsView& output,
                                              const JwtValidationOptions& options = JwtValidationOptions())
        {
            String headerJson;
            String payloadJson;
            Collections::List<Byte> signature;
            if (!TryParse(token, headerJson, payloadJson, signature))
            {
                return false;
            }
            JwtAlgorithm algorithm = JwtAlgorithm::Es256;
            if (!TryParseHeader(headerJson, algorithm) || algorithm != JwtAlgorithm::Es256)
            {
                return false;
            }
            if (signature.Count() != Cryptography::Ecdsa::SignatureSize)
            {
                return false;
            }
            const SizeType dotPosition = token.IndexOf('.');
            const SizeType secondDot = token.SubView(dotPosition + 1).IndexOf('.');
            const String signingInput = String(token.SubView(0, dotPosition + 1 + secondDot));
            const Collections::List<Byte> hash = Cryptography::Sha256::Compute(
                signingInput.Data(), signingInput.Length());
            const Cryptography::Ecdsa verifier = Cryptography::Ecdsa::FromPublicKey(publicX, publicY);
            if (!verifier.VerifyHashP1363(hash.Data(), hash.Count(),
                                          signature.Data(), signature.Count()))
            {
                return false;
            }
            return TryBuildClaims(payloadJson, options, output);
        }

        // ---- 低层工具 ---------------------------------------------------------

        /// <summary>把紧凑 JWT 拆段并 base64url 解码（不校验签名）。</summary>
        /// <param name="token">JWT 文本。</param>
        /// <param name="headerJson">输出头部 JSON。</param>
        /// <param name="payloadJson">输出负载 JSON。</param>
        /// <param name="signature">输出签名字节。</param>
        /// <returns>段数 / 解码 / JSON 合法时 true。</returns>
        [[nodiscard]] static bool TryParse(const StringView& token,
                                           String& headerJson, String& payloadJson,
                                           Collections::List<Byte>& signature)
        {
            const SizeType firstDot = token.IndexOf('.');
            if (firstDot == StringView::NPos || firstDot == 0)
            {
                return false;
            }
            const SizeType secondOffset = token.SubView(firstDot + 1).IndexOf('.');
            const SizeType secondDot = (secondOffset == StringView::NPos)
                                           ? StringView::NPos
                                           : (firstDot + 1 + secondOffset);
            if (secondDot == StringView::NPos || secondDot == firstDot + 1 ||
                secondDot + 1 >= token.Length())
            {
                return false;
            }
            if (token.SubView(secondDot + 1).IndexOf('.') != StringView::NPos)
            {
                return false;   // 紧凑序列化恰好三段
            }
            const String header64(token.SubView(0, firstDot));
            const String payload64(token.SubView(firstDot + 1, secondDot - firstDot - 1));
            const String signature64(token.SubView(secondDot + 1, token.Length() - secondDot - 1));

            Collections::List<Byte> headerBytes;
            Collections::List<Byte> payloadBytes;
            if (!Buffers::Text::Base64Url::TryDecode(header64, headerBytes) ||
                !Buffers::Text::Base64Url::TryDecode(payload64, payloadBytes) ||
                !Buffers::Text::Base64Url::TryDecode(signature64, signature))
            {
                return false;
            }
            headerJson = String(reinterpret_cast<const char*>(headerBytes.Data()),
                                headerBytes.Count());
            payloadJson = String(reinterpret_cast<const char*>(payloadBytes.Data()),
                                 payloadBytes.Count());
            return true;
        }

        /// <summary>把 header/payload JSON 组装成（未签名的）两段文本。</summary>
        /// <param name="headerJson">头部 JSON。</param>
        /// <param name="payloadJson">负载 JSON。</param>
        /// <returns>"header64.payload64"。</returns>
        [[nodiscard]] static String BuildSigningInput(const StringView& headerJson,
                                                      const StringView& payloadJson)
        {
            const String header64 = Buffers::Text::Base64Url::Encode(headerJson.Data(),
                                                                     headerJson.Length());
            const String payload64 = Buffers::Text::Base64Url::Encode(payloadJson.Data(),
                                                                      payloadJson.Length());
            return header64 + String(".") + payload64;
        }

    private:
        /// <summary>构造 base64url 的头部段 {"alg":...,"typ":"JWT"[,"kid":...]}。</summary>
        /// <param name="algorithm">算法。</param>
        /// <param name="keyId">密钥标识（空则不写 kid）。</param>
        /// <returns>base64url 编码的头部。</returns>
        [[nodiscard]] static String EncodeHeader64(JwtAlgorithm algorithm, const StringView& keyId)
        {
            String headerJson("{\"alg\":\"");
            headerJson.Append(JwtAlgorithmName(algorithm));
            headerJson.Append("\",\"typ\":\"JWT\"");
            if (!keyId.IsEmpty())
            {
                headerJson.Append(",\"kid\":\"");
                headerJson.Append(keyId);
                headerJson.Append("\"");
            }
            headerJson.Append("}");
            return Buffers::Text::Base64Url::Encode(headerJson.Data(), headerJson.Length());
        }

        /// <summary>HMAC 签名（HS256 / HS512）。</summary>
        /// <param name="algorithm">算法。</param>
        /// <param name="key">密钥。</param>
        /// <param name="keyLength">密钥字节数。</param>
        /// <param name="data">签名输入。</param>
        /// <param name="dataLength">签名输入字节数。</param>
        /// <returns>HMAC 摘要。</returns>
        [[nodiscard]] static Collections::List<Byte> HmacSign(JwtAlgorithm algorithm,
                                                              const Byte* key, SizeType keyLength,
                                                              const void* data, SizeType dataLength)
        {
            if (algorithm == JwtAlgorithm::Hs512)
            {
                return Cryptography::Hmac<Cryptography::Sha512>::Compute(key, keyLength,
                                                                         data, dataLength);
            }
            if (algorithm == JwtAlgorithm::Hs384)
            {
                return Cryptography::Hmac<Cryptography::Sha384>::Compute(key, keyLength,
                                                                         data, dataLength);
            }
            return Cryptography::Hmac<Cryptography::Sha256>::Compute(key, keyLength,
                                                                     data, dataLength);
        }

        /// <summary>RSA 签名（RS256 = PKCS#1 v1.5；PS256 = PSS，盐长 32 字节）。</summary>
        /// <param name="privateKey">私钥。</param>
        /// <param name="algorithm">算法。</param>
        /// <param name="hash">SHA-256 摘要。</param>
        /// <param name="hashLength">摘要字节数（32）。</param>
        /// <returns>签名（模长字节）。</returns>
        [[nodiscard]] static Collections::List<Byte> RsaSign(
            const Cryptography::RsaPrivateKey& privateKey, JwtAlgorithm algorithm,
            const Byte* hash, SizeType hashLength)
        {
            if (algorithm == JwtAlgorithm::Ps256)
            {
                Byte salt[32];
                Cryptography::SystemRandom::FillBytes(salt, sizeof(salt));
                return Cryptography::RsaPss::SignHash(privateKey, hash, hashLength,
                                                      salt, sizeof(salt));
            }
            // EMSA-PKCS1-v1_5：00 01 FF..FF 00 || DigestInfo || H
            static const Byte sha256DigestInfo[] = {
                0x30, 0x31, 0x30, 0x0D, 0x06, 0x09, 0x60, 0x86,
                0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05,
                0x00, 0x04, 0x20
            };
            const SizeType modulusBytes = privateKey.ModulusSize();
            const SizeType tLength = sizeof(sha256DigestInfo) + hashLength;
            Collections::List<Byte> encoded;
            if (modulusBytes < tLength + 11)
            {
                return encoded;
            }
            encoded.Resize(modulusBytes, static_cast<Byte>(0));
            encoded[0] = 0x00;
            encoded[1] = 0x01;
            const SizeType paddingLength = modulusBytes - tLength - 3;
            for (SizeType index = 0; index < paddingLength; ++index)
            {
                encoded[2 + index] = 0xFF;
            }
            encoded[2 + paddingLength] = 0x00;
            std::memcpy(encoded.Data() + 3 + paddingLength, sha256DigestInfo,
                        sizeof(sha256DigestInfo));
            std::memcpy(encoded.Data() + 3 + paddingLength + sizeof(sha256DigestInfo),
                        hash, hashLength);

            const Mathematics::BigInt message =
                Cryptography::RsaPrimitives::BytesToInteger(encoded.Data(), encoded.Count());
            const Mathematics::BigInt signedValue = privateKey.DecryptInteger(message);
            Collections::List<Byte> signature;
            signature.Resize(modulusBytes, static_cast<Byte>(0));
            Cryptography::RsaPrimitives::IntegerToBytes(signedValue, signature.Data(),
                                                        signature.Count());
            return signature;
        }

        /// <summary>RSA 验签。</summary>
        /// <param name="publicKey">公钥。</param>
        /// <param name="algorithm">算法。</param>
        /// <param name="hash">摘要。</param>
        /// <param name="hashLength">摘要长度。</param>
        /// <param name="signature">签名字节。</param>
        /// <param name="signatureLength">签名长度。</param>
        /// <returns>是否有效。</returns>
        [[nodiscard]] static bool RsaVerify(const Cryptography::RsaPublicKey& publicKey,
                                            JwtAlgorithm algorithm,
                                            const Byte* hash, SizeType hashLength,
                                            const Byte* signature, SizeType signatureLength)
        {
            if (algorithm == JwtAlgorithm::Ps256)
            {
                return Cryptography::RsaPss::VerifyHash(publicKey, hash, hashLength,
                                                        signature, signatureLength, 32);
            }
            static const Byte sha256DigestInfo[] = {
                0x30, 0x31, 0x30, 0x0D, 0x06, 0x09, 0x60, 0x86,
                0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05,
                0x00, 0x04, 0x20
            };
            const SizeType modulusBytes = publicKey.ModulusSize();
            if (signatureLength != modulusBytes || modulusBytes == 0)
            {
                return false;
            }
            const Mathematics::BigInt value =
                Cryptography::RsaPrimitives::BytesToInteger(signature, signatureLength);
            if (value >= publicKey.Modulus)
            {
                return false;
            }
            const Mathematics::BigInt recovered = publicKey.EncryptInteger(value);
            Collections::List<Byte> encoded;
            encoded.Resize(modulusBytes, static_cast<Byte>(0));
            Cryptography::RsaPrimitives::IntegerToBytes(recovered, encoded.Data(), encoded.Count());

            // 比较完整 EM。
            // 与 RsaSign 对称：模数至少要容下 DigestInfo + 摘要 + 11 字节 PKCS#1 填充，
            // 否则 paddingLength 会在 size_t 上下溢，导致 encoded 越界读。
            const SizeType tLength = sizeof(sha256DigestInfo) + hashLength;
            if (modulusBytes < tLength + 11)
            {
                return false;
            }
            const SizeType paddingLength = modulusBytes - tLength - 3;
            if (encoded[0] != 0x00 || encoded[1] != 0x01 ||
                encoded[2 + paddingLength] != 0x00)
            {
                return false;
            }
            for (SizeType index = 0; index < paddingLength; ++index)
            {
                if (encoded[2 + index] != 0xFF)
                {
                    return false;
                }
            }
            Byte difference = 0;
            for (SizeType index = 0; index < sizeof(sha256DigestInfo); ++index)
            {
                difference = static_cast<Byte>(difference |
                                               (encoded[3 + paddingLength + index] ^
                                                sha256DigestInfo[index]));
            }
            for (SizeType index = 0; index < hashLength; ++index)
            {
                difference = static_cast<Byte>(difference |
                                               (encoded[3 + paddingLength +
                                                        sizeof(sha256DigestInfo) + index] ^
                                                hash[index]));
            }
            return difference == 0;
        }

        /// <summary>解析头部 JSON 并核对 alg。</summary>
        /// <param name="headerJson">头部 JSON。</param>
        /// <param name="algorithm">输出算法。</param>
        /// <returns>头部合法且 alg 受支持时 true。</returns>
        [[nodiscard]] static bool TryParseHeader(const StringView& headerJson,
                                                 JwtAlgorithm& algorithm)
        {
            Serialization::JsonValue header;
            if (!Serialization::JsonValue::TryParse(String(headerJson), header) ||
                !header.IsObject())
            {
                return false;
            }
            const Serialization::JsonValue algValue = header.Get("alg");
            if (!algValue.IsString())
            {
                return false;
            }
            if (!TryParseJwtAlgorithm(algValue.AsString(), algorithm))
            {
                return false;   // none / 未知算法直接拒绝
            }
            return true;
        }

        /// <summary>解析负载并做声明校验（exp / nbf / iss / aud）。</summary>
        /// <param name="payloadJson">负载 JSON。</param>
        /// <param name="options">验证选项。</param>
        /// <param name="output">输出声明视图。</param>
        /// <returns>全部通过时 true。</returns>
        [[nodiscard]] static bool TryBuildClaims(const StringView& payloadJson,
                                                 const JwtValidationOptions& options,
                                                 JwtClaimsView& output)
        {
            Serialization::JsonValue claims;
            if (!Serialization::JsonValue::TryParse(String(payloadJson), claims) ||
                !claims.IsObject())
            {
                return false;
            }
            JwtClaimsView view;
            view.Claims = claims;
            const Serialization::JsonValue iss = claims.Get("iss");
            if (iss.IsString())
            {
                view.Issuer = iss.AsString();
            }
            const Serialization::JsonValue sub = claims.Get("sub");
            if (sub.IsString())
            {
                view.Subject = sub.AsString();
            }
            const Serialization::JsonValue aud = claims.Get("aud");
            if (aud.IsString())
            {
                view.Audience = aud.AsString();
            }
            else if (aud.IsArray() && aud.Count() > 0 && aud[0].IsString())
            {
                view.Audience = aud[0].AsString();
            }
            const Serialization::JsonValue jti = claims.Get("jti");
            if (jti.IsString())
            {
                view.JwtId = jti.AsString();
            }
            const Serialization::JsonValue exp = claims.Get("exp");
            if (exp.IsNumber())
            {
                view.ExpiresAt = exp.AsInteger();
            }
            const Serialization::JsonValue nbf = claims.Get("nbf");
            if (nbf.IsNumber())
            {
                view.NotBefore = nbf.AsInteger();
            }
            const Serialization::JsonValue iat = claims.Get("iat");
            if (iat.IsNumber())
            {
                view.IssuedAt = iat.AsInteger();
            }

            // 声明校验
            const Int64 now = options.CurrentUnixTime != 0
                                  ? options.CurrentUnixTime
                                  : static_cast<Int64>(std::time(nullptr));
            if (options.ValidateExpiry && view.ExpiresAt != 0 &&
                now > view.ExpiresAt + options.ClockSkewSeconds)
            {
                return false;
            }
            if (options.ValidateNotBefore && view.NotBefore != 0 &&
                now < view.NotBefore - options.ClockSkewSeconds)
            {
                return false;
            }
            if (!options.Issuer.IsEmpty() && view.Issuer != options.Issuer)
            {
                return false;
            }
            if (!options.Audience.IsEmpty())
            {
                bool audienceMatched = view.Audience == options.Audience;
                if (!audienceMatched && aud.IsArray())
                {
                    for (SizeType index = 0; index < aud.Count(); ++index)
                    {
                        if (aud[index].IsString() && aud[index].AsString() == options.Audience)
                        {
                            audienceMatched = true;
                            break;
                        }
                    }
                }
                if (!audienceMatched)
                {
                    return false;
                }
                // 命中数组元素时把受众视图更新为命中的那个值
                view.Audience = options.Audience;
            }
            output = std::move(view);
            return true;
        }

        /// <summary>恒定时间字节比较。</summary>
        /// <param name="left">左侧。</param>
        /// <param name="right">右侧。</param>
        /// <param name="length">比较长度。</param>
        /// <returns>是否相等。</returns>
        [[nodiscard]] static bool ConstantTimeEquals(const Byte* left, const Byte* right,
                                                     SizeType length) noexcept
        {
            unsigned char difference = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                difference = static_cast<unsigned char>(difference | (left[index] ^ right[index]));
            }
            return difference == 0;
        }
    };
}  // namespace ASL::Net::Security
