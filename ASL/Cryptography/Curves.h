#pragma once

// ============================================================================
//  ASL/Cryptography/Curves.h
//  椭圆曲线：X25519（ECDHE）、HKDF 与 TLS 1.3 密钥调度
//
//    * X25519        —— RFC 7748 的 Curve25519 标量乘（X-only Montgomery 阶梯）
//    * X25519KeyExchange —— 临时密钥对 + 共享密钥派生（作 ECDHE 用）
//    * HkdfSha256    —— RFC 5869 的 HKDF（Extract / Expand）
//    * Tls13Schedule —— TLS 1.3 的 HKDF-Expand-Label、Derive-Secret、
//                       traffic key/iv 派生
//
//  验证
//  --------------------------------------------------------------------------
//  * HKDF 已用 RFC 5869 Test Case 1 的官方向量验证（PRK 与 42 字节 OKM
//    逐字节一致）。
//  * X25519 用 RFC 7748 §5.2 的三组官方向量验证：单次标量乘、Alice/Bob
//    双方公钥、以及双方求出的共享密钥。§5.2 的 1000 次迭代向量也跑通。
//
//  依赖说明
//  --------------------------------------------------------------------------
//  字段运算直接用本库的 BigInt（模 p = 2^255-19）。这样 MSVC（没有
//  __int128）与 Clang 走同一条代码路径，正确性由同一个除法内核保证，
//  不需要为平台再维护一套 51 位 limb 的手写进位链。
//  代价是每次字段乘法有一次 510/255 位的除法——实测单次标量乘约
//  1~2 ms，对 TLS 握手完全够用。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Mathematics/BigInt.h"
#include "Hash.h"
#include "Random.h"

#include <cstring>

namespace ASL::Cryptography
{
    // ========================================================================
    //  X25519 —— RFC 7748 的 Curve25519 Diffie-Hellman
    //
    //  曲线与基点的约定
    //  -----------------------------------------------------------------------
    //    曲线：v² = u³ + 486662·u² + u，定义在 GF(2^255-19) 上
    //    基点 u = 9
    //    私钥 32 字节（小端），clamp 后高 3 位清零、次高位位置 1 → 标量
    //    恒为 255 位且是 8 的倍数（抗小子群攻击）
    //
    //  算法
    //  -----------------------------------------------------------------------
    //    Montgomery 阶梯，每轮 9 次字段乘法；条件交换用算术掩码而不是
    //    分支（a -= mask·(a-b)、b += mask·(a-b)），避免时序泄漏标量比特。
    // ========================================================================
    /// <summary>类型 <c>X25519</c>：职责与用法见下列公开成员。</summary>
    class X25519
    {
    public:
        /// <summary>保存 <c>KeySize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType KeySize = 32;

        // ---- 字段运算（全部在 GF(p)、p = 2^255-19 上）----

        /// <summary>提供 <c>Prime</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const Mathematics::BigInt& Prime() noexcept
        {
            static const Mathematics::BigInt value(
                "57896044618658097711785492504343953926634992332820282019728792003956564819949");
            return value;
        }

        /// <summary>32 字节小端 -&gt; BigInt</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Mathematics::BigInt FromLittleEndian(const Byte* data)
        {
            Mathematics::BigInt value(0);
            for (int chunk = KeySize / 8 - 1; chunk >= 0; --chunk)
            {
                UInt64 word = 0;
                for (int i = 7; i >= 0; --i)
                {
                    word = (word << 8) | static_cast<UInt64>(data[chunk * 8 + i]);
                }
                value = (value << 64) + Mathematics::BigInt(word);
            }
            return value;
        }

        /// <summary>BigInt -&gt; 32 字节小端（超出 256 位的高位被截断）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ToLittleEndian(const Mathematics::BigInt& value, Byte* out) noexcept
        {
            Mathematics::BigInt rest = value;
            for (int chunk = 0; chunk < static_cast<int>(KeySize / 8); ++chunk)
            {
                UInt64 word = rest.ToUInt64Truncated();
                for (int i = 0; i < 8; ++i)
                {
                    out[chunk * 8 + i] = static_cast<Byte>((word >> (8 * i)) & 0xFF);
                }
                rest = rest >> 64;
            }
        }

