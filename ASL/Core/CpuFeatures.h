#pragma once

// ============================================================================
//  ASL/Core/CpuFeatures.h
//  运行期 CPU 指令集探测
//
//  为什么需要运行期探测：
//    编译期宏（__AVX2__ 等）描述的是"编译器允许生成哪些指令"，而分发决策
//    必须按"当前这台机器实际支持哪些指令"来做。库以基线 x86-64 编译，
//    只有在探测到对应能力时才进入加速路径，这样同一个二进制可以在
//    老机器上正常运行、在新机器上跑满速。
//
//  用法：
//      if (CpuFeatures::HasAesNi())
//      {
//          EncryptBlockHardware(...);
//      }
//
//  说明：
//    * 非 x86 平台（ARM64 等）所有查询恒为 false，加速路径自动退化为
//      纯软件实现；
//    * 结果在首次查询时计算一次并缓存，后续查询只读一个静态结构体。
// ============================================================================

#include "Types.h"

#include <cstring>

#if (defined(_M_X64) || defined(_M_IX86) || defined(__x86_64__) || defined(__i386__))
    #define ASL_ARCH_X86 1
#else
    #define ASL_ARCH_X86 0
#endif

#if ASL_ARCH_X86
    #if defined(_MSC_VER)
        #include <intrin.h>
    #else
        #include <cpuid.h>
    #endif
#endif

namespace ASL
{
    /// <summary>类型 <c>CpuFeatures</c>：职责与用法见下列公开成员。</summary>
    class CpuFeatures
    {
    private:
        /// <summary>类型 <c>CapabilitySet</c>：职责与用法见下列公开成员。</summary>
        struct CapabilitySet
        {
            /// <summary>保存 <c>sse2</c> 的状态；类型与取值范围见声明。</summary>
            bool sse2;
            /// <summary>保存 <c>sse41</c> 的状态；类型与取值范围见声明。</summary>
            bool sse41;
            /// <summary>保存 <c>sse42</c> 的状态；类型与取值范围见声明。</summary>
            bool sse42;
            /// <summary>保存 <c>fma</c> 的状态；类型与取值范围见声明。</summary>
            bool fma;
            /// <summary>保存 <c>avx512f</c> 的状态；类型与取值范围见声明。</summary>
            bool avx512f;
            /// <summary>保存 <c>aesNi</c> 的状态；类型与取值范围见声明。</summary>
            bool aesNi;
            /// <summary>保存 <c>sha</c> 的状态；类型与取值范围见声明。</summary>
            bool sha;
            /// <summary>保存 <c>pclmulqdq</c> 的状态；类型与取值范围见声明。</summary>
            bool pclmulqdq;
            /// <summary>保存 <c>avx</c> 的状态；类型与取值范围见声明。</summary>
            bool avx;
            /// <summary>保存 <c>avx2</c> 的状态；类型与取值范围见声明。</summary>
            bool avx2;
        };

        /// <summary>执行一条 CPUID 指令；在不支持的平台上返回全 0</summary>
        static void QueryCpuid(UInt32 leaf, UInt32 subLeaf,
                               UInt32& eax, UInt32& ebx, UInt32& ecx, UInt32& edx) noexcept
        {
            eax = 0;
            ebx = 0;
            ecx = 0;
            edx = 0;
#if ASL_ARCH_X86
    #if defined(_MSC_VER)
            int registers[4];
            __cpuidex(registers, static_cast<int>(leaf), static_cast<int>(subLeaf));
            eax = static_cast<UInt32>(registers[0]);
            ebx = static_cast<UInt32>(registers[1]);
            ecx = static_cast<UInt32>(registers[2]);
            edx = static_cast<UInt32>(registers[3]);
    #else
            unsigned int a = 0;
            unsigned int b = 0;
            unsigned int c = 0;
            unsigned int d = 0;
            if (__get_cpuid_count(leaf, subLeaf, &a, &b, &c, &d) != 0)
            {
                eax = static_cast<UInt32>(a);
                ebx = static_cast<UInt32>(b);
                ecx = static_cast<UInt32>(c);
                edx = static_cast<UInt32>(d);
            }
    #endif
#else
            (void)leaf;
            (void)subLeaf;
#endif
        }

        /// <summary>读取 XCR0：判断操作系统是否保存了 YMM 状态</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 ReadXcr0() noexcept
        {
#if ASL_ARCH_X86 && defined(_MSC_VER)
            return static_cast<UInt64>(_xgetbv(0));
#elif ASL_ARCH_X86
            UInt32 low = 0;
            UInt32 high = 0;
            __asm__ __volatile__("xgetbv" : "=a"(low), "=d"(high) : "c"(0));
            return (static_cast<UInt64>(high) << 32) | low;
#else
            return 0;
#endif
        }

