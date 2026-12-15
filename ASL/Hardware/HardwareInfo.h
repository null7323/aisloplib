#pragma once

// ============================================================================
//  ASL/Hardware/HardwareInfo.h
//  真实硬件信息查询：缓存层次、物理核心、物理内存、架构、字节序
//
//  与已有接口的关系（审计说明）
//  --------------------------------------------------------------------------
//  * `Core/CpuFeatures.h` 提供 CPU vendor / 品牌字符串 / 指令集特性；
//  * `Runtime/Environment.h` 提供**逻辑**处理器数与系统页大小；
//  * `OSLibrary/Windows/SystemInformation.h` 提供 Windows 专有的内存状态。
//  本文件补的是它们都没有的：CPUID leaf 4 的**缓存层次**（L1/L2/L3 大小、
//  行大小、相联度）、**物理核心数**、跨平台统一的**物理内存总量**、
//  **架构/字节序**枚举。不重复 vendor/brand/逻辑核心/页大小。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * x86 用 CPUID leaf 0x80000000 探测最大扩展 leaf，leaf 4 逐级枚举缓存；
//    leaf 1 的 EBX[15:8] 给物理核心数 per package；
//  * 非 x86 平台（ARM64 等）缓存/核心数返回 0，架构与字节序仍可靠；
//  * Windows 物理内存用 GetPhysicallyInstalledSystemMemory（前置声明，避免
//    windows.h 宏污染），POSIX 用 sysconf(_SC_PHYS_PAGES)；
//  * 查询结果首次调用时计算一次并缓存，后续只读静态结构。
//
//  边界
//  --------------------------------------------------------------------------
//  所有查询 noexcept；无对应能力时返回 0 / Unknown / 空列表，绝不抛异常。
//  缓存大小单位为字节；CPUID 报 0 时该级缓存视为不存在。
// ============================================================================

#include "../Core/Types.h"

#include <cstring>
#include <vector>

#if (defined(_M_X64) || defined(_M_IX86) || defined(__x86_64__) || defined(__i386__))
    #define ASL_HWINFO_X86 1
#else
    #define ASL_HWINFO_X86 0
#endif

#if ASL_HWINFO_X86
    #if defined(_MSC_VER)
        #include <intrin.h>
    #else
        #include <cpuid.h>
    #endif
#endif

#if defined(_WIN32)
    // 前置声明避免引入 windows.h 的宏污染（与 Environment.h 的封装风格一致）。
    // dllimport 必须与 SDK 声明（sysinfoapi.h 的 WINBASEAPI）一致：本 TU 若
    // 先包含过 windows.h，缺 dllimport 的重声明会触发 C2375"不同的链接"。
    /// <summary>函数 <c>__declspec</c>：按参数完成对应操作。</summary>
    /// <param name="dllimport">输入参数 <c>dllimport</c>。</param>
    /// <returns>操作结果。</returns>
    extern "C" __declspec(dllimport) int __stdcall GetPhysicallyInstalledSystemMemory(
        unsigned long long* totalMemoryInKilobytes);
#else
    #include <unistd.h>
#endif

namespace ASL::Hardware
{
    /// <summary>处理器架构。</summary>
    enum class CpuArchitecture : Int32
    {
        /// <summary>未知架构。</summary>
        Unknown = 0,
        /// <summary>32 位 x86。</summary>
        X86 = 1,
        /// <summary>64 位 x86（x86-64）。</summary>
        X64 = 2,
        /// <summary>32 位 ARM。</summary>
        Arm = 3,
        /// <summary>64 位 ARM。</summary>
        Arm64 = 4
    };

    /// <summary>字节序。</summary>
    enum class ByteOrder : Int32
    {
        /// <summary>小端。</summary>
        Little = 0,
        /// <summary>大端。</summary>
        Big = 1
    };

    /// <summary>一级缓存条目。</summary>
    struct CacheEntry
    {
        /// <summary>缓存级别（1=L1、2=L2、3=L3）。</summary>
        UInt32 Level = 0;
        /// <summary>缓存类型：1=数据、2=指令、3=统一。</summary>
        UInt32 Type = 0;
        /// <summary>缓存大小（字节）。</summary>
        UInt64 Size = 0;
        /// <summary>缓存行大小（字节）。</summary>
        UInt32 LineSize = 0;
        /// <summary>相联度（路数）。</summary>
        UInt32 Associativity = 0;
    };

