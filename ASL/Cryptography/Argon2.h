#pragma once

// ============================================================================
//  ASL/Cryptography/Argon2.h
//  Argon2（RFC 9106）—— 抗 GPU/ASIC 的口令哈希与密钥派生
//
//  能力边界
//  --------------------------------------------------------------------------
//    * 三种变体：Argon2d（数据相关寻址，抗 GPU）、Argon2i（数据无关寻址，
//      抗侧信道）、Argon2id（前两轮数据无关 + 其余数据相关，**推荐默认**）；
//    * 可配置内存（KiB）、迭代轮数、并行度 p、输出长度、密钥（pepper）与
//      关联数据（associated data）；
//    * PHC 字符串编解码（<c>$argon2id$v=19$m=..,t=..,p=..$salt$hash</c>）与
//      <see cref="Verify"/> 恒定时间校验。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 单线程实现，但**语义与并行版完全一致**：规范中子段只能引用其它 lane 的
//     *先前切片*（同切片不跨 lane 引用），因此按 lane 顺序串行填充得到的结果
//     与并行填充逐字节相同；p 只影响内存布局与寻址，不影响正确性；
//  2. 内存块按 128 个 64 位字组织（1024 字节/块），与规范的 B[i][j] 一一对应；
//  3. 变量长度哈希 H' 严格按规范实现：输出 ≤64 字节时单次 BLAKE2b，
//     否则以 32 字节为单位链式扩展（Argon2 的初始块与最终标签都走这条路径）；
//  4. 参数校验放在最前面，非法输入返回 false 而不是抛异常（口令哈希常出现在
//     不可抛异常的边界上）；内存上限由调用方决定，本类不做额外限制。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Blake2.h"
#include "Encoding.h"

#include <cstring>
#include <vector>

namespace ASL::Cryptography
{
    /// <summary>Argon2 变体（数值与 RFC 9106 的 y 参数一致）。</summary>
    enum class Argon2Type : UInt32
    {
        /// <summary>数据相关寻址（最快，抗 GPU，但存在侧信道风险）。</summary>
        D = 0,
        /// <summary>数据无关寻址（抗侧信道，但抗 GPU 能力稍弱）。</summary>
        I = 1,
        /// <summary>混合模式（前两轮数据无关），口令哈希的推荐选择。</summary>
        Id = 2
    };

    /// <summary>Argon2 参数。</summary>
    struct Argon2Parameters final
    {
        /// <summary>变体，默认 Argon2id。</summary>
        Argon2Type Type = Argon2Type::Id;
        /// <summary>内存开销（KiB），至少为 8 * Parallelism。</summary>
        UInt32 MemoryKiB = 65536;
        /// <summary>迭代轮数，至少为 1。</summary>
        UInt32 Iterations = 3;
        /// <summary>并行度（lane 数），至少为 1。</summary>
        UInt32 Parallelism = 4;
        /// <summary>输出长度（字节），至少为 4。</summary>
        SizeType TagLength = 32;
        /// <summary>可选密钥（pepper），可为空。</summary>
        const void* Secret = nullptr;
        /// <summary>密钥长度。</summary>
        SizeType SecretLength = 0;
        /// <summary>可选关联数据，可为空。</summary>
        const void* AssociatedData = nullptr;
        /// <summary>关联数据长度。</summary>
        SizeType AssociatedDataLength = 0;
    };

    /// <summary>Argon2 实现。</summary>
    class Argon2 final
    {
    public:
        /// <summary>协议版本 0x13（19）。</summary>
        static constexpr UInt32 Version = 0x13;
        /// <summary>每个内存块的 64 位字数。</summary>
        static constexpr SizeType BlockWords = 128;
        /// <summary>每个内存块的字节数。</summary>
        static constexpr SizeType BlockBytes = 1024;
        /// <summary>最小输出长度。</summary>
        static constexpr SizeType MinTagLength = 4;
        /// <summary>最小盐长度。</summary>
        static constexpr SizeType MinSaltLength = 8;

