#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Services.h
//  Windows 服务控制管理器（SCM）薄封装
//
//  只做三件事：枚举服务、查询单个服务的状态/配置、请求启动或停止。
//  所有接口都不抛异常（启停失败通常只是权限不足，不应打断调用方）：
//    * Enumerate()        —— SERVICE_WIN32 | SERVICE_DRIVER 全量枚举；
//    * TryQuery(name)     —— 状态 + 显示名 + 二进制路径 + 启动类型；
//    * Start / Stop       —— 请求控制，返回 false 表示被拒绝或服务不存在。
//  句柄用栈上的 ScHandle 守卫，路径与文本统一走 UTF-8 <-> UTF-16 桥接。
// ============================================================================

#include "Internal/Api.h"
#include "Handles.h"
#include "../../Core/Types.h"
#include "../../Collections/List.h"
#include "../../String.h"

#include <string>
#include <vector>

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

namespace ASL::OSLibrary::Windows
{
    /// <summary>服务运行状态（与 SERVICE_* 对齐）。</summary>
    enum class ServiceState : UInt32
    {
        /// <summary>枚举值 <c>Stopped</c>。</summary>
        Stopped = SERVICE_STOPPED,
        /// <summary>枚举值 <c>StartPending</c>。</summary>
        StartPending = SERVICE_START_PENDING,
        /// <summary>枚举值 <c>StopPending</c>。</summary>
        StopPending = SERVICE_STOP_PENDING,
        /// <summary>枚举值 <c>Running</c>。</summary>
        Running = SERVICE_RUNNING,
        /// <summary>枚举值 <c>ContinuePending</c>。</summary>
        ContinuePending = SERVICE_CONTINUE_PENDING,
        /// <summary>枚举值 <c>PausePending</c>。</summary>
        PausePending = SERVICE_PAUSE_PENDING,
        /// <summary>枚举值 <c>Paused</c>。</summary>
        Paused = SERVICE_PAUSED,
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = 0xFFFFFFFFu,
    };

    /// <summary>服务启动类型（与 SERVICE_*_START 对齐）。</summary>
    enum class ServiceStartType : UInt32
    {
        /// <summary>枚举值 <c>Boot</c>。</summary>
        Boot = SERVICE_BOOT_START,
        /// <summary>枚举值 <c>System</c>。</summary>
        System = SERVICE_SYSTEM_START,
        /// <summary>枚举值 <c>Automatic</c>。</summary>
        Automatic = SERVICE_AUTO_START,
        /// <summary>枚举值 <c>Manual</c>。</summary>
        Manual = SERVICE_DEMAND_START,
        /// <summary>枚举值 <c>Disabled</c>。</summary>
        Disabled = SERVICE_DISABLED,
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = 0xFFFFFFFFu,
    };

    /// <summary>一个服务的快照信息。</summary>
    struct ServiceInfo final
    {
        /// <summary>服务名（注册表键名 / API 使用的名字）。</summary>
        String Name;
        /// <summary>显示名。</summary>
        String DisplayName;
        /// <summary>二进制路径（含命令行参数）。</summary>
        String BinaryPath;
        /// <summary>进程 ID；内核驱动或未运行时为 0。</summary>
        UInt32 ProcessId = 0;
        /// <summary>运行状态。</summary>
        ServiceState State = ServiceState::Unknown;
        /// <summary>启动类型。</summary>
        ServiceStartType StartType = ServiceStartType::Unknown;
        /// <summary>服务可接受的控制位掩码（SERVICE_ACCEPT_*）。</summary>
        UInt32 ControlsAccepted = 0;
        /// <summary>Win32 退出码。</summary>
        UInt32 Win32ExitCode = 0;
        /// <summary>服务类型位掩码（SERVICE_WIN32_OWN_PROCESS 等）。</summary>
        UInt32 Type = 0;

        /// <summary>是否正在运行。</summary>
        [[nodiscard]] bool IsRunning() const noexcept { return State == ServiceState::Running; }
    };

    /// <summary>Windows 服务静态门面。</summary>
    class Services final
    {
    public:
        /// <summary>构造 <c>Services</c>：按参数初始化实例。</summary>
        Services() = delete;

