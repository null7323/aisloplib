#pragma once

// ============================================================================
//  ASL/Cryptography/Poly1305.h
//  Poly1305 —— 一次性密钥消息认证码（RFC 8439 §2.5）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 用 5 个 26 位 limb 表示 2^130-5 域内的数，乘法用 64 位中间量，
//     不依赖 __int128，也不依赖 BigInt；r 的 clamp 由掩码一次性完成。
//     支持流式 Update（按 16 字节分块），最终不足一块时补 0x01 而非 0x80。
//  2. 从 ChaCha20Poly1305.h 独立出来（第 77 轮）：Poly1305 除了给
//     ChaCha20-Poly1305 当 AEAD 的 MAC，也常与 X25519 会话密钥、AES-GCM
//     密钥封装等组合使用，值得有独立的包含路径与一步式 Verify 接口。
//  3. Verify 用常量时间比较（逐字节异或累积差），不因首个不匹配字节
//     提前返回，避免引入时间侧信道。
// ============================================================================

#include "../Core/Types.h"

#include <cstring>

namespace ASL::Cryptography
{
    namespace Implementation
    {
        /// <summary>执行 <c>PolyLoad32</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 PolyLoad32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0])
                 | (static_cast<UInt32>(source[1]) << 8)
                 | (static_cast<UInt32>(source[2]) << 16)
                 | (static_cast<UInt32>(source[3]) << 24);
        }

        /// <summary>执行 <c>PolyStore32</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void PolyStore32(Byte* destination, UInt32 value) noexcept
        {
            destination[0] = static_cast<Byte>(value & 0xFFu);
            destination[1] = static_cast<Byte>((value >> 8) & 0xFFu);
            destination[2] = static_cast<Byte>((value >> 16) & 0xFFu);
            destination[3] = static_cast<Byte>((value >> 24) & 0xFFu);
        }