    private:
        /// <summary>循环右移。</summary>
        /// <param name="value">输入。</param>
        /// <param name="bits">位数。</param>
        /// <returns>移位结果。</returns>
        [[nodiscard]] static UInt64 RotateRight(UInt64 value, Int32 bits) noexcept
        {
            return (value >> bits) | (value << (64 - bits));
        }

        /// <summary>Argon2 的 fBlaMka：<c>x + y + 2 * low32(x) * low32(y)</c>（模 2^64）。</summary>
        /// <param name="x">左操作数。</param>
        /// <param name="y">右操作数。</param>
        /// <returns>混合结果。</returns>
        [[nodiscard]] static UInt64 MixMultiply(UInt64 x, UInt64 y) noexcept
        {
            return x + y + 2ull * (x & 0xFFFFFFFFull) * (y & 0xFFFFFFFFull);
        }

        /// <summary>Argon2 的 G 变换（无消息字版本）。</summary>
        /// <param name="a">字 a。</param>
        /// <param name="b">字 b。</param>
        /// <param name="c">字 c。</param>
        /// <param name="d">字 d。</param>
        static void Transform(UInt64& a, UInt64& b, UInt64& c, UInt64& d) noexcept
        {
            a = MixMultiply(a, b);
            d = RotateRight(d ^ a, 32);
            c = MixMultiply(c, d);
            b = RotateRight(b ^ c, 24);
            a = MixMultiply(a, b);
            d = RotateRight(d ^ a, 16);
            c = MixMultiply(c, d);
            b = RotateRight(b ^ c, 63);
        }

        /// <summary>在 16 个字上执行一整轮（列 4 次 + 对角 4 次）。</summary>
        /// <param name="words">块数据。</param>
        /// <param name="index">这 16 个字在块中的下标。</param>
        static void Round(UInt64* words, const SizeType* index) noexcept
        {
            Transform(words[index[0]], words[index[4]], words[index[8]], words[index[12]]);
            Transform(words[index[1]], words[index[5]], words[index[9]], words[index[13]]);
            Transform(words[index[2]], words[index[6]], words[index[10]], words[index[14]]);
            Transform(words[index[3]], words[index[7]], words[index[11]], words[index[15]]);
            Transform(words[index[0]], words[index[5]], words[index[10]], words[index[15]]);
            Transform(words[index[1]], words[index[6]], words[index[11]], words[index[12]]);
            Transform(words[index[2]], words[index[7]], words[index[8]], words[index[13]]);
            Transform(words[index[3]], words[index[4]], words[index[9]], words[index[14]]);
        }

        /// <summary>压缩函数 G：<c>next = R ^ P(R)</c>，R 为两块异或；可选与旧内容再异或。</summary>
        /// <param name="previous">前一块。</param>
        /// <param name="reference">参考块。</param>
        /// <param name="next">输出块（<paramref name="withXor"/> 为真时读改写）。</param>
        /// <param name="withXor">是否与输出块原内容异或（第 2 轮起为真）。</param>
        static void Compress(const UInt64* previous, const UInt64* reference, UInt64* next,
                             bool withXor) noexcept
        {
            UInt64 r[BlockWords];
            UInt64 z[BlockWords];
            for (SizeType index = 0; index < BlockWords; ++index)
            {
                r[index] = previous[index] ^ reference[index];
                z[index] = r[index];
            }
            // 先按 8 行（每行 16 个字）
            for (SizeType row = 0; row < 8; ++row)
            {
                SizeType index[16];
                for (SizeType k = 0; k < 16; ++k)
                {
                    index[k] = row * 16 + k;
                }
                Round(z, index);
            }
            // 再按 8 列：每列取 (2i, 2i+1)、(2i+16, 2i+17) ... 共 16 个字。
            // 注意必须是**成对交错**的顺序，先取 8 个偶数行再取 8 个奇数行会让
            // G 的配对完全变掉，结果与规范不符
            for (SizeType column = 0; column < 8; ++column)
            {
                SizeType index[16];
                for (SizeType k = 0; k < 8; ++k)
                {
                    index[k * 2] = column * 2 + k * 16;
                    index[k * 2 + 1] = column * 2 + 1 + k * 16;
                }
                Round(z, index);
            }
            for (SizeType index = 0; index < BlockWords; ++index)
            {
                const UInt64 value = z[index] ^ r[index];
                next[index] = withXor ? (next[index] ^ value) : value;
            }
        }

