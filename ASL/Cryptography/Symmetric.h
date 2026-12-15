#pragma once

// ============================================================================
//  ASL/Cryptography/Symmetric.h
//  对称加密
//
//    * Aes（128 / 192 / 256）—— 分组密码，提供 ECB / CBC / CTR 三种模式
//        实现要点：S 盒与逆 S 盒为静态表；MixColumns 用 xtime 的 GF(2^8) 乘法展开；
//        若运行期探测到 AES-NI（见 Core/CpuFeatures.h），自动走单指令一轮的
//        硬件路径，实测吞吐提升一个数量级以上，两条路径输出完全一致。
//    * AesGcm —— AES-GCM（CTR 加密 + GHASH 认证），一次输出密文与 16 字节标签
//    * ChaCha20 —— 流式密码，无需硬件 AES 指令时性能更好
//    * Des / TripleDes —— 遗留分组密码（8 字节分组），CBC + PKCS#7
//        只为兼容老报文与 .NET 的 DES/TripleDES 类；密钥太短，不要用于新系统。
//
//  安全提示：ECB 模式不提供语义安全，仅用于兼容；新系统请用 GCM 或 CTR+HMAC。
//  DES（56 位有效密钥）今天几小时就能爆破，TripleDes 也已不推荐——
//  提供它们纯粹是为了让旧的 .NET 代码能迁移过来。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/CpuFeatures.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Memory/Memory.h"

#include <cstring>

// ----------------------------------------------------------------------------
//  AES-NI 可用性
//
//  三条约束决定了下面的写法：
//    1. 只有 x86 才有这套指令；
//    2. 库以基线指令集编译，因此加速函数带 target("aes") 属性，
//       只在函数体内启用该指令集，运行期再由 CpuFeatures 决定是否调用；
//    3. 同一份源码要同时适配 cl.exe 与 clang：
//       cl.exe 的 <wmmintrin.h> 只声明符号（由编译器特殊识别），
//       clang 则必须走 __builtin_ia32_* 内建，
//       否则用 clang 编译时会变成"未定义的外部符号"。
// ----------------------------------------------------------------------------
#if (defined(_M_X64) || defined(_M_IX86) || defined(__x86_64__) || defined(__i386__)) && \
    (defined(_MSC_VER) || defined(__clang__) || defined(__GNUC__))
    #define ASL_AESNI_COMPILED 1
    #include <emmintrin.h>
    #if !defined(__clang__)
        #include <wmmintrin.h>
    #endif
#else
    #define ASL_AESNI_COMPILED 0
#endif

#if ASL_AESNI_COMPILED && (defined(__clang__) || defined(__GNUC__))
    #define ASL_TARGET_AESNI __attribute__((target("aes,sse4.1")))
#else
    #define ASL_TARGET_AESNI
#endif

namespace ASL::Cryptography
{
    // ========================================================================
    //  AES
    // ========================================================================
    /// <summary>类型 <c>Aes</c>：职责与用法见下列公开成员。</summary>
    class Aes
    {
    public:
        /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BlockSize = 16;

    private:
        Byte roundKeys[240];     // 最多 14 轮 + 1，共 15 × 16 字节
        /// <summary>保存 <c>roundCount</c> 的状态；类型与取值范围见声明。</summary>
        int roundCount;
        /// <summary>保存 <c>keyLength</c> 的状态；类型与取值范围见声明。</summary>
        SizeType keyLength;

        /// <summary>提供 <c>SBox</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const Byte* SBox() noexcept
        {
            static const Byte box[256] = {
                0x63,0x7C,0x77,0x7B,0xF2,0x6B,0x6F,0xC5,0x30,0x01,0x67,0x2B,0xFE,0xD7,0xAB,0x76,
                0xCA,0x82,0xC9,0x7D,0xFA,0x59,0x47,0xF0,0xAD,0xD4,0xA2,0xAF,0x9C,0xA4,0x72,0xC0,
                0xB7,0xFD,0x93,0x26,0x36,0x3F,0xF7,0xCC,0x34,0xA5,0xE5,0xF1,0x71,0xD8,0x31,0x15,
                0x04,0xC7,0x23,0xC3,0x18,0x96,0x05,0x9A,0x07,0x12,0x80,0xE2,0xEB,0x27,0xB2,0x75,
                0x09,0x83,0x2C,0x1A,0x1B,0x6E,0x5A,0xA0,0x52,0x3B,0xD6,0xB3,0x29,0xE3,0x2F,0x84,
                0x53,0xD1,0x00,0xED,0x20,0xFC,0xB1,0x5B,0x6A,0xCB,0xBE,0x39,0x4A,0x4C,0x58,0xCF,
                0xD0,0xEF,0xAA,0xFB,0x43,0x4D,0x33,0x85,0x45,0xF9,0x02,0x7F,0x50,0x3C,0x9F,0xA8,
                0x51,0xA3,0x40,0x8F,0x92,0x9D,0x38,0xF5,0xBC,0xB6,0xDA,0x21,0x10,0xFF,0xF3,0xD2,
                0xCD,0x0C,0x13,0xEC,0x5F,0x97,0x44,0x17,0xC4,0xA7,0x7E,0x3D,0x64,0x5D,0x19,0x73,
                0x60,0x81,0x4F,0xDC,0x22,0x2A,0x90,0x88,0x46,0xEE,0xB8,0x14,0xDE,0x5E,0x0B,0xDB,
                0xE0,0x32,0x3A,0x0A,0x49,0x06,0x24,0x5C,0xC2,0xD3,0xAC,0x62,0x91,0x95,0xE4,0x79,
                0xE7,0xC8,0x37,0x6D,0x8D,0xD5,0x4E,0xA9,0x6C,0x56,0xF4,0xEA,0x65,0x7A,0xAE,0x08,
                0xBA,0x78,0x25,0x2E,0x1C,0xA6,0xB4,0xC6,0xE8,0xDD,0x74,0x1F,0x4B,0xBD,0x8B,0x8A,
                0x70,0x3E,0xB5,0x66,0x48,0x03,0xF6,0x0E,0x61,0x35,0x57,0xB9,0x86,0xC1,0x1D,0x9E,
                0xE1,0xF8,0x98,0x11,0x69,0xD9,0x8E,0x94,0x9B,0x1E,0x87,0xE9,0xCE,0x55,0x28,0xDF,
                0x8C,0xA1,0x89,0x0D,0xBF,0xE6,0x42,0x68,0x41,0x99,0x2D,0x0F,0xB0,0x54,0xBB,0x16
            };
            return box;
        }

