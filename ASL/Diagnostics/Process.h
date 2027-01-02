#pragma once

// ============================================================================
//  ASL/Diagnostics/Process.h
//  进程信息与启动（对应 System.Diagnostics.Process）
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  * 当前进程：Id / 名称 / 可执行文件路径 / 工作集 / 私有内存 / 峰值工作集 /
//    内核+用户态 CPU 时间 / 启动时间 / 线程数；
//  * 启动子进程：FileName + Arguments + WorkingDirectory，可等待退出、取退出码；
//  * **标准输入/输出/错误重定向**（RedirectStandardOutput / Error / Input）：
//    每个被重定向的流都有一条管道 + 一个持续抽干的读取线程——不能等子进程退出后
//    才读，否则子进程写满 64KB 管道缓冲就会阻塞、双方死锁。
//    StandardOutput() / StandardError() 等读取线程结束再返回全部内容，
//    WriteStandardInput() 写入子进程的 stdin。
//
//  平台实现
//  --------------------------------------------------------------------------
//    Windows : GetProcessMemoryInfo (psapi) / GetProcessTimes / CreateProcessW +
//              CreatePipe + STARTF_USESTDHANDLES
//    POSIX   : /proc/<pid>/stat、/proc/<pid>/statm、fork + execv + pipe/dup2
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Runtime/Environment.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Time/DateTime.h"
#include "../Time/TimeSpan.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
    #include <psapi.h>
    #include <tlhelp32.h>
#else
    #include <cerrno>
    #include <csignal>
    #include <sys/types.h>
    #include <sys/wait.h>
    #include <unistd.h>
#endif

namespace ASL::Diagnostics
{
    // ========================================================================
    //  ProcessStartInfo
    // ========================================================================
    /// <summary>类型 <c>ProcessStartInfo</c>：职责与用法见下列公开成员。</summary>
    class ProcessStartInfo
    {
    public:
        String FileName;            ///< 可执行文件（含路径，或 PATH 中可找到的名字）
        String Arguments;           ///< 命令行参数（原样拼接，调用方负责引号）
        String WorkingDirectory;    ///< 子进程工作目录（空 = 继承当前目录）
        bool CreateNoWindow;        ///< Windows: 不创建控制台窗口
        bool UseShellExecute;       ///< Windows: 交给 ShellExecute（POSIX 忽略）
        bool InheritHandles;        ///< 子进程继承可继承句柄（匿名管道需要打开）
        bool RedirectStandardOutput;   ///< 把子进程 stdout 接管到管道
        bool RedirectStandardError;    ///< 把子进程 stderr 接管到管道
        bool RedirectStandardInput;    ///< 给子进程 stdin 接一条管道

        /// <summary>提供 <c>ProcessStartInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ProcessStartInfo()
            : CreateNoWindow(true)
            , UseShellExecute(false)
            , InheritHandles(false)
            , RedirectStandardOutput(false)
            , RedirectStandardError(false)
            , RedirectStandardInput(false)
        {}

        /// <summary>提供 <c>ProcessStartInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fileName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ProcessStartInfo(String fileName)
            : FileName(std::move(fileName))
            , CreateNoWindow(true)
            , UseShellExecute(false)
            , InheritHandles(false)
            , RedirectStandardOutput(false)
            , RedirectStandardError(false)
            , RedirectStandardInput(false)
        {}
    };


    namespace Implementation
    {
#if defined(_WIN32)
        /// <summary>别名 <c>ProcessPipeHandle</c>：等价于声明中的目标类型。</summary>
        using ProcessPipeHandle = HANDLE;

        /// <summary>执行 <c>CloseProcessPipe</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="handle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void CloseProcessPipe(ProcessPipeHandle handle) noexcept
        {
            if (handle != nullptr)
            {
                ::CloseHandle(handle);
            }
        }
#else
        /// <summary>别名 <c>ProcessPipeHandle</c>：等价于声明中的目标类型。</summary>
        using ProcessPipeHandle = int;

        /// <summary>执行 <c>CloseProcessPipe</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="handle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void CloseProcessPipe(ProcessPipeHandle handle) noexcept
        {
            if (handle >= 0)
            {
                ::close(handle);
            }
        }
#endif

