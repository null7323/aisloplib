#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/KernelObjects.h
//  跨进程内核对象：命名事件 / 互斥体 / 信号量
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. Threading 模块里的 Mutex / Semaphore / Event 是"进程内"语义（基于
//     std::mutex / condition_variable），跨进程协作只能靠内核对象。
//     这里补的就是那一层：名字在系统命名空间里唯一，多个进程拿同一个名字
//     就拿到同一个对象。
//  2. 名字规则与 Win32 一致：
//        "Global\\Name"  会话 0 的全局命名空间（服务与多会话共享）
//        "Local\\Name"   当前会话（默认）
//        "Name"          等价于 Local\Name
//     反斜杠之外不允许出现 '\'，长度上限 128 个字符。
//  3. 创建和打开分开：
//        Create —— 不存在就建，存在就打开（并报告是否新建）
//        Open   —— 只打开，不存在返回无效对象
//     这样调用方不会在"两个进程同时启动"时误判。
//  4. 等待结果用 <c>WaitResult</c> 表达，超时与失败可区分；
//     互斥体的 <c>Abandoned</c>（持有者崩溃）也单独暴露。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../String.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Handles.h"
    #include "Internal/Api.h"

namespace ASL::OSLibrary::Windows
{
    // ========================================================================
    //  等待结果
    // ========================================================================

    /// <summary>内核对象等待结果。</summary>
    enum class WaitResult : UInt32
    {
        /// <summary>对象已触发。</summary>
        Signaled = 0,
        /// <summary>互斥体被上一个持有者遗弃（持有者线程/进程已退出）。</summary>
        Abandoned = 0x80,
        /// <summary>超时。</summary>
        Timeout = 0x102,
        /// <summary>等待失败（句柄无效等）。</summary>
        Failed = 0xFFFFFFFFu,
    };

    /// <summary>把等待结果转成稳定文本。</summary>
    /// <param name="result">等待结果。</param>
    /// <returns>例如 <c>"Signaled"</c>。</returns>
    [[nodiscard]] inline const char* ToString(WaitResult result) noexcept
    {
        switch (result)
        {
            case WaitResult::Signaled:  return "Signaled";
            case WaitResult::Abandoned: return "Abandoned";
            case WaitResult::Timeout:   return "Timeout";
            default:                    return "Failed";
        }
    }

    /// <summary>自动/手动重置事件。</summary>
    enum class EventResetMode : UInt32
    {
        /// <summary>等待被满足后自动复位（一对一唤醒）。</summary>
        AutoReset = 0,
        /// <summary>保持触发状态，直到显式 <c>Reset</c>（一对多唤醒）。</summary>
        ManualReset = 1,
    };

    namespace Internal
    {
        /// <summary>把等待返回值翻译成枚举。</summary>
        /// <param name="status">Win32 等待返回值。</param>
        /// <returns>对应枚举。</returns>
        [[nodiscard]] inline WaitResult TranslateWait(DWORD status) noexcept
        {
            if (status == WAIT_OBJECT_0)
            {
                return WaitResult::Signaled;
            }
            if (status == WAIT_ABANDONED)
            {
                return WaitResult::Abandoned;
            }
            if (status == WAIT_TIMEOUT)
            {
                return WaitResult::Timeout;
            }
            return WaitResult::Failed;
        }
    }  // namespace Internal

    // ========================================================================
    //  NamedEvent
    // ========================================================================

    /// <summary>命名事件对象（跨进程）。</summary>
    class NamedEvent final
    {
    public:
        /// <summary>构造空对象。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NamedEvent() = default;

        /// <summary>创建或打开命名事件。</summary>
        /// <param name="name">对象名；允许 <c>Global\\</c> / <c>Local\\</c> 前缀。</param>
        /// <param name="mode">复位方式。</param>
        /// <param name="initialState">初始是否触发。</param>
        /// <param name="createdNew">可选输出：是否新建。</param>
        /// <returns>事件对象；失败时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static NamedEvent Create(const String& name, EventResetMode mode,
                                               bool initialState = false,
                                               bool* createdNew = nullptr)
        {
            NamedEvent result;
            const std::wstring native = Internal::Widen(name);
            const bool manualReset = (mode == EventResetMode::ManualReset);
            ::SetLastError(0);
            const HANDLE handle = ::CreateEventW(nullptr,
                                                 manualReset ? 1 : 0,
                                                 initialState ? 1 : 0,
                                                 native.c_str());
            if (createdNew != nullptr)
            {
                *createdNew = (::GetLastError() != ERROR_ALREADY_EXISTS);
            }
            if (handle == nullptr)
            {
                return result;
            }
            result.handle_.Reset(reinterpret_cast<NativeHandle>(handle));
            result.name_ = name;
            return result;
        }