        /// <summary>生成一个地址块（数据无关寻址用）：<c>G(zero, G(zero, input))</c>。</summary>
        /// <param name="address">输出的地址块。</param>
        /// <param name="input">输入块，其第 7 个字是递增计数器。</param>
        static void NextAddresses(UInt64* address, UInt64* input) noexcept
        {
            static const UInt64 zeros[BlockWords] = {};
            UInt64 temporary[BlockWords];
            ++input[6];
            Compress(zeros, input, temporary, false);
            Compress(zeros, temporary, address, false);
        }

        /// <summary>变量长度哈希 H'（Argon2 规范 3.3 节）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="outputLength">输出长度。</param>
        /// <param name="input">输入数据。</param>
        /// <param name="inputLength">输入长度。</param>
        static void LongHash(Byte* output, SizeType outputLength, const Byte* input,
                             SizeType inputLength)
        {
            Byte lengthBytes[4] = {};
            StoreUInt32(lengthBytes, static_cast<UInt32>(outputLength));
            if (outputLength <= Blake2b::MaxDigestSize)
            {
                Blake2b hasher(outputLength);
                hasher.Update(lengthBytes, 4);
                hasher.Update(input, inputLength);
                hasher.Final(output);
                return;
            }
            Byte buffer[Blake2b::MaxDigestSize] = {};
            {
                Blake2b hasher(Blake2b::MaxDigestSize);
                hasher.Update(lengthBytes, 4);
                hasher.Update(input, inputLength);
                hasher.Final(buffer);
            }
            SizeType produced = Blake2b::MaxDigestSize / 2;
            std::memcpy(output, buffer, produced);
            SizeType remaining = outputLength - produced;
            while (remaining > Blake2b::MaxDigestSize)
            {
                Blake2b hasher(Blake2b::MaxDigestSize);
                hasher.Update(buffer, Blake2b::MaxDigestSize);
                hasher.Final(buffer);
                std::memcpy(output + produced, buffer, Blake2b::MaxDigestSize / 2);
                produced += Blake2b::MaxDigestSize / 2;
                remaining -= Blake2b::MaxDigestSize / 2;
            }
            Blake2b hasher(remaining);
            hasher.Update(buffer, Blake2b::MaxDigestSize);
            hasher.Final(output + produced);
        }

        /// <summary>按小端写 32 位。</summary>
        /// <param name="data">目标。</param>
        /// <param name="value">值。</param>
        static void StoreUInt32(Byte* data, UInt32 value) noexcept
        {
            data[0] = static_cast<Byte>(value & 0xFFu);
            data[1] = static_cast<Byte>((value >> 8) & 0xFFu);
            data[2] = static_cast<Byte>((value >> 16) & 0xFFu);
            data[3] = static_cast<Byte>((value >> 24) & 0xFFu);
        }

        /// <summary>把字节块按小端装载成 64 位字。</summary>
        /// <param name="output">目标字数组。</param>
        /// <param name="input">1024 字节输入。</param>
        static void LoadBlock(UInt64* output, const Byte* input) noexcept
        {
            for (SizeType index = 0; index < BlockWords; ++index)
            {
                UInt64 value = 0;
                for (Int32 byte = 0; byte < 8; ++byte)
                {
                    value |= static_cast<UInt64>(input[index * 8 + static_cast<SizeType>(byte)])
                             << (byte * 8);
                }
                output[index] = value;
            }
        }

        /// <summary>把 64 位字数组按小端写出 1024 字节。</summary>
        /// <param name="output">目标字节。</param>
        /// <param name="input">字数组。</param>
        static void StoreBlock(Byte* output, const UInt64* input) noexcept
        {
            for (SizeType index = 0; index < BlockWords; ++index)
            {
                for (Int32 byte = 0; byte < 8; ++byte)
                {
                    output[index * 8 + static_cast<SizeType>(byte)] =
                        static_cast<Byte>((input[index] >> (byte * 8)) & 0xFFu);
                }
            }
        }