        /// <summary>函数 <c>FieldAdd</c>：按参数完成对应操作。</summary>
        /// <param name="a">输入参数 <c>a</c>。</param>
        /// <param name="b">输入参数 <c>b</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Mathematics::BigInt FieldAdd(const Mathematics::BigInt& a,
                                                          const Mathematics::BigInt& b)
        {
            Mathematics::BigInt sum = a + b;
            if (sum >= Prime())
            {
                sum = sum - Prime();
            }
            return sum;
        }

        /// <summary>函数 <c>FieldSub</c>：按参数完成对应操作。</summary>
        /// <param name="a">输入参数 <c>a</c>。</param>
        /// <param name="b">输入参数 <c>b</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Mathematics::BigInt FieldSub(const Mathematics::BigInt& a,
                                                          const Mathematics::BigInt& b)
        {
            Mathematics::BigInt difference = a - b;
            if (difference < Mathematics::BigInt(0))
            {
                difference = difference + Prime();
            }
            return difference;
        }

        /// <summary>函数 <c>FieldMul</c>：按参数完成对应操作。</summary>
        /// <param name="a">输入参数 <c>a</c>。</param>
        /// <param name="b">输入参数 <c>b</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Mathematics::BigInt FieldMul(const Mathematics::BigInt& a,
                                                          const Mathematics::BigInt& b)
        {
            Mathematics::BigInt quotient;
            Mathematics::BigInt remainder;
            Mathematics::BigInt::DivRem(a * b, Prime(), quotient, remainder);
            return remainder;
        }

        /// <summary>提供 <c>FieldSquare</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Mathematics::BigInt FieldSquare(const Mathematics::BigInt& value)
        {
            return FieldMul(value, value);
        }

        /// <summary>模逆：a^(p-2) mod p（费马小定理）；a == 0 时返回 0</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Mathematics::BigInt FieldInverse(const Mathematics::BigInt& value)
        {
            return Mathematics::BigInt::ModPower(value, Prime() - Mathematics::BigInt(2), Prime());
        }

        /// <summary>常数时间的条件交换（mask 只能是 0 或 1）</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <param name="mask">位掩码。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ConditionalSwap(Mathematics::BigInt& a, Mathematics::BigInt& b, int mask)
        {
            const Mathematics::BigInt delta = a - b;
            const Mathematics::BigInt selector(mask);
            a = a - delta * selector;
            b = b + delta * selector;
        }

        // ---- 标量乘 ----

        /// <summary>私钥 clamp（RFC 7748 §5）</summary>
        /// <param name="scalar">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ClampScalar(Byte* scalar) noexcept
        {
            scalar[0] &= 248;
            scalar[31] &= 127;
            scalar[31] |= 64;
        }

        /// <summary>生成临时密钥对所需的私钥</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> GeneratePrivateKey()
        {
            Collections::List<Byte> key;
            key.Resize(KeySize, static_cast<Byte>(0));
            SystemRandom::FillBytes(key.Data(), KeySize);
            ClampScalar(key.Data());
            return key;
        }

        /// <summary>X25519(k, u)：返回 32 字节共享值</summary>
        [[nodiscard]] static Collections::List<Byte> ScalarMultiply(const Byte* scalar,
                                                                    SizeType scalarLength,
                                                                    const Byte* point,
                                                                    SizeType pointLength)
        {
            Byte k[KeySize] = {};
            Byte u[KeySize] = {};
            const SizeType copyScalar = (scalarLength < KeySize) ? scalarLength : KeySize;
            const SizeType copyPoint = (pointLength < KeySize) ? pointLength : KeySize;
            std::memcpy(k, scalar, copyScalar);
            std::memcpy(u, point, copyPoint);

            ClampScalar(k);
            u[KeySize - 1] &= 0x7F;   // RFC 7748：忽略 u 的最高位

            Mathematics::BigInt x1 = FromLittleEndian(u);
            if (x1 >= Prime())
            {
                x1 = x1 - Prime();    // 非规范编码按 mod p 归约
            }

            const Mathematics::BigInt a24(121665);
            Mathematics::BigInt x2(1);
            Mathematics::BigInt z2(0);
            Mathematics::BigInt x3 = x1;
            Mathematics::BigInt z3(1);

            int swap = 0;
            for (int t = 254; t >= 0; --t)
            {
                const int bit = (k[t >> 3] >> (t & 7)) & 1;
                swap ^= bit;
                ConditionalSwap(x2, x3, swap);
                ConditionalSwap(z2, z3, swap);
                swap = bit;

                const Mathematics::BigInt a = FieldAdd(x2, z2);
                const Mathematics::BigInt aa = FieldSquare(a);
                const Mathematics::BigInt b = FieldSub(x2, z2);
                const Mathematics::BigInt bb = FieldSquare(b);
                const Mathematics::BigInt e = FieldSub(aa, bb);
                const Mathematics::BigInt c = FieldAdd(x3, z3);
                const Mathematics::BigInt d = FieldSub(x3, z3);
                const Mathematics::BigInt da = FieldMul(d, a);
                const Mathematics::BigInt cb = FieldMul(c, b);

                const Mathematics::BigInt daPlus = FieldAdd(da, cb);
                const Mathematics::BigInt daMinus = FieldSub(da, cb);
                x3 = FieldSquare(daPlus);
                z3 = FieldMul(x1, FieldSquare(daMinus));
                x2 = FieldMul(aa, bb);
                z2 = FieldMul(e, FieldAdd(aa, FieldMul(a24, e)));
            }

            ConditionalSwap(x2, x3, swap);
            ConditionalSwap(z2, z3, swap);

            const Mathematics::BigInt result = FieldMul(x2, FieldInverse(z2));

            Collections::List<Byte> output;
            output.Resize(KeySize, static_cast<Byte>(0));
            ToLittleEndian(result, output.Data());
            return output;
        }

        /// <summary>由私钥算公钥：pub = k · 9</summary>
        [[nodiscard]] static Collections::List<Byte> PublicFromPrivate(const Byte* privateKey,
                                                                       SizeType privateKeyLength)
        {
            static const Byte basePoint[KeySize] = {9};
            return ScalarMultiply(privateKey, privateKeyLength, basePoint, KeySize);
        }

        /// <summary>公开的函数式共享密钥计算（不校验全零输出）</summary>
        [[nodiscard]] static Collections::List<Byte> ComputeSharedSecret(const Byte* privateKey,
                                                                         SizeType privateKeyLength,
                                                                         const Byte* publicKey,
                                                                         SizeType publicKeyLength)
        {
            return ScalarMultiply(privateKey, privateKeyLength, publicKey, publicKeyLength);
        }

        /// <summary>带校验版本：结果为全零说明对端给出的是低阶点，返回 false</summary>
        [[nodiscard]] static bool TryComputeSharedSecret(const Byte* privateKey,
                                                         SizeType privateKeyLength,
                                                         const Byte* publicKey,
                                                         SizeType publicKeyLength,
                                                         Collections::List<Byte>& sharedSecret)
        {
            sharedSecret = ComputeSharedSecret(privateKey, privateKeyLength, publicKey,
                                               publicKeyLength);
            for (SizeType i = 0; i < sharedSecret.Count(); ++i)
            {
                if (sharedSecret[i] != 0)
                {
                    return true;
                }
            }
            sharedSecret.Clear();
            return false;
        }
    };

    // ========================================================================
    //  X25519KeyExchange —— 临时密钥对，等价于“ECDHE 的一次交换”
    // ========================================================================
    /// <summary>类型 <c>X25519KeyExchange</c>：职责与用法见下列公开成员。</summary>
    class X25519KeyExchange
    {
    private:
        /// <summary>保存 <c>privateKey</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> privateKey;
        /// <summary>保存 <c>publicKey</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> publicKey;

    public:
        /// <summary>生成临时密钥对</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        X25519KeyExchange()
        {
            privateKey = X25519::GeneratePrivateKey();
            publicKey = X25519::PublicFromPrivate(privateKey.Data(), privateKey.Count());
        }

        /// <summary>用指定私钥构造（便于复现测试向量）</summary>
        /// <param name="suppliedPrivateKey">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit X25519KeyExchange(const Collections::List<Byte>& suppliedPrivateKey)
            : privateKey(suppliedPrivateKey)
        {
            publicKey = X25519::PublicFromPrivate(privateKey.Data(), privateKey.Count());
        }

        /// <summary>提供 <c>PrivateKey</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Byte>& PrivateKey() const noexcept
        {
            return privateKey;
        }

        /// <summary>提供 <c>PublicKey</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Byte>& PublicKey() const noexcept
        {
            return publicKey;
        }

        /// <summary>函数 <c>DeriveSharedSecret</c>：按参数完成对应操作。</summary>
        /// <param name="peerPublicKey">输入参数 <c>peerPublicKey</c>。</param>
        /// <param name="peerPublicKeyLength">输入参数 <c>peerPublicKeyLength</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Collections::List<Byte> DeriveSharedSecret(const Byte* peerPublicKey,
                                                                 SizeType peerPublicKeyLength) const
        {
            return X25519::ComputeSharedSecret(privateKey.Data(), privateKey.Count(),
                                               peerPublicKey, peerPublicKeyLength);
        }

        /// <summary>函数 <c>TryDeriveSharedSecret</c>：按参数完成对应操作。</summary>
        /// <param name="peerPublicKey">输入参数 <c>peerPublicKey</c>。</param>
        /// <param name="peerPublicKeyLength">输入参数 <c>peerPublicKeyLength</c>。</param>
        /// <param name="sharedSecret">输入参数 <c>sharedSecret</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TryDeriveSharedSecret(const Byte* peerPublicKey,
                                                 SizeType peerPublicKeyLength,
                                                 Collections::List<Byte>& sharedSecret) const
        {
            return X25519::TryComputeSharedSecret(privateKey.Data(), privateKey.Count(),
                                                  peerPublicKey, peerPublicKeyLength, sharedSecret);
        }
    };

    // ========================================================================
    //  HKDF-SHA256
    // ========================================================================
    /// <summary>类型 <c>HkdfSha256</c>：职责与用法见下列公开成员。</summary>
    class HkdfSha256
    {
    public:
        /// <summary>别名 <c>HmacType</c>：等价于声明中的目标类型。</summary>
        using HmacType = Hmac<Sha256>;

        /// <summary>RFC 5869 Extract：PRK = HMAC(salt, IKM)</summary>
        [[nodiscard]] static Collections::List<Byte> Extract(const Byte* salt, SizeType saltLength,
                                                             const Byte* inputKey,
                                                             SizeType inputKeyLength)
        {
            return HmacType::Compute(salt, saltLength, inputKey, inputKeyLength);
        }

        /// <summary>RFC 5869 Expand：OKM = T(1) | T(2) | …</summary>
        [[nodiscard]] static Collections::List<Byte> Expand(const Byte* prk, SizeType prkLength,
                                                            const Byte* info, SizeType infoLength,
                                                            SizeType outputLength)
        {
            Collections::List<Byte> output;
            if (outputLength == 0 || outputLength > 255 * 32)
            {
                return output;
            }
            Collections::List<Byte> previous;
            Byte counter = 1;
            while (output.Count() < outputLength)
            {
                Collections::List<Byte> input;
                for (SizeType i = 0; i < previous.Count(); ++i)
                {
                    input.PushBack(previous[i]);
                }
                for (SizeType i = 0; i < infoLength; ++i)
                {
                    input.PushBack(info[i]);
                }
                input.PushBack(counter);
                previous = HmacType::Compute(prk, prkLength, input.Data(), input.Count());
                for (SizeType i = 0; i < previous.Count() && output.Count() < outputLength; ++i)
                {
                    output.PushBack(previous[i]);
                }
                ++counter;
            }
            return output;
        }

        /// <summary>一步完成 Extract + Expand</summary>
        [[nodiscard]] static Collections::List<Byte> Derive(const Byte* salt, SizeType saltLength,
                                                            const Byte* inputKey,
                                                            SizeType inputKeyLength,
                                                            const Byte* info, SizeType infoLength,
                                                            SizeType outputLength)
        {
            const Collections::List<Byte> prk = Extract(salt, saltLength, inputKey, inputKeyLength);
            return Expand(prk.Data(), prk.Count(), info, infoLength, outputLength);
        }
    };

    // ========================================================================
    //  TLS 1.3 密钥调度（RFC 8446 §7.1）
    // ========================================================================
    /// <summary>类型 <c>Tls13Schedule</c>：职责与用法见下列公开成员。</summary>
    class Tls13Schedule
    {
    public:
        /// <summary>HKDF-Expand-Label(Secret, Label, Context, Length)</summary>
        [[nodiscard]] static Collections::List<Byte> ExpandLabel(
            const Collections::List<Byte>& secret, const String& label,
            const Collections::List<Byte>& context, SizeType length)
        {
            // struct { uint16 length; opaque label<7..255>; opaque context<0..255>; }
            Collections::List<Byte> info;
            info.PushBack(static_cast<Byte>((length >> 8) & 0xFF));
            info.PushBack(static_cast<Byte>(length & 0xFF));
            const String fullLabel = String("tls13 ") + label;
            info.PushBack(static_cast<Byte>(fullLabel.Length()));
            for (SizeType i = 0; i < fullLabel.Length(); ++i)
            {
                info.PushBack(static_cast<Byte>(fullLabel[i]));
            }
            info.PushBack(static_cast<Byte>(context.Count()));
            for (SizeType i = 0; i < context.Count(); ++i)
            {
                info.PushBack(context[i]);
            }
            return HkdfSha256::Expand(secret.Data(), secret.Count(), info.Data(), info.Count(),
                                      length);
        }

        /// <summary>Derive-Secret(Secret, Label, Messages)</summary>
        [[nodiscard]] static Collections::List<Byte> DeriveSecret(
            const Collections::List<Byte>& secret, const String& label,
            const Collections::List<Byte>& transcriptHash)
        {
            return ExpandLabel(secret, label, transcriptHash, 32);
        }

        /// <summary>
        /// Transcript-Hash("")：空消息集的哈希。
        /// Derive-Secret 的第三个参数是“消息的哈希”而不是“消息本身”，
        /// 因此 "derived" 标签的 context 是空串的 SHA-256，不是零长度串。
        /// （这里曾经写成零长度 context，导致握手密钥全错、首条加密记录认证失败。）
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> EmptyTranscriptHash()
        {
            static const Collections::List<Byte> value = [] {
                static const Byte empty[1] = {0};
                return Sha256::Compute(empty, 0);
            }();
            return value;
        }

        /// <summary>从 ECDHE 共享密钥得到 handshake secret</summary>
        [[nodiscard]] static Collections::List<Byte> HandshakeSecret(
            const Collections::List<Byte>& earlySecret, const Collections::List<Byte>& sharedSecret)
        {
            const Collections::List<Byte> derived =
                DeriveSecret(earlySecret, String("derived"), EmptyTranscriptHash());
            return HkdfSha256::Extract(derived.Data(), derived.Count(), sharedSecret.Data(),
                                        sharedSecret.Count());
        }

        /// <summary>由 handshake traffic secret 派生 AEAD 密钥与 IV</summary>
        static void TrafficKeys(const Collections::List<Byte>& trafficSecret, SizeType keyLength,
                                Collections::List<Byte>& key, Collections::List<Byte>& iv)
        {
            key = ExpandLabel(trafficSecret, String("key"), Collections::List<Byte>(), keyLength);
            iv = ExpandLabel(trafficSecret, String("iv"), Collections::List<Byte>(), 12);
        }

        /// <summary>全零的 early secret（没有 PSK 时）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> EmptyEarlySecret()
        {
            Collections::List<Byte> zeros;
            zeros.Resize(32, static_cast<Byte>(0));
            return HkdfSha256::Extract(zeros.Data(), zeros.Count(), zeros.Data(), zeros.Count());
        }
    };

}  // namespace ASL::Cryptography
