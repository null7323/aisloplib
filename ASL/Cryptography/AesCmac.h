#pragma once

// ============================================================================
//  ASL/Cryptography/AesCmac.h
//  AES-CMAC（NIST SP 800-38B, "The CMAC Mode for Authentication"）
//
//  为什么不是 CBC-MAC
//  --------------------------------------------------------------------------
//  朴素 CBC-MAC 只在消息长度固定时才是安全的 PRF：如果同一个密钥既能认证
//  短消息又能认证长消息，攻击者可以由 MAC(m1) 与 MAC(m2) 拼出 MAC(m1 || m2)
//  这样的合法值（长度扩展）。SP 800-38B 的 CMAC 用"最后一块额外异或一个由
//  密钥派生的子密钥"来封住这个缺口：最后一块的处理与消息长度绑定，且 K1/K2
//  的取值只有持有密钥的一方才能算出，因此不同长度的消息在结构上被区分开
//  （即所谓的域分离）。除最后一块外，其余部分就是标准 CBC-MAC 链。
//
//  算法（SP 800-38B §6.2）
//  --------------------------------------------------------------------------
//  1. 子密钥：L = AES_K(0^128)；K1 = L·x；K2 = K1·x。
//     这里的 "·x" 是 GF(2^128) 上乘以 x，即把 128 位串整体左移 1 位；
//     若被移出的最高位是 1，则按约简多项式 x^128 + x^7 + x^2 + x + 1
//     再异或 Rb = 0x87（低 8 位常量的作用就是模掉 x^128 那一位）。
//     这一位判断是 CMAC 最易写错的地方：忘记异或 0x87 只会在 L 的最高位
//     为 1 时才出错，而错误又只在"最后一块用到该子密钥"时暴露，
//     因此外部测试向量必须覆盖到这种情况。
//  2. 分块：M = M_1 || ... || M_n（n = ceil(len/128)，空消息取 n = 1）。
//  3. 最后一块：若消息非空且长度恰为 16 的整数倍，则 M_n ^= K1；
//     否则先补 0x80 再补 0（10* 填充），然后 ^= K2。
//     空消息视作 n = 1 且需要填充，故走 0x80||0^120 ^ K2 这一支。
//  4. 链：X_0 = 0^128，X_i = AES_K(X_{i-1} ^ M_i)，输出 X_n。
//
//  实现说明
//  --------------------------------------------------------------------------
//  分组运算完全复用 ASL/Cryptography/Symmetric.h 中的 Aes：
//      Aes(const void* key, SizeType keyBytes)   —— 支持 16 / 24 / 32 字节
//      void EncryptBlock(const Byte in[16], Byte out[16]) const noexcept
//  不另写 S 盒或轮函数，既避免两份实现漂移，也自动获得 AES-NI 加速路径。
//  由于 Aes 只接受 16/24/32 字节密钥，这里的公开入口同样只接受这三种长度，
//  其余长度一律在写入任何输出之前拒绝（否则 Aes::SetKey 会按默认 10 轮
//  静默扩展，产出不可预期的结果）。
//
//  安全边界
//  --------------------------------------------------------------------------
//  * CMAC 只保证完整性/真实性，不提供保密性；需要两者时用 AES-GCM 或
//    "加密 + CMAC"组合（Encrypt-then-MAC）。
//  * 标签截断（如 CMAC-96）会降低伪造代价：n 位标签的伪造成功率约为 2^-n，
//    截断到 12 字节后约 2^-96，对多数协议足够，但不要再截到 8 字节以下。
//  * 同一密钥下的 CMAC 输出次数应受协议约束，且不应把 CMAC 与同一密钥的
//    其他用途（如 CBC 加密）混用——子密钥派生自同一个 AES 密钥。
// ============================================================================

