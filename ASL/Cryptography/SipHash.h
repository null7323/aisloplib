#pragma once

// ============================================================================
//  ASL/Cryptography/SipHash.h
//  SipHash-2-4 / SipHash-1-3（Aumasson & Bernstein, 2012）—— 带密钥的短消息 PRF
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  SipHash 由 Jean-Philippe Aumasson 与 Daniel J. Bernstein 在
//  "SipHash: a fast short-input PRF"（2012，INDOCRYPT）中提出，用来替代
//  哈希表里"直接对不可信键做通用哈希"的做法：攻击者若能预测桶索引，就能
//  构造大量碰撞把 O(1) 查找退化成 O(n)（哈希洪泛 / HashDoS）。SipHash 用
//  128 位密钥把键映射到 64 位输出，密钥未知时攻击者无法预测输出，因此
//  Rust / Python / Ruby / Perl 等语言与 Linux 内核都把它作为默认键哈希。
//
//  算法结构（对应参考实现 siphash24.c）
//  --------------------------------------------------------------------------
//  1. 128 位密钥拆成两个小端 64 位字 k0 / k1，与四个固定常量异或得到
//     初态 v0..v3（常量取自作者姓氏 "somepseudorandomlygeneratedbytes" 的
//     ASCII 分段，是"nothing up my sleeve"式的固定值）；
//  2. 每读入 8 字节小端字 m，执行 v3 ^= m、c 轮 SipRound、v0 ^= m。
//     c 越大，攻击者构造差分的代价越高；
//  3. 尾部不足 8 字节按小端拼进 b，并把消息总长度（模 256）放到 b 的最高
//     字节：长度参与压缩是 SipHash 域分离的关键，否则 "abc" 与 "abc\0" 这类
//     不同长度但填充相同的输入会得到同一输出；
//  4. 终结时 v2 ^= 0xff 做域分离，再执行 d 轮 SipRound，输出 v0^v1^v2^v3。
//
//  安全边界（必须如实告知使用者）
//  --------------------------------------------------------------------------
//  * SipHash 输出只有 64 位，不是通用密码学哈希：抗碰撞强度约 2^32（生日界），
//    不能替代 SHA-256 / BLAKE3 做完整性校验或签名摘要；
//  * 它是 PRF 而非 MAC 标准（没有像 HMAC 那样的长度扩展证明结构），
//    不可与"加密"混用；密钥必须保密且随机，重复使用同一密钥但泄露输出
//    会削弱其安全性；
//  * 2-4 是论文推荐的主力参数；1-3 每字节少 2 轮 SipRound，速度更快但
//    声称的安全裕度更小，只在性能敏感且沿用既有格式（例如某些协议的
//    校验字段）时使用。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Cryptography
{
    /// <summary>
    /// SipHash 带密钥哈希（Aumasson &amp; Bernstein, 2012）。
    /// </summary>
    /// <remarks>
    /// <para>
    /// 提供两种参数化：<see cref="Compute24"/>（2 轮压缩 / 4 轮终结，论文推荐）
    /// 与 <see cref="Compute13"/>（1 轮压缩 / 3 轮终结，更快、抗碰撞更弱）。
    /// 两者对同一输入必然给出不同结果，且不可互相替代——c/d 是算法身份的一部分。
    /// </para>
    /// <para>
    /// 一次性入口直接遍历输入、不分配内存；<see cref="Streaming"/> 适合需要
    /// 分段喂数据（网络包、文件块）的大输入场景，且只实现 2-4 这一组参数，
    /// 因为流式接口若同时支持 1-3 需要再复制一份状态机，收益不足以抵消复杂度。
    /// </para>
    /// <para>
    /// 全部运算只依赖 64 位无符号加、异或、循环移位，不涉及乘法与查表，
    /// 因此没有数据相关的内存访问模式，天然抵抗缓存计时侧信道；这也是论文
    /// 选择 ARX 结构的理由之一。
    /// </para>
    /// </remarks>
    class SipHash final
    {
    public:
        /// <summary>
        /// 计算 SipHash-2-4：2 轮压缩、4 轮终结。
        /// </summary>
        /// <param name="key">16 字节密钥；前 8 字节为 k0，后 8 字节为 k1（均按小端解释）。</param>
        /// <param name="data">输入字节起点；<paramref name="length"/> 为 0 时可为 nullptr。</param>
        /// <param name="length">输入字节长度。</param>
        /// <returns>64 位哈希值。</returns>
        /// <remarks>
        /// 这是论文推荐的主力参数，也是参考实现 siphash24.c 的行为：
        /// 每 8 字节做 2 轮 SipRound，终结做 4 轮。对短键（哈希表场景）
        /// 约每字节 1 个周期量级，明显快于 SHA-256。
        /// </remarks>
        [[nodiscard]] static UInt64 Compute24(const Byte key[16], const void* data, SizeType length) noexcept
        {
            return Compute<2, 4>(key, data, length);
        }

        /// <summary>
        /// 计算 SipHash-1-3：更快的变体，抗碰撞弱于 2-4。
        /// </summary>
        /// <param name="key">16 字节密钥；前 8 字节为 k0，后 8 字节为 k1（均按小端解释）。</param>
        /// <param name="data">输入字节起点；<paramref name="length"/> 为 0 时可为 nullptr。</param>
        /// <param name="length">输入字节长度。</param>
        /// <returns>64 位哈希值。</returns>
        /// <remarks>
        /// 论文把 1-3 列为性能优先的备选参数：压缩轮数与终结轮数各减 1，
        /// 每 8 字节少 2 次 SipRound，短输入上大致快 1.5 倍。代价是差分 /
        /// 伪造攻击的安全裕度下降（论文给出的攻击复杂度随之显著降低），
        /// 因此除非协议已经固定该参数，否则应优先使用 <see cref="Compute24"/>。
        /// 注意 1-3 与 2-4 的结果不兼容，混用会造成静默的校验失败。
        /// </remarks>
        [[nodiscard]] static UInt64 Compute13(const Byte key[16], const void* data, SizeType length) noexcept
        {
            return Compute<1, 3>(key, data, length);
        }

        /// <summary>
        /// SipHash-2-4 的流式版本（大输入避免一次性缓冲）。
        /// </summary>
        /// <remarks>
        /// <para>
        /// 使用顺序：构造时传入密钥 → 任意次 <see cref="Update"/> → <see cref="Final"/>。
        /// <see cref="Final"/> 是 const 的，可在同一状态上重复调用并得到相同结果
        /// （内部先复制状态再终结），便于"算一次摘要、同时输出到多处"的场景。
        /// </para>
        /// <para>
        /// 只支持 2-4：长度字节与轮数参数在构造时固定，不提供 1-3 的流式入口，
        /// 以避免两套状态机并存带来的误用（例如对一个流一半用 2-4、一半用 1-3）。
        /// 若确需 1-3，用 <see cref="Compute13"/> 一次性计算。
        /// </para>
        /// <para>
        /// 对象自身不做动态分配；拷贝语义为隐式生成的按值拷贝，可用于"分叉"
        /// 计算（例如对同一前缀的两个不同后缀分别求值）。
        /// </para>
        /// </remarks>
        class Streaming final
        {
        public:
            /// <summary>
            /// 以 16 字节密钥初始化状态。
            /// </summary>
            /// <param name="key">16 字节密钥；前 8 字节为 k0，后 8 字节为 k1（均按小端解释）。</param>
            /// <remarks>
            /// 初态由四个固定常量与 k0/k1 异或得到，与一次性入口完全一致；
            /// 因此对同一消息，流式与一次性结果必然相同（自检中已逐条核对）。
            /// </remarks>
            explicit Streaming(const Byte key[16]) noexcept
            {
                SipHash::Initialize(key, state0, state1, state2, state3);
            }

            /// <summary>
            /// 追加一段输入。
            /// </summary>
            /// <param name="data">输入字节起点；<paramref name="length"/> 为 0 时可为 nullptr。</param>
            /// <param name="length">本段字节数。</param>
            /// <remarks>
            /// 段边界无关紧要：内部把不足 8 字节的残余留在缓冲区，凑满一个
            /// 64 位字立即压缩。这里之所以能"凑满即压"，是因为 SipHash 的
            /// 末块判定不依赖"后面还有没有数据"——尾部规则只作用于最终不足
            /// 8 字节的部分，长度字节在 <see cref="Final"/> 时才并入。
            /// 总长度按 64 位累加，只取低 8 位进入末块，与参考实现一致。
            /// </remarks>
            void Update(const void* data, SizeType length) noexcept
            {
                if (data == nullptr || length == 0)
                {
                    return;
                }

                const Byte* bytes = static_cast<const Byte*>(data);
                totalLength += static_cast<UInt64>(length);

                while (length > 0)
                {
                    // 快路径：缓冲区已空且本段还剩整块时，直接在输入上压缩，
                    // 省掉一次往返缓冲区；大输入（文件 / 网络流）走的就是这条路径。
                    if (bufferLength == 0 && length >= BlockSize)
                    {
                        const UInt64 block = LoadLittleEndian(bytes);
                        SipHash::Compress(state0, state1, state2, state3, block, 2);
                        bytes += BlockSize;
                        length -= BlockSize;
                        continue;
                    }

                    // 慢路径：把不足一块的字节并入缓冲区；凑满就压缩，
                    // 循环结束时缓冲区里剩下的必然是不足 8 字节的尾部。
                    SizeType take = BlockSize - bufferLength;
                    if (take > length)
                    {
                        take = length;
                    }

                    for (SizeType index = 0; index < take; ++index)
                    {
                        buffer[bufferLength + index] = bytes[index];
                    }

                    bufferLength += take;
                    bytes += take;
                    length -= take;

                    if (bufferLength == BlockSize)
                    {
                        const UInt64 block = LoadLittleEndian(buffer);
                        SipHash::Compress(state0, state1, state2, state3, block, 2);
                        bufferLength = 0;
                    }
                }
            }

            /// <summary>
            /// 终结并返回 64 位哈希值；不改变对象状态，可重复调用。
            /// </summary>
            /// <returns>64 位哈希值，与 <see cref="Compute24"/> 对同一消息的结果相同。</returns>
            /// <remarks>
            /// 在状态副本上执行：把残余字节与 <c>(length &amp; 0xff) &lt;&lt; 56</c> 拼成末块，
            /// 做 <c>v3 ^= b</c> / 2 轮 SipRound / <c>v0 ^= b</c>，再 <c>v2 ^= 0xff</c>
            /// 并做 4 轮终结，最后返回四个状态字的异或。先复制再终结是为了让
            /// 调用方无需"再算一次"就能取到结果，且避免 const 接口修改成员。
            /// </remarks>
            [[nodiscard]] UInt64 Final() const noexcept
            {
                UInt64 v0 = state0;
                UInt64 v1 = state1;
                UInt64 v2 = state2;
                UInt64 v3 = state3;

                // 长度只保留低 8 位：参考实现同样是 (uint64_t)inlen << 56，
                // 更高的位在移位时被丢弃，这里显式取模以表达同样的语义。
                UInt64 tail = static_cast<UInt64>(totalLength & 0xFFu) << 56;
                for (SizeType index = 0; index < bufferLength; ++index)
                {
                    tail |= static_cast<UInt64>(buffer[index]) << (index * 8);
                }

                v3 ^= tail;
                SipHash::Round(v0, v1, v2, v3);
                SipHash::Round(v0, v1, v2, v3);
                v0 ^= tail;

                v2 ^= 0xFFu;
                SipHash::Round(v0, v1, v2, v3);
                SipHash::Round(v0, v1, v2, v3);
                SipHash::Round(v0, v1, v2, v3);
                SipHash::Round(v0, v1, v2, v3);

                return v0 ^ v1 ^ v2 ^ v3;
            }

        private:
            /// <summary>一个压缩块的长度（SipHash 的字宽，字节）。</summary>
            static constexpr SizeType BlockSize = 8;

            /// <summary>状态字 v0。</summary>
            UInt64 state0 = 0;
            /// <summary>状态字 v1。</summary>
            UInt64 state1 = 0;
            /// <summary>状态字 v2。</summary>
            UInt64 state2 = 0;
            /// <summary>状态字 v3。</summary>
            UInt64 state3 = 0;
            /// <summary>尚未凑满一个 64 位字的尾部字节。</summary>
            Byte buffer[BlockSize] = {};
            /// <summary>缓冲区中已有的字节数（0..7）。</summary>
            SizeType bufferLength = 0;
            /// <summary>已喂入的总字节数；只有低 8 位参与末块构造。</summary>
            UInt64 totalLength = 0;
        };

    private:
        /// <summary>初态常量 v0（"somepseudorandomlygeneratedbytes" 的首段）。</summary>
        static constexpr UInt64 InitV0 = 0x736F6D6570736575ull;
        /// <summary>初态常量 v1。</summary>
        static constexpr UInt64 InitV1 = 0x646F72616E646F6Dull;
        /// <summary>初态常量 v2。</summary>
        static constexpr UInt64 InitV2 = 0x6C7967656E657261ull;
        /// <summary>初态常量 v3。</summary>
        static constexpr UInt64 InitV3 = 0x7465646279746573ull;

        /// <summary>
        /// 64 位循环左移。
        /// </summary>
        /// <param name="value">输入值。</param>
        /// <param name="bits">位数（1..63；本文件内不会传 0，故无需处理 <c>&gt;&gt; 64</c> 的未定义行为）。</param>
        /// <returns>循环左移结果。</returns>
        [[nodiscard]] static UInt64 RotateLeft(UInt64 value, Int32 bits) noexcept
        {
            return (value << bits) | (value >> (64 - bits));
        }

        /// <summary>
        /// 按小端从内存读入 64 位。
        /// </summary>
        /// <param name="data">至少 8 字节可读的起点。</param>
        /// <returns>读出的 64 位字。</returns>
        /// <remarks>
        /// 逐字节移位而不是 <c>memcpy</c> 到整数：这样既不依赖宿主字节序，
        /// 也避免未对齐访问与别名规则问题；编译器会把它折叠成单条加载 +
        /// 必要时的一次 <c>bswap</c>。
        /// </remarks>
        [[nodiscard]] static UInt64 LoadLittleEndian(const Byte* data) noexcept
        {
            UInt64 value = 0;
            for (Int32 index = 0; index < 8; ++index)
            {
                value |= static_cast<UInt64>(data[index]) << (index * 8);
            }
            return value;
        }

        /// <summary>
        /// 由密钥推导四个状态字。
        /// </summary>
        /// <param name="key">16 字节密钥。</param>
        /// <param name="v0">输出：状态字 v0。</param>
        /// <param name="v1">输出：状态字 v1。</param>
        /// <param name="v2">输出：状态字 v2。</param>
        /// <param name="v3">输出：状态字 v3。</param>
        /// <remarks>
        /// v0/v2 异或 k0，v1/v3 异或 k1。四个常量本身是公开的，全部安全性
        /// 来自 k0/k1 的保密性——这正是"带密钥"的含义，也是它无法被
        /// 无密钥环境下的通用哈希替代的原因。
        /// </remarks>
        static void Initialize(const Byte* key,
                               UInt64& v0,
                               UInt64& v1,
                               UInt64& v2,
                               UInt64& v3) noexcept
        {
            const UInt64 k0 = LoadLittleEndian(key);
            const UInt64 k1 = LoadLittleEndian(key + 8);

            v0 = InitV0 ^ k0;
            v1 = InitV1 ^ k1;
            v2 = InitV2 ^ k0;
            v3 = InitV3 ^ k1;
        }

        /// <summary>
        /// 一轮 SipRound：四个状态字上的 ARX 混合（加、循环移位、异或）。
        /// </summary>
        /// <param name="v0">状态字 v0。</param>
        /// <param name="v1">状态字 v1。</param>
        /// <param name="v2">状态字 v2。</param>
        /// <param name="v3">状态字 v3。</param>
        /// <remarks>
        /// 逐字照录论文 / siphash24.c 的 <c>SIPROUND</c> 宏：
        /// <code>
        /// v0 += v1; v1 = rotl(v1,13); v1 ^= v0; v0 = rotl(v0,32);
        /// v2 += v3; v3 = rotl(v3,16); v3 ^= v2;
        /// v0 += v3; v3 = rotl(v3,21); v3 ^= v0;
        /// v2 += v1; v1 = rotl(v1,17); v1 ^= v2; v2 = rotl(v2,32);
        /// </code>
        /// 移位量 13/16/21/17/32 是论文选定的扩散参数：每一位输入在少数几轮内
        /// 就能影响全部四个字，因此 2 轮已足以抵抗短消息上的差分攻击。
        /// 注意顺序不可交换——v0 在第二组之前就已被重排，改动一处即产生
        /// 与参考向量完全不同的输出。
        /// </remarks>
        static void Round(UInt64& v0, UInt64& v1, UInt64& v2, UInt64& v3) noexcept
        {
            v0 += v1;
            v1 = RotateLeft(v1, 13);
            v1 ^= v0;
            v0 = RotateLeft(v0, 32);

            v2 += v3;
            v3 = RotateLeft(v3, 16);
            v3 ^= v2;

            v0 += v3;
            v3 = RotateLeft(v3, 21);
            v3 ^= v0;

            v2 += v1;
            v1 = RotateLeft(v1, 17);
            v1 ^= v2;
            v2 = RotateLeft(v2, 32);
        }

        /// <summary>
        /// 压缩一个 64 位消息字：<c>v3 ^= m</c>、c 轮 SipRound、<c>v0 ^= m</c>。
        /// </summary>
        /// <param name="v0">状态字 v0。</param>
        /// <param name="v1">状态字 v1。</param>
        /// <param name="v2">状态字 v2。</param>
        /// <param name="v3">状态字 v3。</param>
        /// <param name="message">按小端读入的 64 位消息字。</param>
        /// <param name="rounds">压缩轮数 c（2-4 取 2，1-3 取 1）。</param>
        /// <remarks>
        /// 消息从 v3 进入、从 v0 离开，中间只经过轮置换而不做额外异或——
        /// 这个"两端夹住"的结构让每个消息字都直接影响最终异或项 v0，
        /// 同时保持结构可逆性分析上的清晰性。
        /// </remarks>
        static void Compress(UInt64& v0,
                             UInt64& v1,
                             UInt64& v2,
                             UInt64& v3,
                             UInt64 message,
                             Int32 rounds) noexcept
        {
            v3 ^= message;
            for (Int32 round = 0; round < rounds; ++round)
            {
                Round(v0, v1, v2, v3);
            }
            v0 ^= message;
        }

        /// <summary>
        /// 一次性计算的核心：按 c/d 参数完成压缩、尾部与终结。
        /// </summary>
        /// <typeparam name="CompressionRounds">压缩轮数 c。</typeparam>
        /// <typeparam name="FinalizationRounds">终结轮数 d。</typeparam>
        /// <param name="key">16 字节密钥。</param>
        /// <param name="data">输入字节起点。</param>
        /// <param name="length">输入字节长度。</param>
        /// <returns>64 位哈希值。</returns>
        /// <remarks>
        /// 用模板参数而不是运行时参数表达 c/d：轮数在编译期已知，
        /// 循环会被完全展开，2-4 与 1-3 各自生成一份无分支的内联代码。
        /// 尾部长度字节取自 <c>length &amp; 0xff</c>（而非 <c>(length &lt;&lt; 56)</c>
        /// 之外的任何变形），与参考实现 <c>b = (uint64_t)inlen &lt;&lt; 56</c> 等价。
        /// </remarks>
        template <Int32 CompressionRounds, Int32 FinalizationRounds>
        [[nodiscard]] static UInt64 Compute(const Byte key[16], const void* data, SizeType length) noexcept
        {
            UInt64 v0 = 0;
            UInt64 v1 = 0;
            UInt64 v2 = 0;
            UInt64 v3 = 0;
            Initialize(key, v0, v1, v2, v3);

            const Byte* bytes = static_cast<const Byte*>(data);
            SizeType remaining = length;

            while (remaining >= 8)
            {
                Compress(v0, v1, v2, v3, LoadLittleEndian(bytes), CompressionRounds);
                bytes += 8;
                remaining -= 8;
            }

            UInt64 tail = static_cast<UInt64>(length & 0xFFu) << 56;
            for (SizeType index = 0; index < remaining; ++index)
            {
                tail |= static_cast<UInt64>(bytes[index]) << (index * 8);
            }

            Compress(v0, v1, v2, v3, tail, CompressionRounds);

            // v2 ^= 0xff 是终结阶段的域分离：让"压缩态"与"终结态"不共享
            // 同一条轨迹，防止把中间状态直接当作输出伪造。
            v2 ^= 0xFFu;
            for (Int32 round = 0; round < FinalizationRounds; ++round)
            {
                Round(v0, v1, v2, v3);
            }

            return v0 ^ v1 ^ v2 ^ v3;
        }
    };
}  // namespace ASL::Cryptography