        /// <summary>计算下一个参考块的块内下标（规范 3.4.1.2 的 index_alpha）。</summary>
        /// <param name="pass">当前轮次。</param>
        /// <param name="slice">当前切片（0..3）。</param>
        /// <param name="index">切片内下标。</param>
        /// <param name="sameLane">参考块是否与当前块同一 lane。</param>
        /// <param name="laneLength">每条 lane 的块数。</param>
        /// <param name="segmentLength">每个切片的块数。</param>
        /// <param name="pseudoRandom">J1（低 32 位随机数）。</param>
        /// <returns>参考块在该 lane 内的下标。</returns>
        [[nodiscard]] static UInt32 IndexAlpha(UInt32 pass, UInt32 slice, UInt32 index,
                                               bool sameLane, UInt32 laneLength,
                                               UInt32 segmentLength,
                                               UInt64 pseudoRandom) noexcept
        {
            UInt64 areaSize = 0;
            if (pass == 0)
            {
                if (slice == 0)
                {
                    areaSize = static_cast<UInt64>(index) - 1;
                }
                else if (sameLane)
                {
                    areaSize = static_cast<UInt64>(slice) * segmentLength + index - 1;
                }
                else
                {
                    areaSize = static_cast<UInt64>(slice) * segmentLength;
                    if (index == 0)
                    {
                        --areaSize;   // 不能引用同切片内其它 lane 的块
                    }
                }
            }
            else
            {
                if (sameLane)
                {
                    areaSize = static_cast<UInt64>(laneLength) - segmentLength + index - 1;
                }
                else
                {
                    areaSize = static_cast<UInt64>(laneLength) - segmentLength;
                    if (index == 0)
                    {
                        --areaSize;
                    }
                }
            }
            UInt64 relative = pseudoRandom & 0xFFFFFFFFull;
            relative = (relative * relative) >> 32;
            relative = areaSize - 1 -
                       ((areaSize * relative) >> 32);
            UInt64 start = 0;
            if (pass != 0)
            {
                start = (slice == 3) ? 0
                                     : static_cast<UInt64>(slice + 1) * segmentLength;
            }
            return static_cast<UInt32>((start + relative) % laneLength);
        }

        /// <summary>把无符号整数追加到字符串。</summary>
        /// <param name="text">目标字符串。</param>
        /// <param name="value">数值。</param>
        static void AppendNumber(String& text, UInt32 value)
        {
            char buffer[12] = {};
            Int32 length = 0;
            if (value == 0)
            {
                text.PushBack('0');
                return;
            }
            while (value > 0 && length < 12)
            {
                buffer[length] = static_cast<char>('0' + (value % 10));
                ++length;
                value /= 10;
            }
            while (length > 0)
            {
                --length;
                text.PushBack(buffer[length]);
            }
        }

        /// <summary>PHC 用的无填充标准 Base64 编码。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>编码结果（无 '=' 填充）。</returns>
        [[nodiscard]] static String EncodeBase64(const void* data, SizeType length)
        {
            String text = Base64::Encode(data, length, false);
            while (text.Length() > 0 && text[text.Length() - 1] == '=')
            {
                text = text.SubString(0, text.Length() - 1);
            }
            return text;
        }

        /// <summary>PHC 用的无填充标准 Base64 解码（容忍带填充的输入）。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="output">输出字节。</param>
        /// <returns>格式非法时 false。</returns>
        [[nodiscard]] static bool DecodeBase64(const String& text, Collections::List<Byte>& output)
        {
            String padded = text;
            while ((padded.Length() % 4) != 0)
            {
                padded.PushBack('=');
            }
            return Base64::Decode(padded.Data(), padded.Length(), output);
        }

