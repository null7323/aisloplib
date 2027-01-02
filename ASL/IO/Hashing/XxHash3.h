#pragma once

// ============================================================================
//  ASL/IO/Hashing/XxHash3.h
//  XXH3 家族（对应 System.IO.Hashing.XxHash3 / XxHash128，.NET 10 语义）
//
//    XxHash3   —— XXH3-64，长输入吞吐远高于 XxHash64
//    XxHash128 —— XXH3-128，输出 16 字节（high64 在前、low64 在后）
//
//  实现说明
//  --------------------------------------------------------------------------
//  * 逐式对齐 .NET 10 System.IO.Hashing 10.0.0 的 XxHashShared / XxHash3 /
//    XxHash128（scalar 路径，不依赖 SIMD 指令集），真值见 DotNetApiVectors.h；
//  * 支持 seed、增量 Append（256 字节内部缓冲 + 8 累加器 + 分块 scramble）、
//    Clone、Reset、TryHash、GetCurrentHash(Span)、GetHashAndReset；
//  * 字节输出统一为**大端**（与 .NET 的 GetCurrentHash() 一致）；
//  * 128 位结果用 Hash128（两个 UInt64）表示，不依赖 MSVC 缺失的 __int128；
//  * 不含任何异步 API。
// ============================================================================

#include "Hashing.h"
#include "NonCryptographicHashAlgorithm.h"

#include <array>
#include <cstring>

namespace ASL::IO::Hashing
{
    namespace Implementation
    {
        /// <summary>XXH3 流式状态（累加器 / 密钥 / 内部缓冲 / 计数器）</summary>
        struct XxHash3State
        {
            /// <summary>8 个累加器，每个 stripe 按对角方式累加输入混合值；流式哈希的核心状态。</summary>
            UInt64 Accumulators[8]{};
            /// <summary>192 字节内部密钥，seed=0 时为官方默认密钥，否则由种子派生。</summary>
            Byte Secret[192]{};
            /// <summary>256 字节暂存缓冲，保存不足一个 stripe 的尾部字节，满 4 个 stripe 即消化。</summary>
            Byte Buffer[256]{};
            /// <summary>Buffer 中当前暂存的有效字节数，取值 0..255。</summary>
            UInt32 BufferedCount = 0;
            /// <summary>当前 1024 字节块内已消费的 stripe 数，达到块上限时触发 scramble 并归零。</summary>
            UInt64 StripesProcessedInCurrentBlock = 0;
            /// <summary>累计追加的总字节数，参与摘要计算以区分不同长度的输入。</summary>
            UInt64 TotalLength = 0;
            /// <summary>构造时的原始种子，Reset 后保留，用于重新初始化或短输入路径。</summary>
            UInt64 Seed = 0;
        };

        /// <summary>XXH3 标量内核：常量、短/中/长输入路径与流式状态机</summary>
        struct XxHash3Core
        {
            /// <summary>单个 stripe 的字节宽度，固定为 64；累加器与缓冲布局均以此为单位。</summary>
            static constexpr SizeType StripeLengthBytes = 64;
            /// <summary>内部密钥长度，固定为 192 字节，与官方 XXH3_kSecret 一致。</summary>
            static constexpr SizeType SecretLengthBytes = 192;
            /// <summary>最后一个 stripe 使用的密钥偏移（距密钥尾部 7 字节处开始），区别于常规 stripe 密钥。</summary>
            static constexpr SizeType SecretLastAccStartBytes = 7;
            /// <summary>相邻 stripe 使用密钥的偏移增量，固定为 8 字节（一个 64 位字）。</summary>
            static constexpr SizeType SecretConsumeRateBytes = 8;
            /// <summary>合并累加器时使用的密钥起始偏移，固定为 11 字节。</summary>
            static constexpr SizeType SecretMergeAccsStartBytes = 11;
            /// <summary>每个 1024 字节块包含的 stripe 数，由密钥长度推导，决定 scramble 的触发频率。</summary>
            static constexpr SizeType NumStripesPerBlock = (SecretLengthBytes - StripeLengthBytes) / SecretConsumeRateBytes;
            /// <summary>累加器个数，等于一个 stripe 中 64 位字的数量（64/8=8）。</summary>
            static constexpr SizeType AccumulatorCount = StripeLengthBytes / sizeof(UInt64);
            /// <summary>中/短输入路径的长度上限 240 字节；超过此长度改用累加器长输入路径。</summary>
            static constexpr SizeType MidSizeMaxBytes = 240;
            /// <summary>流式内部缓冲长度 256 字节，恰好容纳 4 个 stripe。</summary>
            static constexpr SizeType InternalBufferLengthBytes = 256;
            /// <summary>内部缓冲可容纳的 stripe 数（256/64=4），满此数即消化到累加器。</summary>
            static constexpr SizeType InternalBufferStripes = InternalBufferLengthBytes / StripeLengthBytes;

            /// <summary>XXH3 使用的 64 位奇素数常量 1，用于长度与起始值缩放。</summary>
            static constexpr UInt64 Prime64_1 = 0x9E3779B185EBCA87ull;
            /// <summary>64 位素数常量 2，用于雪崩与高字计算。</summary>
            static constexpr UInt64 Prime64_2 = 0xC2B2AE3D27D4EB4Full;
            /// <summary>64 位素数常量 3，用于 XXH64 风格雪崩。</summary>
            static constexpr UInt64 Prime64_3 = 0x165667B19E3779F9ull;
            /// <summary>64 位素数常量 4，用于 128 位高字加权。</summary>
            static constexpr UInt64 Prime64_4 = 0x85EBCA77C2B2AE63ull;
            /// <summary>64 位素数常量 5，用于累加器初值。</summary>
            static constexpr UInt64 Prime64_5 = 0x27D4EB2F165667C5ull;
            /// <summary>32 位素数常量 1（黄金比例），用于 scramble 与乘法混合。</summary>
            static constexpr UInt32 Prime32_1 = 0x9E3779B1u;
            /// <summary>32 位素数常量 2，用作累加器初值。</summary>
            static constexpr UInt32 Prime32_2 = 0x85EBCA77u;
            /// <summary>32 位素数常量 3，用作累加器初值。</summary>
            static constexpr UInt32 Prime32_3 = 0xC2B2AE3Du;
            /// <summary>32 位素数常量 5，用作累加器初值（常量 4 未用于此表）。</summary>
            static constexpr UInt32 Prime32_5 = 0x165667B1u;

            /// <summary>字段 <c>XXH3_kSecret</c>（192 字节默认密钥，与官方实现一致）</summary>
            static constexpr Byte DefaultSecret[192] =
            {
                0xb8, 0xfe, 0x6c, 0x39, 0x23, 0xa4, 0x4b, 0xbe,
                0x7c, 0x01, 0x81, 0x2c, 0xf7, 0x21, 0xad, 0x1c,
                0xde, 0xd4, 0x6d, 0xe9, 0x83, 0x90, 0x97, 0xdb,
                0x72, 0x40, 0xa4, 0xa4, 0xb7, 0xb3, 0x67, 0x1f,
                0xcb, 0x79, 0xe6, 0x4e, 0xcc, 0xc0, 0xe5, 0x78,
                0x82, 0x5a, 0xd0, 0x7d, 0xcc, 0xff, 0x72, 0x21,
                0xb8, 0x08, 0x46, 0x74, 0xf7, 0x43, 0x24, 0x8e,
                0xe0, 0x35, 0x90, 0xe6, 0x81, 0x3a, 0x26, 0x4c,
                0x3c, 0x28, 0x52, 0xbb, 0x91, 0xc3, 0x00, 0xcb,
                0x88, 0xd0, 0x65, 0x8b, 0x1b, 0x53, 0x2e, 0xa3,
                0x71, 0x64, 0x48, 0x97, 0xa2, 0x0d, 0xf9, 0x4e,
                0x38, 0x19, 0xef, 0x46, 0xa9, 0xde, 0xac, 0xd8,
                0xa8, 0xfa, 0x76, 0x3f, 0xe3, 0x9c, 0x34, 0x3f,
                0xf9, 0xdc, 0xbb, 0xc7, 0xc7, 0x0b, 0x4f, 0x1d,
                0x8a, 0x51, 0xe0, 0x4b, 0xcd, 0xb4, 0x59, 0x31,
                0xc8, 0x9f, 0x7e, 0xc9, 0xd9, 0x78, 0x73, 0x64,
                0xea, 0xc5, 0xac, 0x83, 0x34, 0xd3, 0xeb, 0xc3,
                0xc5, 0x81, 0xa0, 0xff, 0xfa, 0x13, 0x63, 0xeb,
                0x17, 0x0d, 0xdd, 0x51, 0xb7, 0xf0, 0xda, 0x49,
                0xd3, 0x16, 0x55, 0x26, 0x29, 0xd4, 0x68, 0x9e,
                0x2b, 0x16, 0xbe, 0x58, 0x7d, 0x47, 0xa1, 0xfc,
                0x8f, 0xf8, 0xb8, 0xd1, 0x7a, 0xd0, 0x31, 0xce,
                0x45, 0xcb, 0x3a, 0x8f, 0x95, 0x16, 0x04, 0x28,
                0xaf, 0xd7, 0xfb, 0xca, 0xbb, 0x4b, 0x40, 0x7e
            };

            /// <summary>字段 <c>SecretWords</c>（默认密钥按 8 字节小端字读取）</summary>
            static constexpr UInt64 SecretWords[16] =
            {
                0xBE4BA423396CFEB8ull, 0x1CAD21F72C81017Cull,
                0xDB979083E96DD4DEull, 0x1F67B3B7A4A44072ull,
                0x78E5C0CC4EE679CBull, 0x2172FFCC7DD05A82ull,
                0x8E2443F7744608B8ull, 0x4C263A81E69035E0ull,
                0xCB00C391BB52283Cull, 0xA32E531B8B65D088ull,
                0x4EF90DA297486471ull, 0xD8ACDEA946EF1938ull,
                0x3F349CE33F76FAA8ull, 0x1D4F0BC7C7BBDCF9ull,
                0x3159B4CD4BE0518Aull, 0x647378D9C97E9FC8ull
            };