        /// <summary>
        /// 把管道里的数据一直抽到 EOF，追加进 sink。
        ///
        /// 必须是"边跑边读"：子进程写满管道缓冲（Windows 默认 64KB）就会阻塞在
        /// write 上，如果父进程等它退出之后才开始读，双方一起卡死。
        /// </summary>
        inline void PumpProcessPipe(ProcessPipeHandle handle, Collections::List<Byte>& sink,
                                    std::mutex& mutex, bool& finished) noexcept
        {
            Byte buffer[4096];
            while (true)
            {
                long long read = 0;
#if defined(_WIN32)
                DWORD transferred = 0;
                if (::ReadFile(handle, buffer, static_cast<DWORD>(sizeof(buffer)), &transferred, nullptr) == 0)
                {
                    break;
                }
                read = static_cast<long long>(transferred);
#else
                read = static_cast<long long>(::read(handle, buffer, sizeof(buffer)));
                if (read < 0)
                {
                    break;
                }
#endif
                if (read == 0)
                {
                    break;
                }
                {
                    std::lock_guard<std::mutex> guard(mutex);
                    sink.AddRange(buffer, static_cast<SizeType>(read));
                }
            }

            {
                std::lock_guard<std::mutex> guard(mutex);
                finished = true;
            }
            CloseProcessPipe(handle);
        }

        /// <summary>
        /// 重定向的共享状态。
        ///
        /// 读取线程持有一份 SharedPointer，所以 Process 先析构也不会把状态拆掉——
        /// 线程跑完自然释放。析构里**只 detach 不 join**：子进程要是长期不退出，
        /// join 会把调用方（可能是 Process 的析构）直接挂死。
        /// </summary>
        class ProcessRedirectState
        {
        public:
            /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
            std::mutex mutex;
            /// <summary>保存 <c>output</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> output;
            /// <summary>保存 <c>error</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> error;
            /// <summary>保存 <c>outputThread</c> 的状态；类型与取值范围见声明。</summary>
            std::thread outputThread;
            /// <summary>保存 <c>errorThread</c> 的状态；类型与取值范围见声明。</summary>
            std::thread errorThread;
            /// <summary>保存 <c>outputFinished</c> 的状态；类型与取值范围见声明。</summary>
            bool outputFinished = false;
            /// <summary>保存 <c>errorFinished</c> 的状态；类型与取值范围见声明。</summary>
            bool errorFinished = false;
#if defined(_WIN32)
            /// <summary>字段 <c>inputWrite</c>：保存所属类型的状态。</summary>
            ProcessPipeHandle inputWrite = nullptr;
#else
            /// <summary>字段 <c>inputWrite</c>：保存所属类型的状态。</summary>
            ProcessPipeHandle inputWrite = -1;
#endif

            /// <summary>提供 <c>~ProcessRedirectState</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ~ProcessRedirectState()
            {
                Detach();
                CloseProcessPipe(inputWrite);
            }

            /// <summary>提供 <c>Detach</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Detach() noexcept
            {
                if (outputThread.joinable())
                {
                    outputThread.detach();
                }
                if (errorThread.joinable())
                {
                    errorThread.detach();
                }
            }

            /// <summary>提供 <c>JoinOutput</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void JoinOutput() noexcept
            {
                if (outputThread.joinable())
                {
                    outputThread.join();
                }
            }

            /// <summary>提供 <c>JoinError</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void JoinError() noexcept
            {
                if (errorThread.joinable())
                {
                    errorThread.join();
                }
            }
        };
    }  // namespace Implementation

    // ========================================================================
    //  Process
    // ========================================================================
    /// <summary>类型 <c>Process</c>：职责与用法见下列公开成员。</summary>
    class Process
    {
    private:
        /// <summary>保存 <c>processId</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 processId;
        /// <summary>Windows: HANDLE；POSIX: 未使用。IntPtr 已是指针，空值统一用 nullptr 表示。</summary>
        IntPtr nativeHandle;
        /// <summary>保存 <c>ownsHandle</c> 的状态；类型与取值范围见声明。</summary>
        bool ownsHandle;
        /// <summary>保存 <c>exitStateKnown</c> 的状态；类型与取值范围见声明。</summary>
        bool exitStateKnown;
        /// <summary>保存 <c>cachedExitCode</c> 的状态；类型与取值范围见声明。</summary>
        int cachedExitCode;
        /// <summary>保存 <c>redirect</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<Implementation::ProcessRedirectState> redirect;

#if defined(_WIN32)
        HANDLE CachedHandle() const noexcept
        {
            /// IntPtr 已是指针类型，空值判定改用 nullptr。
            if (nativeHandle == nullptr)
            {
                return ::GetCurrentProcess();
            }
            return reinterpret_cast<HANDLE>(nativeHandle);
        }
#endif

    public:
        /// <summary>提供 <c>Process</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Process() noexcept
            : processId(0)
            , nativeHandle(nullptr)
            , ownsHandle(false)
            , exitStateKnown(false)
            , cachedExitCode(0)
        {}

        /// <summary>包装一个已存在的 pid（不接管其生命周期）</summary>
        /// <param name="id">外部标识符，用于在堆或表中稳定定位元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Process(UInt32 id) noexcept
            : processId(id)
            , nativeHandle(nullptr)
            , ownsHandle(false)
            , exitStateKnown(false)
            , cachedExitCode(0)
        {}

        /// <summary>提供 <c>~Process</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Process()
        {
            CloseHandleIfOwned();
        }

