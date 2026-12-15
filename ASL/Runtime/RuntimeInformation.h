#pragma once

// ============================================================================
//  ASL/Runtime/RuntimeInformation.h
//  RuntimeInformation —— 对应 System.Runtime.InteropServices.RuntimeInformation
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 架构信息全部是**编译期常量分支**，没有运行时探测开销：进程架构由
//    编译器预定义宏决定；OS 架构在无仿真的常规部署下与进程架构一致。
//  * OSDescription 复用 Environment::OSVersion()（Windows 走 RtlGetVersion，
//    POSIX 走 uname），IsOSPlatform 复用 OperatingSystem 的判定，避免两套
//    互相矛盾的平台信息。
//  * RuntimeIdentifier 按 .NET RID 口径拼装："win-x64" / "linux-arm64" / …
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "OperatingSystem.h"
#include "Environment.h"

namespace ASL::Runtime
{
    /// <summary>对应 System.Runtime.InteropServices.Architecture</summary>
    enum class Architecture : UInt8
    {
        /// <summary>枚举值 <c>X86</c>。</summary>
        X86         = 0,
        /// <summary>枚举值 <c>X64</c>。</summary>
        X64         = 1,
        /// <summary>枚举值 <c>Arm</c>。</summary>
        Arm         = 2,
        /// <summary>枚举值 <c>Arm64</c>。</summary>
        Arm64       = 3,
        /// <summary>枚举值 <c>Wasm</c>。</summary>
        Wasm        = 4,
        /// <summary>枚举值 <c>S390x</c>。</summary>
        S390x       = 5,
        /// <summary>枚举值 <c>LoongArch64</c>。</summary>
        LoongArch64 = 6,
        /// <summary>枚举值 <c>Armv6</c>。</summary>
        Armv6       = 7,
        /// <summary>枚举值 <c>Ppc64le</c>。</summary>
        Ppc64le     = 8,
        /// <summary>枚举值 <c>RiscV64</c>。</summary>
        RiscV64     = 9,
    };

    /// <summary>类型 <c>RuntimeInformation</c>：职责与用法见下列公开成员。</summary>
    class RuntimeInformation final
    {
    private:
        /// <summary>提供 <c>CurrentArchitecture</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Architecture CurrentArchitecture() noexcept
        {
#if defined(_M_X64) || defined(__x86_64__) || defined(__amd64__)
            return Architecture::X64;
#elif defined(_M_ARM64) || defined(__aarch64__)
            return Architecture::Arm64;
#elif defined(_M_IX86) || defined(__i386__) || defined(_X86_)
            return Architecture::X86;
#elif defined(__arm__) || defined(_M_ARM)
            return Architecture::Armv6;
#elif defined(__wasm__) || defined(__EMSCRIPTEN__)
            return Architecture::Wasm;
#elif defined(__s390x__)
            return Architecture::S390x;
#elif defined(__loongarch64)
            return Architecture::LoongArch64;
#elif defined(__powerpc64__) || defined(__ppc64__)
            return Architecture::Ppc64le;
#elif defined(__riscv) && (__riscv_xlen == 64)
            return Architecture::RiscV64;
#else
            return Architecture::X64;
#endif
        }

        /// <summary>提供 <c>CurrentOSName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr const char* CurrentOSName() noexcept
        {
#if ASL_PLATFORM_WINDOWS
            return "win";
#elif defined(__APPLE__)
            return "osx";
#elif defined(__FreeBSD__)
            return "freebsd";
#elif defined(__linux__)
            return "linux";
#else
            return "unknown";
#endif
        }

    public:
        /// <summary>框架描述（.NET 返回 ".NET 10.0.x"；ASL 返回库自身标识）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String FrameworkDescription()
        {
            return String("ASL eXtension Class Library 1.0 (C++20)");
        }

        /// <summary>操作系统描述，例如 "Windows 10.0.22631" / "Linux 6.8.0"</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String OSDescription()
        {
            return Environment::OSVersion();
        }

        /// <summary>提供 <c>OSArchitecture</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Architecture OSArchitecture() noexcept
        {
            return CurrentArchitecture();
        }

        /// <summary>提供 <c>ProcessArchitecture</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Architecture ProcessArchitecture() noexcept
        {
            return CurrentArchitecture();
        }

        /// <summary>.NET RID，例如 "win-x64"</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String RuntimeIdentifier()
        {
            return String(CurrentOSName()) + String("-") + String(ArchitectureName(CurrentArchitecture()));
        }

        /// <summary>判断 <c>IsOSPlatform</c> 描述的条件是否成立。</summary>
        /// <param name="platform">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsOSPlatform(const OSPlatform& platform) noexcept
        {
            return OperatingSystem::IsOSPlatform(platform);
        }

        /// <summary>提供 <c>ArchitectureName</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr const char* ArchitectureName(Architecture value) noexcept
        {
            switch (value)
            {
                case Architecture::X86:         return "x86";
                case Architecture::X64:         return "x64";
                case Architecture::Arm:         return "arm";
                case Architecture::Arm64:       return "arm64";
                case Architecture::Wasm:        return "wasm";
                case Architecture::S390x:       return "s390x";
                case Architecture::LoongArch64: return "loongarch64";
                case Architecture::Armv6:       return "armv6";
                case Architecture::Ppc64le:     return "ppc64le";
                case Architecture::RiscV64:     return "riscv64";
                default:                        return "unknown";
            }
        }
    };
}  // namespace ASL::Runtime

namespace ASL
{
    /// <summary>别名 <c>Runtime::Architecture</c>：等价于声明中的目标类型。</summary>
    using Runtime::Architecture;
    /// <summary>别名 <c>Runtime::RuntimeInformation</c>：等价于声明中的目标类型。</summary>
    using Runtime::RuntimeInformation;
}  // namespace ASL
