#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Shell.h
//  Shell 集成：已知文件夹 / 启动程序 / 资源管理器 / 回收站
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 已知文件夹走 SHGetKnownFolderPath，而不是 SHGetFolderPath（后者是
//     CSIDL 时代的遗留，取不到「下载」这类新文件夹）；
//     FOLDERID_* 常量来自 knownfolders.h，链接时需要 uuid.lib。
//  2. 启动外部程序用 ShellExecuteExW：它能处理"文件关联"（用默认程序打开
//     .txt / .pdf / 网址），这是 CreateProcess 做不到的。
//     默认加上 SEE_MASK_FLAG_NO_UI，避免在无桌面会话里弹出错误对话框。
//  3. 所有路径参数收 UTF-8 的 String，内部转 UTF-16；
//     返回码统一用 bool / 结构体，不抛异常——启动失败的原因
//     （没有关联程序、用户取消 UAC）属于正常业务分支。
//  4. 回收站相关操作需要 double-null 结尾的路径列表，这里统一在内部拼好。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../String.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Internal/Api.h"

    #include <objbase.h>

namespace ASL::OSLibrary::Windows
{
    // ========================================================================
    //  已知文件夹
    // ========================================================================

    /// <summary>已知文件夹（对应 <c>FOLDERID_*</c> 的常用子集）。</summary>
    enum class KnownFolder : UInt32
    {
        /// <summary>桌面。</summary>
        Desktop = 0,
        /// <summary>文档。</summary>
        Documents,
        /// <summary>下载。</summary>
        Downloads,
        /// <summary>音乐。</summary>
        Music,
        /// <summary>图片。</summary>
        Pictures,
        /// <summary>视频。</summary>
        Videos,
        /// <summary>漫游 AppData（<c>%APPDATA%</c>）。</summary>
        RoamingAppData,
        /// <summary>本地 AppData（<c>%LOCALAPPDATA%</c>）。</summary>
        LocalAppData,
        /// <summary>程序数据（<c>%ProgramData%</c>）。</summary>
        ProgramData,
        /// <summary>Program Files。</summary>
        ProgramFiles,
        /// <summary>Program Files (x86)。</summary>
        ProgramFilesX86,
        /// <summary>Windows 目录。</summary>
        Windows,
        /// <summary>System32。</summary>
        System,
        /// <summary>SysWOW64。</summary>
        SystemX86,
        /// <summary>用户配置目录。</summary>
        UserProfile,
        /// <summary>公共目录。</summary>
        Public,
        /// <summary>启动文件夹。</summary>
        Startup,
        /// <summary>公共启动文件夹。</summary>
        CommonStartup,
        /// <summary>字体目录。</summary>
        Fonts,
        /// <summary>模板目录。</summary>
        Templates,
        /// <summary>公共桌面。</summary>
        CommonDesktop,
        /// <summary>公共文档。</summary>
        CommonDocuments,
    };

    // ========================================================================
    //  启动结果
    // ========================================================================

    /// <summary>ShellExecuteEx 的执行结果。</summary>
    struct ShellExecuteResult
    {
        /// <summary>是否成功启动。</summary>
        bool Started = false;
        /// <summary>子进程 ID（<c>SEE_MASK_NOCLOSEPROCESS</c> 有效时）。</summary>
        UInt32 ProcessId = 0;
        /// <summary>退出码；未等待或未启动时为 0。</summary>
        UInt32 ExitCode = 0;
        /// <summary>是否拿到了退出码。</summary>
        bool HasExitCode = false;
        /// <summary>失败时的 Win32 错误码。</summary>
        UInt32 ErrorCode = 0;
    };

    // ========================================================================
    //  Shell
    // ========================================================================