        /// <summary>构造 <c>Process</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Process&amp;</c>。</param>
        Process(const Process&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Process& operator=(const Process&) = delete;

        /// <summary>提供 <c>Process</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Process(Process&& other) noexcept
            : processId(other.processId)
            , nativeHandle(other.nativeHandle)
            , ownsHandle(other.ownsHandle)
            , exitStateKnown(other.exitStateKnown)
            , cachedExitCode(other.cachedExitCode)
            , redirect(std::move(other.redirect))
        {
            other.nativeHandle = nullptr;
            other.ownsHandle = false;
            other.processId = 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Process& operator=(Process&& other) noexcept
        {
            if (this != &other)
            {
                CloseHandleIfOwned();
                processId = other.processId;
                nativeHandle = other.nativeHandle;
                ownsHandle = other.ownsHandle;
                exitStateKnown = other.exitStateKnown;
                cachedExitCode = other.cachedExitCode;
                redirect = std::move(other.redirect);
                other.nativeHandle = nullptr;
                other.ownsHandle = false;
                other.processId = 0;
            }
            return *this;
        }

        /// <summary>执行 <c>CloseHandleIfOwned</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CloseHandleIfOwned() noexcept
        {
#if defined(_WIN32)
            if (ownsHandle && nativeHandle != nullptr)
            {
                ::CloseHandle(reinterpret_cast<HANDLE>(nativeHandle));
            }
#else
            // POSIX：子进程由 WaitForExit 负责回收，没有需要关闭的句柄
#endif
            nativeHandle = nullptr;
            ownsHandle = false;
        }

        // --------------------------------------------------------------------
        // 创建
        // --------------------------------------------------------------------
        /// <summary>获取 <c>GetCurrentProcess</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static Process GetCurrentProcess()
        {
            Process process;
            process.processId = Runtime::Environment::ProcessId();
#if defined(_WIN32)
            process.nativeHandle = reinterpret_cast<IntPtr>(::GetCurrentProcess());
            process.ownsHandle = false;   // 伪句柄不需要关闭
#endif
            return process;
        }

        /// <summary>启动子进程；失败时返回的 Process 的 Id() == 0</summary>
        /// <param name="info">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static Process Start(const ProcessStartInfo& info)
        {
            Process process;
            if (info.FileName.IsEmpty())
            {
                return process;
            }
#if defined(_WIN32)
            String commandLine = info.FileName;
            if (!info.Arguments.IsEmpty())
            {
                commandLine = commandLine + String(" ") + info.Arguments;
            }

            STARTUPINFOW startup{};
            startup.cb = sizeof(startup);
            PROCESS_INFORMATION created{};

            std::wstring wideCommand;
            {
                std::string utf8 = commandLine.ToStdString();
                int length = ::MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(),
                                                   static_cast<int>(utf8.size()), nullptr, 0);
                wideCommand.resize(static_cast<SizeType>(length));
                if (length > 0)
                {
                    ::MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()),
                                          wideCommand.data(), length);
                }
            }
            std::wstring wideDirectory;
            if (!info.WorkingDirectory.IsEmpty())
            {
                std::string utf8 = info.WorkingDirectory.ToStdString();
                int length = ::MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(),
                                                   static_cast<int>(utf8.size()), nullptr, 0);
                wideDirectory.resize(static_cast<SizeType>(length));
                if (length > 0)
                {
                    ::MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()),
                                          wideDirectory.data(), length);
                }
            }

            // ---- 需要重定向时先建匿名管道 ----
            SECURITY_ATTRIBUTES attributes{};
            attributes.nLength = sizeof(attributes);
            attributes.bInheritHandle = 1;

            HANDLE stdoutRead = nullptr;
            HANDLE stdoutWrite = nullptr;
            HANDLE stderrRead = nullptr;
            HANDLE stderrWrite = nullptr;
            HANDLE stdinRead = nullptr;
            HANDLE stdinWrite = nullptr;

            const bool redirectOutput = info.RedirectStandardOutput;
            const bool redirectError = info.RedirectStandardError;
            const bool redirectInput = info.RedirectStandardInput;
            const bool anyRedirect = redirectOutput || redirectError || redirectInput;

            if (redirectOutput &&
                ::CreatePipe(&stdoutRead, &stdoutWrite, &attributes, 0) == 0)
            {
                return process;
            }
            if (redirectError &&
                ::CreatePipe(&stderrRead, &stderrWrite, &attributes, 0) == 0)
            {
                Implementation::CloseProcessPipe(stdoutRead);
                Implementation::CloseProcessPipe(stdoutWrite);
                return process;
            }
            if (redirectInput &&
                ::CreatePipe(&stdinRead, &stdinWrite, &attributes, 0) == 0)
            {
                Implementation::CloseProcessPipe(stdoutRead);
                Implementation::CloseProcessPipe(stdoutWrite);
                Implementation::CloseProcessPipe(stderrRead);
                Implementation::CloseProcessPipe(stderrWrite);
                return process;
            }

            // 父进程这一端不参与继承
            if (redirectOutput)
            {
                ::SetHandleInformation(stdoutRead, HANDLE_FLAG_INHERIT, 0);
            }
            if (redirectError)
            {
                ::SetHandleInformation(stderrRead, HANDLE_FLAG_INHERIT, 0);
            }
            if (redirectInput)
            {
                ::SetHandleInformation(stdinWrite, HANDLE_FLAG_INHERIT, 0);
            }

            if (anyRedirect)
            {
                startup.dwFlags |= STARTF_USESTDHANDLES;
                startup.hStdOutput = redirectOutput ? stdoutWrite : ::GetStdHandle(STD_OUTPUT_HANDLE);
                startup.hStdError = redirectError ? stderrWrite : ::GetStdHandle(STD_ERROR_HANDLE);
                startup.hStdInput = redirectInput ? stdinRead : ::GetStdHandle(STD_INPUT_HANDLE);
            }

            DWORD flags = info.CreateNoWindow ? CREATE_NO_WINDOW : 0;
            BOOL ok = ::CreateProcessW(nullptr, wideCommand.data(), nullptr, nullptr,
                                       (anyRedirect || info.InheritHandles) ? 1 : 0,
                                       flags, nullptr,
                                       wideDirectory.empty() ? nullptr : wideDirectory.c_str(),
                                       &startup, &created);
            if (ok == 0)
            {
                Implementation::CloseProcessPipe(stdoutRead);
                Implementation::CloseProcessPipe(stdoutWrite);
                Implementation::CloseProcessPipe(stderrRead);
                Implementation::CloseProcessPipe(stderrWrite);
                Implementation::CloseProcessPipe(stdinRead);
                Implementation::CloseProcessPipe(stdinWrite);
                return process;
            }
            ::CloseHandle(created.hThread);
            process.processId = static_cast<UInt32>(created.dwProcessId);
            process.nativeHandle = reinterpret_cast<IntPtr>(created.hProcess);
            process.ownsHandle = true;

            // ---- 父进程关掉子进程那一端，并给读端各起一个抽干线程 ----
            Implementation::CloseProcessPipe(stdoutWrite);
            Implementation::CloseProcessPipe(stderrWrite);
            Implementation::CloseProcessPipe(stdinRead);

            if (anyRedirect)
            {
                Memory::SharedPointer<Implementation::ProcessRedirectState> state =
                    Memory::MakeShared<Implementation::ProcessRedirectState>();
                if (redirectInput)
                {
                    state->inputWrite = stdinWrite;
                }
                if (redirectOutput)
                {
                    state->outputThread = std::thread([state, stdoutRead]() {
                        Implementation::PumpProcessPipe(stdoutRead, state->output,
                                                        state->mutex, state->outputFinished);
                    });
                }
                if (redirectError)
                {
                    state->errorThread = std::thread([state, stderrRead]() {
                        Implementation::PumpProcessPipe(stderrRead, state->error,
                                                        state->mutex, state->errorFinished);
                    });
                }
                process.redirect = std::move(state);
            }
            return process;
