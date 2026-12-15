#pragma once

// ============================================================================
//  ASL/Cryptography/OneTimePassword.h
//  一次性口令（OTP）：HOTP（RFC 4226）与 TOTP（RFC 6238）
//
//    * Hotp       —— 基于计数器的一次性口令（HMAC 摘要动态截断）
//    * Totp       —— 基于时间的一次性口令（30 秒步长，SHA-1/256/512）
//    * OtpSecret  —— 密钥生成与 Base32 编解码便捷封装
//    * OtpAuthUri —— otpauth:// 迁移 URI 的构造与解析
//                   （Google Authenticator / Aegis 等采用的格式）
//
//  测试向量：RFC 4226 附录 D（SHA-1，ASCII 密钥 "12345678901234567890"），
//            RFC 6238 附录 B（SHA-1/256/512 三组密钥）。
//  口令比较采用常数时间策略：先校验位数，再逐字符累积差异。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../String.h"
#include "Encoding.h"
#include "Hash.h"
#include "Random.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>TOTP/HOTP 使用的底层摘要算法。</summary>
    enum class OtpHashMode : UInt8
    {
        /// <summary>HMAC-SHA1（默认，兼容性最好）。</summary>
        Sha1,
        /// <summary>HMAC-SHA256。</summary>
        Sha256,
        /// <summary>HMAC-SHA512。</summary>
        Sha512
    };

    namespace Implementation
    {
        /// <summary>按 OtpHashMode 派发 HMAC 计算。</summary>
        /// <param name="mode">摘要算法。</param>
        /// <param name="key">HMAC 密钥（OTP 共享密钥）。</param>
        /// <param name="keyLength">密钥字节数。</param>
        /// <param name="data">消息字节。</param>
        /// <param name="dataLength">消息字节数。</param>
        /// <returns>HMAC 摘要字节序列（长度即所选算法的摘要长度）。</returns>
        inline Collections::List<Byte> HmacForMode(OtpHashMode mode,
                                                   const void* key, SizeType keyLength,
                                                   const void* data, SizeType dataLength)
        {
            switch (mode)
            {
            case OtpHashMode::Sha256:
                return Hmac<Sha256>::Compute(key, keyLength, data, dataLength);
            case OtpHashMode::Sha512:
                return Hmac<Sha512>::Compute(key, keyLength, data, dataLength);
            case OtpHashMode::Sha1:
            default:
                return Hmac<Sha1>::Compute(key, keyLength, data, dataLength);
            }
        }

        /// <summary>把整数按指定位数左侧补零（digits 限制在 1..8）。</summary>
        /// <param name="value">动态截断后的整数（小于 10^digits）。</param>
        /// <param name="digits">目标位数（1..8，RFC 允许 6..8）。</param>
        /// <returns>补零后的口令文本。</returns>
        inline String FormatCode(UInt32 value, int digits)
        {
            char buffer[9];
            for (int i = 0; i < 9; ++i)
            {
                buffer[i] = '0';
            }
            // 从最低位往回写，剩余位置保持 '0'
            int position = 8;
            while (position > 0)
            {
                buffer[--position] = static_cast<char>('0' + (value % 10u));
                value /= 10u;
            }
            // buffer[8-digits .. 7] 即补零后的 digits 位
            return String(buffer + (8 - digits), static_cast<SizeType>(digits));
        }

        /// <summary>把十进制整数追加到字符串（无符号语义，负值按无符号位型输出）。</summary>
        /// <param name="target">目标字符串。</param>
        /// <param name="value">要追加的整数。</param>
        inline void AppendDecimal(String& target, Int64 value)
        {
            if (value == 0)
            {
                target.Append('0');
                return;
            }
            char buffer[24];
            int position = 24;
            const bool negative = value < 0;
            // 负数直接取绝对值（Int64 最小值场景在 URI 参数里不存在，位型安全）
            UInt64 magnitude = negative ? static_cast<UInt64>(-(value + 1)) + 1u
                                        : static_cast<UInt64>(value);
            while (magnitude != 0u)
            {
                buffer[--position] = static_cast<char>('0' + (magnitude % 10u));
                magnitude /= 10u;
            }
            if (negative)
            {
                buffer[--position] = '-';
            }
            target.Append(buffer + position, static_cast<SizeType>(24 - position));
        }

        /// <summary>把口令文本解析为整数；含非数字或位数不符时返回 false。</summary>
        /// <param name="text">口令文本。</param>
        /// <param name="digits">期望位数。</param>
        /// <param name="value">解析结果。</param>
        /// <returns>是否解析成功。</returns>
        inline bool TryParseCodeText(const StringView& text, int digits, UInt32& value)
        {
            if (text.Length() != static_cast<SizeType>(digits))
            {
                return false;
            }
            UInt32 parsed = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char current = text[i];
                if (current < '0' || current > '9')
                {
                    return false;
                }
                parsed = parsed * 10u + static_cast<UInt32>(current - '0');
            }
            value = parsed;
            return true;
        }

        /// <summary>常数时间比较两段等长文本；不等长立即 false（位数不匹配不属于秘密差异）。</summary>
        /// <param name="left">左侧文本。</param>
        /// <param name="right">右侧文本。</param>
        /// <returns>内容是否逐字节相同。</returns>
        inline bool ConstantTimeTextEquals(const StringView& left, const StringView& right)
        {
            if (left.Length() != right.Length())
            {
                return false;
            }
            unsigned char difference = 0;
            for (SizeType i = 0; i < left.Length(); ++i)
            {
                difference = static_cast<unsigned char>(difference |
                                                       (static_cast<unsigned char>(left[i]) ^
                                                        static_cast<unsigned char>(right[i])));
            }
            return difference == 0;
        }

        /// <summary>HOTP 核心：对 8 字节大端计数器做 HMAC 后动态截断。</summary>
        /// <param name="mode">摘要算法。</param>
        /// <param name="secret">共享密钥。</param>
        /// <param name="secretLength">密钥字节数。</param>
        /// <param name="counter">HOTP 计数器（大端写入消息）。</param>
        /// <returns>截断后的整数（0 .. 2^31-1），调用方再对 10^digits 取模。</returns>
        inline UInt32 DynamicTruncate(OtpHashMode mode,
                                      const Byte* secret, SizeType secretLength,
                                      UInt64 counter)
        {
            Byte counterBytes[8];
            for (int i = 0; i < 8; ++i)
            {
                counterBytes[i] = static_cast<Byte>((counter >> ((7 - i) * 8)) & 0xFFu);
            }
            const Collections::List<Byte> digest = HmacForMode(mode, secret, secretLength,
                                                               counterBytes, sizeof(counterBytes));
            const SizeType last = digest.Count() - 1;
            const UInt32 offset = static_cast<UInt32>(digest[last] & 0x0Fu);
            const UInt32 value =
                (static_cast<UInt32>(digest[offset] & 0x7Fu) << 24) |
                (static_cast<UInt32>(digest[offset + 1]) << 16) |
                (static_cast<UInt32>(digest[offset + 2]) << 8) |
                static_cast<UInt32>(digest[offset + 3]);
            return value;
        }

        /// <summary>取 10^digits（digits 限制在 1..9）。</summary>
        /// <param name="digits">位数。</param>
        /// <returns>10 的 digits 次幂。</returns>
        constexpr UInt32 Pow10(int digits) noexcept
        {
            UInt32 value = 1;
            for (int i = 0; i < digits; ++i)
            {
                value *= 10u;
            }
            return value;
        }

        /// <summary>URI 组件百分号编码（RFC 3986 unreserved 之外的都转义，空格转 %20）。</summary>
        /// <param name="text">待编码文本。</param>
        /// <returns>编码后文本。</returns>
        [[nodiscard]] inline String PercentEncode(const StringView& text)
        {
            static const char* hex = "0123456789ABCDEF";
            String result;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const unsigned char current = static_cast<unsigned char>(text[i]);
                const bool unreserved =
                    (current >= 'A' && current <= 'Z') || (current >= 'a' && current <= 'z') ||
                    (current >= '0' && current <= '9') || current == '-' || current == '.' ||
                    current == '_' || current == '~';
                if (unreserved)
                {
                    result.Append(static_cast<char>(current));
                }
                else
                {
                    result.Append('%');
                    result.Append(hex[(current >> 4) & 0x0F]);
                    result.Append(hex[current & 0x0F]);
                }
            }
            return result;
        }

        /// <summary>百分号解码；非法序列原样保留。</summary>
        /// <param name="text">待解码文本。</param>
        /// <returns>解码后文本。</returns>
        [[nodiscard]] inline String PercentDecode(const StringView& text)
        {
            String result;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] != '%' || i + 2 >= text.Length())
                {
                    result.Append(text[i]);
                    continue;
                }
                const char high = text[i + 1];
                const char low = text[i + 2];
                const auto nibble = [](char c) -> int {
                    if (c >= '0' && c <= '9') { return c - '0'; }
                    if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
                    if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
                    return -1;
                };
                const int highValue = nibble(high);
                const int lowValue = nibble(low);
                if (highValue < 0 || lowValue < 0)
                {
                    result.Append(text[i]);
                    continue;
                }
                result.Append(static_cast<char>((highValue << 4) | lowValue));
                i += 2;
            }
            return result;
        }
    }  // namespace Implementation

    // ========================================================================
    //  Hotp —— RFC 4226（基于计数器）
    // ========================================================================
    /// <summary>类型 <c>Hotp</c>：职责与用法见下列公开成员。</summary>
    class Hotp final
    {
    public:
        /// <summary>默认口令位数（RFC 4226 推荐 6）。</summary>
        static constexpr int DefaultDigits = 6;
        /// <summary>验证时允许的最大前瞻窗口（RFC 4226 7.4 节建议 9）。</summary>
        static constexpr UInt64 MaxLookAhead = 64;

        /// <summary>构造 <c>Hotp</c>：按参数初始化实例。</summary>
        Hotp() = delete;

        /// <summary>计算指定计数器的 HOTP 整数值（对 10^digits 取模之后）。</summary>
        /// <param name="secret">共享密钥字节。</param>
        /// <param name="secretLength">密钥字节数。</param>
        /// <param name="counter">8 字节大端计数器。</param>
        /// <param name="digits">口令位数（1..8）。</param>
        /// <returns>口令整数值。</returns>
        [[nodiscard]] static UInt32 Compute(const Byte* secret, SizeType secretLength,
                                            UInt64 counter, int digits = DefaultDigits)
        {
            const UInt32 truncated = Implementation::DynamicTruncate(OtpHashMode::Sha1,
                                                                     secret, secretLength, counter);
            return truncated % Implementation::Pow10(digits);
        }

        /// <summary>计算指定计数器的 HOTP 文本（左侧补零到 digits 位）。</summary>
        /// <param name="secret">共享密钥字节。</param>
        /// <param name="secretLength">密钥字节数。</param>
        /// <param name="counter">8 字节大端计数器。</param>
        /// <param name="digits">口令位数（1..8）。</param>
        /// <returns>口令文本。</returns>
        [[nodiscard]] static String ComputeText(const Byte* secret, SizeType secretLength,
                                                UInt64 counter, int digits = DefaultDigits)
        {
            return Implementation::FormatCode(Compute(secret, secretLength, counter, digits), digits);
        }

        /// <summary>验证口令文本；允许在 lookAhead 窗口内重同步（RFC 4226 7.4）。</summary>
        /// <param name="secret">共享密钥字节。</param>
        /// <param name="secretLength">密钥字节数。</param>
        /// <param name="code">待验证口令文本。</param>
        /// <param name="counter">当前计数器。</param>
        /// <param name="digits">口令位数。</param>
        /// <param name="lookAhead">允许前瞻的步数（0 表示只比对 counter 本身）。</param>
        /// <param name="matchedCounter">验证成功时输出实际命中的计数器（应写回服务端状态）。</param>
        /// <returns>验证是否成功。</returns>
        [[nodiscard]] static bool TryVerify(const Byte* secret, SizeType secretLength,
                                            const StringView& code, UInt64 counter,
                                            int digits = DefaultDigits, UInt64 lookAhead = 0,
                                            UInt64* matchedCounter = nullptr)
        {
            if (digits < 1 || digits > 8 || lookAhead > MaxLookAhead)
            {
                return false;
            }
            UInt32 expected = 0;
            if (!Implementation::TryParseCodeText(code, digits, expected))
            {
                return false;
            }
            // 固定做 lookAhead+1 次 HMAC，把"是否命中"抹平成常数时间
            bool found = false;
            UInt64 hit = counter;
            for (UInt64 offset = 0; offset <= lookAhead; ++offset)
            {
                const UInt32 truncated = Implementation::DynamicTruncate(OtpHashMode::Sha1,
                                                                         secret, secretLength,
                                                                         counter + offset);
                const UInt32 candidate = truncated % Implementation::Pow10(digits);
                const bool matches = (candidate == expected);
                if (matches && !found)
                {
                    found = true;
                    hit = counter + offset;
                }
            }
            if (found && matchedCounter != nullptr)
            {
                *matchedCounter = hit;
            }
            return found;
        }
    };

    // ========================================================================
    //  Totp —— RFC 6238（基于时间，支持 SHA-1 / SHA-256 / SHA-512）
    // ========================================================================
    /// <summary>类型 <c>Totp</c>：职责与用法见下列公开成员。</summary>
    class Totp final
    {
    public:
        /// <summary>默认时间步长（秒）。</summary>
        static constexpr Int64 DefaultPeriodSeconds = 30;
        /// <summary>默认起始时间 T0（Unix 秒，RFC 规定 0）。</summary>
        static constexpr Int64 DefaultStartTime = 0;
        /// <summary>默认口令位数（RFC 6238 向量用 8，生态常用 6；这里取 6）。</summary>
        static constexpr int DefaultDigits = 6;
        /// <summary>默认验证窗口（允许 ±1 个步长的时钟漂移）。</summary>
        static constexpr Int64 DefaultWindowSteps = 1;

        /// <summary>构造 <c>Totp</c>：按参数初始化实例。</summary>
        Totp() = delete;

        /// <summary>计算指定时刻的 TOTP 整数值。</summary>
        /// <param name="secret">共享密钥字节。</param>
        /// <param name="secretLength">密钥字节数。</param>
        /// <param name="unixTimeSeconds">Unix 时间（秒）。</param>
        /// <param name="mode">摘要算法。</param>
        /// <param name="digits">口令位数（1..8）。</param>
        /// <param name="period">时间步长（秒，必须为正）。</param>
        /// <returns>口令整数值。</returns>
        [[nodiscard]] static UInt32 Compute(const Byte* secret, SizeType secretLength,
                                            Int64 unixTimeSeconds,
                                            OtpHashMode mode = OtpHashMode::Sha1,
                                            int digits = DefaultDigits,
                                            Int64 period = DefaultPeriodSeconds)
        {
            if (period <= 0 || digits < 1 || digits > 8)
            {
                return 0;
            }
            const Int64 steps = TimeStep(unixTimeSeconds, period);
            if (steps < 0)
            {
                return 0;
            }
            const UInt32 truncated = Implementation::DynamicTruncate(mode, secret, secretLength,
                                                                     static_cast<UInt64>(steps));
            return truncated % Implementation::Pow10(digits);
        }

        /// <summary>计算指定时刻的 TOTP 文本（左侧补零）。</summary>
        /// <param name="secret">共享密钥字节。</param>
        /// <param name="secretLength">密钥字节数。</param>
        /// <param name="unixTimeSeconds">Unix 时间（秒）。</param>
        /// <param name="mode">摘要算法。</param>
        /// <param name="digits">口令位数（1..8）。</param>
        /// <param name="period">时间步长（秒）。</param>
        /// <returns>口令文本。</returns>
        [[nodiscard]] static String ComputeText(const Byte* secret, SizeType secretLength,
                                                Int64 unixTimeSeconds,
                                                OtpHashMode mode = OtpHashMode::Sha1,
                                                int digits = DefaultDigits,
                                                Int64 period = DefaultPeriodSeconds)
        {
            return Implementation::FormatCode(
                Compute(secret, secretLength, unixTimeSeconds, mode, digits, period), digits);
        }

        /// <summary>验证口令文本；允许 ±windowSteps 个步长的时钟漂移。</summary>
        /// <param name="secret">共享密钥字节。</param>
        /// <param name="secretLength">密钥字节数。</param>
        /// <param name="code">待验证口令文本。</param>
        /// <param name="unixTimeSeconds">当前 Unix 时间（秒）。</param>
        /// <param name="mode">摘要算法。</param>
        /// <param name="digits">口令位数。</param>
        /// <param name="period">时间步长（秒）。</param>
        /// <param name="windowSteps">允许的漂移步数（非负）。</param>
        /// <param name="matchedTime">验证成功时输出实际命中的时间（秒）。</param>
        /// <returns>验证是否成功。</returns>
        [[nodiscard]] static bool TryVerify(const Byte* secret, SizeType secretLength,
                                            const StringView& code, Int64 unixTimeSeconds,
                                            OtpHashMode mode = OtpHashMode::Sha1,
                                            int digits = DefaultDigits,
                                            Int64 period = DefaultPeriodSeconds,
                                            Int64 windowSteps = DefaultWindowSteps,
                                            Int64* matchedTime = nullptr)
        {
            if (period <= 0 || digits < 1 || digits > 8 || windowSteps < 0 || windowSteps > 64)
            {
                return false;
            }
            UInt32 expected = 0;
            if (!Implementation::TryParseCodeText(code, digits, expected))
            {
                return false;
            }
            const Int64 center = TimeStep(unixTimeSeconds, period);
            bool found = false;
            Int64 hitStep = center;
            for (Int64 offset = -windowSteps; offset <= windowSteps; ++offset)
            {
                const Int64 step = center + offset;
                if (step < 0)
                {
                    continue;
                }
                const UInt32 truncated = Implementation::DynamicTruncate(mode, secret, secretLength,
                                                                         static_cast<UInt64>(step));
                const UInt32 candidate = truncated % Implementation::Pow10(digits);
                const bool matches = (candidate == expected);
                if (matches && !found)
                {
                    found = true;
                    hitStep = step;
                }
            }
            if (found && matchedTime != nullptr)
            {
                *matchedTime = hitStep * period;
            }
            return found;
        }

        /// <summary>当前步长内剩余秒数（倒计时用；period &lt;= 0 时返回 0）。</summary>
        /// <param name="unixTimeSeconds">Unix 时间（秒）。</param>
        /// <param name="period">时间步长（秒）。</param>
        /// <returns>距离下一个步长开始的秒数。</returns>
        [[nodiscard]] static Int64 RemainingSeconds(Int64 unixTimeSeconds,
                                                    Int64 period = DefaultPeriodSeconds) noexcept
        {
            if (period <= 0)
            {
                return 0;
            }
            const Int64 remainder = unixTimeSeconds % period;
            // 余 0 表示新窗口刚开始，剩余时间等于整个周期（与验证器 UI 一致）
            return (remainder == 0) ? period : (period - remainder);
        }

        /// <summary>把 Unix 时间换算成步数 T = (t - T0) / period。</summary>
        /// <param name="unixTimeSeconds">Unix 时间（秒）。</param>
        /// <param name="period">时间步长（秒）。</param>
        /// <returns>步数；时间早于 T0 时返回负值。</returns>
        [[nodiscard]] static Int64 TimeStep(Int64 unixTimeSeconds, Int64 period) noexcept
        {
            return unixTimeSeconds / period;   // DefaultStartTime 固定为 0
        }
    };

    // ========================================================================
    //  OtpSecret —— 密钥生成与 Base32 编解码便捷封装
    // ========================================================================
    /// <summary>类型 <c>OtpSecret</c>：职责与用法见下列公开成员。</summary>
    class OtpSecret final
    {
    public:
        /// <summary>推荐的密钥字节数（RFC 4226 4 节：至少 16 字节，推荐 20+）。</summary>
        static constexpr SizeType RecommendedBytes = 20;

        /// <summary>构造 <c>OtpSecret</c>：按参数初始化实例。</summary>
        OtpSecret() = delete;

        /// <summary>用系统安全随机数生成共享密钥。</summary>
        /// <param name="byteCount">密钥字节数（默认 20）。</param>
        /// <returns>密钥字节序列。</returns>
        [[nodiscard]] static Collections::List<Byte> Generate(SizeType byteCount = RecommendedBytes)
        {
            Collections::List<Byte> secret;
            secret.Resize(byteCount, static_cast<Byte>(0));
            SystemRandom::FillBytes(secret.Data(), byteCount);
            return secret;
        }

        /// <summary>把密钥编码成 otpauth:// URI 使用的 Base32 文本（无填充）。</summary>
        /// <param name="secret">密钥字节。</param>
        /// <param name="length">密钥字节数。</param>
        /// <returns>Base32 文本。</returns>
        [[nodiscard]] static String EncodeBase32(const Byte* secret, SizeType length)
        {
            return Base32::Encode(secret, length, false);
        }

        /// <summary>解析 Base32 文本（自动忽略大小写与填充）。</summary>
        /// <param name="text">Base32 文本。</param>
        /// <param name="output">输出密钥字节。</param>
        /// <returns>是否解析成功。</returns>
        [[nodiscard]] static bool TryDecodeBase32(const StringView& text, Collections::List<Byte>& output)
        {
            return Base32::Decode(text.Data(), text.Length(), output);
        }
    };

    // ========================================================================
    //  OtpAuthUri —— otpauth:// 迁移 URI（Google Authenticator 兼容）
    // ========================================================================

    /// <summary>otpauth:// URI 解析结果。</summary>
    struct OtpAuthInfo
    {
        /// <summary>true 为 totp，false 为 hotp。</summary>
        bool IsTotp = true;
        /// <summary>标签（"Issuer:Account" 或裸账户名，已做百分号解码）。</summary>
        String Label;
        /// <summary>签发方（issuer 参数；缺失时回退到标签前缀）。</summary>
        String Issuer;
        /// <summary>账户名（标签冒号之后的部分；无冒号即整段标签）。</summary>
        String Account;
        /// <summary>Base32 密钥文本（原样保存）。</summary>
        String Secret;
        /// <summary>口令位数。</summary>
        int Digits = 6;
        /// <summary>TOTP 时间步长（秒）；HOTP 忽略。</summary>
        Int64 Period = Totp::DefaultPeriodSeconds;
        /// <summary>摘要算法。</summary>
        OtpHashMode Mode = OtpHashMode::Sha1;
        /// <summary>HOTP 初始计数器（totp 忽略）。</summary>
        UInt64 Counter = 0;
    };

    /// <summary>类型 <c>OtpAuthUri</c>：职责与用法见下列公开成员。</summary>
    class OtpAuthUri final
    {
    public:
        /// <summary>构造 <c>OtpAuthUri</c>：按参数初始化实例。</summary>
        OtpAuthUri() = delete;

        /// <summary>构造 otpauth:// URI。</summary>
        /// <param name="isTotp">true 为 totp，false 为 hotp。</param>
        /// <param name="issuer">签发方名称（会同时写进标签与 issuer 参数）。</param>
        /// <param name="account">账户名（如邮箱）。</param>
        /// <param name="base32Secret">Base32 密钥文本。</param>
        /// <param name="digits">口令位数。</param>
        /// <param name="period">TOTP 时间步长（秒）。</param>
        /// <param name="mode">摘要算法。</param>
        /// <param name="counter">HOTP 初始计数器（isTotp=false 时使用）。</param>
        /// <returns>形如 <c>otpauth://totp/Issuer:Account?secret=...&amp;issuer=...</c> 的 URI 文本。</returns>
        [[nodiscard]] static String Build(bool isTotp, const StringView& issuer,
                                          const StringView& account,
                                          const StringView& base32Secret,
                                          int digits = Totp::DefaultDigits,
                                          Int64 period = Totp::DefaultPeriodSeconds,
                                          OtpHashMode mode = OtpHashMode::Sha1,
                                          UInt64 counter = 0)
        {
            String result(isTotp ? "otpauth://totp/" : "otpauth://hotp/");
            if (!issuer.IsEmpty())
            {
                result.Append(Implementation::PercentEncode(issuer));
                result.Append(':');
            }
            result.Append(Implementation::PercentEncode(account));
            result.Append("?secret=");
            result.Append(base32Secret);
            if (!issuer.IsEmpty())
            {
                result.Append("&issuer=");
                result.Append(Implementation::PercentEncode(issuer));
            }
            if (mode != OtpHashMode::Sha1)
            {
                result.Append("&algorithm=");
                result.Append(AlgorithmName(mode));
            }
            if (digits != Totp::DefaultDigits)
            {
                result.Append("&digits=");
                Implementation::AppendDecimal(result, digits);
            }
            if (isTotp && period != Totp::DefaultPeriodSeconds)
            {
                result.Append("&period=");
                Implementation::AppendDecimal(result, period);
            }
            if (!isTotp)
            {
                result.Append("&counter=");
                Implementation::AppendDecimal(result, static_cast<Int64>(counter));
            }
            return result;
        }

        /// <summary>解析 otpauth:// URI；不识别的算法/参数组合返回 false。</summary>
        /// <param name="uri">URI 文本。</param>
        /// <param name="info">输出解析结果。</param>
        /// <returns>是否解析成功。</returns>
        [[nodiscard]] static bool TryParse(const StringView& uri, OtpAuthInfo& info)
        {
            const StringView scheme("otpauth://");
            if (uri.Length() < scheme.Length() || uri.SubView(0, scheme.Length()) != scheme)
            {
                return false;
            }
            StringView rest = uri.SubView(scheme.Length(), uri.Length() - scheme.Length());

            // type 段（totp / hotp），后面必须跟 '/'
            const SizeType slash = rest.IndexOf('/');
            if (slash == StringView::NPos || slash == 0)
            {
                return false;
            }
            const StringView type = rest.SubView(0, slash);
            if (type == "totp")
            {
                info.IsTotp = true;
            }
            else if (type == "hotp")
            {
                info.IsTotp = false;
            }
            else
            {
                return false;
            }
            rest = rest.SubView(slash + 1, rest.Length() - slash - 1);

            // 标签段与查询段
            StringView label = rest;
            StringView query;
            const SizeType question = rest.IndexOf('?');
            if (question != StringView::NPos)
            {
                label = rest.SubView(0, question);
                query = rest.SubView(question + 1, rest.Length() - question - 1);
            }
            info.Label = Implementation::PercentDecode(label);

            // 标签 "Issuer:Account" → Issuer / Account
            const SizeType colon = info.Label.IndexOf(':');
            if (colon != InvalidIndex && colon > 0 && colon + 1 < info.Label.Length())
            {
                info.Issuer = String(info.Label.SubView(0, colon));
                info.Account = String(info.Label.SubView(colon + 1,
                                                         info.Label.Length() - colon - 1));
            }
            else
            {
                info.Issuer = String();
                info.Account = info.Label;
            }

            // 默认值
            info.Digits = Totp::DefaultDigits;
            info.Period = Totp::DefaultPeriodSeconds;
            info.Mode = OtpHashMode::Sha1;
            info.Counter = 0;
            info.Secret = String();

            // 逐个解析 &key=value
            SizeType cursor = 0;
            while (cursor <= query.Length())
            {
                const SizeType found = query.SubView(cursor).IndexOf('&');
                SizeType end = (found == StringView::NPos) ? query.Length() : (cursor + found);
                if (end > cursor)
                {
                    const StringView pair = query.SubView(cursor, end - cursor);
                    const SizeType equals = pair.IndexOf('=');
                    if (equals != StringView::NPos)
                    {
                        const StringView key = pair.SubView(0, equals);
                        const StringView value = pair.SubView(equals + 1, pair.Length() - equals - 1);
                        ApplyParameter(info, key, value);
                    }
                }
                if (end == query.Length())
                {
                    break;
                }
                cursor = end + 1;
            }

            if (info.Secret.IsEmpty())
            {
                return false;
            }
            return true;
        }

    private:
        /// <summary>OtpHashMode 的 URI 文本名称。</summary>
        /// <param name="mode">摘要算法。</param>
        /// <returns>"SHA1" / "SHA256" / "SHA512"。</returns>
        [[nodiscard]] static const char* AlgorithmName(OtpHashMode mode) noexcept
        {
            switch (mode)
            {
            case OtpHashMode::Sha256:
                return "SHA256";
            case OtpHashMode::Sha512:
                return "SHA512";
            case OtpHashMode::Sha1:
            default:
                return "SHA1";
            }
        }

        /// <summary>解析算法名称文本（大小写不敏感）。</summary>
        /// <param name="text">算法名称。</param>
        /// <param name="mode">输出算法。</param>
        /// <returns>是否识别。</returns>
        [[nodiscard]] static bool TryParseAlgorithm(const StringView& text, OtpHashMode& mode)
        {
            if (text == "SHA1" || text == "sha1" || text == "SHA-1" || text == "sha-1")
            {
                mode = OtpHashMode::Sha1;
                return true;
            }
            if (text == "SHA256" || text == "sha256" || text == "SHA-256" || text == "sha-256")
            {
                mode = OtpHashMode::Sha256;
                return true;
            }
            if (text == "SHA512" || text == "sha512" || text == "SHA-512" || text == "sha-512")
            {
                mode = OtpHashMode::Sha512;
                return true;
            }
            return false;
        }

        /// <summary>解析无符号十进制文本。</summary>
        /// <param name="text">数字文本。</param>
        /// <param name="value">输出整数。</param>
        /// <returns>是否全部为数字且非空。</returns>
        [[nodiscard]] static bool TryParseUInt64(const StringView& text, Int64& value)
        {
            if (text.IsEmpty())
            {
                return false;
            }
            Int64 parsed = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char current = text[i];
                if (current < '0' || current > '9')
                {
                    return false;
                }
                parsed = parsed * 10 + (current - '0');
            }
            value = parsed;
            return true;
        }

        /// <summary>把单个查询参数写入 OtpAuthInfo。</summary>
        /// <param name="info">目标解析结果。</param>
        /// <param name="key">参数名。</param>
        /// <param name="value">参数值（未解码）。</param>
        static void ApplyParameter(OtpAuthInfo& info, const StringView& key, const StringView& value)
        {
            if (key == "secret")
            {
                info.Secret = Implementation::PercentDecode(value);
            }
            else if (key == "issuer")
            {
                info.Issuer = Implementation::PercentDecode(value);
            }
            else if (key == "algorithm")
            {
                OtpHashMode mode = OtpHashMode::Sha1;
                if (TryParseAlgorithm(value, mode))
                {
                    info.Mode = mode;
                }
            }
            else if (key == "digits")
            {
                Int64 parsed = 0;
                if (TryParseUInt64(value, parsed) && parsed >= 1 && parsed <= 8)
                {
                    info.Digits = static_cast<int>(parsed);
                }
            }
            else if (key == "period")
            {
                Int64 parsed = 0;
                if (TryParseUInt64(value, parsed) && parsed > 0)
                {
                    info.Period = parsed;
                }
            }
            else if (key == "counter")
            {
                Int64 parsed = 0;
                if (TryParseUInt64(value, parsed) && parsed >= 0)
                {
                    info.Counter = static_cast<UInt64>(parsed);
                }
            }
        }
    };
}  // namespace ASL::Cryptography
