#pragma once

// ============================================================================
//  ASL/Cryptography/Sm3Sm4.h
//  国密 SM3 密码杂凑算法 + SM4 分组密码算法（GB/T 32905-2016 / GB/T 32907-2016）
//
//  为什么放在同一个头
//  --------------------------------------------------------------------------
//  SM3 与 SM4 同属国家密码管理局发布的商用密码算法体系，常被一同使用
//  （如 SM2 签名中 SM3 做摘要、TLS 国密套件中 SM4 做对称加密、PBKDF 派生等）。
//  二者体量都不大，合并成一个头既减少聚合头的行数，也方便用户按"国密"整体引入。
//
//  设计要点 / 与国标的对应
//  --------------------------------------------------------------------------
//  1. SM3 采用增量接口（Reset / Update / Final），消息长度用 64 位计数器记录，
//     填充规则与 SHA-256 相同（0x80 + 0* + 64 位大端比特长度）；
//  2. SM4 只实现分组原语（16 字节块），不实现 ECB/CBC 等工作模式——模式属于
//     对称密码层（见 Symmetric.h）的职责，避免在本头里重复整套模式逻辑；
//  3. 所有多字节整数一律"大端读入、大端写出"，与国标中数据以字节流表示的约定
//     一致，避免依赖宿主字节序；
//  4. S 盒、CK、FK 均逐字节照录 GB/T 32907-2016 表 1 / 第 5.2 节，不运行时生成，
//     以保证与官方测试向量逐字节一致。
//

#include "../Collections/List.h"
#include "../Core/Types.h"

namespace ASL::Cryptography
{
    /// <summary>
    /// SM3 密码杂凑算法（GB/T 32905-2016），输出固定 256 位（32 字节）摘要。
    /// </summary>
    /// <remarks>
    /// 支持增量计算：可多次 <see cref="Update"/> 后调用一次 <see cref="Final"/>。
    /// 内部保存 8 个 32 位链值、一个 64 字节分组缓冲和 64 位字节计数器；
    /// 消息长度上限为 2^61-1 字节（国标填充域只有 64 位）。
    /// </remarks>
    class Sm3 final
    {
    public:
        /// <summary>摘要长度（字节），恒为 32。</summary>
        static constexpr SizeType DigestSize = 32;

    private:
        /// <summary>压缩函数分组长度（字节），GB/T 32905 第 4.1 节规定为 512 位。</summary>
        static constexpr SizeType BlockSize = 64;

        /// <summary>
        /// GB/T 32905-2016 第 3.4 节给定的初始向量 IV，大端顺序。
        /// </summary>
        static constexpr UInt32 InitialVector[8] = {
            0x7380166fu, 0x4914b2b9u, 0x172442d7u, 0xda8a0600u,
            0xa96f30bcu, 0x163138aau, 0xe38dee4du, 0xb0fb0e4eu
        };

        /// <summary>8 个链值（字寄存器）。</summary>
        UInt32 state[8] = {};

        /// <summary>尚未压缩的字节缓冲区。</summary>
        Byte buffer[BlockSize] = {};

        /// <summary>缓冲区中已有的字节数，取值 0..63。</summary>
        SizeType bufferLength = 0;

        /// <summary>已送入 <see cref="Update"/> 的总字节数，用于填充末尾的 64 位长度域。</summary>
        UInt64 byteCount = 0;

        /// <summary>
        /// 32 位循环左移；SM3 各置换的移位量都小于 32，这里统一取模以防越界。
        /// </summary>
        /// <param name="value">待移位字。</param>
        /// <param name="bits">左移位数。</param>
        /// <returns>循环左移后的字。</returns>
        /// <remarks>用无符号字实现，避免有符号左移的实现定义行为。</remarks>
        [[nodiscard]] static UInt32 RotateLeft(UInt32 value, int bits) noexcept
        {
            const UInt32 shift = static_cast<UInt32>(bits) & 31u;
            return (value << shift) | (value >> ((32u - shift) & 31u));
        }