#include "../Core/Types.h"
#include "Symmetric.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>
    /// AES-CMAC 消息认证码（NIST SP 800-38B §6.2）。
    /// </summary>
    /// <remarks>
    /// <para>
    /// 支持 AES-128 / AES-192 / AES-256 三种密钥长度（16 / 24 / 32 字节）。
    /// 一次性入口 <see cref="TryCompute"/> 与流式入口 <see cref="Streaming"/>
    /// 共用同一份状态机，因此对同一消息两者结果必然相同。
    /// </para>
    /// <para>
    /// 需要短标签（例如 CMAC-96）时用 <see cref="TryComputeTruncated"/>，
    /// 它取完整 128 位标签的前缀，而不是另算一个短标签算法。
    /// </para>
    /// <para>
    /// 所有入口都不分配内存、不抛异常：密钥长度非法时返回 false，
    /// 并且在返回 false 之前不会触碰输出缓冲区。
    /// </para>
    /// </remarks>
    class AesCmac final
    {
    public:
        /// <summary>AES 分组长度（字节）。CMAC 的标签长度与此相同。</summary>
        static constexpr SizeType BlockSize = 16;

        /// <summary>最短可用密钥长度：AES-128。</summary>
        static constexpr SizeType MinimumKeySize = 16;

        /// <summary>最长可用密钥长度：AES-256。</summary>
        static constexpr SizeType MaximumKeySize = 32;

        /// <summary>
        /// 判断密钥长度是否被底层 AES 支持（16 / 24 / 32 字节）。
        /// </summary>
        /// <param name="keyLength">密钥字节数。</param>
        /// <returns>受支持返回 true。</returns>
        /// <remarks>
        /// 暴露此函数是为了让调用方在构造 <see cref="Streaming"/> 之前自检：
        /// 流式构造函数无法返回错误（签名由库的既有风格决定），
        /// 提前判断可以避免走到"非法密钥"的降级路径。
        /// </remarks>
        [[nodiscard]] static constexpr bool IsSupportedKeyLength(SizeType keyLength) noexcept
        {
            return keyLength == 16 || keyLength == 24 || keyLength == 32;
        }

        /// <summary>
        /// 一次性计算 128 位 CMAC 标签。
        /// </summary>
        /// <param name="key">密钥起点；<paramref name="keyLength"/> 必须为 16 / 24 / 32。</param>
        /// <param name="keyLength">密钥字节数。</param>
        /// <param name="message">消息起点；<paramref name="messageLength"/> 为 0 时可为 nullptr。</param>
        /// <param name="messageLength">消息字节数；0 表示空消息（仍会产生合法标签）。</param>
        /// <param name="tag">输出缓冲区，恰好 16 字节；失败时不被写入。</param>
        /// <returns>密钥长度合法且参数可用时返回 true，否则 false。</returns>
        /// <remarks>
        /// 内部直接驱动 <see cref="Streaming"/>，所以"一次性 = 任意分片流式"
        /// 是结构上成立的，而不是靠两套代码互相对齐。
        /// </remarks>
        [[nodiscard]] static bool TryCompute(const Byte* key, SizeType keyLength,
                                             const void* message, SizeType messageLength,
                                             Byte tag[BlockSize]) noexcept
        {
            // 先做完所有校验再写 tag：调用方拿到 false 时可以确信输出未被污染。
            if (key == nullptr || tag == nullptr)
            {
                return false;
            }
            if (!IsSupportedKeyLength(keyLength))
            {
                return false;
            }
            if (message == nullptr && messageLength != 0)
            {
                return false;
            }

            Streaming stream(key, keyLength);
            stream.Update(message, messageLength);
            stream.Final(tag);
            return true;
        }

        /// <summary>
        /// 计算任意长度截断的 CMAC 标签（AES-CMAC-96 等）。
        /// </summary>
        /// <param name="key">密钥起点；<paramref name="keyLength"/> 必须为 16 / 24 / 32。</param>
        /// <param name="keyLength">密钥字节数。</param>
        /// <param name="message">消息起点；<paramref name="messageLength"/> 为 0 时可为 nullptr。</param>
        /// <param name="messageLength">消息字节数。</param>
        /// <param name="tag">输出缓冲区，至少 <paramref name="tagLength"/> 字节；失败时不被写入。</param>
        /// <param name="tagLength">需要的标签字节数，取值 1..16。</param>
        /// <returns>参数全部合法时返回 true，否则 false。</returns>
        /// <remarks>
        /// 截断取的是完整 128 位标签的前缀（MSB 侧），这是 SP 800-38B 与
        /// RFC 4493 对短标签的约定：先算完整 CMAC 再丢弃尾部，而不是改变
        /// 最后一块的处理。取 0 字节没有意义，按非法参数处理。
        /// </remarks>
        [[nodiscard]] static bool TryComputeTruncated(const Byte* key, SizeType keyLength,
                                                      const void* message, SizeType messageLength,
                                                      Byte* tag, SizeType tagLength) noexcept
        {
            if (key == nullptr || tag == nullptr)
            {
                return false;
            }
            if (!IsSupportedKeyLength(keyLength))
            {
                return false;
            }
            if (tagLength == 0 || tagLength > BlockSize)
            {
                return false;
            }
            if (message == nullptr && messageLength != 0)
            {
                return false;
            }

            Byte full[BlockSize];
            Streaming stream(key, keyLength);
            stream.Update(message, messageLength);
            stream.Final(full);
            std::memcpy(tag, full, tagLength);
            return true;
        }

        /// <summary>
        /// CMAC 的流式版本：适合网络包、文件分块等无法一次性给出完整消息的场景。
        /// </summary>
        /// <remarks>
        /// <para>
        /// 使用顺序：构造时传入密钥 → 任意次 <see cref="Update"/> → <see cref="Final"/>。
        /// </para>
        /// <para>
        /// 状态机内部始终"扣留"最后一块不压缩。原因：CMAC 的最后一块要按
        /// "消息总长度是否为 16 的整数倍"选择 K1 或 K2，而流式输入在读完之前
        /// 无法知道当前块是不是最后一块。扣留一块的代价只是 16 字节缓冲，
        /// 却让 Update 的边界处理完全与分片方式无关（自检里用 1/7/16/17/31
        /// 字节分片验证过结果一致）。
        /// </para>
        /// <para>
        /// <see cref="Final"/> 不改变对象状态：它在栈上复制链值再终结，
        /// 因此可以重复调用得到相同标签，也可以在 Final 之后继续 Update
        /// （例如"先算前缀摘要，再补算后缀"）。
        /// </para>
        /// <para>
        /// 密钥长度非法（或密钥为空指针）时，构造函数无法报错，此对象进入
        /// 降级状态：<see cref="Final"/> 输出全零标签。全零是任何密钥都不可能
        /// 产生的 CMAC 值，因此这种失败是"显眼"的，而不是悄悄用一个错误的
        /// 密钥算出看似正常的标签。需要在运行期确定合法性时，先用
        /// <see cref="IsSupportedKeyLength"/> 判断。
        /// </para>
        /// <para>
        /// 对象不持有堆内存，拷贝语义为隐式按值拷贝，可用于分叉计算。
        /// </para>
        /// </remarks>
        class Streaming final
        {
        public:
            /// <summary>
            /// 以给定密钥初始化：派生子密钥并清零链值。
            /// </summary>
            /// <param name="key">密钥起点；长度必须为 16 / 24 / 32 字节。</param>
            /// <param name="keyLength">密钥字节数。</param>
            explicit Streaming(const Byte* key, SizeType keyLength)
                : cipher(key != nullptr ? key : ZeroKey(),
                         IsSupportedKeyLength(keyLength) ? keyLength : MinimumKeySize)
                , subkey1{}
                , subkey2{}
                , chain{}
                , buffer{}
                , bufferLength(0)
                , keyValid(key != nullptr && IsSupportedKeyLength(keyLength))
            {
                // Aes 没有默认构造函数，密钥扩展只能发生在初始化列表里；
                // 子密钥依赖扩展结果，因此在构造函数体内派生。
                /// <summary>函数 <c>DeriveSubkeys</c>：按参数完成对应操作。</summary>
                /// <returns>操作结果。</returns>
                DeriveSubkeys();

                // 链值 X_0 = 0^128（SP 800-38B §6.2 第 2 步）。
                /// <summary>函数 <c>memset</c>：按参数完成对应操作。</summary>
                /// <param name="chain">输入参数 <c>chain</c>。</param>
                /// <param name="arg2">输入参数 <c>0</c>。</param>
                /// <param name="BlockSize">输入参数 <c>BlockSize</c>。</param>
                /// <returns>操作结果。</returns>
                std::memset(chain, 0, BlockSize);
            }

            /// <summary>
            /// 追加一段消息。
            /// </summary>
            /// <param name="data">消息字节起点；<paramref name="length"/> 为 0 时可为 nullptr。</param>
            /// <param name="length">本段字节数。</param>
            /// <remarks>
            /// 分片方式不影响结果：只有当缓冲区已满且后面还有数据时，才把这块
            /// 当作"非最后一块"压缩进链，因此结束时缓冲区里保存的正是候选的
            /// 最后一块（可能是空消息的 0 字节）。
            /// </remarks>
            void Update(const void* data, SizeType length) noexcept
            {
                if (data == nullptr || length == 0)
                {
                    return;
                }

                const Byte* bytes = static_cast<const Byte*>(data);
                while (length > 0)
                {
                    if (bufferLength == BlockSize)
                    {
                        // 缓冲区已满且仍有输入 ⇒ 这一块后面一定还有数据，
                        // 可以按普通 CBC-MAC 块立即压缩。
                        Compress(buffer);
                        bufferLength = 0;
                    }

                    SizeType take = BlockSize - bufferLength;
                    if (take > length)
                    {
                        take = length;
                    }
                    std::memcpy(buffer + bufferLength, bytes, take);
                    bufferLength += take;
                    bytes += take;
                    length -= take;
                }
            }

            /// <summary>
            /// 终结并输出 16 字节标签；不改变对象状态，可重复调用。
            /// </summary>
            /// <param name="tag">输出缓冲区，恰好 16 字节。</param>
            /// <remarks>
            /// 最后一块的选择规则（SP 800-38B §6.2 第 2.3/2.4 步）：
            /// 消息非空且长度为 16 的整数倍时补 K1，否则（含空消息）先做
            /// 0x80||0* 填充再补 K2。两步都会把"长度是否整块"编码进最后一块，
            /// 这正是 CMAC 相对裸 CBC-MAC 的域分离来源。
            /// </remarks>
            void Final(Byte tag[BlockSize]) const noexcept
            {
                if (tag == nullptr)
                {
                    return;
                }

                if (!keyValid)
                {
                    // 显式的失败信号：全零标签不可能是任何密钥下的合法 CMAC。
                    std::memset(tag, 0, BlockSize);
                    return;
                }

                // 从零开始拷贝，避免 buffer 中上一块遗留的字节混进填充区。
                Byte last[BlockSize] = {};
                std::memcpy(last, buffer, bufferLength);

                if (bufferLength == BlockSize)
                {
                    XorInto(last, subkey1);
                }
                else
                {
                    last[bufferLength] = 0x80;
                    XorInto(last, subkey2);
                }

                // 在副本上完成最后一次链运算，故 Final 是 const 且可重复调用。
                Byte state[BlockSize];
                for (SizeType index = 0; index < BlockSize; ++index)
                {
                    state[index] = static_cast<Byte>(last[index] ^ chain[index]);
                }
                cipher.EncryptBlock(state, tag);
            }

        private:
            Aes cipher;                       // 复用 Symmetric.h 的 AES（含 AES-NI 路径）
            Byte subkey1[BlockSize];          // K1 = L·x，用于"整块结尾"
            Byte subkey2[BlockSize];          // K2 = K1·x，用于"需填充结尾"
            Byte chain[BlockSize];            // X_i，CBC-MAC 链值
            Byte buffer[BlockSize];           // 被扣留的最后一块候选
            SizeType bufferLength;            // buffer 中有效字节数，0..16
            bool keyValid;                    // 密钥长度是否合法（决定是否降级）

            /// <summary>加密全零块得到 L，再按 x 乘法派生出 K1、K2。</summary>
            /// <remarks>
            /// 之所以每次构造都重新派生，而不是缓存成静态表：子密钥与密钥绑定，
            /// 缓存就只能针对固定密钥，失去通用性；两次 AES 调用的开销相对
            /// 整条消息的压缩链可以忽略。
            /// </remarks>
            void DeriveSubkeys() noexcept
            {
                Byte zero[BlockSize] = {};
                Byte l[BlockSize];
                cipher.EncryptBlock(zero, l);   // L = AES_K(0^128)

                MultiplyByX(l, subkey1);        // K1 = L·x
                MultiplyByX(subkey1, subkey2);  // K2 = K1·x
            }

            /// <summary>把一个分组异或进链值并加密，推进 CBC-MAC 链。</summary>
            /// <param name="block">已就绪的 16 字节分组（不含链值）。</param>
            void Compress(const Byte block[BlockSize]) noexcept
            {
                Byte state[BlockSize];
                for (SizeType index = 0; index < BlockSize; ++index)
                {
                    state[index] = static_cast<Byte>(block[index] ^ chain[index]);
                }
                cipher.EncryptBlock(state, chain);
            }

            /// <summary>
            /// GF(2^128) 上乘以 x：整体左移 1 位，并按 Rb = 0x87 约简。
            /// </summary>
            /// <param name="input">输入分组。</param>
            /// <param name="output">输出分组；不得与 <paramref name="input"/> 重叠。</param>
            /// <remarks>
            /// 最高位必须先在移位前取出：移位之后它已经丢失，若在移位后判断
            /// 就永远为假，K1/K2 会在约一半的密钥上算错。Rb 只作用于最低字节，
            /// 因为约简多项式除 x^128 外最高次项是 x^7，对应 0x87 的位 7..0。
            /// </remarks>
            static void MultiplyByX(const Byte input[BlockSize], Byte output[BlockSize]) noexcept
            {
                const bool carry = (input[0] & 0x80) != 0;

                for (SizeType index = 0; index < BlockSize - 1; ++index)
                {
                    output[index] = static_cast<Byte>((input[index] << 1) | (input[index + 1] >> 7));
                }
                output[BlockSize - 1] = static_cast<Byte>(input[BlockSize - 1] << 1);

                if (carry)
                {
                    output[BlockSize - 1] ^= 0x87;
                }
            }

            /// <summary>把 <paramref name="mask"/> 异或进 <paramref name="target"/>。</summary>
            /// <param name="target">被修改的分组。</param>
            /// <param name="mask">异或掩码（K1 或 K2）。</param>
            static void XorInto(Byte target[BlockSize], const Byte mask[BlockSize]) noexcept
            {
                for (SizeType index = 0; index < BlockSize; ++index)
                {
                    target[index] = static_cast<Byte>(target[index] ^ mask[index]);
                }
            }

            /// <summary>降级路径使用的全零密钥，仅为让 Aes 能完成构造。</summary>
            /// <returns>指向 16 字节全零常量的指针。</returns>
            [[nodiscard]] static const Byte* ZeroKey() noexcept
            {
                static const Byte zeros[BlockSize] = {};
                return zeros;
            }
        };
    };
}