            /// <summary>字段 <c>Secret3Words</c>（密钥偏移 3 字节后的 8 字节小端字）</summary>
            static constexpr UInt64 Secret3Words[14] =
            {
                0x81017CBE4BA42339ull, 0x6DD4DE1CAD21F72Cull,
                0xA44072DB979083E9ull, 0xE679CB1F67B3B7A4ull,
                0xD05A8278E5C0CC4Eull, 0x4608B82172FFCC7Dull,
                0x9035E08E2443F774ull, 0x52283C4C263A81E6ull,
                0x65D088CB00C391BBull, 0x486471A32E531B8Bull,
                0xEF19384EF90DA297ull, 0x76FAA8D8ACDEA946ull,
                0xBBDCF93F349CE33Full, 0xE0518A1D4F0BC7C7ull
            };

            /// <summary>反转 32 位无符号整数的字节序（大端↔小端互换），是 XXH3 短输入路径中调整 seed 与混合字序的基础操作。纯位运算，无分支。</summary>
            /// <param name="value">待反转的 32 位字，任意取值。</param>
            /// <returns>字节序反转后的 32 位字；调用两次可还原原值。</returns>
            [[nodiscard]] static UInt32 ReverseEndianness32(UInt32 value) noexcept
            {
                return ((value & 0x000000FFu) << 24) | ((value & 0x0000FF00u) << 8) |
                       ((value >> 8) & 0x0000FF00u) | ((value >> 24) & 0x000000FFu);
            }

            /// <summary>反转 64 位无符号整数的字节序（大端↔小端互换），用于 9..16 字节输入路径中把低位字转为统一字节序。纯位运算，无分支。</summary>
            /// <param name="value">待反转的 64 位字，任意取值。</param>
            /// <returns>字节序反转后的 64 位字；自逆，调用两次还原。</returns>
            [[nodiscard]] static UInt64 ReverseEndianness64(UInt64 value) noexcept
            {
                value = ((value & 0x00000000FFFFFFFFull) << 32) | ((value >> 32) & 0x00000000FFFFFFFFull);
                value = ((value & 0x0000FFFF0000FFFFull) << 16) | ((value >> 16) & 0x0000FFFF0000FFFFull);
                return ((value & 0x00FF00FF00FF00FFull) << 8) | ((value >> 8) & 0x00FF00FF00FF00FFull);
            }

            /// <summary>把 64 位字按小端字节序写到目标缓冲区（低字节在前），与 XXH3 密钥混合时按小端读取的约定配套。不检查目标容量，调用方须保证至少 8 字节可写。</summary>
            /// <param name="destination">至少 8 字节的可写缓冲首地址；非空。</param>
            /// <param name="value">要写入的 64 位字。</param>
            static void WriteUInt64LE(Byte* destination, UInt64 value) noexcept
            {
                for (SizeType i = 0; i < 8; ++i)
                {
                    destination[i] = static_cast<Byte>(value >> (i * 8));
                }
            }

            /// <summary>把两个 32 位无符号整数相乘并返回 64 位无符号乘积，避免中间溢出。用于 stripe 混合中对 32 位半字做精确乘法。</summary>
            /// <param name="left">左乘数，32 位无符号值。</param>
            /// <param name="right">右乘数，32 位无符号值。</param>
            /// <returns>精确乘积，范围不超过 (2^32-1)^2，必然可由 64 位表示。</returns>
            [[nodiscard]] static UInt64 Multiply32To64(UInt32 left, UInt32 right) noexcept
            {
                return static_cast<UInt64>(left) * right;
            }

            /// <summary>计算两个 64 位无符号整数的 128 位完整乘积，用 32 位 limb 手工展开，避免依赖 MSVC 缺失的 __int128。是雪崩与混合函数保持跨平台一致结果的关键。</summary>
            /// <param name="left">被乘数，任意 64 位值。</param>
            /// <param name="right">乘数，任意 64 位值。</param>
            /// <param name="lower">输出参数：接收乘积的低 64 位；必然被写入。</param>
            /// <returns>乘积的高 64 位；与 lower 合起来构成完整的 128 位结果。</returns>
            [[nodiscard]] static UInt64 Multiply64To128(UInt64 left, UInt64 right, UInt64& lower) noexcept
            {
                const UInt64 lowerLow = Multiply32To64(static_cast<UInt32>(left), static_cast<UInt32>(right));
                const UInt64 higherLow = Multiply32To64(static_cast<UInt32>(left >> 32), static_cast<UInt32>(right));
                const UInt64 lowerHigh = Multiply32To64(static_cast<UInt32>(left), static_cast<UInt32>(right >> 32));
                const UInt64 higherHigh = Multiply32To64(static_cast<UInt32>(left >> 32), static_cast<UInt32>(right >> 32));
                const UInt64 cross = (lowerLow >> 32) + (higherLow & 0xFFFFFFFFull) + lowerHigh;
                const UInt64 upper = (higherLow >> 32) + (cross >> 32) + higherHigh;
                lower = (cross << 32) | (lowerLow & 0xFFFFFFFFull);
                return upper;
            }

            /// <summary>计算 64×64 完整乘积后把低 64 位与高 64 位异或折叠成一个 64 位字，是 XXH3 混合函数的主要不可逆压缩原语。</summary>
            /// <param name="left">被乘数，任意 64 位值。</param>
            /// <param name="right">乘数，任意 64 位值。</param>
            /// <returns>乘积低字与高字的异或，作为混合后的 64 位结果。</returns>
            [[nodiscard]] static UInt64 Multiply64To128ThenFold(UInt64 left, UInt64 right) noexcept
            {
                UInt64 lower = 0;
                const UInt64 upper = Multiply64To128(left, right, lower);
                return lower ^ upper;
            }

            /// <summary>把 value 与其右移 shift 位的结果异或（x ^= x &gt;&gt; shift），一种廉价的位扩散原语，被雪崩与混合函数反复使用。</summary>
            /// <param name="value">输入 64 位字。</param>
            /// <param name="shift">右移位数，必须在 1..63 范围内；超出该范围在 C++ 中是未定义行为。</param>
            /// <returns>异或扩散后的 64 位字。</returns>
            [[nodiscard]] static UInt64 XorShift(UInt64 value, int shift) noexcept
            {
                return value ^ (value >> shift);
            }

            /// <summary>XXH3 快速雪崩：两次 xor-shift 夹一次乘法，把已部分混合的 64 位字彻底扩散。比 XXH64 雪崩更短，用于长/中输入的最终压缩。</summary>
            /// <param name="hash">待雪崩的 64 位字，通常已含输入与长度信息。</param>
            /// <returns>扩散均匀后的 64 位哈希字。</returns>
            [[nodiscard]] static UInt64 Avalanche(UInt64 hash) noexcept
            {
                hash = XorShift(hash, 37);
                hash *= 0x165667919E3779F9ull;
                return XorShift(hash, 32);
            }

            /// <summary>XXH64 风格的雪崩（三轮 xor-shift + 乘法），用于 0..16 字节短输入路径，保证与官方 XXH3 在这些长度上的参考值一致。</summary>
            /// <param name="hash">待雪崩的 64 位字。</param>
            /// <returns>扩散后的 64 位哈希字。</returns>
            [[nodiscard]] static UInt64 XxHash64Avalanche(UInt64 hash) noexcept
            {
                hash ^= hash >> 33;
                hash *= Prime64_2;
                hash ^= hash >> 29;
                hash *= Prime64_3;
                hash ^= hash >> 32;
                return hash;
            }

            /// <summary>rrmxmx 强雪崩：旋转-异或-乘法组合，并把输入长度混入结果，专用于 4..8 字节短输入以改善小输入的分布质量。</summary>
            /// <param name="hash">待雪崩的 64 位字，已含输入字节。</param>
            /// <param name="length">输入长度（字节），参与混合使不同长度的同值输入产生不同结果。</param>
            /// <returns>扩散后的 64 位哈希字。</returns>
            [[nodiscard]] static UInt64 Rrmxmx(UInt64 hash, UInt32 length) noexcept
            {
                hash ^= RotateLeft64(hash, 49) ^ RotateLeft64(hash, 24);
                hash *= 0x9FB21C651E98DF25ull;
                hash ^= (hash >> 35) + length;
                hash *= 0x9FB21C651E98DF25ull;
                return XorShift(hash, 28);
            }

            /// <summary>把 16 字节输入按小端读成两个 64 位字，分别与带种子的密钥字异或后做 64×64→128 折叠并相加，得到 64 位混合值。是 17..240 字节路径的基本混合单元。</summary>
            /// <param name="source">指向 16 字节输入块首地址，按小端读取两个 64 位字。</param>
            /// <param name="secretLow">与低 8 字节异或的密钥字。</param>
            /// <param name="secretHigh">与高 8 字节异或的密钥字。</param>
            /// <param name="seed">哈希种子，加减到密钥字上实现种子化。</param>
            /// <returns>两个字混合折叠后相加的 64 位结果。</returns>
            [[nodiscard]] static UInt64 Mix16Bytes(const Byte* source, UInt64 secretLow,
                                                   UInt64 secretHigh, UInt64 seed) noexcept
            {
                return Multiply64To128ThenFold(
                    ReadUInt64LE(source) ^ (secretLow + seed),
                    ReadUInt64LE(source + 8) ^ (secretHigh - seed));
            }

            /// <summary>把 8 个累加器设为 XXH3 规定的初始常量（一组素数）。这些初值决定了算法的雪崩起点，必须在处理任何 stripe 前设置。</summary>
            /// <param name="accumulators">至少 8 个 UInt64 的累加器数组首地址，原地覆写。</param>
            static void InitializeAccumulators(UInt64* accumulators) noexcept
            {
                accumulators[0] = Prime32_3;
                accumulators[1] = Prime64_1;
                accumulators[2] = Prime64_2;
                accumulators[3] = Prime64_3;
                accumulators[4] = Prime64_4;
                accumulators[5] = Prime32_2;
                accumulators[6] = Prime64_5;
                accumulators[7] = Prime32_1;
            }