#else
            std::string program = info.FileName.ToStdString();
            // 参数按空格切分：不支持带引号的复杂命令行（POSIX 下请用 /bin/sh -c）
            std::vector<std::string> arguments;
            arguments.push_back(program);
            if (!info.Arguments.IsEmpty())
            {
                std::string rest = info.Arguments.ToStdString();
                std::string current;
                for (char character : rest)
                {
                    if (character == ' ')
                    {
                        if (!current.empty())
                        {
                            arguments.push_back(current);
                            current.clear();
                        }
                    }
                    else
                    {
                        current.push_back(character);
                    }
                }
                if (!current.empty())
                {
                    arguments.push_back(current);
                }
            }

            // ---- 需要重定向时先建管道 ----
            int stdoutPipe[2] = {-1, -1};
            int stderrPipe[2] = {-1, -1};
            int stdinPipe[2] = {-1, -1};

            if (info.RedirectStandardOutput && ::pipe(stdoutPipe) != 0)
            {
                return process;
            }
            if (info.RedirectStandardError && ::pipe(stderrPipe) != 0)
            {
                Implementation::CloseProcessPipe(stdoutPipe[0]);
                Implementation::CloseProcessPipe(stdoutPipe[1]);
                return process;
            }
            if (info.RedirectStandardInput && ::pipe(stdinPipe) != 0)
            {
                Implementation::CloseProcessPipe(stdoutPipe[0]);
                Implementation::CloseProcessPipe(stdoutPipe[1]);
                Implementation::CloseProcessPipe(stderrPipe[0]);
                Implementation::CloseProcessPipe(stderrPipe[1]);
                return process;
            }

            pid_t child = ::fork();
            if (child == 0)
            {
                if (!info.WorkingDirectory.IsEmpty())
                {
                    (void)::chdir(info.WorkingDirectory.CStr());
                }
                if (stdoutPipe[1] >= 0)
                {
                    (void)::dup2(stdoutPipe[1], STDOUT_FILENO);
                    ::close(stdoutPipe[1]);
                }
                if (stderrPipe[1] >= 0)
                {
                    (void)::dup2(stderrPipe[1], STDERR_FILENO);
                    ::close(stderrPipe[1]);
                }
                if (stdinPipe[0] >= 0)
                {
                    (void)::dup2(stdinPipe[0], STDIN_FILENO);
                    ::close(stdinPipe[0]);
                }
                std::vector<char*> argv;
                for (std::string& item : arguments)
                {
                    argv.push_back(item.data());
                }
                argv.push_back(nullptr);
                ::execv(program.c_str(), argv.data());
                ::_exit(127);
            }
            if (child < 0)
            {
                Implementation::CloseProcessPipe(stdoutPipe[0]);
                Implementation::CloseProcessPipe(stdoutPipe[1]);
                Implementation::CloseProcessPipe(stderrPipe[0]);
                Implementation::CloseProcessPipe(stderrPipe[1]);
                Implementation::CloseProcessPipe(stdinPipe[0]);
                Implementation::CloseProcessPipe(stdinPipe[1]);
                return process;
            }
            process.processId = static_cast<UInt32>(child);

            // 父进程关掉子进程那一端
            Implementation::CloseProcessPipe(stdoutPipe[1]);
            Implementation::CloseProcessPipe(stderrPipe[1]);
            Implementation::CloseProcessPipe(stdinPipe[0]);

            if (info.RedirectStandardOutput || info.RedirectStandardError || info.RedirectStandardInput)
            {
                Memory::SharedPointer<Implementation::ProcessRedirectState> state =
                    Memory::MakeShared<Implementation::ProcessRedirectState>();
                if (info.RedirectStandardInput)
                {
                    state->inputWrite = stdinPipe[1];
                }
                if (info.RedirectStandardOutput)
                {
                    const int source = stdoutPipe[0];
                    state->outputThread = std::thread([state, source]() {
                        Implementation::PumpProcessPipe(source, state->output,
                                                        state->mutex, state->outputFinished);
                    });
                }
                if (info.RedirectStandardError)
                {
                    const int source = stderrPipe[0];
                    state->errorThread = std::thread([state, source]() {
                        Implementation::PumpProcessPipe(source, state->error,
                                                        state->mutex, state->errorFinished);
                    });
                }
                process.redirect = std::move(state);
            }
            return process;
