#pragma once

// ============================================================================
//  ASL/Security/PasswordHasher.h
//  口令哈希的完整封装：加盐、PBKDF2-SHA256、PHC 编码、恒定时间校验、重哈希判定
//
//  为什么不能直接存 SHA256(password)
//  --------------------------------------------------------------------------
//  1. 没有盐：相同口令得到相同摘要，彩虹表一击即中；
//  2. 没有代价：SHA256 每秒能算几亿次，离线爆破几乎免费；
//  3. 无法升级：算法或迭代次数变了以后，老摘要没有标记可以识别。
//  本模块把这三件事一起解决：每条记录自带随机盐与参数，验证时按记录里的
//  参数重算，从而可以在不停机的情况下逐步提高强度。
//
//  记录格式（PHC 风格）
//  --------------------------------------------------------------------------
//      $pbkdf2-sha256$i=100000,l=32$<salt-base64>$<hash-base64>
//
//    * i = 迭代次数，l = 派生字节数；
//    * 盐与摘要用标准 Base64（含填充），因为 Base64 字母表不含 '$'，
//      解析时可以安全地按 '$' 切分；
//    * 参数写在记录里，所以老记录永远能验证，新记录可以用更高强度。
//
//  设计
//  --------------------------------------------------------------------------
//  * 盐由 `SystemRandom::FillBytes` 产生（操作系统熵源），长度默认 16 字节；
//  * 比较摘要时用**恒定时间**比较，避免按字节提前返回泄露前缀信息；
//  * `Verify` 解析失败一律返回 false，不区分"格式错"与"口令错"，
//    避免把内部状态暴露给攻击者；
//  * `NeedsRehash` 在参数低于当前策略时返回 true，调用方据此静默升级；
//  * 同时支持 Argon2（RFC 9106）：Argon2id/i/d 的 PHC 记录以 `$argon2` 开头，
//    `Verify` 会按前缀自动分派，因此老 PBKDF2 记录与新 Argon2 记录可以共存；
//  * bcrypt 仍未实现（需要 Blowfish 的昂贵密钥编排），但格式留了算法标识位，
//    将来加新算法不会破坏老记录。
// ============================================================================

#include "../Buffers/Text/Base64.h"
#include "../Core/Types.h"
#include "../Cryptography/Argon2.h"
#include "../Cryptography/Encoding.h"
#include "../Cryptography/Hash.h"
#include "../Cryptography/Random.h"
#include "../String.h"

namespace ASL::Security
{
    /// <summary>口令哈希参数。</summary>
    struct PasswordHashOptions final
    {
        /// <summary>PBKDF2 迭代次数，默认 100000（OWASP 2023 的 SHA256 下限）。</summary>
        UInt32 Iterations = 100000;
        /// <summary>盐长度（字节），默认 16。</summary>
        SizeType SaltBytes = 16;
        /// <summary>派生密钥长度（字节），默认 32（等于 SHA256 摘要长度）。</summary>
        SizeType HashBytes = 32;
    };

    /// <summary>口令哈希与校验。</summary>
    class PasswordHasher final
    {
    private:
        /// <summary>算法标识（写进记录的第一段）。</summary>
        static const char* AlgorithmName() noexcept { return "pbkdf2-sha256"; }

        /// <summary>恒定时间比较两个字节序列，长度不同直接返回 false。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <param name="length">字节数。</param>
        /// <returns>完全相同时 true。</returns>
        [[nodiscard]] static bool FixedTimeEquals(const Byte* left, const Byte* right,
                                                  SizeType length) noexcept
        {
            Byte difference = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                difference = static_cast<Byte>(difference | (left[index] ^ right[index]));
            }
            return difference == 0;
        }

        /// <summary>把无符号整数追加到字符串。</summary>
        /// <param name="target">目标串。</param>
        /// <param name="value">数值。</param>
        static void AppendNumber(String& target, UInt64 value)
        {
            char buffer[24] = {};
            int length = 0;
            if (value == 0)
            {
                buffer[length++] = '0';
            }
            while (value > 0)
            {
                buffer[length++] = static_cast<char>('0' + (value % 10));
                value /= 10;
            }
            while (length > 0)
            {
                target.PushBack(buffer[--length]);
            }
        }