            /// <summary>从种子派生 192 字节内部密钥：逐 16 字节块对默认密钥的低/高 64 位字分别加、减种子。seed=0 时无需调用，直接用默认密钥；非零种子下保证不同种子得到不同密钥。</summary>
            /// <param name="destination">至少 192 字节的密钥缓冲首地址；非空，调用后被完全覆写。</param>
            /// <param name="seed">派生用种子，按位解释为无符号 64 位。</param>
            static void DeriveSecretFromSeed(Byte* destination, UInt64 seed) noexcept
            {
                for (SizeType i = 0; i < SecretLengthBytes; i += 16)
                {
                    WriteUInt64LE(destination + i, ReadUInt64LE(DefaultSecret + i) + seed);
                    WriteUInt64LE(destination + i + 8, ReadUInt64LE(DefaultSecret + i + 8) - seed);
                }
            }

            /// <summary>把流式状态复位到初始点：清零缓冲计数、stripe 与总长度计数，并把 8 个累加器重设为 XXH3 初始常量。种子与派生密钥保持不变，使同一状态可重复用于多段数据。</summary>
            /// <param name="state">要复位的流式状态，原地修改。</param>
            static void Reset(XxHash3State& state) noexcept
            {
                state.BufferedCount = 0;
                state.StripesProcessedInCurrentBlock = 0;
                state.TotalLength = 0;
                InitializeAccumulators(state.Accumulators);
            }

            /// <summary>流式 API 的 init 步骤：写入种子、按 seed 准备密钥（零种子直接用默认密钥，否则派生），再复位累加器与计数。每个新建的 XxHash3/XxHash128 实例在首次 Append 前都会走这里。</summary>
            /// <param name="state">要初始化的流式状态，原地修改。</param>
            /// <param name="seed">哈希种子，按位解释为无符号 64 位；0 表示使用默认密钥。</param>
            static void Initialize(XxHash3State& state, UInt64 seed) noexcept
            {
                state.Seed = seed;
                if (seed == 0)
                {
                    std::memcpy(state.Secret, DefaultSecret, SecretLengthBytes);
                }
                else
                {
                    DeriveSecretFromSeed(state.Secret, seed);
                }
                Reset(state);
            }

            /// <summary>把一个 64 字节 stripe 混入 8 个累加器：每个 8 字节字按小端读取，与对应密钥字异或后做 32×32→64 乘法累加到累加器，同时把原值累加到相邻累加器。一次调用消耗恰好 64 字节。</summary>
            /// <param name="accumulators">8 元素累加器数组，原地更新。</param>
            /// <param name="source">指向 64 字节输入块首地址。</param>
            /// <param name="secret">指向密钥缓冲，至少提供 64 字节可读；实际使用位置由调用方通过偏移指定。</param>
            static void Accumulate512(UInt64* accumulators, const Byte* source, const Byte* secret) noexcept
            {
                for (SizeType i = 0; i < AccumulatorCount; ++i)
                {
                    const UInt64 sourceValue = ReadUInt64LE(source + 8 * i);
                    const UInt64 sourceKey = sourceValue ^ ReadUInt64LE(secret + 8 * i);
                    accumulators[i ^ 1] += sourceValue;
                    accumulators[i] += Multiply32To64(static_cast<UInt32>(sourceKey),
                                                      static_cast<UInt32>(sourceKey >> 32));
                }
            }

            /// <summary>在每个 1024 字节块结束时打乱 8 个累加器：对各自做 xor-shift、异或密钥尾部字再乘素数，防止累加器在长输入中线性增长导致信息丢失。密钥使用缓冲尾部区域以区别于数据混合。</summary>
            /// <param name="accumulators">8 元素累加器数组，原地打乱。</param>
            /// <param name="secret">指向密钥尾部用于 scramble 的 64 字节区域首地址。</param>
            static void ScrambleAccumulators(UInt64* accumulators, const Byte* secret) noexcept
            {
                for (SizeType i = 0; i < AccumulatorCount; ++i)
                {
                    const UInt64 shifted = XorShift(accumulators[i], 47);
                    accumulators[i] = (shifted ^ ReadUInt64LE(secret + 8 * i)) * Prime32_1;
                }
            }

            /// <summary>连续处理多个 stripe 的批量入口：按 blockCount 分块，每块处理 stripes 个 64 字节 stripe，块末按需 scramble。stripe 索引用密钥的不同 8 字节偏移，使相邻 stripe 使用不同密钥片段。</summary>
            /// <param name="accumulators">8 元素累加器数组，原地更新。</param>
            /// <param name="source">输入字节缓冲区首地址。</param>
            /// <param name="secret">192 字节密钥缓冲首地址。</param>
            /// <param name="stripes">每个块内处理的 stripe 数量，每个 stripe 消耗 64 字节。</param>
            /// <param name="scramble">是否在每块结束时打乱累加器；默认 false，长输入主循环传 true。</param>
            /// <param name="blockCount">处理的块数，默认 1。</param>
            static void Accumulate(UInt64* accumulators, const Byte* source, const Byte* secret,
                                   SizeType stripes, bool scramble = false, SizeType blockCount = 1) noexcept
            {
                const Byte* secretForScramble = secret + (SecretLengthBytes - StripeLengthBytes);
                const Byte* current = source;
                for (SizeType block = 0; block < blockCount; ++block)
                {
                    for (SizeType i = 0; i < stripes; ++i)
                    {
                        Accumulate512(accumulators, current, secret + i * SecretConsumeRateBytes);
                        current += StripeLengthBytes;
                    }
                    if (scramble)
                    {
                        ScrambleAccumulators(accumulators, secretForScramble);
                    }
                }
            }

            /// <summary>大于 240 字节输入的主累加循环：先按整块（16 个 stripe = 1024 字节）处理并在块边界 scramble，再处理剩余整 stripe，最后单独处理末尾一个 stripe（使用密钥尾部偏移）。</summary>
            /// <param name="accumulators">8 元素累加器数组，原地更新。</param>
            /// <param name="source">输入字节缓冲区首地址。</param>
            /// <param name="length">输入字节总数，必须大于 240。</param>
            /// <param name="secret">192 字节密钥缓冲首地址。</param>
            static void HashInternalLoop(UInt64* accumulators, const Byte* source,
                                         SizeType length, const Byte* secret) noexcept
            {
                constexpr SizeType BlockLength = StripeLengthBytes * NumStripesPerBlock;
                const SizeType blocksNumber = (length - 1) / BlockLength;
                Accumulate(accumulators, source, secret, NumStripesPerBlock, true, blocksNumber);
                const SizeType offset = BlockLength * blocksNumber;
                const SizeType stripesNumber = (length - 1 - offset) / StripeLengthBytes;
                Accumulate(accumulators, source + offset, secret, stripesNumber);
                Accumulate512(accumulators, source + length - StripeLengthBytes,
                              secret + (SecretLengthBytes - StripeLengthBytes - SecretLastAccStartBytes));
            }

            /// <summary>把 8 个累加器与密钥合并成单一 64 位摘要：相邻累加器两两异或密钥字后做 128 位折叠相乘并累加到起始值 start，最后雪崩。start 通常含长度信息以区分不同长度的输入。</summary>
            /// <param name="accumulators">8 元素累加器数组，只读。</param>
            /// <param name="secret">指向合并用密钥区域（通常是偏移后的密钥缓冲）。</param>
            /// <param name="start">累加起始值，一般设为 length × Prime64_1。</param>
            /// <returns>合并并雪崩后的 64 位摘要。</returns>
            [[nodiscard]] static UInt64 MergeAccumulators(const UInt64* accumulators,
                                                          const Byte* secret, UInt64 start) noexcept
            {
                UInt64 result = start;
                result += Multiply64To128ThenFold(accumulators[0] ^ ReadUInt64LE(secret),
                                                  accumulators[1] ^ ReadUInt64LE(secret + 8));
                result += Multiply64To128ThenFold(accumulators[2] ^ ReadUInt64LE(secret + 16),
                                                  accumulators[3] ^ ReadUInt64LE(secret + 24));
                result += Multiply64To128ThenFold(accumulators[4] ^ ReadUInt64LE(secret + 32),
                                                  accumulators[5] ^ ReadUInt64LE(secret + 40));
                result += Multiply64To128ThenFold(accumulators[6] ^ ReadUInt64LE(secret + 48),
                                                  accumulators[7] ^ ReadUInt64LE(secret + 56));
                return Avalanche(result);
            }

            /// <summary>消费若干 stripe，必要时在当前块末尾 scramble 并跨入下一块。维护 stripesSoFar 这一跨 Append 调用的块内进度，使流式累加与一次性累加在块边界处行为一致。</summary>
            /// <param name="accumulators">8 元素累加器数组，原地更新。</param>
            /// <param name="stripesSoFar">输入输出参数：当前块已消费的 stripe 数，跨块后归零重计。</param>
            /// <param name="stripesPerBlock">每个块的 stripe 总数，达到此值触发 scramble。</param>
            /// <param name="source">输入字节缓冲区首地址。</param>
            /// <param name="stripes">本次要消费的 stripe 数量。</param>
            /// <param name="secret">192 字节密钥缓冲首地址。</param>
            static void ConsumeStripes(UInt64* accumulators, UInt64& stripesSoFar, UInt64 stripesPerBlock,
                                       const Byte* source, UInt64 stripes, const Byte* secret) noexcept
            {
                const UInt64 stripesToEndOfBlock = stripesPerBlock - stripesSoFar;
                if (stripesToEndOfBlock <= stripes)
                {
                    const UInt64 stripesAfterBlock = stripes - stripesToEndOfBlock;
                    Accumulate(accumulators, source, secret + stripesSoFar * SecretConsumeRateBytes,
                               static_cast<SizeType>(stripesToEndOfBlock));
                    ScrambleAccumulators(accumulators, secret + (SecretLengthBytes - StripeLengthBytes));
                    Accumulate(accumulators, source + stripesToEndOfBlock * StripeLengthBytes, secret,
                               static_cast<SizeType>(stripesAfterBlock));
                    stripesSoFar = stripesAfterBlock;
                }
                else
                {
                    Accumulate(accumulators, source, secret + stripesSoFar * SecretConsumeRateBytes,
                               static_cast<SizeType>(stripes));
                    stripesSoFar += stripes;
                }
            }