        /// <summary>执行 <c>PolyStore64</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void PolyStore64(Byte* destination, UInt64 value) noexcept
        {
            for (int i = 0; i < 8; ++i)
            {
                destination[i] = static_cast<Byte>(value & 0xFFu);
                value >>= 8;
            }
        }
    }  // namespace Implementation

    /// <summary>Poly1305 消息认证码（一次性密钥 32 字节，标签 16 字节）</summary>
    class Poly1305
    {
    public:
        /// <summary>保存 <c>KeySize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType KeySize = 32;
        /// <summary>保存 <c>TagSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType TagSize = 16;
        /// <summary>保存 <c>LimbMask</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 LimbMask = 0x03FFFFFFu;

    private:
        UInt32 r[5];
        UInt32 h[5];
        UInt32 pad[4];
        Byte buffer[16];
        /// <summary>保存 <c>buffered</c> 的状态；类型与取值范围见声明。</summary>
        SizeType buffered = 0;

        /// <summary>提供 <c>ProcessBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="block">其类型与用途由方法签名决定。</param>
        /// <param name="highBit">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ProcessBlock(const Byte* block, UInt32 highBit) noexcept
        {
            const UInt32 r0 = r[0];
            const UInt32 r1 = r[1];
            const UInt32 r2 = r[2];
            const UInt32 r3 = r[3];
            const UInt32 r4 = r[4];
            const UInt32 s1 = r1 * 5u;
            const UInt32 s2 = r2 * 5u;
            const UInt32 s3 = r3 * 5u;
            const UInt32 s4 = r4 * 5u;

            UInt32 h0 = h[0] + (Implementation::PolyLoad32(block + 0) & LimbMask);
            UInt32 h1 = h[1] + ((Implementation::PolyLoad32(block + 3) >> 2) & LimbMask);
            UInt32 h2 = h[2] + ((Implementation::PolyLoad32(block + 6) >> 4) & LimbMask);
            UInt32 h3 = h[3] + ((Implementation::PolyLoad32(block + 9) >> 6) & LimbMask);
            UInt32 h4 = h[4] + ((Implementation::PolyLoad32(block + 12) >> 8) | highBit);

            UInt64 d0 = static_cast<UInt64>(h0) * r0 + static_cast<UInt64>(h1) * s4
                      + static_cast<UInt64>(h2) * s3 + static_cast<UInt64>(h3) * s2
                      + static_cast<UInt64>(h4) * s1;
            UInt64 d1 = static_cast<UInt64>(h0) * r1 + static_cast<UInt64>(h1) * r0
                      + static_cast<UInt64>(h2) * s4 + static_cast<UInt64>(h3) * s3
                      + static_cast<UInt64>(h4) * s2;
            UInt64 d2 = static_cast<UInt64>(h0) * r2 + static_cast<UInt64>(h1) * r1
                      + static_cast<UInt64>(h2) * r0 + static_cast<UInt64>(h3) * s4
                      + static_cast<UInt64>(h4) * s3;
            UInt64 d3 = static_cast<UInt64>(h0) * r3 + static_cast<UInt64>(h1) * r2
                      + static_cast<UInt64>(h2) * r1 + static_cast<UInt64>(h3) * r0
                      + static_cast<UInt64>(h4) * s4;
            UInt64 d4 = static_cast<UInt64>(h0) * r4 + static_cast<UInt64>(h1) * r3
                      + static_cast<UInt64>(h2) * r2 + static_cast<UInt64>(h3) * r1
                      + static_cast<UInt64>(h4) * r0;

            UInt32 carry = static_cast<UInt32>(d0 >> 26);
            h0 = static_cast<UInt32>(d0) & LimbMask;
            d1 += carry;
            carry = static_cast<UInt32>(d1 >> 26);
            h1 = static_cast<UInt32>(d1) & LimbMask;
            d2 += carry;
            carry = static_cast<UInt32>(d2 >> 26);
            h2 = static_cast<UInt32>(d2) & LimbMask;
            d3 += carry;
            carry = static_cast<UInt32>(d3 >> 26);
            h3 = static_cast<UInt32>(d3) & LimbMask;
            d4 += carry;
            carry = static_cast<UInt32>(d4 >> 26);
            h4 = static_cast<UInt32>(d4) & LimbMask;
            h0 += carry * 5u;
            carry = h0 >> 26;
            h0 &= LimbMask;
            h1 += carry;

            h[0] = h0;
            h[1] = h1;
            h[2] = h2;
            h[3] = h3;
            h[4] = h4;
        }

    public:
        /// <summary>提供 <c>Poly1305</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Poly1305() noexcept { Reset(nullptr); }

        /// <summary>构造 <c>Poly1305</c>：按参数初始化实例。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        explicit Poly1305(const Byte key[KeySize]) noexcept { Reset(key); }

        /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        void Reset(const Byte key[KeySize]) noexcept
        {
            std::memset(h, 0, sizeof(h));
            std::memset(pad, 0, sizeof(pad));
            std::memset(buffer, 0, sizeof(buffer));
            std::memset(r, 0, sizeof(r));
            buffered = 0;
            if (key == nullptr) { return; }

            // 掩码同时完成 r 的 clamp（清掉特定字节的高位/低位）
            r[0] = Implementation::PolyLoad32(key + 0) & 0x3FFFFFFu;
            r[1] = (Implementation::PolyLoad32(key + 3) >> 2) & 0x3FFFF03u;
            r[2] = (Implementation::PolyLoad32(key + 6) >> 4) & 0x3FFC0FFu;
            r[3] = (Implementation::PolyLoad32(key + 9) >> 6) & 0x3F03FFFu;
            r[4] = (Implementation::PolyLoad32(key + 12) >> 8) & 0x00FFFFFu;
            pad[0] = Implementation::PolyLoad32(key + 16);
            pad[1] = Implementation::PolyLoad32(key + 20);
            pad[2] = Implementation::PolyLoad32(key + 24);
            pad[3] = Implementation::PolyLoad32(key + 28);
        }

        /// <summary>提供 <c>Update</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Update(const void* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return; }
            const Byte* input = static_cast<const Byte*>(data);

            if (buffered != 0)
            {
                const SizeType needed = 16 - buffered;
                const SizeType take = length < needed ? length : needed;
                std::memcpy(buffer + buffered, input, take);
                buffered += take;
                input += take;
                length -= take;
                if (buffered == 16)
                {
                    ProcessBlock(buffer, 1u << 24);
                    buffered = 0;
                }
            }
            while (length >= 16)
            {
                ProcessBlock(input, 1u << 24);
                input += 16;
                length -= 16;
            }
            if (length != 0)
            {
                std::memcpy(buffer, input, length);
                buffered = length;
            }
        }

        /// <summary>函数 <c>Final</c>：按参数完成对应操作。</summary>
        /// <param name="tag">输入参数 <c>tag</c>。</param>
        /// <returns>操作结果。</returns>
        void Final(Byte tag[TagSize]) noexcept
        {
            if (buffered != 0)
            {
                buffer[buffered] = 1;      // pad10*1 的 "1" 紧跟消息尾
                for (SizeType i = buffered + 1; i < 16; ++i) { buffer[i] = 0; }
                ProcessBlock(buffer, 0);
                buffered = 0;
            }

            UInt32 h0 = h[0];
            UInt32 h1 = h[1];
            UInt32 h2 = h[2];
            UInt32 h3 = h[3];
            UInt32 h4 = h[4];
            UInt32 carry = h1 >> 26; h1 &= LimbMask; h2 += carry;
            carry = h2 >> 26; h2 &= LimbMask; h3 += carry;
            carry = h3 >> 26; h3 &= LimbMask; h4 += carry;
            carry = h4 >> 26; h4 &= LimbMask; h0 += carry * 5u;
            carry = h0 >> 26; h0 &= LimbMask; h1 += carry;

            UInt32 g0 = h0 + 5u; carry = g0 >> 26; g0 &= LimbMask;
            UInt32 g1 = h1 + carry; carry = g1 >> 26; g1 &= LimbMask;
            UInt32 g2 = h2 + carry; carry = g2 >> 26; g2 &= LimbMask;
            UInt32 g3 = h3 + carry; carry = g3 >> 26; g3 &= LimbMask;
            UInt32 g4 = h4 + carry - (1u << 26);

            // g4 的最高位为 1 表示 h < p（发生了借位），此时保留 h
            UInt32 selection = (g4 >> 31) - 1u;
            g0 &= selection; g1 &= selection; g2 &= selection; g3 &= selection; g4 &= selection;
            selection = ~selection;
            h0 = (h0 & selection) | g0;
            h1 = (h1 & selection) | g1;
            h2 = (h2 & selection) | g2;
            h3 = (h3 & selection) | g3;
            h4 = (h4 & selection) | g4;

            // 先把 5 个 26 位 limb 重打包成 4 个 32 位字（表示 h mod 2^128），
            // 再按 32 位字逐字加 s —— 顺序不能反，否则高 96 位会错。
            UInt32 word0 = h0 | (h1 << 26);
            UInt32 word1 = (h1 >> 6) | (h2 << 20);
            UInt32 word2 = (h2 >> 12) | (h3 << 14);
            UInt32 word3 = (h3 >> 18) | (h4 << 8);

            UInt64 accumulator = static_cast<UInt64>(word0) + pad[0];
            word0 = static_cast<UInt32>(accumulator);
            accumulator = static_cast<UInt64>(word1) + pad[1] + (accumulator >> 32);
            word1 = static_cast<UInt32>(accumulator);
            accumulator = static_cast<UInt64>(word2) + pad[2] + (accumulator >> 32);
            word2 = static_cast<UInt32>(accumulator);
            accumulator = static_cast<UInt64>(word3) + pad[3] + (accumulator >> 32);
            word3 = static_cast<UInt32>(accumulator);

            Implementation::PolyStore32(tag + 0, word0);
            Implementation::PolyStore32(tag + 4, word1);
            Implementation::PolyStore32(tag + 8, word2);
            Implementation::PolyStore32(tag + 12, word3);
        }

        /// <summary>执行计算并返回结果；复杂度与边界条件见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="tag">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Compute(const Byte key[KeySize], const void* data,
                                          SizeType length, Byte tag[TagSize]) noexcept
        {
            Poly1305 mac(key);
            mac.Update(data, length);
            mac.Final(tag);
        }

        /// <summary>一步式常量时间校验：标签匹配返回 true。</summary>
        /// <param name="key">一次性密钥（32 字节）。</param>
        /// <param name="data">消息字节。</param>
        /// <param name="length">消息长度。</param>
        /// <param name="tag">待校验的 16 字节标签。</param>
        /// <returns>标签与计算值一致时为 true。</returns>
        [[nodiscard]] static bool Verify(const Byte key[KeySize], const void* data,
                                         SizeType length, const Byte tag[TagSize]) noexcept
        {
            Byte expected[TagSize];
            Compute(key, data, length, expected);

            Byte difference = 0;
            for (SizeType i = 0; i < TagSize; ++i)
            {
                difference = static_cast<Byte>(difference | (expected[i] ^ tag[i]));
            }
            return difference == 0;
        }
    };
}  // namespace ASL::Cryptography

namespace ASL
{
    /// <summary>别名 <c>Cryptography::Poly1305</c>：等价于声明中的目标类型。</summary>
    using Cryptography::Poly1305;
}  // namespace ASL