#endif
        }

        // --------------------------------------------------------------------
        // 基本信息
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Id</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Id() const noexcept
        {
            return processId;
        }

        /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return processId != 0;
        }

        /// <summary>可执行文件全路径</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String MainModulePath() const
        {
            if (processId == 0)
            {
                return String();
            }
#if defined(_WIN32)
            wchar_t buffer[MAX_PATH];
            DWORD size = static_cast<DWORD>(MAX_PATH);
            if (processId == ::GetCurrentProcessId())
            {
                DWORD length = ::GetModuleFileNameW(nullptr, buffer, size);
                if (length == 0)
                {
                    return String();
                }
                return WideToUtf8(buffer, length);
            }
            HANDLE handle = ::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, 0, processId);
            if (handle == nullptr)
            {
                return String();
            }
            DWORD length = size;
            BOOL ok = ::QueryFullProcessImageNameW(handle, 0, buffer, &length);
            ::CloseHandle(handle);
            if (ok == 0)
            {
                return String();
            }
            return WideToUtf8(buffer, length);
#else
            char path[4096];
            char link[64];
            std::snprintf(link, sizeof(link), "/proc/%u/exe", processId);
            ssize_t length = ::readlink(link, path, sizeof(path) - 1);
            if (length <= 0)
            {
                return String();
            }
            path[length] = '\0';
            return String(path);