            /// <summary>流式 API 的 update 核心：把 length 字节并入状态。先填满内部 256 字节缓冲并消化为 stripe，超过一个块的大小则直接对源数据按 64 字节 stripe 累加并在块边界 scramble，剩余尾部缓存到下次调用或收尾。多次调用等价于字节拼接。</summary>
            /// <param name="state">流式状态，原地更新累加器、缓冲与计数。</param>
            /// <param name="source">输入字节缓冲区首地址，无对齐要求；length 为 0 时允许为空。</param>
            /// <param name="length">本次追加的字节数（字节），可为 0。</param>
            static void Append(XxHash3State& state, const Byte* source, SizeType length) noexcept
            {
                state.TotalLength += length;
                Byte* buffer = state.Buffer;
                if (length <= InternalBufferLengthBytes - state.BufferedCount)
                {
                    std::memcpy(buffer + state.BufferedCount, source, length);
                    state.BufferedCount += static_cast<UInt32>(length);
                    return;
                }

                Byte* secret = state.Secret;
                UInt64* accumulators = state.Accumulators;
                SizeType sourceIndex = 0;
                if (state.BufferedCount != 0)
                {
                    const SizeType loadSize = InternalBufferLengthBytes - state.BufferedCount;
                    std::memcpy(buffer + state.BufferedCount, source, loadSize);
                    sourceIndex = loadSize;
                    ConsumeStripes(accumulators, state.StripesProcessedInCurrentBlock, NumStripesPerBlock,
                                   buffer, InternalBufferStripes, secret);
                    state.BufferedCount = 0;
                }

                if (length - sourceIndex > NumStripesPerBlock * StripeLengthBytes)
                {
                    UInt64 stripes = static_cast<UInt64>(length - sourceIndex - 1) / StripeLengthBytes;
                    const UInt64 stripesToEnd = NumStripesPerBlock - state.StripesProcessedInCurrentBlock;
                    Accumulate(accumulators, source + sourceIndex,
                               secret + state.StripesProcessedInCurrentBlock * SecretConsumeRateBytes,
                               static_cast<SizeType>(stripesToEnd));
                    ScrambleAccumulators(accumulators, secret + (SecretLengthBytes - StripeLengthBytes));
                    state.StripesProcessedInCurrentBlock = 0;
                    sourceIndex += static_cast<SizeType>(stripesToEnd) * StripeLengthBytes;
                    stripes -= stripesToEnd;

                    while (stripes >= NumStripesPerBlock)
                    {
                        Accumulate(accumulators, source + sourceIndex, secret, NumStripesPerBlock);
                        ScrambleAccumulators(accumulators, secret + (SecretLengthBytes - StripeLengthBytes));
                        sourceIndex += NumStripesPerBlock * StripeLengthBytes;
                        stripes -= NumStripesPerBlock;
                    }

                    Accumulate(accumulators, source + sourceIndex, secret, static_cast<SizeType>(stripes));
                    sourceIndex += static_cast<SizeType>(stripes) * StripeLengthBytes;
                    state.StripesProcessedInCurrentBlock = stripes;
                    std::memcpy(buffer + InternalBufferLengthBytes - StripeLengthBytes,
                                source + sourceIndex - StripeLengthBytes, StripeLengthBytes);
                }
                else if (length - sourceIndex > InternalBufferLengthBytes)
                {
                    do
                    {
                        ConsumeStripes(accumulators, state.StripesProcessedInCurrentBlock, NumStripesPerBlock,
                                       source + sourceIndex, InternalBufferStripes, secret);
                        sourceIndex += InternalBufferLengthBytes;
                    }
                    while (length - sourceIndex > InternalBufferLengthBytes);
                    std::memcpy(buffer + InternalBufferLengthBytes - StripeLengthBytes,
                                source + sourceIndex - StripeLengthBytes, StripeLengthBytes);
                }

                const SizeType remaining = length - sourceIndex;
                std::memcpy(buffer, source + sourceIndex, remaining);
                state.BufferedCount = static_cast<UInt32>(remaining);
            }

            /// <summary>长输入路径收尾：在累加器副本上消化缓冲中的最后若干 stripe，并把尾部不足一个 stripe 的字节与缓冲末尾拼接成一个 64 字节末 stripe。接收副本而非原状态，保证 GetCurrentHash 可重复调用而不破坏流式状态。</summary>
            /// <param name="state">只读的流式状态，提供缓冲内容与计数。</param>
            /// <param name="accumulators">累加器副本，原地更新；调用方应在调用前复制状态中的累加器。</param>
            /// <param name="secret">192 字节密钥缓冲首地址。</param>
            static void DigestLong(const XxHash3State& state, UInt64* accumulators, const Byte* secret) noexcept
            {
                Byte lastStripe[StripeLengthBytes]{};
                const Byte* accumulateData = nullptr;
                if (state.BufferedCount >= StripeLengthBytes)
                {
                    const UInt64 stripes = (state.BufferedCount - 1) / StripeLengthBytes;
                    UInt64 stripesSoFar = state.StripesProcessedInCurrentBlock;
                    ConsumeStripes(accumulators, stripesSoFar, NumStripesPerBlock,
                                   state.Buffer, stripes, secret);
                    accumulateData = state.Buffer + state.BufferedCount - StripeLengthBytes;
                }
                else
                {
                    const SizeType catchupSize = StripeLengthBytes - state.BufferedCount;
                    std::memcpy(lastStripe, state.Buffer + InternalBufferLengthBytes - catchupSize, catchupSize);
                    std::memcpy(lastStripe + catchupSize, state.Buffer, state.BufferedCount);
                    accumulateData = lastStripe;
                }
                Accumulate512(accumulators, accumulateData,
                              secret + (SecretLengthBytes - StripeLengthBytes - SecretLastAccStartBytes));
            }

            /// <summary>长度 1..3 字节的 64 位短输入路径：取首字节、中间字节、末字节拼成 32 位值并混入长度与种子后做 XXH64 雪崩。至少一个字节。</summary>
            /// <param name="source">指向 1..3 字节输入的首地址；至少读取 source[length-1]。</param>
            /// <param name="length">输入字节数，调用方保证在 1..3 内。</param>
            /// <param name="seed">无符号 64 位种子。</param>
            /// <returns>该短输入的 64 位 XXH3 摘要。</returns>
            [[nodiscard]] static UInt64 Hash64Length1To3(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                const UInt32 c1 = source[0];
                const UInt32 c2 = source[length >> 1];
                const UInt32 c3 = source[length - 1];
                const UInt32 combined = (c1 << 16) | (c2 << 24) | c3 | (length << 8);
                const UInt32 secretXor = static_cast<UInt32>(SecretWords[0]) ^
                                         static_cast<UInt32>(SecretWords[0] >> 32);
                return XxHash64Avalanche(static_cast<UInt64>(combined) ^ (static_cast<UInt64>(secretXor) + seed));
            }

            /// <summary>长度 4..8 字节的 64 位短输入路径：读取首尾各 4 字节组成 64 位字，与种子化密钥异或后走 rrmxmx 强雪崩。</summary>
            /// <param name="source">指向 4..8 字节输入的首地址，按小端读取首尾 4 字节。</param>
            /// <param name="length">输入字节数，调用方保证在 4..8 内。</param>
            /// <param name="seed">无符号 64 位种子，先做字节序变换再参与混合。</param>
            /// <returns>该短输入的 64 位 XXH3 摘要。</returns>
            [[nodiscard]] static UInt64 Hash64Length4To8(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                seed ^= static_cast<UInt64>(ReverseEndianness32(static_cast<UInt32>(seed))) << 32;
                const UInt32 inputLow = ReadUInt32LE(source);
                const UInt32 inputHigh = ReadUInt32LE(source + length - 4);
                const UInt64 bitflip = (SecretWords[1] ^ SecretWords[2]) - seed;
                const UInt64 input64 = inputHigh + (static_cast<UInt64>(inputLow) << 32);
                return Rrmxmx(input64 ^ bitflip, length);
            }

            /// <summary>长度 9..16 字节的 64 位短输入路径：读取首尾各 8 字节并与密钥异或，加上长度与折叠乘积后做 Avalanche。</summary>
            /// <param name="source">指向 9..16 字节输入的首地址，按小端读取首尾 8 字节。</param>
            /// <param name="length">输入字节数，调用方保证在 9..16 内。</param>
            /// <param name="seed">无符号 64 位种子，加减到密钥字上。</param>
            /// <returns>该短输入的 64 位 XXH3 摘要。</returns>
            [[nodiscard]] static UInt64 Hash64Length9To16(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                const UInt64 bitflipLow = (SecretWords[3] ^ SecretWords[4]) + seed;
                const UInt64 bitflipHigh = (SecretWords[5] ^ SecretWords[6]) - seed;
                const UInt64 inputLow = ReadUInt64LE(source) ^ bitflipLow;
                const UInt64 inputHigh = ReadUInt64LE(source + length - 8) ^ bitflipHigh;
                return Avalanche(length + ReverseEndianness64(inputLow) + inputHigh +
                                 Multiply64To128ThenFold(inputLow, inputHigh));
            }

            /// <summary>长度 0..16 字节的统一入口：按长度分派到 1..3、4..8、9..16 路径，长度 0 时直接返回种子与密钥异或后的雪崩值（不读取 source）。</summary>
            /// <param name="source">输入首地址；length 为 0 时允许为空。</param>
            /// <param name="length">输入字节数，调用方保证不超过 16。</param>
            /// <param name="seed">无符号 64 位种子。</param>
            /// <returns>该输入的 64 位 XXH3 摘要。</returns>
            [[nodiscard]] static UInt64 Hash64Length0To16(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                if (length > 8) { return Hash64Length9To16(source, length, seed); }
                if (length >= 4) { return Hash64Length4To8(source, length, seed); }
                if (length != 0) { return Hash64Length1To3(source, length, seed); }
                return XxHash64Avalanche(seed ^ (SecretWords[7] ^ SecretWords[8]));
            }