        /// <summary>提供 <c>InverseSBox</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const Byte* InverseSBox() noexcept
        {
            static const Byte box[256] = {
                0x52,0x09,0x6A,0xD5,0x30,0x36,0xA5,0x38,0xBF,0x40,0xA3,0x9E,0x81,0xF3,0xD7,0xFB,
                0x7C,0xE3,0x39,0x82,0x9B,0x2F,0xFF,0x87,0x34,0x8E,0x43,0x44,0xC4,0xDE,0xE9,0xCB,
                0x54,0x7B,0x94,0x32,0xA6,0xC2,0x23,0x3D,0xEE,0x4C,0x95,0x0B,0x42,0xFA,0xC3,0x4E,
                0x08,0x2E,0xA1,0x66,0x28,0xD9,0x24,0xB2,0x76,0x5B,0xA2,0x49,0x6D,0x8B,0xD1,0x25,
                0x72,0xF8,0xF6,0x64,0x86,0x68,0x98,0x16,0xD4,0xA4,0x5C,0xCC,0x5D,0x65,0xB6,0x92,
                0x6C,0x70,0x48,0x50,0xFD,0xED,0xB9,0xDA,0x5E,0x15,0x46,0x57,0xA7,0x8D,0x9D,0x84,
                0x90,0xD8,0xAB,0x00,0x8C,0xBC,0xD3,0x0A,0xF7,0xE4,0x58,0x05,0xB8,0xB3,0x45,0x06,
                0xD0,0x2C,0x1E,0x8F,0xCA,0x3F,0x0F,0x02,0xC1,0xAF,0xBD,0x03,0x01,0x13,0x8A,0x6B,
                0x3A,0x91,0x11,0x41,0x4F,0x67,0xDC,0xEA,0x97,0xF2,0xCF,0xCE,0xF0,0xB4,0xE6,0x73,
                0x96,0xAC,0x74,0x22,0xE7,0xAD,0x35,0x85,0xE2,0xF9,0x37,0xE8,0x1C,0x75,0xDF,0x6E,
                0x47,0xF1,0x1A,0x71,0x1D,0x29,0xC5,0x89,0x6F,0xB7,0x62,0x0E,0xAA,0x18,0xBE,0x1B,
                0xFC,0x56,0x3E,0x4B,0xC6,0xD2,0x79,0x20,0x9A,0xDB,0xC0,0xFE,0x78,0xCD,0x5A,0xF4,
                0x1F,0xDD,0xA8,0x33,0x88,0x07,0xC7,0x31,0xB1,0x12,0x10,0x59,0x27,0x80,0xEC,0x5F,
                0x60,0x51,0x7F,0xA9,0x19,0xB5,0x4A,0x0D,0x2D,0xE5,0x7A,0x9F,0x93,0xC9,0x9C,0xEF,
                0xA0,0xE0,0x3B,0x4D,0xAE,0x2A,0xF5,0xB0,0xC8,0xEB,0xBB,0x3C,0x83,0x53,0x99,0x61,
                0x17,0x2B,0x04,0x7E,0xBA,0x77,0xD6,0x26,0xE1,0x69,0x14,0x63,0x55,0x21,0x0C,0x7D
            };
            return box;
        }

        /// <summary>提供 <c>XTime</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Byte XTime(Byte value) noexcept
        {
            return static_cast<Byte>((value << 1) ^ (((value >> 7) & 1) * 0x1B));
        }

        static void AddRoundKey(Byte state[16], const Byte* key) noexcept
        {
            for (int i = 0; i < 16; ++i)
            {
                state[i] = static_cast<Byte>(state[i] ^ key[i]);
            }
        }

        static void SubBytes(Byte state[16]) noexcept
        {
            const Byte* box = SBox();
            for (int i = 0; i < 16; ++i)
            {
                state[i] = box[state[i]];
            }
        }

        static void InverseSubBytes(Byte state[16]) noexcept
        {
            const Byte* box = InverseSBox();
            for (int i = 0; i < 16; ++i)
            {
                state[i] = box[state[i]];
            }
        }

        // 状态按列优先存放：state[r + 4c]
        static void ShiftRows(Byte state[16]) noexcept
        {
            Byte temp;
            // 第 1 行左移 1
            temp = state[1]; state[1] = state[5]; state[5] = state[9]; state[9] = state[13]; state[13] = temp;
            // 第 2 行左移 2
            temp = state[2]; state[2] = state[10]; state[10] = temp;
            temp = state[6]; state[6] = state[14]; state[14] = temp;
            // 第 3 行左移 3（等价于右移 1）
            temp = state[15]; state[15] = state[11]; state[11] = state[7]; state[7] = state[3]; state[3] = temp;
        }

        static void InverseShiftRows(Byte state[16]) noexcept
        {
            Byte temp;
            temp = state[13]; state[13] = state[9]; state[9] = state[5]; state[5] = state[1]; state[1] = temp;
            temp = state[2]; state[2] = state[10]; state[10] = temp;
            temp = state[6]; state[6] = state[14]; state[14] = temp;
            temp = state[3]; state[3] = state[7]; state[7] = state[11]; state[11] = state[15]; state[15] = temp;
        }

        static void MixColumns(Byte state[16]) noexcept
        {
            for (int column = 0; column < 4; ++column)
            {
                Byte a0 = state[column * 4];
                Byte a1 = state[column * 4 + 1];
                Byte a2 = state[column * 4 + 2];
                Byte a3 = state[column * 4 + 3];
                Byte sum = static_cast<Byte>(a0 ^ a1 ^ a2 ^ a3);

                state[column * 4] = static_cast<Byte>(sum ^ a0 ^ XTime(static_cast<Byte>(a0 ^ a1)));
                state[column * 4 + 1] = static_cast<Byte>(sum ^ a1 ^ XTime(static_cast<Byte>(a1 ^ a2)));
                state[column * 4 + 2] = static_cast<Byte>(sum ^ a2 ^ XTime(static_cast<Byte>(a2 ^ a3)));
                state[column * 4 + 3] = static_cast<Byte>(sum ^ a3 ^ XTime(static_cast<Byte>(a3 ^ a0)));
            }
        }

        /// <summary>
        /// GF(2^8) 乘法表：0x09 / 0x0b / 0x0d / 0x0e 各一张，首次使用时生成。
        /// 逆列混合要乘这四个常量，查表比逐位移位快得多。
        /// </summary>
        /// <param name="variant">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const Byte* InverseMixTable(SizeType variant) noexcept
        {
            static Byte tables[4][256];
            static bool initialized = false;
            if (!initialized)
            {
                const Byte factors[4] = { 0x09, 0x0B, 0x0D, 0x0E };
                for (SizeType tableIndex = 0; tableIndex < 4; ++tableIndex)
                {
                    Byte factor = factors[tableIndex];
                    for (int value = 0; value < 256; ++value)
                    {
                        Byte a = static_cast<Byte>(value);
                        Byte b = factor;
                        Byte product = 0;
                        for (int bit = 0; bit < 8; ++bit)
                        {
                            if ((b & 1) != 0)
                            {
                                product ^= a;
                            }
                            a = XTime(a);
                            b = static_cast<Byte>(b >> 1);
                        }
                        tables[tableIndex][value] = product;
                    }
                }
                initialized = true;
            }
            return tables[variant];
        }

        /// <summary>
        /// 逆列混合：乘以矩阵
        ///   [0e 0b 0d 09]
        ///   [09 0e 0b 0d]
        ///   [0d 09 0e 0b]
        ///   [0b 0d 09 0e]
        /// </summary>
        static void InverseMixColumns(Byte state[16]) noexcept
        {
            const Byte* table9 = InverseMixTable(0);
            const Byte* table11 = InverseMixTable(1);
            const Byte* table13 = InverseMixTable(2);
            const Byte* table14 = InverseMixTable(3);

            for (int column = 0; column < 4; ++column)
            {
                Byte a0 = state[column * 4];
                Byte a1 = state[column * 4 + 1];
                Byte a2 = state[column * 4 + 2];
                Byte a3 = state[column * 4 + 3];

                state[column * 4] = static_cast<Byte>(table14[a0] ^ table11[a1] ^ table13[a2] ^ table9[a3]);
                state[column * 4 + 1] = static_cast<Byte>(table9[a0] ^ table14[a1] ^ table11[a2] ^ table13[a3]);
                state[column * 4 + 2] = static_cast<Byte>(table13[a0] ^ table9[a1] ^ table14[a2] ^ table11[a3]);
                state[column * 4 + 3] = static_cast<Byte>(table11[a0] ^ table13[a1] ^ table9[a2] ^ table14[a3]);
            }
        }

    public:
        /// <summary>密钥长度必须为 16 / 24 / 32 字节</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="keyBytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Aes(const void* key, SizeType keyBytes)
            : roundCount(0)
            , keyLength(keyBytes)
        {
            SetKey(key, keyBytes);
        }