        /// <summary>打开已存在的命名事件。</summary>
        /// <param name="name">对象名。</param>
        /// <returns>事件对象；不存在时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static NamedEvent Open(const String& name)
        {
            NamedEvent result;
            const std::wstring native = Internal::Widen(name);
            const HANDLE handle = ::OpenEventW(EVENT_MODIFY_STATE | SYNCHRONIZE, 0, native.c_str());
            if (handle == nullptr)
            {
                return result;
            }
            result.handle_.Reset(reinterpret_cast<NativeHandle>(handle));
            result.name_ = name;
            return result;
        }

        /// <summary>是否持有有效句柄。</summary>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return handle_.IsValid();
        }

        /// <summary>对象名。</summary>
        /// <returns>名字；无效对象返回空串。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return name_;
        }

        /// <summary>取原始句柄。</summary>
        /// <returns>句柄。</returns>
        [[nodiscard]] NativeHandle Get() const noexcept
        {
            return handle_.Get();
        }

        /// <summary>置为触发状态。</summary>
        /// <returns>成功时为 true。</returns>
        bool Set() noexcept
        {
            return handle_.IsValid() &&
                   ::SetEvent(static_cast<HANDLE>(handle_.Get())) != 0;
        }

        /// <summary>置为未触发状态。</summary>
        /// <returns>成功时为 true。</returns>
        bool Reset() noexcept
        {
            return handle_.IsValid() &&
                   ::ResetEvent(static_cast<HANDLE>(handle_.Get())) != 0;
        }

        /// <summary>等待事件触发。</summary>
        /// <param name="timeoutMilliseconds">超时毫秒数；默认无限等待。</param>
        /// <returns>等待结果。</returns>
        [[nodiscard]] WaitResult Wait(UInt32 timeoutMilliseconds = Internal::InfiniteTimeout) const noexcept
        {
            if (!handle_.IsValid())
            {
                return WaitResult::Failed;
            }
            return Internal::TranslateWait(
                ::WaitForSingleObject(static_cast<HANDLE>(handle_.Get()),
                                      static_cast<DWORD>(timeoutMilliseconds)));
        }

    private:
        /// <summary>保存 <c>handle_</c> 的状态；类型与取值范围见声明。</summary>
        UniqueHandle handle_;
        /// <summary>保存 <c>name_</c> 的状态；类型与取值范围见声明。</summary>
        String name_;
    };

    // ========================================================================
    //  NamedMutex
    // ========================================================================

    /// <summary>命名互斥体（跨进程互斥）。</summary>
    class NamedMutex final
    {
    public:
        /// <summary>构造空对象。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NamedMutex() = default;

        /// <summary>创建或打开命名互斥体。</summary>
        /// <param name="name">对象名。</param>
        /// <param name="initialOwner">创建时是否立即持有。</param>
        /// <param name="createdNew">可选输出：是否新建。</param>
        /// <returns>互斥体对象；失败时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static NamedMutex Create(const String& name, bool initialOwner = false,
                                               bool* createdNew = nullptr)
        {
            NamedMutex result;
            const std::wstring native = Internal::Widen(name);
            ::SetLastError(0);
            const HANDLE handle = ::CreateMutexW(nullptr, initialOwner ? 1 : 0, native.c_str());
            if (createdNew != nullptr)
            {
                *createdNew = (::GetLastError() != ERROR_ALREADY_EXISTS);
            }
            if (handle == nullptr)
            {
                return result;
            }
            result.handle_.Reset(reinterpret_cast<NativeHandle>(handle));
            result.name_ = name;
            return result;
        }

        /// <summary>打开已存在的命名互斥体。</summary>
        /// <param name="name">对象名。</param>
        /// <returns>互斥体对象；不存在时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static NamedMutex Open(const String& name)
        {
            NamedMutex result;
            const std::wstring native = Internal::Widen(name);
            const HANDLE handle = ::OpenMutexW(SYNCHRONIZE | MUTEX_MODIFY_STATE, 0, native.c_str());
            if (handle == nullptr)
            {
                return result;
            }
            result.handle_.Reset(reinterpret_cast<NativeHandle>(handle));
            result.name_ = name;
            return result;
        }

        /// <summary>是否持有有效句柄。</summary>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return handle_.IsValid();
        }

        /// <summary>对象名。</summary>
        /// <returns>名字。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return name_;
        }

        /// <summary>取原始句柄。</summary>
        /// <returns>句柄。</returns>
        [[nodiscard]] NativeHandle Get() const noexcept
        {
            return handle_.Get();
        }

        /// <summary>等待取得所有权。</summary>
        /// <param name="timeoutMilliseconds">超时毫秒数。</param>
        /// <returns>等待结果；<c>Abandoned</c> 表示上一个持有者已崩溃，所有权仍归调用方。</returns>
        [[nodiscard]] WaitResult Wait(UInt32 timeoutMilliseconds = Internal::InfiniteTimeout) const noexcept
        {
            if (!handle_.IsValid())
            {
                return WaitResult::Failed;
            }
            return Internal::TranslateWait(
                ::WaitForSingleObject(static_cast<HANDLE>(handle_.Get()),
                                      static_cast<DWORD>(timeoutMilliseconds)));
        }

        /// <summary>释放所有权。</summary>
        /// <returns>成功时为 true。</returns>
        bool Release() noexcept
        {
            return handle_.IsValid() &&
                   ::ReleaseMutex(static_cast<HANDLE>(handle_.Get())) != 0;
        }

    private:
        /// <summary>保存 <c>handle_</c> 的状态；类型与取值范围见声明。</summary>
        UniqueHandle handle_;
        /// <summary>保存 <c>name_</c> 的状态；类型与取值范围见声明。</summary>
        String name_;
    };

    // ========================================================================
    //  NamedSemaphore
    // ========================================================================

    /// <summary>命名信号量（跨进程计数信号量）。</summary>
    class NamedSemaphore final
    {
    public:
        /// <summary>构造空对象。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NamedSemaphore() = default;

        /// <summary>创建或打开命名信号量。</summary>
        /// <param name="name">对象名。</param>
        /// <param name="initialCount">初始计数。</param>
        /// <param name="maximumCount">最大计数。</param>
        /// <param name="createdNew">可选输出：是否新建。</param>
        /// <returns>信号量对象；失败时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static NamedSemaphore Create(const String& name, Int32 initialCount,
                                                   Int32 maximumCount,
                                                   bool* createdNew = nullptr)
        {
            NamedSemaphore result;
            if (initialCount < 0 || maximumCount <= 0 || initialCount > maximumCount)
            {
                return result;
            }
            const std::wstring native = Internal::Widen(name);
            ::SetLastError(0);
            const HANDLE handle = ::CreateSemaphoreW(nullptr, initialCount, maximumCount,
                                                     native.c_str());
            if (createdNew != nullptr)
            {
                *createdNew = (::GetLastError() != ERROR_ALREADY_EXISTS);
            }
            if (handle == nullptr)
            {
                return result;
            }
            result.handle_.Reset(reinterpret_cast<NativeHandle>(handle));
            result.name_ = name;
            return result;
        }

        /// <summary>打开已存在的命名信号量。</summary>
        /// <param name="name">对象名。</param>
        /// <returns>信号量对象；不存在时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static NamedSemaphore Open(const String& name)
        {
            NamedSemaphore result;
            const std::wstring native = Internal::Widen(name);
            const HANDLE handle = ::OpenSemaphoreW(SEMAPHORE_MODIFY_STATE | SYNCHRONIZE, 0,
                                                   native.c_str());
            if (handle == nullptr)
            {
                return result;
            }
            result.handle_.Reset(reinterpret_cast<NativeHandle>(handle));
            result.name_ = name;
            return result;
        }

        /// <summary>是否持有有效句柄。</summary>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return handle_.IsValid();
        }

        /// <summary>对象名。</summary>
        /// <returns>名字。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return name_;
        }

        /// <summary>取原始句柄。</summary>
        /// <returns>句柄。</returns>
        [[nodiscard]] NativeHandle Get() const noexcept
        {
            return handle_.Get();
        }

        /// <summary>等待计数减一。</summary>
        /// <param name="timeoutMilliseconds">超时毫秒数。</param>
        /// <returns>等待结果。</returns>
        [[nodiscard]] WaitResult Wait(UInt32 timeoutMilliseconds = Internal::InfiniteTimeout) const noexcept
        {
            if (!handle_.IsValid())
            {
                return WaitResult::Failed;
            }
            return Internal::TranslateWait(
                ::WaitForSingleObject(static_cast<HANDLE>(handle_.Get()),
                                      static_cast<DWORD>(timeoutMilliseconds)));
        }

        /// <summary>增加计数。</summary>
        /// <param name="count">增加量。</param>
        /// <returns>成功时为 true（超过最大值时失败）。</returns>
        bool Release(Int32 count = 1) noexcept
        {
            if (!handle_.IsValid() || count <= 0)
            {
                return false;
            }
            return ::ReleaseSemaphore(static_cast<HANDLE>(handle_.Get()), count, nullptr) != 0;
        }

    private:
        /// <summary>保存 <c>handle_</c> 的状态；类型与取值范围见声明。</summary>
        UniqueHandle handle_;
        /// <summary>保存 <c>name_</c> 的状态；类型与取值范围见声明。</summary>
        String name_;
    };

    // ========================================================================
    //  JobObject —— 作业对象
    // ========================================================================

    /// <summary>作业统计快照（时间单位为 100 纳秒）。</summary>
    struct JobStatistics
    {
        /// <summary>累计用户态时间。</summary>
        UInt64 TotalUserTime = 0;
        /// <summary>累计内核态时间。</summary>
        UInt64 TotalKernelTime = 0;
        /// <summary>本周期用户态时间。</summary>
        UInt64 ThisPeriodUserTime = 0;
        /// <summary>本周期内核态时间。</summary>
        UInt64 ThisPeriodKernelTime = 0;
        /// <summary>缺页总数。</summary>
        UInt32 TotalPageFaultCount = 0;
        /// <summary>曾经加入作业的进程总数。</summary>
        UInt32 TotalProcesses = 0;
        /// <summary>当前活动进程数。</summary>
        UInt32 ActiveProcesses = 0;
        /// <summary>已终止进程数。</summary>
        UInt32 TotalTerminatedProcesses = 0;
    };

    /// <summary>作业限制快照。</summary>
    struct JobLimits
    {
        /// <summary>限制标志位（<c>JOB_OBJECT_LIMIT_*</c>）。</summary>
        UInt32 Flags = 0;
        /// <summary>活动进程上限（仅当 ActiveProcess 标志置位时有意义）。</summary>
        UInt32 ActiveProcessLimit = 0;
        /// <summary>单进程内存上限（字节）。</summary>
        UInt64 ProcessMemoryLimit = 0;
        /// <summary>作业总内存上限（字节）。</summary>
        UInt64 JobMemoryLimit = 0;
    };

    /// <summary>
    /// 作业对象：把一组进程作为整体管理（限制、统计、一次性终止）。
    /// 对应 Win32 的 Job Object，可用于沙箱、批处理与「关宿主即杀子进程」。
    /// </summary>
    /// <remarks>
    /// 只做句柄所有权与常用查询/设置，不封装 I/O 完成端口与 UI 限制。
    /// 同名作业与命名事件一样共享系统命名空间；匿名作业用空名字创建。
    /// </remarks>
    class JobObject final
    {
    public:
        /// <summary>活动进程数上限标志。</summary>
        static constexpr UInt32 LimitActiveProcess = 0x00000008u;
        /// <summary>未处理异常即终止进程标志。</summary>
        static constexpr UInt32 LimitDieOnUnhandledException = 0x00000400u;
        /// <summary>允许子进程脱离作业标志。</summary>
        static constexpr UInt32 LimitBreakawayOk = 0x00000800u;
        /// <summary>允许静默脱离作业标志。</summary>
        static constexpr UInt32 LimitSilentBreakawayOk = 0x00001000u;
        /// <summary>作业最后一个句柄关闭时终止全部进程。</summary>
        static constexpr UInt32 LimitKillOnJobClose = 0x00002000u;
        /// <summary>限制单进程内存标志。</summary>
        static constexpr UInt32 LimitProcessMemory = 0x00000100u;
        /// <summary>限制作业总内存标志。</summary>
        static constexpr UInt32 LimitJobMemory = 0x00000200u;

        /// <summary>构造空对象。</summary>
        JobObject() = default;
        /// <summary>移动构造。</summary>
        JobObject(JobObject&&) noexcept = default;
        /// <summary>移动赋值。</summary>
        JobObject& operator=(JobObject&&) noexcept = default;

        /// <summary>构造 <c>JobObject</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const JobObject&amp;</c>。</param>
        JobObject(const JobObject&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const JobObject&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        JobObject& operator=(const JobObject&) = delete;

        /// <summary>创建或打开命名作业；空名字创建匿名作业。</summary>
        /// <param name="name">作业名；允许 <c>Global\\</c> / <c>Local\\</c> 前缀。</param>
        /// <param name="createdNew">可选输出：是否新建。</param>
        /// <returns>作业对象；失败时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static JobObject Create(const String& name = String(),
                                              bool* createdNew = nullptr)
        {
            JobObject result;
            const std::wstring native = Internal::Widen(name);
            ::SetLastError(0);
            const HANDLE handle = ::CreateJobObjectW(
                nullptr, name.IsEmpty() ? nullptr : native.c_str());
            if (createdNew != nullptr)
            {
                *createdNew = (::GetLastError() != ERROR_ALREADY_EXISTS);
            }
            if (handle == nullptr)
            {
                return result;
            }
            result.handle_.Reset(reinterpret_cast<NativeHandle>(handle));
            result.name_ = name;
            return result;
        }

        /// <summary>打开已存在的命名作业。</summary>
        /// <param name="name">作业名。</param>
        /// <returns>作业对象；不存在时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static JobObject Open(const String& name)
        {
            JobObject result;
            if (name.IsEmpty()) { return result; }
            const std::wstring native = Internal::Widen(name);
            const HANDLE handle = ::OpenJobObjectW(
                0x000Fu /* ASSIGN|SET_ATTRIBUTES|QUERY|TERMINATE */, 0,
                native.c_str());
            if (handle == nullptr)
            {
                return result;
            }
            result.handle_.Reset(reinterpret_cast<NativeHandle>(handle));
            result.name_ = name;
            return result;
        }

        /// <summary>是否持有有效句柄。</summary>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return handle_.IsValid(); }

        /// <summary>作业名（匿名作业为空串）。</summary>
        /// <returns>名字。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name_; }

        /// <summary>取原始句柄。</summary>
        /// <returns>句柄。</returns>
        [[nodiscard]] NativeHandle Get() const noexcept { return handle_.Get(); }

        /// <summary>提前关闭句柄（之后对象无效）。</summary>
        void Close() noexcept { handle_.Reset(nullptr); }

        /// <summary>把进程加入作业。</summary>
        /// <param name="process">进程句柄（需 <c>PROCESS_SET_QUOTA</c> 权限）。</param>
        /// <returns>成功返回 true。</returns>
        bool AssignProcess(NativeHandle process) noexcept
        {
            if (!handle_.IsValid() || process == nullptr) { return false; }
            return ::AssignProcessToJobObject(static_cast<HANDLE>(handle_.Get()),
                                              static_cast<HANDLE>(process)) != 0;
        }

        /// <summary>终止作业内全部进程。</summary>
        /// <param name="exitCode">进程退出码。</param>
        /// <returns>成功返回 true。</returns>
        bool Terminate(UInt32 exitCode = 1) noexcept
        {
            if (!handle_.IsValid()) { return false; }
            return ::TerminateJobObject(static_cast<HANDLE>(handle_.Get()),
                                        static_cast<DWORD>(exitCode)) != 0;
        }

        /// <summary>查询基本统计。</summary>
        /// <param name="statistics">输出统计。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool QueryStatistics(JobStatistics& statistics) const noexcept
        {
            if (!handle_.IsValid()) { return false; }
            JOBOBJECT_BASIC_ACCOUNTING_INFORMATION info{};
            if (::QueryInformationJobObject(
                    static_cast<HANDLE>(handle_.Get()),
                    JobObjectBasicAccountingInformation, &info, sizeof(info),
                    nullptr) == 0)
            {
                return false;
            }
            statistics.TotalUserTime =
                static_cast<UInt64>(info.TotalUserTime.QuadPart);
            statistics.TotalKernelTime =
                static_cast<UInt64>(info.TotalKernelTime.QuadPart);
            statistics.ThisPeriodUserTime =
                static_cast<UInt64>(info.ThisPeriodTotalUserTime.QuadPart);
            statistics.ThisPeriodKernelTime =
                static_cast<UInt64>(info.ThisPeriodTotalKernelTime.QuadPart);
            statistics.TotalPageFaultCount =
                static_cast<UInt32>(info.TotalPageFaultCount);
            statistics.TotalProcesses =
                static_cast<UInt32>(info.TotalProcesses);
            statistics.ActiveProcesses =
                static_cast<UInt32>(info.ActiveProcesses);
            statistics.TotalTerminatedProcesses =
                static_cast<UInt32>(info.TotalTerminatedProcesses);
            return true;
        }

        /// <summary>查询扩展限制。</summary>
        /// <param name="limits">输出限制。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool QueryLimits(JobLimits& limits) const noexcept
        {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
            if (!QueryExtended(info)) { return false; }
            limits.Flags = info.BasicLimitInformation.LimitFlags;
            limits.ActiveProcessLimit =
                static_cast<UInt32>(info.BasicLimitInformation.ActiveProcessLimit);
            limits.ProcessMemoryLimit =
                static_cast<UInt64>(info.ProcessMemoryLimit);
            limits.JobMemoryLimit = static_cast<UInt64>(info.JobMemoryLimit);
            return true;
        }

        /// <summary>整体替换限制标志位（保留其他限制数值）。</summary>
        /// <param name="flags">新标志位。</param>
        /// <returns>成功返回 true。</returns>
        bool SetLimitFlags(UInt32 flags) noexcept
        {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
            if (!QueryExtended(info)) { return false; }
            info.BasicLimitInformation.LimitFlags = flags;
            return SetExtended(info);
        }

        /// <summary>设置活动进程上限并置位对应标志。</summary>
        /// <param name="limit">上限（0 表示不限制）。</param>
        /// <returns>成功返回 true。</returns>
        bool SetActiveProcessLimit(UInt32 limit) noexcept
        {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
            if (!QueryExtended(info)) { return false; }
            info.BasicLimitInformation.ActiveProcessLimit = limit;
            info.BasicLimitInformation.LimitFlags |= LimitActiveProcess;
            return SetExtended(info);
        }

        /// <summary>设置单进程内存上限。</summary>
        /// <param name="bytes">字节数（0 表示不限制）。</param>
        /// <returns>成功返回 true。</returns>
        bool SetProcessMemoryLimit(UInt64 bytes) noexcept
        {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
            if (!QueryExtended(info)) { return false; }
            info.ProcessMemoryLimit = static_cast<SIZE_T>(bytes);
            info.BasicLimitInformation.LimitFlags |= LimitProcessMemory;
            return SetExtended(info);
        }

        /// <summary>设置作业总内存上限。</summary>
        /// <param name="bytes">字节数（0 表示不限制）。</param>
        /// <returns>成功返回 true。</returns>
        bool SetJobMemoryLimit(UInt64 bytes) noexcept
        {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
            if (!QueryExtended(info)) { return false; }
            info.JobMemoryLimit = static_cast<SIZE_T>(bytes);
            info.BasicLimitInformation.LimitFlags |= LimitJobMemory;
            return SetExtended(info);
        }

    private:
        /// <summary>句柄。</summary>
        UniqueHandle handle_;
        /// <summary>名字。</summary>
        String name_;

        /// <summary>查询扩展限制信息。</summary>
        /// <param name="info">输出结构。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool QueryExtended(
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION& info) const noexcept
        {
            if (!handle_.IsValid()) { return false; }
            return ::QueryInformationJobObject(
                       static_cast<HANDLE>(handle_.Get()),
                       JobObjectExtendedLimitInformation, &info, sizeof(info),
                       nullptr) != 0;
        }

        /// <summary>写回扩展限制信息。</summary>
        /// <param name="info">限制结构。</param>
        /// <returns>成功返回 true。</returns>
        bool SetExtended(
            const JOBOBJECT_EXTENDED_LIMIT_INFORMATION& info) noexcept
        {
            if (!handle_.IsValid()) { return false; }
            return ::SetInformationJobObject(
                       static_cast<HANDLE>(handle_.Get()),
                       JobObjectExtendedLimitInformation,
                       const_cast<JOBOBJECT_EXTENDED_LIMIT_INFORMATION*>(&info),
                       sizeof(info)) != 0;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