            /// <summary>长度 17..128 字节的 64 位路径：以长度乘素数起始，按 (length-1)/32 分支用 Mix16Bytes 混合首尾各 1..4 对 16 字节块（fallthrough 累积），最后 Avalanche。</summary>
            /// <param name="source">输入首地址，按不同分支读取首尾若干 16 字节块。</param>
            /// <param name="length">输入字节数，调用方保证在 17..128 内。</param>
            /// <param name="seed">无符号 64 位种子。</param>
            /// <returns>该长度区间的 64 位 XXH3 摘要。</returns>
            [[nodiscard]] static UInt64 Hash64Length17To128(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                UInt64 hash = static_cast<UInt64>(length) * Prime64_1;
                switch ((length - 1) / 32)
                {
                default:
                    hash += Mix16Bytes(source + 48, SecretWords[12], SecretWords[13], seed);
                    hash += Mix16Bytes(source + length - 64, SecretWords[14], SecretWords[15], seed);
                    [[fallthrough]];
                case 2:
                    hash += Mix16Bytes(source + 32, SecretWords[8], SecretWords[9], seed);
                    hash += Mix16Bytes(source + length - 48, SecretWords[10], SecretWords[11], seed);
                    [[fallthrough]];
                case 1:
                    hash += Mix16Bytes(source + 16, SecretWords[4], SecretWords[5], seed);
                    hash += Mix16Bytes(source + length - 32, SecretWords[6], SecretWords[7], seed);
                    [[fallthrough]];
                case 0:
                    hash += Mix16Bytes(source, SecretWords[0], SecretWords[1], seed);
                    hash += Mix16Bytes(source + length - 16, SecretWords[2], SecretWords[3], seed);
                    break;
                }
                return Avalanche(hash);
            }

            /// <summary>长度 129..240 字节的 64 位路径：先混合前 8 个 16 字节块并雪崩，再用 Secret3Words（偏移 3 字节的密钥字）按剩余长度混合后续块，末尾块用固定常量，最后再次雪崩。</summary>
            /// <param name="source">输入首地址。</param>
            /// <param name="length">输入字节数，调用方保证在 129..240 内。</param>
            /// <param name="seed">无符号 64 位种子。</param>
            /// <returns>该长度区间的 64 位 XXH3 摘要。</returns>
            [[nodiscard]] static UInt64 Hash64Length129To240(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                UInt64 hash = static_cast<UInt64>(length) * Prime64_1;
                for (SizeType i = 0; i < 8; ++i)
                {
                    hash += Mix16Bytes(source + 16 * i, SecretWords[2 * i], SecretWords[2 * i + 1], seed);
                }
                hash = Avalanche(hash);
                switch ((length - 128) / 16)
                {
                default:
                    hash += Mix16Bytes(source + 16 * 14, Secret3Words[12], Secret3Words[13], seed);
                    [[fallthrough]];
                case 6:
                    hash += Mix16Bytes(source + 16 * 13, Secret3Words[10], Secret3Words[11], seed);
                    [[fallthrough]];
                case 5:
                    hash += Mix16Bytes(source + 16 * 12, Secret3Words[8], Secret3Words[9], seed);
                    [[fallthrough]];
                case 4:
                    hash += Mix16Bytes(source + 16 * 11, Secret3Words[6], Secret3Words[7], seed);
                    [[fallthrough]];
                case 3:
                    hash += Mix16Bytes(source + 16 * 10, Secret3Words[4], Secret3Words[5], seed);
                    [[fallthrough]];
                case 2:
                    hash += Mix16Bytes(source + 16 * 9, Secret3Words[2], Secret3Words[3], seed);
                    [[fallthrough]];
                case 1:
                    hash += Mix16Bytes(source + 16 * 8, Secret3Words[0], Secret3Words[1], seed);
                    [[fallthrough]];
                case 0:
                    hash += Mix16Bytes(source + length - 16, 0x7378D9C97E9FC831ull,
                                       0xEBD33483ACC5EA64ull, seed);
                    break;
                }
                return Avalanche(hash);
            }

            /// <summary>长度大于 240 字节的 64 位长输入路径：按种子准备密钥，初始化累加器后走 HashInternalLoop 主循环，最后用含长度的起始值合并累加器。</summary>
            /// <param name="source">输入首地址。</param>
            /// <param name="length">输入字节数，调用方保证大于 240。</param>
            /// <param name="seed">无符号 64 位种子，非零时派生临时密钥。</param>
            /// <returns>长输入的 64 位 XXH3 摘要。</returns>
            [[nodiscard]] static UInt64 Hash64LengthOver240(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                Byte customSecret[SecretLengthBytes];
                const Byte* secret = DefaultSecret;
                if (seed != 0)
                {
                    DeriveSecretFromSeed(customSecret, seed);
                    secret = customSecret;
                }
                UInt64 accumulators[AccumulatorCount];
                InitializeAccumulators(accumulators);
                HashInternalLoop(accumulators, source, length, secret);
                return MergeAccumulators(accumulators, secret + SecretMergeAccsStartBytes,
                                         static_cast<UInt64>(length) * Prime64_1);
            }

            /// <summary>一次性计算 XXH3-64 的内部入口：按长度分派到 0..16、17..128、129..240 或大于 240 字节的累加器路径。比流式接口更省状态，适合数据一次性可用的场景。</summary>
            /// <param name="source">输入字节缓冲区首地址；length 为 0 时允许为空。</param>
            /// <param name="length">输入字节数，函数内部截断为 32 位。</param>
            /// <param name="seed">无符号 64 位种子。</param>
            /// <returns>输入字节的 64 位 XXH3 摘要，与流式接口对相同数据的结果一致。</returns>
            [[nodiscard]] static UInt64 Hash64(const Byte* source, SizeType length, UInt64 seed) noexcept
            {
                const UInt32 size = static_cast<UInt32>(length);
                if (size <= 16) { return Hash64Length0To16(source, size, seed); }
                if (size <= 128) { return Hash64Length17To128(source, size, seed); }
                if (size <= MidSizeMaxBytes) { return Hash64Length129To240(source, size, seed); }
                return Hash64LengthOver240(source, size, seed);
            }

            /// <summary>把两个 16 字节输入块交叉混合进 XXH3-128 的低/高累加器：每块与两个密钥字混合后累加到一侧累加器，再异或另一块的和，形成双向扩散。是 17..240 字节 128 位路径的基本单元。</summary>
            /// <param name="accLow">低累加器，原地更新。</param>
            /// <param name="accHigh">高累加器，原地更新。</param>
            /// <param name="input1">指向第一个 16 字节输入块。</param>
            /// <param name="input2">指向第二个 16 字节输入块。</param>
            /// <param name="secret1">与 input1 混合的第一个密钥字。</param>
            /// <param name="secret2">与 input1 混合的第二个密钥字。</param>
            /// <param name="secret3">与 input2 混合的第一个密钥字。</param>
            /// <param name="secret4">与 input2 混合的第二个密钥字。</param>
            static void Mix32Bytes(UInt64& accLow, UInt64& accHigh, const Byte* input1, const Byte* input2,
                                   UInt64 secret1, UInt64 secret2, UInt64 secret3, UInt64 secret4,
                                   UInt64 seed) noexcept
            {
                accLow += Mix16Bytes(input1, secret1, secret2, seed);
                accLow ^= ReadUInt64LE(input2) + ReadUInt64LE(input2 + 8);
                accHigh += Mix16Bytes(input2, secret3, secret4, seed);
                accHigh ^= ReadUInt64LE(input1) + ReadUInt64LE(input1 + 8);
            }

            /// <summary>XXH3-128 的最终雪崩：低字为两累加器之和，高字为两累加器按素数的加权和减去含长度与种子的项，再各自雪崩（高字取负）。产生两个统计独立的 64 位字。</summary>
            /// <param name="accLow">低累加器值。</param>
            /// <param name="accHigh">高累加器值。</param>
            /// <param name="length">输入字节数，参与高字计算以区分长度。</param>
            /// <param name="seed">哈希种子，参与高字计算实现种子化。</param>
            /// <returns>128 位摘要 Hash128(低字, 高字)，两字均经雪崩处理。</returns>
            [[nodiscard]] static Hash128 AvalancheHash(UInt64 accLow, UInt64 accHigh,
                                                       UInt32 length, UInt64 seed) noexcept
            {
                UInt64 low = accLow + accHigh;
                UInt64 high = accLow * Prime64_1 + accHigh * Prime64_4 +
                              ((static_cast<UInt64>(length) - seed) * Prime64_2);
                low = Avalanche(low);
                high = 0ull - Avalanche(high);
                return Hash128(low, high);
            }

            /// <summary>长度 1..3 字节的 128 位短输入路径：由首/中/末字节拼出低 32 位值，旋转其字节反转得高 32 位值，分别与不同密钥字异或后各做 XXH64 雪崩，形成两个独立的 64 位字。</summary>
            /// <param name="source">指向 1..3 字节输入的首地址。</param>
            /// <param name="length">输入字节数，调用方保证在 1..3 内。</param>
            /// <param name="seed">无符号 64 位种子，加减到两个密钥字上。</param>
            /// <returns>该短输入的 128 位 Hash128 摘要。</returns>
            [[nodiscard]] static Hash128 Hash128Length1To3(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                const UInt32 c1 = source[0];
                const UInt32 c2 = source[length >> 1];
                const UInt32 c3 = source[length - 1];
                const UInt32 combinedLow = (c1 << 16) | (c2 << 24) | c3 | (length << 8);
                const UInt32 combinedHigh = RotateLeft32(ReverseEndianness32(combinedLow), 13);
                const UInt32 secretXorLow = static_cast<UInt32>(SecretWords[0]) ^
                                            static_cast<UInt32>(SecretWords[0] >> 32);
                const UInt32 secretXorHigh = static_cast<UInt32>(SecretWords[1]) ^
                                             static_cast<UInt32>(SecretWords[1] >> 32);
                const UInt64 keyedLow = static_cast<UInt64>(combinedLow) ^ (static_cast<UInt64>(secretXorLow) + seed);
                const UInt64 keyedHigh = static_cast<UInt64>(combinedHigh) ^ (static_cast<UInt64>(secretXorHigh) - seed);
                return Hash128(XxHash64Avalanche(keyedLow), XxHash64Avalanche(keyedHigh));
            }

