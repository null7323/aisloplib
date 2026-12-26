#pragma once

// ============================================================================
//  ASL/Cryptography/Hash.h
//  哈希与消息认证码
//
//    * Crc32   —— 校验和（查表法；非密码学用途）
//    * Md5     —— 128 位（仅为兼容旧协议保留，不应用于安全场景）
//    * Sha1    —— 160 位（同上）
//    * Sha256  —— 256 位，当前主流；探测到 SHA 扩展指令时走 sha256rnds2 硬件路径
//    * Sha512  —— 512 位，在 64 位机器上往往比 SHA-256 更快
//    * Hmac    —— 基于上述任意哈希的消息认证码
//    * Pbkdf2  —— 口令派生密钥（HMAC-SHA256 + 盐 + 迭代）
//
//  所有类都是流式的：Reset → Update* → Final；也提供一次性 Compute。
// ============================================================================

#include "../Collections/List.h"
#include "../String.h"
#include "../Core/CpuFeatures.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Memory/Memory.h"

#include <cmath>
#include <cstring>

namespace ASL::Cryptography
{
    // ========================================================================
    //  CRC32（IEEE 802.3，反射多项式 0xEDB88320）
    // ========================================================================
    /// <summary>类型 <c>Crc32</c>：职责与用法见下列公开成员。</summary>
    class Crc32 final
    {
    private:
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 state;

        /// <summary>提供 <c>Table</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const UInt32* Table() noexcept
        {
            static UInt32 table[256];
            static bool initialized = false;
            if (!initialized)
            {
                for (UInt32 i = 0; i < 256; ++i)
                {
                    UInt32 value = i;
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        value = ((value & 1u) != 0u) ? (0xEDB88320u ^ (value >> 1)) : (value >> 1);
                    }
                    table[i] = value;
                }
                initialized = true;
            }
            return table;
        }

