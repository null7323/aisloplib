#pragma once

// ============================================================================
//  ASL/ServiceProcess/ServiceMonitor.h
//  Windows 服务只读查询与监控
//
//  与 ServiceController.h 的分工
//  --------------------------------------------------------------------------
//    * ServiceController.h 负责控制：Start / Stop / Pause / Continue 会改变
//      服务状态，需要目标服务的 SERVICE_START / SERVICE_STOP 等权限；
//    * 本头只做只读查询与监控：SCM 只请求 SC_MANAGER_CONNECT 与
//      SC_MANAGER_ENUMERATE_SERVICE，服务只请求 SERVICE_QUERY_STATUS、
//      SERVICE_QUERY_CONFIG、SERVICE_ENUMERATE_DEPENDENTS，普通用户即可完成；
//    * 本头不提供任何启动、停止、暂停、删除或安装服务的入口。
//
//  句柄生命周期
//  --------------------------------------------------------------------------
//    * ServiceEnumerator 持有 SCM 句柄，Open 成功后 IsOpen 为真，Close 或析构
//      释放；拷贝被禁止，避免同一句柄被 CloseServiceHandle 两次；
//    * Query / Dependents 内部打开的服务句柄在返回前一律关闭，包括失败路径。
//
//  失败语义
//  --------------------------------------------------------------------------
//    * 所有可能失败的入口返回 bool（或空列表）并通过 String 引用输出 error；
//      文本由 FormatMessageW 从系统消息表取得，不裸拼数字、不抛异常；
//    * 成功时 error 被清空，调用方只需判断返回值。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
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

    // 项目已有 Threading::Thread::SleepMilliseconds 封装，轮询等待统一走它，
    // 不在本头里直接调用平台 Sleep。
    #include "../Threading/Thread.h"
#endif

namespace ASL::ServiceProcess
{
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
    namespace Detail
    {
        /// <summary>
        /// 把 UTF-8 文本转换成宽字符串，供所有带 W 后缀的系统 API 使用。
        /// </summary>
        /// <param name="text">UTF-8 编码的输入文本。</param>
        /// <returns>宽字符串；输入为空或转换失败时返回空串。</returns>
        [[nodiscard]] inline std::wstring ToWide(const String& text)
        {
            if (text.IsEmpty())
            {
                return std::wstring();
            }
            const int length = ::MultiByteToWideChar(
                CP_UTF8, 0, text.CStr(), static_cast<int>(text.Length()), nullptr, 0);
            if (length <= 0)
            {
                return std::wstring();
            }
            std::wstring result(static_cast<SizeType>(length), L'\0');
            ::MultiByteToWideChar(CP_UTF8, 0, text.CStr(), static_cast<int>(text.Length()),
                                  result.data(), length);
            return result;
        }

        /// <summary>
        /// 把指定长度的宽字符串转换成 UTF-8 文本。
        /// </summary>
        /// <param name="text">宽字符缓冲区。</param>
        /// <param name="charCount">需要转换的字符数，不含结尾零。</param>
        /// <returns>UTF-8 文本；指针为空或长度非正时返回空串。</returns>
        [[nodiscard]] inline String FromWide(const wchar_t* text, int charCount)
        {
            if (text == nullptr || charCount == 0)
            {
                return String();
            }
            const int bytes = ::WideCharToMultiByte(
                CP_UTF8, 0, text, charCount, nullptr, 0, nullptr, nullptr);
            if (bytes <= 0)
            {
                return String();
            }
            std::string buffer(static_cast<SizeType>(bytes), '\0');
            ::WideCharToMultiByte(CP_UTF8, 0, text, charCount, buffer.data(), bytes, nullptr, nullptr);
            // charCount 为 -1 时 WideCharToMultiByte 会把结尾零计入字节数，
            // 这里去掉它，避免 String 内容里带上不可见的终止符。
            const int length = charCount < 0 && bytes > 1 ? bytes - 1 : bytes;
            return String(buffer.data(), static_cast<SizeType>(length));
        }

        /// <summary>
        /// 把零结尾的宽字符串转换成 UTF-8 文本。
        /// </summary>
        /// <param name="text">零结尾的宽字符缓冲区。</param>
        /// <returns>UTF-8 文本；指针为空或空串时返回空串。</returns>
        [[nodiscard]] inline String FromWide(const wchar_t* text)
        {
            if (text == nullptr || *text == L'\0')
            {
                return String();
            }
            return FromWide(text, -1);
        }