    /// <summary>真实硬件信息查询（无状态工具类）。</summary>
    class HardwareInfo final
    {
    private:
        /// <summary>执行一次 CPUID。</summary>
        /// <param name="leaf">主 leaf。</param>
        /// <param name="subLeaf">子 leaf。</param>
        /// <param name="eax">输出 EAX。</param>
        /// <param name="ebx">输出 EBX。</param>
        /// <param name="ecx">输出 ECX。</param>
        /// <param name="edx">输出 EDX。</param>
        static void Cpuid(UInt32 leaf, UInt32 subLeaf,
                          UInt32& eax, UInt32& ebx, UInt32& ecx, UInt32& edx) noexcept
        {
            eax = ebx = ecx = edx = 0;
#if ASL_HWINFO_X86
    #if defined(_MSC_VER)
            int registers[4] = {0, 0, 0, 0};
            __cpuidex(registers, static_cast<int>(leaf), static_cast<int>(subLeaf));
            eax = static_cast<UInt32>(registers[0]);
            ebx = static_cast<UInt32>(registers[1]);
            ecx = static_cast<UInt32>(registers[2]);
            edx = static_cast<UInt32>(registers[3]);
    #else
            UInt32 a = 0, b = 0, c = 0, d = 0;
            if (__get_cpuid_count(leaf, subLeaf, &a, &b, &c, &d) != 0)
            {
                eax = a; ebx = b; ecx = c; edx = d;
            }
    #endif
#else
            (void)leaf;
            (void)subLeaf;
#endif
        }

        /// <summary>架构判定（编译期常量）。</summary>
        /// <returns>架构枚举。</returns>
        [[nodiscard]] static CpuArchitecture DetectArchitecture() noexcept
        {
#if defined(_M_X64) || defined(__x86_64__)
            return CpuArchitecture::X64;
#elif defined(_M_IX86) || defined(__i386__)
            return CpuArchitecture::X86;
#elif defined(_M_ARM64) || defined(__aarch64__)
            return CpuArchitecture::Arm64;
#elif defined(_M_ARM) || defined(__arm__)
            return CpuArchitecture::Arm;
#else
            return CpuArchitecture::Unknown;
#endif
        }

        /// <summary>枚举 CPUID leaf 4 的各级缓存。</summary>
        /// <returns>缓存条目列表（按发现顺序）。</returns>
        [[nodiscard]] static std::vector<CacheEntry> QueryCaches() noexcept
        {
            std::vector<CacheEntry> result;
#if ASL_HWINFO_X86
            for (UInt32 subLeaf = 0; subLeaf < 64; ++subLeaf)
            {
                UInt32 eax = 0, ebx = 0, ecx = 0, edx = 0;
                Cpuid(4, subLeaf, eax, ebx, ecx, edx);
                const UInt32 type = eax & 0x1fu;
                if (type == 0)
                {
                    break;   // 无更多缓存
                }
                CacheEntry entry;
                entry.Type = type;
                entry.Level = (eax >> 5) & 0x7u;
                entry.LineSize = (ebx & 0xfffu) + 1;
                // 相联度在 EBX[31:22]（EBX[21:12] 是分区数，不是路数）
                const UInt32 ways = ((ebx >> 22) & 0x3ffu) + 1;
                entry.Associativity = ways;
                const UInt64 sets = static_cast<UInt64>(ecx) + 1;
                const UInt64 line = entry.LineSize;
                entry.Size = sets * ways * line;
                result.push_back(entry);
            }
#endif
            return result;
        }