            /// <summary>长度 4..8 字节的 128 位短输入路径：首尾各 4 字节组成 64 位字并与种子化密钥异或，用 128 位乘法展开后把进位折叠进高位，再分别雪崩两字。</summary>
            /// <param name="source">指向 4..8 字节输入的首地址，按小端读取首尾 4 字节。</param>
            /// <param name="length">输入字节数，调用方保证在 4..8 内。</param>
            /// <param name="seed">无符号 64 位种子。</param>
            /// <returns>该短输入的 128 位 Hash128 摘要。</returns>
            [[nodiscard]] static Hash128 Hash128Length4To8(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                seed ^= static_cast<UInt64>(ReverseEndianness32(static_cast<UInt32>(seed))) << 32;
                const UInt32 inputLow = ReadUInt32LE(source);
                const UInt32 inputHigh = ReadUInt32LE(source + length - 4);
                const UInt64 input64 = inputLow + (static_cast<UInt64>(inputHigh) << 32);
                const UInt64 bitflip = (SecretWords[2] ^ SecretWords[3]) + seed;
                const UInt64 keyed = input64 ^ bitflip;
                UInt64 low = 0;
                UInt64 high = Multiply64To128(keyed, Prime64_1 + (static_cast<UInt64>(length) << 2), low);
                high += low << 1;
                low ^= high >> 3;
                low = XorShift(low, 35);
                low *= 0x9FB21C651E98DF25ull;
                low = XorShift(low, 28);
                high = Avalanche(high);
                return Hash128(low, high);
            }

            /// <summary>长度 9..16 字节的 128 位短输入路径：首尾各 8 字节参与两轮 128 位乘法与异或折叠，长度信息混入低位，最后两字分别雪崩。</summary>
            /// <param name="source">指向 9..16 字节输入的首地址，按小端读取首尾 8 字节。</param>
            /// <param name="length">输入字节数，调用方保证在 9..16 内。</param>
            /// <param name="seed">无符号 64 位种子。</param>
            /// <returns>该短输入的 128 位 Hash128 摘要。</returns>
            [[nodiscard]] static Hash128 Hash128Length9To16(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                const UInt64 bitflipLow = (SecretWords[4] ^ SecretWords[5]) - seed;
                const UInt64 bitflipHigh = (SecretWords[6] ^ SecretWords[7]) + seed;
                const UInt64 inputLow = ReadUInt64LE(source);
                UInt64 inputHigh = ReadUInt64LE(source + length - 8);
                UInt64 low = 0;
                UInt64 high = Multiply64To128(inputLow ^ inputHigh ^ bitflipLow, Prime64_1, low);
                low += static_cast<UInt64>(length - 1) << 54;
                inputHigh ^= bitflipHigh;
                high += inputHigh + Multiply32To64(static_cast<UInt32>(inputHigh), Prime32_2 - 1);
                low ^= ReverseEndianness64(high);
                UInt64 resultLow = 0;
                UInt64 resultHigh = Multiply64To128(low, Prime64_2, resultLow);
                resultHigh += high * Prime64_2;
                return Hash128(Avalanche(resultLow), Avalanche(resultHigh));
            }

            /// <summary>长度 0..16 字节的 128 位统一入口：按长度分派到 1..3、4..8、9..16 路径，长度 0 时对种子与两组密钥字分别做 XXH64 雪崩（不读取 source）。</summary>
            /// <param name="source">输入首地址；length 为 0 时允许为空。</param>
            /// <param name="length">输入字节数，调用方保证不超过 16。</param>
            /// <param name="seed">无符号 64 位种子。</param>
            /// <returns>该输入的 128 位 Hash128 摘要。</returns>
            [[nodiscard]] static Hash128 Hash128Length0To16(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                if (length > 8) { return Hash128Length9To16(source, length, seed); }
                if (length >= 4) { return Hash128Length4To8(source, length, seed); }
                if (length != 0) { return Hash128Length1To3(source, length, seed); }
                return Hash128(XxHash64Avalanche(seed ^ (SecretWords[8] ^ SecretWords[9])),
                               XxHash64Avalanche(seed ^ (SecretWords[10] ^ SecretWords[11])));
            }

            /// <summary>长度 17..128 字节的 128 位路径：以长度乘素数作低累加器起点，按 (length-1)/32 分支用 Mix32Bytes 混合首尾各 1..4 对 16 字节块，最后 AvalancheHash 产出两字。</summary>
            /// <param name="source">输入首地址，按分支读取首尾若干 32 字节块。</param>
            /// <param name="length">输入字节数，调用方保证在 17..128 内。</param>
            /// <param name="seed">无符号 64 位种子。</param>
            /// <returns>该长度区间的 128 位 Hash128 摘要。</returns>
            [[nodiscard]] static Hash128 Hash128Length17To128(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                UInt64 accLow = static_cast<UInt64>(length) * Prime64_1;
                UInt64 accHigh = 0;
                switch ((length - 1) / 32)
                {
                default:
                    Mix32Bytes(accLow, accHigh, source + 48, source + length - 64,
                               SecretWords[12], SecretWords[13], SecretWords[14], SecretWords[15], seed);
                    [[fallthrough]];
                case 2:
                    Mix32Bytes(accLow, accHigh, source + 32, source + length - 48,
                               SecretWords[8], SecretWords[9], SecretWords[10], SecretWords[11], seed);
                    [[fallthrough]];
                case 1:
                    Mix32Bytes(accLow, accHigh, source + 16, source + length - 32,
                               SecretWords[4], SecretWords[5], SecretWords[6], SecretWords[7], seed);
                    [[fallthrough]];
                case 0:
                    Mix32Bytes(accLow, accHigh, source, source + length - 16,
                               SecretWords[0], SecretWords[1], SecretWords[2], SecretWords[3], seed);
                    break;
                }
                return AvalancheHash(accLow, accHigh, length, seed);
            }

            /// <summary>长度 129..240 字节的 128 位路径：先混合前 4 个 32 字节块并分别雪崩高低累加器，再用 Secret3Words 按剩余长度混合后续块，末尾块用固定常量与负种子，最后 AvalancheHash。</summary>
            /// <param name="source">输入首地址。</param>
            /// <param name="length">输入字节数，调用方保证在 129..240 内。</param>
            /// <param name="seed">无符号 64 位种子。</param>
            /// <returns>该长度区间的 128 位 Hash128 摘要。</returns>
            [[nodiscard]] static Hash128 Hash128Length129To240(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                UInt64 accLow = static_cast<UInt64>(length) * Prime64_1;
                UInt64 accHigh = 0;
                for (SizeType i = 0; i < 4; ++i)
                {
                    Mix32Bytes(accLow, accHigh, source + 32 * i, source + 32 * i + 16,
                               SecretWords[4 * i], SecretWords[4 * i + 1],
                               SecretWords[4 * i + 2], SecretWords[4 * i + 3], seed);
                }
                accLow = Avalanche(accLow);
                accHigh = Avalanche(accHigh);
                const UInt32 bound = (length - 128) / 32;
                if (bound != 0)
                {
                    Mix32Bytes(accLow, accHigh, source + 128, source + 144,
                               Secret3Words[0], Secret3Words[1], Secret3Words[2], Secret3Words[3], seed);
                    if (bound >= 2)
                    {
                        Mix32Bytes(accLow, accHigh, source + 160, source + 176,
                                   Secret3Words[4], Secret3Words[5], Secret3Words[6], Secret3Words[7], seed);
                        if (bound == 3)
                        {
                            Mix32Bytes(accLow, accHigh, source + 192, source + 208,
                                       Secret3Words[8], Secret3Words[9], Secret3Words[10], Secret3Words[11], seed);
                        }
                    }
                }
                Mix32Bytes(accLow, accHigh, source + length - 16, source + length - 32,
                           0x4F0BC7C7BBDCF93Full, 0x59B4CD4BE0518A1Dull,
                           0x7378D9C97E9FC831ull, 0xEBD33483ACC5EA64ull, 0ull - seed);
                return AvalancheHash(accLow, accHigh, length, seed);
            }

            /// <summary>长度大于 240 字节的 128 位长输入路径：按种子准备密钥并初始化累加器，走 HashInternalLoop 后对同一组累加器用两个不同的密钥偏移与起始值各合并一次，得到高低两个 64 位字。</summary>
            /// <param name="source">输入首地址。</param>
            /// <param name="length">输入字节数，调用方保证大于 240。</param>
            /// <param name="seed">无符号 64 位种子，非零时派生临时密钥。</param>
            /// <returns>长输入的 128 位 Hash128 摘要。</returns>
            [[nodiscard]] static Hash128 Hash128LengthOver240(const Byte* source, UInt32 length, UInt64 seed) noexcept
            {
                Byte customSecret[SecretLengthBytes];
                const Byte* secret = DefaultSecret;
                if (seed != 0)
                {
                    DeriveSecretFromSeed(customSecret, seed);
                    secret = customSecret;
                }
                UInt64 accumulators[AccumulatorCount];
                InitializeAccumulators(accumulators);
                HashInternalLoop(accumulators, source, length, secret);
                return Hash128(
                    MergeAccumulators(accumulators, secret + SecretMergeAccsStartBytes,
                                      static_cast<UInt64>(length) * Prime64_1),
                    MergeAccumulators(accumulators,
                                      secret + SecretLengthBytes - AccumulatorCount * sizeof(UInt64) - SecretMergeAccsStartBytes,
                                      ~(static_cast<UInt64>(length) * Prime64_2)));
            }

            /// <summary>一次性计算 XXH3-128 的内部入口：按长度分派到短/中/长输入路径，长输入对高低两个 64 位字分别以不同起始值合并累加器。比流式接口更省状态。</summary>
            /// <param name="source">输入字节缓冲区首地址；length 为 0 时允许为空。</param>
            /// <param name="length">输入字节数，函数内部截断为 32 位。</param>
            /// <param name="seed">无符号 64 位种子。</param>
            /// <returns>输入字节的 128 位 Hash128 摘要，与流式接口对相同数据的结果一致。</returns>
            [[nodiscard]] static Hash128 Hash128Bits(const Byte* source, SizeType length, UInt64 seed) noexcept
            {
                const UInt32 size = static_cast<UInt32>(length);
                if (size <= 16) { return Hash128Length0To16(source, size, seed); }
                if (size <= 128) { return Hash128Length17To128(source, size, seed); }
                if (size <= MidSizeMaxBytes) { return Hash128Length129To240(source, size, seed); }
                return Hash128LengthOver240(source, size, seed);
            }
        };
    }  // namespace Implementation