    public:
        /// <summary>提供 <c>Crc32</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Crc32() noexcept
            : state(0xFFFFFFFFu)
        {}

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            state = 0xFFFFFFFFu;
        }

        /// <summary>提供 <c>Update</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Update(const void* data, SizeType length) noexcept
        {
            const unsigned char* bytes = static_cast<const unsigned char*>(data);
            const UInt32* table = Table();
            for (SizeType i = 0; i < length; ++i)
            {
                state = table[(state ^ bytes[i]) & 0xFFu] ^ (state >> 8);
            }
        }

        /// <summary>提供 <c>Final</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Final() const noexcept
        {
            return state ^ 0xFFFFFFFFu;
        }

        /// <summary>执行计算并返回结果；复杂度与边界条件见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 Compute(const void* data, SizeType length) noexcept
        {
            Crc32 crc;
            crc.Update(data, length);
            return crc.Final();
        }
        public:
        /// <summary>CRC-32 初始余数（0xFFFFFFFF）。</summary>
        /// <returns>未取反的初始状态。</returns>
        [[nodiscard]] static UInt32 Init() noexcept { return 0xFFFFFFFFu; }
        /// <summary>CRC-32 终点取反。</summary>
        /// <param name="state">Update 返回的内部状态。</param>
        /// <returns>最终校验值。</returns>
        [[nodiscard]] static UInt32 Finalize(UInt32 state) noexcept
        {
            return state ^ 0xFFFFFFFFu;
        }
        /// <summary>按 4 字节切片更新 CRC-32（IEEE 多项式 0xEDB88320）内部状态。</summary>
        /// <param name="state">当前内部状态（首次传 Init()）。</param>
        /// <param name="data">字节起点（length 为 0 时可为空）。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的内部状态。</returns>
        [[nodiscard]] static UInt32 UpdateIso(UInt32 state, const UInt8* data,
                                               SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return state; }
            const UInt32 (*table)[256] = Table(false);
            SizeType i = 0;
            for (; i + 4 <= length; i += 4)
            {
                const UInt32 word = static_cast<UInt32>(data[i]) |
                    (static_cast<UInt32>(data[i + 1]) << 8) |
                    (static_cast<UInt32>(data[i + 2]) << 16) |
                    (static_cast<UInt32>(data[i + 3]) << 24);
                state ^= word;
                state = table[3][state & 0xFFu] ^
                        table[2][(state >> 8) & 0xFFu] ^
                        table[1][(state >> 16) & 0xFFu] ^
                        table[0][(state >> 24) & 0xFFu];
            }
            for (; i < length; ++i)
            {
                state = (state >> 8) ^ table[0][(state ^ data[i]) & 0xFFu];
            }
            return state;
        }
        /// <summary>按 4 字节切片更新 CRC-32C（Castagnoli 多项式 0x82F63B78）。</summary>
        /// <param name="state">当前内部状态（首次传 Init()）。</param>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的内部状态。</returns>
        [[nodiscard]] static UInt32 UpdateCastagnoli(UInt32 state,
                                                      const UInt8* data,
                                                      SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return state; }
            const UInt32 (*table)[256] = Table(true);
            SizeType i = 0;
            for (; i + 4 <= length; i += 4)
            {
                const UInt32 word = static_cast<UInt32>(data[i]) |
                    (static_cast<UInt32>(data[i + 1]) << 8) |
                    (static_cast<UInt32>(data[i + 2]) << 16) |
                    (static_cast<UInt32>(data[i + 3]) << 24);
                state ^= word;
                state = table[3][state & 0xFFu] ^
                        table[2][(state >> 8) & 0xFFu] ^
                        table[1][(state >> 16) & 0xFFu] ^
                        table[0][(state >> 24) & 0xFFu];
            }
            for (; i < length; ++i)
            {
                state = (state >> 8) ^ table[0][(state ^ data[i]) & 0xFFu];
            }
            return state;
        }
        /// <summary>计算 CRC-32（IEEE）校验值。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>32 位校验值；空输入返回 0。</returns>
        [[nodiscard]] static UInt32 ComputeIso(const UInt8* data,
                                                SizeType length) noexcept
        {
            return Finalize(UpdateIso(Init(), data, length));
        }
        /// <summary>计算 CRC-32C（Castagnoli）校验值。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>32 位校验值；空输入返回 0。</returns>
        [[nodiscard]] static UInt32 ComputeCastagnoli(const UInt8* data,
                                                       SizeType length) noexcept
        {
            return Finalize(UpdateCastagnoli(Init(), data, length));
        }
        /// <summary>计算字符串字节的 CRC-32（IEEE）校验值。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>32 位校验值。</returns>
        [[nodiscard]] static UInt32 ComputeIso(StringView text) noexcept
        {
            return ComputeIso(reinterpret_cast<const UInt8*>(text.Data()),
                              text.Length());
        }
        /// <summary>获取指定多项式的 4 字节切片查表。</summary>
        /// <param name="castagnoli">true 返回 Castagnoli 多项式表，false 返回 IEEE 表。</param>
        /// <returns>4×256 查表指针。</returns>
        static const UInt32 (*Table(bool castagnoli))[256]
        {
            struct Tables
            {
                UInt32 iso[4][256];
                UInt32 castagnoli[4][256];
                Tables()
                {
                    Build(iso, 0xEDB88320u);
                    Build(castagnoli, 0x82F63B78u);
                }
                static void Build(UInt32 table[4][256], UInt32 polynomial)
                {
                    for (UInt32 n = 0; n < 256; ++n)
                    {
                        UInt32 c = n;
                        for (int k = 0; k < 8; ++k)
                        {
                            c = (c & 1u) != 0 ? (polynomial ^ (c >> 1)) : (c >> 1);
                        }
                        table[0][n] = c;
                    }
                    for (int slice = 1; slice < 4; ++slice)
                    {
                        for (UInt32 n = 0; n < 256; ++n)
                        {
                            const UInt32 previous = table[slice - 1][n];
                            table[slice][n] = (previous >> 8) ^
                                table[0][previous & 0xFFu];
                        }
                    }
                }
            };
            static const Tables tables;
            return castagnoli ? tables.castagnoli : tables.iso;
        }
    };

    // ========================================================================
    //  MD5
    // ========================================================================
    /// <summary>类型 <c>Md5</c>：职责与用法见下列公开成员。</summary>
    class Md5
    {
    public:
        /// <summary>保存 <c>DigestSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType DigestSize = 16;
        /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BlockSize = 64;

    private:
        UInt32 state[4];
        Byte buffer[64];
        /// <summary>保存 <c>bufferedBytes</c> 的状态；类型与取值范围见声明。</summary>
        SizeType bufferedBytes;
        /// <summary>保存 <c>totalBytes</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 totalBytes;

        /// <summary>提供 <c>RotateLeft</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 RotateLeft(UInt32 value, int bits) noexcept
        {
            return (value << bits) | (value >> (32 - bits));
        }

        /// <summary>轮常量：K[i] = floor(2^32 × |sin(i+1)|)，运行时生成，省去 64 行常量表</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const UInt32* Constants() noexcept
        {
            static UInt32 constants[64];
            static bool initialized = false;
            if (!initialized)
            {
                for (int i = 0; i < 64; ++i)
                {
                    double sine = std::sin(static_cast<double>(i + 1));
                    double magnitude = sine < 0.0 ? -sine : sine;
                    constants[i] = static_cast<UInt32>(std::floor(magnitude * 4294967296.0));
                }
                initialized = true;
            }
            return constants;
        }

        /// <summary>每步的循环左移量</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const int* ShiftTable() noexcept
        {
            static const int shifts[64] = {
                7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
                5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
                4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
                6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
            };
            return shifts;
        }

        /// <summary>提供 <c>ProcessBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="block">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ProcessBlock(const Byte* block) noexcept
        {
            UInt32 words[16];
            for (int i = 0; i < 16; ++i)
            {
                words[i] = static_cast<UInt32>(block[i * 4]) |
                           (static_cast<UInt32>(block[i * 4 + 1]) << 8) |
                           (static_cast<UInt32>(block[i * 4 + 2]) << 16) |
                           (static_cast<UInt32>(block[i * 4 + 3]) << 24);
            }

            const UInt32* k = Constants();
            const int* shifts = ShiftTable();

            UInt32 a = state[0];
            UInt32 b = state[1];
            UInt32 c = state[2];
            UInt32 d = state[3];

            for (int i = 0; i < 64; ++i)
            {
                UInt32 f;
                int g;

                if (i < 16)
                {
                    f = (b & c) | (~b & d);
                    g = i;
                }
                else if (i < 32)
                {
                    f = (d & b) | (~d & c);
                    g = (5 * i + 1) % 16;
                }
                else if (i < 48)
                {
                    f = b ^ c ^ d;
                    g = (3 * i + 5) % 16;
                }
                else
                {
                    f = c ^ (b | ~d);
                    g = (7 * i) % 16;
                }

                UInt32 temporary = d;
                d = c;
                c = b;
                b = b + RotateLeft(a + f + k[i] + words[g], shifts[i]);
                a = temporary;
            }

            state[0] += a;
            state[1] += b;
            state[2] += c;
            state[3] += d;
        }

        /// <summary>追加填充并输出摘要（摘要字节序由 Final 负责）</summary>
        void FinishWithPadding(Byte digest[DigestSize], bool littleEndianLength) noexcept
        {
            Byte padding[72];
            std::memset(padding, 0, sizeof(padding));
            padding[0] = 0x80;

            SizeType padLength = (bufferedBytes < 56) ? (56 - bufferedBytes) : (120 - bufferedBytes);
            UInt64 bitLength = totalBytes * 8;

            if (littleEndianLength)
            {
                for (int i = 0; i < 8; ++i)
                {
                    padding[padLength + static_cast<SizeType>(i)] = static_cast<Byte>((bitLength >> (i * 8)) & 0xFF);
                }
            }
            else
            {
                for (int i = 0; i < 8; ++i)
                {
                    padding[padLength + static_cast<SizeType>(i)] = static_cast<Byte>((bitLength >> ((7 - i) * 8)) & 0xFF);
                }
            }

            Update(padding, padLength + 8);

            for (int i = 0; i < 4; ++i)
            {
                digest[i * 4] = static_cast<Byte>(state[i] & 0xFF);
                digest[i * 4 + 1] = static_cast<Byte>((state[i] >> 8) & 0xFF);
                digest[i * 4 + 2] = static_cast<Byte>((state[i] >> 16) & 0xFF);
                digest[i * 4 + 3] = static_cast<Byte>((state[i] >> 24) & 0xFF);
            }
        }

    public:
        /// <summary>提供 <c>Md5</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Md5() noexcept
        {
            Reset();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            state[0] = 0x67452301u;
            state[1] = 0xEFCDAB89u;
            state[2] = 0x98BADCFEu;
            state[3] = 0x10325476u;
            bufferedBytes = 0;
            totalBytes = 0;
            std::memset(buffer, 0, sizeof(buffer));
        }

        /// <summary>提供 <c>Update</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Update(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            totalBytes += length;

            if (bufferedBytes != 0)
            {
                SizeType need = BlockSize - bufferedBytes;
                SizeType take = (length < need) ? length : need;
                std::memcpy(buffer + bufferedBytes, bytes, take);
                bufferedBytes += take;
                bytes += take;
                length -= take;
                if (bufferedBytes == BlockSize)
                {
                    ProcessBlock(buffer);
                    bufferedBytes = 0;
                }
            }

            while (length >= BlockSize)
            {
                ProcessBlock(bytes);
                bytes += BlockSize;
                length -= BlockSize;
            }

            if (length != 0)
            {
                std::memcpy(buffer + bufferedBytes, bytes, length);
                bufferedBytes += length;
            }
        }

        /// <summary>函数 <c>Final</c>：按参数完成对应操作。</summary>
        /// <param name="digest">输入参数 <c>digest</c>。</param>
        /// <returns>操作结果。</returns>
        void Final(Byte digest[DigestSize]) noexcept
        {
            FinishWithPadding(digest, true);
        }

        /// <summary>执行计算并返回结果；复杂度与边界条件见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> Compute(const void* data, SizeType length)
        {
            Md5 hasher;
            hasher.Update(data, length);
            Collections::List<Byte> digest;
            digest.Resize(DigestSize);
            hasher.Final(digest.Data());
            return digest;
        }
    };

    // ========================================================================
    //  SHA-1
    // ========================================================================
    /// <summary>类型 <c>Sha1</c>：职责与用法见下列公开成员。</summary>
    class Sha1
    {
    public:
        /// <summary>保存 <c>DigestSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType DigestSize = 20;
        /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BlockSize = 64;

    private:
        UInt32 state[5];
        Byte buffer[64];
        /// <summary>保存 <c>bufferedBytes</c> 的状态；类型与取值范围见声明。</summary>
        SizeType bufferedBytes;
        /// <summary>保存 <c>totalBytes</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 totalBytes;

        /// <summary>提供 <c>RotateLeft</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 RotateLeft(UInt32 value, int bits) noexcept
        {
            return (value << bits) | (value >> (32 - bits));
        }

        /// <summary>提供 <c>ProcessBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="block">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ProcessBlock(const Byte* block) noexcept
        {
            UInt32 w[80];
            for (int i = 0; i < 16; ++i)
            {
                w[i] = (static_cast<UInt32>(block[i * 4]) << 24) |
                       (static_cast<UInt32>(block[i * 4 + 1]) << 16) |
                       (static_cast<UInt32>(block[i * 4 + 2]) << 8) |
                       static_cast<UInt32>(block[i * 4 + 3]);
            }
            for (int i = 16; i < 80; ++i)
            {
                w[i] = RotateLeft(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
            }

            UInt32 a = state[0];
            UInt32 b = state[1];
            UInt32 c = state[2];
            UInt32 d = state[3];
            UInt32 e = state[4];

            for (int i = 0; i < 80; ++i)
            {
                UInt32 f;
                UInt32 k;
                if (i < 20)
                {
                    f = (b & c) | (~b & d);
                    k = 0x5A827999u;
                }
                else if (i < 40)
                {
                    f = b ^ c ^ d;
                    k = 0x6ED9EBA1u;
                }
                else if (i < 60)
                {
                    f = (b & c) | (b & d) | (c & d);
                    k = 0x8F1BBCDCu;
                }
                else
                {
                    f = b ^ c ^ d;
                    k = 0xCA62C1D6u;
                }

                UInt32 temp = RotateLeft(a, 5) + f + e + k + w[i];
                e = d;
                d = c;
                c = RotateLeft(b, 30);
                b = a;
                a = temp;
            }

            state[0] += a;
            state[1] += b;
            state[2] += c;
            state[3] += d;
            state[4] += e;
        }

    public:
        /// <summary>提供 <c>Sha1</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Sha1() noexcept
        {
            Reset();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            state[0] = 0x67452301u;
            state[1] = 0xEFCDAB89u;
            state[2] = 0x98BADCFEu;
            state[3] = 0x10325476u;
            state[4] = 0xC3D2E1F0u;
            bufferedBytes = 0;
            totalBytes = 0;
            std::memset(buffer, 0, sizeof(buffer));
        }

        /// <summary>提供 <c>Update</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Update(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            totalBytes += length;

            if (bufferedBytes != 0)
            {
                SizeType need = BlockSize - bufferedBytes;
                SizeType take = (length < need) ? length : need;
                std::memcpy(buffer + bufferedBytes, bytes, take);
                bufferedBytes += take;
                bytes += take;
                length -= take;
                if (bufferedBytes == BlockSize)
                {
                    ProcessBlock(buffer);
                    bufferedBytes = 0;
                }
            }
            while (length >= BlockSize)
            {
                ProcessBlock(bytes);
                bytes += BlockSize;
                length -= BlockSize;
            }
            if (length != 0)
            {
                std::memcpy(buffer + bufferedBytes, bytes, length);
                bufferedBytes += length;
            }
        }

        /// <summary>函数 <c>Final</c>：按参数完成对应操作。</summary>
        /// <param name="digest">输入参数 <c>digest</c>。</param>
        /// <returns>操作结果。</returns>
        void Final(Byte digest[DigestSize]) noexcept
        {
            Byte padding[72];
            std::memset(padding, 0, sizeof(padding));
            padding[0] = 0x80;

            SizeType padLength = (bufferedBytes < 56) ? (56 - bufferedBytes) : (120 - bufferedBytes);
            UInt64 bitLength = totalBytes * 8;
            for (int i = 0; i < 8; ++i)
            {
                padding[padLength + static_cast<SizeType>(i)] = static_cast<Byte>((bitLength >> ((7 - i) * 8)) & 0xFF);
            }
            Update(padding, padLength + 8);

            for (int i = 0; i < 5; ++i)
            {
                digest[i * 4] = static_cast<Byte>((state[i] >> 24) & 0xFF);
                digest[i * 4 + 1] = static_cast<Byte>((state[i] >> 16) & 0xFF);
                digest[i * 4 + 2] = static_cast<Byte>((state[i] >> 8) & 0xFF);
                digest[i * 4 + 3] = static_cast<Byte>(state[i] & 0xFF);
            }
        }

        /// <summary>执行计算并返回结果；复杂度与边界条件见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> Compute(const void* data, SizeType length)
        {
            Sha1 hasher;
            hasher.Update(data, length);
            Collections::List<Byte> digest;
            digest.Resize(DigestSize);
            hasher.Final(digest.Data());
            return digest;
        }
    };

    // ========================================================================
    //  SHA-256
    // ========================================================================
    //  SHA-NI：SHA-256 的硬件变换
    //
    //  Intel 在 Goldmont / Ice Lake 之后提供了 SHA 扩展指令：
    //    sha256rnds2   —— 一次执行两轮
    //    sha256msg1/2  —— 生成消息调度
    //  一条 sha256rnds2 顶替掉十几条标量指令，实测约 3~4 倍于软件实现。
    //
    //  状态布局
    //  ------------------------------------------------------------------------
    //  SHA-256 的 8 个状态字与 XMM 寄存器的对应关系并不是顺序排列：
    //    STATE0 = [A, B, E, F]
    //    STATE1 = [C, D, G, H]
    //  这样把"每组两轮"喂给 sha256rnds2 时刚好同时推进两组。因此进入与
    //  离开本函数时都要做一次 32 位 lane 重排（下面的 shuffle / blend / alignr）。
    //
    //  MSVC 与 clang 的内建名不同，与 AES-NI 一样用薄封装隔开。
    // ========================================================================