    /// <summary>Shell 集成门面。</summary>
    class ShellIntegration final
    {
    private:
        /// <summary>已知文件夹 → FOLDERID 的映射。</summary>
        /// <param name="folder">已知文件夹。</param>
        /// <returns>FOLDERID 引用。</returns>
        [[nodiscard]] static const KNOWNFOLDERID& FolderId(KnownFolder folder) noexcept
        {
            switch (folder)
            {
                case KnownFolder::Desktop:        return FOLDERID_Desktop;
                case KnownFolder::Documents:      return FOLDERID_Documents;
                case KnownFolder::Downloads:      return FOLDERID_Downloads;
                case KnownFolder::Music:          return FOLDERID_Music;
                case KnownFolder::Pictures:       return FOLDERID_Pictures;
                case KnownFolder::Videos:         return FOLDERID_Videos;
                case KnownFolder::RoamingAppData: return FOLDERID_RoamingAppData;
                case KnownFolder::LocalAppData:   return FOLDERID_LocalAppData;
                case KnownFolder::ProgramData:    return FOLDERID_ProgramData;
                case KnownFolder::ProgramFiles:   return FOLDERID_ProgramFiles;
                case KnownFolder::ProgramFilesX86:return FOLDERID_ProgramFilesX86;
                case KnownFolder::Windows:        return FOLDERID_Windows;
                case KnownFolder::System:         return FOLDERID_System;
                case KnownFolder::SystemX86:      return FOLDERID_SystemX86;
                case KnownFolder::UserProfile:    return FOLDERID_Profile;
                case KnownFolder::Public:         return FOLDERID_Public;
                case KnownFolder::Startup:        return FOLDERID_Startup;
                case KnownFolder::CommonStartup:  return FOLDERID_CommonStartup;
                case KnownFolder::Fonts:          return FOLDERID_Fonts;
                case KnownFolder::Templates:      return FOLDERID_Templates;
                case KnownFolder::CommonDesktop:  return FOLDERID_PublicDesktop;
                case KnownFolder::CommonDocuments:return FOLDERID_PublicDocuments;
                default:                          return FOLDERID_Profile;
            }
        }

        /// <summary>COM 单线程套间的临时初始化守卫。</summary>
        /// <remarks>
        /// Shell 的一部分 API 要求当前线程已初始化 COM。这里只在"确实需要"
        /// 时初始化，并在析构时只回退自己初始化的那一次——不会打乱宿主
        /// 已有的套间模型（<c>RPC_E_CHANGED_MODE</c> 时保持原状）。
        /// </remarks>
        class ComApartment
        {
        public:
            /// <summary>按需初始化 COM。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ComApartment() noexcept
            {
                const HRESULT status = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
                owned = SUCCEEDED(status);
            }

            /// <summary>函数 <c>ComApartment</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>const ComApartment&amp;</c>。</param>
            /// <returns>操作结果。</returns>
            ComApartment(const ComApartment&) = delete;
            /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
            ComApartment& operator=(const ComApartment&) = delete;

            /// <summary>回退自己初始化的 COM。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ~ComApartment()
            {
                if (owned)
                {
                    ::CoUninitialize();
                }
            }

        private:
            /// <summary>保存 <c>owned</c> 的状态；类型与取值范围见声明。</summary>
            bool owned = false;
        };

    public:
        /// <summary>取已知文件夹的物理路径。</summary>
        /// <param name="folder">已知文件夹。</param>
        /// <returns>路径；失败时返回空串（例如该文件夹被策略重定向且不存在）。</returns>
        [[nodiscard]] static String GetFolderPath(KnownFolder folder)
        {
            ComApartment apartment;
            wchar_t* raw = nullptr;
            const HRESULT status = ::SHGetKnownFolderPath(FolderId(folder), 0, nullptr, &raw);
            if (FAILED(status) || raw == nullptr)
            {
                if (raw != nullptr)
                {
                    ::CoTaskMemFree(raw);
                }
                return String();
            }
            String result = Internal::Narrow(raw);
            ::CoTaskMemFree(raw);
            return result;
        }

        /// <summary>取已知文件夹的物理路径。</summary>
        /// <param name="folder">已知文件夹。</param>
        /// <param name="result">输出参数。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryGetFolderPath(KnownFolder folder, String& result)
        {
            result = GetFolderPath(folder);
            return !result.IsEmpty();
        }

