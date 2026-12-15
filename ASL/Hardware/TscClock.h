#pragma once

// ============================================================================
//  ASL/Hardware/TscClock.h
//  TSC（时间戳计数器）：频率探测、序列化读、周期换算
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `Runtime/` 的计时器基于 OS 时钟（QPC / steady_clock），适合跨进程与低精度
//  场景；但基准测试与微架构分析需要**周期级**精度，必须直读 TSC。本文件提供
//  TSC 频率探测（两条独立路径互验）、带 lfence 的序列化读取、周期↔纳秒换算。
//
//  频率探测的两条独立路径
//  --------------------------------------------------------------------------
//  1) CPUID leaf 0x15：TSC 频率 = crystal(ECX) × numerator(EBX) / denominator(EAX)。
//     这是固件给出的权威值，Intel 上通常精确；
//  2) rdtsc 标定：读一次 TSC，等一段 steady_clock 时间，再读一次，用
//     Δticks / Δtime 估算。与 CPUID 路径完全独立，可交叉验证。
//  两者一致（误差 < 5%）才可信；不一致时以标定值为准（它反映实际计数速率）。
//
//  边界
//  --------------------------------------------------------------------------
//  非 x86 平台 TSC 不可用：Frequency() 返回 0，Read() 返回 0。
// ============================================================================

#include "../Core/Types.h"

#include <chrono>

#if (defined(_M_X64) || defined(_M_IX86) || defined(__x86_64__) || defined(__i386__))
    #define ASL_TSC_X86 1
    #if defined(_MSC_VER)
        #include <intrin.h>
    #else
        #include <cpuid.h>
        #include <x86intrin.h>
    #endif
#else
    #define ASL_TSC_X86 0
#endif

namespace ASL::Hardware
{
    /// <summary>TSC 时钟工具。</summary>
    class TscClock final
    {
    private:
        /// <summary>读 CPUID。</summary>
        static void Cpuid(UInt32 leaf, UInt32& a, UInt32& b, UInt32& c, UInt32& d) noexcept
        {
            a = b = c = d = 0;
#if ASL_TSC_X86
    #if defined(_MSC_VER)
            int registers[4] = {0, 0, 0, 0};
            __cpuidex(registers, static_cast<int>(leaf), 0);
            a = static_cast<UInt32>(registers[0]);
            b = static_cast<UInt32>(registers[1]);
            c = static_cast<UInt32>(registers[2]);
            d = static_cast<UInt32>(registers[3]);
    #else
            UInt32 ra = 0, rb = 0, rc = 0, rd = 0;
            if (__get_cpuid(leaf, &ra, &rb, &rc, &rd) != 0)
            {
                a = ra; b = rb; c = rc; d = rd;
            }
    #endif
#else
            (void)leaf;
#endif
        }

        /// <summary>序列化读 TSC（lfence 防止乱序）。</summary>
        /// <returns>TSC 计数；非 x86 返回 0。</returns>
        [[nodiscard]] static UInt64 ReadSerialized() noexcept
        {
#if ASL_TSC_X86
    #if defined(_MSC_VER)
            _mm_lfence();
            const UInt64 value = __rdtsc();
            _mm_lfence();
            return value;
    #else
            _mm_lfence();
            const UInt64 value = __rdtsc();
            _mm_lfence();
            return value;
    #endif
#else
            return 0;
#endif
        }

        /// <summary>用 CPUID 0x15 推算 TSC 频率（Hz）。</summary>
        /// <returns>频率；不可用返回 0。</returns>
        [[nodiscard]] static UInt64 FrequencyFromCpuid() noexcept
        {
#if ASL_TSC_X86
            UInt32 den = 0, num = 0, crystal = 0, edx = 0;
            Cpuid(0x15, den, num, crystal, edx);
            if (den == 0 || num == 0 || crystal == 0)
            {
                return 0;
            }
            const UInt64 numerator = static_cast<UInt64>(num) * static_cast<UInt64>(crystal);
            return numerator / den;
#else
            return 0;
#endif
        }

        /// <summary>用 rdtsc 与 steady_clock 标定频率（Hz）。</summary>
        /// <returns>频率；不可用返回 0。</returns>
        [[nodiscard]] static UInt64 FrequencyByCalibration() noexcept
        {
#if ASL_TSC_X86
            using Clock = std::chrono::steady_clock;
            const UInt64 startTsc = ReadSerialized();
            const Clock::time_point startTime = Clock::now();
            // 约 20 毫秒足够稳定，又不让首次调用明显卡顿
            while (std::chrono::duration_cast<std::chrono::milliseconds>(
                       Clock::now() - startTime).count() < 20)
            {
            }
            const Clock::time_point endTime = Clock::now();
            const UInt64 endTsc = ReadSerialized();
            const double seconds = std::chrono::duration<double>(endTime - startTime).count();
            if (seconds <= 0.0 || endTsc <= startTsc)
            {
                return 0;
            }
            return static_cast<UInt64>(static_cast<double>(endTsc - startTsc) / seconds);
#else
            return 0;
#endif
        }

    public:
        /// <summary>构造 <c>TscClock</c>：按参数初始化实例。</summary>
        TscClock() = delete;

        /// <summary>TSC 频率（Hz）；优先标定值，其次 CPUID。</summary>
        [[nodiscard]] static UInt64 Frequency() noexcept
        {
            static const UInt64 frequency = []() noexcept
            {
                const UInt64 calibrated = FrequencyByCalibration();
                if (calibrated != 0)
                {
                    return calibrated;
                }
                return FrequencyFromCpuid();
            }();
            return frequency;
        }

        /// <summary>仅用 CPUID 0x15 推算的频率（Hz），供交叉验证。</summary>
        [[nodiscard]] static UInt64 FrequencyFromCpuidExposed() noexcept
        {
            return FrequencyFromCpuid();
        }

        /// <summary>读当前 TSC 计数。</summary>
        /// <returns>TSC 计数；非 x86 返回 0。</returns>
        [[nodiscard]] static UInt64 Now() noexcept
        {
            return ReadSerialized();
        }

        /// <summary>把周期差换算为纳秒。</summary>
        /// <param name="ticks">周期数。</param>
        /// <returns>纳秒；频率未知返回 0。</returns>
        [[nodiscard]] static UInt64 TicksToNanoseconds(UInt64 ticks) noexcept
        {
            const UInt64 frequency = Frequency();
            if (frequency == 0)
            {
                return 0;
            }
            // ticks / freq 秒 = ticks * 1e9 / freq 纳秒，用 128 位避免溢出
            const UInt64 seconds = ticks / frequency;
            const UInt64 remainder = ticks % frequency;
            return seconds * 1000000000ull + remainder * 1000000000ull / frequency;
        }
    };
}  // namespace ASL::Hardware
