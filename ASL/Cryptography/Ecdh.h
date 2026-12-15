#pragma once

// ============================================================================
//  ASL/Cryptography/Ecdh.h
//  ECDH 密钥协商（对应 .NET 的 ECDiffieHellman）
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Security.Cryptography.ECDiffieHellman.Create(ECCurve.NamedCurves.nistP256)
//                                       → EcdhP256::GenerateKeyPair()
//    ECDiffieHellman.DeriveRawSecretAgreement(...)
//                                       → EcdhP256::TryDeriveSecret(...)
//    ECDiffieHellman.DeriveKeyFromHash(...)
//                                       → EcdhP256::TryDeriveKey(...)（HKDF-SHA256）
//
//  算法
//  --------------------------------------------------------------------------
//  双方各有一对 (d, Q = d·G)，交换 Q 之后计算 S = d_A·Q_B = d_B·Q_A，
//  取 S 的 x 坐标定长 32 字节作为共享秘密（ANSI X9.63 / RFC 6090 的写法，
//  与 .NET 的 DeriveRawSecretAgreement 一致）。想要对称密钥就再过一遍 HKDF。
//
//  安全边界
//  --------------------------------------------------------------------------
//  * 曲线运算复用 Ecdsa 里那套 Jacobian 坐标的 double-and-add，**不是常数时间**，
//    只适合离线 / 非侧信道敏感的场景（与 Ecdsa.h 里写明的边界一致）；
//  * 对方公钥**必须校验**：TryDeriveSecret 内部会做"点在曲线上 + 坐标在域内"的检查，
//    否则攻击者可以用不在曲线上的点做 invalid curve attack；
//  * 共享秘密不要直接当密钥用——先过 HKDF（TryDeriveKey 就是干这个的）。
// ============================================================================

#include "../Core/Types.h"
#include "../Mathematics/BigInt.h"
#include "Curves.h"
#include "Ecdsa.h"

#include <utility>

namespace ASL::Cryptography
{
    /// <summary>一对 ECDH 密钥</summary>
    struct EcdhKeyPair
    {
        Mathematics::BigInt PrivateKey;   ///< 私钥标量 d ∈ [1, n-1]
        /// <summary>字段 <c>Q</c>：保存所属类型的状态。</summary>
        EcPoint PublicPoint;              ///< 公钥 Q = d·G