        /// <summary>枚举本机全部 Win32 服务与驱动。</summary>
        /// <returns>服务快照列表；SCM 打不开时为空。</returns>
        [[nodiscard]] static Collections::List<ServiceInfo> Enumerate()
        {
            Collections::List<ServiceInfo> services;
            ScHandle manager(::OpenSCManagerW(nullptr, nullptr,
                                              SC_MANAGER_ENUMERATE_SERVICE |
                                                  SC_MANAGER_CONNECT));
            if (!manager.IsValid()) { return services; }

            std::vector<BYTE> buffer(64 * 1024, 0);
            DWORD resume = 0;
            for (;;)
            {
                DWORD needed = 0;
                DWORD returned = 0;
                const BOOL ok = ::EnumServicesStatusExW(
                    manager.Get(), SC_ENUM_PROCESS_INFO,
                    SERVICE_WIN32 | SERVICE_DRIVER, SERVICE_STATE_ALL,
                    buffer.data(), static_cast<DWORD>(buffer.size()),
                    &needed, &returned, &resume, nullptr);
                const DWORD status = ok ? ERROR_SUCCESS : ::GetLastError();
                if (!ok && status != ERROR_MORE_DATA) { break; }

                auto* entries =
                    reinterpret_cast<ENUM_SERVICE_STATUS_PROCESSW*>(buffer.data());
                for (DWORD i = 0; i < returned; ++i)
                {
                    ServiceInfo info;
                    info.Name = Internal::Narrow(entries[i].lpServiceName);
                    info.DisplayName = Internal::Narrow(entries[i].lpDisplayName);
                    info.ProcessId = entries[i].ServiceStatusProcess.dwProcessId;
                    info.State = MapState(entries[i].ServiceStatusProcess.dwCurrentState);
                    info.ControlsAccepted = entries[i].ServiceStatusProcess.dwControlsAccepted;
                    info.Win32ExitCode = entries[i].ServiceStatusProcess.dwWin32ExitCode;
                    info.Type = entries[i].ServiceStatusProcess.dwServiceType;
                    services.Add(std::move(info));
                }
                if (ok) { break; }
                if (needed > buffer.size()) { buffer.resize(needed); }
                else { buffer.resize(buffer.size() * 2); }
            }
            return services;
        }

        /// <summary>查询单个服务的状态与配置。</summary>
        /// <param name="name">服务名（不是显示名）。</param>
        /// <param name="info">输出快照。</param>
        /// <returns>服务存在且可查询时 true。</returns>
        [[nodiscard]] static bool TryQuery(const String& name, ServiceInfo& info)
        {
            ScHandle manager(::OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT));
            if (!manager.IsValid()) { return false; }
            const std::wstring wide = Internal::Widen(name);
            ScHandle service(::OpenServiceW(manager.Get(), wide.c_str(),
                                            SERVICE_QUERY_STATUS | SERVICE_QUERY_CONFIG));
            if (!service.IsValid()) { return false; }

            SERVICE_STATUS_PROCESS status = {};
            DWORD bytes = 0;
            if (!::QueryServiceStatusEx(service.Get(), SC_STATUS_PROCESS_INFO,
                                        reinterpret_cast<LPBYTE>(&status), sizeof(status),
                                        &bytes))
            {
                return false;
            }

            info = ServiceInfo();
            info.Name = name;
            info.ProcessId = status.dwProcessId;
            info.State = MapState(status.dwCurrentState);
            info.ControlsAccepted = status.dwControlsAccepted;
            info.Win32ExitCode = status.dwWin32ExitCode;
            info.Type = status.dwServiceType;

            std::vector<BYTE> config(8 * 1024, 0);
            DWORD needed = 0;
            if (!::QueryServiceConfigW(service.Get(),
                                       reinterpret_cast<LPQUERY_SERVICE_CONFIGW>(config.data()),
                                       static_cast<DWORD>(config.size()), &needed))
            {
                if (::GetLastError() == ERROR_INSUFFICIENT_BUFFER && needed > config.size())
                {
                    config.resize(needed);
                    if (!::QueryServiceConfigW(
                            service.Get(),
                            reinterpret_cast<LPQUERY_SERVICE_CONFIGW>(config.data()),
                            static_cast<DWORD>(config.size()), &needed))
                    {
                        return true;   // 状态已拿到，配置缺失不视为失败
                    }
                }
                else
                {
                    return true;
                }
            }
            const auto* native = reinterpret_cast<const QUERY_SERVICE_CONFIGW*>(config.data());
            info.DisplayName = Internal::Narrow(native->lpDisplayName);
            info.BinaryPath = Internal::Narrow(native->lpBinaryPathName);
            info.StartType = MapStartType(native->dwStartType);
            return true;
        }

        /// <summary>服务是否存在。</summary>
        /// <param name="name">服务名。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] static bool Exists(const String& name)
        {
            ServiceInfo info;
            return TryQuery(name, info);
        }