    // ========================================================================
    //  XxHash3 —— XXH3-64
    // ========================================================================
    /// <summary>类型 <c>XxHash3</c>：职责与用法见下列公开成员。</summary>
    class XxHash3 : public NonCryptographicHashAlgorithm<XxHash3, 8>
    {
    private:
        /// <summary>CRTP 基类别名，提供 Append/GetCurrentHash/GetHashAndReset 的默认转发与 8 字节摘要长度常量。</summary>
        using Base = NonCryptographicHashAlgorithm<XxHash3, 8>;
        /// <summary>实现内核别名，指向标量 XXH3 常量、短长输入路径与流式状态机。</summary>
        using Core = Implementation::XxHash3Core;
        /// <summary>流式状态：8 个累加器、192 字节密钥、256 字节内部缓冲及长度/计数，承载跨 Append 调用的中间结果。</summary>
        Implementation::XxHash3State state;

    public:
        /// <summary>别名 <c>Base::Append</c>：等价于声明中的目标类型。</summary>
        using Base::Append;
        /// <summary>别名 <c>Base::GetCurrentHash</c>：等价于声明中的目标类型。</summary>
        using Base::GetCurrentHash;
        /// <summary>别名 <c>Base::GetHashAndReset</c>：等价于声明中的目标类型。</summary>
        using Base::GetHashAndReset;

        /// <summary>构造种子为 0 的 XXH3-64 流式实例（等价于 .NET 的 XxHash3()）。初始缓冲为空、8 个累加器为初始值，构造后可直接 Append；需要自定义种子请用带 seed 的重载。</summary>
        XxHash3() noexcept
            : XxHash3(0)
        {}

        /// <summary>用 64 位种子构造 XXH3-64 流式实例（对应 .NET 的 XxHash3(long seed)）。种子按位转为无符号并派生 192 字节密钥；seed 为 0 时使用官方默认密钥。构造后处于可立即 Append 的初始状态。</summary>
        /// <param name="seed">哈希种子，按位解释为 64 位、无取值范围限制；0 表示采用默认密钥。不同种子产生互不兼容的摘要，同一实例在 Reset 后保留该种子。</param>
        explicit XxHash3(Int64 seed) noexcept
        {
            Core::Initialize(state, static_cast<UInt64>(seed));
        }

        /// <summary>把一段字节追加到流式状态（流式 API 的 update 步骤）。可多次调用，累积效果等价于把所有片段按调用顺序拼接后一次性求哈希；内部以 256 字节缓冲暂存不足一个 stripe 的尾部，满 64 字节即并入 8 个累加器，并按 1024 字节块边界自动 scramble。无内存分配、不抛异常。</summary>
        /// <param name="data">待追加字节缓冲区首地址，按字节读取、无对齐要求；length 为 0 时允许为空指针。数据内容在返回前已被复制或消化，调用方可立即释放。</param>
        /// <param name="length">待追加字节数（单位为字节），可为 0（空操作）。总长度超过 240 字节后切换到长输入累加路径。</param>
        void Append(const void* data, SizeType length) noexcept
        {
            Core::Append(state, static_cast<const Byte*>(data), length);
        }

        /// <summary>把流式状态复位到初始点（清空缓冲、累加器与长度计数器），保留构造时的种子与派生密钥。用于复用同一实例对不同数据段分别求哈希；等价于重新构造但免去密钥派生。</summary>
        void Reset() noexcept
        {
            Core::Reset(state);
        }

        /// <summary>返回目前已追加字节的 XXH3-64 摘要（流式 API 的 final/peek 步骤），不修改内部状态，可重复调用。长度不超过 240 字节时直接走短/中路径，否则复制累加器后做长输入收尾，避免破坏流式状态。</summary>
        /// <returns>当前内容的 64 位 XXH3 摘要；未追加任何数据时返回该种子对应的空输入哈希（确定性常量）。结果不受主机字节序影响。</returns>
        [[nodiscard]] UInt64 GetCurrentHash() const noexcept
        {
            if (state.TotalLength <= Core::MidSizeMaxBytes)
            {
                return Core::Hash64(state.Buffer, static_cast<SizeType>(state.TotalLength), state.Seed);
            }
            UInt64 accumulators[Core::AccumulatorCount];
            std::memcpy(accumulators, state.Accumulators, sizeof(accumulators));
            Core::DigestLong(state, accumulators, state.Secret);
            return Core::MergeAccumulators(accumulators, state.Secret + Core::SecretMergeAccsStartBytes,
                                           state.TotalLength * Core::Prime64_1);
        }

        /// <summary>取当前摘要并立即复位（finalize-and-reset 一步完成），等价于先 GetCurrentHash() 再 Reset()。适用于逐条记录求哈希后马上处理下一条的场景，避免两次调用之间的状态误用。</summary>
        /// <returns>复位前的 64 位 XXH3 摘要；返回后实例回到初始状态，种子保留，可直接开始下一段 Append。</returns>
        [[nodiscard]] UInt64 GetHashAndReset() noexcept
        {
            const UInt64 result = GetCurrentHash();
            Reset();
            return result;
        }

        /// <summary>把当前 64 位摘要按大端字节序写成 8 字节（与 .NET GetCurrentHash(Span) 的字节序约定一致：最高有效字节在前）。不改变内部状态。调用方须保证目标可写且不少于 8 字节。</summary>
        /// <param name="destination">至少 8 字节可写缓冲区的首地址；非空。函数写入后不返回写入长度，固定为 8 字节。</param>
        void WriteHashBytes(Byte* destination) const noexcept
        {
            WriteUInt64BigEndian(destination, GetCurrentHash());
        }

        /// <summary>一次性（one-shot）计算 XXH3-64 摘要，对应 .NET 的 XxHash3.HashToUInt64。按输入长度自动选择路径：0..16、17..128、129..240 字节与大于 240 字节的累加器路径，长输入吞吐量显著高于 XXH64。纯函数、无状态、线程安全。</summary>
        /// <param name="data">输入字节缓冲区首地址；length 为 0 时允许为空。</param>
        /// <param name="length">输入字节数，按字节计；函数内部截断为 32 位。</param>
        /// <param name="seed">哈希种子，按位解释为 64 位；默认 0 使用官方默认密钥。</param>
        /// <returns>输入字节的 64 位 XXH3 摘要；相同 (data, length, seed) 结果确定，与主机字节序无关。</returns>
        /// <remarks>遵循 xxHash 官方 XXH3-64 规范，时间复杂度 O(n)。采用标量路径而非 SIMD，故结果不依赖 CPU 指令集；n 为输入字节数。</remarks>
        [[nodiscard]] static UInt64 Hash(const void* data, SizeType length, Int64 seed = 0) noexcept
        {
            return Core::Hash64(static_cast<const Byte*>(data), length, static_cast<UInt64>(seed));
        }

        /// <summary>一次性计算 XXH3-64 并把摘要以大端 8 字节写入目标 Span（对应 .NET 的 XxHash3.HashToUInt64(Span)）。目标容量不足时抛出 ArgumentException，适合调用方确信缓冲区足够的场景；需静默失败请用 TryHash。</summary>
        /// <param name="data">输入字节缓冲区首地址；length 为 0 时允许为空。</param>
        /// <param name="length">输入字节数，按字节计。</param>
        /// <param name="destination">输出 Span，容量必须至少 8 字节；不足则抛 ArgumentException。</param>
        /// <param name="seed">哈希种子，按位解释为 64 位；默认 0 使用默认密钥。</param>
        /// <returns>成功写入的字节数，恒为 8（HashLengthInBytes）。</returns>
        [[nodiscard]] static SizeType Hash(const void* data, SizeType length,
                                           Collections::Span<Byte> destination, Int64 seed = 0)
        {
            SizeType written = 0;
            if (!TryHash(data, length, destination, written, seed))
            {
                Runtime::ThrowHelpers::ThrowArgument("Destination too short.", "destination");
            }
            return written;
        }

        /// <summary>一次性计算 XXH3-64 并尝试以大端 8 字节写入目标 Span，不抛异常（对应 .NET 的 TryHash）。目标容量不足时静默失败，适合外部缓冲区尺寸不确定的场景；这正是它与会抛异常的 Hash(Span) 重载的区别。</summary>
        /// <param name="data">输入字节缓冲区首地址；length 为 0 时允许为空。</param>
        /// <param name="length">输入字节数，按字节计。</param>
        /// <param name="destination">输出 Span；容量小于 8 字节时不会写入任何内容。</param>
        /// <param name="bytesWritten">输出参数，成功写为 8，失败写为 0；调用前无需初始化。</param>
        /// <param name="seed">哈希种子，按位解释为 64 位；默认 0 使用默认密钥。</param>
        /// <returns>目标容量不少于 8 字节且写入成功时返回 true；容量不足时返回 false，且 bytesWritten 置 0。</returns>
        [[nodiscard]] static bool TryHash(const void* data, SizeType length,
                                          Collections::Span<Byte> destination,
                                          SizeType& bytesWritten, Int64 seed = 0) noexcept
        {
            if (destination.Count() < HashLengthInBytes)
            {
                bytesWritten = 0;
                return false;
            }
            WriteUInt64BigEndian(destination.Data(), Hash(data, length, seed));
            bytesWritten = HashLengthInBytes;
            return true;
        }
    };