        /// <summary>用系统关联的方式打开文件 / 网址 / 文件夹。</summary>
        /// <param name="target">目标路径或 URL。</param>
        /// <param name="arguments">命令行参数（已按需加引号）。</param>
        /// <param name="verb">动作，例如 <c>"open"</c> / <c>"runas"</c> / <c>"print"</c>。</param>
        /// <param name="workingDirectory">工作目录；空表示由系统决定。</param>
        /// <param name="wait">是否等待进程结束并取退出码。</param>
        /// <param name="timeoutMilliseconds">等待上限（毫秒）。</param>
        /// <returns>执行结果。</returns>
        [[nodiscard]] static ShellExecuteResult Execute(const String& target,
                                                        const String& arguments = String(),
                                                        const String& verb = String("open"),
                                                        const String& workingDirectory = String(),
                                                        bool wait = false,
                                                        UInt32 timeoutMilliseconds = 60000)
        {
            ShellExecuteResult result;
            if (target.IsEmpty())
            {
                result.ErrorCode = 87;   // ERROR_INVALID_PARAMETER
                return result;
            }

            ComApartment apartment;

            const std::wstring nativeTarget = Internal::Widen(target);
            const std::wstring nativeArguments = Internal::Widen(arguments);
            const std::wstring nativeVerb = Internal::Widen(verb);
            const std::wstring nativeDirectory = Internal::Widen(workingDirectory);

            SHELLEXECUTEINFOW info{};
            info.cbSize = static_cast<DWORD>(sizeof(info));
            info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
            info.lpVerb = nativeVerb.empty() ? nullptr : nativeVerb.c_str();
            info.lpFile = nativeTarget.c_str();
            info.lpParameters = nativeArguments.empty() ? nullptr : nativeArguments.c_str();
            info.lpDirectory = nativeDirectory.empty() ? nullptr : nativeDirectory.c_str();
            info.nShow = SW_SHOWNORMAL;

            if (::ShellExecuteExW(&info) == 0)
            {
                result.ErrorCode = Internal::LastError();
                return result;
            }

            result.Started = true;
            result.ProcessId = static_cast<UInt32>(::GetProcessId(info.hProcess));

            if (wait && info.hProcess != nullptr)
            {
                const DWORD status = ::WaitForSingleObject(info.hProcess,
                                                           static_cast<DWORD>(timeoutMilliseconds));
                if (status == WAIT_OBJECT_0)
                {
                    DWORD exitCode = 0;
                    if (::GetExitCodeProcess(info.hProcess, &exitCode) != 0)
                    {
                        result.ExitCode = static_cast<UInt32>(exitCode);
                        result.HasExitCode = true;
                    }
                }
            }

            if (info.hProcess != nullptr)
            {
                ::CloseHandle(info.hProcess);
            }
            return result;
        }

        /// <summary>用默认浏览器打开网址。</summary>
        /// <param name="url">网址。</param>
        /// <returns>执行结果。</returns>
        [[nodiscard]] static ShellExecuteResult OpenUrl(const String& url)
        {
            return Execute(url);
        }

        /// <summary>在资源管理器中定位文件 / 打开文件夹。</summary>
        /// <param name="path">文件或目录路径。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool ShowInExplorer(const String& path)
        {
            if (path.IsEmpty())
            {
                return false;
            }
            const String arguments = "/select,\"" + path + "\"";
            return Execute("explorer.exe", arguments).Started;
        }

        /// <summary>把文件或目录移入回收站（可撤销，不是永久删除）。</summary>
        /// <param name="path">文件或目录的完整路径。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool SendToRecycleBin(const String& path)
        {
            if (path.IsEmpty())
            {
                return false;
            }

            // SHFileOperationW 要求 pFrom 是 double-null 结尾的列表
            std::wstring from = Internal::Widen(path);
            from.push_back(L'\0');
            from.push_back(L'\0');

            SHFILEOPSTRUCTW operation{};
            operation.wFunc = FO_DELETE;
            operation.pFrom = from.c_str();
            operation.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
            return ::SHFileOperationW(&operation) == 0 && operation.fAnyOperationsAborted == 0;
        }

        /// <summary>清空回收站。</summary>
        /// <param name="showProgress">是否显示进度界面。</param>
        /// <param name="showConfirmation">是否要求确认。</param>
        /// <param name="playSound">是否播放提示音。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool EmptyRecycleBin(bool showProgress = false,
                                                   bool showConfirmation = false,
                                                   bool playSound = false)
        {
            UINT flags = 0;
            if (!showProgress)
            {
                flags |= SHERB_NOPROGRESSUI;
            }
            if (!showConfirmation)
            {
                flags |= SHERB_NOCONFIRMATION;
            }
            if (!playSound)
            {
                flags |= SHERB_NOSOUND;
            }
            return ::SHEmptyRecycleBinW(nullptr, nullptr, flags) == S_OK;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
