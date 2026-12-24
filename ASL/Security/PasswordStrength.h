#pragma once

/// <summary>
/// ASL/Security/PasswordStrength.h —— 口令强度评估（header-only、无正则、无状态）。
/// </summary>
/// <remarks>
/// 估算模型：先按字符类别累加字符集大小 pool（小写 26 / 大写 26 / 数字 10 /
/// ASCII 符号 32 / 其余字符按出现过的不同码点数累加），再用
/// length * log2(pool) 得到熵；length 与码点统计均按 UTF-8 码点计算，
/// 非 ASCII 字符不会被误当成多个字符。命中常见弱口令表或包含连续序列
/// （如 1234、abcd）时按系数降低熵并写入告警；长度不足 8 只告警。
/// 最后按熵阈值 28 / 36 / 60 / 80 映射到 0..4 级。空密码直接返回 0 分。
/// 本头只依赖 Core/Types.h、String.h、Collections/List.h 与标准库 cmath，
/// 可单独包含通过编译。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

#include <cmath>

namespace ASL::Security
{
    /// <summary>口令强度评估结果。</summary>
    struct PasswordStrengthResult final
    {
        /// <summary>估算熵（比特），已计入弱口令/连续序列的降权；空密码为 0。</summary>
        double EntropyBits = 0;

        /// <summary>强度等级，0..4，依次对应 VeryWeak / Weak / Fair / Strong / VeryStrong。</summary>
        UInt32 Score = 0;

        /// <summary>强度标签：VeryWeak / Weak / Fair / Strong / VeryStrong。</summary>
        String Label;

        /// <summary>告警列表：空密码、长度不足、常见弱口令、连续序列、重复字符。</summary>
        Collections::List<String> Warnings;
    };

    /// <summary>
    /// 口令强度评估器：纯函数式，无内部状态，不依赖正则表达式。
    /// </summary>
    /// <remarks>
    /// 调用 <see cref="Evaluate"/> 即可得到一条完整结果；所有辅助过程均为私有静态函数，
    /// 不引入任何全局可变状态，可安全地在多线程中并发调用。
    /// </remarks>
    class PasswordStrength final
    {
    public:
        /// <summary>评估给定口令的强度。</summary>
        /// <param name="password">待评估口令的 UTF-8 只读视图。</param>
        /// <returns>包含熵、分数、标签与告警的结果。</returns>
        [[nodiscard]] static PasswordStrengthResult Evaluate(StringView password)
        {
            static const char* labels[] = {"VeryWeak", "Weak", "Fair", "Strong", "VeryStrong"};
            PasswordStrengthResult result;

            if (password.IsEmpty())
            {
                result.Label = String(labels[0]);
                result.Warnings.PushBack(String("Password is empty."));
                return result;
            }

            SizeType length = 0;
            bool hasLower = false;
            bool hasUpper = false;
            bool hasDigit = false;
            bool hasSymbol = false;
            bool allSame = true;
            UInt32 firstCodePoint = 0;
            Collections::List<UInt32> otherCodePoints;
            String normalized;

            const SizeType passwordLength = password.Length();
            for (SizeType index = 0; index < passwordLength;)
            {
                SizeType consumed = 1;
                const UInt32 codePoint = DecodeCodePoint(password.Data() + index,
                                                         password.Length() - index, consumed);
                if (length == 0)
                {
                    firstCodePoint = codePoint;
                }
                else if (codePoint != firstCodePoint)
                {
                    allSame = false;
                }

                if (codePoint < 0x80)
                {
                    normalized.PushBack(static_cast<char>(ToLowerAscii(codePoint)));
                }
                else
                {
                    for (SizeType offset = 0; offset < consumed; ++offset)
                    {
                        normalized.PushBack(password.Data()[index + offset]);
                    }
                }

                if (codePoint >= 'a' && codePoint <= 'z')
                {
                    hasLower = true;
                }
                else if (codePoint >= 'A' && codePoint <= 'Z')
                {
                    hasUpper = true;
                }
                else if (codePoint >= '0' && codePoint <= '9')
                {
                    hasDigit = true;
                }
                else if (IsAsciiSymbol(codePoint))
                {
                    hasSymbol = true;
                }
                else if (!otherCodePoints.Contains(codePoint))
                {
                    otherCodePoints.Add(codePoint);
                }

                ++length;
                index += consumed;
            }

            UInt32 pool = 0;
            if (hasLower)
            {
                pool += 26;
            }
            if (hasUpper)
            {
                pool += 26;
            }
            if (hasDigit)
            {
                pool += 10;
            }
            if (hasSymbol)
            {
                pool += 32;
            }
            pool += static_cast<UInt32>(otherCodePoints.Count());
            if (pool < 1)
            {
                pool = 1;
            }

            double entropy = static_cast<double>(length) * std::log2(static_cast<double>(pool));

            const bool weak = IsCommonWeakPassword(normalized);
            const bool sequential = HasConsecutiveSequence(normalized);
            if (weak || sequential)
            {
                entropy *= 0.5;
            }
            if (weak)
            {
                result.Warnings.PushBack(String("Password matches a common weak password."));
            }
            if (sequential)
            {
                result.Warnings.PushBack(String("Password contains a consecutive sequence."));
            }
            if (length >= 4 && allSame)
            {
                result.Warnings.PushBack(String("Password consists of repeated characters."));
            }
            if (length < 8)
            {
                result.Warnings.PushBack(String("Password is shorter than 8 characters."));
            }

            result.EntropyBits = entropy;
            if (entropy < 28.0)
            {
                result.Score = 0;
            }
            else if (entropy < 36.0)
            {
                result.Score = 1;
            }
            else if (entropy < 60.0)
            {
                result.Score = 2;
            }
            else if (entropy < 80.0)
            {
                result.Score = 3;
            }
            else
            {
                result.Score = 4;
            }
            result.Label = String(labels[result.Score]);
            return result;
        }

