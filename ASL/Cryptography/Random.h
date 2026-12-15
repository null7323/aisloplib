#pragma once

// ============================================================================
//  ASL/Cryptography/Random.h
//  伪随机数与系统熵
//
//    * SplitMix64           —— 极快的 64 位发生器，用于为其它发生器播种
//    * Xoshiro256StarStar   —— 现代高质量非密码学 PRNG（2^256 周期，通过 BigCrush）
//    * Pcg32                —— 小巧、统计性质优良，适合模拟与游戏
//    * SystemRandom         —— 来自操作系统的熵（Windows 上基于 std::random_device，
//                              其实现为 CryptGenRandom / BCryptGenRandom），
//                              用于密钥、Nonce、盐等安全敏感场合
//
//  重要：Xoshiro / PCG 不可用于密码学；生成密钥请用 SystemRandom。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Utility.h"

#include <chrono>
#include <cstring>
#include <random>

namespace ASL::Cryptography
{
    // ========================================================================
    //  SplitMix64
    // ========================================================================
    /// <summary>类型 <c>SplitMix64</c>：职责与用法见下列公开成员。</summary>
    class SplitMix64
    {
    private:
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 state;

    public:
        /// <summary>提供 <c>SplitMix64</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SplitMix64(UInt64 seed) noexcept
            : state(seed)
        {}

        /// <summary>提供 <c>Next</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 Next() noexcept
        {
            UInt64 result = (state += 0x9E3779B97F4A7C15ull);
            result = (result ^ (result >> 30)) * 0xBF58476D1CE4E5B9ull;
            result = (result ^ (result >> 27)) * 0x94D049BB133111EBull;
            return result ^ (result >> 31);
        }
    };

    // ========================================================================
    //  Xoshiro256**
    // ========================================================================
    /// <summary>类型 <c>Xoshiro256StarStar</c>：职责与用法见下列公开成员。</summary>
    class Xoshiro256StarStar
    {
    private:
        UInt64 s[4];

        /// <summary>提供 <c>RotateLeft</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 RotateLeft(UInt64 value, int bits) noexcept
        {
            return (value << bits) | (value >> (64 - bits));
        }

    public:
        /// <summary>提供 <c>Xoshiro256StarStar</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Xoshiro256StarStar(UInt64 seed = 0x123456789ABCDEFull)
        {
            SplitMix64 mixer(seed);
            s[0] = mixer.Next();
            s[1] = mixer.Next();
            s[2] = mixer.Next();
            s[3] = mixer.Next();
        }

        /// <summary>提供 <c>Next</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 Next() noexcept
        {
            UInt64 result = RotateLeft(s[1] * 5, 7) * 9;
            UInt64 t = s[1] << 17;

            s[2] ^= s[0];
            s[3] ^= s[1];
            s[1] ^= s[2];
            s[0] ^= s[3];
            s[2] ^= t;
            s[3] = RotateLeft(s[3], 45);

            return result;
        }

        /// <summary>生成 [0, bound) 内的整数（拒绝采样，避免取模偏差）</summary>
        /// <param name="bound">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 NextBelow(UInt64 bound) noexcept
        {
            if (bound == 0)
            {
                return 0;
            }
            UInt64 threshold = (~static_cast<UInt64>(0)) % bound;
            while (true)
            {
                UInt64 value = Next();
                if (value >= threshold)
                {
                    return value % bound;
                }
            }
        }

        /// <summary>生成 [min, max] 内的整数</summary>
        /// <param name="minimum">其类型与用途由方法签名决定。</param>
        /// <param name="maximum">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 NextInt64(Int64 minimum, Int64 maximum)
        {
            UInt64 range = static_cast<UInt64>(maximum - minimum) + 1;
            return minimum + static_cast<Int64>(NextBelow(range));
        }

        /// <summary>生成 [0, 1) 内的 double</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double NextDouble() noexcept
        {
            return static_cast<double>(Next() >> 11) * (1.0 / 9007199254740992.0);
        }

        /// <summary>提供 <c>FillBytes</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void FillBytes(void* destination, SizeType length) noexcept
        {
            Byte* bytes = static_cast<Byte*>(destination);
            SizeType offset = 0;
            while (offset < length)
            {
                UInt64 value = Next();
                for (int i = 0; i < 8 && offset < length; ++i)
                {
                    bytes[offset++] = static_cast<Byte>((value >> (i * 8)) & 0xFF);
                }
            }
        }
    };