        /// <summary>按大端序从字节缓冲读取一个 32 位字。</summary>
        /// <param name="data">至少 4 字节的起点。</param>
        /// <returns>读出的字。</returns>
        /// <remarks>手工按字节拼装，不对齐安全，且不依赖宿主字节序。</remarks>
        [[nodiscard]] static UInt32 LoadBigEndian(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) |
                   (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) |
                   static_cast<UInt32>(data[3]);
        }

        /// <summary>按大端序把一个 32 位字写入字节缓冲。</summary>
        /// <param name="data">至少 4 字节的目标。</param>
        /// <param name="value">待写入的字。</param>
        /// <remarks>与国标输出约定一致：摘要按字从高字节到低字节排列。</remarks>
        static void StoreBigEndian(Byte* data, UInt32 value) noexcept
        {
            data[0] = static_cast<Byte>(value >> 24);
            data[1] = static_cast<Byte>(value >> 16);
            data[2] = static_cast<Byte>(value >> 8);
            data[3] = static_cast<Byte>(value);
        }

        /// <summary>置换函数 P0(X) = X ⊕ (X &lt;&lt;&lt; 9) ⊕ (X &lt;&lt;&lt; 17)。</summary>
        /// <param name="x">输入字。</param>
        /// <returns>置换结果。</returns>
        /// <remarks>定义见 GB/T 32905-2016 第 3.2 节，用于压缩函数的 E 寄存器更新。</remarks>
        [[nodiscard]] static UInt32 Permute0(UInt32 x) noexcept
        {
            return x ^ RotateLeft(x, 9) ^ RotateLeft(x, 17);
        }

        /// <summary>置换函数 P1(X) = X ⊕ (X &lt;&lt;&lt; 15) ⊕ (X &lt;&lt;&lt; 23)。</summary>
        /// <param name="x">输入字。</param>
        /// <returns>置换结果。</returns>
        /// <remarks>定义见 GB/T 32905-2016 第 3.3 节，用于消息扩展 W[j]。</remarks>
        [[nodiscard]] static UInt32 Permute1(UInt32 x) noexcept
        {
            return x ^ RotateLeft(x, 15) ^ RotateLeft(x, 23);
        }

        /// <summary>布尔函数 FF_j，前 16 轮为异或，其余轮为多数函数。</summary>
        /// <param name="x">字 X。</param>
        /// <param name="y">字 Y。</param>
        /// <param name="z">字 Z。</param>
        /// <param name="round">轮号 j（0..63）。</param>
        /// <returns>函数值。</returns>
        /// <remarks>分段定义见 GB/T 32905-2016 第 4.3.2 节。</remarks>
        [[nodiscard]] static UInt32 FF(UInt32 x, UInt32 y, UInt32 z, int round) noexcept
        {
            return round < 16 ? (x ^ y ^ z) : ((x & y) | (x & z) | (y & z));
        }

        /// <summary>布尔函数 GG_j，前 16 轮为异或，其余轮为 (X∧Y)∨(¬X∧Z)。</summary>
        /// <param name="x">字 X。</param>
        /// <param name="y">字 Y。</param>
        /// <param name="z">字 Z。</param>
        /// <param name="round">轮号 j（0..63）。</param>
        /// <returns>函数值。</returns>
        /// <remarks>分段定义见 GB/T 32905-2016 第 4.3.2 节。</remarks>
        [[nodiscard]] static UInt32 GG(UInt32 x, UInt32 y, UInt32 z, int round) noexcept
        {
            return round < 16 ? (x ^ y ^ z) : ((x & y) | (~x & z));
        }

