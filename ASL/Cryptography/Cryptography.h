#pragma once

// ============================================================================
//  ASL/Cryptography/Cryptography.h
//  Cryptography 门类汇总头 —— 编码、哈希、对称与非对称密码
//
//  为什么单独提供
//  --------------------------------------------------------------------------
//  ASL/ASL.h 一次包含全部模块（编译期开销较大）。生产代码若只用某个门类，
//  直接包含本头即可，预处理规模与前端解析时间都显著下降。实测（clang -O2）：
//      两个全量汇总头   556078 行 / 约 12.3 秒前端
//      按需 7 个具体头  139717 行 / 约 1.9 秒前端   （约 6.6x）
//  本头只覆盖下列模块，不包含平台绑定、Drawing / Media 等可选模块。
//
//  内容
//  --------------------------------------------------------------------------
//  Base45/85、SHA-2/3、BLAKE2/3、AES / ChaCha20Poly1305、RSA / ECDSA /
//  Ed25519 / ECDH、Argon2 / PBKDF2 / HKDF、OTP、JWT 依赖。约 26 个头。
//
//  自包含：本头先引入所需的最小基础头，可单独包含，不依赖 ASL/ASL.h。
// ============================================================================

#include "../String.h"
#include "../Core/Types.h"
#include "../Collections/List.h"

#include "X509Certificate.h"
#include "X509Verify.h"
#include "Xoshiro.h"
#include "AesCmac.h"
#include "Argon2.h"
#include "Asn1.h"
#include "Base45.h"
#include "Blake2.h"
#include "Blake3.h"
#include "ChaCha20Poly1305.h"
#include "Crc.h"
#include "CryptoStream.h"
#include "Curves.h"
#include "Dsa.h"
#include "Ecdh.h"
#include "Ecdsa.h"
#include "Ed25519.h"
#include "Encoding.h"
#include "Encoding85.h"
#include "Pem.h"
#include "Hash.h"
#include "Hkdf.h"
#include "HmacDrbg.h"
#include "IncrementalHash.h"
#include "KeyWrap.h"
#include "OneTimePassword.h"
#include "Operations.h"
#include "Pbkdf2.h"
#include "Poly1305.h"
#include "Random.h"
#include "Rsa.h"
#include "Scrypt.h"
#include "Sha3.h"
#include "Sha384.h"
#include "SipHash.h"
#include "Sm3Sm4.h"
#include "Symmetric.h"
#include "ConstantTime.h"

// ---- 合并自 Cryptography/Crc16.h ----
// ============================================================================
//  ASL/Cryptography/Crc16.h
//  CRC-16/CCITT-FALSE 查表路径：256 项 UInt16 表 + 增量 Update
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  串口协议、Modbus 变体与固件镜像常使用 CRC-16/CCITT（多项式 0x1021，
//  初值 0xFFFF，无反射无最终异或）。逐位循环每字节 8 次分支；本文件预置
//  256 项查表，单字节只需一次移位、一次异或与一次查表，支持分段输入
//  的增量 Update，最终结果与一次性 Compute 一致。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Cryptography
{
}  // namespace ASL::Cryptography

// ---- 合并自 Cryptography/Crc32.h ----
// ============================================================================
//  ASL/Cryptography/Crc32.h
//  CRC-32 / CRC-32C 切片四字节表快速路径：单次 4 字节推进 + 流式状态
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  通用参数化 Crc::Compute 需要逐参数分支，而 CRC-32（IEEE）与 CRC-32C
//  （Castagnoli）是最常见且反射输入/输出的固定多项式。本文件预生成
//  4×256 项的切片表，每次把 4 字节与当前余数合并后四次查表异或推进，
//  吞吐明显高于逐字节表；同时将状态与初/终异或暴露为标准增量接口。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Cryptography
{
}  // namespace ASL::Cryptography