        /// <summary>
        /// 把 Win32 错误码连同操作名格式化成人类可读文本。
        /// </summary>
        /// <remarks>
        /// 消息正文来自 FormatMessageW，按系统习惯去掉尾部空白与句号；系统没有对应
        /// 描述时退回固定短语，并始终附上十进制错误码便于定位。与
        /// ASL::OSLibrary::Windows::Describe 的口径一致，但不引入该模块的重量级头。
        /// </remarks>
        /// <param name="operation">失败操作的名称，例如 OpenService。</param>
        /// <param name="code">GetLastError 取得的错误码。</param>
        /// <returns>形如 OpenService: Access is denied (Win32 error 5) 的文本。</returns>
        [[nodiscard]] inline String FormatWin32Error(const char* operation, DWORD code)
        {
            String result;
            if (operation != nullptr && *operation != '\0')
            {
                result += String(operation);
                result += ": ";
            }

            wchar_t buffer[1024] = {};
            const DWORD length = ::FormatMessageW(
                FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                nullptr,
                code,
                0,
                buffer,
                static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0])),
                nullptr);
            if (length != 0)
            {
                int textLength = static_cast<int>(length);
                while (textLength > 0 &&
                       (buffer[textLength - 1] == L'\r' || buffer[textLength - 1] == L'\n' ||
                        buffer[textLength - 1] == L' ' || buffer[textLength - 1] == L'.'))
                {
                    --textLength;
                }
                result += FromWide(buffer, textLength);
            }
            else
            {
                result += String("unknown Win32 error");
            }

            result += " (Win32 error ";
            result += std::to_string(static_cast<UInt32>(code)).c_str();
            result += ")";
            return result;
        }
    }  // namespace Detail

    /// <summary>
    /// 某一时刻服务状态的只读快照，字段直接映射 Win32 的 SERVICE_* 原始值。
    /// </summary>
    struct ServiceSnapshot
    {
        /// <summary>服务内部名称，枚举与按名查询都会填充。</summary>
        String Name;
        /// <summary>显示名称；枚举来自 ENUM_SERVICE_STATUS_PROCESS，按名查询来自服务配置。</summary>
        String DisplayName;
        /// <summary>SERVICE_STATUS.dwCurrentState 原值，1 到 7 对应 Stopped 到 Paused。</summary>
        Int32 Status = 0;
        /// <summary>服务进程标识，来自 SERVICE_STATUS_PROCESS.dwProcessId。</summary>
        UInt32 ProcessId = 0;
        /// <summary>服务类型位标志，例如 Win32OwnProcess 为 0x10。</summary>
        UInt32 ServiceType = 0;
        /// <summary>启动类型原值，来自 QueryServiceConfig 的 dwStartType；枚举接口不填充，保持 0。</summary>
        UInt32 StartMode = 0;
        /// <summary>是否接受 SERVICE_CONTROL_STOP，来自 dwControlsAccepted。</summary>
        bool CanStop = false;
        /// <summary>是否接受 SERVICE_CONTROL_PAUSE 与 SERVICE_CONTROL_CONTINUE。</summary>
        bool CanPauseAndContinue = false;
        /// <summary>SERVICE_STATUS.dwCheckPoint，挂起状态下表示已完成的启动步骤。</summary>
        UInt64 CheckPoint = 0;
        /// <summary>SERVICE_STATUS.dwWaitHint，服务期望的下一步等待毫秒数。</summary>
        UInt64 WaitHintMs = 0;

        /// <summary>把快照格式化成单行可读文本，供日志与断言输出。</summary>
        /// <returns>包含全部字段且保证非空的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            String text("Name='");
            text += Name;
            text += "'; DisplayName='";
            text += DisplayName;
            text += "'; Status=";
            text += std::to_string(Status).c_str();
            text += "; ProcessId=";
            text += std::to_string(ProcessId).c_str();
            text += "; ServiceType=";
            text += std::to_string(ServiceType).c_str();
            text += "; StartMode=";
            text += std::to_string(StartMode).c_str();
            text += "; CanStop=";
            text += CanStop ? "true" : "false";
            text += "; CanPauseAndContinue=";
            text += CanPauseAndContinue ? "true" : "false";
            text += "; CheckPoint=";
            text += std::to_string(CheckPoint).c_str();
            text += "; WaitHintMs=";
            text += std::to_string(WaitHintMs).c_str();
            return text;
        }
    };

    /// <summary>
    /// 服务枚举与查询器。持有 SCM 句柄，所有操作均为只读。
    /// </summary>
    class ServiceEnumerator final
    {
    private:
        /// <summary>SCM 句柄，Open 成功时非空，Close 与析构负责释放。</summary>
        SC_HANDLE manager = nullptr;

        ServiceEnumerator(const ServiceEnumerator&) = delete;
        ServiceEnumerator& operator=(const ServiceEnumerator&) = delete;

    public:
        /// <summary>构造一个尚未连接 SCM 的枚举器。</summary>
        ServiceEnumerator() noexcept = default;

        /// <summary>析构时释放 SCM 句柄；重复 Close 是安全的空操作。</summary>
        ~ServiceEnumerator()
        {
            Close();
        }

        /// <summary>
        /// 连接本机 SCM，只申请查询所需的最小权限。
        /// </summary>
        /// <remarks>
        /// 若当前已连接，先释放旧句柄再重开。access 为 SC_MANAGER_CONNECT 与
        /// SC_MANAGER_ENUMERATE_SERVICE，不含 SC_MANAGER_CREATE_SERVICE，调用方无需管理员权限。
        /// </remarks>
        /// <param name="error">失败时写入 FormatMessageW 生成的文本，成功时清空。</param>
        /// <returns>连接成功返回 true；失败返回 false 且 error 非空。</returns>
        bool Open(String& error)
        {
            Close();
            manager = ::OpenSCManagerW(
                nullptr, nullptr, SC_MANAGER_CONNECT | SC_MANAGER_ENUMERATE_SERVICE);
            if (manager == nullptr)
            {
                error = Detail::FormatWin32Error("OpenSCManager", ::GetLastError());
                return false;
            }
            error = String();
            return true;
        }

        /// <summary>判断是否已经成功连接 SCM。</summary>
        /// <returns>句柄有效返回 true，否则返回 false。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return manager != nullptr;
        }

        /// <summary>
        /// 枚举本机所有 Win32 服务，返回当前状态的只读快照。
        /// </summary>
        /// <remarks>
        /// 先以空缓冲区探测所需大小，再分配并调用 EnumServicesStatusEx；若服务列表在两次
        /// 调用之间增长导致 ERROR_MORE_DATA，会按返回的字节数扩容并从头重试。启动类型不在
        /// 枚举结果中，因此快照的 StartMode 保持 0，需要时请用 Query 单独查询。
        /// </remarks>
        /// <param name="error">失败时写入可读错误文本，成功时清空。</param>
        /// <returns>快照列表；未连接或枚举失败时返回空列表并使 error 非空。</returns>
        [[nodiscard]] Collections::List<ServiceSnapshot> ListAll(String& error) const
        {
            Collections::List<ServiceSnapshot> result;
            if (!IsOpen())
            {
                error = String("ServiceEnumerator is not open; call Open() before ListAll().");
                return result;
            }

            DWORD bytesNeeded = 0;
            DWORD count = 0;
            DWORD resume = 0;
            const BOOL probeOk = ::EnumServicesStatusExW(
                manager, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_STATE_ALL,
                nullptr, 0, &bytesNeeded, &count, &resume, nullptr);
            const DWORD probeError = ::GetLastError();
            if (probeOk != 0 && bytesNeeded == 0)
            {
                error = String();
                return result;
            }
            if (bytesNeeded == 0)
            {
                error = Detail::FormatWin32Error("EnumServicesStatusEx", probeError);
                return result;
            }

            std::vector<BYTE> buffer;
            for (;;)
            {
                buffer.resize(bytesNeeded);
                resume = 0;
                count = 0;
                const BOOL ok = ::EnumServicesStatusExW(
                    manager, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_STATE_ALL,
                    buffer.data(), static_cast<DWORD>(buffer.size()),
                    &bytesNeeded, &count, &resume, nullptr);
                if (ok != 0)
                {
                    auto* entries = reinterpret_cast<ENUM_SERVICE_STATUS_PROCESSW*>(buffer.data());
                    result.Reserve(static_cast<SizeType>(count));
                    for (DWORD i = 0; i < count; ++i)
                    {
                        ServiceSnapshot snapshot;
                        snapshot.Name = Detail::FromWide(entries[i].lpServiceName);
                        snapshot.DisplayName = Detail::FromWide(entries[i].lpDisplayName);
                        const SERVICE_STATUS_PROCESS& status = entries[i].ServiceStatusProcess;
                        snapshot.Status = static_cast<Int32>(status.dwCurrentState);
                        snapshot.ProcessId = static_cast<UInt32>(status.dwProcessId);
                        snapshot.ServiceType = static_cast<UInt32>(status.dwServiceType);
                        snapshot.CanStop =
                            (status.dwControlsAccepted & SERVICE_ACCEPT_STOP) != 0;
                        snapshot.CanPauseAndContinue =
                            (status.dwControlsAccepted & SERVICE_ACCEPT_PAUSE_CONTINUE) != 0;
                        snapshot.CheckPoint = static_cast<UInt64>(status.dwCheckPoint);
                        snapshot.WaitHintMs = static_cast<UInt64>(status.dwWaitHint);
                        result.PushBack(std::move(snapshot));
                    }
                    break;
                }

                const DWORD apiError = ::GetLastError();
                if (apiError == ERROR_MORE_DATA && bytesNeeded > buffer.size())
                {
                    continue;
                }
                error = Detail::FormatWin32Error("EnumServicesStatusEx", apiError);
                return Collections::List<ServiceSnapshot>();
            }

            error = String();
            return result;
        }

        /// <summary>
        /// 按内部名称精确查询一个服务的只读状态与配置。
        /// </summary>
        /// <remarks>
        /// OpenService 只请求 SERVICE_QUERY_STATUS 与 SERVICE_QUERY_CONFIG；状态来自
        /// QueryServiceStatusEx，启动类型与显示名来自 QueryServiceConfig。配置查询是可选的，
        /// 失败时保留 Status 等状态字段并令 StartMode 为 0，不把整个查询判为失败。
        /// </remarks>
        /// <param name="name">服务内部名称，大小写按 Win32 惯例处理。</param>
        /// <param name="out">成功时写入完整快照，失败时写为空快照。</param>
        /// <param name="error">失败时写入可读错误文本，成功时清空。</param>
        /// <returns>服务存在且状态查询成功返回 true，否则返回 false。</returns>
        [[nodiscard]] bool Query(const String& name, ServiceSnapshot& out, String& error) const
        {
            out = ServiceSnapshot();
            if (!IsOpen())
            {
                error = String("ServiceEnumerator is not open; call Open() before Query().");
                return false;
            }
            if (name.IsEmpty())
            {
                error = String("Service name must not be empty.");
                return false;
            }

            const std::wstring wideName = Detail::ToWide(name);
            SC_HANDLE service = ::OpenServiceW(
                manager, wideName.c_str(), SERVICE_QUERY_STATUS | SERVICE_QUERY_CONFIG);
            if (service == nullptr)
            {
                error = Detail::FormatWin32Error("OpenService", ::GetLastError());
                error += " (service: ";
                error += name;
                error += ")";
                return false;
            }

            SERVICE_STATUS_PROCESS status = {};
            DWORD needed = 0;
            if (::QueryServiceStatusEx(
                    service, SC_STATUS_PROCESS_INFO, reinterpret_cast<LPBYTE>(&status),
                    sizeof(status), &needed) == 0)
            {
                const DWORD apiError = ::GetLastError();
                ::CloseServiceHandle(service);
                error = Detail::FormatWin32Error("QueryServiceStatusEx", apiError);
                error += " (service: ";
                error += name;
                error += ")";
                return false;
            }

            out.Name = name;
            out.DisplayName = name;
            out.Status = static_cast<Int32>(status.dwCurrentState);
            out.ProcessId = static_cast<UInt32>(status.dwProcessId);
            out.ServiceType = static_cast<UInt32>(status.dwServiceType);
            out.CanStop = (status.dwControlsAccepted & SERVICE_ACCEPT_STOP) != 0;
            out.CanPauseAndContinue =
                (status.dwControlsAccepted & SERVICE_ACCEPT_PAUSE_CONTINUE) != 0;
            out.CheckPoint = static_cast<UInt64>(status.dwCheckPoint);
            out.WaitHintMs = static_cast<UInt64>(status.dwWaitHint);

            needed = 0;
            (void)::QueryServiceConfigW(service, nullptr, 0, &needed);
            if (needed > 0)
            {
                std::vector<BYTE> buffer(needed);
                auto* config = reinterpret_cast<QUERY_SERVICE_CONFIGW*>(buffer.data());
                if (::QueryServiceConfigW(service, config, static_cast<DWORD>(buffer.size()),
                                          &needed) != 0)
                {
                    out.StartMode = static_cast<UInt32>(config->dwStartType);
                    const String displayName = Detail::FromWide(config->lpDisplayName);
                    if (!displayName.IsEmpty())
                    {
                        out.DisplayName = displayName;
                    }
                }
            }

            ::CloseServiceHandle(service);
            error = String();
            return true;
        }

        /// <summary>
        /// 列出直接依赖指定服务的所有服务（EnumDependentServices）。
        /// </summary>
        /// <remarks>
        /// 只请求 SERVICE_ENUMERATE_DEPENDENTS 与 SERVICE_QUERY_STATUS，并同时枚举活动与
        /// 非活动依赖。缓冲处理与 ListAll 一致：空缓冲探测、按 ERROR_MORE_DATA 扩容重试。
        /// 依赖项的 PROCESS_INFO 不可用，因此 ProcessId 与 StartMode 保持 0。
        /// </remarks>
        /// <param name="name">被依赖服务的内部名称。</param>
        /// <param name="error">失败时写入可读错误文本，成功时清空。</param>
        /// <returns>依赖服务快照列表；无依赖时返回空列表且 error 为空。</returns>
        [[nodiscard]] Collections::List<ServiceSnapshot> Dependents(
            const String& name, String& error) const
        {
            Collections::List<ServiceSnapshot> result;
            if (!IsOpen())
            {
                error = String("ServiceEnumerator is not open; call Open() before Dependents().");
                return result;
            }
            if (name.IsEmpty())
            {
                error = String("Service name must not be empty.");
                return result;
            }

            const std::wstring wideName = Detail::ToWide(name);
            SC_HANDLE service = ::OpenServiceW(
                manager, wideName.c_str(),
                SERVICE_ENUMERATE_DEPENDENTS | SERVICE_QUERY_STATUS);
            if (service == nullptr)
            {
                error = Detail::FormatWin32Error("OpenService", ::GetLastError());
                error += " (service: ";
                error += name;
                error += ")";
                return result;
            }

            DWORD bytesNeeded = 0;
            DWORD count = 0;
            const BOOL probeOk = ::EnumDependentServicesW(
                service, SERVICE_ACTIVE | SERVICE_INACTIVE,
                nullptr, 0, &bytesNeeded, &count);
            const DWORD probeError = ::GetLastError();
            if (probeOk != 0 && bytesNeeded == 0)
            {
                ::CloseServiceHandle(service);
                error = String();
                return result;
            }
            if (bytesNeeded == 0)
            {
                ::CloseServiceHandle(service);
                error = Detail::FormatWin32Error("EnumDependentServices", probeError);
                return result;
            }

            std::vector<BYTE> buffer;
            for (;;)
            {
                buffer.resize(bytesNeeded);
                count = 0;
                const BOOL ok = ::EnumDependentServicesW(
                    service, SERVICE_ACTIVE | SERVICE_INACTIVE,
                    reinterpret_cast<ENUM_SERVICE_STATUSW*>(buffer.data()),
                    static_cast<DWORD>(buffer.size()), &bytesNeeded, &count);
                if (ok != 0)
                {
                    auto* entries = reinterpret_cast<ENUM_SERVICE_STATUSW*>(buffer.data());
                    result.Reserve(static_cast<SizeType>(count));
                    for (DWORD i = 0; i < count; ++i)
                    {
                        ServiceSnapshot snapshot;
                        snapshot.Name = Detail::FromWide(entries[i].lpServiceName);
                        snapshot.DisplayName = Detail::FromWide(entries[i].lpDisplayName);
                        const SERVICE_STATUS& status = entries[i].ServiceStatus;
                        snapshot.Status = static_cast<Int32>(status.dwCurrentState);
                        snapshot.ServiceType = static_cast<UInt32>(status.dwServiceType);
                        snapshot.CanStop =
                            (status.dwControlsAccepted & SERVICE_ACCEPT_STOP) != 0;
                        snapshot.CanPauseAndContinue =
                            (status.dwControlsAccepted & SERVICE_ACCEPT_PAUSE_CONTINUE) != 0;
                        snapshot.CheckPoint = static_cast<UInt64>(status.dwCheckPoint);
                        snapshot.WaitHintMs = static_cast<UInt64>(status.dwWaitHint);
                        result.PushBack(std::move(snapshot));
                    }
                    break;
                }

                const DWORD apiError = ::GetLastError();
                if (apiError == ERROR_MORE_DATA && bytesNeeded > buffer.size())
                {
                    continue;
                }
                ::CloseServiceHandle(service);
                error = Detail::FormatWin32Error("EnumDependentServices", apiError);
                return Collections::List<ServiceSnapshot>();
            }

            ::CloseServiceHandle(service);
            error = String();
            return result;
        }

        /// <summary>释放 SCM 句柄；重复调用或尚未打开时均为空操作。</summary>
        void Close() noexcept
        {
            if (manager != nullptr)
            {
                ::CloseServiceHandle(manager);
                manager = nullptr;
            }
        }
    };

    /// <summary>
    /// 服务状态轮询器。只读，不会向服务发送任何控制命令。
    /// </summary>
    class ServiceStatusWatcher final
    {
    private:
        /// <summary>待监控服务的内部名称。</summary>
        String serviceName;
        /// <summary>最近一次 WaitForStatus 实际执行的查询次数。</summary>
        Int32 pollCount = 0;

    public:
        /// <summary>用服务内部名称构造轮询器，此时尚未访问 SCM。</summary>
        /// <param name="serviceName">服务内部名称，例如 Dnscache。</param>
        explicit ServiceStatusWatcher(const String& serviceName)
            : serviceName(serviceName)
        {
        }

        /// <summary>
        /// 轮询直到服务进入目标状态或到达超时时间。
        /// </summary>
        /// <remarks>
        /// 每轮通过 ServiceEnumerator::Query 只读查询一次，状态匹配即刻返回；未匹配时用
        /// Threading::Thread::SleepMilliseconds 等待最多 50 毫秒再查下一轮。超时时间按
        /// GetTickCount64 计算，不受系统时钟调整影响。进入 WaitForStatus 时计数清零。
        /// </remarks>
        /// <param name="targetStatus">目标 SERVICE_STATUS.dwCurrentState 原值。</param>
        /// <param name="timeoutMs">最长等待毫秒数，非正值表示只查询一次。</param>
        /// <param name="error">查询失败或超时时写入原因，成功时清空。</param>
        /// <returns>进入目标状态返回 true；超时或查询失败返回 false 且 error 非空。</returns>
        bool WaitForStatus(Int32 targetStatus, Int32 timeoutMs, String& error)
        {
            pollCount = 0;
            ServiceEnumerator enumerator;
            String openError;
            if (!enumerator.Open(openError))
            {
                error = openError;
                return false;
            }

            const UInt64 start = static_cast<UInt64>(::GetTickCount64());
            for (;;)
            {
                ServiceSnapshot snapshot;
                String queryError;
                if (!enumerator.Query(serviceName, snapshot, queryError))
                {
                    error = queryError;
                    return false;
                }
                ++pollCount;
                if (snapshot.Status == targetStatus)
                {
                    error = String();
                    return true;
                }

                const UInt64 elapsed = static_cast<UInt64>(::GetTickCount64()) - start;
                const UInt64 limit = static_cast<UInt64>(timeoutMs > 0 ? timeoutMs : 0);
                if (elapsed >= limit)
                {
                    error = String("Timed out waiting for service '");
                    error += serviceName;
                    error += "' to reach status ";
                    error += std::to_string(targetStatus).c_str();
                    error += ".";
                    return false;
                }

                const UInt64 remaining = limit - elapsed;
                const UInt64 step = remaining < 50 ? remaining : 50;
                Threading::Thread::SleepMilliseconds(static_cast<Int64>(step));
            }
        }

        /// <summary>
        /// 按固定间隔采样服务状态，每次查询的结果追加到返回列表。
        /// </summary>
        /// <remarks>
        /// 第一次立即采样，之后每轮开始前等待 intervalMs 毫秒；count 非正时返回空列表。
        /// 任一轮查询失败即停止并保留已经采集到的样本，便于调用方分析部分结果。
        /// </remarks>
        /// <param name="count">采样次数，非正值表示不采样。</param>
        /// <param name="intervalMs">相邻两次采样的间隔毫秒数，非正值表示不等待。</param>
        /// <param name="error">任一轮失败时写入原因，成功时清空。</param>
        /// <returns>按时间顺序排列的只读快照列表。</returns>
        [[nodiscard]] Collections::List<ServiceSnapshot> Sample(
            Int32 count, Int32 intervalMs, String& error) const
        {
            Collections::List<ServiceSnapshot> samples;
            if (count <= 0)
            {
                error = String();
                return samples;
            }

            ServiceEnumerator enumerator;
            String openError;
            if (!enumerator.Open(openError))
            {
                error = openError;
                return samples;
            }

            for (Int32 i = 0; i < count; ++i)
            {
                if (i > 0 && intervalMs > 0)
                {
                    Threading::Thread::SleepMilliseconds(intervalMs);
                }
                ServiceSnapshot snapshot;
                String queryError;
                if (!enumerator.Query(serviceName, snapshot, queryError))
                {
                    error = queryError;
                    return samples;
                }
                samples.PushBack(std::move(snapshot));
            }

            error = String();
            return samples;
        }

        /// <summary>取得最近一次 WaitForStatus 的查询次数。</summary>
        /// <returns>大于或等于 0 的次数；尚未调用 WaitForStatus 时为 0。</returns>
        [[nodiscard]] Int32 PollCount() const noexcept
        {
            return pollCount;
        }
    };

    /// <summary>一次服务失败动作，映射 Win32 的 SC_ACTION。</summary>
    struct ServiceFailureAction
    {
        /// <summary>动作类型，与 SC_ACTION_TYPE 的取值一一对应。</summary>
        enum class Kind : UInt8
        {
            /// <summary>不执行动作。</summary>
            None,
            /// <summary>重启服务。</summary>
            Restart,
            /// <summary>重启计算机。</summary>
            Reboot,
            /// <summary>运行配置中指定的命令。</summary>
            Command
        };

        /// <summary>失败后执行的动作。</summary>
        Kind Action = Kind::None;
        /// <summary>执行该动作前的延迟毫秒数，来自 SC_ACTION.Delay。</summary>
        Int32 DelayMs = 0;
    };

    /// <summary>
    /// 服务失败动作的只读查询与描述。
    /// </summary>
    class ServiceFailureActions final
    {
    public:
        /// <summary>
        /// 查询 SERVICE_CONFIG_FAILURE_ACTIONS 配置，返回其中登记的动作序列。
        /// </summary>
        /// <remarks>
        /// OpenService 只请求 SERVICE_QUERY_CONFIG。先以空缓冲探测大小，再按
        /// ERROR_INSUFFICIENT_BUFFER 扩容重试。未配置失败动作时返回空列表且仍视为成功。
        /// 服务控制管理器返回的顺序即列表顺序。
        /// </remarks>
        /// <param name="serviceName">服务内部名称。</param>
        /// <param name="out">成功时写入动作列表，失败时清空。</param>
        /// <param name="error">失败时写入可读错误文本，成功时清空。</param>
        /// <returns>查询成功返回 true，否则返回 false 且 error 非空。</returns>
        static bool Query(const String& serviceName,
                          Collections::List<ServiceFailureAction>& out,
                          String& error)
        {
            out = Collections::List<ServiceFailureAction>();
            SC_HANDLE manager = ::OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
            if (manager == nullptr)
            {
                error = Detail::FormatWin32Error("OpenSCManager", ::GetLastError());
                return false;
            }

            const std::wstring wideName = Detail::ToWide(serviceName);
            SC_HANDLE service = ::OpenServiceW(manager, wideName.c_str(), SERVICE_QUERY_CONFIG);
            if (service == nullptr)
            {
                error = Detail::FormatWin32Error("OpenService", ::GetLastError());
                error += " (service: ";
                error += serviceName;
                error += ")";
                ::CloseServiceHandle(manager);
                return false;
            }

            DWORD bytesNeeded = 0;
            (void)::QueryServiceConfig2W(
                service, SERVICE_CONFIG_FAILURE_ACTIONS, nullptr, 0, &bytesNeeded);
            if (bytesNeeded == 0)
            {
                ::CloseServiceHandle(service);
                ::CloseServiceHandle(manager);
                error = String();
                return true;
            }

            std::vector<BYTE> buffer;
            for (;;)
            {
                buffer.resize(bytesNeeded);
                if (::QueryServiceConfig2W(
                        service, SERVICE_CONFIG_FAILURE_ACTIONS, buffer.data(),
                        static_cast<DWORD>(buffer.size()), &bytesNeeded) != 0)
                {
                    break;
                }
                const DWORD apiError = ::GetLastError();
                if (apiError == ERROR_INSUFFICIENT_BUFFER && bytesNeeded > buffer.size())
                {
                    continue;
                }
                ::CloseServiceHandle(service);
                ::CloseServiceHandle(manager);
                error = Detail::FormatWin32Error("QueryServiceConfig2", apiError);
                return false;
            }

            auto* actions = reinterpret_cast<SERVICE_FAILURE_ACTIONS*>(buffer.data());
            if (actions->lpsaActions != nullptr)
            {
                for (DWORD i = 0; i < actions->cActions; ++i)
                {
                    ServiceFailureAction item;
                    const SC_ACTION_TYPE type = actions->lpsaActions[i].Type;
                    if (type == SC_ACTION_REBOOT)
                    {
                        item.Action = ServiceFailureAction::Kind::Reboot;
                    }
                    // SC_ACTION_RUN_COMMAND 是 Vista 之后才出现在 SDK 的枚举项，
                    // 且枚举常量不是宏，defined 恒为假；用数值 3 兜底保证所有
                    // SDK 版本都能编译，若某 SDK 将其写成宏则优先使用命名常量。
#if defined(SC_ACTION_RUN_COMMAND)
                    else if (type == SC_ACTION_RUN_COMMAND)
                    {
                        item.Action = ServiceFailureAction::Kind::Command;
                    }
#else
                    else if (type == static_cast<SC_ACTION_TYPE>(3))
                    {
                        item.Action = ServiceFailureAction::Kind::Command;
                    }
#endif
                    else if (type == SC_ACTION_RESTART)
                    {
                        item.Action = ServiceFailureAction::Kind::Restart;
                    }
                    else
                    {
                        item.Action = ServiceFailureAction::Kind::None;
                    }
                    item.DelayMs = static_cast<Int32>(actions->lpsaActions[i].Delay);
                    out.PushBack(item);
                }
            }

            ::CloseServiceHandle(service);
            ::CloseServiceHandle(manager);
            error = String();
            return true;
        }

        /// <summary>
        /// 把 QueryServiceConfig2 返回的失败动作结构描述成单行文本。
        /// </summary>
        /// <remarks>
        /// 只读取传入结构，不访问 SCM、不修改内容。若字段在旧 SDK 中不存在，
        /// 对应片段会被跳过并在注释处说明，函数仍返回其余可用信息。
        /// </remarks>
        /// <param name="actions">已填充的失败动作结构，可以为空指针。</param>
        /// <returns>包含复位周期与各动作的文本；输入为空时返回空串。</returns>
        [[nodiscard]] static String Describe(SERVICE_FAILURE_ACTIONS* actions)
        {
            if (actions == nullptr)
            {
                return String();
            }

            String text("ResetPeriod=");
            text += std::to_string(actions->dwResetPeriod).c_str();
            text += "s; Actions=";
            if (actions->lpsaActions == nullptr || actions->cActions == 0)
            {
                text += "none";
                return text;
            }

            for (DWORD i = 0; i < actions->cActions; ++i)
            {
                if (i != 0)
                {
                    text += ", ";
                }
                const SC_ACTION_TYPE type = actions->lpsaActions[i].Type;
                if (type == SC_ACTION_NONE)
                {
                    text += "None";
                }
                else if (type == SC_ACTION_RESTART)
                {
                    text += "Restart";
                }
                else if (type == SC_ACTION_REBOOT)
                {
                    text += "Reboot";
                }
#if defined(SC_ACTION_RUN_COMMAND)
                else if (type == SC_ACTION_RUN_COMMAND)
#else
                else if (type == static_cast<SC_ACTION_TYPE>(3))
#endif
                {
                    text += "Command";
                }
                else
                {
                    text += "Unknown";
                }
                text += "(";
                text += std::to_string(actions->lpsaActions[i].Delay).c_str();
                text += "ms)";
            }
            return text;
        }
    };
#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
}  // namespace ASL::ServiceProcess
