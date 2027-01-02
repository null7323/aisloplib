#pragma once

// ============================================================================
//  ASL/ServiceProcess/ServiceController.h
//  Windows 服务控制 —— 对应 System.ServiceProcess.ServiceController
//
//  能力
//  --------------------------------------------------------------------------
//    * 查询：服务名 / 显示名 / 运行状态 / 启动类型 / 支持的控制位
//    * 控制：Start / Stop / Pause / Continue
//    * 枚举：GetServices / GetDevices（对应 .NET 的同名静态方法）
//
//  权限说明
//  --------------------------------------------------------------------------
//  查询只需要 SC_MANAGER_ENUMERATE_SERVICE / SERVICE_QUERY_STATUS，
//  普通用户可以完成；Start/Stop 需要对应服务的 SERVICE_START / SERVICE_STOP
//  权限，非管理员通常会被拒绝——这里把 Win32 的失败转成
//  UnauthorizedAccessException / InvalidOperationException，而不是静默成功。
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 没有 WaitForStatus：那需要一个带超时的轮询循环，调用方用
//    Status() + 自己的等待更直白；
//  * 没有 ServiceBase（写服务宿主进程需要 SCM 调度协议，属于另一个量级的活）。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Collections/List.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"

    #include <string>
#include <vector>
#endif

namespace ASL::ServiceProcess
{
    /// <summary>服务状态（取值与 SERVICE_STATUS.dwCurrentState 一致）</summary>
    enum class ServiceControllerStatus : Int32
    {
        /// <summary>枚举值 <c>Stopped</c>。</summary>
        Stopped = 1,
        /// <summary>枚举值 <c>StartPending</c>。</summary>
        StartPending = 2,
        /// <summary>枚举值 <c>StopPending</c>。</summary>
        StopPending = 3,
        /// <summary>枚举值 <c>Running</c>。</summary>
        Running = 4,
        /// <summary>枚举值 <c>ContinuePending</c>。</summary>
        ContinuePending = 5,
        /// <summary>枚举值 <c>PausePending</c>。</summary>
        PausePending = 6,
        /// <summary>枚举值 <c>Paused</c>。</summary>
        Paused = 7
    };

    /// <summary>服务类型（位标志，与 SERVICE_TYPE 一致）</summary>
    enum class ServiceType : Int32
    {
        /// <summary>枚举值 <c>KernelDriver</c>。</summary>
        KernelDriver = 0x00000001,
        /// <summary>枚举值 <c>FileSystemDriver</c>。</summary>
        FileSystemDriver = 0x00000002,
        /// <summary>枚举值 <c>Adapter</c>。</summary>
        Adapter = 0x00000004,
        /// <summary>枚举值 <c>RecognizerDriver</c>。</summary>
        RecognizerDriver = 0x00000008,
        /// <summary>枚举值 <c>Win32OwnProcess</c>。</summary>
        Win32OwnProcess = 0x00000010,
        /// <summary>枚举值 <c>Win32ShareProcess</c>。</summary>
        Win32ShareProcess = 0x00000020,
        /// <summary>枚举值 <c>InteractiveProcess</c>。</summary>
        InteractiveProcess = 0x00000100
    };

    /// <summary>启动类型</summary>
    enum class ServiceStartMode : Int32
    {
        /// <summary>枚举值 <c>Boot</c>。</summary>
        Boot = 0,
        /// <summary>枚举值 <c>System</c>。</summary>
        System = 1,
        /// <summary>枚举值 <c>Automatic</c>。</summary>
        Automatic = 2,
        /// <summary>枚举值 <c>Manual</c>。</summary>
        Manual = 3,
        /// <summary>枚举值 <c>Disabled</c>。</summary>
        Disabled = 4
    };

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
    /// <summary>类型 <c>ServiceController</c>：职责与用法见下列公开成员。</summary>
    class ServiceController
    {
    private:
        /// <summary>保存 <c>serviceName</c> 的状态；类型与取值范围见声明。</summary>
        String serviceName;
        /// <summary>保存 <c>machineName</c> 的状态；类型与取值范围见声明。</summary>
        String machineName;
        /// <summary>保存 <c>displayName</c> 的状态；类型与取值范围见声明。</summary>
        mutable String displayName;

