#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/SystemInformation.h
//  系统信息：版本、机器、内存、屏幕、目录
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 版本号走 ntdll 的 RtlGetVersion：GetVersionEx 在 Win8.1 之后对没有
//     声明兼容性清单的进程会撒谎（固定返回 6.2），这是众所周知的坑。
//     RtlGetVersion 通过 GetProcAddress 动态解析，不引入 ntdll 链接依赖。
//  2. 句柄/字符串一律在内部转换成 <c>void*</c> 与 <c>String</c>，
//     公开接口不出现任何 Win32 类型。
//  3. 所有查询都允许失败并返回"未知"而不是抛异常：
//     系统信息属于诊断类数据，拿不到时让调用方自己决定要不要报错。
//  4. 时间量统一用毫秒 / FILETIME（100ns since 1601）表示，
//     不在这里依赖 Time/DateTime.h——平台层不应该拖进整个时间库。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../String.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Internal/Api.h"

    #include <cstdio>
    #include <cwchar>
    #include <utility>
    #include <vector>

namespace ASL::OSLibrary::Windows
{
    // ========================================================================
    //  处理器架构
    // ========================================================================

    /// <summary>处理器架构（数值与 <c>PROCESSOR_ARCHITECTURE_*</c> 一致）。</summary>
    enum class ProcessorArchitecture : UInt32
    {
        /// <summary>未知。</summary>
        Unknown = 0xFFFF,
        /// <summary>x86。</summary>
        X86 = 0,
        /// <summary>ARM（32 位）。</summary>
        Arm = 5,
        /// <summary>Itanium。</summary>
        Ia64 = 6,
        /// <summary>x64。</summary>
        Amd64 = 9,
        /// <summary>ARM64。</summary>
        Arm64 = 12,
    };

    /// <summary>把架构枚举转成稳定文本。</summary>
    /// <param name="architecture">架构。</param>
    /// <returns>例如 <c>"x64"</c> / <c>"ARM64"</c>；未知时返回 <c>"Unknown"</c>。</returns>
    [[nodiscard]] inline const char* ToString(ProcessorArchitecture architecture) noexcept
    {
        switch (architecture)
        {
            case ProcessorArchitecture::X86:   return "x86";
            case ProcessorArchitecture::Arm:   return "ARM";
            case ProcessorArchitecture::Ia64:  return "IA64";
            case ProcessorArchitecture::Amd64: return "x64";
            case ProcessorArchitecture::Arm64: return "ARM64";
            default:                           return "Unknown";
        }
    }

    // ========================================================================
    //  版本信息
    // ========================================================================

    /// <summary>操作系统版本信息。</summary>
    struct OsVersionInfo
    {
        /// <summary>主版本号。</summary>
        UInt32 MajorVersion = 0;
        /// <summary>次版本号。</summary>
        UInt32 MinorVersion = 0;
        /// <summary>内部版本号（build）。</summary>
        UInt32 BuildNumber = 0;
        /// <summary>修订号（来自 UBR 注册表项，取不到时为 0）。</summary>
        UInt32 Revision = 0;
        /// <summary>平台标识（Win32 上恒为 2）。</summary>
        UInt32 PlatformId = 0;
        /// <summary>Service Pack 主版本号。</summary>
        UInt16 ServicePackMajor = 0;
        /// <summary>Service Pack 次版本号。</summary>
        UInt16 ServicePackMinor = 0;
        /// <summary>套件掩码（<c>VER_SUITE_*</c> 的组合）。</summary>
        UInt16 SuiteMask = 0;
        /// <summary>产品类型：1 = 工作站，2 = 域控制器，3 = 服务器。</summary>
        UInt8 ProductType = 0;
        /// <summary>是否服务器版本。</summary>
        bool IsServer = false;
        /// <summary>市场名称，例如 <c>"Windows 11 24H2"</c>。</summary>
        String ProductName;
        /// <summary>"major.minor.build.revision" 形式的版本串。</summary>
        String VersionString;
    };

    // ========================================================================
    //  内存状态
    // ========================================================================

    /// <summary>物理内存与页面文件使用情况（对应 <c>MEMORYSTATUSEX</c>）。</summary>
    struct MemoryStatus
    {
        /// <summary>物理内存总量（字节）。</summary>
        UInt64 TotalPhysical = 0;
        /// <summary>可用物理内存（字节）。</summary>
        UInt64 AvailablePhysical = 0;
        /// <summary>提交限制总量（字节）。</summary>
        UInt64 TotalPageFile = 0;
        /// <summary>可用提交量（字节）。</summary>
        UInt64 AvailablePageFile = 0;
        /// <summary>用户态虚拟地址空间总量（字节）。</summary>
        UInt64 TotalVirtual = 0;
        /// <summary>可用用户态虚拟地址空间（字节）。</summary>
        UInt64 AvailableVirtual = 0;
        /// <summary>已用物理内存百分比（0..100）。</summary>
        UInt32 LoadPercent = 0;
    };