    // ========================================================================
    //  PCG32
    // ========================================================================
    /// <summary>类型 <c>Pcg32</c>：职责与用法见下列公开成员。</summary>
    class Pcg32
    {
    private:
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 state;
        /// <summary>保存 <c>increment</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 increment;

    public:
        /// <summary>提供 <c>Pcg32</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <param name="sequence">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Pcg32(UInt64 seed = 0x853C49E6748FEA9Bull, UInt64 sequence = 0xDA3E39CB94B95BDBull)
            : state(0)
            , increment((sequence << 1) | 1)
        {
            state = seed + increment;
            (void)Next();   // PCG 要求丢弃第一个输出以完成初始化
        }

        /// <summary>提供 <c>Next</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Next() noexcept
        {
            UInt64 oldState = state;
            state = oldState * 6364136223846793005ull + increment;

            UInt32 xorShifted = static_cast<UInt32>(((oldState >> 18) ^ oldState) >> 27);
            int rotation = static_cast<int>(oldState >> 59);
            return (xorShifted >> rotation) | (xorShifted << ((-rotation) & 31));
        }

        /// <summary>提供 <c>NextBelow</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="bound">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 NextBelow(UInt32 bound) noexcept
        {
            if (bound == 0)
            {
                return 0;
            }
            UInt32 threshold = (0xFFFFFFFFu % bound);
            while (true)
            {
                UInt32 value = Next();
                if (value >= threshold)
                {
                    return value % bound;
                }
            }
        }
    };

    // ========================================================================
    //  系统熵
    // ========================================================================
    /// <summary>类型 <c>SystemRandom</c>：职责与用法见下列公开成员。</summary>
    class SystemRandom
    {
    public:
        /// <summary>用操作系统熵源填充缓冲区</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void FillBytes(void* destination, SizeType length)
        {
            if (destination == nullptr || length == 0)
            {
                return;
            }

            Byte* bytes = static_cast<Byte*>(destination);
            std::random_device device;

            SizeType offset = 0;
            while (offset < length)
            {
                UInt32 value = device();
                for (int i = 0; i < 4 && offset < length; ++i)
                {
                    bytes[offset++] = static_cast<Byte>((value >> (i * 8)) & 0xFF);
                }
            }
        }

        /// <summary>生成一个 64 位随机数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 NextUInt64()
        {
            UInt64 value = 0;
            FillBytes(&value, sizeof(value));
            return value;
        }

        /// <summary>生成 [minimum, maximum] 内的整数</summary>
        /// <param name="minimum">其类型与用途由方法签名决定。</param>
        /// <param name="maximum">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 NextInt64(Int64 minimum, Int64 maximum)
        {
            if (maximum <= minimum)
            {
                return minimum;
            }
            UInt64 range = static_cast<UInt64>(maximum - minimum) + 1;
            UInt64 value = NextUInt64();
            return minimum + static_cast<Int64>(value % range);
        }
    };

    // ========================================================================
    //  通用随机门面：默认使用 Xoshiro，可用系统熵重新播种
    // ========================================================================
    /// <summary>类型 <c>Random</c>：职责与用法见下列公开成员。</summary>
    class Random
    {
    private:
        /// <summary>保存 <c>generator</c> 的状态；类型与取值范围见声明。</summary>
        Xoshiro256StarStar generator;

    public:
        /// <summary>提供 <c>Random</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Random()
            : generator(SystemRandom::NextUInt64())
        {}

        /// <summary>提供 <c>Random</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Random(UInt64 seed)
            : generator(seed)
        {}

        /// <summary>提供 <c>Reseed</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reseed() noexcept
        {
            generator = Xoshiro256StarStar(SystemRandom::NextUInt64());
        }

        /// <summary>提供 <c>Next</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 Next() noexcept
        {
            return generator.Next();
        }

        /// <summary>提供 <c>NextInt64</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="minimum">其类型与用途由方法签名决定。</param>
        /// <param name="maximum">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 NextInt64(Int64 minimum, Int64 maximum)
        {
            return generator.NextInt64(minimum, maximum);
        }

        /// <summary>提供 <c>NextDouble</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double NextDouble() noexcept
        {
            return generator.NextDouble();
        }

        /// <summary>提供 <c>FillBytes</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void FillBytes(void* destination, SizeType length) noexcept
        {
            generator.FillBytes(destination, length);
        }
    };

}  // namespace ASL::Cryptography