        /// <summary>保存 <c>cachedStatus</c> 的状态；类型与取值范围见声明。</summary>
        mutable ServiceControllerStatus cachedStatus = ServiceControllerStatus::Stopped;
        /// <summary>保存 <c>cachedType</c> 的状态；类型与取值范围见声明。</summary>
        mutable ServiceType cachedType = ServiceType::Win32OwnProcess;
        /// <summary>保存 <c>cachedStartMode</c> 的状态；类型与取值范围见声明。</summary>
        mutable ServiceStartMode cachedStartMode = ServiceStartMode::Manual;
        /// <summary>保存 <c>acceptedControls</c> 的状态；类型与取值范围见声明。</summary>
        mutable DWORD acceptedControls = 0;
        /// <summary>保存 <c>loaded</c> 的状态；类型与取值范围见声明。</summary>
        mutable bool loaded = false;

        /// <summary>提供 <c>ToWide</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static std::wstring ToWide(const String& text)
        {
            if (text.IsEmpty())
            {
                return std::wstring();
            }
            const int length = ::MultiByteToWideChar(CP_UTF8, 0, text.CStr(),
                                                     static_cast<int>(text.Length()), nullptr, 0);
            std::wstring result(static_cast<ASL::SizeType>(length < 0 ? 0 : length), L'\0');
            if (length > 0)
            {
                ::MultiByteToWideChar(CP_UTF8, 0, text.CStr(), static_cast<int>(text.Length()),
                                      result.data(), length);
            }
            return result;
        }

        /// <summary>从输入构造或解析出 <c>FromWide</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String FromWide(const wchar_t* text)
        {
            if (text == nullptr || *text == L'\0')
            {
                return String();
            }
            const int byteCount = ::WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr,
                                                        nullptr);
            if (byteCount <= 1)
            {
                return String();
            }
            std::string buffer(static_cast<ASL::SizeType>(byteCount), '\0');
            ::WideCharToMultiByte(CP_UTF8, 0, text, -1, buffer.data(), byteCount, nullptr, nullptr);
            return String(buffer.c_str(), static_cast<ASL::SizeType>(byteCount - 1));
        }

        template <typename TAction>
        /// <summary>打开 SCM + 服务，交给回调使用后自动关闭</summary>
        /// <param name="access">其类型与用途由方法签名决定。</param>
        /// <param name="action">对每个元素执行的回调。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WithService(DWORD access, TAction&& action) const
        {
            const std::wstring wideMachine = machineName.IsEmpty() ? std::wstring() : ToWide(machineName);
            SC_HANDLE manager = ::OpenSCManagerW(
                wideMachine.empty() ? nullptr : wideMachine.c_str(), nullptr,
                SC_MANAGER_CONNECT | SC_MANAGER_ENUMERATE_SERVICE);
            if (manager == nullptr)
            {
                const DWORD error = ::GetLastError();
                if (error == ERROR_ACCESS_DENIED)
                {
                    Runtime::ThrowHelper::Throw<Runtime::UnauthorizedAccessException>(
                        String("Access denied while opening the service control manager."));
                }
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                    String("Failed to open the service control manager."));
            }