        /// <summary>提供 <c>Detect</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const CapabilitySet& Detect() noexcept
        {
            // 函数内静态变量：C++11 起保证线程安全的一次性初始化
            static const CapabilitySet capabilities = []() noexcept
            {
                CapabilitySet result{ false, false, false, false, false, false, false, false, false, false };
#if ASL_ARCH_X86
                UInt32 eax = 0;
                UInt32 ebx = 0;
                UInt32 ecx = 0;
                UInt32 edx = 0;

                QueryCpuid(0, 0, eax, ebx, ecx, edx);
                UInt32 maximumLeaf = eax;
                if (maximumLeaf < 1)
                {
                    return result;
                }

                QueryCpuid(1, 0, eax, ebx, ecx, edx);
                result.sse2 = (edx & (1u << 26)) != 0;
                result.sse41 = (ecx & (1u << 19)) != 0;
                result.sse42 = (ecx & (1u << 20)) != 0;
                result.fma = (ecx & (1u << 12)) != 0;
                result.aesNi = (ecx & (1u << 25)) != 0;
                result.pclmulqdq = (ecx & (1u << 1)) != 0;

                // AVX 需要三者同时成立：CPUID 报告支持、OSXSAVE 置位、
                // 且 XCR0 的 XMM/YMM 位都已由操作系统保存。
                bool osxsave = (ecx & (1u << 27)) != 0;
                bool cpuAvx = (ecx & (1u << 28)) != 0;
                bool avxUsable = false;
                if (osxsave && cpuAvx)
                {
                    UInt64 xcr0 = ReadXcr0();
                    avxUsable = (xcr0 & 0x6) == 0x6;
                }
                result.avx = avxUsable;

                if (maximumLeaf >= 7)
                {
                    QueryCpuid(7, 0, eax, ebx, ecx, edx);
                    result.avx2 = avxUsable && ((ebx & (1u << 5)) != 0);
                    result.sha = (ebx & (1u << 29)) != 0;
                    // AVX-512 除了 CPUID 位，还要求 OS 保存 ZMM / opmask 状态
                    UInt64 xcr0 = osxsave ? ReadXcr0() : 0;
                    bool zmmState = (xcr0 & 0xE0) == 0xE0;
                    result.avx512f = zmmState && ((ebx & (1u << 16)) != 0);
                }
#endif
                return result;
            }();
            return capabilities;
        }

    public:
        /// <summary>提供 <c>CpuFeatures</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CpuFeatures() = delete;

        /// <summary>SSE2（x86-64 的基线指令集）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool HasSse2() noexcept
        {
            return Detect().sse2;
        }

        /// <summary>SSE4.1：blend / 取整 / 32 位乘法等</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool HasSse41() noexcept
        {
            return Detect().sse41;
        }

        /// <summary>FMA3：融合乘加（AVX2 平台通常同时具备）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool HasFma() noexcept
        {
            return Detect().fma;
        }

        /// <summary>AVX-512 基础指令集（F 扩展）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool HasAvx512F() noexcept
        {
            return Detect().avx512f;
        }

        /// <summary>SSE4.2（含 CRC32 指令）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool HasSse42() noexcept
        {
            return Detect().sse42;
        }

        /// <summary>AES-NI：AESENC / AESDEC / AESIMC 等指令</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool HasAesNi() noexcept
        {
            return Detect().aesNi;
        }

        /// <summary>SHA 扩展：SHA256RNDS2 / SHA256MSG1 / SHA256MSG2</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool HasShaExtensions() noexcept
        {
            return Detect().sha;
        }

        /// <summary>PCLMULQDQ：无进位乘法，GHASH 加速用</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool HasPclmulqdq() noexcept
        {
            return Detect().pclmulqdq;
        }

        /// <summary>判断当前对象是否具有 <c>HasAvx</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool HasAvx() noexcept
        {
            return Detect().avx;
        }

        /// <summary>判断当前对象是否具有 <c>HasAvx2</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool HasAvx2() noexcept
        {
            return Detect().avx2;
        }

        /// <summary>厂商字符串，例如 "GenuineIntel"；非 x86 平台返回空串</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static const char* Vendor() noexcept
        {
            // 用一个小结构体包住数组：lambda 不能直接返回数组，
            // 而返回局部数组的指针会立刻悬空。
            struct TextHolder
            {
                char data[13];
            };

            static const TextHolder holder = []() noexcept
            {
                TextHolder text = {};
#if ASL_ARCH_X86
                UInt32 eax = 0;
                UInt32 ebx = 0;
                UInt32 ecx = 0;
                UInt32 edx = 0;
                QueryCpuid(0, 0, eax, ebx, ecx, edx);
                std::memcpy(text.data, &ebx, 4);
                std::memcpy(text.data + 4, &edx, 4);
                std::memcpy(text.data + 8, &ecx, 4);
#endif
                return text;
            }();
            return holder.data;
        }

        /// <summary>
        /// 品牌字符串（CPUID 0x80000002..4），例如 "Intel(R) Core(TM) i7-..."。
        /// 注意：这是 CPU 型号名，不是"特性"名；非 x86 平台返回空串。
        /// </summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static const char* BrandName() noexcept
        {
            struct TextHolder
            {
                char data[49];
            };

            static const TextHolder holder = []() noexcept
            {
                TextHolder text = {};
#if ASL_ARCH_X86
                UInt32 eax = 0;
                UInt32 ebx = 0;
                UInt32 ecx = 0;
                UInt32 edx = 0;
                QueryCpuid(0x80000000u, 0, eax, ebx, ecx, edx);
                if (eax < 0x80000004u)
                {
                    return text;
                }
                for (UInt32 leaf = 0; leaf < 3; ++leaf)
                {
                    QueryCpuid(0x80000002u + leaf, 0, eax, ebx, ecx, edx);
                    std::memcpy(text.data + leaf * 16 + 0, &eax, 4);
                    std::memcpy(text.data + leaf * 16 + 4, &ebx, 4);
                    std::memcpy(text.data + leaf * 16 + 8, &ecx, 4);
                    std::memcpy(text.data + leaf * 16 + 12, &edx, 4);
                }
                // 去掉品牌串前面的空格
                SizeType offset = 0;
                while (text.data[offset] == ' ')
                {
                    ++offset;
                }
                if (offset != 0)
                {
                    std::memmove(text.data, text.data + offset, sizeof(text.data) - offset);
                }
#endif
                return text;
            }();
            return holder.data;
        }

    };
}  // namespace ASL
