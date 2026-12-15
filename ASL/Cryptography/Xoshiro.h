#pragma once

// ============================================================================
//  ASL/Cryptography/Xoshiro.h
//  xoshiro 家族伪随机数发生器（David Blackman & Sebastiano Vigna）
//
//    * Xoshiro256 —— 256 位状态，xoshiro256** 输出变换
//                            （周期 2^256 - 1，Jump = 2^128 步）
//    * Xoshiro128 —— 128 位状态，xoshiro128++ 输出变换
//                            （周期 2^128 - 1，Jump = 2^64 步）
//
//  重要：本文件中两个发生器都是**伪**随机数发生器（PRNG）。它们统计性质
//  优秀、速度极快，但**不具备密码学安全性**：状态可由少量输出重建，
//  不可用于生成密钥、Nonce、盐、口令或任何安全敏感场合。
//  此类用途请使用 Cryptography/Random.h 中的 SystemRandom（操作系统熵）。
//
//  算法与跳转常量取自 Blackman & Vigna 的官方参考实现
//  xoshiro256starstar.c / xoshiro128plusplus.c（prng.di.unimi.it）。
// ============================================================================

#include "../Core/Types.h"

#include <array>
#include <cstdint>

namespace ASL::Cryptography
{
    namespace Detail
    {
        /// <summary>
        /// 内部使用的 SplitMix64 播种类：把单个 64 位种子确定性地扩展成多个
        /// 互不相关的状态字。仅供本文件两个发生器使用。
        /// </summary>
        class SplitMix64Seeder final
        {
        private:
            /// <summary>当前混合状态。</summary>
            UInt64 state;

        public:
            /// <summary>以给定种子构造播种器。</summary>
            /// <param name="seed">64 位种子。</param>
            explicit SplitMix64Seeder(UInt64 seed) noexcept
                : state(seed)
            {}

            /// <summary>产生下一个 64 位混合值。</summary>
            /// <returns>下一个 64 位输出。</returns>
            [[nodiscard]] UInt64 Next() noexcept
            {
                UInt64 result = (state += 0x9E3779B97F4A7C15ull);
                result = (result ^ (result >> 30)) * 0xBF58476D1CE4E5B9ull;
                result = (result ^ (result >> 27)) * 0x94D049BB133111EBull;
                return result ^ (result >> 31);
            }
        };
    }  // namespace Detail

    // ========================================================================
    //  Xoshiro256 —— xoshiro256**
    // ========================================================================
    /// <summary>类型 <c>Xoshiro256</c>：职责与用法见下列公开成员。</summary>
    class Xoshiro256 final
    {
    public:
        /// <summary>状态字类型：64 位无符号整数。</summary>
        using StateType = UInt64;

    private:
        /// <summary>4 个 64 位状态字；不得全为零（全零为不动点）。</summary>
        std::array<StateType, 4> s;

        /// <summary>Jump() 使用的跳转多项式，等价于 2^128 次 Next()。</summary>
        static constexpr std::array<StateType, 4> JumpTable = {{
            0x180ec6d33cfd0abaull, 0xd5a61266f0c9392cull,
            0xa9582618e03fc9aaull, 0x39abdc4529b1661cull
        }};

        /// <summary>LongJump() 使用的跳转多项式，等价于 2^192 次 Next()。</summary>
        static constexpr std::array<StateType, 4> LongJumpTable = {{
            0x76e15d3efefdcbbfull, 0xc5004e441c522fb3ull,
            0x77710069854ee241ull, 0x39109bb02acbe635ull
        }};

        /// <summary>64 位循环左移。</summary>
        /// <param name="value">待移位的值。</param>
        /// <param name="bits">左移位数，取值范围 (0, 64)。</param>
        /// <returns>循环左移结果。</returns>
        [[nodiscard]] static StateType RotateLeft(StateType value, int bits) noexcept
        {
            return (value << bits) | (value >> (64 - bits));
        }

        /// <summary>按给定跳转多项式推进状态（ accumulate-and-step 算法）。</summary>
        /// <param name="jump">跳转多项式系数。</param>
        void Advance(const std::array<StateType, 4>& jump) noexcept
        {
            StateType s0 = 0;
            StateType s1 = 0;
            StateType s2 = 0;
            StateType s3 = 0;

            for (int i = 0; i < 4; ++i)
            {
                for (int b = 0; b < 64; ++b)
                {
                    if ((jump[static_cast<SizeType>(i)] & (static_cast<StateType>(1) << b)) != 0)
                    {
                        s0 ^= s[0];
                        s1 ^= s[1];
                        s2 ^= s[2];
                        s3 ^= s[3];
                    }
                    (void)Next();
                }
            }

            s[0] = s0;
            s[1] = s1;
            s[2] = s2;
            s[3] = s3;
        }