        /// <summary>设置 <c>SetKey</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="keyBytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetKey(const void* key, SizeType keyBytes)
        {
            const Byte* keyBytesPointer = static_cast<const Byte*>(key);

            int keyWords;
            if (keyBytes == 16) { keyWords = 4; roundCount = 10; }
            else if (keyBytes == 24) { keyWords = 6; roundCount = 12; }
            else if (keyBytes == 32) { keyWords = 8; roundCount = 14; }
            else { keyWords = 4; roundCount = 10; }

            keyLength = keyBytes;

            // 密钥扩展
            SizeType totalWords = static_cast<SizeType>(4 * (roundCount + 1));
            std::memcpy(roundKeys, keyBytesPointer, keyBytes);

            Byte rcon = 0x01;
            for (SizeType i = static_cast<SizeType>(keyWords); i < totalWords; ++i)
            {
                Byte temporary[4];
                temporary[0] = roundKeys[(i - 1) * 4];
                temporary[1] = roundKeys[(i - 1) * 4 + 1];
                temporary[2] = roundKeys[(i - 1) * 4 + 2];
                temporary[3] = roundKeys[(i - 1) * 4 + 3];

                if (i % keyWords == 0)
                {
                    // RotWord + SubWord + Rcon
                    Byte rotated = temporary[0];
                    temporary[0] = static_cast<Byte>(SBox()[temporary[1]] ^ rcon);
                    temporary[1] = SBox()[temporary[2]];
                    temporary[2] = SBox()[temporary[3]];
                    temporary[3] = SBox()[rotated];
                    rcon = XTime(rcon);
                }
                else if (keyWords > 6 && i % keyWords == 4)
                {
                    temporary[0] = SBox()[temporary[0]];
                    temporary[1] = SBox()[temporary[1]];
                    temporary[2] = SBox()[temporary[2]];
                    temporary[3] = SBox()[temporary[3]];
                }

                SizeType base = (i - keyWords) * 4;
                roundKeys[i * 4] = static_cast<Byte>(roundKeys[base] ^ temporary[0]);
                roundKeys[i * 4 + 1] = static_cast<Byte>(roundKeys[base + 1] ^ temporary[1]);
                roundKeys[i * 4 + 2] = static_cast<Byte>(roundKeys[base + 2] ^ temporary[2]);
                roundKeys[i * 4 + 3] = static_cast<Byte>(roundKeys[base + 3] ^ temporary[3]);
            }
        }

#if ASL_AESNI_COMPILED
        // --------------------------------------------------------------------
        //  指令封装：clang 走内建，MSVC 走 intrinsic
        //
        //  MSVC 的 __m128i 是一个 union，而 clang 的内建要求"向量类型"，
        //  两者不能互换，所以这里按编译器选择载体类型；字节布局都是 16 字节，
        //  用 memcpy 进出不会有任何精度或对齐问题。
        // --------------------------------------------------------------------
#if defined(__clang__)
        /// <summary>别名 <c>Vector128</c>：等价于声明中的目标类型。</summary>
        using Vector128 = long long __attribute__((vector_size(16)));
#else
        /// <summary>别名 <c>Vector128</c>：等价于声明中的目标类型。</summary>
        using Vector128 = __m128i;
#endif

        ASL_TARGET_AESNI
        /// <summary>执行 <c>LoadBlock</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Vector128 LoadBlock(const Byte* source) noexcept
        {
            Vector128 value;
            std::memcpy(&value, source, 16);
            return value;
        }

        ASL_TARGET_AESNI
        /// <summary>提供 <c>StoreBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void StoreBlock(Byte* destination, Vector128 value) noexcept
        {
            std::memcpy(destination, &value, 16);
        }

        ASL_TARGET_AESNI
        /// <summary>提供 <c>XorBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Vector128 XorBlock(Vector128 left, Vector128 right) noexcept
        {
#if defined(__clang__)
            return left ^ right;        // 向量类型支持按位异或
#else
            return _mm_xor_si128(left, right);
#endif
        }

        ASL_TARGET_AESNI
        /// <summary>提供 <c>AesRound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="state">其类型与用途由方法签名决定。</param>
        /// <param name="roundKey">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Vector128 AesRound(Vector128 state, Vector128 roundKey) noexcept
        {
#if defined(__clang__)
            return __builtin_ia32_aesenc128(state, roundKey);
#else
            return _mm_aesenc_si128(state, roundKey);
#endif
        }

        ASL_TARGET_AESNI
        /// <summary>提供 <c>AesLastRound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="state">其类型与用途由方法签名决定。</param>
        /// <param name="roundKey">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Vector128 AesLastRound(Vector128 state, Vector128 roundKey) noexcept
        {
#if defined(__clang__)
            return __builtin_ia32_aesenclast128(state, roundKey);
#else
            return _mm_aesenclast_si128(state, roundKey);
#endif
        }

        ASL_TARGET_AESNI
        /// <summary>提供 <c>AesInverseRound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="state">其类型与用途由方法签名决定。</param>
        /// <param name="roundKey">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Vector128 AesInverseRound(Vector128 state, Vector128 roundKey) noexcept
        {
#if defined(__clang__)
            return __builtin_ia32_aesdec128(state, roundKey);
#else
            return _mm_aesdec_si128(state, roundKey);
#endif
        }

        ASL_TARGET_AESNI
        /// <summary>提供 <c>AesInverseLastRound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="state">其类型与用途由方法签名决定。</param>
        /// <param name="roundKey">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Vector128 AesInverseLastRound(Vector128 state, Vector128 roundKey) noexcept
        {
#if defined(__clang__)
            return __builtin_ia32_aesdeclast128(state, roundKey);
#else
            return _mm_aesdeclast_si128(state, roundKey);
#endif
        }

        ASL_TARGET_AESNI
        /// <summary>提供 <c>InverseMixColumns</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="roundKey">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Vector128 InverseMixColumns(Vector128 roundKey) noexcept
        {
#if defined(__clang__)
            return __builtin_ia32_aesimc128(roundKey);
#else
            return _mm_aesimc_si128(roundKey);
#endif
        }

        /// <summary>取第 round 轮的 128 位轮密钥</summary>
        ASL_TARGET_AESNI
        /// <summary>执行 <c>LoadRoundKey</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="round">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Vector128 LoadRoundKey(int round) const noexcept
        {
            return LoadBlock(roundKeys + round * 16);
        }

        /// <summary>
        /// AES-NI 加密：一轮一条指令。
        ///
        /// 轮密钥在内存里就是标准字节序的状态布局，直接 load 进 XMM 即可，
        /// 不需要做行列重排。
        /// </summary>
        ASL_TARGET_AESNI
        void EncryptBlockHardware(const Byte input[16], Byte output[16]) const noexcept
        {
            Vector128 block = LoadBlock(input);
            block = XorBlock(block, LoadRoundKey(0));

            for (int round = 1; round < roundCount; ++round)
            {
                block = AesRound(block, LoadRoundKey(round));
            }
            block = AesLastRound(block, LoadRoundKey(roundCount));

            StoreBlock(output, block);
        }

        /// <summary>
        /// AES-NI 解密：使用等价逆密码（Equivalent Inverse Cipher）。
        /// 中间轮密钥要先过一遍 InvMixColumns（aesimc），最后一轮用原始密钥。
        /// </summary>
        ASL_TARGET_AESNI
        void DecryptBlockHardware(const Byte input[16], Byte output[16]) const noexcept
        {
            Vector128 block = LoadBlock(input);
            block = XorBlock(block, LoadRoundKey(roundCount));

            for (int round = roundCount - 1; round > 0; --round)
            {
                block = AesInverseRound(block, InverseMixColumns(LoadRoundKey(round)));
            }
            block = AesInverseLastRound(block, LoadRoundKey(0));

            StoreBlock(output, block);
        }
#endif