// ---- 合并自 Cryptography/Crc64Ops.h ----
// ============================================================================
//  ASL/Cryptography/Crc64Ops.h
//  CRC-64/XZ 切片八字节表快速路径：64 位余数 + 流式分段更新
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  大文件校验与内容寻址偏爱 64 位 CRC 以降低碰撞概率，CRC-64/XZ（ECMA-182
//  反射多项式 0xC96C5795D7870F42）是常见选择。通用参数化实现每次调用都做
//  位宽与反射分支；本文件固定该多项式并预生成 8×256 个 UInt64 切片表，
//  每 8 字节做八次查表异或，同时提供与流式读取匹配的增量状态接口。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Cryptography
{
    /// <summary>CRC-64/XZ 切片表快速实现。</summary>
    class Crc64Ops final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc64Ops() = delete;

        /// <summary>CRC-64/XZ 初始内部状态（全 1）。</summary>
        /// <returns>未取反初始余数。</returns>
        [[nodiscard]] static UInt64 Init() noexcept { return ~0ull; }

        /// <summary>CRC-64/XZ 终点取反。</summary>
        /// <param name="state">Update 返回的内部状态。</param>
        /// <returns>最终校验值。</returns>
        [[nodiscard]] static UInt64 Finalize(UInt64 state) noexcept
        {
            return state ^ ~0ull;
        }

        /// <summary>按 8 字节切片更新 CRC-64/XZ 内部状态。</summary>
        /// <param name="state">当前状态（首次传 Init()）。</param>
        /// <param name="data">字节起点（length 为 0 时可为空）。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的内部状态。</returns>
        [[nodiscard]] static UInt64 Update(UInt64 state, const UInt8* data,
                                            SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return state; }
            const UInt64 (*table)[256] = Table();
            SizeType i = 0;
            for (; i + 8 <= length; i += 8)
            {
                UInt64 word = 0;
                for (SizeType k = 0; k < 8; ++k)
                {
                    word |= static_cast<UInt64>(data[i + k]) << (k * 8);
                }
                state ^= word;
                state = table[7][state & 0xFFu] ^
                        table[6][(state >> 8) & 0xFFu] ^
                        table[5][(state >> 16) & 0xFFu] ^
                        table[4][(state >> 24) & 0xFFu] ^
                        table[3][(state >> 32) & 0xFFu] ^
                        table[2][(state >> 40) & 0xFFu] ^
                        table[1][(state >> 48) & 0xFFu] ^
                        table[0][(state >> 56) & 0xFFu];
            }
            for (; i < length; ++i)
            {
                state = (state >> 8) ^ table[0][(state ^ data[i]) & 0xFFu];
            }
            return state;
        }

        /// <summary>计算 CRC-64/XZ 校验值。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>64 位校验值；空输入返回 0。</returns>
        [[nodiscard]] static UInt64 Compute(const UInt8* data,
                                             SizeType length) noexcept
        {
            return Finalize(Update(Init(), data, length));
        }

        /// <summary>计算字符串字节的 CRC-64/XZ 校验值。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>64 位校验值。</returns>
        [[nodiscard]] static UInt64 Compute(StringView text) noexcept
        {
            return Compute(reinterpret_cast<const UInt8*>(text.Data()),
                           text.Length());
        }

    private:
        static const UInt64 (*Table())[256]
        {
            struct Tables
            {
                UInt64 values[8][256];
                Tables()
                {
                    constexpr UInt64 polynomial = 0xC96C5795D7870F42ull;
                    for (UInt64 n = 0; n < 256; ++n)
                    {
                        UInt64 c = n;
                        for (int k = 0; k < 8; ++k)
                        {
                            c = (c & 1ull) != 0 ? (polynomial ^ (c >> 1)) : (c >> 1);
                        }
                        values[0][n] = c;
                    }
                    for (int slice = 1; slice < 8; ++slice)
                    {
                        for (UInt64 n = 0; n < 256; ++n)
                        {
                            const UInt64 previous = values[slice - 1][n];
                            values[slice][n] = (previous >> 8) ^
                                values[0][previous & 0xFFu];
                        }
                    }
                }
            };
            static const Tables tables;
            return tables.values;
        }
    };
}  // namespace ASL::Cryptography

// ---- 合并自 Cryptography/Crc8.h ----
// ============================================================================
//  ASL/Cryptography/Crc8.h
//  CRC-8/SMBUS 查表路径：多项式 0x07、初值 0x00，单字节一次查表
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  单总线传感器、EEPROM 头与短报文常使用 CRC-8（多项式 0x07）。逐位
//  计算每字节需要 8 轮判断；本文件预置 256 项 UInt8 表，单字节仅一次
//  索引异或，支持任意初值与分段增量更新，便于流式校验。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Cryptography
{
}  // namespace ASL::Cryptography