    // ========================================================================
    //  XxHash128 —— XXH3-128
    // ========================================================================
    /// <summary>类型 <c>XxHash128</c>：职责与用法见下列公开成员。</summary>
    class XxHash128 : public NonCryptographicHashAlgorithm<XxHash128, 16>
    {
    private:
        /// <summary>CRTP 基类别名，提供 Append/GetCurrentHash/GetHashAndReset 的默认转发与 16 字节摘要长度常量。</summary>
        using Base = NonCryptographicHashAlgorithm<XxHash128, 16>;
        /// <summary>实现内核别名，与 XxHash3 共用同一套 XXH3 标量状态机。</summary>
        using Core = Implementation::XxHash3Core;
        /// <summary>流式状态：8 个累加器、192 字节密钥、256 字节内部缓冲及长度/计数，与 XxHash3 同构。</summary>
        Implementation::XxHash3State state;

    public:
        /// <summary>别名 <c>Base::Append</c>：等价于声明中的目标类型。</summary>
        using Base::Append;
        /// <summary>别名 <c>Base::GetCurrentHash</c>：等价于声明中的目标类型。</summary>
        using Base::GetCurrentHash;
        /// <summary>别名 <c>Base::GetHashAndReset</c>：等价于声明中的目标类型。</summary>
        using Base::GetHashAndReset;

        /// <summary>构造种子为 0 的 XXH3-128 流式实例（等价于 .NET 的 XxHash128()）。初始缓冲为空、累加器为初始值，构造后可直接 Append；需自定义种子请用带 seed 的重载。</summary>
        XxHash128() noexcept
            : XxHash128(0)
        {}

        /// <summary>用 64 位种子构造 XXH3-128 流式实例（对应 .NET 的 XxHash128(long seed)）。种子按位派生 192 字节密钥；seed 为 0 时使用官方默认密钥。构造后处于可立即 Append 的初始状态。</summary>
        /// <param name="seed">哈希种子，按位解释为 64 位、无取值范围限制；0 表示采用默认密钥。不同种子产生互不兼容的摘要，Reset 后保留该种子。</param>
        explicit XxHash128(Int64 seed) noexcept
        {
            Core::Initialize(state, static_cast<UInt64>(seed));
        }

        /// <summary>把一段字节追加到流式状态（update 步骤）。可多次调用，效果等价于按顺序拼接后一次性求 XXH3-128；内部 256 字节缓冲 + 8 累加器的流式状态机与 XxHash3 完全相同，仅摘要宽度不同。无分配、无异常。</summary>
        /// <param name="data">待追加字节缓冲区首地址，按字节读取、无对齐要求；length 为 0 时允许为空。内容在返回前已被复制或消化。</param>
        /// <param name="length">待追加字节数（字节），可为 0（空操作）。</param>
        void Append(const void* data, SizeType length) noexcept
        {
            Core::Append(state, static_cast<const Byte*>(data), length);
        }

        /// <summary>复位流式状态到初始点（清空缓冲、累加器与长度计数器），保留种子与派生密钥，便于复用实例对多段数据分别求哈希。</summary>
        void Reset() noexcept
        {
            Core::Reset(state);
        }

        /// <summary>返回目前已追加字节的 XXH3-128 摘要（final/peek 步骤），不修改内部状态、可重复调用。长度不超过 240 字节走短/中路径，否则复制累加器后做长输入收尾，两条路径都产生两个 64 位字组成的 Hash128。</summary>
        /// <returns>当前内容的 128 位摘要，以 Hash128(Low64, High64) 表示；未追加数据时返回该种子的空输入哈希（确定性常量）。</returns>
        [[nodiscard]] Hash128 GetCurrentHash() const noexcept
        {
            if (state.TotalLength <= Core::MidSizeMaxBytes)
            {
                return Core::Hash128Bits(state.Buffer, static_cast<SizeType>(state.TotalLength), state.Seed);
            }
            UInt64 accumulators[Core::AccumulatorCount];
            std::memcpy(accumulators, state.Accumulators, sizeof(accumulators));
            Core::DigestLong(state, accumulators, state.Secret);
            return Hash128(
                Core::MergeAccumulators(accumulators, state.Secret + Core::SecretMergeAccsStartBytes,
                                        state.TotalLength * Core::Prime64_1),
                Core::MergeAccumulators(accumulators,
                    state.Secret + Core::SecretLengthBytes - Core::AccumulatorCount * sizeof(UInt64) - Core::SecretMergeAccsStartBytes,
                    ~(state.TotalLength * Core::Prime64_2)));
        }

        /// <summary>取当前 128 位摘要并立即复位（finalize-and-reset 一步完成），等价于 GetCurrentHash() 后紧接 Reset()。适用于逐条求摘要后立刻处理下一条的场景。</summary>
        /// <returns>复位前的 128 位 Hash128 摘要；返回后实例回到初始状态，种子保留。</returns>
        [[nodiscard]] Hash128 GetHashAndReset() noexcept
        {
            const Hash128 result = GetCurrentHash();
            Reset();
            return result;
        }

        /// <summary>把当前 128 位摘要写成大端 16 字节，且高 64 位字（High64）在前、低 64 位字在后——与 .NET XxHash128.GetCurrentHash() 的字节序约定一致。不改变内部状态；调用方须保证目标可写且不少于 16 字节。</summary>
        /// <param name="destination">至少 16 字节可写缓冲区的首地址；非空。固定写入 16 字节，不返回长度。</param>
        void WriteHashBytes(Byte* destination) const noexcept
        {
            const Hash128 value = GetCurrentHash();
            WriteUInt64BigEndian(destination, value.High64);
            WriteUInt64BigEndian(destination + 8, value.Low64);
        }

#if ASL_HAS_INT128
        /// <summary>以单一 128 位整数读取当前摘要，仅当目标平台提供原生 128 位整型（ASL_HAS_INT128）时编译。高位在前组合 High64 与 Low64，等价于 WriteHashBytes 的大端数值视角；不改变内部状态。</summary>
        /// <returns>当前 128 位摘要组成的 UInt128，高 64 位为 High64、低 64 位为 Low64；未追加数据时为该种子的空输入哈希。</returns>
        [[nodiscard]] UInt128 GetCurrentHashAsUInt128() const noexcept
        {
            const Hash128 value = GetCurrentHash();
            return (static_cast<UInt128>(value.High64) << 64) | value.Low64;
        }
#endif

        /// <summary>一次性（one-shot）计算 XXH3-128 摘要。按长度选择短（≤16）、中（≤128/240）与长输入的双累加器路径，最终产生两个独立雪崩的 64 位字。纯函数、线程安全，对应 .NET 的 XxHash128.HashToHash128 语义。</summary>
        /// <param name="data">输入字节缓冲区首地址；length 为 0 时允许为空。</param>
        /// <param name="length">输入字节数，按字节计；内部截断为 32 位。</param>
        /// <param name="seed">哈希种子，按位解释为 64 位；默认 0 使用默认密钥。</param>
        /// <returns>输入字节的 128 位摘要 Hash128(Low64, High64)；相同输入与种子结果确定。</returns>
        [[nodiscard]] static Hash128 Hash(const void* data, SizeType length, Int64 seed = 0) noexcept
        {
            return Core::Hash128Bits(static_cast<const Byte*>(data), length, static_cast<UInt64>(seed));
        }

        /// <summary>Hash 的 .NET 风格别名（对应 XxHash128.HashToHash128），语义与参数完全一致，便于把 .NET 代码直接移植过来时保持命名一致。</summary>
        /// <param name="data">输入字节缓冲区首地址；length 为 0 时允许为空。</param>
        /// <param name="length">输入字节数，按字节计。</param>
        /// <param name="seed">哈希种子，按位解释为 64 位；默认 0 使用默认密钥。</param>
        /// <returns>与 Hash 相同的 128 位 Hash128 摘要。</returns>
        [[nodiscard]] static Hash128 HashToHash128(const void* data, SizeType length, Int64 seed = 0) noexcept
        {
            return Hash(data, length, seed);
        }

        /// <summary>一次性计算 XXH3-128 并把摘要写成大端 16 字节（High64 在前）写入目标 Span（对应 .NET 的 XxHash128.HashToUInt64(Span)）。目标容量不足时抛 ArgumentException；需静默失败请用 TryHash。</summary>
        /// <param name="data">输入字节缓冲区首地址；length 为 0 时允许为空。</param>
        /// <param name="length">输入字节数，按字节计。</param>
        /// <param name="destination">输出 Span，容量必须至少 16 字节；不足则抛 ArgumentException。</param>
        /// <param name="seed">哈希种子，按位解释为 64 位；默认 0 使用默认密钥。</param>
        /// <returns>成功写入的字节数，恒为 16（HashLengthInBytes）。</returns>
        [[nodiscard]] static SizeType Hash(const void* data, SizeType length,
                                           Collections::Span<Byte> destination, Int64 seed = 0)
        {
            SizeType written = 0;
            if (!TryHash(data, length, destination, written, seed))
            {
                Runtime::ThrowHelpers::ThrowArgument("Destination too short.", "destination");
            }
            return written;
        }

        /// <summary>一次性计算 XXH3-128 并尝试以大端 16 字节（High64 在前）写入目标 Span，不抛异常。目标容量不足时静默失败，是与会抛异常的 Hash(Span) 重载的核心区别。</summary>
        /// <param name="data">输入字节缓冲区首地址；length 为 0 时允许为空。</param>
        /// <param name="length">输入字节数，按字节计。</param>
        /// <param name="destination">输出 Span；容量小于 16 字节时不会写入任何内容。</param>
        /// <param name="bytesWritten">输出参数，成功写为 16，失败写为 0；调用前无需初始化。</param>
        /// <param name="seed">哈希种子，按位解释为 64 位；默认 0 使用默认密钥。</param>
        /// <returns>目标容量不少于 16 字节且写入成功时返回 true；容量不足时返回 false 且 bytesWritten 置 0。</returns>
        [[nodiscard]] static bool TryHash(const void* data, SizeType length,
                                          Collections::Span<Byte> destination,
                                          SizeType& bytesWritten, Int64 seed = 0) noexcept
        {
            if (destination.Count() < HashLengthInBytes)
            {
                bytesWritten = 0;
                return false;
            }
            const Hash128 value = Hash(data, length, seed);
            WriteUInt64BigEndian(destination.Data(), value.High64);
            WriteUInt64BigEndian(destination.Data() + 8, value.Low64);
            bytesWritten = HashLengthInBytes;
            return true;
        }
    };
}  // namespace ASL::IO::Hashing