    // ========================================================================
    //  屏幕
    // ========================================================================

    /// <summary>屏幕度量。</summary>
    struct ScreenMetrics
    {
        /// <summary>主显示器宽度（像素）。</summary>
        Int32 PrimaryWidth = 0;
        /// <summary>主显示器高度（像素）。</summary>
        Int32 PrimaryHeight = 0;
        /// <summary>虚拟屏幕左上角 X（多显示器时可能为负）。</summary>
        Int32 VirtualLeft = 0;
        /// <summary>虚拟屏幕左上角 Y（多显示器时可能为负）。</summary>
        Int32 VirtualTop = 0;
        /// <summary>虚拟屏幕总宽度。</summary>
        Int32 VirtualWidth = 0;
        /// <summary>虚拟屏幕总高度。</summary>
        Int32 VirtualHeight = 0;
        /// <summary>显示器数量。</summary>
        UInt32 MonitorCount = 0;
        /// <summary>系统 DPI（96 表示 100% 缩放）。</summary>
        UInt32 Dpi = 96;
    };

    /// <summary>单个显示器的几何与身份。</summary>
    struct MonitorInfo
    {
        /// <summary>显示器矩形左边界（虚拟屏幕坐标）。</summary>
        Int32 Left = 0;
        /// <summary>显示器矩形上边界。</summary>
        Int32 Top = 0;
        /// <summary>显示器矩形右边界（不含）。</summary>
        Int32 Right = 0;
        /// <summary>显示器矩形下边界（不含）。</summary>
        Int32 Bottom = 0;
        /// <summary>工作区左边界（扣除任务栏）。</summary>
        Int32 WorkLeft = 0;
        /// <summary>工作区上边界。</summary>
        Int32 WorkTop = 0;
        /// <summary>工作区右边界。</summary>
        Int32 WorkRight = 0;
        /// <summary>工作区下边界。</summary>
        Int32 WorkBottom = 0;
        /// <summary>是否主显示器。</summary>
        bool IsPrimary = false;
        /// <summary>设备名，例如 <c>"\\\\.\\DISPLAY1"</c>。</summary>
        String DeviceName;
    };

    /// <summary>电源状态快照（对应 <c>SYSTEM_POWER_STATUS</c>）。</summary>
    struct PowerStatus
    {
        /// <summary>是否接交流电；未知时为 false。</summary>
        bool AcLineOnline = false;
        /// <summary>是否存在电池。</summary>
        bool BatteryPresent = false;
        /// <summary>是否正在充电。</summary>
        bool Charging = false;
        /// <summary>剩余电量百分比（0..100）；未知时为 255。</summary>
        UInt8 BatteryPercent = 255;
        /// <summary>剩余电池秒数；未知时为 0xFFFFFFFF。</summary>
        UInt32 BatteryLifeSeconds = 0xFFFFFFFFu;
        /// <summary>满电电池秒数；未知时为 0xFFFFFFFF。</summary>
        UInt32 BatteryFullLifeSeconds = 0xFFFFFFFFu;
    };

    // ========================================================================
    //  系统性能计数
    // ========================================================================

    /// <summary>系统级内存与对象计数（对应 <c>PERFORMANCE_INFORMATION</c>）。</summary>
    /// <remarks>
    /// 除 <c>PageSize</c> 与三个计数外，其余字段的单位都是**页**——
    /// 这是 <c>GetPerformanceInfo</c> 的原生单位。需要字节数时用
    /// <c>CommitTotalBytes()</c> 这类换算函数，别自己乘错。
    /// </remarks>
    struct PerformanceInfo
    {
        /// <summary>已提交页数（全系统）。</summary>
        UInt64 CommitTotal = 0;
        /// <summary>可提交上限（物理内存 + 页面文件）。</summary>
        UInt64 CommitLimit = 0;
        /// <summary>历史提交峰值。</summary>
        UInt64 CommitPeak = 0;
        /// <summary>物理内存总页数。</summary>
        UInt64 PhysicalTotal = 0;
        /// <summary>可用物理页数。</summary>
        UInt64 PhysicalAvailable = 0;
        /// <summary>系统缓存页数。</summary>
        UInt64 SystemCache = 0;
        /// <summary>内核占用总页数。</summary>
        UInt64 KernelTotal = 0;
        /// <summary>内核可分页页数。</summary>
        UInt64 KernelPaged = 0;
        /// <summary>内核不可分页页数。</summary>
        UInt64 KernelNonpaged = 0;
        /// <summary>页大小（字节）。</summary>
        UInt32 PageSize = 0;
        /// <summary>系统句柄总数。</summary>
        UInt32 HandleCount = 0;
        /// <summary>进程总数。</summary>
        UInt32 ProcessCount = 0;
        /// <summary>线程总数。</summary>
        UInt32 ThreadCount = 0;

