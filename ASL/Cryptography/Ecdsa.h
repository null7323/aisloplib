#pragma once

// ============================================================================
//  ASL/Cryptography/Ecdsa.h
//  ECDSA over NIST P-256（FIPS 186-4 / SEC1）
//
//  为什么先做 P-256
//  --------------------------------------------------------------------------
//  它是 .NET 的 ECDsa 默认曲线，也是 TLS 里 ecdsa_secp256r1_sha256 用的曲线。
//  补齐它之后，本库才可能验证“只发 ECDSA 证书”的服务器（Wikipedia、Google
//  这类站点），否则 TLS 只能连 RSA 证书的站。
//
//  实现
//  --------------------------------------------------------------------------
//  * 曲线运算用 Jacobian 坐标（避免每次点加都做模逆）：
//      - 倍点用 a = -3 的专用公式
//      - 点加用标准 Jacobian 公式
//      - 标量乘用二进制 double-and-add
//  * 签名为 DER 编码的 SEQUENCE { r INTEGER, s INTEGER }（.NET 的默认格式），
//    另提供 P1363 定长 r||s 形式（TLS / JOSE 用得多）。
//  * 摘要按 FIPS 186-4 截断：只取左侧与 n 等长的位。
//
//  安全边界（重要）
//  --------------------------------------------------------------------------
//  * 标量乘是**非常数时间**的（二进制展开 + 分支），且随机数 k 直接来自
//    SystemRandom。用于签名时存在侧信道风险，与 OpenSSL 的常量时间实现
//    不在一个安全等级上——适合兼容性场景，不适合高价值签名。
//  * 只支持 P-256（其他曲线需要各自的参数与优化，不做泛化）。
//  * 不做点压缩格式的解析（0x02/0x03），只接受 0x04 || X || Y。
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
    /// <summary>曲线上的一个点（仿射坐标；Infinity 为无穷远点）</summary>
    struct EcPoint
    {
        /// <summary>保存 <c>X</c> 的状态；类型与取值范围见声明。</summary>
        Mathematics::BigInt X;
        /// <summary>保存 <c>Y</c> 的状态；类型与取值范围见声明。</summary>
        Mathematics::BigInt Y;
        /// <summary>保存 <c>Infinity</c> 的状态；类型与取值范围见声明。</summary>
        bool Infinity = true;

        /// <summary>提供 <c>EcPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        EcPoint() = default;

        /// <summary>提供 <c>EcPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        EcPoint(Mathematics::BigInt x, Mathematics::BigInt y)
            : X(std::move(x))
            , Y(std::move(y))
            , Infinity(false)
        {}

        /// <summary>判断 <c>IsInfinity</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsInfinity() const noexcept { return Infinity; }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const EcPoint& other) const
        {
            if (Infinity || other.Infinity)
            {
                return Infinity == other.Infinity;
            }
            return X == other.X && Y == other.Y;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const EcPoint& other) const { return !(*this == other); }
    };

    /// <summary>ECDSA 参数（对应 .NET 的 ECParameters 的常用子集）</summary>
    struct EcdsaParameters
    {
        /// <summary>保存 <c>CurveName</c> 的状态；类型与取值范围见声明。</summary>
        String CurveName = String("P-256");

        Mathematics::BigInt P;    // 域素数
        /// <summary>字段 <c>a</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt A;    // 曲线系数 a
        /// <summary>字段 <c>b</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt B;    // 曲线系数 b
        Mathematics::BigInt N;    // 基点阶
        /// <summary>字段 <c>X</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt Gx;   // 基点 X
        /// <summary>字段 <c>Y</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt Gy;   // 基点 Y

        /// <summary>字段 <c>X</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt Qx;   // 公钥点 X
        /// <summary>字段 <c>Y</c>：保存所属类型的状态。</summary>
        Mathematics::BigInt Qy;   // 公钥点 Y
        Mathematics::BigInt D;    // 私钥（导出公钥时为空）
    };

    /// <summary>类型 <c>Ecdsa</c>：职责与用法见下列公开成员。</summary>
    class Ecdsa
    {
    public:
        /// <summary>字段 <c>CoordinateSize</c>：保存所属类型的状态。</summary>
        static constexpr SizeType CoordinateSize = 32;   // P-256 的坐标字节数
        /// <summary>字段 <c>SignatureSize</c>：保存所属类型的状态。</summary>
        static constexpr SizeType SignatureSize = 64;    // P1363: r || s

    private:
        // ---- Jacobian 坐标下的点 -------------------------------------------
        /// <summary>类型 <c>Jacobian</c>：职责与用法见下列公开成员。</summary>
        struct Jacobian
        {
            /// <summary>保存 <c>X</c> 的状态；类型与取值范围见声明。</summary>
            Mathematics::BigInt X;
            /// <summary>保存 <c>Y</c> 的状态；类型与取值范围见声明。</summary>
            Mathematics::BigInt Y;
            /// <summary>保存 <c>Z</c> 的状态；类型与取值范围见声明。</summary>
            Mathematics::BigInt Z;
            /// <summary>保存 <c>Infinity</c> 的状态；类型与取值范围见声明。</summary>
            bool Infinity = true;
        };

        /// <summary>保存 <c>parameters</c> 的状态；类型与取值范围见声明。</summary>
        EcdsaParameters parameters;
        /// <summary>保存 <c>hasPrivateKey</c> 的状态；类型与取值范围见声明。</summary>
        bool hasPrivateKey = false;

        /// <summary>
        /// 仅用公钥构造时记录该点是否在曲线上。默认 true，保证私钥路径不受影响；
        /// 不可信公钥若为离曲线点，验签必须直接失败（invalid-curve 攻击）。
        /// </summary>
        bool publicKeyValid = true;

        // ---- 曲线参数 ------------------------------------------------------
        /// <summary>提供 <c>P256Parameters</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const EcdsaParameters& P256Parameters()
        {
            static const EcdsaParameters curve = []() {
                EcdsaParameters value;
                value.CurveName = String("P-256");
                value.P = Mathematics::BigInt(
                    "115792089210356248762697446949407573530086143415290314195533631308867097853951");
                value.A = Mathematics::BigInt(
                    "115792089210356248762697446949407573530086143415290314195533631308867097853948");
                value.B = Mathematics::BigInt(
                    "41058363725152142129326129780047268409114441015993725554835256314039467401291");
                value.N = Mathematics::BigInt(
                    "115792089210356248762697446949407573529996955224135760342422259061068512044369");
                value.Gx = Mathematics::BigInt(
                    "48439561293906451759052585252797914202762949526041747995844080717082404635286");
                value.Gy = Mathematics::BigInt(
                    "36134250956749795798585127919587881956611106672985015071877198253568414405109");
                return value;
            }();
            return curve;
        }

        // ---- 域运算 --------------------------------------------------------
        /// <summary>提供 <c>ModP</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt ModP(const Mathematics::BigInt& value) const
        {
            Mathematics::BigInt result = value.Modulo(parameters.P);
            if (result.Sign() < 0)
            {
                result = result + parameters.P;
            }
            return result;
        }

        /// <summary>提供 <c>ModN</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt ModN(const Mathematics::BigInt& value) const
        {
            Mathematics::BigInt result = value.Modulo(parameters.N);
            if (result.Sign() < 0)
            {
                result = result + parameters.N;
            }
            return result;
        }

        [[nodiscard]] Mathematics::BigInt MulMod(const Mathematics::BigInt& left,
                                                 const Mathematics::BigInt& right) const
        {
            return ModP(left * right);
        }

        /// <summary>提供 <c>SqrMod</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt SqrMod(const Mathematics::BigInt& value) const
        {
            return ModP(value * value);
        }

        /// <summary>
        /// 点是否落在当前曲线上：坐标在 [0, p)、非无穷，且 y² ≡ x³ + ax + b (mod p)。
        ///
        /// ECDH 必须先验对方公钥：不校验的话，攻击者送一个不在曲线上的点就能
        /// 借"结果是否有效"一点点问出私钥（invalid curve attack）。
        /// </summary>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsOnCurvePoint(const EcPoint& point) const
        {
            if (point.IsInfinity())
            {
                return false;
            }
            if (point.X.Sign() < 0 || point.Y.Sign() < 0)
            {
                return false;
            }
            if (point.X >= parameters.P || point.Y >= parameters.P)
            {
                return false;
            }
            const Mathematics::BigInt left = SqrMod(point.Y);
            const Mathematics::BigInt right =
                ModP(MulMod(point.X, point.X) * point.X + parameters.A * point.X + parameters.B);
            return left == right;
        }

        /// <summary>提供 <c>InverseModP</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt InverseModP(const Mathematics::BigInt& value) const
        {
            Mathematics::BigInt inverse;
            if (!Mathematics::BigInt::TryModularInverse(value, parameters.P, inverse))
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("ECDSA: no inverse modulo p."));
            }
            inverse = inverse.Modulo(parameters.P);
            if (inverse.Sign() < 0)
            {
                inverse = inverse + parameters.P;
            }
            return inverse;
        }

        // ---- 点运算 --------------------------------------------------------
        /// <summary>提供 <c>ToJacobian</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Jacobian ToJacobian(const EcPoint& point) const
        {
            Jacobian result;
            if (point.IsInfinity())
            {
                result.Infinity = true;
                result.Z = Mathematics::BigInt(0);
                return result;
            }
            result.X = point.X;
            result.Y = point.Y;
            result.Z = Mathematics::BigInt(1);
            result.Infinity = false;
            return result;
        }

        /// <summary>提供 <c>ToAffine</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] EcPoint ToAffine(const Jacobian& point) const
        {
            if (point.Infinity || point.Z.IsZero())
            {
                return EcPoint();
            }
            const Mathematics::BigInt zInv = InverseModP(point.Z);
            const Mathematics::BigInt zInv2 = SqrMod(zInv);
            const Mathematics::BigInt zInv3 = MulMod(zInv2, zInv);
            return EcPoint(MulMod(point.X, zInv2), MulMod(point.Y, zInv3));
        }

        /// <summary>倍点（a = -3 的专用公式，少两次模乘）</summary>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Jacobian Double(const Jacobian& point) const
        {
            Jacobian result;
            if (point.Infinity || point.Y.IsZero())
            {
                result.Infinity = true;
                result.Z = Mathematics::BigInt(0);
                return result;
            }

            const Mathematics::BigInt z2 = SqrMod(point.Z);
            // M = 3 * (X - Z²) * (X + Z²)   （因为 a = -3）
            const Mathematics::BigInt delta = ModP(point.X - z2);
            const Mathematics::BigInt sum = ModP(point.X + z2);
            const Mathematics::BigInt m = ModP(Mathematics::BigInt(3) * MulMod(delta, sum));

            const Mathematics::BigInt y2 = SqrMod(point.Y);
            const Mathematics::BigInt s = ModP(Mathematics::BigInt(4) * MulMod(point.X, y2));

            const Mathematics::BigInt x3 = ModP(SqrMod(m) - Mathematics::BigInt(2) * s);
            const Mathematics::BigInt y4 = SqrMod(y2);
            const Mathematics::BigInt y3 =
                ModP(m * ModP(s - x3) - Mathematics::BigInt(8) * y4);
            const Mathematics::BigInt z3 = ModP(Mathematics::BigInt(2) * MulMod(point.Y, point.Z));

            result.X = x3;
            result.Y = y3;
            result.Z = z3;
            result.Infinity = false;
            return result;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Jacobian Add(const Jacobian& left, const Jacobian& right) const
        {
            if (left.Infinity)
            {
                return right;
            }
            if (right.Infinity)
            {
                return left;
            }

            const Mathematics::BigInt z1z1 = SqrMod(left.Z);
            const Mathematics::BigInt z2z2 = SqrMod(right.Z);
            const Mathematics::BigInt u1 = MulMod(left.X, z2z2);
            const Mathematics::BigInt u2 = MulMod(right.X, z1z1);
            const Mathematics::BigInt s1 = MulMod(left.Y, MulMod(z2z2, right.Z));
            const Mathematics::BigInt s2 = MulMod(right.Y, MulMod(z1z1, left.Z));

            if (u1 == u2)
            {
                if (s1 != s2)
                {
                    Jacobian result;
                    result.Infinity = true;
                    result.Z = Mathematics::BigInt(0);
                    return result;
                }
                return Double(left);   // 同一个点：退化为倍点
            }

            const Mathematics::BigInt h = ModP(u2 - u1);
            const Mathematics::BigInt r = ModP(s2 - s1);
            const Mathematics::BigInt h2 = SqrMod(h);
            const Mathematics::BigInt h3 = MulMod(h2, h);

            const Mathematics::BigInt x3 = ModP(SqrMod(r) - h3 - Mathematics::BigInt(2) * MulMod(u1, h2));
            const Mathematics::BigInt y3 =
                ModP(r * ModP(MulMod(u1, h2) - x3) - MulMod(s1, h3));
            const Mathematics::BigInt z3 = MulMod(MulMod(left.Z, right.Z), h);

            Jacobian result;
            result.X = x3;
            result.Y = y3;
            result.Z = z3;
            result.Infinity = false;
            return result;
        }

        /// <summary>k * point（二进制 double-and-add；非常数时间，见文件头的安全边界）</summary>
        [[nodiscard]] EcPoint ScalarMultiply(const Mathematics::BigInt& scalar,
                                             const EcPoint& point) const
        {
            Jacobian accumulator;
            accumulator.Infinity = true;
            accumulator.Z = Mathematics::BigInt(0);

            Jacobian base = ToJacobian(point);
            const SizeType bits = static_cast<SizeType>(scalar.BitLength());
            for (SizeType i = bits; i > 0; --i)
            {
                accumulator = Double(accumulator);
                if (scalar.GetBit(i - 1))
                {
                    accumulator = Add(accumulator, base);
                }
            }
            return ToAffine(accumulator);
        }

        /// <summary>提供 <c>BasePoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] EcPoint BasePoint() const
        {
            return EcPoint(parameters.Gx, parameters.Gy);
        }

        /// <summary>提供 <c>PublicPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] EcPoint PublicPoint() const
        {
            return EcPoint(parameters.Qx, parameters.Qy);
        }

        // ---- 摘要处理 ------------------------------------------------------
        /// <summary>FIPS 186-4 §6.4：只取摘要最左侧 min(bitlen(n), bitlen(hash)) 位</summary>
        /// <param name="hash">其类型与用途由方法签名决定。</param>
        /// <param name="hashLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt HashToInteger(const Byte* hash, SizeType hashLength) const
        {
            const SizeType qBits = static_cast<SizeType>(parameters.N.BitLength());
            const SizeType takeBytes = (qBits + 7) / 8;
            const SizeType useBytes = hashLength < takeBytes ? hashLength : takeBytes;

            Mathematics::BigInt value;
            for (SizeType i = 0; i < useBytes; ++i)
            {
                value = (value << 8) + Mathematics::BigInt(static_cast<UInt32>(hash[i]));
            }
            // 如果摘要比 q 长，右移对齐最左侧
            const SizeType valueBits = useBytes * 8;
            if (valueBits > qBits)
            {
                value = value >> (valueBits - qBits);
            }
            return value;
        }

        /// <summary>生成 [1, n-1] 的随机标量</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Mathematics::BigInt RandomScalar() const
        {
            Byte buffer[64] = {};
            const SizeType bytes = (static_cast<SizeType>(parameters.N.BitLength()) + 7) / 8;
            for (;;)
            {
                SystemRandom::FillBytes(buffer, bytes);
                Mathematics::BigInt candidate;
                for (SizeType i = 0; i < bytes; ++i)
                {
                    candidate = (candidate << 8) + Mathematics::BigInt(static_cast<UInt32>(buffer[i]));
                }
                candidate = ModN(candidate);
                if (!candidate.IsZero())
                {
                    return candidate;
                }
            }
        }

        /// <summary>从输入构造或解析出 <c>FromParametersPoint</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static EcPoint FromParametersPoint(const EcdsaParameters& source)
        {
            if (source.Qx.IsZero() && source.Qy.IsZero())
            {
                return EcPoint();
            }
            return EcPoint(source.Qx, source.Qy);
        }

    public:
        /// <summary>提供 <c>Ecdsa</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Ecdsa() = default;

        /// <summary>提供 <c>Ecdsa</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Ecdsa(const EcdsaParameters& source)
        {
            ImportParameters(source);
        }

        // ---- 密钥 ----------------------------------------------------------

        /// <summary>生成一对 P-256 密钥</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Ecdsa CreateP256()
        {
            Ecdsa result;
            result.parameters = P256Parameters();
            result.hasPrivateKey = true;
            result.parameters.D = result.RandomScalar();

            const EcPoint publicPoint = result.ScalarMultiply(result.parameters.D, result.BasePoint());
            result.parameters.Qx = publicPoint.X;
            result.parameters.Qy = publicPoint.Y;
            return result;
        }

        /// <summary>曲线参数（供调用方填充自定义参数；只读副本）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static EcdsaParameters P256CurveParameters()
        {
            return P256Parameters();
        }

        /// <summary>当前引擎使用的曲线参数（只读引用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const EcdsaParameters& Parameters() const noexcept
        {
            return parameters;
        }

        /// <summary>
        /// P-256 上的标量乘 k·point。
        ///
        /// 不需要先构造带密钥的引擎；ECDH 之类的场景直接用它。
        /// **非常数时间**（double-and-add），见文件头的安全边界说明。
        /// </summary>
        /// <param name="scalar">其类型与用途由方法签名决定。</param>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static EcPoint MultiplyP256(const Mathematics::BigInt& scalar, const EcPoint& point)
        {
            Ecdsa engine;
            engine.parameters = P256Parameters();
            return engine.ScalarMultiply(scalar, point);
        }

        /// <summary>点是否落在 P-256 上（ECDH 校验对方公钥用）</summary>
        /// <param name="point">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool IsPointOnCurveP256(const EcPoint& point)
        {
            Ecdsa engine;
            engine.parameters = P256Parameters();
            return engine.IsOnCurvePoint(point);
        }

        /// <summary>用私钥 d 构造（公钥由 d·G 算出）</summary>
        /// <param name="d">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Ecdsa FromPrivateKey(const Mathematics::BigInt& d)
        {
            Ecdsa result;
            result.parameters = P256Parameters();
            result.parameters.D = d;
            result.hasPrivateKey = true;
            const EcPoint publicPoint = result.ScalarMultiply(d, result.BasePoint());
            result.parameters.Qx = publicPoint.X;
            result.parameters.Qy = publicPoint.Y;
            return result;
        }

        /// <summary>只用公钥构造（验证签名用）</summary>
        [[nodiscard]] static Ecdsa FromPublicKey(const Mathematics::BigInt& qx,
                                                 const Mathematics::BigInt& qy)
        {
            Ecdsa result;
            result.parameters = P256Parameters();
            result.parameters.Qx = qx;
            result.parameters.Qy = qy;
            result.hasPrivateKey = false;
            // 不可信输入：先验证点确实落在 P-256 上，否则后续验签一律失败。
            result.publicKeyValid = result.IsOnCurvePoint(EcPoint(qx, qy));
            return result;
        }

        /// <summary>提供 <c>ImportParameters</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ImportParameters(const EcdsaParameters& source)
        {
            if (source.N.IsZero() || source.P.IsZero())
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(String("ECDSA: curve parameters are required."));
            }
            parameters = source;
            hasPrivateKey = !source.D.IsZero();
            // 外部参数同样不可信：有私钥时由 d 生成的 Q 必然合法；否则校验 Q。
            publicKeyValid = hasPrivateKey ||
                ((!source.Qx.IsZero() || !source.Qy.IsZero()) && IsOnCurve(source.Qx, source.Qy));
        }

        /// <summary>提供 <c>ExportParameters</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="includePrivateKey">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] EcdsaParameters ExportParameters(bool includePrivateKey) const
        {
            EcdsaParameters result = parameters;
            if (!includePrivateKey)
            {
                result.D = Mathematics::BigInt();
            }
            return result;
        }

        /// <summary>判断当前对象是否具有 <c>HasPrivateKey</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasPrivateKey() const noexcept { return hasPrivateKey; }

        /// <summary>公钥点 X 坐标（由私钥生成时非零）。</summary>
        /// <returns>X 坐标。</returns>
        [[nodiscard]] const Mathematics::BigInt& PublicX() const noexcept { return parameters.Qx; }

        /// <summary>公钥点 Y 坐标（由私钥生成时非零）。</summary>
        /// <returns>Y 坐标。</returns>
        [[nodiscard]] const Mathematics::BigInt& PublicY() const noexcept { return parameters.Qy; }

        /// <summary>
        /// 仅用公钥构造时，该公钥是否通过了曲线归属校验。私钥构造恒为 true。
        /// X509 等调用方可据此在验签前拒绝不可信的离曲线点。
        /// </summary>
        /// <returns>公钥有效返回 true。</returns>
        [[nodiscard]] bool HasValidPublicKey() const noexcept { return publicKeyValid; }

        /// <summary>提供 <c>CurveName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& CurveName() const noexcept { return parameters.CurveName; }

        // ---- 签名 / 验证 ---------------------------------------------------

        /// <summary>对摘要签名，返回 DER 编码的 SEQUENCE{r,s}（.NET 的默认格式）</summary>
        /// <param name="hash">其类型与用途由方法签名决定。</param>
        /// <param name="hashLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> SignHash(const Byte* hash, SizeType hashLength) const
        {
            Mathematics::BigInt r;
            Mathematics::BigInt s;
            if (!TrySignHash(hash, hashLength, r, s))
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("ECDSA: signing failed."));
            }

            Asn1::DerWriter writer;
            writer.WriteSequence([&r, &s](Asn1::DerWriter& sequence) {
                sequence.WriteInteger(r);
                sequence.WriteInteger(s);
            });
            return writer.Encode();
        }

        /// <summary>P1363 定长格式：r(32) || s(32)，TLS / JOSE 用这个</summary>
        /// <param name="hash">其类型与用途由方法签名决定。</param>
        /// <param name="hashLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> SignHashP1363(const Byte* hash, SizeType hashLength) const
        {
            Mathematics::BigInt r;
            Mathematics::BigInt s;
            if (!TrySignHash(hash, hashLength, r, s))
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("ECDSA: signing failed."));
            }

            Collections::List<Byte> signature;
            signature.Resize(SignatureSize, static_cast<Byte>(0));
            WriteFixed(r, signature.Data());
            WriteFixed(s, signature.Data() + CoordinateSize);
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
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("ECDSA: private key is missing."));
            }

            const Mathematics::BigInt z = HashToInteger(hash, hashLength);
            for (Int32 attempt = 0; attempt < 64; ++attempt)
            {
                const Mathematics::BigInt k = RandomScalar();
                const EcPoint point = ScalarMultiply(k, BasePoint());
                if (point.IsInfinity())
                {
                    continue;
                }
                const Mathematics::BigInt candidateR = ModN(point.X);
                if (candidateR.IsZero())
                {
                    continue;
                }

                Mathematics::BigInt kInverse;
                if (!Mathematics::BigInt::TryModularInverse(k, parameters.N, kInverse))
                {
                    continue;
                }
                kInverse = kInverse.Modulo(parameters.N);
                if (kInverse.Sign() < 0)
                {
                    kInverse = kInverse + parameters.N;
                }

                const Mathematics::BigInt candidateS =
                    (kInverse * ModN(z + candidateR * parameters.D)).Modulo(parameters.N);
                if (candidateS.IsZero())
                {
                    continue;
                }

                r = candidateR;
                s = candidateS.Sign() < 0 ? candidateS + parameters.N : candidateS;
                return true;
            }
            return false;
        }

        /// <summary>验证 DER 签名</summary>
        [[nodiscard]] bool VerifyHash(const Byte* hash, SizeType hashLength, const Byte* signature,
                                      SizeType signatureLength) const
        {
            // 不可信 DER：缺元素必须返回 false 而不是抛异常；多余元素属于
            // 非规范编码（签名可锻），同样拒绝。
            try
            {
                Asn1::DerReader reader(signature, signatureLength);
                if (!reader.HasData())
                {
                    return false;
                }
                Asn1::DerReader sequence = reader.ReadSequence();
                if (!sequence.HasData())
                {
                    return false;
                }
                const Mathematics::BigInt r = sequence.ReadInteger();
                if (!sequence.HasData())
                {
                    return false;
                }
                const Mathematics::BigInt s = sequence.ReadInteger();
                if (sequence.HasData() || reader.HasData())
                {
                    return false;
                }
                return VerifyHash(hash, hashLength, r, s);
            }
            catch (...)
            {
                return false;
            }
        }

        /// <summary>验证 P1363 定长签名</summary>
        [[nodiscard]] bool VerifyHashP1363(const Byte* hash, SizeType hashLength, const Byte* signature,
                                           SizeType signatureLength) const
        {
            if (signatureLength != SignatureSize)
            {
                return false;
            }
            Mathematics::BigInt r = ReadFixed(signature);
            Mathematics::BigInt s = ReadFixed(signature + CoordinateSize);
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
            // 离曲线公钥会让 Jacobian 点运算退化，必须在这里一票否决。
            if (!publicKeyValid)
            {
                return false;
            }
            if (r.IsZero() || s.IsZero())
            {
                return false;
            }
            if (r >= parameters.N || s >= parameters.N)
            {
                return false;
            }

            const Mathematics::BigInt z = HashToInteger(hash, hashLength);

            Mathematics::BigInt w;
            if (!Mathematics::BigInt::TryModularInverse(s, parameters.N, w))
            {
                return false;
            }
            w = w.Modulo(parameters.N);
            if (w.Sign() < 0)
            {
                w = w + parameters.N;
            }

            const Mathematics::BigInt u1 = ModN(z * w);
            const Mathematics::BigInt u2 = ModN(r * w);

            const EcPoint left = ScalarMultiply(u1, BasePoint());
            const EcPoint right = ScalarMultiply(u2, PublicPoint());

            const EcPoint sum = ToAffine(Add(ToJacobian(left), ToJacobian(right)));
            if (sum.IsInfinity())
            {
                return false;
            }
            const Mathematics::BigInt v = ModN(sum.X);
            return v == r;
        }

        // ---- 坐标编解码 ----------------------------------------------------

        /// <summary>大端定长写坐标（32 字节）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteFixed(const Mathematics::BigInt& value, Byte* output) noexcept
        {
            std::memset(output, 0, CoordinateSize);
            Mathematics::BigInt remaining = value;
            for (SizeType i = CoordinateSize; i > 0; --i)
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
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Mathematics::BigInt ReadFixed(const Byte* data, SizeType length = CoordinateSize)
        {
            Mathematics::BigInt value;
            for (SizeType i = 0; i < length; ++i)
            {
                value = (value << 8) + Mathematics::BigInt(static_cast<UInt32>(data[i]));
            }
            return value;
        }

        /// <summary>导出未压缩点：0x04 || X(32) || Y(32)</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ExportPublicPoint() const
        {
            Collections::List<Byte> encoded;
            encoded.Resize(65, static_cast<Byte>(0));
            encoded[0] = 0x04;
            WriteFixed(parameters.Qx, encoded.Data() + 1);
            WriteFixed(parameters.Qy, encoded.Data() + 1 + CoordinateSize);
            return encoded;
        }

        /// <summary>导入未压缩点（只接受 0x04 前缀）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool TryImportPublicPoint(const Byte* data, SizeType length)
        {
            if (data == nullptr || length != 65 || data[0] != 0x04)
            {
                return false;
            }
            const Mathematics::BigInt x = ReadFixed(data + 1);
            const Mathematics::BigInt y = ReadFixed(data + 1 + CoordinateSize);
            if (!IsOnCurve(x, y))
            {
                return false;
            }
            parameters.Qx = x;
            parameters.Qy = y;
            // 导入前已用 IsOnCurve 校验；同步公钥有效标志，否则验签会被
            // FromPublicKey(0,0) 留下的 false 一票否决（第 83 轮回归 bug）。
            publicKeyValid = true;
            return true;
        }

        /// <summary>点是否在曲线上：y² == x³ + ax + b (mod p)</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsOnCurve(const Mathematics::BigInt& x, const Mathematics::BigInt& y) const
        {
            if (x.Sign() < 0 || y.Sign() < 0 || x >= parameters.P || y >= parameters.P)
            {
                return false;
            }
            const Mathematics::BigInt left = SqrMod(y);
            const Mathematics::BigInt right =
                ModP(SqrMod(x) * x + parameters.A * x + parameters.B);
            return left == right;
        }
    };
}  // namespace ASL::Cryptography