        /// <summary>压缩一个 64 字节分组，更新 8 个链值。</summary>
        /// <param name="block">分组起点，至少 64 字节。</param>
        /// <remarks>
        /// 先按第 4.2 节做消息扩展得到 W[0..67] 与 W'[0..63]，再按第 4.3 节迭代
        /// 64 轮；最后按 V(k+1) = V(k) ⊕ (A..H) 反馈回链值。
        /// </remarks>
        void Compress(const Byte* block) noexcept
        {
            UInt32 w[68] = {};
            UInt32 wp[64] = {};

            for (int index = 0; index < 16; ++index)
            {
                w[index] = LoadBigEndian(block + index * 4);
            }
            for (int index = 16; index < 68; ++index)
            {
                // GB/T 32905-2016 第 4.2 节消息扩展式。
                w[index] = Permute1(w[index - 16] ^ w[index - 9] ^ RotateLeft(w[index - 3], 15)) ^
                           RotateLeft(w[index - 13], 7) ^ w[index - 6];
            }
            for (int index = 0; index < 64; ++index)
            {
                wp[index] = w[index] ^ w[index + 4];
            }

            UInt32 a = state[0];
            UInt32 b = state[1];
            UInt32 c = state[2];
            UInt32 d = state[3];
            UInt32 e = state[4];
            UInt32 f = state[5];
            UInt32 g = state[6];
            UInt32 h = state[7];

            for (int round = 0; round < 64; ++round)
            {
                // T_j 分段常量，见第 4.3.2 节；移位量取 round（内部按 32 取模）。
                const UInt32 t = round < 16 ? 0x79cc4519u : 0x7a879d8au;
                const UInt32 a12 = RotateLeft(a, 12);
                const UInt32 ss1 = RotateLeft(a12 + e + RotateLeft(t, round), 7);
                const UInt32 ss2 = ss1 ^ a12;
                const UInt32 tt1 = FF(a, b, c, round) + d + ss2 + wp[round];
                const UInt32 tt2 = GG(e, f, g, round) + h + ss1 + w[round];

                d = c;
                c = RotateLeft(b, 9);
                b = a;
                a = tt1;
                h = g;
                g = RotateLeft(f, 19);
                f = e;
                e = Permute0(tt2);
            }

            state[0] ^= a;
            state[1] ^= b;
            state[2] ^= c;
            state[3] ^= d;
            state[4] ^= e;
            state[5] ^= f;
            state[6] ^= g;
            state[7] ^= h;
        }

    public:
        /// <summary>构造处于初始 IV 状态的哈希器。</summary>
        /// <remarks>等价于默认构造后立即调用 <see cref="Reset"/>。</remarks>
        Sm3() noexcept
        {
            Reset();
        }

        /// <summary>复位到初始 IV 状态，丢弃已累积的数据。</summary>
        /// <remarks>链值取 GB/T 32905-2016 第 3.4 节 IV，缓冲与计数器清零。</remarks>
        void Reset() noexcept
        {
            for (int index = 0; index < 8; ++index)
            {
                state[index] = InitialVector[index];
            }
            bufferLength = 0;
            byteCount = 0;
        }

        /// <summary>追加一段数据。</summary>
        /// <param name="data">数据起点；为空或 <paramref name="length"/> 为 0 时忽略。</param>
        /// <param name="length">字节数。</param>
        /// <remarks>满 64 字节即压缩，未满部分留在缓冲中等待后续数据或 <see cref="Final"/>。</remarks>
        void Update(const void* data, SizeType length) noexcept
        {
            const Byte* input = static_cast<const Byte*>(data);
            if (input == nullptr || length == 0)
            {
                return;
            }

            byteCount += static_cast<UInt64>(length);
            while (length > 0)
            {
                if (bufferLength == BlockSize)
                {
                    Compress(buffer);
                    bufferLength = 0;
                }
                SizeType take = BlockSize - bufferLength;
                if (take > length)
                {
                    take = length;
                }
                for (SizeType index = 0; index < take; ++index)
                {
                    buffer[bufferLength + index] = input[index];
                }
                bufferLength += take;
                input += take;
                length -= take;
            }
        }