        /// <summary>已提交字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] UInt64 CommitTotalBytes() const noexcept
        {
            return CommitTotal * PageSize;
        }

        /// <summary>可提交上限字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] UInt64 CommitLimitBytes() const noexcept
        {
            return CommitLimit * PageSize;
        }

        /// <summary>物理内存总字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] UInt64 PhysicalTotalBytes() const noexcept
        {
            return PhysicalTotal * PageSize;
        }

        /// <summary>可用物理内存字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] UInt64 PhysicalAvailableBytes() const noexcept
        {
            return PhysicalAvailable * PageSize;
        }
    };

    // ========================================================================
    //  SystemInformation
    // ========================================================================

    /// <summary>
    /// 只读系统信息门面，全部是静态函数。
    /// </summary>
    /// <remarks>
    /// 这些查询没有副作用，可以在任意线程并发调用（Win32 侧本身无状态）。
    /// </remarks>
    class SystemInformation final
    {
    private:
        /// <summary>RtlGetVersion 的入参结构，布局与 <c>OSVERSIONINFOEXW</c> 一致。</summary>
        struct NativeVersionInfo
        {
            /// <summary>结构大小（必须由调用方填写）。</summary>
            UInt32 Size;
            /// <summary>主版本号。</summary>
            UInt32 Major;
            /// <summary>次版本号。</summary>
            UInt32 Minor;
            /// <summary>内部版本号。</summary>
            UInt32 Build;
            /// <summary>平台标识。</summary>
            UInt32 Platform;
            /// <summary>Service Pack 描述。</summary>
            wchar_t ServicePack[128];
            /// <summary>Service Pack 主版本号。</summary>
            UInt16 ServicePackMajor;
            /// <summary>Service Pack 次版本号。</summary>
            UInt16 ServicePackMinor;
            /// <summary>套件掩码。</summary>
            UInt16 SuiteMask;
            /// <summary>产品类型。</summary>
            UInt8 ProductType;
            /// <summary>保留字段。</summary>
            UInt8 Reserved;
        };

        /// <summary>调用 ntdll 的 RtlGetVersion。</summary>
        /// <param name="info">输出结构。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool QueryNativeVersion(NativeVersionInfo& info) noexcept
        {
            using RtlGetVersionType = LONG (*)(void*);

            info = NativeVersionInfo{};
            info.Size = static_cast<UInt32>(sizeof(NativeVersionInfo));

            const HMODULE module = ::GetModuleHandleW(L"ntdll.dll");
            if (module == nullptr)
            {
                return false;
            }
            const auto function = reinterpret_cast<RtlGetVersionType>(
                reinterpret_cast<void*>(::GetProcAddress(module, "RtlGetVersion")));
            if (function == nullptr)
            {
                return false;
            }
            return function(&info) == 0;
        }

        /// <summary>由 build 号推断市场名称。</summary>
        /// <param name="major">主版本号。</param>
        /// <param name="build">内部版本号。</param>
        /// <returns>市场名称。</returns>
        [[nodiscard]] static String MarketingName(UInt32 major, UInt32 build)
        {
            if (major >= 10)
            {
                // Windows 11 从 build 22000 开始；22H2 起有多个 build 并存，
                // 这里按"该 build 首发时的功能更新"命名。
                if (build >= 26200)
                {
                    return String("Windows 11 25H2");
                }
                if (build >= 26100)
                {
                    return String("Windows 11 24H2");
                }
                if (build >= 22631)
                {
                    return String("Windows 11 23H2");
                }
                if (build >= 22621)
                {
                    return String("Windows 11 22H2");
                }
                if (build >= 22000)
                {
                    return String("Windows 11 21H2");
                }
                if (build >= 19045)
                {
                    return String("Windows 10 22H2");
                }
                if (build >= 19044)
                {
                    return String("Windows 10 21H2");
                }
                if (build >= 19043)
                {
                    return String("Windows 10 21H1");
                }
                if (build >= 19042)
                {
                    return String("Windows 10 20H2");
                }
                if (build >= 19041)
                {
                    return String("Windows 10 2004");
                }
                return String("Windows 10");
            }
            if (major == 6 && build >= 9600)
            {
                return String("Windows 8.1");
            }
            if (major == 6 && build >= 9200)
            {
                return String("Windows 8");
            }
            if (major == 6 && build >= 7600)
            {
                return String("Windows 7");
            }
            return String("Windows");
        }

