#pragma once

// ============================================================================
//  ASL/Security/SecretSharing.h
//  Shamir Secret Sharing over GF(256)
//
//  用途
//  --------------------------------------------------------------------------
//  把一段秘密拆成 n 份（share），任意 t 份可完整还原，少于 t 份得不到任何
//  信息。典型场景：根密钥分片托管、恢复码、多人授权（4 人中 2 人即可解封）。
//
//  为什么是 GF(256)
//  --------------------------------------------------------------------------
//  每个秘密字节独立构成一个次数为 t-1 的多项式 f(x)，常数项即该字节，
//  其余系数取自密码学随机源。份额就是 f(1), f(2), ..., f(n)。取 t 个点做
//  拉格朗日插值即可在 x=0 处求回常数项。GF(256) 的加法是异或、乘法查表，
//  全程字节运算，没有进位、没有溢出，也不需要大整数库。
//
//  域参数
//  --------------------------------------------------------------------------
//  模多项式取 0x11B（x^8 + x^4 + x^3 + x + 1，与 AES 相同），生成元为 3。
//  对数/反对数表在首次使用时以函数内 static 构造，C++11 起该初始化由语言
//  保证线程安全（只执行一次），此后所有运算只读表。
//
//  安全性
//  --------------------------------------------------------------------------
//  * 少于 t 份时，对任意候选秘密都存在唯一一组系数使这些点成立，因此
//    份额在信息论意义上不泄露秘密——前提是系数真的随机。默认随机源为
//    `ASL::Cryptography::SystemRandom`（操作系统熵）；注入自定义随机源仅
//    用于测试复现，**不可**用线性同余或时间戳之类的弱随机源。
//  * 份额本身不加密。持有 t 份的人就能还原秘密，所以份额应分别存放在
//    不同的信任域中。
//  * 索引必须是 1..255 且互不相同：索引是多项式上的 x 坐标，重复会让
//    插值矩阵奇异（本实现会拒绝重复索引）。
//
//  份额文本格式（ShareCodec）
//  --------------------------------------------------------------------------
//      ASLSS1;<threshold>;<index>;<hexdata>
//
//  例如 `ASLSS1;3;2;9f0a...`。前缀用于版本识别，阈值随份额一起保存，
//  这样还原方不必额外记住参数；十六进制便于放进配置文件或二维码。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Cryptography/Random.h"
#include "../String.h"

#include <limits>
#include <utility>

namespace ASL::Security
{
    // ========================================================================
    //  内部工具
    // ========================================================================
    namespace SecretSharingDetail
    {
        /// <summary>把单个字节按两位小写十六进制写入字符串。</summary>
        /// <param name="target">目标字符串。</param>
        /// <param name="value">待写入的字节。</param>
        inline void AppendHexByte(String& target, UInt8 value)
        {
            static const char digits[] = "0123456789abcdef";
            target.PushBack(digits[(value >> 4) & 0x0Fu]);
            target.PushBack(digits[value & 0x0Fu]);
        }

        /// <summary>把无符号整数按十进制写入字符串（无前导零）。</summary>
        /// <param name="target">目标字符串。</param>
        /// <param name="value">待写入的数值。</param>
        inline void AppendDecimal(String& target, UInt32 value)
        {
            char buffer[10] = {};
            int length = 0;
            do
            {
                buffer[length++] = static_cast<char>('0' + (value % 10));
                value /= 10;
            } while (value != 0);
            while (length > 0)
            {
                target.PushBack(buffer[--length]);
            }
        }

        /// <summary>解析纯十进制无符号整数（不接受符号、空串或非数字）。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>全部字符都是数字且未溢出时 true。</returns>
        inline bool ParseDecimal(const String& text, UInt32& value)
        {
            if (text.IsEmpty())
            {
                return false;
            }
            UInt32 parsed = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char character = text[index];
                if (character < '0' || character > '9')
                {
                    return false;
                }
                const UInt32 digit = static_cast<UInt32>(character - '0');
                if (parsed > (std::numeric_limits<UInt32>::max() - digit) / 10)
                {
                    return false;
                }
                parsed = parsed * 10 + digit;
            }
            value = parsed;
            return true;
        }