        /// <summary>加密单个 16 字节块（列优先输入）</summary>
        void EncryptBlock(const Byte input[16], Byte output[16]) const noexcept
        {
#if ASL_AESNI_COMPILED
            if (CpuFeatures::HasAesNi())
            {
                EncryptBlockHardware(input, output);
                return;
            }
#endif
            Byte state[16];
            std::memcpy(state, input, 16);

            AddRoundKey(state, roundKeys);

            for (int round = 1; round < roundCount; ++round)
            {
                SubBytes(state);
                ShiftRows(state);
                MixColumns(state);
                AddRoundKey(state, roundKeys + (round * 16));
            }

            SubBytes(state);
            ShiftRows(state);
            AddRoundKey(state, roundKeys + (roundCount * 16));

            std::memcpy(output, state, 16);
        }

        /// <summary>解密单个 16 字节块</summary>
        void DecryptBlock(const Byte input[16], Byte output[16]) const noexcept
        {
#if ASL_AESNI_COMPILED
            if (CpuFeatures::HasAesNi())
            {
                DecryptBlockHardware(input, output);
                return;
            }
#endif
            Byte state[16];
            std::memcpy(state, input, 16);

            AddRoundKey(state, roundKeys + (roundCount * 16));

            for (int round = roundCount - 1; round > 0; --round)
            {
                InverseShiftRows(state);
                InverseSubBytes(state);
                AddRoundKey(state, roundKeys + (round * 16));
                InverseMixColumns(state);
            }

            InverseShiftRows(state);
            InverseSubBytes(state);
            AddRoundKey(state, roundKeys);

            std::memcpy(output, state, 16);
        }

        /// <summary>提供 <c>KeyLength</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType KeyLength() const noexcept
        {
            return keyLength;
        }

        // --------------------------------------------------------------------
        // 模式：ECB / CBC / CTR
        // --------------------------------------------------------------------

        /// <summary>PKCS#7 填充：总补齐到 16 的整数倍（即使已经是整数倍也补满一整块）</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> PadPkcs7(const void* input, SizeType length)
        {
            SizeType paddedLength = ((length / BlockSize) + 1) * BlockSize;
            Collections::List<Byte> padded;
            padded.Resize(paddedLength);
            if (length != 0)
            {
                std::memcpy(padded.Data(), input, length);
            }
            Byte padValue = static_cast<Byte>(paddedLength - length);
            std::memset(padded.Data() + length, padValue, padValue);
            return padded;
        }

        /// <summary>去掉 PKCS#7 填充；填充非法时返回 false（长度保持原样）</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool UnpadPkcs7(Collections::List<Byte>& buffer)
        {
            if (buffer.Count() == 0 || (buffer.Count() % BlockSize) != 0)
            {
                return false;
            }
            Byte padValue = buffer.Back();
            if (padValue == 0 || padValue > BlockSize || padValue > buffer.Count())
            {
                return false;
            }
            for (SizeType i = 0; i < padValue; ++i)
            {
                if (buffer[buffer.Count() - 1 - i] != padValue)
                {
                    return false;
                }
            }
            buffer.Resize(buffer.Count() - padValue);
            return true;
        }

        /// <summary>ECB 加密（自动做 PKCS#7 填充）</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> EncryptEcb(const void* input, SizeType length) const
        {
            Collections::List<Byte> output = PadPkcs7(input, length);
            for (SizeType offset = 0; offset + BlockSize <= output.Count(); offset += BlockSize)
            {
                EncryptBlock(output.Data() + offset, output.Data() + offset);
            }
            return output;
        }

        /// <summary>ECB 解密（自动去掉 PKCS#7 填充）</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> DecryptEcb(const void* input, SizeType length) const
        {
            Collections::List<Byte> output;
            output.Resize(length);
            const Byte* in = static_cast<const Byte*>(input);
            for (SizeType offset = 0; offset + BlockSize <= length; offset += BlockSize)
            {
                DecryptBlock(in + offset, output.Data() + offset);
            }
            if (!UnpadPkcs7(output))
            {
                output.Clear();   // 填充非法：返回空，调用方可据此判定密钥错误
            }
            return output;
        }

        /// <summary>CBC 加密（自动做 PKCS#7 填充；iv 为 16 字节）</summary>
        [[nodiscard]] Collections::List<Byte> EncryptCbc(const void* input, SizeType length, const Byte iv[16]) const
        {
            Collections::List<Byte> output = PadPkcs7(input, length);

            Byte chain[16];
            std::memcpy(chain, iv, BlockSize);

            for (SizeType offset = 0; offset + BlockSize <= output.Count(); offset += BlockSize)
            {
                for (SizeType i = 0; i < BlockSize; ++i)
                {
                    output[offset + i] = static_cast<Byte>(output[offset + i] ^ chain[i]);
                }
                EncryptBlock(output.Data() + offset, output.Data() + offset);
                std::memcpy(chain, output.Data() + offset, BlockSize);
            }
            return output;
        }

        /// <summary>CBC 解密（自动去掉 PKCS#7 填充）</summary>
        [[nodiscard]] Collections::List<Byte> DecryptCbc(const void* input, SizeType length, const Byte iv[16]) const
        {
            Collections::List<Byte> output;
            output.Resize(length);
            const Byte* in = static_cast<const Byte*>(input);

            Byte chain[16];
            std::memcpy(chain, iv, BlockSize);

            for (SizeType offset = 0; offset + BlockSize <= length; offset += BlockSize)
            {
                Byte block[BlockSize];
                DecryptBlock(in + offset, block);
                for (SizeType i = 0; i < BlockSize; ++i)
                {
                    output[offset + i] = static_cast<Byte>(block[i] ^ chain[i]);
                }
                std::memcpy(chain, in + offset, BlockSize);
            }
            if (!UnpadPkcs7(output))
            {
                output.Clear();
            }
            return output;
        }
        /// <summary>CTR 模式：流模式，长度任意；nonce 前 12 字节 + 4 字节计数器（大端）</summary>
        [[nodiscard]] Collections::List<Byte> EncryptCtr(const void* input, SizeType length,
                                                         const Byte nonce[12], UInt32 counter = 0) const
        {
            Collections::List<Byte> output;
            output.Resize(length);
            const Byte* in = static_cast<const Byte*>(input);

            Byte counterBlock[16];
            std::memcpy(counterBlock, nonce, 12);

            for (SizeType offset = 0; offset < length; offset += 16)
            {
                counterBlock[12] = static_cast<Byte>((counter >> 24) & 0xFF);
                counterBlock[13] = static_cast<Byte>((counter >> 16) & 0xFF);
                counterBlock[14] = static_cast<Byte>((counter >> 8) & 0xFF);
                counterBlock[15] = static_cast<Byte>(counter & 0xFF);

                Byte keystream[16];
                EncryptBlock(counterBlock, keystream);

                SizeType chunk = ((length - offset) < 16) ? (length - offset) : 16;
                for (SizeType i = 0; i < chunk; ++i)
                {
                    output.Data()[offset + i] = static_cast<Byte>(in[offset + i] ^ keystream[i]);
                }
                ++counter;
            }
            return output;
        }

        /// <summary>CTR 是对称运算，解密与加密同</summary>
        [[nodiscard]] Collections::List<Byte> DecryptCtr(const void* input, SizeType length,
                                                         const Byte nonce[12], UInt32 counter = 0) const
        {
            return EncryptCtr(input, length, nonce, counter);
        }
    };

    // ========================================================================
    //  AES-GCM：CTR 加密 + GHASH 认证
    // ========================================================================
    /// <summary>类型 <c>AesGcm</c>：职责与用法见下列公开成员。</summary>
    class AesGcm
    {
    public:
        /// <summary>保存 <c>TagSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType TagSize = 16;
        /// <summary>保存 <c>IvSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType IvSize = 12;

    private:
        /// <summary>保存 <c>cipher</c> 的状态；类型与取值范围见声明。</summary>
        Aes cipher;
        Byte hashKey[16];

