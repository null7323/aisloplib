#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Processes.h
//  进程枚举 / 控制 / 令牌信息
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 枚举用 Toolhelp 快照（CreateToolhelp32Snapshot）：一次遍历拿到
//     PID、父 PID、线程数、基础优先级、可执行文件名，不做 N 次 OpenProcess；
//  2. 「详细信息」（工作集、句柄数、完整映像路径、所属用户、完整性级别）
//     需要打开目标进程，失败是常态（系统进程、别的用户的进程），
//     所以这一类查询全部返回 bool / 空串，不抛异常；
//  3. 只有 <c>GetProcess</c>（明确要求"必须存在"）在找不到时抛异常；
//  4. 权限一律用最小集合：<c>PROCESS_QUERY_LIMITED_INFORMATION</c>
//     （Vista+ 即可用，比 PROCESS_QUERY_INFORMATION 宽松得多）。
//
//  用法
//  --------------------------------------------------------------------------
//      for (const auto& entry : Processes::GetProcesses())
//      {
//          std::printf("%5u  %s\n", entry.ProcessId, entry.ExecutableName.CStr());
//      }
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Collections/List.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Error.h"
    #include "Handles.h"
    #include "Internal/Api.h"

    #include <vector>

namespace ASL::OSLibrary::Windows
{
    // ========================================================================
    //  ProcessInfo
    // ========================================================================

    /// <summary>进程信息。</summary>
    /// <remarks>
    /// <c>GetProcesses</c> 只填快照能直接给出的字段（PID 组、线程数、优先级、映像名）；
    /// 其余字段由 <c>GetProcess</c> / <c>TryGetProcess</c> 通过打开进程补全，
    /// 打开失败时保持为 0。
    /// </remarks>
    struct ProcessInfo
    {
        /// <summary>进程 ID。</summary>
        UInt32 ProcessId = 0;
        /// <summary>父进程 ID。</summary>
        UInt32 ParentProcessId = 0;
        /// <summary>线程数。</summary>
        UInt32 ThreadCount = 0;
        /// <summary>基础优先级（<c>PROCESSENTRY32W::pcPriClassBase</c>）。</summary>
        Int32 BasePriority = 0;
        /// <summary>会话 ID；取不到时为 <c>0xFFFFFFFF</c>。</summary>
        UInt32 SessionId = 0xFFFFFFFFu;
        /// <summary>可执行文件名（不含路径）。</summary>
        String ExecutableName;
        /// <summary>完整映像路径（需要打开进程，可能为空）。</summary>
        String ExecutablePath;
        /// <summary>工作集大小（字节）。</summary>
        UInt64 WorkingSetBytes = 0;
        /// <summary>私有提交字节数。</summary>
        UInt64 PrivateBytes = 0;
        /// <summary>句柄数。</summary>
        UInt32 HandleCount = 0;
        /// <summary>是否成功打开并读到详细信息。</summary>
        bool HasDetails = false;
    };

    // ========================================================================
    //  TokenInfo
    // ========================================================================

    /// <summary>进程令牌信息（身份、完整性级别、提权状态）。</summary>
    struct TokenInfo
    {
        /// <summary>账户名，形如 <c>DOMAIN\user</c>；解析失败时为空串。</summary>
        String UserName;
        /// <summary>用户 SID 的字符串形式，例如 <c>S-1-5-21-...</c>。</summary>
        String UserSid;
        /// <summary>完整性级别：<c>Untrusted</c> / <c>Low</c> / <c>Medium</c> / <c>High</c> / <c>System</c> / <c>Protected</c>。</summary>
        String IntegrityLevel;
        /// <summary>令牌完整性级别 RID（0x0000 / 0x1000 / 0x2000 / 0x3000 / 0x4000 / 0x5000）。</summary>
        UInt32 IntegrityRid = 0;
        /// <summary>是否已提权（UAC 提升后的管理员令牌）。</summary>
        bool IsElevated = false;
        /// <summary>是否处于 AppContainer 沙箱（UWP / 受保护进程）。</summary>
        bool IsAppContainer = false;
        /// <summary>令牌所属会话 ID。</summary>
        UInt32 SessionId = 0xFFFFFFFFu;
        /// <summary>启用的特权数量。</summary>
        UInt32 PrivilegeCount = 0;
        /// <summary>是否成功读到任何字段。</summary>
        bool IsValid = false;
    };