#if defined(_M_X64) || defined(__x86_64__)
    #define ASL_SHANI_COMPILED 1
    #include <immintrin.h>
#else
    #define ASL_SHANI_COMPILED 0
#endif

#if ASL_SHANI_COMPILED && (defined(__clang__) || defined(__GNUC__))
    #define ASL_TARGET_SHANI __attribute__((target("sha,ssse3,sse4.1")))
#else
    #define ASL_TARGET_SHANI
#endif

#if ASL_SHANI_COMPILED
    namespace Implementation
    {
        // 载体类型：
        //   clang  —— 直接用 32 位 lane 的向量类型，加法就是 paddd；
        //             内建要求特定的向量类型（__v4si / __v16qi / __v8hi），
        //             所以再准备几个同宽别名用于类型转换。
        //   MSVC   —— __m128i + intrinsic。
#if defined(__clang__)
        /// <summary>别名 <c>ShaVector</c>：等价于声明中的目标类型。</summary>
        using ShaVector = unsigned int __attribute__((vector_size(16)));
        /// <summary>别名 <c>ShaVectorInt</c>：等价于声明中的目标类型。</summary>
        using ShaVectorInt = int __attribute__((vector_size(16)));
        /// <summary>别名 <c>ShaVectorChar</c>：等价于声明中的目标类型。</summary>
        using ShaVectorChar = char __attribute__((vector_size(16)));
        /// <summary>别名 <c>ShaVectorShort</c>：等价于声明中的目标类型。</summary>
        using ShaVectorShort = short __attribute__((vector_size(16)));
#else
        /// <summary>别名 <c>ShaVector</c>：等价于声明中的目标类型。</summary>
        using ShaVector = __m128i;
#endif

        /// <summary>执行 <c>ShaLoad</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ASL_TARGET_SHANI inline ShaVector ShaLoad(const Byte* source) noexcept
        {
            ShaVector value;
            std::memcpy(&value, source, 16);
            return value;
        }

        /// <summary>由两个 64 位字构造向量（高 64 位在前，与 _mm_set_epi64x 一致）</summary>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ASL_TARGET_SHANI inline ShaVector ShaMake(UInt64 high, UInt64 low) noexcept
        {
#if defined(__clang__)
            ShaVector value = { static_cast<unsigned int>(low & 0xFFFFFFFFull),
                                static_cast<unsigned int>(low >> 32),
                                static_cast<unsigned int>(high & 0xFFFFFFFFull),
                                static_cast<unsigned int>(high >> 32) };
            return value;
#else
            return _mm_set_epi64x(static_cast<long long>(high), static_cast<long long>(low));
#endif
        }

        /// <summary>32 位 lane 相加（paddd，不做跨 lane 进位）</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ASL_TARGET_SHANI inline ShaVector ShaAdd(ShaVector left, ShaVector right) noexcept
        {
#if defined(__clang__)
            return left + right;      // 元素宽 32 位，等价于 paddd
#else
            return _mm_add_epi32(left, right);
#endif
        }

        template <int Imm>
        /// <summary>按 32 位 lane 重排；Imm 的含义与 pshufd 相同</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ASL_TARGET_SHANI inline ShaVector ShaShuffle32(ShaVector value) noexcept
        {
#if defined(__clang__)
            return static_cast<ShaVector>(
                __builtin_ia32_pshufd(static_cast<ShaVectorInt>(value), Imm));
#else
            return _mm_shuffle_epi32(value, Imm);
#endif
        }

        /// <summary>按字节重排（pshufb），用于把大端输入转成小端 lane</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="mask">位掩码。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ASL_TARGET_SHANI inline ShaVector ShaShuffleBytes(ShaVector value, ShaVector mask) noexcept
        {
#if defined(__clang__)
            return static_cast<ShaVector>(
                __builtin_ia32_pshufb128(static_cast<ShaVectorChar>(value),
                                         static_cast<ShaVectorChar>(mask)));
#else
            return _mm_shuffle_epi8(value, mask);
#endif
        }

        template <int Imm>
        /// <summary>把两个向量按字节拼接后右移 Imm 字节（palignr）</summary>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ASL_TARGET_SHANI inline ShaVector ShaAlignRight(ShaVector high, ShaVector low) noexcept
        {
#if defined(__clang__)
            return static_cast<ShaVector>(
                __builtin_ia32_palignr128(static_cast<ShaVectorChar>(high),
                                          static_cast<ShaVectorChar>(low), Imm));
#else
            return _mm_alignr_epi8(high, low, Imm);
#endif
        }

        template <int Imm>
        /// <summary>执行 <c>ShaBlend16</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ASL_TARGET_SHANI inline ShaVector ShaBlend16(ShaVector left, ShaVector right) noexcept
        {
#if defined(__clang__)
            return static_cast<ShaVector>(
                __builtin_ia32_pblendw128(static_cast<ShaVectorShort>(left),
                                          static_cast<ShaVectorShort>(right), Imm));
#else
            return _mm_blend_epi16(left, right, Imm);
#endif
        }

        /// <summary>两轮压缩：state1 视为 (C,D,G,H)、state0 视为 (A,B,E,F)</summary>
        [[nodiscard]] ASL_TARGET_SHANI inline ShaVector ShaRounds2(ShaVector state1, ShaVector state0,
                                                  ShaVector message) noexcept
        {
#if defined(__clang__)
            return static_cast<ShaVector>(
                __builtin_ia32_sha256rnds2(static_cast<ShaVectorInt>(state1),
                                           static_cast<ShaVectorInt>(state0),
                                           static_cast<ShaVectorInt>(message)));
#else
            return _mm_sha256rnds2_epu32(state1, state0, message);
#endif
        }

        /// <summary>执行 <c>ShaMessage1</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ASL_TARGET_SHANI inline ShaVector ShaMessage1(ShaVector left, ShaVector right) noexcept
        {
#if defined(__clang__)
            return static_cast<ShaVector>(
                __builtin_ia32_sha256msg1(static_cast<ShaVectorInt>(left),
                                          static_cast<ShaVectorInt>(right)));
#else
            return _mm_sha256msg1_epu32(left, right);
#endif
        }

        /// <summary>执行 <c>ShaMessage2</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ASL_TARGET_SHANI inline ShaVector ShaMessage2(ShaVector left, ShaVector right) noexcept
        {
#if defined(__clang__)
            return static_cast<ShaVector>(
                __builtin_ia32_sha256msg2(static_cast<ShaVectorInt>(left),
                                          static_cast<ShaVectorInt>(right)));
#else
            return _mm_sha256msg2_epu32(left, right);
#endif
        }

        /// <summary>完成 4 轮：消息 + 轮常量 → 两次 sha256rnds2</summary>
#define ASL_SHA256_FOUR_ROUNDS(STATE0, STATE1, MESSAGE, KEY)          \
        do                                                            \
        {                                                             \
            ShaVector scheduled = ShaAdd((MESSAGE), (KEY));           \
            (STATE1) = ShaRounds2((STATE1), (STATE0), scheduled);      \
            scheduled = ShaShuffle32<0x0E>(scheduled);                \
            (STATE0) = ShaRounds2((STATE0), (STATE1), scheduled);      \
        } while (false)

        /// <summary>
        /// 单块变换：state 就地更新
        ///
        /// 16 组 × 4 轮，消息调度用 4 个向量寄存器轮转：
        ///   W[g] = W[g-4] + σ0(W[g-3]) + W[g-7] + σ1(W[g-2])
        /// 注意必须先取齐 4 个"旧"向量再写回当前槽位——一旦提前覆盖，
        /// alignr 拿到的就是被 msg1 改过一半的值，摘要会整体错掉。
        /// </summary>
        ASL_TARGET_SHANI inline void Sha256TransformHardware(UInt32 state[8], const Byte* data,
                                                             const UInt32* constants) noexcept
        {
            const ShaVector mask = ShaMake(0x0C0D0E0F08090A0Bull, 0x0405060700010203ull);

            // 进入时把 8 个字重排成 ABEF / CDGH
            ShaVector temporary = ShaLoad(reinterpret_cast<const Byte*>(&state[0]));
            ShaVector state1 = ShaLoad(reinterpret_cast<const Byte*>(&state[4]));
            temporary = ShaShuffle32<0xB1>(temporary);                    // CDAB
            state1 = ShaShuffle32<0x1B>(state1);                          // EFGH
            ShaVector state0 = ShaAlignRight<8>(temporary, state1);       // ABEF
            state1 = ShaBlend16<0xF0>(state1, temporary);                 // CDGH

            const ShaVector saved0 = state0;
            const ShaVector saved1 = state1;

            ShaVector schedule[4];

            for (int group = 0; group < 16; ++group)
            {
                if (group < 4)
                {
                    schedule[group] = ShaShuffleBytes(
                        ShaLoad(data + group * 16), mask);
                }
                else
                {
                    const int slot = group & 3;
                    const ShaVector previous1 = schedule[(group - 1) & 3];
                    const ShaVector previous2 = schedule[(group - 2) & 3];
                    const ShaVector previous3 = schedule[(group - 3) & 3];
                    const ShaVector previous4 = schedule[slot];

                    ShaVector next = ShaMessage1(previous4, previous3);
                    next = ShaAdd(next, ShaAlignRight<4>(previous1, previous2));
                    next = ShaMessage2(next, previous1);
                    schedule[slot] = next;
                }

                const int base = group * 4;
                const ShaVector key = ShaMake(
                    (static_cast<UInt64>(constants[base + 3]) << 32) | constants[base + 2],
                    (static_cast<UInt64>(constants[base + 1]) << 32) | constants[base]);

                ASL_SHA256_FOUR_ROUNDS(state0, state1, schedule[group & 3], key);
            }

#undef ASL_SHA256_FOUR_ROUNDS

            // 累加本块的输入状态，并把布局还原成 A..H
            state0 = ShaAdd(state0, saved0);
            state1 = ShaAdd(state1, saved1);

            temporary = ShaShuffle32<0x1B>(state0);            // FEBA
            state1 = ShaShuffle32<0xB1>(state1);               // DCHG
            state0 = ShaBlend16<0xF0>(temporary, state1);      // DCBA
            state1 = ShaAlignRight<8>(state1, temporary);      // ABEF

            std::memcpy(&state[0], &state0, 16);
            std::memcpy(&state[4], &state1, 16);
        }
    }  // namespace Implementation