        /// <summary>GF(2^128) 乘法（按位，从最高位开始；GCM 的多项式为 x^128+x^7+x^2+x+1）</summary>
        static void GfMultiply(const Byte x[16], const Byte y[16], Byte output[16]) noexcept
        {
            Byte z[16];
            Byte v[16];
            std::memset(z, 0, 16);
            std::memcpy(v, y, 16);

            for (int i = 0; i < 128; ++i)
            {
                int byteIndex = i >> 3;
                int bitIndex = 7 - (i & 7);
                if (((x[byteIndex] >> bitIndex) & 1) != 0)
                {
                    for (int j = 0; j < 16; ++j)
                    {
                        z[j] = static_cast<Byte>(z[j] ^ v[j]);
                    }
                }

                // v >>= 1，若移出位为 1 则异或 0xE1 << 120
                bool lowestBit = (v[15] & 1) != 0;
                for (int j = 15; j > 0; --j)
                {
                    v[j] = static_cast<Byte>((v[j] >> 1) | ((v[j - 1] & 1) << 7));
                }
                v[0] = static_cast<Byte>(v[0] >> 1);
                if (lowestBit)
                {
                    v[0] = static_cast<Byte>(v[0] ^ 0xE1);
                }
            }
            std::memcpy(output, z, 16);
        }

        void GhashUpdate(Byte state[16], const Byte block[16]) const noexcept
        {
            Byte temp[16];
            for (int i = 0; i < 16; ++i)
            {
                temp[i] = static_cast<Byte>(state[i] ^ block[i]);
            }
            GfMultiply(temp, hashKey, state);
        }

        /// <summary>GHASH 一段数据（不足 16 字节的尾部补零）</summary>
        void GhashData(Byte state[16], const void* data, SizeType length) const noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            SizeType offset = 0;
            for (; offset + 16 <= length; offset += 16)
            {
                GhashUpdate(state, bytes + offset);
            }
            if (offset < length)
            {
                Byte block[16];
                std::memset(block, 0, 16);
                std::memcpy(block, bytes + offset, length - offset);
                GhashUpdate(state, block);
            }
        }

        /// <summary>
        /// 标签 = MSB128(GHASH(AAD || C || len)) ⊕ AES_K(J0)
        /// 加密与解密都是"对密文算标签"，因此独立成一个函数复用。
        /// </summary>
        void ComputeTag(const Byte* ciphertext, SizeType length, const Byte iv[12],
                        const void* aad, SizeType aadLength, Byte tag[16]) const noexcept
        {
            Byte j0[16];
            std::memcpy(j0, iv, 12);
            j0[12] = 0; j0[13] = 0; j0[14] = 0; j0[15] = 1;

            Byte state[16];
            std::memset(state, 0, 16);

            if (aad != nullptr && aadLength != 0)
            {
                GhashData(state, aad, aadLength);
            }
            if (ciphertext != nullptr && length != 0)
            {
                GhashData(state, ciphertext, length);
            }

            Byte lengthBlock[16];
            std::memset(lengthBlock, 0, 16);
            UInt64 aadBits = static_cast<UInt64>(aadLength) * 8;
            UInt64 dataBits = static_cast<UInt64>(length) * 8;
            for (int i = 0; i < 8; ++i)
            {
                lengthBlock[i] = static_cast<Byte>((aadBits >> ((7 - i) * 8)) & 0xFF);
                lengthBlock[8 + i] = static_cast<Byte>((dataBits >> ((7 - i) * 8)) & 0xFF);
            }
            GhashUpdate(state, lengthBlock);

            Byte encryptedJ0[16];
            cipher.EncryptBlock(j0, encryptedJ0);
            for (int i = 0; i < 16; ++i)
            {
                tag[i] = static_cast<Byte>(state[i] ^ encryptedJ0[i]);
            }
        }

    public:
        /// <summary>提供 <c>AesGcm</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="keyBytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit AesGcm(const void* key, SizeType keyBytes)
            : cipher(key, keyBytes)
        {
            // H = AES_K(0^128)
            Byte zero[16];
            std::memset(zero, 0, 16);
            cipher.EncryptBlock(zero, hashKey);
        }

        /// <summary>加密并生成标签；aad 可为 nullptr</summary>
        void Encrypt(const void* plaintext, SizeType length,
                     const Byte iv[12], const void* aad, SizeType aadLength,
                     Byte* ciphertext, Byte tag[16]) const
        {
            const Byte* in = static_cast<const Byte*>(plaintext);

            // CTR 从 J0+1 开始：J0 末 32 位为 1，因此计数从 2 开始
            Byte counter[12];
            std::memcpy(counter, iv, 12);

            Collections::List<Byte> encrypted = cipher.EncryptCtr(in, length, counter, 2);
            if (length != 0)
            {
                std::memcpy(ciphertext, encrypted.Data(), length);
            }

            ComputeTag(ciphertext, length, iv, aad, aadLength, tag);
        }

