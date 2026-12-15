#pragma once

// ============================================================================
//  ASL/Cryptography/ChaCha20Poly1305.h
//  ChaCha20Poly1305 —— 对应 .NET 8+ 的 ChaCha20Poly1305
//  （RFC 8439 AEAD_CHACHA20_POLY1305）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. AEAD 复用库里已有的 ChaCha20：counter=0 的密钥流前 32 字节作为
//     Poly1305 一次性密钥，counter=1 起的密钥流做 CTR 加解密。
//     MAC 输入 = AAD || pad16 || ciphertext || pad16 || le64(aadLen) ||
//     le64(cipherLen)，完全按 RFC 8439 §2.8。
//  2. 解密先做常量时间 tag 比较，不匹配直接返回 false 且不写出明文。
//  3. Poly1305 本体在第 77 轮拆到独立的 Poly1305.h（可单独与其他协议
//     组合使用）；本头文件只保留 AEAD 封装，包含它即传递可用 Poly1305。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "Symmetric.h"
#include "Poly1305.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>AEAD_CHACHA20_POLY1305（RFC 8439）</summary>
    class ChaCha20Poly1305
    {
    public:
        /// <summary>保存 <c>KeySize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType KeySize = 32;
        /// <summary>保存 <c>NonceSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType NonceSize = 12;
        /// <summary>保存 <c>TagSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType TagSize = 16;

    private:
        Byte key[KeySize];

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="mac">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendPadding16(Poly1305& mac, SizeType length) noexcept
        {
            const SizeType padding = (16 - (length % 16)) % 16;
            if (padding != 0)
            {
                const Byte zeros[16] = {};
                mac.Update(zeros, padding);
            }
        }

        void ComputeTag(const Byte* ciphertext, SizeType length, const Byte nonce[NonceSize],
                        const void* aad, SizeType aadLength, Byte tag[TagSize]) const noexcept
        {
            ChaCha20 keyGenerator(key, nonce, 0);
            Byte oneTimeKey[64];
            keyGenerator.GenerateKeystreamBlock(0, oneTimeKey);

            Poly1305 mac(oneTimeKey);
            mac.Update(aad, aadLength);
            AppendPadding16(mac, aadLength);
            mac.Update(ciphertext, length);
            AppendPadding16(mac, length);

            Byte lengths[16];
            Implementation::PolyStore64(lengths, static_cast<UInt64>(aadLength));
            Implementation::PolyStore64(lengths + 8, static_cast<UInt64>(length));
            mac.Update(lengths, sizeof(lengths));
            mac.Final(tag);
        }

    public:
        /// <summary>构造 <c>ChaCha20Poly1305</c>：按参数初始化实例。</summary>
        /// <param name="keyBytes">输入参数 <c>keyBytes</c>。</param>
        explicit ChaCha20Poly1305(const Byte keyBytes[KeySize]) noexcept
        {
            std::memcpy(key, keyBytes, KeySize);
        }

        /// <summary>函数 <c>Encrypt</c>：按参数完成对应操作。</summary>
        /// <param name="plaintext">输入参数 <c>plaintext</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <param name="nonce">输入参数 <c>nonce</c>。</param>
        /// <param name="aad">输入参数 <c>aad</c>。</param>
        /// <param name="aadLength">输入参数 <c>aadLength</c>。</param>
        /// <param name="ciphertext">输入参数 <c>ciphertext</c>。</param>
        /// <param name="tag">输入参数 <c>tag</c>。</param>
        /// <returns>操作结果。</returns>
        void Encrypt(const void* plaintext, SizeType length, const Byte nonce[NonceSize],
                     const void* aad, SizeType aadLength,
                     Byte* ciphertext, Byte tag[TagSize]) const noexcept
        {
            ChaCha20 cipher(key, nonce, 1);
            cipher.Process(static_cast<const Byte*>(plaintext), ciphertext, length);
            ComputeTag(ciphertext, length, nonce, aad, aadLength, tag);
        }

        /// <summary>校验失败返回 false，且不写出任何明文</summary>
        [[nodiscard]] bool Decrypt(const void* ciphertext, SizeType length,
                                   const Byte nonce[NonceSize], const void* aad, SizeType aadLength,
                                   const Byte tag[TagSize], Byte* plaintext) const noexcept
        {
            Byte expected[TagSize];
            ComputeTag(static_cast<const Byte*>(ciphertext), length, nonce, aad, aadLength, expected);

            Byte difference = 0;
            for (SizeType i = 0; i < TagSize; ++i)
            {
                difference = static_cast<Byte>(difference | (expected[i] ^ tag[i]));
            }
            if (difference != 0) { return false; }

            ChaCha20 cipher(key, nonce, 1);
            cipher.Process(static_cast<const Byte*>(ciphertext), plaintext, length);
            return true;
        }

        /// <summary>便捷重载：返回 ciphertext||tag（与常见 AEAD API 习惯一致）</summary>
        [[nodiscard]] Collections::List<Byte> Encrypt(const void* plaintext, SizeType length,
                                                      const Byte nonce[NonceSize],
                                                      const void* aad, SizeType aadLength) const
        {
            Collections::List<Byte> result(length + TagSize);
            Byte tag[TagSize];
            Encrypt(plaintext, length, nonce, aad, aadLength, result.Data(), tag);
            std::memcpy(result.Data() + length, tag, TagSize);
            return result;
        }
    };
}  // namespace ASL::Cryptography

namespace ASL
{
    /// <summary>别名 <c>Cryptography::ChaCha20Poly1305</c>：等价于声明中的目标类型。</summary>
    using Cryptography::ChaCha20Poly1305;
    /// <summary>别名 <c>Cryptography::Poly1305</c>：等价于声明中的目标类型。</summary>
    using Cryptography::Poly1305;
}  // namespace ASL