#endif
        }

        /// <summary>只取文件名部分（不含目录与扩展名后的内容）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String ProcessName() const
        {
            String path = MainModulePath();
            if (path.IsEmpty())
            {
                return String();
            }
            SizeType start = 0;
            for (SizeType i = 0; i < path.Length(); ++i)
            {
                if (path[i] == '\\' || path[i] == '/')
                {
                    start = i + 1;
                }
            }
            String name = path.SubString(start);
            if (name.EndsWith(String(".exe")))
            {
                name = name.SubString(0, name.Length() - 4);
            }
            return name;
        }

        // --------------------------------------------------------------------
        // 内存与 CPU
        // --------------------------------------------------------------------
        /// <summary>提供 <c>WorkingSet64</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 WorkingSet64() const
        {
#if defined(_WIN32)
            PROCESS_MEMORY_COUNTERS counters{};
            if (::GetProcessMemoryInfo(CachedHandle(), &counters, sizeof(counters)) == 0)
            {
                return 0;
            }
            return static_cast<Int64>(counters.WorkingSetSize);
#else
            Int64 resident = 0;
            if (!ReadStatm(processId, resident, nullptr))
            {
                return 0;
            }
            return resident;
#endif
        }

        /// <summary>提供 <c>PrivateMemorySize64</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 PrivateMemorySize64() const
        {
#if defined(_WIN32)
            PROCESS_MEMORY_COUNTERS_EX counters{};
            if (::GetProcessMemoryInfo(CachedHandle(),
                                       reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                                       sizeof(counters)) == 0)
            {
                return 0;
            }
            return static_cast<Int64>(counters.PrivateUsage);
#else
            Int64 resident = 0;
            if (!ReadStatm(processId, resident, nullptr))
            {
                return 0;
            }
            return resident;
#endif
        }

        /// <summary>提供 <c>PeakWorkingSet64</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 PeakWorkingSet64() const
        {
#if defined(_WIN32)
            PROCESS_MEMORY_COUNTERS counters{};
            if (::GetProcessMemoryInfo(CachedHandle(), &counters, sizeof(counters)) == 0)
            {
                return 0;
            }
            return static_cast<Int64>(counters.PeakWorkingSetSize);
#else
            return WorkingSet64();
#endif
        }

        /// <summary>用户态 + 内核态 CPU 时间</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Time::TimeSpan TotalProcessorTime() const
        {
#if defined(_WIN32)
            FILETIME creation{}, exit{}, kernel{}, user{};
            if (::GetProcessTimes(CachedHandle(), &creation, &exit, &kernel, &user) == 0)
            {
                return Time::TimeSpan::Zero();
            }
            auto toTicks = [](const FILETIME& time) -> Int64
            {
                ULARGE_INTEGER value;
                value.LowPart = time.dwLowDateTime;
                value.HighPart = time.dwHighDateTime;
                return static_cast<Int64>(value.QuadPart);   // 100ns，与 TimeSpan tick 相同
            };
            return Time::TimeSpan::FromTicks(toTicks(kernel) + toTicks(user));
#else
            Int64 userTicks = 0;
            Int64 systemTicks = 0;
            if (!ReadStatFields(processId, userTicks, systemTicks, nullptr))
            {
                return Time::TimeSpan::Zero();
            }
            // /proc/<pid>/stat 的 utime/stime 单位是 clock tick（通常 100Hz）
            constexpr Int64 ticksPerSecond = 100;
            return Time::TimeSpan::FromTicks((userTicks + systemTicks) *
                                             Time::TimeSpan::TicksPerSecond / ticksPerSecond);
#endif
        }

        /// <summary>进程启动时间（本地时间）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Time::DateTime StartTime() const
        {
#if defined(_WIN32)
            FILETIME creation{}, exit{}, kernel{}, user{};
            if (::GetProcessTimes(CachedHandle(), &creation, &exit, &kernel, &user) == 0)
            {
                return Time::DateTime();
            }
            ULARGE_INTEGER value;
            value.LowPart = creation.dwLowDateTime;
            value.HighPart = creation.dwHighDateTime;
            // FILETIME 起点是 1601-01-01，DateTime 起点是 0001-01-01
            constexpr Int64 epochDifference = 504911232000000000ll;
            return Time::DateTime::FromTicks(static_cast<Int64>(value.QuadPart) + epochDifference);
#else
            return Time::DateTime::UnixEpoch();
#endif
        }

        /// <summary>提供 <c>ThreadCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 ThreadCount() const
        {
#if defined(_WIN32)
            HANDLE snapshot = ::CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
            if (snapshot == INVALID_HANDLE_VALUE)
            {
                return 0;
            }
            THREADENTRY32 entry{};
            entry.dwSize = sizeof(entry);
            UInt32 count = 0;
            if (::Thread32First(snapshot, &entry) != 0)
            {
                do
                {
                    if (entry.th32OwnerProcessID == processId)
                    {
                        ++count;
                    }
                } while (::Thread32Next(snapshot, &entry) != 0);
            }
            ::CloseHandle(snapshot);
            return count;
#else
            return 0;
#endif
        }

        // --------------------------------------------------------------------
        // 退出
        // --------------------------------------------------------------------
        /// <summary>判断当前对象是否具有 <c>HasExited</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasExited()
        {
            if (processId == 0)
            {
                return true;
            }
#if defined(_WIN32)
            DWORD code = 0;
            if (::GetExitCodeProcess(CachedHandle(), &code) == 0)
            {
                return true;
            }
            if (code != STILL_ACTIVE)
            {
                exitStateKnown = true;
                cachedExitCode = static_cast<int>(code);
                return true;
            }
            return false;
#else
            if (exitStateKnown)
            {
                return true;
            }
            int status = 0;
            pid_t result = ::waitpid(static_cast<pid_t>(processId), &status, WNOHANG);
            if (result == 0)
            {
                return false;
            }
            if (result < 0)
            {
                return true;
            }
            exitStateKnown = true;
            cachedExitCode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
            return true;
#endif
        }

        /// <summary>提供 <c>ExitCode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] int ExitCode()
        {
            if (!HasExited())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Process has not exited");
            }
            return cachedExitCode;
        }

        /// <summary>等待退出；毫秒数 &lt; 0 表示无限等待</summary>
        // --------------------------------------------------------------------
        //  重定向
        // --------------------------------------------------------------------

        /// <summary>是否有被接管的标准输出</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool HasRedirectedOutput() const noexcept
        {
            return redirect && redirect->outputThread.joinable();
        }

        /// <summary>判断当前对象是否具有 <c>HasRedirectedError</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasRedirectedError() const noexcept
        {
            return redirect && redirect->errorThread.joinable();
        }

        /// <summary>
        /// 子进程 stdout 的全部内容（UTF-8）。
        ///
        /// 会等抽干线程结束——也就是等到子进程关闭 stdout（通常是退出）为止。
        /// 想避免等待就先 WaitForExit()。
        /// </summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String StandardOutput() const
        {
            if (!redirect)
            {
                return String();
            }
            redirect->JoinOutput();
            std::lock_guard<std::mutex> guard(redirect->mutex);
            if (redirect->output.Count() == 0)
            {
                return String();
            }
            return String(reinterpret_cast<const char*>(redirect->output.Data()), redirect->output.Count());
        }

        /// <summary>提供 <c>StandardError</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String StandardError() const
        {
            if (!redirect)
            {
                return String();
            }
            redirect->JoinError();
            std::lock_guard<std::mutex> guard(redirect->mutex);
            if (redirect->error.Count() == 0)
            {
                return String();
            }
            return String(reinterpret_cast<const char*>(redirect->error.Data()), redirect->error.Count());
        }

        /// <summary>往子进程的 stdin 写一段字节；没有重定向 stdin 或写入失败返回 false</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool WriteStandardInput(const Byte* data, SizeType count)
        {
            if (!redirect || redirect->inputWrite == Implementation::ProcessPipeHandle(
#if defined(_WIN32)
                    nullptr
#else
                    -1
#endif
                ))
            {
                return false;
            }
            if (data == nullptr || count == 0)
            {
                return true;
            }
#if defined(_WIN32)
            SizeType written = 0;
            while (written < count)
            {
                DWORD chunk = 0;
                if (::WriteFile(redirect->inputWrite, data + written,
                                static_cast<DWORD>(count - written), &chunk, nullptr) == 0)
                {
                    return false;
                }
                if (chunk == 0)
                {
                    return false;
                }
                written += static_cast<SizeType>(chunk);
            }
            return true;
#else
            SizeType written = 0;
            while (written < count)
            {
                const ssize_t chunk = ::write(redirect->inputWrite, data + written, count - written);
                if (chunk <= 0)
                {
                    return false;
                }
                written += static_cast<SizeType>(chunk);
            }
            return true;
#endif
        }

        /// <summary>执行 <c>WriteStandardInput</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool WriteStandardInput(const String& text)
        {
            return WriteStandardInput(reinterpret_cast<const Byte*>(text.CStr()), text.Length());
        }

        /// <summary>关掉子进程的 stdin（子进程读到 EOF 才会结束）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CloseStandardInput()
        {
            if (!redirect)
            {
                return;
            }
            Implementation::CloseProcessPipe(redirect->inputWrite);
#if defined(_WIN32)
            redirect->inputWrite = nullptr;
#else
            redirect->inputWrite = -1;
#endif
        }

        /// <summary>一次性跑完一个命令并取回全部输出（不经过 Shell）</summary>
        struct CapturedResult
        {
            /// <summary>保存 <c>exitCode</c> 的状态；类型与取值范围见声明。</summary>
            int exitCode = 0;
            /// <summary>保存 <c>output</c> 的状态；类型与取值范围见声明。</summary>
            String output;
            /// <summary>保存 <c>error</c> 的状态；类型与取值范围见声明。</summary>
            String error;
            /// <summary>保存 <c>started</c> 的状态；类型与取值范围见声明。</summary>
            bool started = false;
        };

        /// <summary>提供 <c>Run</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="info">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static CapturedResult Run(const ProcessStartInfo& info)
        {
            CapturedResult result;
            ProcessStartInfo settings = info;
            settings.RedirectStandardOutput = true;
            settings.RedirectStandardError = true;

            Process process = Start(settings);
            if (!process.IsValid())
            {
                return result;
            }
            result.started = true;
            process.WaitForExit();
            result.exitCode = process.ExitCode();
            result.output = process.StandardOutput();
            result.error = process.StandardError();
            return result;
        }

        /// <summary>提供 <c>WaitForExit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool WaitForExit(int milliseconds = -1)
        {
            if (processId == 0)
            {
                return false;
            }
            if (HasExited())
            {
                return true;
            }
#if defined(_WIN32)
            DWORD timeout = milliseconds < 0 ? INFINITE : static_cast<DWORD>(milliseconds);
            DWORD result = ::WaitForSingleObject(CachedHandle(), timeout);
            if (result == WAIT_OBJECT_0)
            {
                (void)HasExited();
                return true;
            }
            return false;
#else
            int status = 0;
            if (milliseconds < 0)
            {
                pid_t result = ::waitpid(static_cast<pid_t>(processId), &status, 0);
                if (result < 0)
                {
                    return false;
                }
            }
            else
            {
                // 轮询等待：POSIX 没有"带超时的 waitpid"
                int elapsed = 0;
                while (elapsed < milliseconds)
                {
                    pid_t result = ::waitpid(static_cast<pid_t>(processId), &status, WNOHANG);
                    if (result != 0)
                    {
                        break;
                    }
                    ::usleep(1000);
                    ++elapsed;
                }
                if (elapsed >= milliseconds)
                {
                    return HasExited();
                }
            }
            exitStateKnown = true;
            cachedExitCode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
            return true;
#endif
        }

        /// <summary>强制结束</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Kill()
        {
#if defined(_WIN32)
            return ::TerminateProcess(CachedHandle(), 1) != 0;
#else
            return ::kill(static_cast<pid_t>(processId), SIGKILL) == 0;
#endif
        }

    private:
        // --------------------------------------------------------------------
        //  POSIX 辅助：读 /proc/<pid>/statm 的常驻页数（字节）
        // --------------------------------------------------------------------