        /// <summary>拼出 "major.minor.build.revision"。</summary>
        /// <param name="major">主版本号。</param>
        /// <param name="minor">次版本号。</param>
        /// <param name="build">内部版本号。</param>
        /// <param name="revision">修订号。</param>
        /// <returns>版本串。</returns>
        [[nodiscard]] static String ComposeVersion(UInt32 major, UInt32 minor, UInt32 build, UInt32 revision)
        {
            return String(std::to_string(major).c_str()) + "." +
                   std::to_string(minor).c_str() + "." +
                   std::to_string(build).c_str() + "." +
                   std::to_string(revision).c_str();
        }

        /// <summary>读取 UBR（Update Build Revision）。</summary>
        /// <returns>取不到时返回 0。</returns>
        [[nodiscard]] static UInt32 QueryRevision() noexcept
        {
            HKEY key = nullptr;
            if (::RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                                L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                                0, KEY_QUERY_VALUE, &key) != 0)
            {
                return 0;
            }
            DWORD value = 0;
            DWORD size = static_cast<DWORD>(sizeof(value));
            DWORD type = 0;
            const LONG status = ::RegQueryValueExW(key, L"UBR", nullptr, &type,
                                                  reinterpret_cast<LPBYTE>(&value), &size);
            ::RegCloseKey(key);
            if (status != 0 || type != REG_DWORD)
            {
                return 0;
            }
            return static_cast<UInt32>(value);
        }

        /// <summary>枚举显示器的回调。</summary>
        /// <param name="monitor">显示器句柄（未使用）。</param>
        /// <param name="device">设备上下文（未使用）。</param>
        /// <param name="rect">显示器矩形（未使用）。</param>
        /// <param name="parameter">指向计数的指针。</param>
        /// <returns>恒为 1 以继续枚举。</returns>
        static BOOL CALLBACK CountMonitorCallback(HMONITOR monitor, HDC device,
                                                  LPRECT rect, LPARAM parameter) noexcept
        {
            (void)monitor;
            (void)device;
            (void)rect;
            /// LPARAM 是整数：先经 NativeInteger 中转再 reinterpret_cast 成指针。
            if (parameter != 0)
            {
                ++(*reinterpret_cast<UInt32*>(reinterpret_cast<IntPtr>(static_cast<NativeInteger>(parameter))));
            }
            return 1;
        }

        /// <summary>枚举显示器的收集回调。</summary>
        /// <param name="monitor">显示器句柄。</param>
        /// <param name="device">设备上下文（未使用）。</param>
        /// <param name="rect">显示器矩形（未使用）。</param>
        /// <param name="parameter">指向 <c>std::vector&lt;MonitorInfo&gt;</c> 的指针。</param>
        /// <returns>恒为 1 以继续枚举。</returns>
        static BOOL CALLBACK CollectMonitorCallback(HMONITOR monitor, HDC device,
                                                   LPRECT rect, LPARAM parameter) noexcept
        {
            (void)device;
            (void)rect;
            if (parameter == 0) { return 1; }
            auto* output = reinterpret_cast<std::vector<MonitorInfo>*>(
                reinterpret_cast<IntPtr>(static_cast<NativeInteger>(parameter)));
            MONITORINFOEXW info{};
            info.cbSize = sizeof(MONITORINFOEXW);
            if (::GetMonitorInfoW(monitor,
                                  reinterpret_cast<MONITORINFO*>(&info)) != 0)
            {
                MonitorInfo item;
                item.Left = static_cast<Int32>(info.rcMonitor.left);
                item.Top = static_cast<Int32>(info.rcMonitor.top);
                item.Right = static_cast<Int32>(info.rcMonitor.right);
                item.Bottom = static_cast<Int32>(info.rcMonitor.bottom);
                item.WorkLeft = static_cast<Int32>(info.rcWork.left);
                item.WorkTop = static_cast<Int32>(info.rcWork.top);
                item.WorkRight = static_cast<Int32>(info.rcWork.right);
                item.WorkBottom = static_cast<Int32>(info.rcWork.bottom);
                item.IsPrimary = (info.dwFlags & MONITORINFOF_PRIMARY) != 0;
                const std::size_t length = std::wcslen(info.szDevice);
                item.DeviceName = Internal::Narrow(info.szDevice, static_cast<int>(length));
                output->push_back(std::move(item));
            }
            return 1;
        }