        /// <summary>解析形如 <c>key=value</c> 的参数段。</summary>
        /// <param name="text">参数段。</param>
        /// <param name="iterations">输出迭代次数。</param>
        /// <param name="hashBytes">输出派生长度。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool ParseParameters(const String& text, UInt32& iterations,
                                                  SizeType& hashBytes)
        {
            SizeType position = 0;
            bool sawIterations = false;
            bool sawLength = false;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                SizeType comma = position;
                while (comma < text.Length() && text[comma] != ',')
                {
                    ++comma;
                }
                const String token = text.SubString(position, comma - position);
                position = comma < text.Length() ? comma + 1 : text.Length();

                SizeType equals = 0;
                while (equals < token.Length() && token[equals] != '=')
                {
                    ++equals;
                }
                if (equals >= token.Length() || equals == 0)
                {
                    continue;
                }
                const String key = token.SubString(0, equals);
                const String rawValue = token.SubString(equals + 1, token.Length() - equals - 1);

                UInt64 parsed = 0;
                bool valid = !rawValue.IsEmpty();
                for (SizeType index = 0; index < rawValue.Length() && valid; ++index)
                {
                    const char character = rawValue[index];
                    if (character < '0' || character > '9')
                    {
                        valid = false;
                        break;
                    }
                    parsed = parsed * 10 + static_cast<UInt64>(character - '0');
                    if (parsed > 0xFFFFFFFFull)
                    {
                        valid = false;
                    }
                }
                if (!valid)
                {
                    return false;
                }
                if (key == String("i"))
                {
                    iterations = static_cast<UInt32>(parsed);
                    sawIterations = true;
                }
                else if (key == String("l"))
                {
                    hashBytes = static_cast<SizeType>(parsed);
                    sawLength = true;
                }
            }
            return sawIterations && sawLength && iterations > 0 && hashBytes > 0;
        }

        /// <summary>解析一条记录。</summary>
        /// <param name="encoded">记录文本。</param>
        /// <param name="options">输出参数。</param>
        /// <param name="salt">输出盐。</param>
        /// <param name="hash">输出摘要。</param>
        /// <returns>格式正确时 true。</returns>
        [[nodiscard]] static bool ParseRecord(const String& encoded, PasswordHashOptions& options,
                                              Collections::List<Byte>& salt,
                                              Collections::List<Byte>& hash)
        {
            // 期望形如 $algo$params$salt$hash
            if (encoded.Length() < 5 || encoded[0] != '$')
            {
                return false;
            }
            SizeType position = 1;
            String fields[4];
            int fieldCount = 0;
            while (position <= encoded.Length() && fieldCount < 4)
            {
                SizeType next = position;
                while (next < encoded.Length() && encoded[next] != '$')
                {
                    ++next;
                }
                fields[fieldCount++] = encoded.SubString(position, next - position);
                position = next + 1;
                if (next >= encoded.Length())
                {
                    break;
                }
            }
            if (fieldCount != 4)
            {
                return false;
            }
            if (fields[0] != String(AlgorithmName()))
            {
                return false;
            }
            UInt32 iterations = 0;
            SizeType hashBytes = 0;
            if (!ParseParameters(fields[1], iterations, hashBytes))
            {
                return false;
            }
            Collections::List<Byte> decodedSalt;
            Collections::List<Byte> decodedHash;
            const String& saltText = fields[2];
            const String& hashText = fields[3];
            if (!::ASL::Cryptography::Base64::Decode(saltText.Data(), saltText.Length(), decodedSalt))
            {
                return false;
            }
            if (!::ASL::Cryptography::Base64::Decode(hashText.Data(), hashText.Length(), decodedHash))
            {
                return false;
            }
            if (decodedHash.Count() != hashBytes || decodedSalt.Count() == 0)
            {
                return false;
            }
            options.Iterations = iterations;
            options.HashBytes = hashBytes;
            options.SaltBytes = decodedSalt.Count();
            salt = std::move(decodedSalt);
            hash = std::move(decodedHash);
            return true;
        }

    public:
        /// <summary>记录是否采用 Argon2 格式（PHC 字符串）。</summary>
        /// <param name="encoded">记录文本。</param>
        /// <returns>以 <c>$argon2</c> 开头时 true。</returns>
        [[nodiscard]] static bool IsArgon2Record(const String& encoded)
        {
            return encoded.Length() >= 7 && encoded.SubString(0, 7) == String("$argon2");
        }

        /// <summary>用 Argon2id 生成口令记录（PHC 字符串）。</summary>
        /// <param name="password">口令（UTF-8 原文）。</param>
        /// <param name="memoryKiB">内存开销（KiB），默认 64 MiB。</param>
        /// <param name="iterations">迭代轮数，默认 3。</param>
        /// <param name="parallelism">并行度，默认 4。</param>
        /// <returns>形如 <c>$argon2id$v=19$m=65536,t=3,p=4$salt$hash</c> 的记录；
        /// 参数非法或熵源失败时返回空串。</returns>
        [[nodiscard]] static String HashArgon2id(const String& password, UInt32 memoryKiB = 65536,
                                                 UInt32 iterations = 3,
                                                 UInt32 parallelism = 4)
        {
            ::ASL::Cryptography::Argon2Parameters parameters;
            parameters.Type = ::ASL::Cryptography::Argon2Type::Id;
            parameters.MemoryKiB = memoryKiB;
            parameters.Iterations = iterations;
            parameters.Parallelism = parallelism;
            parameters.TagLength = 32;
            Byte salt[16] = {};
            ::ASL::Cryptography::SystemRandom::FillBytes(salt, sizeof(salt));
            return ::ASL::Cryptography::Argon2::ToPhcString(password.Data(), password.Length(),
                                                            salt, sizeof(salt), parameters);
        }

        /// <summary>用默认参数生成口令记录。</summary>
        /// <param name="password">口令（UTF-8 原文）。</param>
        /// <returns>形如 <c>$pbkdf2-sha256$i=...$salt$hash</c> 的记录。</returns>
        [[nodiscard]] static String Hash(const String& password)
        {
            return Hash(password, PasswordHashOptions());
        }

        /// <summary>用指定参数生成口令记录。</summary>
        /// <param name="password">口令（UTF-8 原文）。</param>
        /// <param name="options">参数。</param>
        /// <returns>记录文本；参数非法时返回空串。</returns>
        [[nodiscard]] static String Hash(const String& password, const PasswordHashOptions& options)
        {
            if (options.Iterations == 0 || options.SaltBytes == 0 || options.HashBytes == 0)
            {
                return String();
            }
            Collections::List<Byte> salt;
            salt.Resize(options.SaltBytes);
            ::ASL::Cryptography::SystemRandom::FillBytes(salt.Data(), options.SaltBytes);

            Collections::List<Byte> derived;
            derived.Resize(options.HashBytes);
            ::ASL::Cryptography::Pbkdf2::Derive(password.Data(), password.Length(),
                                         salt.Data(), salt.Count(),
                                         options.Iterations, derived.Data(), derived.Count());

            String record = String("$");
            record = record + String(AlgorithmName()) + String("$i=");
            AppendNumber(record, options.Iterations);
            record.PushBack(',');
            record.PushBack('l');
            record.PushBack('=');
            AppendNumber(record, options.HashBytes);
            record.PushBack('$');
            record = record + ::ASL::Cryptography::Base64::Encode(salt.Data(), salt.Count());
            record.PushBack('$');
            record = record + ::ASL::Cryptography::Base64::Encode(derived.Data(), derived.Count());
            return record;
        }

        /// <summary>校验口令。</summary>
        /// <param name="password">口令原文。</param>
        /// <param name="encoded">记录文本。</param>
        /// <returns>匹配时 true；记录格式非法也返回 false。</returns>
        [[nodiscard]] static bool Verify(const String& password, const String& encoded)
        {
            // Argon2 记录按 PHC 格式自行校验，不与 PBKDF2 混在一起解析
            if (IsArgon2Record(encoded))
            {
                return ::ASL::Cryptography::Argon2::Verify(password.Data(), password.Length(),
                                                           encoded);
            }
            PasswordHashOptions options;
            Collections::List<Byte> salt;
            Collections::List<Byte> expected;
            if (!ParseRecord(encoded, options, salt, expected))
            {
                return false;
            }
            Collections::List<Byte> derived;
            derived.Resize(expected.Count());
            ::ASL::Cryptography::Pbkdf2::Derive(password.Data(), password.Length(),
                                         salt.Data(), salt.Count(),
                                         options.Iterations, derived.Data(), derived.Count());
            return FixedTimeEquals(derived.Data(), expected.Data(), expected.Count());
        }

        /// <summary>校验口令，并报告是否需要按新参数重算。</summary>
        /// <param name="password">口令原文。</param>
        /// <param name="encoded">记录文本。</param>
        /// <param name="options">当前策略参数。</param>
        /// <param name="needsRehash">输出：记录参数低于策略时为 true。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] static bool Verify(const String& password, const String& encoded,
                                         const PasswordHashOptions& options, bool& needsRehash)
        {
            needsRehash = false;
            if (IsArgon2Record(encoded))
            {
                // Argon2 的强度由 m/t/p 决定，与 PBKDF2 的迭代次数不可比，
                // 这里交给 Argon2 自己按推荐强度判定
                bool argonNeedsRehash = false;
                if (!::ASL::Cryptography::Argon2::Verify(password.Data(), password.Length(),
                                                         encoded, &argonNeedsRehash))
                {
                    return false;
                }
                needsRehash = argonNeedsRehash;
                return true;
            }
            PasswordHashOptions stored;
            Collections::List<Byte> salt;
            Collections::List<Byte> expected;
            if (!ParseRecord(encoded, stored, salt, expected))
            {
                return false;
            }
            const bool matches = Verify(password, encoded);
            if (!matches)
            {
                return false;
            }
            needsRehash = stored.Iterations < options.Iterations ||
                          stored.HashBytes < options.HashBytes ||
                          stored.SaltBytes < options.SaltBytes;
            return true;
        }

        /// <summary>记录是否低于当前策略参数（需要重新哈希）。</summary>
        /// <param name="encoded">记录文本。</param>
        /// <param name="options">当前策略参数。</param>
        /// <returns>需要升级时 true；记录非法时也返回 true（应当重算）。</returns>
        [[nodiscard]] static bool NeedsRehash(const String& encoded,
                                              const PasswordHashOptions& options)
        {
            if (IsArgon2Record(encoded))
            {
                ::ASL::Cryptography::Argon2Parameters parameters;
                Collections::List<Byte> salt;
                Collections::List<Byte> hash;
                if (!::ASL::Cryptography::Argon2::TryParsePhcString(encoded, parameters, salt, hash))
                {
                    return true;
                }
                return parameters.Type != ::ASL::Cryptography::Argon2Type::Id ||
                       parameters.MemoryKiB < 65536 || parameters.Iterations < 3 ||
                       parameters.Parallelism < 2;
            }
            PasswordHashOptions stored;
            Collections::List<Byte> salt;
            Collections::List<Byte> hash;
            if (!ParseRecord(encoded, stored, salt, hash))
            {
                return true;
            }
            return stored.Iterations < options.Iterations ||
                   stored.HashBytes < options.HashBytes ||
                   stored.SaltBytes < options.SaltBytes;
        }

        /// <summary>记录中的迭代次数（用于诊断与统计）。</summary>
        /// <param name="encoded">记录文本。</param>
        /// <returns>迭代次数；记录非法时返回 0。</returns>
        [[nodiscard]] static UInt32 IterationsOf(const String& encoded)
        {
            if (IsArgon2Record(encoded))
            {
                ::ASL::Cryptography::Argon2Parameters parameters;
                Collections::List<Byte> salt;
                Collections::List<Byte> hash;
                if (!::ASL::Cryptography::Argon2::TryParsePhcString(encoded, parameters, salt, hash))
                {
                    return 0;
                }
                return parameters.Iterations;
            }
            PasswordHashOptions options;
            Collections::List<Byte> salt;
            Collections::List<Byte> hash;
            if (!ParseRecord(encoded, options, salt, hash))
            {
                return 0;
            }
            return options.Iterations;
        }
    };
}  // namespace ASL::Security