    private:
        /// <summary>解码一个 UTF-8 码点；非法序列按单字节处理，保证推进。</summary>
        /// <param name="data">当前字节位置。</param>
        /// <param name="available">剩余可用字节数。</param>
        /// <param name="consumed">输出实际消耗字节数，至少为 1。</param>
        /// <returns>解码出的码点值。</returns>
        static UInt32 DecodeCodePoint(const char* data, SizeType available, SizeType& consumed) noexcept
        {
            const unsigned char* bytes = reinterpret_cast<const unsigned char*>(data);
            const unsigned char b0 = bytes[0];
            if (b0 < 0x80)
            {
                consumed = 1;
                return static_cast<UInt32>(b0);
            }
            if ((b0 & 0xE0) == 0xC0 && available >= 2 && (bytes[1] & 0xC0) == 0x80)
            {
                consumed = 2;
                return (static_cast<UInt32>(b0 & 0x1F) << 6) |
                       static_cast<UInt32>(bytes[1] & 0x3F);
            }
            if ((b0 & 0xF0) == 0xE0 && available >= 3 &&
                (bytes[1] & 0xC0) == 0x80 && (bytes[2] & 0xC0) == 0x80)
            {
                consumed = 3;
                return (static_cast<UInt32>(b0 & 0x0F) << 12) |
                       (static_cast<UInt32>(bytes[1] & 0x3F) << 6) |
                       static_cast<UInt32>(bytes[2] & 0x3F);
            }
            if ((b0 & 0xF8) == 0xF0 && available >= 4 &&
                (bytes[1] & 0xC0) == 0x80 && (bytes[2] & 0xC0) == 0x80 &&
                (bytes[3] & 0xC0) == 0x80)
            {
                consumed = 4;
                return (static_cast<UInt32>(b0 & 0x07) << 18) |
                       (static_cast<UInt32>(bytes[1] & 0x3F) << 12) |
                       (static_cast<UInt32>(bytes[2] & 0x3F) << 6) |
                       static_cast<UInt32>(bytes[3] & 0x3F);
            }
            consumed = 1;
            return static_cast<UInt32>(b0);
        }