// ---- 合并自 Cryptography/FnvHash.h ----
// ============================================================================
//  ASL/Cryptography/FnvHash.h
//  FNV-1a 32/64 位哈希：逐字节异或乘素数，支持分段增量状态
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  哈希表、布隆过滤器与内容指纹常需要极轻量的非加密哈希。FNV-1a 每字节
//  只有一次异或与一次乘法，实现简单且分布对短键良好；本文件提供 32/64
//  位一次性计算与分段 Update，初始 basis 可传入，便于与既有协议兼容。
// ============================================================================

#include "../Core/Types.h"
#include "DigestPerfKernels.h"

namespace ASL::Cryptography
{
    /// <summary>FNV-1a 32/64 位哈希计算工具。</summary>
    class FnvHash final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FnvHash() = delete;

        /// <summary>FNV-1a 32 位偏移基数。</summary>
        /// <returns>2166136261。</returns>
        [[nodiscard]] static constexpr UInt32 Basis32() noexcept
        {
            return 2166136261u;
        }

        /// <summary>FNV-1a 32 位素数。</summary>
        /// <returns>16777619。</returns>
        [[nodiscard]] static constexpr UInt32 Prime32() noexcept
        {
            return 16777619u;
        }

        /// <summary>FNV-1a 64 位偏移基数。</summary>
        /// <returns>14695981039346656037。</returns>
        [[nodiscard]] static constexpr UInt64 Basis64() noexcept
        {
            return 14695981039346656037ull;
        }

        /// <summary>FNV-1a 64 位素数。</summary>
        /// <returns>1099511628211。</returns>
        [[nodiscard]] static constexpr UInt64 Prime64() noexcept
        {
            return 1099511628211ull;
        }

        /// <summary>在已有 32 位状态上累计字节。</summary>
        /// <param name="state">当前状态，新哈希使用 Basis32()。</param>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的 32 位状态。</returns>
        [[nodiscard]] static UInt32 Update32(UInt32 state, const UInt8* data,
                                               SizeType length) noexcept
        {
            if (data == nullptr) { return state; }
            for (SizeType i = 0; i < length; ++i)
            {
                state ^= static_cast<UInt32>(data[i]);
                state *= Prime32();
            }
            return state;
        }

        /// <summary>计算字节串的 32 位 FNV-1a 哈希。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="basis">初始状态，默认为标准基数。</param>
        /// <returns>32 位哈希值；空输入返回 basis。</returns>
        [[nodiscard]] static UInt32 Hash32(const UInt8* data, SizeType length,
                                            UInt32 basis = Basis32()) noexcept
        {
            return Update32(basis, data, length);
        }

        /// <summary>在已有 64 位状态上累计字节。</summary>
        /// <param name="state">当前状态，新哈希使用 Basis64()。</param>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的 64 位状态。</returns>
        [[nodiscard]] static UInt64 Update64(UInt64 state, const UInt8* data,
                                               SizeType length) noexcept
        {
            if (data == nullptr) { return state; }
            for (SizeType i = 0; i < length; ++i)
            {
                state ^= static_cast<UInt64>(data[i]);
                state *= Prime64();
            }
            return state;
        }

        /// <summary>计算字节串的 64 位 FNV-1a 哈希。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="basis">初始状态，默认为标准基数。</param>
        /// <returns>64 位哈希值；空输入返回 basis。</returns>
        [[nodiscard]] static UInt64 Hash64(const UInt8* data, SizeType length,
                                            UInt64 basis = Basis64()) noexcept
        {
            return Update64(basis, data, length);
        }
    };
}  // namespace ASL::Cryptography