    public:
        /// <summary>用单个种子构造，内部用 SplitMix64 扩展为 4 个状态字。</summary>
        /// <param name="seed">64 位种子。</param>
        explicit Xoshiro256(UInt64 seed) noexcept
        {
            Detail::SplitMix64Seeder mixer(seed);
            s[0] = mixer.Next();
            s[1] = mixer.Next();
            s[2] = mixer.Next();
            s[3] = mixer.Next();
        }

        /// <summary>用显式 4 字状态构造（例如参考测试向量 {1,2,3,4}）。</summary>
        /// <param name="state">指向 4 个状态字的数组；不得全为零。</param>
        explicit Xoshiro256(const StateType state[4]) noexcept
        {
            SetState(state);
        }

        /// <summary>产生下一个 64 位输出（xoshiro256** 变换）并推进状态。</summary>
        /// <returns>[0, 2^64) 内的输出。</returns>
        [[nodiscard]] UInt64 Next() noexcept
        {
            const StateType result = RotateLeft(s[1] * 5, 7) * 9;
            const StateType t = s[1] << 17;

            s[2] ^= s[0];
            s[3] ^= s[1];
            s[1] ^= s[2];
            s[0] ^= s[3];
            s[2] ^= t;
            s[3] = RotateLeft(s[3], 45);

            return result;
        }

        /// <summary>产生 32 位输出：取 Next() 的高 32 位。</summary>
        /// <returns>[0, 2^32) 内的输出。</returns>
        [[nodiscard]] UInt32 NextUInt32() noexcept
        {
            return static_cast<UInt32>(Next() >> 32);
        }

        /// <summary>产生 [0, 1) 内的 64 位浮点数：取 Next() 高 53 位乘 2^-53。</summary>
        /// <returns>[0, 1) 内的 Float64。</returns>
        [[nodiscard]] Float64 NextDouble() noexcept
        {
            return static_cast<Float64>(Next() >> 11) * (1.0 / 9007199254740992.0);
        }

        /// <summary>跳跃 2^128 步，等价于连续调用 Next() 2^128 次。</summary>
        void Jump() noexcept
        {
            Advance(JumpTable);
        }

        /// <summary>长跳跃 2^192 步，等价于连续调用 Next() 2^192 次。</summary>
        void LongJump() noexcept
        {
            Advance(LongJumpTable);
        }

        /// <summary>用 4 字数组设置当前状态。</summary>
        /// <param name="state">指向 4 个状态字的数组；不得全为零。</param>
        void SetState(const StateType state[4]) noexcept
        {
            for (int i = 0; i < 4; ++i)
            {
                s[static_cast<SizeType>(i)] = state[i];
            }
        }

        /// <summary>把当前状态导出到 4 字数组。</summary>
        /// <param name="state">接收 4 个状态字的数组，长度至少为 4。</param>
        void GetState(StateType state[4]) const noexcept
        {
            for (int i = 0; i < 4; ++i)
            {
                state[i] = s[static_cast<SizeType>(i)];
            }
        }
    };

    // ========================================================================
    //  Xoshiro128 —— xoshiro128++
    // ========================================================================
    /// <summary>类型 <c>Xoshiro128</c>：职责与用法见下列公开成员。</summary>
    class Xoshiro128 final
    {
    public:
        /// <summary>状态字类型：32 位无符号整数。</summary>
        using StateType = UInt32;

    private:
        /// <summary>4 个 32 位状态字；不得全为零（全零为不动点）。</summary>
        std::array<StateType, 4> s;

        /// <summary>Jump() 使用的跳转多项式，等价于 2^64 次 Next()。</summary>
        static constexpr std::array<StateType, 4> JumpTable = {{
            0x8764000bu, 0xf542d2d3u, 0x6fa035c3u, 0x77f2db5bu
        }};

        /// <summary>LongJump() 使用的跳转多项式，等价于 2^96 次 Next()。</summary>
        static constexpr std::array<StateType, 4> LongJumpTable = {{
            0xb523952eu, 0x0b6f099fu, 0xccf5a0efu, 0x1c580662u
        }};

