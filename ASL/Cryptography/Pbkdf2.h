#pragma once

// ============================================================================
//  ASL/Cryptography/Pbkdf2.h
//  PBKDF2（RFC 8018 / PKCS #5 v2.1）与 Rfc2898DeriveBytes
//
//  对应 .NET：
//    * System.Security.Cryptography.Rfc2898DeriveBytes
//        - 构造函数 (byte[]/string password, byte[] salt, int iterations,
//                    HashAlgorithmName hashAlgorithm)
//        - GetBytes(int) / Reset() / Salt / IterationCount / HashAlgorithm
//        - static Pbkdf2(password, salt, iterations, hashAlgorithm, outputLength)
//    * System.Security.Cryptography.HashAlgorithmName
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. Pbkdf2Core<Hasher> 是泛型核心：只要 Hasher 提供 Reset / Update / Final
//     以及 DigestSize、BlockSize（SHA-3 走 HashInfo 特化，用 sponge rate 作为
//     HMAC 块大小），就能参与派生。支持 Sha1 / Sha256 / Sha512 / Sha3_256 /
//     Sha3_384 / Sha3_512；不依赖 __int128，MSVC 与 clang 同一份代码。
//  2. 盐以「流式」追加到 PRF 输入（salt || INT_32_BE(i)），**不拼进定长栈
//     缓冲**，因此任意长度盐都正确。旧 Hash.h::Pbkdf2 会把 >252 字节的盐静默
//     截断，本文件同时修正了那处实现。
//  3. Rfc2898DeriveBytes::GetBytes 是连续的伪随机字节流：多次调用按顺序吐出
//     后续块，Reset() 回到起点。这与 .NET 的语义一致（它本质是 PBKDF2 的
//     块序列发生器，而不是每次调用都从 U1 重新开始）。
//  4. HMAC 的 key pad 只构造一次并在所有块/迭代中复用，避免每轮重复哈希
//     长口令；PRF 是全流式实现，盐长度不受任何栈缓冲限制。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "Hash.h"
#include "Sha3.h"
#include "IncrementalHash.h"   // 全库统一的 HashAlgorithmName

#include <cstring>

namespace ASL::Cryptography
{
    // ------------------------------------------------------------------------
    //  HashAlgorithmName 定义在 IncrementalHash.h，供 IncrementalHash /
    //  Pbkdf2 / Rfc2898DeriveBytes 共用；这里只提供名字解析与展示。
    // ------------------------------------------------------------------------
    /// <summary>获取 <c>GetName</c> 对应的值；只读，不改变对象状态。</summary>
    /// <param name="algorithm">其类型与用途由方法签名决定。</param>
    /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
    [[nodiscard]] inline const char* GetName(HashAlgorithmName algorithm) noexcept
    {
        switch (algorithm)
        {
            case HashAlgorithmName::Md5:       return "MD5";
            case HashAlgorithmName::Sha1:      return "SHA1";
            case HashAlgorithmName::Sha256:    return "SHA256";
            case HashAlgorithmName::Sha512:    return "SHA512";
            case HashAlgorithmName::Sha3_256:  return "SHA3-256";
            case HashAlgorithmName::Sha3_384:  return "SHA3-384";
            case HashAlgorithmName::Sha3_512:  return "SHA3-512";
            default:                           return "";
        }
    }