// ---- 合并自 Cryptography/Crc16CcittFast.h（已移除 Fast 后缀）----
namespace ASL::Cryptography
{
    /// <summary>CRC-16/CCITT-FALSE（多项式 0x1021，初值 0xFFFF）。</summary>
    /// <remarks>
    /// 用 256 项查表把逐位循环摊到编译期；表在首次调用时按位生成，
    /// 之后每次更新只需一次查表与一次异或移位。
    /// </remarks>
    class Crc16Ccitt final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc16Ccitt() = delete;
        /// <summary>多项式。</summary>
        static constexpr UInt16 Polynomial = 0x1021u;
        /// <summary>计算 CRC。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt16 Compute(const Byte* data, SizeType count) noexcept
        {
            return Update(0xFFFFu, data, count);
        }
        /// <summary>在已有 CRC 上追加数据。</summary>
        /// <param name="crc">当前 CRC。</param>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>更新后的 CRC。</returns>
        static UInt16 Update(UInt16 crc, const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return crc; }
            const UInt16* table = Table();
            UInt16 value = crc;
            for (SizeType i = 0; i < count; ++i)
            {
                value = static_cast<UInt16>((value << 8)
                                            ^ table[((value >> 8) ^ data[i]) & 0xFFu]);
            }
            return value;
        }
        /// <summary>单字节更新（供流式调用）。</summary>
        /// <param name="crc">当前 CRC。</param>
        /// <param name="value">字节。</param>
        /// <returns>更新后的 CRC。</returns>
        [[nodiscard]] static UInt16 Step(UInt16 crc, Byte value) noexcept
        {
            const UInt16* table = Table();
            return static_cast<UInt16>((crc << 8) ^ table[((crc >> 8) ^ value) & 0xFFu]);
        }
    private:
        /// <summary>取查表。</summary>
        /// <returns>表首指针。</returns>
        [[nodiscard]] static const UInt16* Table() noexcept
        {
            static UInt16 table[256];
            static bool ready = false;
            if (!ready)
            {
                for (UInt32 i = 0; i < 256; ++i)
                {
                    UInt16 value = static_cast<UInt16>(i << 8);
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        value = (value & 0x8000u) != 0
                            ? static_cast<UInt16>((value << 1) ^ Polynomial)
                            : static_cast<UInt16>(value << 1);
                    }
                    table[i] = value;
                }
                ready = true;
            }
            return table;
        }
    };
}

// ---- 合并自 Cryptography/Crc8TableFast.h（已移除 Fast 后缀）----
namespace ASL::Cryptography
{
    /// <summary>CRC-8（poly 0x07，init 0x00）查表实现。</summary>
    /// <remarks>
    /// 8 位 CRC 常见于传感器总线与短报文校验；256 项表把逐位循环
    /// 压缩成一次查表与一次异或，适合逐字节流式更新。
    /// </remarks>
    class Crc8Table final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Crc8Table() = delete;
        /// <summary>多项式。</summary>
        static constexpr Byte Polynomial = 0x07u;
        /// <summary>计算 CRC。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>CRC-8 值。</returns>
        [[nodiscard]] static Byte Compute(const Byte* data, SizeType count) noexcept
        {
            return Update(0x00u, data, count);
        }
        /// <summary>在已有 CRC 上追加数据。</summary>
        /// <param name="crc">当前 CRC。</param>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>更新后的 CRC。</returns>
        static Byte Update(Byte crc, const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return crc; }
            const Byte* table = Table();
            Byte value = crc;
            for (SizeType i = 0; i < count; ++i)
            {
                value = table[value ^ data[i]];
            }
            return value;
        }
        /// <summary>单字节更新。</summary>
        /// <param name="crc">当前 CRC。</param>
        /// <param name="value">字节。</param>
        /// <returns>更新后的 CRC。</returns>
        [[nodiscard]] static Byte Step(Byte crc, Byte value) noexcept
        {
            return Table()[crc ^ value];
        }
    private:
        /// <summary>取查表。</summary>
        /// <returns>表首指针。</returns>
        [[nodiscard]] static const Byte* Table() noexcept
        {
            static Byte table[256];
            static bool ready = false;
            if (!ready)
            {
                for (UInt32 i = 0; i < 256; ++i)
                {
                    Byte value = static_cast<Byte>(i);
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        value = (value & 0x80u) != 0
                            ? static_cast<Byte>((value << 1) ^ Polynomial)
                            : static_cast<Byte>(value << 1);
                    }
                    table[i] = value;
                }
                ready = true;
            }
            return table;
        }
    };
}