        /// <summary>结束消息并输出 32 字节摘要。</summary>
        /// <param name="out">输出缓冲，至少 <see cref="DigestSize"/> 字节。</param>
        /// <remarks>
        /// 按 GB/T 32905-2016 第 4.1 节填充：先置 0x80，再补 0 至 56 字节，
        /// 最后写入 64 位大端比特长度；若余量不足则在额外一个分组中完成。
        /// 调用后哈希器处于"已终结"状态，再次获取摘要请先 <see cref="Reset"/>。
        /// </remarks>
        void Final(Byte out[DigestSize]) noexcept
        {
            if (out == nullptr)
            {
                return;
            }

            if (bufferLength == BlockSize)
            {
                // 整块长度时缓冲区恰好装满：必须先压缩腾空，否则下面的 0x80
                // 会写到 buffer[64]（越界）。这也是 64 字节消息向量能暴露的边界。
                Compress(buffer);
                bufferLength = 0;
            }

            const UInt64 bitLength = byteCount * 8u;

            buffer[bufferLength++] = 0x80u;
            if (bufferLength > 56)
            {
                // 本块剩余空间不足以同时放下填充和 8 字节长度域：先补满并压缩。
                while (bufferLength < BlockSize)
                {
                    buffer[bufferLength++] = 0;
                }
                Compress(buffer);
                bufferLength = 0;
            }
            while (bufferLength < 56)
            {
                buffer[bufferLength++] = 0;
            }
            for (int index = 0; index < 8; ++index)
            {
                buffer[56 + index] = static_cast<Byte>(bitLength >> (56 - index * 8));
            }
            Compress(buffer);

            for (int index = 0; index < 8; ++index)
            {
                StoreBigEndian(out + index * 4, state[index]);
            }
            bufferLength = 0;
        }