        /// <summary>校验并解密；标签不匹配返回 false，且不写出任何明文</summary>
        [[nodiscard]] bool Decrypt(const void* ciphertext, SizeType length,
                                   const Byte iv[12], const void* aad, SizeType aadLength,
                                   const Byte tag[16], Byte* plaintext) const
        {
            Byte computed[16];
            ComputeTag(static_cast<const Byte*>(ciphertext), length, iv, aad, aadLength, computed);

            // 常量时间比较：避免通过耗时差异泄漏标签信息
            Byte difference = 0;
            for (int i = 0; i < 16; ++i)
            {
                difference = static_cast<Byte>(difference | (computed[i] ^ tag[i]));
            }
            if (difference != 0)
            {
                return false;
            }

            Byte counter[12];
            std::memcpy(counter, iv, 12);
            Collections::List<Byte> decrypted = cipher.DecryptCtr(ciphertext, length, counter, 2);
            if (length != 0)
            {
                std::memcpy(plaintext, decrypted.Data(), length);
            }
            return true;
        }
    };

    // ========================================================================
    //  ChaCha20（RFC 8439）
    // ========================================================================
    /// <summary>类型 <c>ChaCha20</c>：职责与用法见下列公开成员。</summary>
    class ChaCha20
    {
    private:
        UInt32 state[16];

        /// <summary>提供 <c>RotateLeft</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 RotateLeft(UInt32 value, int bits) noexcept
        {
            return (value << bits) | (value >> (32 - bits));
        }

        /// <summary>提供 <c>QuarterRound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <param name="c">其类型与用途由方法签名决定。</param>
        /// <param name="d">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void QuarterRound(UInt32& a, UInt32& b, UInt32& c, UInt32& d) noexcept
        {
            a += b; d ^= a; d = RotateLeft(d, 16);
            c += d; b ^= c; b = RotateLeft(b, 12);
            a += b; d ^= a; d = RotateLeft(d, 8);
            c += d; b ^= c; b = RotateLeft(b, 7);
        }

        void GenerateBlock(UInt32 counter, Byte output[64]) const noexcept
        {
            // 每块的初始状态里，第 12 个字就是**该块**的 counter。
            // 末尾"加回初值"必须用这份按块构造的 initial，不能直接用
            // state[12]：state[12] 是构造时传入的**起始** counter，生成第
            // 2 块及以后时它已经和 counter 不相等，会让每个块的第 48~51
            // 字节偏掉（不符合 RFC 8439）。单块调用时两者相等，所以 RFC
            // 7539 §2.3.2 的向量看不出这个差别。
            UInt32 initial[16];
            std::memcpy(initial, state, sizeof(initial));
            initial[12] = counter;

            UInt32 working[16];
            std::memcpy(working, initial, sizeof(working));

            for (int round = 0; round < 10; ++round)
            {
                QuarterRound(working[0], working[4], working[8], working[12]);
                QuarterRound(working[1], working[5], working[9], working[13]);
                QuarterRound(working[2], working[6], working[10], working[14]);
                QuarterRound(working[3], working[7], working[11], working[15]);
                QuarterRound(working[0], working[5], working[10], working[15]);
                QuarterRound(working[1], working[6], working[11], working[12]);
                QuarterRound(working[2], working[7], working[8], working[13]);
                QuarterRound(working[3], working[4], working[9], working[14]);
            }

            for (int i = 0; i < 16; ++i)
            {
                UInt32 value = working[i] + initial[i];
                output[i * 4] = static_cast<Byte>(value & 0xFF);
                output[i * 4 + 1] = static_cast<Byte>((value >> 8) & 0xFF);
                output[i * 4 + 2] = static_cast<Byte>((value >> 16) & 0xFF);
                output[i * 4 + 3] = static_cast<Byte>((value >> 24) & 0xFF);
            }
        }

    public:
        /// <summary>key 32 字节，nonce 12 字节，counter 为起始块计数</summary>
        ChaCha20(const Byte key[32], const Byte nonce[12], UInt32 counter = 0)
        {
            // 常量 "expand 32-byte k"
            state[0] = 0x61707865u;
            state[1] = 0x3320646Eu;
            state[2] = 0x79622D32u;
            state[3] = 0x6B206574u;

            for (int i = 0; i < 8; ++i)
            {
                state[4 + i] = static_cast<UInt32>(key[i * 4]) |
                               (static_cast<UInt32>(key[i * 4 + 1]) << 8) |
                               (static_cast<UInt32>(key[i * 4 + 2]) << 16) |
                               (static_cast<UInt32>(key[i * 4 + 3]) << 24);
            }

            state[12] = counter;
            for (int i = 0; i < 3; ++i)
            {
                state[13 + i] = static_cast<UInt32>(nonce[i * 4]) |
                                (static_cast<UInt32>(nonce[i * 4 + 1]) << 8) |
                                (static_cast<UInt32>(nonce[i * 4 + 2]) << 16) |
                                (static_cast<UInt32>(nonce[i * 4 + 3]) << 24);
            }
        }

        /// <summary>
        /// 生成指定块号的整块 keystream（流式调用方按块推进时用）。
        /// 不改动对象状态；blockCounter 由调用方维护，避免 nonce 重用。
        /// </summary>
        void GenerateKeystreamBlock(UInt32 counter, Byte output[64]) const noexcept
        {
            GenerateBlock(counter, output);
        }

        /// <summary>生成 keystream（长度任意）</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void GenerateKeystream(Byte* output, SizeType length) const noexcept
        {
            SizeType offset = 0;
            UInt32 counter = state[12];

            while (offset < length)
            {
                Byte block[64];
                GenerateBlock(counter, block);
                SizeType chunk = ((length - offset) < 64) ? (length - offset) : 64;
                std::memcpy(output + offset, block, chunk);
                offset += chunk;
                ++counter;
            }
        }

        /// <summary>加 / 解密（流式，长度任意）</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Process(const Byte* input, Byte* output, SizeType length) const noexcept
        {
            SizeType offset = 0;
            UInt32 counter = state[12];

            while (offset < length)
            {
                Byte block[64];
                GenerateBlock(counter, block);
                SizeType chunk = ((length - offset) < 64) ? (length - offset) : 64;
                for (SizeType i = 0; i < chunk; ++i)
                {
                    output[offset + i] = static_cast<Byte>(input[offset + i] ^ block[i]);
                }
                offset += chunk;
                ++counter;
            }
        }
    };


    // ========================================================================
    //  DES（FIPS 46-3）与 TripleDES（3DES-EDE，SP 800-67）
    //
    //  为什么补这一对“过时算法”
    //  -----------------------------------------------------------------------
    //  它们在现代协议里早该退休（56 位密钥一天能爆破），但现实里还在跑：
    //  老式金融报文、部分硬件设备、以及 .NET 自身仍保留 DES/TripleDES 类。
    //  作为“.NET 兼容库”，缺了这两个类会让一批遗留代码无法迁移。
    //
    //  实现要点
    //  -----------------------------------------------------------------------
    //  * 表驱动实现（IP / FP / E / P / PC1 / PC2 / 8 个 S 盒），与 FIPS 46-3 的
    //    编号一一对应，便于逐项对照；
    //  * CBC + PKCS#7 补齐，与 .NET 的 DES.Create() 默认模式一致；
    //  * 3DES 支持 24 字节三密钥与 16 字节双密钥（K1,K2,K1）两种写法。
    //
    //  验证
    //  -----------------------------------------------------------------------
    //  * 经典单块向量：key=133457799BBCDFF1, pt=0123456789ABCDEF
    //    -> ct=85E813540F0AB405；
    //  * 3DES(K,K,K) 必须与单 DES(K) 逐字节相同；
    //  * CBC 加解密往返 + 与 openssl 的交叉验证。
    // ========================================================================
    /// <summary>类型 <c>Des</c>：职责与用法见下列公开成员。</summary>
    class Des
    {
    public:
        /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BlockSize = 8;
        /// <summary>保存 <c>KeySize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType KeySize = 8;

    private:
        UInt64 subKeys[16] = {};

        // ---- 标准置换表（值为 1..n 的位号，1 表示最高位）----
        /// <summary>提供 <c>IpTable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const Byte* IpTable() noexcept
        {
            static const Byte table[64] = {
                58, 50, 42, 34, 26, 18, 10, 2, 60, 52, 44, 36, 28, 20, 12, 4,
                62, 54, 46, 38, 30, 22, 14, 6, 64, 56, 48, 40, 32, 24, 16, 8,
                57, 49, 41, 33, 25, 17, 9, 1, 59, 51, 43, 35, 27, 19, 11, 3,
                61, 53, 45, 37, 29, 21, 13, 5, 63, 55, 47, 39, 31, 23, 15, 7
            };
            return table;
        }

        /// <summary>提供 <c>FpTable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const Byte* FpTable() noexcept
        {
            static const Byte table[64] = {
                40, 8, 48, 16, 56, 24, 64, 32, 39, 7, 47, 15, 55, 23, 63, 31,
                38, 6, 46, 14, 54, 22, 62, 30, 37, 5, 45, 13, 53, 21, 61, 29,
                36, 4, 44, 12, 52, 20, 60, 28, 35, 3, 43, 11, 51, 19, 59, 27,
                34, 2, 42, 10, 50, 18, 58, 26, 33, 1, 41, 9, 49, 17, 57, 25
            };
            return table;
        }

        /// <summary>提供 <c>ExpansionTable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const Byte* ExpansionTable() noexcept
        {
            static const Byte table[48] = {
                32, 1, 2, 3, 4, 5, 4, 5, 6, 7, 8, 9, 8, 9, 10, 11, 12, 13,
                12, 13, 14, 15, 16, 17, 16, 17, 18, 19, 20, 21, 20, 21, 22, 23, 24, 25,
                24, 25, 26, 27, 28, 29, 28, 29, 30, 31, 32, 1
            };
            return table;
        }

        /// <summary>提供 <c>PTable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const Byte* PTable() noexcept
        {
            static const Byte table[32] = {
                16, 7, 20, 21, 29, 12, 28, 17, 1, 15, 23, 26, 5, 18, 31, 10,
                2, 8, 24, 14, 32, 27, 3, 9, 19, 13, 30, 6, 22, 11, 4, 25
            };
            return table;
        }

        /// <summary>提供 <c>Pc1Table</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const Byte* Pc1Table() noexcept
        {
            static const Byte table[56] = {
                57, 49, 41, 33, 25, 17, 9, 1, 58, 50, 42, 34, 26, 18,
                10, 2, 59, 51, 43, 35, 27, 19, 11, 3, 60, 52, 44, 36,
                63, 55, 47, 39, 31, 23, 15, 7, 62, 54, 46, 38, 30, 22,
                14, 6, 61, 53, 45, 37, 29, 21, 13, 5, 28, 20, 12, 4
            };
            return table;
        }

        /// <summary>提供 <c>Pc2Table</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const Byte* Pc2Table() noexcept
        {
            static const Byte table[48] = {
                14, 17, 11, 24, 1, 5, 3, 28, 15, 6, 21, 10, 23, 19, 12, 4,
                26, 8, 16, 7, 27, 20, 13, 2, 41, 52, 31, 37, 47, 55, 30, 40,
                51, 45, 33, 48, 44, 49, 39, 56, 34, 53, 46, 42, 50, 36, 29, 32
            };
            return table;
        }

        /// <summary>提供 <c>ShiftTable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const Byte* ShiftTable() noexcept
        {
            static const Byte table[16] = { 1, 1, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 1 };
            return table;
        }

        /// <summary>提供 <c>SBoxes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const Byte* SBoxes() noexcept
        {
            static const Byte box[8][64] = {
                {   // S1
                    14, 4, 13, 1, 2, 15, 11, 8, 3, 10, 6, 12, 5, 9, 0, 7,
                    0, 15, 7, 4, 14, 2, 13, 1, 10, 6, 12, 11, 9, 5, 3, 8,
                    4, 1, 14, 8, 13, 6, 2, 11, 15, 12, 9, 7, 3, 10, 5, 0,
                    15, 12, 8, 2, 4, 9, 1, 7, 5, 11, 3, 14, 10, 0, 6, 13
                },
                {   // S2
                    15, 1, 8, 14, 6, 11, 3, 4, 9, 7, 2, 13, 12, 0, 5, 10,
                    3, 13, 4, 7, 15, 2, 8, 14, 12, 0, 1, 10, 6, 9, 11, 5,
                    0, 14, 7, 11, 10, 4, 13, 1, 5, 8, 12, 6, 9, 3, 2, 15,
                    13, 8, 10, 1, 3, 15, 4, 2, 11, 6, 7, 12, 0, 5, 14, 9
                },
                {   // S3
                    10, 0, 9, 14, 6, 3, 15, 5, 1, 13, 12, 7, 11, 4, 2, 8,
                    13, 7, 0, 9, 3, 4, 6, 10, 2, 8, 5, 14, 12, 11, 15, 1,
                    13, 6, 4, 9, 8, 15, 3, 0, 11, 1, 2, 12, 5, 10, 14, 7,
                    1, 10, 13, 0, 6, 9, 8, 7, 4, 15, 14, 3, 11, 5, 2, 12
                },
                {   // S4
                    7, 13, 14, 3, 0, 6, 9, 10, 1, 2, 8, 5, 11, 12, 4, 15,
                    13, 8, 11, 5, 6, 15, 0, 3, 4, 7, 2, 12, 1, 10, 14, 9,
                    10, 6, 9, 0, 12, 11, 7, 13, 15, 1, 3, 14, 5, 2, 8, 4,
                    3, 15, 0, 6, 10, 1, 13, 8, 9, 4, 5, 11, 12, 7, 2, 14
                },
                {   // S5
                    2, 12, 4, 1, 7, 10, 11, 6, 8, 5, 3, 15, 13, 0, 14, 9,
                    14, 11, 2, 12, 4, 7, 13, 1, 5, 0, 15, 10, 3, 9, 8, 6,
                    4, 2, 1, 11, 10, 13, 7, 8, 15, 9, 12, 5, 6, 3, 0, 14,
                    11, 8, 12, 7, 1, 14, 2, 13, 6, 15, 0, 9, 10, 4, 5, 3
                },
                {   // S6
                    12, 1, 10, 15, 9, 2, 6, 8, 0, 13, 3, 4, 14, 7, 5, 11,
                    10, 15, 4, 2, 7, 12, 9, 5, 6, 1, 13, 14, 0, 11, 3, 8,
                    9, 14, 15, 5, 2, 8, 12, 3, 7, 0, 4, 10, 1, 13, 11, 6,
                    4, 3, 2, 12, 9, 5, 15, 10, 11, 14, 1, 7, 6, 0, 8, 13
                },
                {   // S7
                    4, 11, 2, 14, 15, 0, 8, 13, 3, 12, 9, 7, 5, 10, 6, 1,
                    13, 0, 11, 7, 4, 9, 1, 10, 14, 3, 5, 12, 2, 15, 8, 6,
                    1, 4, 11, 13, 12, 3, 7, 14, 10, 15, 6, 8, 0, 5, 9, 2,
                    6, 11, 13, 8, 1, 4, 10, 7, 9, 5, 0, 15, 14, 2, 3, 12
                },
                {   // S8
                    13, 2, 8, 4, 6, 15, 11, 1, 10, 9, 3, 14, 5, 0, 12, 7,
                    1, 15, 13, 8, 10, 3, 7, 4, 12, 5, 6, 11, 0, 14, 9, 2,
                    7, 11, 4, 1, 9, 12, 14, 2, 0, 6, 10, 13, 15, 3, 5, 8,
                    2, 1, 14, 7, 4, 10, 8, 13, 15, 12, 9, 0, 3, 5, 6, 11
                }
            };
            return &box[0][0];
        }

        [[nodiscard]] static UInt64 Permute(UInt64 input, int inputBits, const Byte* table,
                                            int count) noexcept
        {
            UInt64 output = 0;
            for (int i = 0; i < count; ++i)
            {
                output = (output << 1) | ((input >> (inputBits - table[i])) & 1ull);
            }
            return output;
        }

        /// <summary>提供 <c>Rotate28</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 Rotate28(UInt32 value, int bits) noexcept
        {
            const UInt32 mask = 0x0FFFFFFFu;
            return ((value << bits) | (value >> (28 - bits))) & mask;
        }

        [[nodiscard]] static UInt64 LoadBigEndian(const Byte data[8]) noexcept
        {
            UInt64 value = 0;
            for (int i = 0; i < 8; ++i)
            {
                value = (value << 8) | data[i];
            }
            return value;
        }

        static void StoreBigEndian(UInt64 value, Byte data[8]) noexcept
        {
            for (int i = 7; i >= 0; --i)
            {
                data[i] = static_cast<Byte>(value & 0xFF);
                value >>= 8;
            }
        }

        /// <summary>F 函数：扩展 -&gt; 异或子密钥 -&gt; S 盒代换 -&gt; P 置换</summary>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <param name="subKey">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 Feistel(UInt32 right, UInt64 subKey) noexcept
        {
            UInt64 expanded = Permute(right, 32, ExpansionTable(), 48) ^ subKey;
            const Byte* boxes = SBoxes();
            UInt32 substituted = 0;
            for (int i = 0; i < 8; ++i)
            {
                const Byte six = static_cast<Byte>((expanded >> (42 - 6 * i)) & 0x3F);
                const int row = static_cast<int>(((six & 0x20) >> 4) | (six & 0x01));
                const int column = static_cast<int>((six >> 1) & 0x0F);
                substituted = (substituted << 4) | boxes[i * 64 + row * 16 + column];
            }
            return static_cast<UInt32>(Permute(substituted, 32, PTable(), 32));
        }

        void ProcessBlock(const Byte input[8], Byte output[8], bool decrypt) const noexcept
        {
            UInt64 block = Permute(LoadBigEndian(input), 64, IpTable(), 64);
            UInt32 left = static_cast<UInt32>(block >> 32);
            UInt32 right = static_cast<UInt32>(block & 0xFFFFFFFFull);
            for (int round = 0; round < 16; ++round)
            {
                const int index = decrypt ? (15 - round) : round;
                const UInt32 next = left ^ Feistel(right, subKeys[index]);
                left = right;
                right = next;
            }
            // 16 轮后左右交换
            const UInt64 preOutput = (static_cast<UInt64>(right) << 32) | left;
            StoreBigEndian(Permute(preOutput, 64, FpTable(), 64), output);
        }

    public:
        /// <summary>构造 <c>Des</c>：按参数初始化实例。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        explicit Des(const Byte key[8])
        {
            const UInt64 keyValue = LoadBigEndian(key);
            const UInt64 permuted = Permute(keyValue, 64, Pc1Table(), 56);
            UInt32 c = static_cast<UInt32>((permuted >> 28) & 0x0FFFFFFF);
            UInt32 d = static_cast<UInt32>(permuted & 0x0FFFFFFF);
            for (int round = 0; round < 16; ++round)
            {
                const int shift = ShiftTable()[round];
                c = Rotate28(c, shift);
                d = Rotate28(d, shift);
                const UInt64 combined = (static_cast<UInt64>(c) << 28) | d;
                subKeys[round] = Permute(combined, 56, Pc2Table(), 48);
            }
        }

        /// <summary>函数 <c>EncryptBlock</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        void EncryptBlock(const Byte input[8], Byte output[8]) const noexcept
        {
            ProcessBlock(input, output, false);
        }

        /// <summary>函数 <c>DecryptBlock</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        void DecryptBlock(const Byte input[8], Byte output[8]) const noexcept
        {
            ProcessBlock(input, output, true);
        }

        /// <summary>CBC 加密并做 PKCS#7 补齐（与 .NET DES 的默认行为一致）</summary>
        [[nodiscard]] Collections::List<Byte> EncryptCbc(const void* data, SizeType length,
                                                        const Byte iv[8]) const
        {
            const Byte* input = static_cast<const Byte*>(data);
            Collections::List<Byte> output;
            Byte previous[8];
            std::memcpy(previous, iv, 8);

            const SizeType padding = BlockSize - (length % BlockSize);
            const SizeType total = length + padding;
            output.Resize(total);

            for (SizeType offset = 0; offset < total; offset += BlockSize)
            {
                Byte block[8];
                for (SizeType i = 0; i < BlockSize; ++i)
                {
                    const SizeType position = offset + i;
                    const Byte plain = position < length ? input[position]
                                                         : static_cast<Byte>(padding);
                    block[i] = static_cast<Byte>(plain ^ previous[i]);
                }
                EncryptBlock(block, output.Data() + offset);
                std::memcpy(previous, output.Data() + offset, BlockSize);
            }
            return output;
        }

        /// <summary>CBC 解密并校验/剥离 PKCS#7 补齐；补齐非法时返回空列表</summary>
        [[nodiscard]] Collections::List<Byte> DecryptCbc(const void* data, SizeType length,
                                                        const Byte iv[8]) const
        {
            const Byte* input = static_cast<const Byte*>(data);
            Collections::List<Byte> output;
            if (length == 0 || (length % BlockSize) != 0)
            {
                return output;
            }
            Byte previous[8];
            std::memcpy(previous, iv, 8);
            output.Resize(length);

            for (SizeType offset = 0; offset < length; offset += BlockSize)
            {
                Byte plain[8];
                DecryptBlock(input + offset, plain);
                for (SizeType i = 0; i < BlockSize; ++i)
                {
                    output[offset + i] = static_cast<Byte>(plain[i] ^ previous[i]);
                }
                std::memcpy(previous, input + offset, BlockSize);
            }

            const Byte padding = output[output.Count() - 1];
            if (padding == 0 || padding > BlockSize)
            {
                output.Clear();
                return output;
            }
            for (SizeType i = 0; i < padding; ++i)
            {
                if (output[output.Count() - 1 - i] != padding)
                {
                    output.Clear();
                    return output;
                }
            }
            output.Resize(output.Count() - padding);
            return output;
        }
    };

    // ========================================================================
    //  TripleDES —— 3DES-EDE（加密：E_K1 -> D_K2 -> E_K3）
    // ========================================================================
    /// <summary>类型 <c>TripleDes</c>：职责与用法见下列公开成员。</summary>
    class TripleDes
    {
    public:
        /// <summary>保存 <c>BlockSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BlockSize = 8;
        /// <summary>保存 <c>KeySize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType KeySize = 24;

    private:
        /// <summary>保存 <c>first</c> 的状态；类型与取值范围见声明。</summary>
        Des first;
        /// <summary>保存 <c>second</c> 的状态；类型与取值范围见声明。</summary>
        Des second;
        /// <summary>保存 <c>third</c> 的状态；类型与取值范围见声明。</summary>
        Des third;

    public:
        /// <summary>24 字节三密钥</summary>
        explicit TripleDes(const Byte key[24])
            : first(key)
            , second(key + 8)
            , third(key + 16)
        {}

        /// <summary>16 字节双密钥（K1, K2, K1）</summary>
        TripleDes(const Byte key[16], bool /*twoKey*/)
            : first(key)
            , second(key + 8)
            , third(key)
        {}

        /// <summary>函数 <c>EncryptBlock</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        void EncryptBlock(const Byte input[8], Byte output[8]) const noexcept
        {
            Byte stage1[8];
            Byte stage2[8];
            first.EncryptBlock(input, stage1);
            second.DecryptBlock(stage1, stage2);
            third.EncryptBlock(stage2, output);
        }

        /// <summary>函数 <c>DecryptBlock</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        void DecryptBlock(const Byte input[8], Byte output[8]) const noexcept
        {
            Byte stage1[8];
            Byte stage2[8];
            third.DecryptBlock(input, stage1);
            second.EncryptBlock(stage1, stage2);
            first.DecryptBlock(stage2, output);
        }

        /// <summary>函数 <c>EncryptCbc</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <param name="iv">输入参数 <c>iv</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Collections::List<Byte> EncryptCbc(const void* data, SizeType length,
                                                        const Byte iv[8]) const
        {
            const Byte* input = static_cast<const Byte*>(data);
            Collections::List<Byte> output;
            Byte previous[8];
            std::memcpy(previous, iv, 8);

            const SizeType padding = BlockSize - (length % BlockSize);
            const SizeType total = length + padding;
            output.Resize(total);

            for (SizeType offset = 0; offset < total; offset += BlockSize)
            {
                Byte block[8];
                for (SizeType i = 0; i < BlockSize; ++i)
                {
                    const SizeType position = offset + i;
                    const Byte plain = position < length ? input[position]
                                                         : static_cast<Byte>(padding);
                    block[i] = static_cast<Byte>(plain ^ previous[i]);
                }
                EncryptBlock(block, output.Data() + offset);
                std::memcpy(previous, output.Data() + offset, BlockSize);
            }
            return output;
        }

        /// <summary>函数 <c>DecryptCbc</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <param name="iv">输入参数 <c>iv</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Collections::List<Byte> DecryptCbc(const void* data, SizeType length,
                                                        const Byte iv[8]) const
        {
            const Byte* input = static_cast<const Byte*>(data);
            Collections::List<Byte> output;
            if (length == 0 || (length % BlockSize) != 0)
            {
                return output;
            }
            Byte previous[8];
            std::memcpy(previous, iv, 8);
            output.Resize(length);

            for (SizeType offset = 0; offset < length; offset += BlockSize)
            {
                Byte plain[8];
                DecryptBlock(input + offset, plain);
                for (SizeType i = 0; i < BlockSize; ++i)
                {
                    output[offset + i] = static_cast<Byte>(plain[i] ^ previous[i]);
                }
                std::memcpy(previous, input + offset, BlockSize);
            }

            const Byte padding = output[output.Count() - 1];
            if (padding == 0 || padding > BlockSize)
            {
                output.Clear();
                return output;
            }
            for (SizeType i = 0; i < padding; ++i)
            {
                if (output[output.Count() - 1 - i] != padding)
                {
                    output.Clear();
                    return output;
                }
            }
            output.Resize(output.Count() - padding);
            return output;
        }
    };

}  // namespace ASL::Cryptography