    /// <summary>进程内的线程信息（Toolhelp 快照）。</summary>
    struct ThreadInfo
    {
        /// <summary>线程 ID。</summary>
        UInt32 ThreadId = 0;
        /// <summary>所属进程 ID。</summary>
        UInt32 OwnerProcessId = 0;
        /// <summary>基础优先级。</summary>
        Int32 BasePriority = 0;
        /// <summary>相对优先级增量。</summary>
        Int32 DeltaPriority = 0;
        /// <summary>线程标志（<c>THREAD_*</c>）。</summary>
        UInt32 Flags = 0;
    };

    /// <summary>进程加载的模块（DLL / EXE）信息。</summary>
    struct ModuleInfo
    {
        /// <summary>模块短名，例如 <c>kernel32.dll</c>。</summary>
        String ModuleName;
        /// <summary>模块完整路径。</summary>
        String FilePath;
        /// <summary>加载基址。</summary>
        UInt64 BaseAddress = 0;
        /// <summary>映像大小（字节）。</summary>
        UInt64 Size = 0;
        /// <summary>全局引用计数。</summary>
        UInt32 GlobalUsageCount = 0;
        /// <summary>进程引用计数。</summary>
        UInt32 ProcessUsageCount = 0;
    };

    /// <summary>进程列表的汇总统计（按已填字段累加，不额外打开进程）。</summary>
    struct ProcessStatistics
    {
        /// <summary>进程数。</summary>
        SizeType ProcessCount = 0;
        /// <summary>线程总数。</summary>
        SizeType ThreadCount = 0;
        /// <summary>工作集总计（字节；只累加已读到详情的进程）。</summary>
        UInt64 WorkingSetBytes = 0;
        /// <summary>私有提交总计（字节；只累加已读到详情的进程）。</summary>
        UInt64 PrivateBytes = 0;
        /// <summary>成功读到详情的进程数。</summary>
        SizeType DetailedProcessCount = 0;
    };

    // ========================================================================
    //  Processes
    // ========================================================================

    /// <summary>进程查询与控制门面。</summary>
    class Processes final
    {
    private:
        /// <summary>按"查询有限信息"权限打开进程。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <param name="access">访问权限。</param>
        /// <returns>持有进程句柄的 RAII 对象；失败时无效。</returns>
        [[nodiscard]] static UniqueHandle OpenTarget(UInt32 processId,
                                                     UInt32 access = 0x1000u /* PROCESS_QUERY_LIMITED_INFORMATION */) noexcept
        {
            return UniqueHandle(reinterpret_cast<NativeHandle>(
                ::OpenProcess(static_cast<DWORD>(access), 0, static_cast<DWORD>(processId))));
        }

        /// <summary>把 SID 转成字符串；调用方负责 <c>LocalFree</c>。</summary>
        /// <param name="sid">SID 指针。</param>
        /// <returns>字符串形式的 SID；失败时为空串。</returns>
        [[nodiscard]] static String SidToString(void* sid)
        {
            if (sid == nullptr)
            {
                return String();
            }
            wchar_t* text = nullptr;
            if (::ConvertSidToStringSidW(static_cast<PSID>(sid), &text) == 0 || text == nullptr)
            {
                return String();
            }
            String result = Internal::Narrow(text);
            ::LocalFree(text);
            return result;
        }

        /// <summary>把完整性级别 RID 转成名称。</summary>
        /// <param name="rid">RID。</param>
        /// <returns>名称。</returns>
        [[nodiscard]] static String IntegrityName(UInt32 rid)
        {
            if (rid >= 0x5000u)
            {
                return String("Protected");
            }
            switch (rid)
            {
                case 0x0000u: return String("Untrusted");
                case 0x1000u: return String("Low");
                case 0x2000u: return String("Medium");
                case 0x3000u: return String("High");
                case 0x4000u: return String("System");
                default:      return String("Medium");
            }
        }