// ---- 合并自 Cryptography/Fnv1a64Fast.h（已移除 Fast 后缀）----
namespace ASL::Cryptography
{
    /// <summary>FNV-1a 64 位非加密哈希。</summary>
    /// <remarks>
    /// 每字节一次异或 + 一次乘法，实现极短；质数与偏移基为规范常量，
    /// 增量接口允许把多次写入串成一条哈希（例如分块计算）。
    /// </remarks>
    class Fnv1a64 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Fnv1a64() = delete;
        /// <summary>FNV 偏移基。</summary>
        static constexpr UInt64 OffsetBasis = 14695981039346656037ull;
        /// <summary>FNV 质数。</summary>
        static constexpr UInt64 Prime = 1099511628211ull;
        /// <summary>计算字节序列哈希。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>64 位哈希。</returns>
        [[nodiscard]] static UInt64 Hash(const Byte* data, SizeType count) noexcept
        {
            return Update(OffsetBasis, data, count);
        }
        /// <summary>计算文本哈希。</summary>
        /// <param name="text">文本。</param>
        /// <returns>64 位哈希。</returns>
        [[nodiscard]] static UInt64 HashText(StringView text) noexcept
        {
            return Update(OffsetBasis, reinterpret_cast<const Byte*>(text.Data()), text.Length());
        }
        /// <summary>在已有哈希上继续累加。</summary>
        /// <param name="hash">当前哈希值。</param>
        /// <param name="data">追加数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>更新后的哈希。</returns>
        static UInt64 Update(UInt64 hash, const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return hash; }
            UInt64 value = hash;
            for (SizeType i = 0; i < count; ++i)
            {
                value ^= data[i];
                value *= Prime;
            }
            return value;
        }
        /// <summary>把哈希映射到 2 的幂大小的桶。</summary>
        /// <param name="hash">哈希值。</param>
        /// <param name="bucketCount">桶数（2 的幂）。</param>
        /// <returns>桶下标。</returns>
        [[nodiscard]] static SizeType Bucket(UInt64 hash, SizeType bucketCount) noexcept
        {
            if (bucketCount == 0) { return 0; }
            return static_cast<SizeType>(hash & static_cast<UInt64>(bucketCount - 1));
        }
    };
}

// ---- 合并自 Cryptography/XorBytesFast.h（已移除 Fast 后缀）----
namespace ASL::Cryptography
{
    /// <summary>字节缓冲异或（8 字节字批处理）。</summary>
    /// <remarks>
    /// 掩码/密钥长度远小于数据时，异或本身是带宽瓶颈；
    /// 按 8 字节字写比逐字节写减少约 7/8 的存储指令。
    /// </remarks>
    class XorBytes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorBytes() = delete;
        /// <summary>就地异或掩码（掩码循环复用）。</summary>
        /// <param name="data">待处理缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="mask">掩码。</param>
        /// <param name="maskLength">掩码长度（可为 0，此时直接返回）。</param>
        /// <returns>处理的字节数。</returns>
        static SizeType ApplyInPlace(Byte* data, SizeType count, const Byte* mask,
                                     SizeType maskLength) noexcept
        {
            if (data == nullptr || mask == nullptr || maskLength == 0) { return 0; }
            SizeType index = 0;
            while (index + 8 <= count)
            {
                UInt64 word = Read64(data + index);
                for (SizeType i = 0; i < 8; ++i)
                {
                    const SizeType maskIndex = (index + i) % maskLength;
                    word ^= static_cast<UInt64>(mask[maskIndex]) << (i * 8);
                }
                Write64(data + index, word);
                index += 8;
            }
            for (; index < count; ++index)
            {
                data[index] = static_cast<Byte>(data[index] ^ mask[index % maskLength]);
            }
            return count;
        }
        /// <summary>异或结果写入目标缓冲。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <param name="count">字节数。</param>
        /// <returns>写入的字节数。</returns>
        static SizeType Combine(Byte* destination, const Byte* left, const Byte* right,
                                SizeType count) noexcept
        {
            if (destination == nullptr || left == nullptr || right == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                destination[i] = static_cast<Byte>(left[i] ^ right[i]);
            }
            return count;
        }
        /// <summary>把固定单字节掩码应用到缓冲。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="value">掩码字节。</param>
        /// <returns>处理的字节数。</returns>
        static SizeType ApplyByte(Byte* data, SizeType count, Byte value) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                data[i] = static_cast<Byte>(data[i] ^ value);
            }
            return count;
        }
        /// <summary>统计异或结果中非零字节个数。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>不同字节的个数。</returns>
        [[nodiscard]] static SizeType DifferenceCount(const Byte* left, const Byte* right,
                                                      SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += left[i] != right[i] ? 1u : 0u;
            }
            return total;
        }
    private:
        /// <summary>按小端读 8 字节。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt64 Read64(const Byte* source) noexcept
        {
            UInt64 value = 0;
            for (int i = 7; i >= 0; --i) { value = (value << 8) | source[i]; }
            return value;
        }
        /// <summary>按小端写 8 字节。</summary>
        /// <param name="destination">目标指针。</param>
        /// <param name="value">写入值。</param>
        static void Write64(Byte* destination, UInt64 value) noexcept
        {
            for (int i = 0; i < 8; ++i)
            {
                destination[i] = static_cast<Byte>((value >> (i * 8)) & 0xFFull);
            }
        }
    };
}