        /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return !PrivateKey.IsZero() && !PublicPoint.IsInfinity();
        }
    };

    // ========================================================================
    //  EcdhP256
    // ========================================================================
    /// <summary>类型 <c>EcdhP256</c>：职责与用法见下列公开成员。</summary>
    class EcdhP256
    {
    public:
        /// <summary>共享秘密（x 坐标）的字节数</summary>
        static constexpr SizeType SecretSize = 32;

        /// <summary>未压缩公钥去掉 0x04 前缀后的长度（x || y，各 32 字节）</summary>
        static constexpr SizeType PublicKeySize = 64;

        // --------------------------------------------------------------------
        //  密钥
        // --------------------------------------------------------------------
        /// <summary>构造并返回 <c>GenerateKeyPair</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static EcdhKeyPair GenerateKeyPair()
        {
            Ecdsa engine = Ecdsa::CreateP256();
            EcdhKeyPair pair;
            pair.PrivateKey = engine.Parameters().D;
            pair.PublicPoint = EcPoint(engine.Parameters().Qx, engine.Parameters().Qy);
            return pair;
        }

        /// <summary>由私钥恢复密钥对（公钥重新算出来）</summary>
        /// <param name="privateKey">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static EcdhKeyPair FromPrivateKey(const Mathematics::BigInt& privateKey)
        {
            EcdhKeyPair pair;
            if (!IsValidPrivateKey(privateKey))
            {
                return pair;
            }
            pair.PrivateKey = privateKey;
            pair.PublicPoint = Ecdsa::MultiplyP256(privateKey, BasePoint());
            return pair;
        }

        /// <summary>判断 <c>IsValidPrivateKey</c> 描述的条件是否成立。</summary>
        /// <param name="privateKey">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsValidPrivateKey(const Mathematics::BigInt& privateKey)
        {
            if (privateKey.Sign() <= 0)
            {
                return false;
            }
            return privateKey < CurveOrder();
        }

        /// <summary>
        /// 点是否可用于 ECDH：在曲线上、非无穷、非基点阶的小子群（P-256 的阶是素数，
        /// 因此在曲线上的非无穷点天然就在大群里）
        /// </summary>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsValidPublicPoint(const EcPoint& point)
        {
            return Ecdsa::IsPointOnCurveP256(point);
        }

        // --------------------------------------------------------------------
        //  协商
        // --------------------------------------------------------------------

        /// <summary>
        /// 计算共享秘密（S 的 x 坐标，32 字节大端）。
        /// 对方公钥非法 / 私钥越界 / 结果为无穷远点时返回 false。
        /// </summary>
        static bool TryDeriveSecret(const Mathematics::BigInt& privateKey, const EcPoint& peerPublic,
                                    Byte* output, SizeType outputSize)
        {
            if (output == nullptr || outputSize < SecretSize)
            {
                return false;
            }
            if (!IsValidPrivateKey(privateKey) || !IsValidPublicPoint(peerPublic))
            {
                return false;
            }

            const EcPoint shared = Ecdsa::MultiplyP256(privateKey, peerPublic);
            if (shared.IsInfinity())
            {
                return false;
            }

            // 定长大端导出 x 坐标
            const Mathematics::BigInt& x = shared.X;
            for (SizeType byteIndex = 0; byteIndex < SecretSize; ++byteIndex)
            {
                Byte value = 0;
                for (SizeType bit = 0; bit < 8; ++bit)
                {
                    if (x.GetBit(byteIndex * 8 + bit))
                    {
                        value |= static_cast<Byte>(1u << bit);
                    }
                }
                output[SecretSize - 1 - byteIndex] = value;
            }
            return true;
        }

        /// <summary>
        /// 协商并直接用 HKDF-SHA256 派生出 outputSize 字节密钥。
        /// info 是上下文标签（例如 "handshake key"），可为空。
        /// </summary>
        static bool TryDeriveKey(const Mathematics::BigInt& privateKey, const EcPoint& peerPublic,
                                 const Byte* info, SizeType infoSize, Byte* output, SizeType outputSize)
        {
            if (output == nullptr || outputSize == 0)
            {
                return false;
            }
            Byte secret[SecretSize] = {};
            if (!TryDeriveSecret(privateKey, peerPublic, secret, sizeof(secret)))
            {
                return false;
            }

            // 空盐（RFC 5869 允许：等价于 HashLen 个 0 字节）
            const Collections::List<Byte> prk = HkdfSha256::Extract(nullptr, 0, secret, sizeof(secret));
            const Collections::List<Byte> okm = HkdfSha256::Expand(prk.Data(), prk.Count(), info, infoSize,
                                                                  outputSize);
            if (okm.Count() != outputSize)
            {
                return false;
            }
            for (SizeType i = 0; i < outputSize; ++i)
            {
                output[i] = okm[i];
            }
            return true;
        }

        // --------------------------------------------------------------------
        //  公钥的字节表示（x || y；导入时允许带 0x04 前缀）
        // --------------------------------------------------------------------
        /// <summary>尝试完成 <c>TryExportPublicKey</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="publicPoint">其类型与用途由方法签名决定。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="outputSize">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        static bool TryExportPublicKey(const EcPoint& publicPoint, Byte* output, SizeType outputSize)
        {
            if (output == nullptr || outputSize < PublicKeySize)
            {
                return false;
            }
            if (publicPoint.IsInfinity())
            {
                return false;
            }
            return ExportCoordinate(publicPoint.X, output) && ExportCoordinate(publicPoint.Y, output + 32);
        }

        /// <summary>尝试完成 <c>TryImportPublicKey</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        static bool TryImportPublicKey(const Byte* data, SizeType count, EcPoint& point)
        {
            if (data == nullptr)
            {
                return false;
            }
            // 允许 0x04 || X || Y 或裸的 X || Y
            if (count == PublicKeySize + 1 && data[0] == 0x04)
            {
                ++data;
                --count;
            }
            if (count != PublicKeySize)
            {
                return false;
            }

            const Mathematics::BigInt x = ImportCoordinate(data);
            const Mathematics::BigInt y = ImportCoordinate(data + 32);
            point = EcPoint(x, y);
            return IsValidPublicPoint(point);
        }

    private:
        /// <summary>P-256 参数的进程内单例（Ecdsa::P256CurveParameters 返回的是副本）</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static const EcdsaParameters& P256()
        {
            static const EcdsaParameters parameters = Ecdsa::P256CurveParameters();
            return parameters;
        }

        /// <summary>提供 <c>BasePoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const EcPoint& BasePoint()
        {
            static const EcPoint point = BuildBasePoint();
            return point;
        }

        /// <summary>构造并返回 <c>BuildBasePoint</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static EcPoint BuildBasePoint()
        {
            const EcdsaParameters& parameters = P256();
            return EcPoint(parameters.Gx, parameters.Gy);
        }

        /// <summary>提供 <c>CurveOrder</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const Mathematics::BigInt& CurveOrder()
        {
            return P256().N;
        }

        /// <summary>提供 <c>ExportCoordinate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool ExportCoordinate(const Mathematics::BigInt& value, Byte* output)
        {
            for (SizeType byteIndex = 0; byteIndex < 32; ++byteIndex)
            {
                Byte byte = 0;
                for (SizeType bit = 0; bit < 8; ++bit)
                {
                    if (value.GetBit(byteIndex * 8 + bit))
                    {
                        byte |= static_cast<Byte>(1u << bit);
                    }
                }
                output[31 - byteIndex] = byte;
            }
            return true;
        }

        /// <summary>提供 <c>ImportCoordinate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Mathematics::BigInt ImportCoordinate(const Byte* data)
        {
            Mathematics::BigInt value;
            for (SizeType i = 0; i < 32; ++i)
            {
                value = (value << 8) + Mathematics::BigInt(static_cast<UInt32>(data[i]));
            }
            return value;
        }
    };
}  // namespace ASL::Cryptography