        /// <summary>32 位循环左移。</summary>
        /// <param name="value">待移位的值。</param>
        /// <param name="bits">左移位数，取值范围 (0, 32)。</param>
        /// <returns>循环左移结果。</returns>
        [[nodiscard]] static StateType RotateLeft(StateType value, int bits) noexcept
        {
            return (value << bits) | (value >> (32 - bits));
        }

        /// <summary>按给定跳转多项式推进状态（ accumulate-and-step 算法）。</summary>
        /// <param name="jump">跳转多项式系数。</param>
        void Advance(const std::array<StateType, 4>& jump) noexcept
        {
            StateType s0 = 0;
            StateType s1 = 0;
            StateType s2 = 0;
            StateType s3 = 0;

            for (int i = 0; i < 4; ++i)
            {
                for (int b = 0; b < 32; ++b)
                {
                    if ((jump[static_cast<SizeType>(i)] & (static_cast<StateType>(1) << b)) != 0)
                    {
                        s0 ^= s[0];
                        s1 ^= s[1];
                        s2 ^= s[2];
                        s3 ^= s[3];
                    }
                    (void)Next();
                }
            }

            s[0] = s0;
            s[1] = s1;
            s[2] = s2;
            s[3] = s3;
        }

    public:
        /// <summary>用单个种子构造：SplitMix64 两次输出拆成 4 个 32 位状态字。</summary>
        /// <param name="seed">64 位种子。</param>
        explicit Xoshiro128(UInt64 seed) noexcept
        {
            Detail::SplitMix64Seeder mixer(seed);
            const UInt64 first = mixer.Next();
            const UInt64 second = mixer.Next();
            s[0] = static_cast<StateType>(first);
            s[1] = static_cast<StateType>(first >> 32);
            s[2] = static_cast<StateType>(second);
            s[3] = static_cast<StateType>(second >> 32);
        }

        /// <summary>用显式 4 字状态构造（例如参考测试向量 {1,2,3,4}）。</summary>
        /// <param name="state">指向 4 个状态字的数组；不得全为零。</param>
        explicit Xoshiro128(const StateType state[4]) noexcept
        {
            SetState(state);
        }

        /// <summary>产生下一个 32 位输出（xoshiro128++ 变换）并推进状态。</summary>
        /// <returns>[0, 2^32) 内的输出。</returns>
        [[nodiscard]] UInt32 Next() noexcept
        {
            const StateType result = RotateLeft(s[0] + s[3], 7) + s[0];
            const StateType t = s[1] << 9;

            s[2] ^= s[0];
            s[3] ^= s[1];
            s[1] ^= s[2];
            s[0] ^= s[3];
            s[2] ^= t;
            s[3] = RotateLeft(s[3], 11);

            return result;
        }

        /// <summary>32 位版本无需截断，直接等价于 Next()（为 API 对称性保留）。</summary>
        /// <returns>[0, 2^32) 内的输出。</returns>
        [[nodiscard]] UInt32 NextUInt32() noexcept
        {
            return Next();
        }

        /// <summary>产生 [0, 1) 内的 64 位浮点数：取 Next() 高 23 位乘 2^-23。</summary>
        /// <returns>[0, 1) 内的 Float64。</returns>
        [[nodiscard]] Float64 NextDouble() noexcept
        {
            return static_cast<Float64>(Next() >> 9) * (1.0 / 8388608.0);
        }

        /// <summary>跳跃 2^64 步，等价于连续调用 Next() 2^64 次。</summary>
        void Jump() noexcept
        {
            Advance(JumpTable);
        }

        /// <summary>长跳跃 2^96 步，等价于连续调用 Next() 2^96 次。</summary>
        void LongJump() noexcept
        {
            Advance(LongJumpTable);
        }

        /// <summary>用 4 字数组设置当前状态。</summary>
        /// <param name="state">指向 4 个状态字的数组；不得全为零。</param>
        void SetState(const StateType state[4]) noexcept
        {
            for (int i = 0; i < 4; ++i)
            {
                s[static_cast<SizeType>(i)] = state[i];
            }
        }

        /// <summary>把当前状态导出到 4 字数组。</summary>
        /// <param name="state">接收 4 个状态字的数组，长度至少为 4。</param>
        void GetState(StateType state[4]) const noexcept
        {
            for (int i = 0; i < 4; ++i)
            {
                state[i] = s[static_cast<SizeType>(i)];
            }
        }
    };

}  // namespace ASL::Cryptography