        /// <summary>服务是否正在运行。</summary>
        /// <param name="name">服务名。</param>
        /// <returns>查询成功且状态为 Running 时 true。</returns>
        [[nodiscard]] static bool IsRunning(const String& name)
        {
            ServiceInfo info;
            return TryQuery(name, info) && info.IsRunning();
        }

        /// <summary>请求启动服务（不等待进入 Running）。</summary>
        /// <param name="name">服务名。</param>
        /// <returns>请求被接受时 true；权限不足或不存在返回 false。</returns>
        [[nodiscard]] static bool Start(const String& name) noexcept
        {
            return SendControl(name, true);
        }

        /// <summary>请求停止服务（不等待进入 Stopped）。</summary>
        /// <param name="name">服务名。</param>
        /// <returns>请求被接受时 true；权限不足或不存在返回 false。</returns>
        [[nodiscard]] static bool Stop(const String& name) noexcept
        {
            return SendControl(name, false);
        }

        /// <summary>把 Win32 状态码映射为枚举。</summary>
        /// <param name="state">dwCurrentState。</param>
        /// <returns>对应枚举；未知值返回 Unknown。</returns>
        [[nodiscard]] static ServiceState MapState(DWORD state) noexcept
        {
            switch (state)
            {
            case SERVICE_STOPPED:          return ServiceState::Stopped;
            case SERVICE_START_PENDING:    return ServiceState::StartPending;
            case SERVICE_STOP_PENDING:     return ServiceState::StopPending;
            case SERVICE_RUNNING:          return ServiceState::Running;
            case SERVICE_CONTINUE_PENDING: return ServiceState::ContinuePending;
            case SERVICE_PAUSE_PENDING:    return ServiceState::PausePending;
            case SERVICE_PAUSED:           return ServiceState::Paused;
            default:                       return ServiceState::Unknown;
            }
        }

        /// <summary>把 Win32 启动类型映射为枚举。</summary>
        /// <param name="type">dwStartType。</param>
        /// <returns>对应枚举；未知值返回 Unknown。</returns>
        [[nodiscard]] static ServiceStartType MapStartType(DWORD type) noexcept
        {
            switch (type)
            {
            case SERVICE_BOOT_START:   return ServiceStartType::Boot;
            case SERVICE_SYSTEM_START: return ServiceStartType::System;
            case SERVICE_AUTO_START:   return ServiceStartType::Automatic;
            case SERVICE_DEMAND_START: return ServiceStartType::Manual;
            case SERVICE_DISABLED:     return ServiceStartType::Disabled;
            default:                   return ServiceStartType::Unknown;
            }
        }

    private:
        /// <summary>SCM / 服务句柄守卫。</summary>
        struct ScHandle final
        {
            /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
            SC_HANDLE Value = nullptr;

            /// <summary>函数 <c>ScHandle</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <returns>操作结果。</returns>
            explicit ScHandle(SC_HANDLE value = nullptr) noexcept : Value(value) {}
            /// <summary>拷贝构造（禁止）：句柄所有权唯一，复制会导致重复关闭。</summary>
            /// <param name="arg1">被禁止的源对象。</param>
            ScHandle(const ScHandle&) = delete;
            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>const ScHandle&amp;</c>。</param>
            /// <returns>操作结果。</returns>
            ScHandle& operator=(const ScHandle&) = delete;
            /// <summary>函数 <c>~ScHandle</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            ~ScHandle()
            {
                if (Value != nullptr) { ::CloseServiceHandle(Value); }
            }

            /// <summary>函数 <c>Get</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] SC_HANDLE Get() const noexcept { return Value; }
            /// <summary>函数 <c>IsValid</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool IsValid() const noexcept { return Value != nullptr; }
        };

        /// <summary>打开服务并发送启动/停止请求。</summary>
        /// <param name="name">服务名。</param>
        /// <param name="start">true 启动、false 停止。</param>
        /// <returns>请求被接受时 true。</returns>
        [[nodiscard]] static bool SendControl(const String& name, bool start) noexcept
        {
            ScHandle manager(::OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT));
            if (!manager.IsValid()) { return false; }
            const std::wstring wide = Internal::Widen(name);
            ScHandle service(::OpenServiceW(manager.Get(), wide.c_str(),
                                            start ? SERVICE_START : SERVICE_STOP));
            if (!service.IsValid()) { return false; }
            if (start) { return ::StartServiceW(service.Get(), 0, nullptr) != 0; }
            SERVICE_STATUS status = {};
            return ::ControlService(service.Get(), SERVICE_CONTROL_STOP, &status) != 0;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