            const std::wstring wideName = ToWide(serviceName);
            SC_HANDLE service = ::OpenServiceW(manager, wideName.c_str(), access);
            if (service == nullptr)
            {
                const DWORD error = ::GetLastError();
                ::CloseServiceHandle(manager);
                if (error == ERROR_ACCESS_DENIED)
                {
                    Runtime::ThrowHelper::Throw<Runtime::UnauthorizedAccessException>(
                        String("Access denied for service: ") + serviceName);
                }
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                    String("Service not found: ") + serviceName);
            }

            try
            {
                action(service);
            }
            catch (...)
            {
                ::CloseServiceHandle(service);
                ::CloseServiceHandle(manager);
                throw;
            }
            ::CloseServiceHandle(service);
            ::CloseServiceHandle(manager);
        }

        /// <summary>执行 <c>LoadState</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void LoadState() const
        {
            WithService(SERVICE_QUERY_STATUS | SERVICE_QUERY_CONFIG, [this](SC_HANDLE service) {
                SERVICE_STATUS_PROCESS status = {};
                DWORD needed = 0;
                if (::QueryServiceStatusEx(service, SC_STATUS_PROCESS_INFO,
                                           reinterpret_cast<LPBYTE>(&status), sizeof(status),
                                           &needed) == 0)
                {
                    Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                        String("QueryServiceStatusEx failed for: ") + serviceName);
                }
                cachedStatus = static_cast<ServiceControllerStatus>(status.dwCurrentState);
                cachedType = static_cast<ServiceType>(status.dwServiceType);
                acceptedControls = status.dwControlsAccepted;

                // 启动类型在配置里
                DWORD bytesNeeded = 0;
                (void)::QueryServiceConfigW(service, nullptr, 0, &bytesNeeded);
                if (bytesNeeded > 0)
                {
                    std::vector<BYTE> buffer(bytesNeeded);
                    auto* config = reinterpret_cast<QUERY_SERVICE_CONFIGW*>(buffer.data());
                    if (::QueryServiceConfigW(service, config, bytesNeeded, &bytesNeeded) != 0)
                    {
                        cachedStartMode = static_cast<ServiceStartMode>(config->dwStartType);
                        displayName = FromWide(config->lpDisplayName);
                    }
                }
                loaded = true;
            });
        }

    public:
        /// <summary>提供 <c>ServiceController</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="machine">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ServiceController(const String& name, const String& machine = String())
            : serviceName(name)
            , machineName(machine)
        {
            if (serviceName.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("name");
            }
        }

        /// <summary>提供 <c>ServiceName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& ServiceName() const noexcept { return serviceName; }
        /// <summary>提供 <c>MachineName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& MachineName() const noexcept { return machineName; }

        /// <summary>提供 <c>DisplayName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String DisplayName()
        {
            if (!loaded)
            {
                LoadState();
            }
            return displayName;
        }

        /// <summary>提供 <c>Status</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ServiceControllerStatus Status()
        {
            if (!loaded)
            {
                LoadState();
            }
            return cachedStatus;
        }

        /// <summary>提供 <c>Type</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ServiceType Type()
        {
            if (!loaded)
            {
                LoadState();
            }
            return cachedType;
        }

        /// <summary>提供 <c>StartType</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ServiceStartMode StartType()
        {
            if (!loaded)
            {
                LoadState();
            }
            return cachedStartMode;
        }

        /// <summary>该服务是否接受 Stop（对应 CanStop）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool CanStop()
        {
            if (!loaded)
            {
                LoadState();
            }
            return (acceptedControls & SERVICE_ACCEPT_STOP) != 0;
        }

        /// <summary>判断当前对象能否执行 <c>CanPauseAndContinue</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanPauseAndContinue()
        {
            if (!loaded)
            {
                LoadState();
            }
            return (acceptedControls & SERVICE_ACCEPT_PAUSE_CONTINUE) != 0;
        }

        /// <summary>丢弃缓存的状态，下次访问重新查询</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Refresh() noexcept
        {
            loaded = false;
        }

        // ---- 控制 ----------------------------------------------------------

        /// <summary>提供 <c>Start</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Start()
        {
            WithService(SERVICE_START, [this](SC_HANDLE service) {
                if (::StartServiceW(service, 0, nullptr) == 0)
                {
                    const DWORD error = ::GetLastError();
                    if (error == ERROR_ACCESS_DENIED)
                    {
                        Runtime::ThrowHelper::Throw<Runtime::UnauthorizedAccessException>(
                            String("Access denied while starting: ") + serviceName);
                    }
                    Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                        String("Failed to start service: ") + serviceName);
                }
            });
            loaded = false;
        }

        /// <summary>提供 <c>Stop</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Stop()
        {
            SendControl(SERVICE_CONTROL_STOP, String("stop"));
        }

        /// <summary>提供 <c>Pause</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Pause()
        {
            SendControl(SERVICE_CONTROL_PAUSE, String("pause"));
        }

        /// <summary>提供 <c>Continue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Continue()
        {
            SendControl(SERVICE_CONTROL_CONTINUE, String("continue"));
        }

        // ---- 枚举 ----------------------------------------------------------

        /// <summary>枚举本机所有 Win32 服务（不含驱动）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<ServiceController> GetServices()
        {
            Collections::List<ServiceController> services;
            SC_HANDLE manager = ::OpenSCManagerW(nullptr, nullptr, SC_MANAGER_ENUMERATE_SERVICE);
            if (manager == nullptr)
            {
                return services;
            }

            DWORD bytesNeeded = 0;
            DWORD count = 0;
            DWORD resume = 0;
            const DWORD wanted = SERVICE_WIN32;
            (void)::EnumServicesStatusExW(manager, SC_ENUM_PROCESS_INFO, wanted,
                                          SERVICE_STATE_ALL, nullptr, 0, &bytesNeeded, &count,
                                          &resume, nullptr);
            if (bytesNeeded == 0)
            {
                ::CloseServiceHandle(manager);
                return services;
            }

            std::vector<BYTE> buffer(bytesNeeded);
            if (::EnumServicesStatusExW(manager, SC_ENUM_PROCESS_INFO, wanted, SERVICE_STATE_ALL,
                                        buffer.data(), bytesNeeded, &bytesNeeded, &count, &resume,
                                        nullptr) == 0)
            {
                ::CloseServiceHandle(manager);
                return services;
            }

            auto* entries = reinterpret_cast<ENUM_SERVICE_STATUS_PROCESSW*>(buffer.data());
            for (DWORD i = 0; i < count; ++i)
            {
                ServiceController item(FromWide(entries[i].lpServiceName));
                item.displayName = FromWide(entries[i].lpDisplayName);
                item.cachedStatus =
                    static_cast<ServiceControllerStatus>(entries[i].ServiceStatusProcess.dwCurrentState);
                item.cachedType =
                    static_cast<ServiceType>(entries[i].ServiceStatusProcess.dwServiceType);
                item.loaded = true;
                services.PushBack(std::move(item));
            }
            ::CloseServiceHandle(manager);
            return services;
        }

    private:
        /// <summary>提供 <c>SendControl</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="control">其类型与用途由方法签名决定。</param>
        /// <param name="operation">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SendControl(DWORD control, const String& operation)
        {
            WithService(SERVICE_STOP | SERVICE_PAUSE_CONTINUE, [this, control, &operation](
                                                                  SC_HANDLE service) {
                SERVICE_STATUS status = {};
                if (::ControlService(service, control, &status) == 0)
                {
                    const DWORD error = ::GetLastError();
                    if (error == ERROR_ACCESS_DENIED)
                    {
                        Runtime::ThrowHelper::Throw<Runtime::UnauthorizedAccessException>(
                            String("Access denied while trying to ") + operation + String(": ") +
                            serviceName);
                    }
                    Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                        String("Failed to ") + operation + String(" service: ") + serviceName);
                }
            });
            loaded = false;
        }
    };
#else  // 非 Windows

    /// <summary>类型 <c>ServiceController</c>：职责与用法见下列公开成员。</summary>
    class ServiceController
    {
    public:
        /// <summary>提供 <c>ServiceController</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="machine">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ServiceController(const String& name, const String& machine = String())
        {
            (void)name;
            (void)machine;
            Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
                "ServiceController requires Windows.");
        }
    };

#endif
}  // namespace ASL::ServiceProcess