        /// <summary>十六进制字符转半字节；非法字符返回 -1。</summary>
        /// <param name="character">待转换字符。</param>
        /// <returns>0..15，或 -1。</returns>
        inline int HexNibble(char character) noexcept
        {
            if (character >= '0' && character <= '9')
            {
                return character - '0';
            }
            if (character >= 'a' && character <= 'f')
            {
                return character - 'a' + 10;
            }
            if (character >= 'A' && character <= 'F')
            {
                return character - 'A' + 10;
            }
            return -1;
        }
    }  // namespace SecretSharingDetail

    // ========================================================================
    //  GF(256) 运算
    // ========================================================================
    /// <summary>GF(2^8) 有限域运算（模多项式 0x11B，生成元 3）。</summary>
    /// <remarks>所有成员都是无状态的静态函数，可并发调用。</remarks>
    class Gf256 final
    {
    private:
        /// <summary>对数/反对数表。反对数表扩到 512 项，使两次查表的和无需取模。</summary>
        struct Tables
        {
            /// <summary>Exp[i] = 3^i（i 以 255 为周期，重复存两轮）。</summary>
            UInt8 Exp[512] = {};
            /// <summary>Log[v] = 满足 3^k = v 的最小 k；Log[0] 无定义，置 0。</summary>
            UInt8 Log[256] = {};

            /// <summary>用生成元 3 逐次乘出反对数表，并反向填出对数表。</summary>
            Tables() noexcept
            {
                UInt32 value = 1;   // 当前 3^i
                for (UInt32 exponent = 0; exponent < 255; ++exponent)
                {
                    Exp[exponent] = static_cast<UInt8>(value);
                    Log[value] = static_cast<UInt8>(exponent);
                    // 乘 3 即乘 (x + 1)：先做 x 乘法（左移并在溢出时异或 0x11B），
                    // 再与自身异或，避免为生成元单独建表。
                    UInt32 doubled = value << 1;
                    if ((doubled & 0x100u) != 0)
                    {
                        doubled ^= 0x11Bu;
                    }
                    value = doubled ^ value;
                }
                Log[0] = 0;
                for (UInt32 exponent = 255; exponent < 512; ++exponent)
                {
                    Exp[exponent] = Exp[exponent - 255];
                }
            }
        };

        /// <summary>取表；函数内 static 保证只初始化一次且线程安全。</summary>
        /// <returns>常量表引用。</returns>
        [[nodiscard]] static const Tables& GetTables() noexcept
        {
            static const Tables tables;
            return tables;
        }

    public:
        /// <summary>禁用实例化，只提供域运算。</summary>
        Gf256() = delete;

        /// <summary>GF(2^8) 乘法。</summary>
        /// <param name="a">左操作数。</param>
        /// <param name="b">右操作数。</param>
        /// <returns>a·b mod 0x11B；任一操作数为 0 时结果为 0。</returns>
        [[nodiscard]] static UInt8 Multiply(UInt8 a, UInt8 b) noexcept
        {
            if (a == 0 || b == 0)
            {
                return 0;
            }
            const Tables& tables = GetTables();
            return tables.Exp[static_cast<UInt32>(tables.Log[a]) +
                               static_cast<UInt32>(tables.Log[b])];
        }

        /// <summary>GF(2^8) 除法。</summary>
        /// <param name="a">被除数。</param>
        /// <param name="b">除数。</param>
        /// <returns>a/b；b 为 0 时返回 0（调用方应先校验除数）。</returns>
        [[nodiscard]] static UInt8 Divide(UInt8 a, UInt8 b) noexcept
        {
            if (a == 0 || b == 0)
            {
                return 0;
            }
            const Tables& tables = GetTables();
            // Log[a] - Log[b] + 255 落在 1..509，正好在双周期表内
            return tables.Exp[static_cast<UInt32>(tables.Log[a]) + 255u -
                               static_cast<UInt32>(tables.Log[b])];
        }

        /// <summary>乘法逆元。</summary>
        /// <param name="a">操作数。</param>
        /// <returns>a 的逆元；a 为 0 时返回 0（0 在域中没有逆元）。</returns>
        [[nodiscard]] static UInt8 Inverse(UInt8 a) noexcept
        {
            if (a == 0)
            {
                return 0;
            }
            const Tables& tables = GetTables();
            // a^254 = a^-1（a^255 = 1 对非零元成立）
            return tables.Exp[255u - static_cast<UInt32>(tables.Log[a])];
        }

        /// <summary>幂运算（平方-乘，O(log exponent)）。</summary>
        /// <param name="a">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <returns>a^exponent；0^0 按惯例为 1，0 的正数次幂为 0。</returns>
        [[nodiscard]] static UInt8 Power(UInt8 a, UInt32 exponent) noexcept
        {
            UInt8 result = 1;
            UInt8 base = a;
            UInt32 remaining = exponent;
            while (remaining != 0)
            {
                if ((remaining & 1u) != 0)
                {
                    result = Multiply(result, base);
                }
                base = Multiply(base, base);
                remaining >>= 1;
            }
            return result;
        }
    };

    // ========================================================================
    //  份额
    // ========================================================================
    /// <summary>一份秘密份额：x 坐标与等长的 y 值序列。</summary>
    struct Share
    {
        /// <summary>x 坐标（1..255）。0 保留给秘密本身（即常数项），不能用作索引。</summary>
        UInt8 Index = 0;
        /// <summary>各字节多项式在该 x 处的取值，长度与原始秘密相同。</summary>
        Collections::List<UInt8> Data;

        /// <summary>渲染为便于阅读的十六进制文本。</summary>
        /// <returns>形如 <c>01:ab12...</c> 的字符串（索引两位、数据逐字节两位）。</returns>
        [[nodiscard]] String ToHex() const
        {
            String text;
            SecretSharingDetail::AppendHexByte(text, Index);
            text.PushBack(':');
            const SizeType DataCount = Data.Count();
            for (SizeType index = 0; index < DataCount; ++index)
            {
                SecretSharingDetail::AppendHexByte(text, Data[index]);
            }
            return text;
        }
    };

    // ========================================================================
    //  拆分 / 还原
    // ========================================================================
    /// <summary>Shamir 门限拆分与还原。</summary>
    class SecretSharing final
    {
    private:
        /// <summary>把失败原因写进 error 并返回 false。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">原因。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String& error, const char* message)
        {
            error = String(message);
            return false;
        }

    public:
        /// <summary>禁用实例化，全部为静态函数。</summary>
        SecretSharing() = delete;

        /// <summary>把秘密拆分为多份份额。</summary>
        /// <param name="secret">秘密字节；长度可为 0（此时各份额数据为空）。</param>
        /// <param name="length">秘密字节数。</param>
        /// <param name="threshold">门限 t（2..255）：至少需要这么多份才能还原。</param>
        /// <param name="shareCount">份额总数 n（t..255）。</param>
        /// <param name="out">输出份额，索引依次为 1..n。</param>
        /// <param name="error">失败原因；成功时为空。</param>
        /// <param name="random">可选的随机字节源；为空时使用系统熵源。</param>
        /// <returns>成功时 true。</returns>
        /// <remarks>
        /// 每个秘密字节独立生成次数为 t-1 的多项式，常数项为该字节；随机源必须
        /// 提供均匀的 0..255 字节，否则门限性质不成立。
        /// </remarks>
        [[nodiscard]] static bool Split(const UInt8* secret, SizeType length, UInt8 threshold,
                                        UInt8 shareCount, Collections::List<Share>& out,
                                        String& error, Delegate<UInt8()> random = nullptr)
        {
            error.Clear();
            out.Clear();
            if (threshold < 2)
            {
                return Fail(error, "threshold 必须在 2..255 之间");
            }
            if (shareCount < threshold)
            {
                return Fail(error, "shareCount 不能小于 threshold");
            }
            if (secret == nullptr && length != 0)
            {
                return Fail(error, "secret 为空指针但 length 非零");
            }

            const SizeType coefficientCount = static_cast<SizeType>(threshold) - 1;
            if (length != 0 &&
                coefficientCount > std::numeric_limits<SizeType>::max() / length)
            {
                return Fail(error, "秘密过长，随机系数缓冲区会溢出");
            }
            const SizeType poolSize = coefficientCount * length;

            // 一次性取齐所有随机系数（默认走系统熵源），避免逐字节调用开销
            Collections::List<UInt8> pool;
            pool.Resize(poolSize);
            if (poolSize != 0)
            {
                if (static_cast<bool>(random))
                {
                    for (SizeType index = 0; index < poolSize; ++index)
                    {
                        pool[index] = random();
                    }
                }
                else
                {
                    ASL::Cryptography::SystemRandom::FillBytes(pool.Data(), poolSize);
                }
            }

            out.Resize(shareCount);
            for (SizeType shareIndex = 0; shareIndex < static_cast<SizeType>(shareCount);
                 ++shareIndex)
            {
                Share& share = out[shareIndex];
                share.Index = static_cast<UInt8>(shareIndex + 1);
                share.Data.Resize(length);
            }

            Collections::List<UInt8> coefficients;
            coefficients.Resize(coefficientCount + 1);
            for (SizeType byteIndex = 0; byteIndex < length; ++byteIndex)
            {
                coefficients[0] = secret[byteIndex];
                for (SizeType degree = 1; degree <= coefficientCount; ++degree)
                {
                    coefficients[degree] = pool[(degree - 1) * length + byteIndex];
                }

                for (SizeType shareIndex = 0; shareIndex < static_cast<SizeType>(shareCount);
                     ++shareIndex)
                {
                    const UInt8 x = static_cast<UInt8>(shareIndex + 1);
                    // Horner：从最高次项开始，acc = acc*x + c
                    UInt8 value = coefficients[coefficientCount];
                    for (SizeType degree = coefficientCount; degree > 0; --degree)
                    {
                        value = static_cast<UInt8>(
                            Gf256::Multiply(value, x) ^ coefficients[degree - 1]);
                    }
                    out[shareIndex].Data[byteIndex] = value;
                }
            }
            return true;
        }

        /// <summary>用份额还原秘密（拉格朗日插值在 x=0 求值）。</summary>
        /// <param name="shares">份额集合，至少 threshold 份。</param>
        /// <param name="threshold">拆分时使用的门限 t。</param>
        /// <param name="secret">输出秘密字节。</param>
        /// <param name="error">失败原因；成功时为空。</param>
        /// <returns>成功时 true。</returns>
        /// <remarks>
        /// 只使用前 threshold 份参与插值；但所有传入份额都会校验索引非 0、索引互异
        /// 且长度一致，以免混入损坏的分片。
        /// </remarks>
        [[nodiscard]] static bool Combine(const Collections::List<Share>& shares,
                                          UInt8 threshold, Collections::List<UInt8>& secret,
                                          String& error)
        {
            error.Clear();
            secret.Clear();
            if (threshold < 2)
            {
                return Fail(error, "threshold 必须在 2..255 之间");
            }
            if (shares.Count() < static_cast<SizeType>(threshold))
            {
                return Fail(error, "份额不足，无法还原");
            }

            const SizeType length = shares[0].Data.Count();
            for (SizeType index = 0; index < shares.Count(); ++index)
            {
                const Share& share = shares[index];
                if (share.Index == 0)
                {
                    return Fail(error, "份额索引不能为 0");
                }
                if (share.Data.Count() != length)
                {
                    return Fail(error, "份额长度不一致");
                }
                for (SizeType other = 0; other < index; ++other)
                {
                    if (shares[other].Index == share.Index)
                    {
                        return Fail(error, "份额索引重复");
                    }
                }
            }

            const SizeType used = static_cast<SizeType>(threshold);
            // 每个参与插值的份额对应一个系数 L_i(0) = Π_{j≠i} x_j / (x_j - x_i)，
            // GF(256) 中减法即异或
            Collections::List<UInt8> weights;
            weights.Resize(used);
            for (SizeType index = 0; index < used; ++index)
            {
                const UInt8 xi = shares[index].Index;
                UInt8 numerator = 1;
                UInt8 denominator = 1;
                for (SizeType other = 0; other < used; ++other)
                {
                    if (other == index)
                    {
                        continue;
                    }
                    const UInt8 xj = shares[other].Index;
                    numerator = Gf256::Multiply(numerator, xj);
                    denominator = Gf256::Multiply(denominator, static_cast<UInt8>(xi ^ xj));
                }
                weights[index] = Gf256::Divide(numerator, denominator);
            }

            secret.Resize(length);
            for (SizeType byteIndex = 0; byteIndex < length; ++byteIndex)
            {
                UInt8 value = 0;
                for (SizeType index = 0; index < used; ++index)
                {
                    value = static_cast<UInt8>(
                        value ^ Gf256::Multiply(shares[index].Data[byteIndex], weights[index]));
                }
                secret[byteIndex] = value;
            }
            return true;
        }

        /// <summary>按 UTF-8/字节原文拆分字符串秘密。</summary>
        /// <param name="secret">秘密文本（按字节拆分，不做编码转换）。</param>
        /// <param name="threshold">门限 t（2..255）。</param>
        /// <param name="shareCount">份额总数 n（t..255）。</param>
        /// <param name="out">输出份额。</param>
        /// <param name="error">失败原因；成功时为空。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool SplitString(const String& secret, UInt8 threshold,
                                              UInt8 shareCount, Collections::List<Share>& out,
                                              String& error)
        {
            return Split(reinterpret_cast<const UInt8*>(secret.Data()), secret.Length(),
                         threshold, shareCount, out, error);
        }

        /// <summary>还原字符串秘密。</summary>
        /// <param name="shares">份额集合，至少 threshold 份。</param>
        /// <param name="threshold">拆分时使用的门限 t。</param>
        /// <param name="secret">输出文本（逐字节还原，可能包含任意字节）。</param>
        /// <param name="error">失败原因；成功时为空。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool CombineString(const Collections::List<Share>& shares,
                                                UInt8 threshold, String& secret, String& error)
        {
            Collections::List<UInt8> bytes;
            if (!Combine(shares, threshold, bytes, error))
            {
                secret.Clear();
                return false;
            }
            secret.Clear();
            for (SizeType index = 0; index < bytes.Count(); ++index)
            {
                secret.PushBack(static_cast<char>(bytes[index]));
            }
            return true;
        }
    };

    // ========================================================================
    //  份额文本编解码
    // ========================================================================
    /// <summary>份额的文本序列化：<c>ASLSS1;&lt;threshold&gt;;&lt;index&gt;;&lt;hexdata&gt;</c>。</summary>
    class ShareCodec final
    {
    public:
        /// <summary>禁用实例化。</summary>
        ShareCodec() = delete;

        /// <summary>把份额编码为单行文本。</summary>
        /// <param name="share">份额。</param>
        /// <param name="threshold">该份额所属的门限 t。</param>
        /// <returns>形如 <c>ASLSS1;3;2;9f0a</c> 的文本。</returns>
        [[nodiscard]] static String Encode(const Share& share, UInt8 threshold)
        {
            String text("ASLSS1;");
            SecretSharingDetail::AppendDecimal(text, threshold);
            text.PushBack(';');
            SecretSharingDetail::AppendDecimal(text, share.Index);
            text.PushBack(';');
            for (SizeType index = 0; index < share.Data.Count(); ++index)
            {
                SecretSharingDetail::AppendHexByte(text, share.Data[index]);
            }
            return text;
        }

        /// <summary>解析份额文本。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="share">输出份额（失败时保持为空）。</param>
        /// <param name="threshold">输出门限。</param>
        /// <param name="error">失败原因；成功时为空。</param>
        /// <returns>前缀、阈值、索引、十六进制数据全部合法时 true。</returns>
        [[nodiscard]] static bool Decode(const String& text, Share& share, UInt8& threshold,
                                         String& error)
        {
            error.Clear();
            share = Share();

            String fields[4];
            int fieldCount = 0;
            SizeType position = 0;
            while (true)
            {
                SizeType next = position;
                while (next < text.Length() && text[next] != ';')
                {
                    ++next;
                }
                if (fieldCount >= 4)
                {
                    return Fail(error, "字段过多，格式应为 ASLSS1;threshold;index;hexdata");
                }
                fields[fieldCount++] = text.SubString(position, next - position);
                if (next >= text.Length())
                {
                    break;
                }
                position = next + 1;
                if (position > text.Length())
                {
                    break;
                }
            }
            if (fieldCount != 4)
            {
                return Fail(error, "字段不足，格式应为 ASLSS1;threshold;index;hexdata");
            }
            if (fields[0] != String("ASLSS1"))
            {
                return Fail(error, "无法识别的份额前缀");
            }

            UInt32 parsedThreshold = 0;
            if (!SecretSharingDetail::ParseDecimal(fields[1], parsedThreshold) ||
                parsedThreshold < 2 || parsedThreshold > 255)
            {
                return Fail(error, "threshold 必须在 2..255 之间");
            }

            UInt32 parsedIndex = 0;
            if (!SecretSharingDetail::ParseDecimal(fields[2], parsedIndex) ||
                parsedIndex < 1 || parsedIndex > 255)
            {
                return Fail(error, "index 必须在 1..255 之间");
            }

            const String& hex = fields[3];
            if ((hex.Length() % 2) != 0)
            {
                return Fail(error, "十六进制数据长度必须为偶数");
            }
            Collections::List<UInt8> data;
            data.Resize(hex.Length() / 2);
            for (SizeType index = 0; index < data.Count(); ++index)
            {
                const int high = SecretSharingDetail::HexNibble(hex[index * 2]);
                const int low = SecretSharingDetail::HexNibble(hex[index * 2 + 1]);
                if (high < 0 || low < 0)
                {
                    return Fail(error, "十六进制数据含非法字符");
                }
                data[index] = static_cast<UInt8>((high << 4) | low);
            }

            share.Index = static_cast<UInt8>(parsedIndex);
            share.Data = std::move(data);
            threshold = static_cast<UInt8>(parsedThreshold);
            return true;
        }

    private:
        /// <summary>把失败原因写进 error 并返回 false。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">原因。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String& error, const char* message)
        {
            error = String(message);
            return false;
        }
    };
}  // namespace ASL::Security