#if !defined(_WIN32)
        static bool ReadStatm(UInt32 id, Int64& residentBytes, Int64* virtualBytes)
        {
            char path[64];
            std::snprintf(path, sizeof(path), "/proc/%u/statm", id);
            std::FILE* file = std::fopen(path, "r");
            if (file == nullptr)
            {
                return false;
            }
            long size = 0;
            long resident = 0;
            int read = std::fscanf(file, "%ld %ld", &size, &resident);
            std::fclose(file);
            if (read < 2)
            {
                return false;
            }
            long pageSize = ::sysconf(_SC_PAGESIZE);
            residentBytes = static_cast<Int64>(resident) * pageSize;
            if (virtualBytes != nullptr)
            {
                *virtualBytes = static_cast<Int64>(size) * pageSize;
            }
            return true;
        }

        /// <summary>执行 <c>ReadStatFields</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="id">外部标识符，用于在堆或表中稳定定位元素。</param>
        /// <param name="userTicks">其类型与用途由方法签名决定。</param>
        /// <param name="systemTicks">其类型与用途由方法签名决定。</param>
        /// <param name="startTicks">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool ReadStatFields(UInt32 id, Int64& userTicks, Int64& systemTicks, Int64* startTicks)
        {
            char path[64];
            std::snprintf(path, sizeof(path), "/proc/%u/stat", id);
            std::FILE* file = std::fopen(path, "r");
            if (file == nullptr)
            {
                return false;
            }
            char buffer[1024];
            SizeType length = std::fread(buffer, 1, sizeof(buffer) - 1, file);
            std::fclose(file);
            buffer[length] = '\0';
            // 跳过 pid (comm) 部分，comm 里可能含空格
            const char* cursor = std::strrchr(buffer, ')');
            if (cursor == nullptr)
            {
                return false;
            }
            ++cursor;
            long values[20] = {};
            int count = std::sscanf(cursor,
                                    " %*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %ld %ld %*d %*d %*d %*d %ld",
                                    &values[0], &values[1], &values[2]);
            if (count < 2)
            {
                return false;
            }
            userTicks = values[0];
            systemTicks = values[1];
            if (startTicks != nullptr && count >= 3)
            {
                *startTicks = values[2];
            }
            return true;
        }
#endif

#if defined(_WIN32)
        static String WideToUtf8(const wchar_t* text, DWORD length)
        {
            if (length == 0)
            {
                return String();
            }
            int needed = ::WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(length),
                                               nullptr, 0, nullptr, nullptr);
            if (needed <= 0)
            {
                return String();
            }
            std::string buffer(static_cast<SizeType>(needed), '\0');
            ::WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(length),
                                  buffer.data(), needed, nullptr, nullptr);
            return String(buffer.c_str(), static_cast<SizeType>(needed));
        }
#endif
    };
}  // namespace ASL::Diagnostics