    public:
        /// <summary>当前进程 ID。</summary>
        /// <returns>PID。</returns>
        [[nodiscard]] static UInt32 CurrentProcessId() noexcept
        {
            return static_cast<UInt32>(::GetCurrentProcessId());
        }

        /// <summary>枚举本机所有进程（Toolhelp 快照）。</summary>
        /// <returns>进程列表；快照失败时返回空列表。</returns>
        [[nodiscard]] static Collections::List<ProcessInfo> GetProcesses()
        {
            Collections::List<ProcessInfo> result;

            UniqueHandle snapshot(reinterpret_cast<NativeHandle>(
                ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)));
            if (!snapshot.IsValid())
            {
                return result;
            }

            PROCESSENTRY32W entry{};
            entry.dwSize = static_cast<DWORD>(sizeof(entry));
            if (::Process32FirstW(static_cast<HANDLE>(snapshot.Get()), &entry) == 0)
            {
                return result;
            }

            do
            {
                ProcessInfo info;
                info.ProcessId = static_cast<UInt32>(entry.th32ProcessID);
                info.ParentProcessId = static_cast<UInt32>(entry.th32ParentProcessID);
                info.ThreadCount = static_cast<UInt32>(entry.cntThreads);
                info.BasePriority = static_cast<Int32>(entry.pcPriClassBase);
                info.ExecutableName = Internal::Narrow(entry.szExeFile);

                DWORD session = 0;
                if (::ProcessIdToSessionId(entry.th32ProcessID, &session) != 0)
                {
                    info.SessionId = static_cast<UInt32>(session);
                }
                result.Add(info);
            } while (::Process32NextW(static_cast<HANDLE>(snapshot.Get()), &entry) != 0);

            return result;
        }

        /// <summary>按映像名筛选进程（不含路径，大小写不敏感）。</summary>
        /// <param name="imageName">映像名，例如 <c>explorer.exe</c>。</param>
        /// <returns>匹配的进程列表。</returns>
        [[nodiscard]] static Collections::List<ProcessInfo> FindByName(StringView imageName)
        {
            Collections::List<ProcessInfo> result;
            if (imageName.IsEmpty())
            {
                return result;
            }
            const String wanted = String(imageName).ToLower();
            for (const ProcessInfo& entry : GetProcesses())
            {
                if (entry.ExecutableName.ToLower() == wanted)
                {
                    result.Add(entry);
                }
            }
            return result;
        }

        /// <summary>按父进程 ID 筛选直接子进程。</summary>
        /// <param name="parentProcessId">父进程 ID。</param>
        /// <returns>子进程列表。</returns>
        [[nodiscard]] static Collections::List<ProcessInfo> GetChildren(
            UInt32 parentProcessId)
        {
            Collections::List<ProcessInfo> result;
            for (const ProcessInfo& entry : GetProcesses())
            {
                if (entry.ParentProcessId == parentProcessId &&
                    entry.ProcessId != parentProcessId)
                {
                    result.Add(entry);
                }
            }
            return result;
        }

        /// <summary>汇总一批进程信息（内存字段只累加已读到详情的进程）。</summary>
        /// <param name="processes">进程列表。</param>
        /// <returns>汇总结果。</returns>
        [[nodiscard]] static ProcessStatistics Summarize(
            const Collections::List<ProcessInfo>& processes)
        {
            ProcessStatistics summary;
            summary.ProcessCount = processes.Count();
            for (const ProcessInfo& entry : processes)
            {
                summary.ThreadCount += entry.ThreadCount;
                if (entry.HasDetails)
                {
                    ++summary.DetailedProcessCount;
                    summary.WorkingSetBytes += entry.WorkingSetBytes;
                    summary.PrivateBytes += entry.PrivateBytes;
                }
            }
            return summary;
        }

