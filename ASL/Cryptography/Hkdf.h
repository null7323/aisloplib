#pragma once

// ============================================================================
//  ASL/Cryptography/Hkdf.h
//  HKDF（RFC 5869）—— HMAC-based 密钥派生
//
//    * Extract —— PRK = HMAC-Hash(salt, IKM)（盐可为空）
//    * Expand  —— OKM = T(1) || T(2) || ...（T(i) = HMAC(PRK, T(i-1) || info || i)）
//
//  模板参数为任意流式哈希类（Sha256 / Sha512 / Sha384 / Sha1 / Blake2b…），
//  与 Hmac<T> 的泛型约定一致。
//  测试向量：RFC 5869 Test Case 1 / 3（HMAC-SHA-256）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "Hash.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>HKDF（RFC 5869），Hasher 为流式哈希类。</summary>
    template <typename Hasher>
    class Hkdf
    {
    public:
        /// <summary>禁用实例化，所有操作都是静态函数。</summary>
        Hkdf() = delete;

        /// <summary>Extract 阶段：从输入密钥材料提取伪随机密钥 PRK。</summary>
        /// <param name="salt">盐（可为空；缺省为 Hasher::DigestSize 个零字节）。</param>
        /// <param name="saltLength">盐字节数。</param>
        /// <param name="ikm">输入密钥材料。</param>
        /// <param name="ikmLength">输入密钥材料字节数。</param>
        /// <returns>PRK（长度 = 摘要长度）。</returns>
        [[nodiscard]] static Collections::List<Byte> Extract(const void* salt, SizeType saltLength,
                                                             const void* ikm, SizeType ikmLength)
        {
            if (salt == nullptr || saltLength == 0)
            {
                // RFC 5869 2.2：缺省盐 = HashLen 个 0x00
                Byte zeros[64];
                std::memset(zeros, 0, sizeof(zeros));
                const SizeType zerosLength =
                    (Hasher::DigestSize <= sizeof(zeros)) ? Hasher::DigestSize : sizeof(zeros);
                return Hmac<Hasher>::Compute(zeros, zerosLength, ikm, ikmLength);
            }
            return Hmac<Hasher>::Compute(salt, saltLength, ikm, ikmLength);
        }

        /// <summary>Expand 阶段：把 PRK 扩展为任意长度输出密钥材料 OKM。</summary>
        /// <param name="prk">伪随机密钥。</param>
        /// <param name="prkLength">PRK 字节数。</param>
        /// <param name="info">上下文信息（可为空）。</param>
        /// <param name="infoLength">info 字节数。</param>
        /// <param name="output">输出缓冲（outputLength 字节）。</param>
        /// <param name="outputLength">需要的 OKM 字节数（≤ 255 * HashLen）。</param>
        static void Expand(const void* prk, SizeType prkLength,
                           const void* info, SizeType infoLength,
                           Byte* output, SizeType outputLength)
        {
            constexpr SizeType hashSize = Hasher::DigestSize;
            Byte previous[hashSize];
            SizeType previousLength = 0;
            SizeType produced = 0;
            UInt32 blockIndex = 1;

            while (produced < outputLength)
            {
                Hmac<Hasher> mac;
                mac.Reset(prk, prkLength);
                if (previousLength != 0)
                {
                    mac.Update(previous, previousLength);
                }
                if (info != nullptr && infoLength != 0)
                {
                    mac.Update(info, infoLength);
                }
                const Byte counter = static_cast<Byte>(blockIndex);
                mac.Update(&counter, 1);
                mac.Final(previous);
                previousLength = hashSize;

                const SizeType take = (outputLength - produced < hashSize)
                                          ? (outputLength - produced)
                                          : hashSize;
                std::memcpy(output + produced, previous, take);
                produced += take;
                ++blockIndex;
            }
        }

        /// <summary>一步式 HKDF：Extract + Expand。</summary>
        /// <param name="salt">盐。</param>
        /// <param name="saltLength">盐字节数。</param>
        /// <param name="ikm">输入密钥材料。</param>
        /// <param name="ikmLength">IKM 字节数。</param>
        /// <param name="info">上下文信息。</param>
        /// <param name="infoLength">info 字节数。</param>
        /// <param name="outputLength">输出长度。</param>
        /// <returns>OKM 字节序列。</returns>
        [[nodiscard]] static Collections::List<Byte> Derive(const void* salt, SizeType saltLength,
                                                            const void* ikm, SizeType ikmLength,
                                                            const void* info, SizeType infoLength,
                                                            SizeType outputLength)
        {
            const Collections::List<Byte> prk = Extract(salt, saltLength, ikm, ikmLength);
            Collections::List<Byte> okm;
            okm.Resize(outputLength);
            if (outputLength != 0)
            {
                Expand(prk.Data(), prk.Count(), info, infoLength,
                       okm.Data(), outputLength);
            }
            return okm;
        }
    };
}  // namespace ASL::Cryptography
