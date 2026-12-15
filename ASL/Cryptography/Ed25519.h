#pragma once

// ============================================================================
//  ASL/Cryptography/Ed25519.h
//  Ed25519 签名（RFC 8032 / EdDSA over edwards25519）
//
//    * PublicKeyFromSeed —— 种子 → 32 字节公钥
//    * Sign              —— 种子 + 消息 → 64 字节签名 (R || S)
//    * Verify            —— 公钥 + 消息 + 签名校验（含 S < L 检查）
//
//  实现基于 BigInt 的扩展扭爱德华兹坐标（a = -1）点运算：
//  Add / Double / 标量乘（MSB 双倍加）。为清晰起见未做窗口优化，
//  性能足以覆盖测试与工具场景；高频部署可叠加批量验证或固化表。
//  测试向量：RFC 8032 第 7.3 节（TEST 1 / 2 / 3 / 1023-octet）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Mathematics/BigInt.h"
#include "Hash.h"
#include "Rsa.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>Ed25519（RFC 8032）。</summary>
    class Ed25519 final
    {
    public:
        /// <summary>种子 / 公钥 / 签名字节数。</summary>
        static constexpr SizeType KeySize = 32;
        /// <summary>签名字节数（R || S）。</summary>
        static constexpr SizeType SignatureSize = 64;

        /// <summary>扩展坐标点（X/Y/Z/T，全部 mod P）。</summary>
        struct Point
        {
            /// <summary>X。</summary>
            Mathematics::BigInt X;
            /// <summary>Y。</summary>
            Mathematics::BigInt Y;
            /// <summary>Z。</summary>
            Mathematics::BigInt Z;
            /// <summary>T = XY/Z。</summary>
            Mathematics::BigInt T;
        };


    public:
        // ---- 域参数（公开为工具函数；一般用户无需直接使用） -------------------

        /// <summary>域素数 P = 2^255 - 19。</summary>
        /// <returns>P。</returns>
        [[nodiscard]] static const Mathematics::BigInt& FieldPrime()
        {
            static const Mathematics::BigInt p = HexToBigInt(
                "7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffed");
            return p;
        }

        /// <summary>群阶 L = 2^252 + 27742317777372353535851937790883648493。</summary>
        /// <returns>L。</returns>
        [[nodiscard]] static const Mathematics::BigInt& GroupOrder()
        {
            static const Mathematics::BigInt l = HexToBigInt(
                "1000000000000000000000000000000014def9dea2f79cd65812631a5cf5d3ed");
            return l;
        }

        /// <summary>曲线常数 d = -121665/121666 mod P。</summary>
        /// <returns>d。</returns>
        [[nodiscard]] static const Mathematics::BigInt& CurveD()
        {
            static const Mathematics::BigInt d = ModP(HexToBigInt(
                "52036cee2b6ffe738cc740797779e89800700a4d4141d8ab75eb4dca135978a3"));
            return d;
        }

        /// <summary>基点 B 的编码 y（其公钥编码就是标准基点）。</summary>
        /// <returns>基点。</returns>
        [[nodiscard]] static Point BasePoint()
        {
            // 标准基点：y = 4/5 mod P，x 为偶平方根
            Point point;
            point.X = HexToBigInt(
                "216936d3cd6e53fec0a4e231fdd6dc5c692cc7609525a7b2c9562d608f25d51a");
            point.Y = HexToBigInt(
                "6666666666666666666666666666666666666666666666666666666666666658");
            point.Z = Mathematics::BigInt(static_cast<UInt32>(1));
            point.T = point.X.Multiply(point.Y).Modulo(FieldPrime());
            return point;
        }

        /// <summary>十六进制 → BigInt（大端）。</summary>
        /// <param name="hex">十六进制文本。</param>
        /// <returns>整数。</returns>
        [[nodiscard]] static Mathematics::BigInt HexToBigInt(const char* hex)
        {
            const SizeType length = std::strlen(hex);
            Collections::List<Byte> bytes;
            bytes.Resize(length / 2);
            const auto nibble = [](char c) -> int {
                if (c >= '0' && c <= '9') { return c - '0'; }
                if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
                if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
                return 0;
            };
            for (SizeType index = 0; index < bytes.Count(); ++index)
            {
                bytes[index] = static_cast<Byte>((nibble(hex[index * 2]) << 4) |
                                                 nibble(hex[index * 2 + 1]));
            }
            return RsaPrimitives::BytesToInteger(bytes.Data(), bytes.Count());
        }

        /// <summary>非负模 P。</summary>
        /// <param name="value">任意整数。</param>
        /// <returns>[0, P) 内的值。</returns>
        [[nodiscard]] static Mathematics::BigInt ModP(const Mathematics::BigInt& value)
        {
            Mathematics::BigInt result = value.Modulo(FieldPrime());
            if (result.Sign() < 0)
            {
                result = result + FieldPrime();
            }
            return result;
        }

        /// <summary>非负模 L。</summary>
        /// <param name="value">任意整数。</param>
        /// <returns>[0, L) 内的值。</returns>
        [[nodiscard]] static Mathematics::BigInt ModL(const Mathematics::BigInt& value)
        {
            Mathematics::BigInt result = value.Modulo(GroupOrder());
            if (result.Sign() < 0)
            {
                result = result + GroupOrder();
            }
            return result;
        }

        /// <summary>小端字节 → BigInt。</summary>
        /// <param name="bytes">小端字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>整数。</returns>
        [[nodiscard]] static Mathematics::BigInt FromLittleEndian(const Byte* bytes, SizeType length)
        {
            Collections::List<Byte> reversed;
            reversed.Resize(length);
            for (SizeType index = 0; index < length; ++index)
            {
                reversed[index] = bytes[length - 1 - index];
            }
            return RsaPrimitives::BytesToInteger(reversed.Data(), length);
        }

        /// <summary>BigInt → 定长小端字节。</summary>
        /// <param name="value">整数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="length">目标字节数。</param>
        static void ToLittleEndian(const Mathematics::BigInt& value, Byte* output, SizeType length)
        {
            Collections::List<Byte> bigEndian;
            bigEndian.Resize(length);
            RsaPrimitives::IntegerToBytes(value, bigEndian.Data(), length);
            for (SizeType index = 0; index < length; ++index)
            {
                output[index] = bigEndian[length - 1 - index];
            }
        }

        /// <summary>点加法（ twisted Edwards a=-1，加法与倍点统一公式）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>和点。</returns>
        [[nodiscard]] static Point PointAdd(const Point& left, const Point& right)
        {
            const Mathematics::BigInt p = FieldPrime();
            const Mathematics::BigInt twoD = CurveD().Multiply(
                Mathematics::BigInt(static_cast<UInt32>(2))).Modulo(p);

            const Mathematics::BigInt a =
                ModP(left.Y.Subtract(left.X).Multiply(
                    ModP(right.Y.Subtract(right.X))));
            const Mathematics::BigInt b =
                ModP(left.Y.Add(left.X).Multiply(
                    ModP(right.Y.Add(right.X))));
            const Mathematics::BigInt c =
                ModP(left.T.Multiply(twoD).Multiply(right.T));
            const Mathematics::BigInt d =
                ModP(left.Z.Multiply(Mathematics::BigInt(static_cast<UInt32>(2)))
                     .Multiply(right.Z));

            const Mathematics::BigInt e = ModP(b.Subtract(a));
            const Mathematics::BigInt f = ModP(d.Subtract(c));
            const Mathematics::BigInt g = ModP(d.Add(c));
            const Mathematics::BigInt h = ModP(b.Add(a));

            Point result;
            result.X = ModP(e.Multiply(f));
            result.Y = ModP(g.Multiply(h));
            result.T = ModP(e.Multiply(h));
            result.Z = ModP(f.Multiply(g));
            return result;
        }

        /// <summary>标量乘（MSB 双倍加；结果不约化到仿射）。</summary>
        /// <param name="scalar">标量。</param>
        /// <param name="base">基点。</param>
        /// <returns>scalar * base。</returns>
        [[nodiscard]] static Point ScalarMultiply(const Mathematics::BigInt& scalar,
                                                  const Point& base)
        {
            Point result;
            result.X = Mathematics::BigInt(static_cast<UInt32>(0));
            result.Y = Mathematics::BigInt(static_cast<UInt32>(1));
            result.Z = Mathematics::BigInt(static_cast<UInt32>(1));
            result.T = Mathematics::BigInt(static_cast<UInt32>(0));
            const SizeType bits = scalar.BitLength();
            for (SizeType index = bits; index > 0; --index)
            {
                result = PointAdd(result, result);
                const SizeType bit = index - 1;
                if (!(scalar >> bit).Modulo(
                        Mathematics::BigInt(static_cast<UInt32>(2))).IsZero())
                {
                    result = PointAdd(result, base);
                }
            }
            return result;
        }

        /// <summary>点编码：y 的小端 32 字节，最高字节最高位 = x 的奇偶。</summary>
        /// <param name="point">点。</param>
        /// <returns>32 字节编码。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodePoint(const Point& point)
        {
            // 仿射坐标：y = Y * Z^-1 mod P；x = X * Z^-1 mod P
            const Mathematics::BigInt p = FieldPrime();
            const Mathematics::BigInt zInverse =
                Mathematics::BigInt::ModPower(point.Z, p.Subtract(
                    Mathematics::BigInt(static_cast<UInt32>(2))), p);
            const Mathematics::BigInt affineY = ModP(point.Y.Multiply(zInverse));
            const Mathematics::BigInt affineX = ModP(point.X.Multiply(zInverse));

            Collections::List<Byte> encoded;
            encoded.Resize(32);
            ToLittleEndian(affineY, encoded.Data(), 32);
            if (!affineX.Modulo(Mathematics::BigInt(static_cast<UInt32>(2))).IsZero())
            {
                encoded[31] = static_cast<Byte>(encoded[31] | 0x80u);
            }
            return encoded;
        }

        /// <summary>点解码（RFC 8032 5.1.3）。</summary>
        /// <param name="encoded">32 字节编码。</param>
        /// <param name="point">输出点。</param>
        /// <returns>格式非法 / 点不在曲线上时 false。</returns>
        [[nodiscard]] static bool TryDecodePoint(const Byte* encoded, Point& point)
        {
            const Mathematics::BigInt p = FieldPrime();
            // y = 编码位 0..254（小端），符号 = 最高字节的最高位
            Byte yBytes[32];
            std::memcpy(yBytes, encoded, 32);
            const bool xIsOddSigned = (yBytes[31] & 0x80u) != 0u;
            yBytes[31] = static_cast<Byte>(yBytes[31] & 0x7Fu);
            const Mathematics::BigInt y = FromLittleEndian(yBytes, 32);
            if (y >= p)
            {
                return false;
            }
            // x² = (y² - 1) / (d·y² + 1)；按 RFC 8032 5.1.3 的恢复公式
            const Mathematics::BigInt d = CurveD();
            const Mathematics::BigInt one = Mathematics::BigInt(static_cast<UInt32>(1));
            const Mathematics::BigInt u = ModP(y.Multiply(y).Subtract(one));
            const Mathematics::BigInt v = ModP(d.Multiply(y).Multiply(y).Add(one));
            // x = (u·v³)·(u·v⁷)^((P-5)/8) mod P
            const Mathematics::BigInt exponent =
                (p.Subtract(Mathematics::BigInt(static_cast<UInt32>(5))))
                    .Divide(Mathematics::BigInt(static_cast<UInt32>(8)));
            const Mathematics::BigInt v3 = ModP(v.Multiply(v).Multiply(v));
            const Mathematics::BigInt v7 = ModP(v3.Multiply(v3).Multiply(v));   // v^7
            const Mathematics::BigInt uv7 = ModP(u.Multiply(v7));
            Mathematics::BigInt x = ModP(u.Multiply(v3).Multiply(
                Mathematics::BigInt::ModPower(uv7, exponent, p)));
            // 校验 v·x² == ±u：== u 直接用；== -u 翻转 x；其余解码失败
            const Mathematics::BigInt vxx = ModP(v.Multiply(x).Multiply(x));
            if (vxx == u)
            {
                // 正确平方根
            }
            else if (ModP(vxx.Negate()) == u)
            {
                // RFC 8032 5.1.3：乘以 sqrt(-1) = 2^((P-1)/4)
                const Mathematics::BigInt sqrtMinusOne = Mathematics::BigInt::ModPower(
                    Mathematics::BigInt(static_cast<UInt32>(2)),
                    (p.Subtract(one)).Divide(Mathematics::BigInt(static_cast<UInt32>(4))), p);
                x = ModP(x.Multiply(sqrtMinusOne));
            }
            else
            {
                return false;
            }
            // 奇偶校正：编码位要求 x 为奇时取奇解，为偶时取偶解
            const bool xIsOddNow =
                !x.Modulo(Mathematics::BigInt(static_cast<UInt32>(2))).IsZero();
            if (xIsOddNow != xIsOddSigned)
            {
                x = ModP(x.Negate());
            }
            point.X = x;
            point.Y = y;
            point.Z = one;
            point.T = ModP(x.Multiply(y));
            return true;
        }

        /// <summary>标量裁剪（clamp）：a = clamp(SHA512(seed)[0..31])。</summary>
        /// <param name="hash">SHA512(seed) 的前 32 字节。</param>
        /// <param name="scalar">输出裁剪后的标量（小端语义）。</param>
        static void ClampScalar(const Byte hash[32], Mathematics::BigInt& scalar)
        {
            Byte a[32];
            std::memcpy(a, hash, 32);
            a[0] = static_cast<Byte>(a[0] & 0xF8u);
            a[31] = static_cast<Byte>(a[31] & 0x7Fu);
            a[31] = static_cast<Byte>(a[31] | 0x40u);
            scalar = FromLittleEndian(a, 32);
        }

        /// <summary>点相等（投影坐标交叉相等）。</summary>
        /// <param name="left">左点。</param>
        /// <param name="right">右点。</param>
        /// <returns>相等时 true。</returns>
        [[nodiscard]] static bool PointsEqual(const Point& left, const Point& right)
        {
            const Mathematics::BigInt p = FieldPrime();
            const Mathematics::BigInt leftXz = ModP(left.X.Multiply(right.Z));
            const Mathematics::BigInt rightXz = ModP(right.X.Multiply(left.Z));
            const Mathematics::BigInt leftYz = ModP(left.Y.Multiply(right.Z));
            const Mathematics::BigInt rightYz = ModP(right.Y.Multiply(left.Z));
            return leftXz == rightXz && leftYz == rightYz;
        }

    public:
        /// <summary>禁用实例化，签名与验签都是静态函数。</summary>
        Ed25519() = delete;

        /// <summary>由种子计算公钥。</summary>
        /// <param name="seed">32 字节种子。</param>
        /// <returns>32 字节公钥。</returns>
        [[nodiscard]] static Collections::List<Byte> PublicKeyFromSeed(const Byte seed[32])
        {
            const Collections::List<Byte> hash = Sha512::Compute(seed, 32);
            Mathematics::BigInt scalar;
            ClampScalar(hash.Data(), scalar);
            const Point publicPoint = ScalarMultiply(scalar, BasePoint());
            return EncodePoint(publicPoint);
        }

        /// <summary>签名。</summary>
        /// <param name="seed">32 字节种子。</param>
        /// <param name="message">消息起点。</param>
        /// <param name="messageLength">消息字节数。</param>
        /// <returns>64 字节签名（R || S）。</returns>
        [[nodiscard]] static Collections::List<Byte> Sign(const Byte seed[32],
                                                          const void* message,
                                                          SizeType messageLength)
        {
            const Collections::List<Byte> hash = Sha512::Compute(seed, 32);
            Mathematics::BigInt scalar;
            ClampScalar(hash.Data(), scalar);

            // A = a·B
            const Point base = BasePoint();
            const Point publicPoint = ScalarMultiply(scalar, base);
            Collections::List<Byte> publicKey = EncodePoint(publicPoint);

            // r = H(prefix || M) mod L
            Sha512 rHash;
            rHash.Update(hash.Data() + 32, 32);
            rHash.Update(message, messageLength);
            Byte rDigest[64];
            rHash.Final(rDigest);
            const Mathematics::BigInt r = ModL(FromLittleEndian(rDigest, 64));

            // R = r·B
            const Point rPoint = ScalarMultiply(r, base);
            Collections::List<Byte> rEncoded = EncodePoint(rPoint);

            // k = H(R || A || M) mod L
            Sha512 kHash;
            kHash.Update(rEncoded.Data(), 32);
            kHash.Update(publicKey.Data(), 32);
            kHash.Update(message, messageLength);
            Byte kDigest[64];
            kHash.Final(kDigest);
            const Mathematics::BigInt k = ModL(FromLittleEndian(kDigest, 64));

            // S = (r + k·a) mod L
            const Mathematics::BigInt s = ModL(r.Add(k.Multiply(scalar)));

            Collections::List<Byte> signature;
            signature.Resize(SignatureSize);
            for (SizeType index = 0; index < 32; ++index)
            {
                signature[index] = rEncoded[index];
            }
            ToLittleEndian(s, signature.Data() + 32, 32);
            return signature;
        }

        /// <summary>验签。</summary>
        /// <param name="publicKey">32 字节公钥。</param>
        /// <param name="message">消息起点。</param>
        /// <param name="messageLength">消息字节数。</param>
        /// <param name="signature">64 字节签名。</param>
        /// <returns>有效时 true。</returns>
        [[nodiscard]] static bool Verify(const Byte publicKey[32],
                                         const void* message, SizeType messageLength,
                                         const Byte signature[SignatureSize])
        {
            Point publicPoint;
            if (!TryDecodePoint(publicKey, publicPoint))
            {
                return false;
            }
            Point rPoint;
            if (!TryDecodePoint(signature, rPoint))
            {
                return false;
            }
            // S 必须小于群阶
            const Mathematics::BigInt s = FromLittleEndian(signature + 32, 32);
            if (s >= GroupOrder())
            {
                return false;
            }
            // k = H(R || A || M) mod L
            Sha512 kHash;
            kHash.Update(signature, 32);
            kHash.Update(publicKey, 32);
            kHash.Update(message, messageLength);
            Byte kDigest[64];
            kHash.Final(kDigest);
            const Mathematics::BigInt k = ModL(FromLittleEndian(kDigest, 64));
            // 校验 S·B == R + k·A
            const Point left = ScalarMultiply(s, BasePoint());
            const Point kA = ScalarMultiply(k, publicPoint);
            const Point right = PointAdd(rPoint, kA);
            return PointsEqual(left, right);
        }
    };
}  // namespace ASL::Cryptography