        /// <summary>对当前快照做汇总（不打开进程，内存字段为 0）。</summary>
        /// <returns>汇总结果。</returns>
        [[nodiscard]] static ProcessStatistics GetStatistics()
        {
            return Summarize(GetProcesses());
        }

        /// <summary>枚举指定进程的所有线程。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <returns>线程列表；快照失败时为空。</returns>
        [[nodiscard]] static Collections::List<ThreadInfo> GetThreads(UInt32 processId)
        {
            Collections::List<ThreadInfo> result;

            UniqueHandle snapshot(reinterpret_cast<NativeHandle>(
                ::CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0)));
            if (!snapshot.IsValid())
            {
                return result;
            }

            THREADENTRY32 entry{};
            entry.dwSize = static_cast<DWORD>(sizeof(entry));
            if (::Thread32First(static_cast<HANDLE>(snapshot.Get()), &entry) == 0)
            {
                return result;
            }

            do
            {
                if (entry.th32OwnerProcessID != processId)
                {
                    continue;
                }
                ThreadInfo info;
                info.ThreadId = static_cast<UInt32>(entry.th32ThreadID);
                info.OwnerProcessId = static_cast<UInt32>(entry.th32OwnerProcessID);
                info.BasePriority = static_cast<Int32>(entry.tpBasePri);
                info.DeltaPriority = static_cast<Int32>(entry.tpDeltaPri);
                info.Flags = static_cast<UInt32>(entry.dwFlags);
                result.Add(info);
            } while (::Thread32Next(static_cast<HANDLE>(snapshot.Get()), &entry) != 0);