        /// <summary>一次性计算消息的 SM3 摘要。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>长度为 <see cref="DigestSize"/> 的摘要字节列表。</returns>
        /// <remarks>内部构造临时哈希器，因此不影响任何已有实例。</remarks>
        [[nodiscard]] static Collections::List<Byte> Compute(const void* data, SizeType length)
        {
            Sm3 hasher;
            hasher.Update(data, length);
            Byte digest[DigestSize] = {};
            hasher.Final(digest);

            Collections::List<Byte> result;
            result.Resize(DigestSize, 0);
            Byte* target = result.Data();
            for (SizeType index = 0; index < DigestSize; ++index)
            {
                target[index] = digest[index];
            }
            return result;
        }
    };

    /// <summary>
    /// SM4 分组密码算法（GB/T 32907-2016），分组长度与密钥长度均为 128 位。
    /// </summary>
    /// <remarks>
    /// 本类只提供单分组加密 / 解密原语；ECB、CBC、CTR 等工作模式及填充方案
    /// 属于对称密码层的职责（见 Symmetric.h）。加解密共用同一轮函数，
    /// 解密仅将 32 个轮密钥逆序使用（GB/T 32907 第 6 节）。
    /// </remarks>
    class Sm4 final
    {
    public:
        /// <summary>分组长度（字节），国标规定为 128 位。</summary>
        static constexpr SizeType BlockSize = 16;

        /// <summary>密钥长度（字节），国标规定为 128 位。</summary>
        static constexpr SizeType KeySize = 16;

    private:
        /// <summary>轮数，GB/T 32907-2016 第 5.2 节规定为 32 轮。</summary>
        static constexpr SizeType RoundCount = 32;

        /// <summary>
        /// GB/T 32907-2016 表 1 的 S 盒，256 字节逐项照录（行号 = 高 4 位，列号 = 低 4 位）。
        /// </summary>
        /// <remarks>
        /// 例如 Sbox(0xEF) = 表中第 E 行第 F 列 = 0x84，与国标给出的示例一致。
        /// 不使用代数生成式，以确保与官方测试向量逐字节吻合。
        /// </remarks>
        static constexpr Byte SBox[256] = {
            0xd6, 0x90, 0xe9, 0xfe, 0xcc, 0xe1, 0x3d, 0xb7, 0x16, 0xb6, 0x14, 0xc2, 0x28, 0xfb, 0x2c, 0x05,
            0x2b, 0x67, 0x9a, 0x76, 0x2a, 0xbe, 0x04, 0xc3, 0xaa, 0x44, 0x13, 0x26, 0x49, 0x86, 0x06, 0x99,
            0x9c, 0x42, 0x50, 0xf4, 0x91, 0xef, 0x98, 0x7a, 0x33, 0x54, 0x0b, 0x43, 0xed, 0xcf, 0xac, 0x62,
            0xe4, 0xb3, 0x1c, 0xa9, 0xc9, 0x08, 0xe8, 0x95, 0x80, 0xdf, 0x94, 0xfa, 0x75, 0x8f, 0x3f, 0xa6,
            0x47, 0x07, 0xa7, 0xfc, 0xf3, 0x73, 0x17, 0xba, 0x83, 0x59, 0x3c, 0x19, 0xe6, 0x85, 0x4f, 0xa8,
            0x68, 0x6b, 0x81, 0xb2, 0x71, 0x64, 0xda, 0x8b, 0xf8, 0xeb, 0x0f, 0x4b, 0x70, 0x56, 0x9d, 0x35,
            0x1e, 0x24, 0x0e, 0x5e, 0x63, 0x58, 0xd1, 0xa2, 0x25, 0x22, 0x7c, 0x3b, 0x01, 0x21, 0x78, 0x87,
            0xd4, 0x00, 0x46, 0x57, 0x9f, 0xd3, 0x27, 0x52, 0x4c, 0x36, 0x02, 0xe7, 0xa0, 0xc4, 0xc8, 0x9e,
            0xea, 0xbf, 0x8a, 0xd2, 0x40, 0xc7, 0x38, 0xb5, 0xa3, 0xf7, 0xf2, 0xce, 0xf9, 0x61, 0x15, 0xa1,
            0xe0, 0xae, 0x5d, 0xa4, 0x9b, 0x34, 0x1a, 0x55, 0xad, 0x93, 0x32, 0x30, 0xf5, 0x8c, 0xb1, 0xe3,
            0x1d, 0xf6, 0xe2, 0x2e, 0x82, 0x66, 0xca, 0x60, 0xc0, 0x29, 0x23, 0xab, 0x0d, 0x53, 0x4e, 0x6f,
            0xd5, 0xdb, 0x37, 0x45, 0xde, 0xfd, 0x8e, 0x2f, 0x03, 0xff, 0x6a, 0x72, 0x6d, 0x6c, 0x5b, 0x51,
            0x8d, 0x1b, 0xaf, 0x92, 0xbb, 0xdd, 0xbc, 0x7f, 0x11, 0xd9, 0x5c, 0x41, 0x1f, 0x10, 0x5a, 0xd8,
            0x0a, 0xc1, 0x31, 0x88, 0xa5, 0xcd, 0x7b, 0xbd, 0x2d, 0x74, 0xd0, 0x12, 0xb8, 0xe5, 0xb4, 0xb0,
            0x89, 0x69, 0x97, 0x4a, 0x0c, 0x96, 0x77, 0x7e, 0x65, 0xb9, 0xf1, 0x09, 0xc5, 0x6e, 0xc6, 0x84,
            0x18, 0xf0, 0x7d, 0xec, 0x3a, 0xdc, 0x4d, 0x20, 0x79, 0xee, 0x5f, 0x3e, 0xd7, 0xcb, 0x39, 0x48
        };

        /// <summary>
        /// 系统参数 FK，GB/T 32907-2016 第 5.2 节，用于由密钥生成初始字。
        /// </summary>
        static constexpr UInt32 FK[4] = {
            0xa3b1bac6u, 0x56aa3350u, 0x677d9197u, 0xb27022dcu
        };

        /// <summary>
        /// 32 个轮常量 CK，GB/T 32907-2016 第 5.2 节；
        /// 生成式为 CK[i] = (4i)×7 ‖ (4i+1)×7 ‖ (4i+2)×7 ‖ (4i+3)×7（每字节 mod 256）。
        /// </summary>
        static constexpr UInt32 CK[RoundCount] = {
            0x00070e15u, 0x1c232a31u, 0x383f464du, 0x545b6269u,
            0x70777e85u, 0x8c939aa1u, 0xa8afb6bdu, 0xc4cbd2d9u,
            0xe0e7eef5u, 0xfc030a11u, 0x181f262du, 0x343b4249u,
            0x50575e65u, 0x6c737a81u, 0x888f969du, 0xa4abb2b9u,
            0xc0c7ced5u, 0xdce3eaf1u, 0xf8ff060du, 0x141b2229u,
            0x30373e45u, 0x4c535a61u, 0x686f767du, 0x848b9299u,
            0xa0a7aeb5u, 0xbcc3cad1u, 0xd8dfe6edu, 0xf4fb0209u,
            0x10171e25u, 0x2c333a41u, 0x484f565du, 0x646b7279u
        };

        /// <summary>32 个轮密钥，由 <see cref="SetKey"/> 生成。</summary>
        UInt32 roundKeys[RoundCount] = {};

        /// <summary>32 位循环左移。</summary>
        /// <param name="value">待移位字。</param>
        /// <param name="bits">左移位数（0..31）。</param>
        /// <returns>循环左移后的字。</returns>
        [[nodiscard]] static UInt32 RotateLeft(UInt32 value, int bits) noexcept
        {
            const UInt32 shift = static_cast<UInt32>(bits) & 31u;
            return (value << shift) | (value >> ((32u - shift) & 31u));
        }

        /// <summary>按大端序读取一个 32 位字。</summary>
        /// <param name="data">至少 4 字节的起点。</param>
        /// <returns>读出的字。</returns>
        [[nodiscard]] static UInt32 LoadBigEndian(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) |
                   (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) |
                   static_cast<UInt32>(data[3]);
        }

        /// <summary>按大端序写入一个 32 位字。</summary>
        /// <param name="data">至少 4 字节的目标。</param>
        /// <param name="value">待写入的字。</param>
        static void StoreBigEndian(Byte* data, UInt32 value) noexcept
        {
            data[0] = static_cast<Byte>(value >> 24);
            data[1] = static_cast<Byte>(value >> 16);
            data[2] = static_cast<Byte>(value >> 8);
            data[3] = static_cast<Byte>(value);
        }

        /// <summary>非线性变换 τ：对 4 个字节并行查 S 盒（GB/T 32907 第 5.1 节）。</summary>
        /// <param name="value">4 字节输入字。</param>
        /// <returns>替换后的字。</returns>
        [[nodiscard]] static UInt32 Tau(UInt32 value) noexcept
        {
            return (static_cast<UInt32>(SBox[(value >> 24) & 0xffu]) << 24) |
                   (static_cast<UInt32>(SBox[(value >> 16) & 0xffu]) << 16) |
                   (static_cast<UInt32>(SBox[(value >> 8) & 0xffu]) << 8) |
                   static_cast<UInt32>(SBox[value & 0xffu]);
        }

        /// <summary>轮函数线性变换 L（第 5.1 节）。</summary>
        /// <param name="value">τ 的输出。</param>
        /// <returns>L 变换结果。</returns>
        [[nodiscard]] static UInt32 Linear(UInt32 value) noexcept
        {
            return value ^ RotateLeft(value, 2) ^ RotateLeft(value, 10) ^
                   RotateLeft(value, 18) ^ RotateLeft(value, 24);
        }

        /// <summary>密钥扩展用的线性变换 L'（第 5.2 节）。</summary>
        /// <param name="value">τ 的输出。</param>
        /// <returns>L' 变换结果。</returns>
        /// <remarks>与 L 的移位组合不同，这是密钥扩展与数据加密的唯一结构差异。</remarks>
        [[nodiscard]] static UInt32 LinearPrime(UInt32 value) noexcept
        {
            return value ^ RotateLeft(value, 13) ^ RotateLeft(value, 23);
        }

        /// <summary>合成置换 T = L ∘ τ，用于加密轮函数。</summary>
        /// <param name="value">轮函数输入字。</param>
        /// <returns>变换结果。</returns>
        [[nodiscard]] static UInt32 Transform(UInt32 value) noexcept
        {
            return Linear(Tau(value));
        }

        /// <summary>合成置换 T' = L' ∘ τ，用于密钥扩展。</summary>
        /// <param name="value">密钥扩展输入字。</param>
        /// <returns>变换结果。</returns>
        [[nodiscard]] static UInt32 TransformKey(UInt32 value) noexcept
        {
            return LinearPrime(Tau(value));
        }

        /// <summary>加密或解密一个分组的共享实现。</summary>
        /// <param name="in">16 字节明文（加密）或密文（解密）。</param>
        /// <param name="out">16 字节输出。</param>
        /// <param name="encrypt">为真表示加密，为假表示解密。</param>
        /// <remarks>
        /// 迭代式 X[i+4] = X[i] ⊕ T(X[i+1] ⊕ X[i+2] ⊕ X[i+3] ⊕ rk[i])，
        /// 共 32 轮；解密时按 rk[31..0] 逆序取轮密钥（GB/T 32907 第 6 节）。
        /// 最后按国标要求以 (X[35], X[34], X[33], X[32]) 逆序输出。
        /// </remarks>
        void CryptBlock(const Byte in[BlockSize], Byte out[BlockSize], bool encrypt) const noexcept
        {
            UInt32 x[36] = {};
            for (int index = 0; index < 4; ++index)
            {
                x[index] = LoadBigEndian(in + index * 4);
            }

            for (SizeType round = 0; round < RoundCount; ++round)
            {
                const UInt32 key = encrypt ? roundKeys[round] : roundKeys[RoundCount - 1 - round];
                x[round + 4] = x[round] ^ Transform(x[round + 1] ^ x[round + 2] ^ x[round + 3] ^ key);
            }

            StoreBigEndian(out, x[35]);
            StoreBigEndian(out + 4, x[34]);
            StoreBigEndian(out + 8, x[33]);
            StoreBigEndian(out + 12, x[32]);
        }

    public:
        /// <summary>构造实例，轮密钥全零；使用前必须调用 <see cref="SetKey"/>。</summary>
        Sm4() noexcept = default;

        /// <summary>设置 128 位密钥并执行 32 轮密钥扩展。</summary>
        /// <param name="key">16 字节密钥（大端读入，每 4 字节一个字）。</param>
        /// <remarks>
        /// 密钥扩展：K[i] = key[i] ⊕ FK[i]，X[i+4] = X[i] ⊕ T'(X[i+1] ⊕ X[i+2] ⊕ X[i+3] ⊕ CK[i])，
        /// rk[i] = X[i+4]，i = 0..31（GB/T 32907-2016 第 5.2 节）。
        /// </remarks>
        void SetKey(const Byte key[KeySize]) noexcept
        {
            UInt32 x[36] = {};
            for (int index = 0; index < 4; ++index)
            {
                x[index] = LoadBigEndian(key + index * 4) ^ FK[index];
            }
            for (SizeType round = 0; round < RoundCount; ++round)
            {
                x[round + 4] = x[round] ^
                               TransformKey(x[round + 1] ^ x[round + 2] ^ x[round + 3] ^ CK[round]);
                roundKeys[round] = x[round + 4];
            }
        }

        /// <summary>加密一个 16 字节分组。</summary>
        /// <param name="in">16 字节明文。</param>
        /// <param name="out">16 字节密文，可与 <paramref name="in"/> 指向同一缓冲。</param>
        void EncryptBlock(const Byte in[BlockSize], Byte out[BlockSize]) const noexcept
        {
            CryptBlock(in, out, true);
        }

        /// <summary>解密一个 16 字节分组。</summary>
        /// <param name="in">16 字节密文。</param>
        /// <param name="out">16 字节明文，可与 <paramref name="in"/> 指向同一缓冲。</param>
        void DecryptBlock(const Byte in[BlockSize], Byte out[BlockSize]) const noexcept
        {
            CryptBlock(in, out, false);
        }
    };
}  // namespace ASL::Cryptography