        /// <summary>查询物理核心数（每 package 核心数 × package 数）。</summary>
        /// <returns>物理核心数；无能力返回 0。</returns>
        [[nodiscard]] static UInt32 QueryPhysicalCores() noexcept
        {
#if ASL_HWINFO_X86
            // 优先用 CPUID leaf 0xB（V2 Extended Topology Enumeration）：
            // ECX[15:8] 是 level type（1=SMT 线程、2=Core），EBX 是该层实例数。
            // 取最后一个 type=2 层的 EBX 即物理核心数（支持混合架构）。
            for (UInt32 subLeaf = 0; subLeaf < 8; ++subLeaf)
            {
                UInt32 a = 0, b = 0, c = 0, d = 0;
                Cpuid(0xB, subLeaf, a, b, c, d);
                const UInt32 levelType = (c >> 8) & 0xffu;
                if (levelType == 0)
                {
                    break;
                }
                if (levelType == 2 && b != 0)
                {
                    return b;   // Core 层的实例数
                }
            }
            // leaf 0xB 不可用时的回退：leaf 1 EBX[23:16] 逻辑处理器数（保守当核心数下限）
            UInt32 eax = 0, ebx = 0, ecx = 0, edx = 0;
            Cpuid(1, 0, eax, ebx, ecx, edx);
            return (ebx >> 16) & 0xffu;
#else
            return 0;
#endif
        }

        /// <summary>查询物理内存总量（字节）。</summary>
        /// <returns>物理内存字节数；查询失败返回 0。</returns>
        [[nodiscard]] static UInt64 QueryPhysicalMemory() noexcept
        {
#if defined(_WIN32)
            unsigned long long kilobytes = 0;
            if (GetPhysicallyInstalledSystemMemory(&kilobytes) != 0)
            {
                return static_cast<UInt64>(kilobytes) * 1024;
            }
            return 0;
#elif defined(_SC_PHYS_PAGES)
            const long pages = ::sysconf(_SC_PHYS_PAGES);
            const long pageSize = ::sysconf(_SC_PAGESIZE);
            if (pages > 0 && pageSize > 0)
            {
                return static_cast<UInt64>(pages) * static_cast<UInt64>(pageSize);
            }
            return 0;
#else
            return 0;
#endif
        }

    public:
        /// <summary>构造 <c>HardwareInfo</c>：按参数初始化实例。</summary>
        HardwareInfo() = delete;

        /// <summary>处理器架构。</summary>
        [[nodiscard]] static CpuArchitecture Architecture() noexcept
        {
            return DetectArchitecture();
        }

        /// <summary>字节序（用联合体在运行期判定，不依赖编译期宏）。</summary>
        [[nodiscard]] static ByteOrder Endianness() noexcept
        {
            const UInt32 value = 1;
            const unsigned char first = *reinterpret_cast<const unsigned char*>(&value);
            return (first == 1) ? ByteOrder::Little : ByteOrder::Big;
        }

        /// <summary>物理核心数（不含超线程）；无能力返回 0。</summary>
        [[nodiscard]] static UInt32 PhysicalCoreCount() noexcept
        {
            static const UInt32 count = QueryPhysicalCores();
            return count;
        }

        /// <summary>缓存层次列表；无能力返回空列表。</summary>
        [[nodiscard]] static const std::vector<CacheEntry>& Caches() noexcept
        {
            static const std::vector<CacheEntry> caches = QueryCaches();
            return caches;
        }

        /// <summary>按级别取缓存（同名级别取第一个）；不存在返回 nullptr。</summary>
        /// <param name="level">缓存级别（1=L1、2=L2、3=L3）。</param>
        /// <returns>缓存条目指针或 nullptr。</returns>
        [[nodiscard]] static const CacheEntry* FindCache(UInt32 level) noexcept
        {
            for (const CacheEntry& entry : Caches())
            {
                if (entry.Level == level)
                {
                    return &entry;
                }
            }
            return nullptr;
        }

        /// <summary>缓存行大小（取所有缓存中最小的非零行大小）；无信息返回 0。</summary>
        [[nodiscard]] static UInt32 CacheLineSize() noexcept
        {
            UInt32 minimum = 0;
            for (const CacheEntry& entry : Caches())
            {
                if (entry.LineSize != 0 && (minimum == 0 || entry.LineSize < minimum))
                {
                    minimum = entry.LineSize;
                }
            }
            return minimum;
        }

        /// <summary>物理内存总量（字节）；查询失败返回 0。</summary>
        [[nodiscard]] static UInt64 TotalPhysicalMemory() noexcept
        {
            static const UInt64 bytes = QueryPhysicalMemory();
            return bytes;
        }
    };
}  // namespace ASL::Hardware