            return result;
        }

        /// <summary>枚举指定进程加载的模块（EXE 与所有 DLL）。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <returns>模块列表（第一项通常是主可执行文件）；快照失败时为空。</returns>
        /// <remarks>
        /// 需要 <c>PROCESS_QUERY_INFORMATION</c> 权限，服务进程 / 受保护进程可能失败。
        /// </remarks>
        [[nodiscard]] static Collections::List<ModuleInfo> GetModules(UInt32 processId)
        {
            Collections::List<ModuleInfo> result;

            UniqueHandle snapshot(reinterpret_cast<NativeHandle>(
                ::CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId)));
            if (!snapshot.IsValid())
            {
                return result;
            }

            MODULEENTRY32W entry{};
            entry.dwSize = static_cast<DWORD>(sizeof(entry));
            if (::Module32FirstW(static_cast<HANDLE>(snapshot.Get()), &entry) == 0)
            {
                return result;
            }

            do
            {
                ModuleInfo info;
                info.ModuleName = Internal::Narrow(entry.szModule);
                info.FilePath = Internal::Narrow(entry.szExePath);
                /// modBaseAddr 是 BYTE*：先经 NativeUnsignedInteger 转成地址数值。
                info.BaseAddress = static_cast<UInt64>(
                    reinterpret_cast<NativeUnsignedInteger>(entry.modBaseAddr));
                info.Size = static_cast<UInt64>(entry.modBaseSize);
                info.GlobalUsageCount = static_cast<UInt32>(entry.GlblcntUsage);
                info.ProcessUsageCount = static_cast<UInt32>(entry.ProccntUsage);
                result.Add(info);
            } while (::Module32NextW(static_cast<HANDLE>(snapshot.Get()), &entry) != 0);

            return result;
        }

        /// <summary>查询单个进程的完整信息。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <param name="result">输出参数。</param>
        /// <returns>进程存在且至少读到基本信息时为 true。</returns>
        [[nodiscard]] static bool TryGetProcess(UInt32 processId, ProcessInfo& result)
        {
            result = ProcessInfo{};
            result.ProcessId = processId;

            UniqueHandle process = OpenTarget(processId);
            if (!process.IsValid())
            {
                return false;
            }

            // 完整映像路径
            wchar_t path[MAX_PATH * 2] = {};
            DWORD pathLength = static_cast<DWORD>(sizeof(path) / sizeof(path[0]));
            if (::QueryFullProcessImageNameW(static_cast<HANDLE>(process.Get()), 0, path, &pathLength) != 0)
            {
                result.ExecutablePath = Internal::Narrow(path, static_cast<int>(pathLength));
                // 文件名取最后一个分隔符之后的部分
                const SizeType slash = result.ExecutablePath.LastIndexOf('\\');
                result.ExecutableName = (slash == InvalidIndex)
                                            ? result.ExecutablePath
                                            : result.ExecutablePath.SubString(slash + 1);
            }

            PROCESS_MEMORY_COUNTERS_EX counters{};
            if (::GetProcessMemoryInfo(static_cast<HANDLE>(process.Get()),
                                       reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                                       static_cast<DWORD>(sizeof(counters))) != 0)
            {
                result.WorkingSetBytes = static_cast<UInt64>(counters.WorkingSetSize);
                result.PrivateBytes = static_cast<UInt64>(counters.PrivateUsage);
            }

            DWORD handles = 0;
            if (::GetProcessHandleCount(static_cast<HANDLE>(process.Get()), &handles) != 0)
            {
                result.HandleCount = static_cast<UInt32>(handles);
            }

            DWORD session = 0;
            if (::ProcessIdToSessionId(static_cast<DWORD>(processId), &session) != 0)
            {
                result.SessionId = static_cast<UInt32>(session);
            }

            result.HasDetails = true;
            return true;
        }

        /// <summary>查询单个进程的完整信息，进程不存在时抛异常。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <returns>进程信息。</returns>
        [[nodiscard]] static ProcessInfo GetProcess(UInt32 processId)
        {
            ProcessInfo info;
            if (!TryGetProcess(processId, info))
            {
                const UInt32 code = Internal::LastError();
                Runtime::ThrowHelper::Throw<Win32Exception>("OpenProcess",
                                     code != 0 ? code : static_cast<UInt32>(Win32ErrorCode::InvalidParameter));
            }
            return info;
        }

        /// <summary>进程是否存在（以能否打开查询句柄为准）。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <returns>存在时为 true。</returns>
        [[nodiscard]] static bool Exists(UInt32 processId) noexcept
        {
            return OpenTarget(processId).IsValid();
        }

        /// <summary>查询进程的完整映像路径。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <returns>路径；打不开或没有权限时返回空串。</returns>
        [[nodiscard]] static String GetExecutablePath(UInt32 processId)
        {
            UniqueHandle process = OpenTarget(processId);
            if (!process.IsValid())
            {
                return String();
            }
            wchar_t path[MAX_PATH * 2] = {};
            DWORD length = static_cast<DWORD>(sizeof(path) / sizeof(path[0]));
            if (::QueryFullProcessImageNameW(static_cast<HANDLE>(process.Get()), 0, path, &length) == 0)
            {
                return String();
            }
            return Internal::Narrow(path, static_cast<int>(length));
        }

        /// <summary>查询进程所属账户，形如 <c>DOMAIN\user</c>。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <returns>账户名；查询失败时返回空串。</returns>
        [[nodiscard]] static String GetOwner(UInt32 processId)
        {
            UniqueHandle process = OpenTarget(processId);
            if (!process.IsValid())
            {
                return String();
            }
            HANDLE token = nullptr;
            if (::OpenProcessToken(static_cast<HANDLE>(process.Get()), TOKEN_QUERY, &token) == 0)
            {
                return String();
            }
            UniqueHandle tokenHandle(reinterpret_cast<NativeHandle>(token));

            DWORD needed = 0;
            ::GetTokenInformation(token, TokenUser, nullptr, 0, &needed);
            if (needed == 0)
            {
                return String();
            }
            std::vector<BYTE> buffer(static_cast<SizeType>(needed));
            if (::GetTokenInformation(token, TokenUser, buffer.data(), needed, &needed) == 0)
            {
                return String();
            }
            const auto* user = reinterpret_cast<const TOKEN_USER*>(buffer.data());
            if (user->User.Sid == nullptr)
            {
                return String();
            }

            wchar_t name[256] = {};
            wchar_t domain[256] = {};
            DWORD nameLength = static_cast<DWORD>(sizeof(name) / sizeof(name[0]));
            DWORD domainLength = static_cast<DWORD>(sizeof(domain) / sizeof(domain[0]));
            SID_NAME_USE use = SidTypeUnknown;
            if (::LookupAccountSidW(nullptr, user->User.Sid, name, &nameLength,
                                    domain, &domainLength, &use) == 0)
            {
                return String();
            }

            String result = Internal::Narrow(domain, static_cast<int>(domainLength));
            if (!result.IsEmpty())
            {
                result += "\\";
            }
            result += Internal::Narrow(name, static_cast<int>(nameLength));
            return result;
        }

        /// <summary>读取进程令牌信息（身份 / 完整性级别 / 提权状态）。</summary>
        /// <param name="processId">进程 ID；传 0 表示当前进程。</param>
        /// <returns>令牌信息；查询失败时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static TokenInfo GetToken(UInt32 processId)
        {
            TokenInfo result;

            UniqueHandle process;
            HANDLE rawProcess = nullptr;
            if (processId == 0)
            {
                rawProcess = ::GetCurrentProcess();
            }
            else
            {
                process = OpenTarget(processId);
                if (!process.IsValid())
                {
                    return result;
                }
                rawProcess = static_cast<HANDLE>(process.Get());
            }

            HANDLE token = nullptr;
            if (::OpenProcessToken(rawProcess, TOKEN_QUERY, &token) == 0)
            {
                return result;
            }
            UniqueHandle tokenHandle(reinterpret_cast<NativeHandle>(token));

            DWORD needed = 0;
            ::GetTokenInformation(token, TokenUser, nullptr, 0, &needed);
            if (needed != 0)
            {
                std::vector<BYTE> buffer(static_cast<SizeType>(needed));
                if (::GetTokenInformation(token, TokenUser, buffer.data(), needed, &needed) != 0)
                {
                    const auto* user = reinterpret_cast<const TOKEN_USER*>(buffer.data());
                    result.UserSid = SidToString(user->User.Sid);

                    wchar_t name[256] = {};
                    wchar_t domain[256] = {};
                    DWORD nameLength = static_cast<DWORD>(sizeof(name) / sizeof(name[0]));
                    DWORD domainLength = static_cast<DWORD>(sizeof(domain) / sizeof(domain[0]));
                    SID_NAME_USE use = SidTypeUnknown;
                    if (::LookupAccountSidW(nullptr, user->User.Sid, name, &nameLength,
                                            domain, &domainLength, &use) != 0)
                    {
                        String account = Internal::Narrow(domain, static_cast<int>(domainLength));
                        if (!account.IsEmpty())
                        {
                            account += "\\";
                        }
                        account += Internal::Narrow(name, static_cast<int>(nameLength));
                        result.UserName = account;
                    }
                    result.IsValid = true;
                }
            }

            // 完整性级别
            needed = 0;
            ::GetTokenInformation(token, TokenIntegrityLevel, nullptr, 0, &needed);
            if (needed != 0)
            {
                std::vector<BYTE> buffer(static_cast<SizeType>(needed));
                if (::GetTokenInformation(token, TokenIntegrityLevel, buffer.data(), needed, &needed) != 0)
                {
                    const auto* label = reinterpret_cast<const TOKEN_MANDATORY_LABEL*>(buffer.data());
                    if (label->Label.Sid != nullptr)
                    {
                        const UINT8 count = *::GetSidSubAuthorityCount(label->Label.Sid);
                        if (count > 0)
                        {
                            const DWORD rid = *::GetSidSubAuthority(
                                label->Label.Sid, static_cast<DWORD>(count - 1));
                            result.IntegrityRid = static_cast<UInt32>(rid);
                            result.IntegrityLevel = IntegrityName(static_cast<UInt32>(rid));
                            result.IsValid = true;
                        }
                    }
                }
            }

            // 提权状态
            TOKEN_ELEVATION elevation{};
            needed = static_cast<DWORD>(sizeof(elevation));
            if (::GetTokenInformation(token, TokenElevation, &elevation, needed, &needed) != 0)
            {
                result.IsElevated = elevation.TokenIsElevated != 0;
                result.IsValid = true;
            }

            // 是否 AppContainer
            DWORD isAppContainer = 0;
            needed = static_cast<DWORD>(sizeof(isAppContainer));
            if (::GetTokenInformation(token, TokenIsAppContainer, &isAppContainer, needed, &needed) != 0)
            {
                result.IsAppContainer = isAppContainer != 0;
            }

            // 会话 ID
            DWORD session = 0;
            needed = static_cast<DWORD>(sizeof(session));
            if (::GetTokenInformation(token, TokenSessionId, &session, needed, &needed) != 0)
            {
                result.SessionId = static_cast<UInt32>(session);
            }

            // 特权数量
            needed = 0;
            ::GetTokenInformation(token, TokenPrivileges, nullptr, 0, &needed);
            if (needed != 0)
            {
                std::vector<BYTE> buffer(static_cast<SizeType>(needed));
                if (::GetTokenInformation(token, TokenPrivileges, buffer.data(), needed, &needed) != 0)
                {
                    const auto* privileges = reinterpret_cast<const TOKEN_PRIVILEGES*>(buffer.data());
                    result.PrivilegeCount = static_cast<UInt32>(privileges->PrivilegeCount);
                }
            }

            return result;
        }

        /// <summary>当前进程是否已提权。</summary>
        /// <returns>已提权为 true。</returns>
        [[nodiscard]] static bool IsCurrentProcessElevated()
        {
            return GetToken(0).IsElevated;
        }

        /// <summary>终止进程。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <param name="exitCode">退出码。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool Terminate(UInt32 processId, UInt32 exitCode = 0) noexcept
        {
            UniqueHandle process = OpenTarget(processId, 0x0001u /* PROCESS_TERMINATE */);
            if (!process.IsValid())
            {
                return false;
            }
            return ::TerminateProcess(static_cast<HANDLE>(process.Get()),
                                      static_cast<UINT>(exitCode)) != 0;
        }

        /// <summary>等待进程退出。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <param name="timeoutMilliseconds">超时毫秒数；默认无限等待。</param>
        /// <param name="exitCode">可选的退出码输出。</param>
        /// <returns>进程已退出时为 true；超时或无法打开时为 false。</returns>
        [[nodiscard]] static bool WaitForExit(UInt32 processId,
                                              UInt32 timeoutMilliseconds = Internal::InfiniteTimeout,
                                              UInt32* exitCode = nullptr) noexcept
        {
            UniqueHandle process = OpenTarget(processId, 0x00100000u /* SYNCHRONIZE */);
            if (!process.IsValid())
            {
                return false;
            }
            const DWORD status = ::WaitForSingleObject(static_cast<HANDLE>(process.Get()),
                                                       static_cast<DWORD>(timeoutMilliseconds));
            if (status != WAIT_OBJECT_0)
            {
                return false;
            }
            if (exitCode != nullptr)
            {
                DWORD code = 0;
                if (::GetExitCodeProcess(static_cast<HANDLE>(process.Get()), &code) != 0)
                {
                    *exitCode = static_cast<UInt32>(code);
                }
            }
            return true;
        }

        /// <summary>读取退出码。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <param name="exitCode">输出参数。</param>
        /// <returns>成功时为 true；进程仍在运行时 <paramref name="exitCode"/> 为 <c>STILL_ACTIVE</c>。</returns>
        [[nodiscard]] static bool TryGetExitCode(UInt32 processId, UInt32& exitCode) noexcept
        {
            UniqueHandle process = OpenTarget(processId);
            if (!process.IsValid())
            {
                return false;
            }
            DWORD code = 0;
            if (::GetExitCodeProcess(static_cast<HANDLE>(process.Get()), &code) == 0)
            {
                return false;
            }
            exitCode = static_cast<UInt32>(code);
            return true;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