    /// <summary>函数 <c>TryParseHashAlgorithmName</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <param name="result">输入参数 <c>result</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline bool TryParseHashAlgorithmName(const String& name,
                                                        HashAlgorithmName& result) noexcept
    {
        const String upper = name.ToUpper();
        if (upper == "MD5") { result = HashAlgorithmName::Md5; return true; }
        if (upper == "SHA1" || upper == "SHA-1") { result = HashAlgorithmName::Sha1; return true; }
        if (upper == "SHA256" || upper == "SHA-256") { result = HashAlgorithmName::Sha256; return true; }
        if (upper == "SHA512" || upper == "SHA-512") { result = HashAlgorithmName::Sha512; return true; }
        if (upper == "SHA3-256" || upper == "SHA3256") { result = HashAlgorithmName::Sha3_256; return true; }
        if (upper == "SHA3-384" || upper == "SHA3384") { result = HashAlgorithmName::Sha3_384; return true; }
        if (upper == "SHA3-512" || upper == "SHA3512") { result = HashAlgorithmName::Sha3_512; return true; }
        return false;
    }

    namespace Pbkdf2Detail
    {
        /// <summary>统一 Hash.h 系列（DigestSize/BlockSize）与 Sha3.h 海绵（DigestSizeBytes/Rate）</summary>
        template <typename Hasher>
        struct HashInfo
        {
            /// <summary>保存 <c>DigestSize</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr SizeType DigestSize = Hasher::DigestSize;
            /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr SizeType BlockSize = Hasher::BlockSize;
        };

        template <SizeType Rate, Byte Suffix, SizeType Digest>
        /// <summary>类型 <c>HashInfo</c>：职责与用法见下列公开成员。</summary>
        struct HashInfo<KeccakSponge<Rate, Suffix, Digest>>
        {
            static_assert(Digest > 0, "PBKDF2 requires a fixed-length hash; XOF cannot be used.");
            /// <summary>保存 <c>DigestSize</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr SizeType DigestSize = Digest;
            /// <summary>字段 <c>BlockSize</c>：保存所属类型的状态。</summary>
            static constexpr SizeType BlockSize = Rate;   // HMAC-SHA3 的块大小 = sponge rate
        };

        /// <summary>可复用的 HMAC-PRF：key pad 构造一次，之后可多次 Compute</summary>
        template <typename Hasher>
        class Prf
        {
        public:
            /// <summary>保存 <c>DigestSize</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr SizeType DigestSize = HashInfo<Hasher>::DigestSize;
            /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
            static constexpr SizeType BlockSize = HashInfo<Hasher>::BlockSize;

        private:
            Byte innerPad[BlockSize];
            Byte outerPad[BlockSize];

        public:
            /// <summary>提供 <c>Prf</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
            /// <param name="keyLength">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit Prf(const void* key, SizeType keyLength) noexcept
            {
                Byte normalized[BlockSize];
                std::memset(normalized, 0, sizeof(normalized));

                if (keyLength > BlockSize)
                {
                    Hasher hasher;
                    hasher.Reset();
                    hasher.Update(key, keyLength);
                    Byte digest[DigestSize];
                    hasher.Final(digest);
                    std::memcpy(normalized, digest, DigestSize);
                }
                else if (key != nullptr && keyLength != 0)
                {
                    std::memcpy(normalized, key, keyLength);
                }

                for (SizeType i = 0; i < BlockSize; ++i)
                {
                    innerPad[i] = static_cast<Byte>(normalized[i] ^ 0x36u);
                    outerPad[i] = static_cast<Byte>(normalized[i] ^ 0x5Cu);
                }
            }

            /// <summary>计算 HMAC(key, a || b)，a/b 都可以为空</summary>
            void Compute(const void* a, SizeType aLength,
                         const void* b, SizeType bLength,
                         Byte output[DigestSize]) const noexcept
            {
                Hasher inner;
                inner.Reset();
                inner.Update(innerPad, BlockSize);
                if (a != nullptr && aLength != 0) { inner.Update(a, aLength); }
                if (b != nullptr && bLength != 0) { inner.Update(b, bLength); }
                Byte innerDigest[DigestSize];
                inner.Final(innerDigest);

                Hasher outer;
                outer.Reset();
                outer.Update(outerPad, BlockSize);
                outer.Update(innerDigest, DigestSize);
                outer.Final(output);
            }
        };
    }  // namespace Pbkdf2Detail

    // ------------------------------------------------------------------------
    //  Pbkdf2Core<Hasher> —— 泛型派生核心
    // ------------------------------------------------------------------------
    template <typename Hasher>
    /// <summary>类型 <c>Pbkdf2Core</c>：职责与用法见下列公开成员。</summary>
    class Pbkdf2Core
    {
    public:
        /// <summary>保存 <c>DigestSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType DigestSize = Pbkdf2Detail::HashInfo<Hasher>::DigestSize;

        /// <summary>生成第 blockIndex 个（1-based）输出块 T_i</summary>
        static void ComputeBlock(const void* password, SizeType passwordLength,
                                 const void* salt, SizeType saltLength,
                                 UInt32 iterations, UInt32 blockIndex,
                                 Byte output[DigestSize]) noexcept
        {
            const Byte counter[4] = {
                static_cast<Byte>((blockIndex >> 24) & 0xFFu),
                static_cast<Byte>((blockIndex >> 16) & 0xFFu),
                static_cast<Byte>((blockIndex >> 8) & 0xFFu),
                static_cast<Byte>(blockIndex & 0xFFu)
            };

            Pbkdf2Detail::Prf<Hasher> prf(password, passwordLength);

            Byte u[DigestSize];
            Byte next[DigestSize];
            prf.Compute(salt, saltLength, counter, sizeof(counter), u);
            std::memcpy(output, u, DigestSize);

            for (UInt32 iteration = 1; iteration < iterations; ++iteration)
            {
                prf.Compute(u, DigestSize, nullptr, 0, next);
                std::memcpy(u, next, DigestSize);
                for (SizeType i = 0; i < DigestSize; ++i)
                {
                    output[i] = static_cast<Byte>(output[i] ^ u[i]);
                }
            }
        }

        /// <summary>一次性派生 outputLength 字节（对应 .NET 的静态 Pbkdf2）</summary>
        static void Derive(const void* password, SizeType passwordLength,
                           const void* salt, SizeType saltLength,
                           UInt32 iterations, Byte* output, SizeType outputLength)
        {
            if (outputLength == 0) { return; }
            if (output == nullptr)
            {
                ASL_THROW(Runtime::ArgumentNullException,
                          String("Pbkdf2: output buffer must not be null."));
            }
            if (iterations == 0)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("Pbkdf2: iterations must be positive."));
            }

            SizeType produced = 0;
            UInt32 blockIndex = 1;
            while (produced < outputLength)
            {
                Byte block[DigestSize];
                ComputeBlock(password, passwordLength, salt, saltLength,
                             iterations, blockIndex, block);
                const SizeType take = (outputLength - produced < DigestSize)
                                    ? (outputLength - produced) : DigestSize;
                std::memcpy(output + produced, block, take);
                produced += take;
                ++blockIndex;
            }
        }

        /// <summary>函数 <c>Derive</c>：按参数完成对应操作。</summary>
        /// <param name="password">输入参数 <c>password</c>。</param>
        /// <param name="passwordLength">输入参数 <c>passwordLength</c>。</param>
        /// <param name="salt">输入参数 <c>salt</c>。</param>
        /// <param name="saltLength">输入参数 <c>saltLength</c>。</param>
        /// <param name="iterations">输入参数 <c>iterations</c>。</param>
        /// <param name="outputLength">输入参数 <c>outputLength</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Collections::List<Byte> Derive(
            const void* password, SizeType passwordLength,
            const void* salt, SizeType saltLength,
            UInt32 iterations, SizeType outputLength)
        {
            Collections::List<Byte> result(outputLength);
            if (outputLength != 0)
            {
                Derive(password, passwordLength, salt, saltLength,
                       iterations, result.Data(), outputLength);
            }
            return result;
        }
    };

    // ------------------------------------------------------------------------
    //  Rfc2898DeriveBytes —— 运行时选择算法的流式派生器
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>Rfc2898DeriveBytes</c>：职责与用法见下列公开成员。</summary>
    class Rfc2898DeriveBytes
    {
    public:
        /// <summary>字段 <c>MaxDigestSize</c>：保存所属类型的状态。</summary>
        static constexpr SizeType MaxDigestSize = 64;   // SHA-512 / SHA3-512
        /// <summary>保存 <c>DefaultIterations</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 DefaultIterations = 1000;

    private:
        /// <summary>保存 <c>passwordBytes</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> passwordBytes;
        /// <summary>保存 <c>saltBytes</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> saltBytes;
        /// <summary>保存 <c>iterationCount</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 iterationCount;
        /// <summary>保存 <c>algorithm</c> 的状态；类型与取值范围见声明。</summary>
        HashAlgorithmName algorithm;
        /// <summary>保存 <c>nextBlockIndex</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 nextBlockIndex;
        /// <summary>保存 <c>digestSize</c> 的状态；类型与取值范围见声明。</summary>
        SizeType digestSize;
        Byte currentBlock[MaxDigestSize];
        /// <summary>保存 <c>blockLength</c> 的状态；类型与取值范围见声明。</summary>
        SizeType blockLength;
        /// <summary>保存 <c>blockOffset</c> 的状态；类型与取值范围见声明。</summary>
        SizeType blockOffset;

        /// <summary>提供 <c>DigestLengthOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType DigestLengthOf(HashAlgorithmName value) noexcept
        {
            switch (value)
            {
                case HashAlgorithmName::Md5:       return 16;
                case HashAlgorithmName::Sha1:      return 20;
                case HashAlgorithmName::Sha256:    return 32;
                case HashAlgorithmName::Sha512:    return 64;
                case HashAlgorithmName::Sha3_256:  return 32;
                case HashAlgorithmName::Sha3_384:  return 48;
                case HashAlgorithmName::Sha3_512:  return 64;
                default:                           return 0;
            }
        }

        /// <summary>校验输入是否满足 <c>ValidateAlgorithm</c> 描述的约束。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ValidateAlgorithm(HashAlgorithmName value) const
        {
            if (DigestLengthOf(value) == 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Rfc2898DeriveBytes: unsupported hash algorithm."));
            }
        }

        /// <summary>提供 <c>AdvanceBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AdvanceBlock()
        {
            const void* password = passwordBytes.Count() ? passwordBytes.Data() : nullptr;
            const void* salt = saltBytes.Count() ? saltBytes.Data() : nullptr;

            switch (algorithm)
            {
                case HashAlgorithmName::Md5:
                    Pbkdf2Core<Md5>::ComputeBlock(password, passwordBytes.Count(),
                                                  salt, saltBytes.Count(), iterationCount,
                                                  nextBlockIndex, currentBlock);
                    break;
                case HashAlgorithmName::Sha1:
                    Pbkdf2Core<Sha1>::ComputeBlock(password, passwordBytes.Count(),
                                                   salt, saltBytes.Count(), iterationCount,
                                                   nextBlockIndex, currentBlock);
                    break;
                case HashAlgorithmName::Sha256:
                    Pbkdf2Core<Sha256>::ComputeBlock(password, passwordBytes.Count(),
                                                      salt, saltBytes.Count(), iterationCount,
                                                      nextBlockIndex, currentBlock);
                    break;
                case HashAlgorithmName::Sha512:
                    Pbkdf2Core<Sha512>::ComputeBlock(password, passwordBytes.Count(),
                                                      salt, saltBytes.Count(), iterationCount,
                                                      nextBlockIndex, currentBlock);
                    break;
                case HashAlgorithmName::Sha3_256:
                    Pbkdf2Core<Sha3_256>::ComputeBlock(password, passwordBytes.Count(),
                                                        salt, saltBytes.Count(), iterationCount,
                                                        nextBlockIndex, currentBlock);
                    break;
                case HashAlgorithmName::Sha3_384:
                    Pbkdf2Core<Sha3_384>::ComputeBlock(password, passwordBytes.Count(),
                                                        salt, saltBytes.Count(), iterationCount,
                                                        nextBlockIndex, currentBlock);
                    break;
                case HashAlgorithmName::Sha3_512:
                    Pbkdf2Core<Sha3_512>::ComputeBlock(password, passwordBytes.Count(),
                                                        salt, saltBytes.Count(), iterationCount,
                                                        nextBlockIndex, currentBlock);
                    break;
                default:
                    ASL_THROW(Runtime::ArgumentException,
                              String("Rfc2898DeriveBytes: unsupported hash algorithm."));
            }
            ++nextBlockIndex;
            blockLength = digestSize;
            blockOffset = 0;
        }

        void Initialize(const void* password, SizeType passwordLength,
                        const void* salt, SizeType saltLength,
                        UInt32 iterations, HashAlgorithmName hashAlgorithm)
        {
            ValidateAlgorithm(hashAlgorithm);
            if (iterations == 0)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("Rfc2898DeriveBytes: iterations must be positive."));
            }
            if (saltLength < 8)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Rfc2898DeriveBytes: salt must be at least 8 bytes."));
            }

            passwordBytes.Resize(passwordLength);
            if (passwordLength != 0 && password != nullptr)
            {
                std::memcpy(passwordBytes.Data(), password, passwordLength);
            }
            saltBytes.Resize(saltLength);
            if (saltLength != 0 && salt != nullptr)
            {
                std::memcpy(saltBytes.Data(), salt, saltLength);
            }
            iterationCount = iterations;
            algorithm = hashAlgorithm;
            digestSize = DigestLengthOf(hashAlgorithm);
            nextBlockIndex = 1;
            blockLength = 0;
            blockOffset = 0;
            std::memset(currentBlock, 0, sizeof(currentBlock));
        }

    public:
        /// <summary>构造 <c>Rfc2898DeriveBytes</c>：按参数初始化实例。</summary>
        /// <param name="password">输入参数 <c>password</c>。</param>
        /// <param name="passwordLength">输入参数 <c>passwordLength</c>。</param>
        /// <param name="salt">输入参数 <c>salt</c>。</param>
        /// <param name="saltLength">输入参数 <c>saltLength</c>。</param>
        /// <param name="iterations">输入参数 <c>iterations</c>。</param>
        /// <param name="hashAlgorithm">输入参数 <c>hashAlgorithm</c>。</param>
        Rfc2898DeriveBytes(const void* password, SizeType passwordLength,
                           const void* salt, SizeType saltLength,
                           UInt32 iterations = DefaultIterations,
                           HashAlgorithmName hashAlgorithm = HashAlgorithmName::Sha256)
            : iterationCount(0)
            , algorithm(HashAlgorithmName::Sha256)
            , nextBlockIndex(1)
            , digestSize(0)
            , currentBlock{}
            , blockLength(0)
            , blockOffset(0)
        {
            /// <summary>函数 <c>Initialize</c>：按参数完成对应操作。</summary>
            /// <param name="password">输入参数 <c>password</c>。</param>
            /// <param name="passwordLength">输入参数 <c>passwordLength</c>。</param>
            /// <param name="salt">输入参数 <c>salt</c>。</param>
            /// <param name="saltLength">输入参数 <c>saltLength</c>。</param>
            /// <param name="iterations">输入参数 <c>iterations</c>。</param>
            /// <param name="hashAlgorithm">输入参数 <c>hashAlgorithm</c>。</param>
            /// <returns>操作结果。</returns>
            Initialize(password, passwordLength, salt, saltLength, iterations, hashAlgorithm);
        }

        /// <summary>构造 <c>Rfc2898DeriveBytes</c>：按参数初始化实例。</summary>
        /// <param name="password">输入参数 <c>password</c>。</param>
        /// <param name="salt">输入参数 <c>salt</c>。</param>
        /// <param name="saltLength">输入参数 <c>saltLength</c>。</param>
        /// <param name="iterations">输入参数 <c>iterations</c>。</param>
        /// <param name="hashAlgorithm">输入参数 <c>hashAlgorithm</c>。</param>
        Rfc2898DeriveBytes(const String& password, const void* salt, SizeType saltLength,
                           UInt32 iterations = DefaultIterations,
                           HashAlgorithmName hashAlgorithm = HashAlgorithmName::Sha256)
            : Rfc2898DeriveBytes(password.CStr(), password.Length(),
                                 salt, saltLength, iterations, hashAlgorithm)
        {}

        /// <summary>构造 <c>Rfc2898DeriveBytes</c>：按参数初始化实例。</summary>
        /// <param name="password">输入参数 <c>password</c>。</param>
        /// <param name="salt">输入参数 <c>salt</c>。</param>
        /// <param name="saltLength">输入参数 <c>saltLength</c>。</param>
        /// <param name="iterations">输入参数 <c>iterations</c>。</param>
        /// <param name="hashAlgorithm">输入参数 <c>hashAlgorithm</c>。</param>
        Rfc2898DeriveBytes(const char* password, const void* salt, SizeType saltLength,
                           UInt32 iterations = DefaultIterations,
                           HashAlgorithmName hashAlgorithm = HashAlgorithmName::Sha256)
            : Rfc2898DeriveBytes(String(password), salt, saltLength, iterations, hashAlgorithm)
        {}

        /// <summary>取出后续 count 字节；多次调用得到连续的块序列</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> GetBytes(SizeType count)
        {
            Collections::List<Byte> result(count);
            if (count == 0) { return result; }

            SizeType written = 0;
            while (written < count)
            {
                if (blockOffset >= blockLength) { AdvanceBlock(); }
                const SizeType available = blockLength - blockOffset;
                const SizeType take = (count - written < available) ? (count - written) : available;
                std::memcpy(result.Data() + written, currentBlock + blockOffset, take);
                blockOffset += take;
                written += take;
            }
            return result;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            nextBlockIndex = 1;
            blockLength = 0;
            blockOffset = 0;
        }

        /// <summary>提供 <c>IterationCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 IterationCount() const noexcept { return iterationCount; }

        /// <summary>设置 <c>SetIterationCount</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetIterationCount(UInt32 value)
        {
            if (value == 0)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("Rfc2898DeriveBytes: iterations must be positive."));
            }
            iterationCount = value;
            Reset();
        }

        /// <summary>提供 <c>HashAlgorithm</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] HashAlgorithmName HashAlgorithm() const noexcept { return algorithm; }

        /// <summary>设置 <c>SetHashAlgorithm</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetHashAlgorithm(HashAlgorithmName value)
        {
            ValidateAlgorithm(value);
            algorithm = value;
            digestSize = DigestLengthOf(value);
            Reset();
        }

        /// <summary>提供 <c>Salt</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Byte>& Salt() const noexcept { return saltBytes; }

        /// <summary>设置 <c>SetSalt</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="salt">其类型与用途由方法签名决定。</param>
        /// <param name="saltLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetSalt(const void* salt, SizeType saltLength)
        {
            if (saltLength < 8)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("Rfc2898DeriveBytes: salt must be at least 8 bytes."));
            }
            saltBytes.Resize(saltLength);
            if (saltLength != 0 && salt != nullptr)
            {
                std::memcpy(saltBytes.Data(), salt, saltLength);
            }
            Reset();
        }

        // --------------------------------------------------------------------
        //  静态门面：对应 .NET Rfc2898DeriveBytes.Pbkdf2(...)
        //  与构造不同，这里不强制盐 >= 8 字节（.NET 静态方法同样不限制）。
        // --------------------------------------------------------------------
        /// <summary>函数 <c>Pbkdf2</c>：按参数完成对应操作。</summary>
        /// <param name="password">输入参数 <c>password</c>。</param>
        /// <param name="passwordLength">输入参数 <c>passwordLength</c>。</param>
        /// <param name="salt">输入参数 <c>salt</c>。</param>
        /// <param name="saltLength">输入参数 <c>saltLength</c>。</param>
        /// <param name="iterations">输入参数 <c>iterations</c>。</param>
        /// <param name="algorithm">输入参数 <c>algorithm</c>。</param>
        /// <param name="outputLength">输入参数 <c>outputLength</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Collections::List<Byte> Pbkdf2(
            const void* password, SizeType passwordLength,
            const void* salt, SizeType saltLength,
            UInt32 iterations, HashAlgorithmName algorithm, SizeType outputLength)
        {
            if (iterations == 0)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("Pbkdf2: iterations must be positive."));
            }
            switch (algorithm)
            {
                case HashAlgorithmName::Md5:
                    return Pbkdf2Core<Md5>::Derive(password, passwordLength, salt, saltLength,
                                                   iterations, outputLength);
                case HashAlgorithmName::Sha1:
                    return Pbkdf2Core<Sha1>::Derive(password, passwordLength, salt, saltLength,
                                                    iterations, outputLength);
                case HashAlgorithmName::Sha256:
                    return Pbkdf2Core<Sha256>::Derive(password, passwordLength, salt, saltLength,
                                                      iterations, outputLength);
                case HashAlgorithmName::Sha512:
                    return Pbkdf2Core<Sha512>::Derive(password, passwordLength, salt, saltLength,
                                                      iterations, outputLength);
                case HashAlgorithmName::Sha3_256:
                    return Pbkdf2Core<Sha3_256>::Derive(password, passwordLength, salt, saltLength,
                                                        iterations, outputLength);
                case HashAlgorithmName::Sha3_384:
                    return Pbkdf2Core<Sha3_384>::Derive(password, passwordLength, salt, saltLength,
                                                        iterations, outputLength);
                case HashAlgorithmName::Sha3_512:
                    return Pbkdf2Core<Sha3_512>::Derive(password, passwordLength, salt, saltLength,
                                                        iterations, outputLength);
                default:
                    ASL_THROW(Runtime::ArgumentException,
                              String("Pbkdf2: unsupported hash algorithm."));
            }
        }

        /// <summary>函数 <c>Pbkdf2</c>：按参数完成对应操作。</summary>
        /// <param name="password">输入参数 <c>password</c>。</param>
        /// <param name="salt">输入参数 <c>salt</c>。</param>
        /// <param name="saltLength">输入参数 <c>saltLength</c>。</param>
        /// <param name="iterations">输入参数 <c>iterations</c>。</param>
        /// <param name="algorithm">输入参数 <c>algorithm</c>。</param>
        /// <param name="outputLength">输入参数 <c>outputLength</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Collections::List<Byte> Pbkdf2(
            const String& password, const void* salt, SizeType saltLength,
            UInt32 iterations, HashAlgorithmName algorithm, SizeType outputLength)
        {
            return Pbkdf2(password.CStr(), password.Length(), salt, saltLength,
                          iterations, algorithm, outputLength);
        }
    };
}  // namespace ASL::Cryptography

namespace ASL
{
    /// <summary>别名 <c>Cryptography::HashAlgorithmName</c>：等价于声明中的目标类型。</summary>
    using Cryptography::HashAlgorithmName;
    /// <summary>别名 <c>Cryptography::Rfc2898DeriveBytes</c>：等价于声明中的目标类型。</summary>
    using Cryptography::Rfc2898DeriveBytes;
}  // namespace ASL