        /// <summary>解析 "m=..,t=..,p=.." 形式的参数段。</summary>
        /// <param name="text">参数段。</param>
        /// <param name="parameters">输出（只覆盖 m/t/p）。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool ParseParameterSegment(const String& text,
                                                        Argon2Parameters& parameters)
        {
            SizeType position = 0;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                if (position + 2 > text.Length() || text[position + 1] != '=')
                {
                    return false;
                }
                const char key = text[position];
                position += 2;
                UInt32 value = 0;
                SizeType digits = 0;
                while (position < text.Length() && text[position] >= '0' &&
                       text[position] <= '9')
                {
                    if (digits > 9)
                    {
                        return false;   // 明显溢出的输入直接拒绝
                    }
                    value = value * 10 + static_cast<UInt32>(text[position] - '0');
                    ++digits;
                    ++position;
                }
                if (digits == 0)
                {
                    return false;
                }
                switch (key)
                {
                    case 'm': parameters.MemoryKiB = value; break;
                    case 't': parameters.Iterations = value; break;
                    case 'p': parameters.Parallelism = value; break;
                    default: return false;
                }
                if (position < text.Length())
                {
                    if (text[position] != ',')
                    {
                        return false;
                    }
                    ++position;
                }
            }
            return true;
        }

    public:
        /// <summary>变体的规范名称（PHC 字符串里用）。</summary>
        /// <param name="type">变体。</param>
        /// <returns>形如 <c>argon2id</c> 的字符串。</returns>
        [[nodiscard]] static const char* Name(Argon2Type type) noexcept
        {
            switch (type)
            {
                case Argon2Type::D: return "argon2d";
                case Argon2Type::I: return "argon2i";
                default: return "argon2id";
            }
        }

        /// <summary>解析变体名称。</summary>
        /// <param name="name">名称，如 <c>argon2id</c>。</param>
        /// <param name="type">输出。</param>
        /// <returns>可识别时 true。</returns>
        [[nodiscard]] static bool TryParseName(const String& name, Argon2Type& type) noexcept
        {
            if (name == String("argon2d"))
            {
                type = Argon2Type::D;
                return true;
            }
            if (name == String("argon2i"))
            {
                type = Argon2Type::I;
                return true;
            }
            if (name == String("argon2id"))
            {
                type = Argon2Type::Id;
                return true;
            }
            return false;
        }

        /// <summary>派生密钥 / 计算口令哈希。</summary>
        /// <param name="password">口令字节。</param>
        /// <param name="passwordLength">口令长度，可为 0。</param>
        /// <param name="salt">盐字节。</param>
        /// <param name="saltLength">盐长度，至少 8。</param>
        /// <param name="parameters">参数。</param>
        /// <param name="tag">输出（长度等于 <c>TagLength</c>）。</param>
        /// <returns>参数非法或内存分配失败时 false。</returns>
        [[nodiscard]] static bool DeriveKey(const void* password, SizeType passwordLength,
                                            const void* salt, SizeType saltLength,
                                            const Argon2Parameters& parameters,
                                            Collections::List<Byte>& tag)
        {
            tag.Clear();
            if (password == nullptr && passwordLength != 0)
            {
                return false;
            }
            if (salt == nullptr || saltLength < MinSaltLength)
            {
                return false;
            }
            if (parameters.TagLength < MinTagLength || parameters.Parallelism == 0 ||
                parameters.Iterations == 0)
            {
                return false;
            }
            if (parameters.Secret == nullptr && parameters.SecretLength != 0)
            {
                return false;
            }
            if (parameters.AssociatedData == nullptr && parameters.AssociatedDataLength != 0)
            {
                return false;
            }
            const UInt32 lanes = parameters.Parallelism;
            if (parameters.MemoryKiB < 8 * lanes)
            {
                return false;
            }
            // m' = 4p * floor(m / 4p)：块数必须是 4p 的整数倍，保证每条 lane 切成 4 段
            UInt32 blocks = (parameters.MemoryKiB / (4 * lanes)) * 4 * lanes;
            if (blocks < 8 * lanes)
            {
                blocks = 8 * lanes;
            }
            const UInt32 laneLength = blocks / lanes;
            const UInt32 segmentLength = laneLength / 4;

            // ---- H0 ----
            Collections::List<Byte> initial;
            initial.Reserve(40 + passwordLength + saltLength + parameters.SecretLength +
                            parameters.AssociatedDataLength);
            auto append32 = [&initial](UInt32 value) {
                Byte bytes[4] = {};
                StoreUInt32(bytes, value);
                for (Int32 index = 0; index < 4; ++index)
                {
                    initial.PushBack(bytes[index]);
                }
            };
            auto appendBytes = [&initial](const void* data, SizeType length) {
                const Byte* bytes = static_cast<const Byte*>(data);
                for (SizeType index = 0; index < length; ++index)
                {
                    initial.PushBack(bytes[index]);
                }
            };
            append32(lanes);
            append32(static_cast<UInt32>(parameters.TagLength));
            append32(parameters.MemoryKiB);
            append32(parameters.Iterations);
            append32(Version);
            append32(static_cast<UInt32>(parameters.Type));
            append32(static_cast<UInt32>(passwordLength));
            appendBytes(password, passwordLength);
            append32(static_cast<UInt32>(saltLength));
            appendBytes(salt, saltLength);
            append32(static_cast<UInt32>(parameters.SecretLength));
            appendBytes(parameters.Secret, parameters.SecretLength);
            append32(static_cast<UInt32>(parameters.AssociatedDataLength));
            appendBytes(parameters.AssociatedData, parameters.AssociatedDataLength);

            Byte h0[Blake2b::MaxDigestSize] = {};
            {
                Blake2b hasher(Blake2b::MaxDigestSize);
                hasher.Update(initial.Data(), initial.Count());
                hasher.Final(h0);
            }

            // ---- 内存与初始两块 ----
            std::vector<UInt64> memory(static_cast<SizeType>(blocks) * BlockWords, 0);
            Byte seed[Blake2b::MaxDigestSize + 8] = {};
            std::memcpy(seed, h0, Blake2b::MaxDigestSize);
            for (UInt32 lane = 0; lane < lanes; ++lane)
            {
                for (UInt32 index = 0; index < 2; ++index)
                {
                    StoreUInt32(seed + Blake2b::MaxDigestSize, index);
                    StoreUInt32(seed + Blake2b::MaxDigestSize + 4, lane);
                    Byte block[BlockBytes] = {};
                    LongHash(block, BlockBytes, seed, sizeof(seed));
                    LoadBlock(memory.data() + (static_cast<SizeType>(lane) * laneLength + index) *
                                                  BlockWords,
                              block);
                }
            }

            // ---- 填充 ----
            for (UInt32 pass = 0; pass < parameters.Iterations; ++pass)
            {
                for (UInt32 slice = 0; slice < 4; ++slice)
                {
                    for (UInt32 lane = 0; lane < lanes; ++lane)
                    {
                        const bool dataIndependent =
                            parameters.Type == Argon2Type::I ||
                            (parameters.Type == Argon2Type::Id && pass == 0 && slice < 2);
                        UInt64 address[BlockWords] = {};
                        UInt64 input[BlockWords] = {};
                        if (dataIndependent)
                        {
                            input[0] = pass;
                            input[1] = lane;
                            input[2] = slice;
                            input[3] = blocks;
                            input[4] = parameters.Iterations;
                            input[5] = static_cast<UInt64>(parameters.Type);
                        }
                        UInt32 start = 0;
                        if (pass == 0 && slice == 0)
                        {
                            start = 2;
                            if (dataIndependent)
                            {
                                NextAddresses(address, input);
                            }
                        }
                        for (UInt32 index = start; index < segmentLength; ++index)
                        {
                            const UInt32 current =
                                lane * laneLength + slice * segmentLength + index;
                            const UInt32 previous = (current % laneLength) == 0
                                                        ? current + laneLength - 1
                                                        : current - 1;
                            UInt64 pseudoRandom = 0;
                            if (dataIndependent)
                            {
                                if ((index % 128) == 0)
                                {
                                    NextAddresses(address, input);
                                }
                                pseudoRandom = address[index % 128];
                            }
                            else
                            {
                                pseudoRandom = memory[static_cast<SizeType>(previous) *
                                                          BlockWords];
                            }
                            UInt32 referenceLane =
                                static_cast<UInt32>(pseudoRandom >> 32) % lanes;
                            if (pass == 0 && slice == 0)
                            {
                                referenceLane = lane;
                            }
                            const UInt32 referenceIndex = IndexAlpha(
                                pass, slice, index, referenceLane == lane, laneLength,
                                segmentLength, pseudoRandom);
                            const UInt32 reference = referenceLane * laneLength + referenceIndex;
                            Compress(memory.data() + static_cast<SizeType>(previous) * BlockWords,
                                     memory.data() + static_cast<SizeType>(reference) * BlockWords,
                                     memory.data() + static_cast<SizeType>(current) * BlockWords,
                                     pass > 0);
                        }
                    }
                }
            }

            // ---- 收尾：各 lane 最后一块异或后做 H' ----
            UInt64 finalBlock[BlockWords] = {};
            for (UInt32 lane = 0; lane < lanes; ++lane)
            {
                const UInt64* last =
                    memory.data() + (static_cast<SizeType>(lane) * laneLength +
                                     laneLength - 1) * BlockWords;
                for (SizeType index = 0; index < BlockWords; ++index)
                {
                    finalBlock[index] ^= last[index];
                }
            }
            Byte finalBytes[BlockBytes] = {};
            StoreBlock(finalBytes, finalBlock);
            tag.Resize(parameters.TagLength, 0);
            LongHash(tag.Data(), parameters.TagLength, finalBytes, BlockBytes);
            return true;
        }

        /// <summary>派生密钥（字符串口令版本，按 UTF-8 字节处理）。</summary>
        /// <param name="password">口令。</param>
        /// <param name="salt">盐。</param>
        /// <param name="parameters">参数。</param>
        /// <param name="tag">输出。</param>
        /// <returns>参数非法时 false。</returns>
        [[nodiscard]] static bool DeriveKey(const String& password, const String& salt,
                                            const Argon2Parameters& parameters,
                                            Collections::List<Byte>& tag)
        {
            return DeriveKey(password.Data(), password.Length(), salt.Data(), salt.Length(),
                             parameters, tag);
        }

        /// <summary>生成 PHC 字符串（含参数、盐与哈希）。</summary>
        /// <param name="password">口令。</param>
        /// <param name="passwordLength">口令长度。</param>
        /// <param name="salt">盐，至少 8 字节。</param>
        /// <param name="saltLength">盐长度。</param>
        /// <param name="parameters">参数。</param>
        /// <returns>形如 <c>$argon2id$v=19$m=65536,t=3,p=4$salt$hash</c>；失败返回空串。</returns>
        [[nodiscard]] static String ToPhcString(const void* password, SizeType passwordLength,
                                                const void* salt, SizeType saltLength,
                                                const Argon2Parameters& parameters)
        {
            Collections::List<Byte> tag;
            if (!DeriveKey(password, passwordLength, salt, saltLength, parameters, tag))
            {
                return String();
            }
            String text("$");
            text += String(Name(parameters.Type));
            text += String("$v=");
            AppendNumber(text, Version);
            text += String("$m=");
            AppendNumber(text, parameters.MemoryKiB);
            text += String(",t=");
            AppendNumber(text, parameters.Iterations);
            text += String(",p=");
            AppendNumber(text, parameters.Parallelism);
            text.PushBack('$');
            text += EncodeBase64(salt, saltLength);
            text.PushBack('$');
            text += EncodeBase64(tag.Data(), tag.Count());
            return text;
        }

        /// <summary>解析 PHC 字符串。</summary>
        /// <param name="text">PHC 字符串。</param>
        /// <param name="parameters">输出的参数（含 Type/Memory/Iterations/Parallelism/TagLength）。</param>
        /// <param name="salt">输出的盐字节。</param>
        /// <param name="hash">输出的哈希字节。</param>
        /// <returns>格式合法时 true。</returns>
        [[nodiscard]] static bool TryParsePhcString(const String& text,
                                                    Argon2Parameters& parameters,
                                                    Collections::List<Byte>& salt,
                                                    Collections::List<Byte>& hash)
        {
            salt.Clear();
            hash.Clear();
            if (text.IsEmpty() || text[0] != '$')
            {
                return false;
            }
            SizeType position = 1;
            auto readSegment = [&text, &position](String& segment) -> bool {
                const SizeType start = position;
                while (position < text.Length() && text[position] != '$')
                {
                    ++position;
                }
                segment = text.SubString(start, position - start);
                // 最后一段（哈希）由字符串结尾终止，前面各段由 '$' 终止
                if (position < text.Length())
                {
                    ++position;
                }
                return !segment.IsEmpty();
            };
            String segment;
            if (!readSegment(segment) || !TryParseName(segment, parameters.Type))
            {
                return false;
            }
            if (!readSegment(segment))
            {
                return false;
            }
            UInt32 version = Version;
            if (segment.Length() >= 2 && segment[0] == 'v' && segment[1] == '=')
            {
                version = 0;
                for (SizeType index = 2; index < segment.Length(); ++index)
                {
                    if (segment[index] < '0' || segment[index] > '9')
                    {
                        return false;
                    }
                    version = version * 10 + static_cast<UInt32>(segment[index] - '0');
                }
                if (!readSegment(segment))
                {
                    return false;
                }
            }
            if (version != Version)
            {
                return false;   // 只支持 0x13
            }
            if (!ParseParameterSegment(segment, parameters))
            {
                return false;
            }
            String saltText;
            String hashText;
            if (!readSegment(saltText) || !readSegment(hashText))
            {
                return false;
            }
            // 不允许尾随字段（keyid / data），避免"看起来合法其实被截断"的字符串
            if (position != text.Length())
            {
                return false;
            }
            if (!DecodeBase64(saltText, salt) || !DecodeBase64(hashText, hash))
            {
                return false;
            }
            if (salt.Count() < MinSaltLength || hash.Count() < MinTagLength)
            {
                return false;
            }
            parameters.TagLength = hash.Count();
            return true;
        }

        /// <summary>校验口令是否与 PHC 字符串匹配（恒定时间比较）。</summary>
        /// <param name="password">口令。</param>
        /// <param name="passwordLength">口令长度。</param>
        /// <param name="phcString">PHC 字符串。</param>
        /// <param name="needsRehash">可选输出：参数是否弱于当前推荐值。</param>
        /// <returns>匹配时 true；字符串非法或不匹配时 false。</returns>
        [[nodiscard]] static bool Verify(const void* password, SizeType passwordLength,
                                         const String& phcString, bool* needsRehash = nullptr)
        {
            if (needsRehash != nullptr)
            {
                *needsRehash = false;
            }
            Argon2Parameters parameters;
            Collections::List<Byte> salt;
            Collections::List<Byte> expected;
            if (!TryParsePhcString(phcString, parameters, salt, expected))
            {
                return false;
            }
            Collections::List<Byte> actual;
            if (!DeriveKey(password, passwordLength, salt.Data(), salt.Count(), parameters, actual))
            {
                return false;
            }
            if (actual.Count() != expected.Count())
            {
                return false;
            }
            Byte difference = 0;
            for (SizeType index = 0; index < actual.Count(); ++index)
            {
                difference |= static_cast<Byte>(actual[index] ^ expected[index]);
            }
            if (needsRehash != nullptr)
            {
                // 低于当前推荐强度（64 MiB / 3 轮 / p=4 / Argon2id）时建议重哈希
                *needsRehash = parameters.Type != Argon2Type::Id ||
                               parameters.MemoryKiB < 65536 || parameters.Iterations < 3 ||
                               parameters.Parallelism < 2;
            }
            return difference == 0;
        }

        /// <summary>校验口令是否与 PHC 字符串匹配（字符串版本）。</summary>
        /// <param name="password">口令。</param>
        /// <param name="phcString">PHC 字符串。</param>
        /// <param name="needsRehash">可选输出：参数是否偏弱。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] static bool Verify(const String& password, const String& phcString,
                                         bool* needsRehash = nullptr)
        {
            return Verify(password.Data(), password.Length(), phcString, needsRehash);
        }
    };
}  // namespace ASL::Cryptography