    public:
        // --------------------------------------------------------------------
        //  版本 / 机器
        // --------------------------------------------------------------------

        /// <summary>查询操作系统版本（失败时返回全零结构）。</summary>
        /// <returns>版本信息。</returns>
        [[nodiscard]] static OsVersionInfo OsVersion()
        {
            OsVersionInfo result;
            NativeVersionInfo native{};
            if (!QueryNativeVersion(native))
            {
                return result;
            }

            result.MajorVersion = native.Major;
            result.MinorVersion = native.Minor;
            result.BuildNumber = native.Build;
            result.PlatformId = native.Platform;
            result.ServicePackMajor = native.ServicePackMajor;
            result.ServicePackMinor = native.ServicePackMinor;
            result.SuiteMask = native.SuiteMask;
            result.ProductType = native.ProductType;
            result.IsServer = native.ProductType != 1;   // VER_NT_WORKSTATION == 1
            result.Revision = QueryRevision();
            result.ProductName = MarketingName(native.Major, native.Build);
            result.VersionString = ComposeVersion(native.Major, native.Minor,
                                                  native.Build, result.Revision);
            return result;
        }

        /// <summary>计算机名（NetBIOS 名，最长 15 字符）。</summary>
        /// <returns>名称；失败时返回空串。</returns>
        [[nodiscard]] static String ComputerName()
        {
            wchar_t buffer[256] = {};
            DWORD length = static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0]));
            if (::GetComputerNameW(buffer, &length) == 0)
            {
                return String();
            }
            return Internal::Narrow(buffer, static_cast<int>(length));
        }

        /// <summary>计算机的 DNS 主机名（可能含域名后缀）。</summary>
        /// <returns>名称；失败时返回空串。</returns>
        [[nodiscard]] static String DnsHostName()
        {
            wchar_t buffer[256] = {};
            DWORD length = static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0]));
            if (::GetComputerNameExW(ComputerNameDnsHostname, buffer, &length) == 0)
            {
                return String();
            }
            return Internal::Narrow(buffer, static_cast<int>(length));
        }

        /// <summary>当前登录用户名。</summary>
        /// <returns>用户名；失败时返回空串。</returns>
        [[nodiscard]] static String UserName()
        {
            wchar_t buffer[256] = {};
            DWORD length = static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0]));
            if (::GetUserNameW(buffer, &length) == 0)
            {
                return String();
            }
            // GetUserNameW 把 '\0' 算进了 length
            if (length > 0)
            {
                --length;
            }
            return Internal::Narrow(buffer, static_cast<int>(length));
        }

        /// <summary>当前用户所属的域 / 工作组名。</summary>
        /// <returns>域名；取不到时返回空串。</returns>
        [[nodiscard]] static String UserDomain()
        {
            wchar_t buffer[256] = {};
            const DWORD written = ::GetEnvironmentVariableW(L"USERDOMAIN", buffer,
                                                            static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0])));
            if (written == 0)
            {
                return String();
            }
            return Internal::Narrow(buffer, static_cast<int>(written));
        }

        /// <summary>当前用户的配置文件目录（<c>%USERPROFILE%</c> 的真实值）。</summary>
        /// <returns>目录路径；失败时返回空串。</returns>
        [[nodiscard]] static String UserProfileDirectory()
        {
            HANDLE token = ::GetCurrentProcessToken();
            DWORD needed = 0;
            ::GetUserProfileDirectoryW(token, nullptr, &needed);
            if (needed == 0)
            {
                return String();
            }
            std::wstring buffer(static_cast<SizeType>(needed), L'\0');
            if (::GetUserProfileDirectoryW(token, buffer.data(), &needed) == 0)
            {
                return String();
            }
            return Internal::Narrow(buffer.c_str());
        }

        // --------------------------------------------------------------------
        //  处理器 / 内存
        // --------------------------------------------------------------------

        /// <summary>可用逻辑处理器数量（跨处理器组，等价于 .NET 的 <c>ProcessorCount</c>）。</summary>
        /// <returns>处理器数量；至少为 1。</returns>
        [[nodiscard]] static UInt32 ProcessorCount() noexcept
        {
            const DWORD count = ::GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
            if (count != 0)
            {
                return static_cast<UInt32>(count);
            }
            SYSTEM_INFO info{};
            ::GetSystemInfo(&info);
            return info.dwNumberOfProcessors != 0 ? static_cast<UInt32>(info.dwNumberOfProcessors) : 1u;
        }

        /// <summary>本机（不是进程）的处理器架构。</summary>
        /// <returns>架构。</returns>
        [[nodiscard]] static ProcessorArchitecture Architecture() noexcept
        {
            SYSTEM_INFO info{};
            ::GetNativeSystemInfo(&info);
            switch (info.wProcessorArchitecture)
            {
                case PROCESSOR_ARCHITECTURE_INTEL: return ProcessorArchitecture::X86;
                case PROCESSOR_ARCHITECTURE_ARM:   return ProcessorArchitecture::Arm;
                case PROCESSOR_ARCHITECTURE_IA64:  return ProcessorArchitecture::Ia64;
                case PROCESSOR_ARCHITECTURE_AMD64: return ProcessorArchitecture::Amd64;
                case PROCESSOR_ARCHITECTURE_ARM64: return ProcessorArchitecture::Arm64;
                default:                           return ProcessorArchitecture::Unknown;
            }
        }

        /// <summary>系统页大小（字节）。</summary>
        /// <returns>页大小。</returns>
        [[nodiscard]] static UInt32 PageSize() noexcept
        {
            SYSTEM_INFO info{};
            ::GetSystemInfo(&info);
            return static_cast<UInt32>(info.dwPageSize);
        }

        /// <summary>虚拟内存分配粒度（字节）。</summary>
        /// <returns>分配粒度。</returns>
        [[nodiscard]] static UInt32 AllocationGranularity() noexcept
        {
            SYSTEM_INFO info{};
            ::GetSystemInfo(&info);
            return static_cast<UInt32>(info.dwAllocationGranularity);
        }

        /// <summary>物理内存状态快照。</summary>
        /// <returns>内存状态；查询失败时返回全零结构。</returns>
        [[nodiscard]] static MemoryStatus Memory() noexcept
        {
            MEMORYSTATUSEX status{};
            status.dwLength = static_cast<DWORD>(sizeof(status));
            MemoryStatus result;
            if (::GlobalMemoryStatusEx(&status) == 0)
            {
                return result;
            }
            result.TotalPhysical = static_cast<UInt64>(status.ullTotalPhys);
            result.AvailablePhysical = static_cast<UInt64>(status.ullAvailPhys);
            result.TotalPageFile = static_cast<UInt64>(status.ullTotalPageFile);
            result.AvailablePageFile = static_cast<UInt64>(status.ullAvailPageFile);
            result.TotalVirtual = static_cast<UInt64>(status.ullTotalVirtual);
            result.AvailableVirtual = static_cast<UInt64>(status.ullAvailVirtual);
            result.LoadPercent = static_cast<UInt32>(status.dwMemoryLoad);
            return result;
        }

        /// <summary>物理内存总量（字节）。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] static UInt64 TotalPhysicalMemory() noexcept
        {
            return Memory().TotalPhysical;
        }

        /// <summary>系统级内存与对象计数（提交量 / 内核占用 / 句柄数 / 进程线程数）。</summary>
        /// <returns>性能计数；查询失败时返回全零结构。</returns>
        [[nodiscard]] static PerformanceInfo Performance() noexcept
        {
            PERFORMANCE_INFORMATION native{};
            native.cb = static_cast<DWORD>(sizeof(native));
            PerformanceInfo result;
            if (::GetPerformanceInfo(&native, static_cast<DWORD>(sizeof(native))) == 0)
            {
                return result;
            }
            result.CommitTotal = static_cast<UInt64>(native.CommitTotal);
            result.CommitLimit = static_cast<UInt64>(native.CommitLimit);
            result.CommitPeak = static_cast<UInt64>(native.CommitPeak);
            result.PhysicalTotal = static_cast<UInt64>(native.PhysicalTotal);
            result.PhysicalAvailable = static_cast<UInt64>(native.PhysicalAvailable);
            result.SystemCache = static_cast<UInt64>(native.SystemCache);
            result.KernelTotal = static_cast<UInt64>(native.KernelTotal);
            result.KernelPaged = static_cast<UInt64>(native.KernelPaged);
            result.KernelNonpaged = static_cast<UInt64>(native.KernelNonpaged);
            result.PageSize = static_cast<UInt32>(native.PageSize);
            result.HandleCount = static_cast<UInt32>(native.HandleCount);
            result.ProcessCount = static_cast<UInt32>(native.ProcessCount);
            result.ThreadCount = static_cast<UInt32>(native.ThreadCount);
            return result;
        }

        // --------------------------------------------------------------------
        //  时间
        // --------------------------------------------------------------------

        /// <summary>系统启动至今的毫秒数（对应 <c>Environment.TickCount64</c>）。</summary>
        /// <returns>毫秒数。</returns>
        [[nodiscard]] static UInt64 TickCount() noexcept
        {
            return static_cast<UInt64>(::GetTickCount64());
        }

        /// <summary>系统启动至今的毫秒数。</summary>
        /// <returns>毫秒数。</returns>
        [[nodiscard]] static UInt64 UptimeMilliseconds() noexcept
        {
            return TickCount();
        }

        /// <summary>系统启动时刻，以 Windows FILETIME 表示（自 1601-01-01 UTC 起的 100ns 数）。</summary>
        /// <returns>FILETIME 值；失败时返回 0。</returns>
        [[nodiscard]] static UInt64 BootTimeFileTime() noexcept
        {
            FILETIME now{};
            ::GetSystemTimeAsFileTime(&now);
            ULARGE_INTEGER value{};
            value.LowPart = now.dwLowDateTime;
            value.HighPart = now.dwHighDateTime;
            const UInt64 tickMilliseconds = TickCount();
            if (value.QuadPart == 0 || tickMilliseconds * 10000ull > value.QuadPart)
            {
                return 0;
            }
            return value.QuadPart - tickMilliseconds * 10000ull;
        }

        // --------------------------------------------------------------------
        //  目录
        // --------------------------------------------------------------------

        /// <summary>系统目录（通常是 <c>C:\Windows\System32</c>）。</summary>
        /// <returns>目录路径；失败时返回空串。</returns>
        [[nodiscard]] static String SystemDirectory()
        {
            wchar_t buffer[MAX_PATH + 1] = {};
            const UINT length = ::GetSystemDirectoryW(buffer, MAX_PATH + 1);
            if (length == 0 || length > MAX_PATH)
            {
                return String();
            }
            return Internal::Narrow(buffer, static_cast<int>(length));
        }

        /// <summary>Windows 目录。</summary>
        /// <returns>目录路径；失败时返回空串。</returns>
        [[nodiscard]] static String WindowsDirectory()
        {
            wchar_t buffer[MAX_PATH + 1] = {};
            const UINT length = ::GetWindowsDirectoryW(buffer, MAX_PATH + 1);
            if (length == 0 || length > MAX_PATH)
            {
                return String();
            }
            return Internal::Narrow(buffer, static_cast<int>(length));
        }

        /// <summary>当前进程的临时目录（不含末尾反斜杠）。</summary>
        /// <returns>目录路径；失败时返回空串。</returns>
        [[nodiscard]] static String TempPath()
        {
            wchar_t buffer[MAX_PATH + 1] = {};
            const DWORD length = ::GetTempPathW(MAX_PATH + 1, buffer);
            if (length == 0)
            {
                return String();
            }
            // GetTempPathW 保留结尾的反斜杠，去掉它以便与 IO::Path 的约定一致
            int trimmed = static_cast<int>(length);
            while (trimmed > 0 && (buffer[trimmed - 1] == L'\\' || buffer[trimmed - 1] == L'/'))
            {
                --trimmed;
            }
            return Internal::Narrow(buffer, trimmed);
        }

        // --------------------------------------------------------------------
        //  屏幕 / 会话
        // --------------------------------------------------------------------

        /// <summary>屏幕度量（主显示器、虚拟屏幕、显示器数量、DPI）。</summary>
        /// <returns>度量结果。</returns>
        [[nodiscard]] static ScreenMetrics Screen() noexcept
        {
            ScreenMetrics result;
            result.PrimaryWidth = ::GetSystemMetrics(SM_CXSCREEN);
            result.PrimaryHeight = ::GetSystemMetrics(SM_CYSCREEN);
            result.VirtualLeft = ::GetSystemMetrics(SM_XVIRTUALSCREEN);
            result.VirtualTop = ::GetSystemMetrics(SM_YVIRTUALSCREEN);
            result.VirtualWidth = ::GetSystemMetrics(SM_CXVIRTUALSCREEN);
            result.VirtualHeight = ::GetSystemMetrics(SM_CYVIRTUALSCREEN);

            UInt32 monitors = 0;
            /// IntPtr 已是指针：取地址数值时先经 NativeInteger 中转再转 LPARAM。
            ::EnumDisplayMonitors(nullptr, nullptr, &SystemInformation::CountMonitorCallback,
                                  static_cast<LPARAM>(reinterpret_cast<NativeInteger>(reinterpret_cast<IntPtr>(&monitors))));
            result.MonitorCount = monitors;

            result.Dpi = static_cast<UInt32>(::GetDpiForSystem());
            if (result.Dpi == 0)
            {
                result.Dpi = 96;
            }
            return result;
        }

        /// <summary>枚举全部显示器（几何、工作区、主屏标记与设备名）。</summary>
        /// <returns>显示器列表；枚举失败时为空。</returns>
        [[nodiscard]] static std::vector<MonitorInfo> Monitors()
        {
            std::vector<MonitorInfo> result;
            ::EnumDisplayMonitors(
                nullptr, nullptr, &SystemInformation::CollectMonitorCallback,
                static_cast<LPARAM>(reinterpret_cast<NativeInteger>(
                    reinterpret_cast<IntPtr>(&result))));
            return result;
        }

        /// <summary>查询电源状态（交流电、电池、电量与续航）。</summary>
        /// <returns>电源状态；查询失败时字段保持默认值。</returns>
        [[nodiscard]] static PowerStatus Power() noexcept
        {
            PowerStatus result;
            SYSTEM_POWER_STATUS status{};
            if (::GetSystemPowerStatus(&status) == 0)
            {
                return result;
            }
            result.AcLineOnline = (status.ACLineStatus == 1);
            result.BatteryPresent = (status.BatteryFlag != 128 &&
                                     status.BatteryFlag != 255);
            result.Charging = (status.BatteryFlag & 8) != 0;
            result.BatteryPercent = status.BatteryLifePercent;
            result.BatteryLifeSeconds =
                static_cast<UInt32>(status.BatteryLifeTime);
            result.BatteryFullLifeSeconds =
                static_cast<UInt32>(status.BatteryFullLifeTime);
            return result;
        }

        /// <summary>展开 <c>%VAR%</c> 形式的环境变量；失败时原样返回。</summary>
        /// <param name="text">含环境变量引用的文本。</param>
        /// <returns>展开后的文本。</returns>
        [[nodiscard]] static String ExpandEnvironment(const String& text)
        {
            const std::wstring wide = Internal::Widen(text);
            const DWORD needed =
                ::ExpandEnvironmentStringsW(wide.c_str(), nullptr, 0);
            if (needed == 0) { return text; }
            std::vector<wchar_t> buffer(static_cast<SizeType>(needed));
            const DWORD written = ::ExpandEnvironmentStringsW(
                wide.c_str(), buffer.data(), needed);
            if (written == 0) { return text; }
            const SizeType length =
                written > 0 ? static_cast<SizeType>(written - 1) : 0;
            return Internal::Narrow(buffer.data(), static_cast<int>(length));
        }

        /// <summary>当前进程的完整命令行。</summary>
        /// <returns>命令行文本；失败时为空串。</returns>
        [[nodiscard]] static String CommandLine()
        {
            const wchar_t* native = ::GetCommandLineW();
            if (native == nullptr) { return String(); }
            return Internal::Narrow(native, static_cast<int>(std::wcslen(native)));
        }

        /// <summary>当前工作目录（不含结尾反斜杠，根目录除外）。</summary>
        /// <returns>目录路径；失败时为空串。</returns>
        [[nodiscard]] static String CurrentDirectory()
        {
            const DWORD needed = ::GetCurrentDirectoryW(0, nullptr);
            if (needed == 0) { return String(); }
            std::vector<wchar_t> buffer(static_cast<SizeType>(needed));
            const DWORD written =
                ::GetCurrentDirectoryW(needed, buffer.data());
            if (written == 0 || written >= needed) { return String(); }
            return Internal::Narrow(buffer.data(), static_cast<SizeType>(written));
        }

        /// <summary>当前会话是否为远程桌面会话。</summary>
        /// <returns>是远程会话时为 true。</returns>
        [[nodiscard]] static bool IsRemoteSession() noexcept
        {
            return ::GetSystemMetrics(SM_REMOTESESSION) != 0;
        }

        /// <summary>操作系统是否为服务器版本。</summary>
        /// <returns>服务器版本为 true。</returns>
        [[nodiscard]] static bool IsServer() noexcept
        {
            NativeVersionInfo native{};
            if (!QueryNativeVersion(native))
            {
                return false;
            }
            return native.ProductType != 1;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