        /// <summary>把 ASCII 大写字母折叠为小写，其余码点原样返回。</summary>
        /// <param name="codePoint">输入码点。</param>
        /// <returns>折叠后的码点。</returns>
        static UInt32 ToLowerAscii(UInt32 codePoint) noexcept
        {
            return (codePoint >= 'A' && codePoint <= 'Z') ? (codePoint + 32) : codePoint;
        }

        /// <summary>判定是否为 32 个 ASCII 标点符号之一。</summary>
        /// <param name="codePoint">输入码点。</param>
        /// <returns>是符号则为 true。</returns>
        static bool IsAsciiSymbol(UInt32 codePoint) noexcept
        {
            return (codePoint >= 0x21 && codePoint <= 0x2F) ||
                   (codePoint >= 0x3A && codePoint <= 0x40) ||
                   (codePoint >= 0x5B && codePoint <= 0x60) ||
                   (codePoint >= 0x7B && codePoint <= 0x7E);
        }

        /// <summary>把字母/数字映射为连续序号，供序列检测使用。</summary>
        /// <param name="value">ASCII 字节。</param>
        /// <returns>数字 0..9 或字母 10..35；非字母数字返回 -1。</returns>
        static int SequenceValue(unsigned char value) noexcept
        {
            if (value >= '0' && value <= '9')
            {
                return static_cast<int>(value - '0');
            }
            if (value >= 'a' && value <= 'z')
            {
                return 10 + static_cast<int>(value - 'a');
            }
            if (value >= 'A' && value <= 'Z')
            {
                return 10 + static_cast<int>(value - 'A');
            }
            return -1;
        }

        /// <summary>检测长度至少为 4 的递增或递减连续字母/数字串。</summary>
        /// <param name="text">已折叠为小写的口令文本。</param>
        /// <returns>发现连续序列则为 true。</returns>
        static bool HasConsecutiveSequence(const String& text) noexcept
        {
            for (SizeType start = 0; start + 3 < text.Length(); ++start)
            {
                const int first = SequenceValue(static_cast<unsigned char>(text[start]));
                if (first < 0)
                {
                    continue;
                }
                const int steps[2] = {1, -1};
                for (SizeType stepIndex = 0; stepIndex < 2; ++stepIndex)
                {
                    bool matches = true;
                    for (SizeType offset = 1; offset < 4; ++offset)
                    {
                        const int next = SequenceValue(
                            static_cast<unsigned char>(text[start + offset]));
                        if (next != first + steps[stepIndex] * static_cast<int>(offset))
                        {
                            matches = false;
                            break;
                        }
                    }
                    if (matches)
                    {
                        return true;
                    }
                }
            }
            return false;
        }

        /// <summary>在小写化的口令上做常见弱口令表的精确匹配。</summary>
        /// <param name="normalized">已折叠为小写的口令文本。</param>
        /// <returns>命中弱口令表则为 true。</returns>
        static bool IsCommonWeakPassword(const String& normalized) noexcept
        {
            static const char* weakPasswords[] = {
                "password", "password1", "password123", "passw0rd", "p@ssw0rd",
                "123456", "1234567", "12345678", "123456789", "1234567890",
                "12345", "1234", "654321", "111111", "000000", "666666",
                "888888", "qwerty", "qwerty123", "qwertyuiop", "asdfgh",
                "asdfghjkl", "zaq12wsx", "1q2w3e4r", "1qaz2wsx", "abc123",
                "abcabc", "admin", "admin123", "root", "toor", "test",
                "guest", "user", "changeme", "secret", "master", "letmein",
                "welcome", "iloveyou", "monkey", "dragon", "sunshine",
                "princess", "football", "baseball", "trustno1", "hello",
                "freedom", "whatever"
            };
            for (SizeType index = 0; index < sizeof(weakPasswords) / sizeof(weakPasswords[0]); ++index)
            {
                if (normalized.Equals(weakPasswords[index]))
                {
                    return true;
                }
            }
            return false;
        }
    };
}
