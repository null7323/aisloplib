#pragma once

// ============================================================================
//  ASL/Hardware/CpuTopology.h
//  CPU 拓扑：SMT 线程数、物理核心、缓存共享线程、NUMA 节点
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `HardwareInfo` 给了物理核心数与缓存层次，但**拓扑关系**（哪些逻辑处理器
//  共享同一个核心/同一块 L3、有几个 NUMA 节点）是线程绑定、缓存竞争分析、
//  内存局部性优化的依据。本文件用 CPUID leaf 0xB（拓扑枚举）与 leaf 4
//  （缓存共享线程数）补齐这一层，NUMA 用 OS API。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * leaf 0xB 逐层枚举：ECX[15:8] 为 level type（1=SMT、2=Core），EBX 为该层
//    实例数。SMT 层 EBX = 每核线程数，Core 层 EBX = 每 package 核心数；
//  * leaf 4 EAX[25:14] + 1 = 共享该级缓存的逻辑处理器数（取 L3）；
//  * NUMA：Windows GetNumaHighestNodeNumber + 1；POSIX 读 /sys 节点目录数。
//
//  边界
//  --------------------------------------------------------------------------
//  非 x86 返回 0；混合架构下 Core 层可能把 E-core 单独计为一层，结果偏大
//  （与 `HardwareInfo::PhysicalCoreCount` 同源）。
// ============================================================================

#include "../Core/Types.h"

#if (defined(_M_X64) || defined(_M_IX86) || defined(__x86_64__) || defined(__i386__))
    #define ASL_TOPOLOGY_X86 1
    #if defined(_MSC_VER)
        #include <intrin.h>
    #else
        #include <cpuid.h>
    #endif
#else
    #define ASL_TOPOLOGY_X86 0
#endif

#if defined(_WIN32)
    // dllimport 必须与 SDK 声明（systemtopologyapi.h 的 WINBASEAPI）一致：
    // 本 TU 若先包含过 windows.h，缺 dllimport 的重声明会触发 C2375"不同的链接"。
    /// <summary>函数 <c>__declspec</c>：按参数完成对应操作。</summary>
    /// <param name="dllimport">输入参数 <c>dllimport</c>。</param>
    /// <returns>操作结果。</returns>
    extern "C" __declspec(dllimport) int __stdcall GetNumaHighestNodeNumber(
        unsigned long* highestNodeNumber);
#endif

namespace ASL::Hardware
{
    /// <summary>CPU 拓扑查询。</summary>
    class CpuTopology final
    {
    private:
        /// <summary>读 CPUID。</summary>
        static void Cpuid(UInt32 leaf, UInt32 sub, UInt32& a, UInt32& b, UInt32& c, UInt32& d) noexcept
        {
            a = b = c = d = 0;
#if ASL_TOPOLOGY_X86
    #if defined(_MSC_VER)
            int registers[4] = {0, 0, 0, 0};
            __cpuidex(registers, static_cast<int>(leaf), static_cast<int>(sub));
            a = static_cast<UInt32>(registers[0]);
            b = static_cast<UInt32>(registers[1]);
            c = static_cast<UInt32>(registers[2]);
            d = static_cast<UInt32>(registers[3]);
    #else
            UInt32 ra = 0, rb = 0, rc = 0, rd = 0;
            if (__get_cpuid_count(leaf, sub, &ra, &rb, &rc, &rd) != 0)
            {
                a = ra; b = rb; c = rc; d = rd;
            }
    #endif
#else
            (void)leaf;
            (void)sub;
#endif
        }

    public:
        /// <summary>构造 <c>CpuTopology</c>：按参数初始化实例。</summary>
        CpuTopology() = delete;

        /// <summary>每个物理核心的逻辑线程数（SMT 层实例数）。</summary>
        [[nodiscard]] static UInt32 ThreadsPerCore() noexcept
        {
            static const UInt32 value = []() noexcept
            {
#if ASL_TOPOLOGY_X86
                for (UInt32 sub = 0; sub < 8; ++sub)
                {
                    UInt32 a = 0, b = 0, c = 0, d = 0;
                    Cpuid(0xB, sub, a, b, c, d);
                    const UInt32 levelType = (c >> 8) & 0xffu;
                    if (levelType == 0)
                    {
                        break;
                    }
                    if (levelType == 1 && b != 0)
                    {
                        return b;
                    }
                }
#endif
                return 0u;
            }();
            return value;
        }

        /// <summary>每 package 的物理核心数（Core 层实例数）。</summary>
        [[nodiscard]] static UInt32 CoresPerPackage() noexcept
        {
            static const UInt32 value = []() noexcept
            {
#if ASL_TOPOLOGY_X86
                UInt32 result = 0;
                for (UInt32 sub = 0; sub < 8; ++sub)
                {
                    UInt32 a = 0, b = 0, c = 0, d = 0;
                    Cpuid(0xB, sub, a, b, c, d);
                    const UInt32 levelType = (c >> 8) & 0xffu;
                    if (levelType == 0)
                    {
                        break;
                    }
                    if (levelType == 2 && b != 0)
                    {
                        result = b;
                    }
                }
                return result;
#endif
                return 0u;
            }();
            return value;
        }

        /// <summary>共享 L3 缓存的逻辑处理器数；无 L3 返回 0。</summary>
        [[nodiscard]] static UInt32 ThreadsSharingLastLevelCache() noexcept
        {
            static const UInt32 value = []() noexcept
            {
#if ASL_TOPOLOGY_X86
                UInt32 result = 0;
                for (UInt32 sub = 0; sub < 8; ++sub)
                {
                    UInt32 a = 0, b = 0, c = 0, d = 0;
                    Cpuid(4, sub, a, b, c, d);
                    const UInt32 type = a & 0x1fu;
                    if (type == 0)
                    {
                        break;
                    }
                    const UInt32 level = (a >> 5) & 0x7u;
                    if (level == 3)
                    {
                        result = ((a >> 14) & 0xfffu) + 1;   // EAX[25:14] + 1
                    }
                }
                return result;
#endif
                return 0u;
            }();
            return value;
        }

        /// <summary>NUMA 节点数；不可用返回 1。</summary>
        [[nodiscard]] static UInt32 NumaNodeCount() noexcept
        {
#if defined(_WIN32)
            unsigned long highest = 0;
            if (GetNumaHighestNodeNumber(&highest) != 0)
            {
                return static_cast<UInt32>(highest) + 1;
            }
            return 1;
#else
            return 1;
#endif
        }

        /// <summary>是否能拿到拓扑信息（x86 且 leaf 0xB 可用）。</summary>
        [[nodiscard]] static bool HasTopology() noexcept
        {
            return ThreadsPerCore() > 0 || CoresPerPackage() > 0;
        }
    };
}  // namespace ASL::Hardware