#endif

    // ========================================================================
    /// <summary>类型 <c>Sha256</c>：职责与用法见下列公开成员。</summary>
    class Sha256
    {
    public:
        /// <summary>保存 <c>DigestSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType DigestSize = 32;
        /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BlockSize = 64;

    private:
        UInt32 state[8];
        Byte buffer[64];
        /// <summary>保存 <c>bufferedBytes</c> 的状态；类型与取值范围见声明。</summary>
        SizeType bufferedBytes;
        /// <summary>保存 <c>totalBytes</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 totalBytes;

        /// <summary>提供 <c>Constants</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const UInt32* Constants() noexcept
        {
            static const UInt32 k[64] = {
                0x428A2F98u, 0x71374491u, 0xB5C0FBCFu, 0xE9B5DBA5u, 0x3956C25Bu, 0x59F111F1u,
                0x923F82A4u, 0xAB1C5ED5u, 0xD807AA98u, 0x12835B01u, 0x243185BEu, 0x550C7DC3u,
                0x72BE5D74u, 0x80DEB1FEu, 0x9BDC06A7u, 0xC19BF174u, 0xE49B69C1u, 0xEFBE4786u,
                0x0FC19DC6u, 0x240CA1CCu, 0x2DE92C6Fu, 0x4A7484AAu, 0x5CB0A9DCu, 0x76F988DAu,
                0x983E5152u, 0xA831C66Du, 0xB00327C8u, 0xBF597FC7u, 0xC6E00BF3u, 0xD5A79147u,
                0x06CA6351u, 0x14292967u, 0x27B70A85u, 0x2E1B2138u, 0x4D2C6DFCu, 0x53380D13u,
                0x650A7354u, 0x766A0ABBu, 0x81C2C92Eu, 0x92722C85u, 0xA2BFE8A1u, 0xA81A664Bu,
                0xC24B8B70u, 0xC76C51A3u, 0xD192E819u, 0xD6990624u, 0xF40E3585u, 0x106AA070u,
                0x19A4C116u, 0x1E376C08u, 0x2748774Cu, 0x34B0BCB5u, 0x391C0CB3u, 0x4ED8AA4Au,
                0x5B9CCA4Fu, 0x682E6FF3u, 0x748F82EEu, 0x78A5636Fu, 0x84C87814u, 0x8CC70208u,
                0x90BEFFFAu, 0xA4506CEBu, 0xBEF9A3F7u, 0xC67178F2u
            };
            return k;
        }

        /// <summary>提供 <c>ProcessBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="block">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ProcessBlock(const Byte* block) noexcept
        {
#if ASL_SHANI_COMPILED
            // 硬件路径：SHA 扩展指令一次两轮，实测约为软件实现的 3~4 倍
            if (CpuFeatures::HasShaExtensions())
            {
                Implementation::Sha256TransformHardware(state, block, Constants());
                return;
            }
#endif
            UInt32 w[64];
            for (int i = 0; i < 16; ++i)
            {
                w[i] = (static_cast<UInt32>(block[i * 4]) << 24) |
                       (static_cast<UInt32>(block[i * 4 + 1]) << 16) |
                       (static_cast<UInt32>(block[i * 4 + 2]) << 8) |
                       static_cast<UInt32>(block[i * 4 + 3]);
            }
            for (int i = 16; i < 64; ++i)
            {
                UInt32 s0 = RotateRight(w[i - 15], 7) ^ RotateRight(w[i - 15], 18) ^ (w[i - 15] >> 3);
                UInt32 s1 = RotateRight(w[i - 2], 17) ^ RotateRight(w[i - 2], 19) ^ (w[i - 2] >> 10);
                w[i] = w[i - 16] + s0 + w[i - 7] + s1;
            }

            const UInt32* k = Constants();
            UInt32 a = state[0];
            UInt32 b = state[1];
            UInt32 c = state[2];
            UInt32 d = state[3];
            UInt32 e = state[4];
            UInt32 f = state[5];
            UInt32 g = state[6];
            UInt32 h = state[7];

            for (int i = 0; i < 64; ++i)
            {
                UInt32 sigma1 = RotateRight(e, 6) ^ RotateRight(e, 11) ^ RotateRight(e, 25);
                UInt32 ch = (e & f) ^ (~e & g);
                UInt32 temp1 = h + sigma1 + ch + k[i] + w[i];
                UInt32 sigma0 = RotateRight(a, 2) ^ RotateRight(a, 13) ^ RotateRight(a, 22);
                UInt32 maj = (a & b) ^ (a & c) ^ (b & c);
                UInt32 temp2 = sigma0 + maj;

                h = g;
                g = f;
                f = e;
                e = d + temp1;
                d = c;
                c = b;
                b = a;
                a = temp1 + temp2;
            }

            state[0] += a;
            state[1] += b;
            state[2] += c;
            state[3] += d;
            state[4] += e;
            state[5] += f;
            state[6] += g;
            state[7] += h;
        }

        /// <summary>提供 <c>RotateRight</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 RotateRight(UInt32 value, int bits) noexcept
        {
            return (value >> bits) | (value << (32 - bits));
        }

    public:
        /// <summary>提供 <c>Sha256</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Sha256() noexcept
        {
            Reset();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            state[0] = 0x6A09E667u;
            state[1] = 0xBB67AE85u;
            state[2] = 0x3C6EF372u;
            state[3] = 0xA54FF53Au;
            state[4] = 0x510E527Fu;
            state[5] = 0x9B05688Cu;
            state[6] = 0x1F83D9ABu;
            state[7] = 0x5BE0CD19u;
            bufferedBytes = 0;
            totalBytes = 0;
            std::memset(buffer, 0, sizeof(buffer));
        }

        /// <summary>提供 <c>Update</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Update(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            totalBytes += length;

            if (bufferedBytes != 0)
            {
                SizeType need = BlockSize - bufferedBytes;
                SizeType take = (length < need) ? length : need;
                std::memcpy(buffer + bufferedBytes, bytes, take);
                bufferedBytes += take;
                bytes += take;
                length -= take;
                if (bufferedBytes == BlockSize)
                {
                    ProcessBlock(buffer);
                    bufferedBytes = 0;
                }
            }
            while (length >= BlockSize)
            {
                ProcessBlock(bytes);
                bytes += BlockSize;
                length -= BlockSize;
            }
            if (length != 0)
            {
                std::memcpy(buffer + bufferedBytes, bytes, length);
                bufferedBytes += length;
            }
        }

        /// <summary>函数 <c>Final</c>：按参数完成对应操作。</summary>
        /// <param name="digest">输入参数 <c>digest</c>。</param>
        /// <returns>操作结果。</returns>
        void Final(Byte digest[DigestSize]) noexcept
        {
            Byte padding[72];
            std::memset(padding, 0, sizeof(padding));
            padding[0] = 0x80;

            SizeType padLength = (bufferedBytes < 56) ? (56 - bufferedBytes) : (120 - bufferedBytes);
            UInt64 bitLength = totalBytes * 8;
            for (int i = 0; i < 8; ++i)
            {
                padding[padLength + static_cast<SizeType>(i)] = static_cast<Byte>((bitLength >> ((7 - i) * 8)) & 0xFF);
            }
            Update(padding, padLength + 8);

            for (int i = 0; i < 8; ++i)
            {
                digest[i * 4] = static_cast<Byte>((state[i] >> 24) & 0xFF);
                digest[i * 4 + 1] = static_cast<Byte>((state[i] >> 16) & 0xFF);
                digest[i * 4 + 2] = static_cast<Byte>((state[i] >> 8) & 0xFF);
                digest[i * 4 + 3] = static_cast<Byte>(state[i] & 0xFF);
            }
        }

        /// <summary>执行计算并返回结果；复杂度与边界条件见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> Compute(const void* data, SizeType length)
        {
            Sha256 hasher;
            hasher.Update(data, length);
            Collections::List<Byte> digest;
            digest.Resize(DigestSize);
            hasher.Final(digest.Data());
            return digest;
        }
    };

    namespace Detail
    {
        /// <summary>SHA-512 / SHA-384 共用的 80 个 64 位轮常数（FIPS 180-4）。</summary>
        /// <returns>指向 80 项常量表的指针，生命周期为静态存储。</returns>
        [[nodiscard]] inline const UInt64* Sha512RoundConstants() noexcept
        {
            static const UInt64 k[80] = {
                0x428A2F98D728AE22ull, 0x7137449123EF65CDull, 0xB5C0FBCFEC4D3B2Full, 0xE9B5DBA58189DBBCull,
                0x3956C25BF348B538ull, 0x59F111F1B605D019ull, 0x923F82A4AF194F9Bull, 0xAB1C5ED5DA6D8118ull,
                0xD807AA98A3030242ull, 0x12835B0145706FBEull, 0x243185BE4EE4B28Cull, 0x550C7DC3D5FFB4E2ull,
                0x72BE5D74F27B896Full, 0x80DEB1FE3B1696B1ull, 0x9BDC06A725C71235ull, 0xC19BF174CF692694ull,
                0xE49B69C19EF14AD2ull, 0xEFBE4786384F25E3ull, 0x0FC19DC68B8CD5B5ull, 0x240CA1CC77AC9C65ull,
                0x2DE92C6F592B0275ull, 0x4A7484AA6EA6E483ull, 0x5CB0A9DCBD41FBD4ull, 0x76F988DA831153B5ull,
                0x983E5152EE66DFABull, 0xA831C66D2DB43210ull, 0xB00327C898FB213Full, 0xBF597FC7BEEF0EE4ull,
                0xC6E00BF33DA88FC2ull, 0xD5A79147930AA725ull, 0x06CA6351E003826Full, 0x142929670A0E6E70ull,
                0x27B70A8546D22FFCull, 0x2E1B21385C26C926ull, 0x4D2C6DFC5AC42AEDull, 0x53380D139D95B3DFull,
                0x650A73548BAF63DEull, 0x766A0ABB3C77B2A8ull, 0x81C2C92E47EDAEE6ull, 0x92722C851482353Bull,
                0xA2BFE8A14CF10364ull, 0xA81A664BBC423001ull, 0xC24B8B70D0F89791ull, 0xC76C51A30654BE30ull,
                0xD192E819D6EF5218ull, 0xD69906245565A910ull, 0xF40E35855771202Aull, 0x106AA07032BBD1B8ull,
                0x19A4C116B8D2D0C8ull, 0x1E376C085141AB53ull, 0x2748774CDF8EEB99ull, 0x34B0BCB5E19B48A8ull,
                0x391C0CB3C5C95A63ull, 0x4ED8AA4AE3418ACBull, 0x5B9CCA4F7763E373ull, 0x682E6FF3D6B2B8A3ull,
                0x748F82EE5DEFB2FCull, 0x78A5636F43172F60ull, 0x84C87814A1F0AB72ull, 0x8CC702081A6439ECull,
                0x90BEFFFA23631E28ull, 0xA4506CEBDE82BDE9ull, 0xBEF9A3F7B2C67915ull, 0xC67178F2E372532Bull,
                0xCA273ECEEA26619Cull, 0xD186B8C721C0C207ull, 0xEADA7DD6CDE0EB1Eull, 0xF57D4F7FEE6ED178ull,
                0x06F067AA72176FBAull, 0x0A637DC5A2C898A6ull, 0x113F9804BEF90DAEull, 0x1B710B35131C471Bull,
                0x28DB77F523047D84ull, 0x32CAAB7B40C72493ull, 0x3C9EBE0A15C9BEBCull, 0x431D67C49C100D4Cull,
                0x4CC5D4BECB3E42B6ull, 0x597F299CFC657E2Aull, 0x5FCB6FAB3AD6FAECull, 0x6C44198C4A475817ull
            };
            return k;
        }
    }

    // ========================================================================
    //  SHA-512
    // ========================================================================
    /// <summary>类型 <c>Sha512</c>：职责与用法见下列公开成员。</summary>
    class Sha512
    {
    public:
        /// <summary>保存 <c>DigestSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType DigestSize = 64;
        /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BlockSize = 128;

    private:
        UInt64 state[8];
        Byte buffer[128];
        /// <summary>保存 <c>bufferedBytes</c> 的状态；类型与取值范围见声明。</summary>
        SizeType bufferedBytes;
        /// <summary>保存 <c>totalBytes</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 totalBytes;

        /// <summary>提供 <c>RotateRight</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 RotateRight(UInt64 value, int bits) noexcept
        {
            return (value >> bits) | (value << (64 - bits));
        }

        /// <summary>提供 <c>Constants</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const UInt64* Constants() noexcept
        {
            return Detail::Sha512RoundConstants();
        }

        /// <summary>提供 <c>ProcessBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="block">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ProcessBlock(const Byte* block) noexcept
        {
            UInt64 w[80];
            for (int i = 0; i < 16; ++i)
            {
                w[i] = (static_cast<UInt64>(block[i * 8]) << 56) |
                       (static_cast<UInt64>(block[i * 8 + 1]) << 48) |
                       (static_cast<UInt64>(block[i * 8 + 2]) << 40) |
                       (static_cast<UInt64>(block[i * 8 + 3]) << 32) |
                       (static_cast<UInt64>(block[i * 8 + 4]) << 24) |
                       (static_cast<UInt64>(block[i * 8 + 5]) << 16) |
                       (static_cast<UInt64>(block[i * 8 + 6]) << 8) |
                       static_cast<UInt64>(block[i * 8 + 7]);
            }
            for (int i = 16; i < 80; ++i)
            {
                UInt64 s0 = RotateRight(w[i - 15], 1) ^ RotateRight(w[i - 15], 8) ^ (w[i - 15] >> 7);
                UInt64 s1 = RotateRight(w[i - 2], 19) ^ RotateRight(w[i - 2], 61) ^ (w[i - 2] >> 6);
                w[i] = w[i - 16] + s0 + w[i - 7] + s1;
            }

            const UInt64* k = Constants();
            UInt64 a = state[0];
            UInt64 b = state[1];
            UInt64 c = state[2];
            UInt64 d = state[3];
            UInt64 e = state[4];
            UInt64 f = state[5];
            UInt64 g = state[6];
            UInt64 h = state[7];

            for (int i = 0; i < 80; ++i)
            {
                UInt64 sigma1 = RotateRight(e, 14) ^ RotateRight(e, 18) ^ RotateRight(e, 41);
                UInt64 ch = (e & f) ^ (~e & g);
                UInt64 temp1 = h + sigma1 + ch + k[i] + w[i];
                UInt64 sigma0 = RotateRight(a, 28) ^ RotateRight(a, 34) ^ RotateRight(a, 39);
                UInt64 maj = (a & b) ^ (a & c) ^ (b & c);
                UInt64 temp2 = sigma0 + maj;

                h = g;
                g = f;
                f = e;
                e = d + temp1;
                d = c;
                c = b;
                b = a;
                a = temp1 + temp2;
            }

            state[0] += a;
            state[1] += b;
            state[2] += c;
            state[3] += d;
            state[4] += e;
            state[5] += f;
            state[6] += g;
            state[7] += h;
        }

    public:
        /// <summary>提供 <c>Sha512</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Sha512() noexcept
        {
            Reset();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            state[0] = 0x6A09E667F3BCC908ull;
            state[1] = 0xBB67AE8584CAA73Bull;
            state[2] = 0x3C6EF372FE94F82Bull;
            state[3] = 0xA54FF53A5F1D36F1ull;
            state[4] = 0x510E527FADE682D1ull;
            state[5] = 0x9B05688C2B3E6C1Full;
            state[6] = 0x1F83D9ABFB41BD6Bull;
            state[7] = 0x5BE0CD19137E2179ull;
            bufferedBytes = 0;
            totalBytes = 0;
            std::memset(buffer, 0, sizeof(buffer));
        }

        /// <summary>提供 <c>Update</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Update(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            totalBytes += length;

            if (bufferedBytes != 0)
            {
                SizeType need = BlockSize - bufferedBytes;
                SizeType take = (length < need) ? length : need;
                std::memcpy(buffer + bufferedBytes, bytes, take);
                bufferedBytes += take;
                bytes += take;
                length -= take;
                if (bufferedBytes == BlockSize)
                {
                    ProcessBlock(buffer);
                    bufferedBytes = 0;
                }
            }
            while (length >= BlockSize)
            {
                ProcessBlock(bytes);
                bytes += BlockSize;
                length -= BlockSize;
            }
            if (length != 0)
            {
                std::memcpy(buffer + bufferedBytes, bytes, length);
                bufferedBytes += length;
            }
        }

        /// <summary>函数 <c>Final</c>：按参数完成对应操作。</summary>
        /// <param name="digest">输入参数 <c>digest</c>。</param>
        /// <returns>操作结果。</returns>
        void Final(Byte digest[DigestSize]) noexcept
        {
            Byte padding[144];
            std::memset(padding, 0, sizeof(padding));
            padding[0] = 0x80;

            // SHA-512 的长度字段是 128 位：高 8 字节为 0，低 8 字节为位长度（大端）
            SizeType padLength = (bufferedBytes < 112) ? (112 - bufferedBytes) : (240 - bufferedBytes);
            UInt64 bitLength = totalBytes * 8;
            for (int i = 0; i < 8; ++i)
            {
                padding[padLength + 8 + static_cast<SizeType>(i)] = static_cast<Byte>((bitLength >> ((7 - i) * 8)) & 0xFF);
            }
            Update(padding, padLength + 16);

            for (int i = 0; i < 8; ++i)
            {
                for (int j = 0; j < 8; ++j)
                {
                    digest[i * 8 + j] = static_cast<Byte>((state[i] >> ((7 - j) * 8)) & 0xFF);
                }
            }
        }

        /// <summary>执行计算并返回结果；复杂度与边界条件见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> Compute(const void* data, SizeType length)
        {
            Sha512 hasher;
            hasher.Update(data, length);
            Collections::List<Byte> digest;
            digest.Resize(DigestSize);
            hasher.Final(digest.Data());
            return digest;
        }
    };

    // ========================================================================
    //  HMAC —— 泛型：Hmac<Sha256>
    // ========================================================================
    template <typename Hasher>
    /// <summary>类型 <c>Hmac</c>：职责与用法见下列公开成员。</summary>
    class Hmac
    {
    public:
        /// <summary>保存 <c>DigestSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType DigestSize = Hasher::DigestSize;
        /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BlockSize = Hasher::BlockSize;

    private:
        Byte keySchedule[BlockSize];
        /// <summary>保存 <c>inner</c> 的状态；类型与取值范围见声明。</summary>
        Hasher inner;

    public:
        /// <summary>提供 <c>Hmac</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Hmac() noexcept
        {
            std::memset(keySchedule, 0, sizeof(keySchedule));
        }

        /// <summary>用密钥初始化（密钥长于块大小时先哈希）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="keyLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset(const void* key, SizeType keyLength) noexcept
        {
            std::memset(keySchedule, 0, BlockSize);

            if (keyLength > BlockSize)
            {
                Byte hashed[Hasher::DigestSize];
                Hasher keyHasher;
                keyHasher.Update(key, keyLength);
                keyHasher.Final(hashed);
                std::memcpy(keySchedule, hashed, DigestSize);
            }
            else
            {
                std::memcpy(keySchedule, key, keyLength);
            }

            for (SizeType i = 0; i < BlockSize; ++i)
            {
                keySchedule[i] = static_cast<Byte>(keySchedule[i] ^ 0x36);
            }

            inner.Reset();
            inner.Update(keySchedule, BlockSize);
        }

        /// <summary>提供 <c>Update</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Update(const void* data, SizeType length) noexcept
        {
            inner.Update(data, length);
        }

        /// <summary>函数 <c>Final</c>：按参数完成对应操作。</summary>
        /// <param name="digest">输入参数 <c>digest</c>。</param>
        /// <returns>操作结果。</returns>
        void Final(Byte digest[DigestSize]) noexcept
        {
            Byte innerDigest[DigestSize];
            inner.Final(innerDigest);

            for (SizeType i = 0; i < BlockSize; ++i)
            {
                keySchedule[i] = static_cast<Byte>(keySchedule[i] ^ (0x36 ^ 0x5C));
            }

            Hasher outer;
            outer.Update(keySchedule, BlockSize);
            outer.Update(innerDigest, DigestSize);
            outer.Final(digest);

            // 复原密钥调度，便于同一实例重复 Final（可选）
            for (SizeType i = 0; i < BlockSize; ++i)
            {
                keySchedule[i] = static_cast<Byte>(keySchedule[i] ^ 0x5C);
            }
        }

        /// <summary>函数 <c>Compute</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <param name="keyLength">输入参数 <c>keyLength</c>。</param>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Collections::List<Byte> Compute(const void* key, SizeType keyLength,
                                                             const void* data, SizeType length)
        {
            Hmac hmac;
            hmac.Reset(key, keyLength);
            hmac.Update(data, length);
            Collections::List<Byte> digest;
            digest.Resize(DigestSize);
            hmac.Final(digest.Data());
            return digest;
        }
    };

    // ========================================================================
    //  PBKDF2 —— 口令派生密钥（HMAC-SHA256）
    // ========================================================================
    /// <summary>类型 <c>Pbkdf2</c>：职责与用法见下列公开成员。</summary>
    class Pbkdf2
    {
    public:
        /// <summary>派生出 outputLength 字节密钥（HMAC-SHA256，盐长度不受限制）</summary>
        static void Derive(const void* password, SizeType passwordLength,
                           const void* salt, SizeType saltLength,
                           UInt32 iterations, Byte* output, SizeType outputLength)
        {
            constexpr SizeType digestSize = Sha256::DigestSize;

            Byte u[digestSize];
            Byte t[digestSize];
            Byte counterBytes[4];

            SizeType produced = 0;
            UInt32 blockIndex = 1;

            while (produced < outputLength)
            {
                counterBytes[0] = static_cast<Byte>((blockIndex >> 24) & 0xFF);
                counterBytes[1] = static_cast<Byte>((blockIndex >> 16) & 0xFF);
                counterBytes[2] = static_cast<Byte>((blockIndex >> 8) & 0xFF);
                counterBytes[3] = static_cast<Byte>(blockIndex & 0xFF);

                // U1 = PRF(P, S || INT(i))：盐与计数器分两次流式追加，
                // 不再拼进定长栈缓冲——旧实现会把 >252 字节的盐静默截断。
                Hmac<Sha256> first;
                first.Reset(password, passwordLength);
                if (salt != nullptr && saltLength != 0)
                {
                    first.Update(salt, saltLength);
                }
                first.Update(counterBytes, 4);
                first.Final(u);

                std::memcpy(t, u, digestSize);

                for (UInt32 iteration = 1; iteration < iterations; ++iteration)
                {
                    Hmac<Sha256> next;
                    next.Reset(password, passwordLength);
                    next.Update(u, digestSize);
                    next.Final(u);
                    for (SizeType i = 0; i < digestSize; ++i)
                    {
                        t[i] = static_cast<Byte>(t[i] ^ u[i]);
                    }
                }

                SizeType toCopy = (outputLength - produced < digestSize) ? (outputLength - produced) : digestSize;
                std::memcpy(output + produced, t, toCopy);
                produced += toCopy;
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
        [[nodiscard]] static Collections::List<Byte> Derive(const void* password, SizeType passwordLength,
                                                            const void* salt, SizeType saltLength,
                                                            UInt32 iterations, SizeType outputLength)
        {
            Collections::List<Byte> result;
            result.Resize(outputLength);
            Derive(password, passwordLength, salt, saltLength, iterations, result.Data(), outputLength);
            return result;
        }
    };

}  // namespace ASL::Cryptography
