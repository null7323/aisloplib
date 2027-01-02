#pragma once

// ============================================================================
//  ASL/IO/FileSystemWatcher.h
//  目录变更监视 —— 对应 System.IO.FileSystemWatcher
//
//  为什么用“事件队列 + WaitForChange”而不是回调
//  --------------------------------------------------------------------------
//  .NET 的 FileSystemWatcher 走事件（Changed/Created/...），回调在**后台线程**
//  触发，调用方要自己处理线程安全。C++ 里如果照搬成 Delegate 回调，
//  同样的问题会原样搬过来，而且回调里抛异常会直接终止进程。
//  这里改成显式队列：后台线程只负责把通知塞进队列，调用方在自己的线程里
//  `WaitForChange(事件, 超时)` 取——线程边界清楚，也不需要在回调里做锁。
//
//  实现
//  --------------------------------------------------------------------------
//  * Windows：CreateFileW(FILE_LIST_DIRECTORY | FILE_FLAG_BACKUP_SEMANTICS)
//    + ReadDirectoryChangesW + 一个后台读线程；
//  * 其他平台：类型存在，但构造即抛 NotSupportedException（与 AccessControl 一致）；
//  * 过滤（Filter）用通配符自己匹配（* 与 ?），因为 ReadDirectoryChangesW
//    不做过滤；
//  * 重命名会先给 OLD_NAME 再给 NEW_NAME，这里把两条合成一个 Renamed 事件
//    （OldFullPath 填旧路径）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Features.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "Directory.h"

#include <atomic>
#include <cctype>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>


#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#endif

namespace ASL::IO
{
    /// <summary>变更类型（位标志，与 .NET 的 WatcherChangeTypes 对齐）</summary>
    enum class WatcherChangeTypes : Int32
    {
        /// <summary>枚举值 <c>Created</c>。</summary>
        Created = 1,
        /// <summary>枚举值 <c>Deleted</c>。</summary>
        Deleted = 2,
        /// <summary>枚举值 <c>Changed</c>。</summary>
        Changed = 4,
        /// <summary>枚举值 <c>Renamed</c>。</summary>
        Renamed = 8,
        /// <summary>枚举值 <c>All</c>。</summary>
        All = Created | Deleted | Changed | Renamed
    };

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] constexpr WatcherChangeTypes operator|(WatcherChangeTypes left,
                                                         WatcherChangeTypes right) noexcept
    {
        return static_cast<WatcherChangeTypes>(static_cast<Int32>(left) | static_cast<Int32>(right));
    }

    /// <summary>函数 <c>HasWatchFlag</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <param name="flag">输入参数 <c>flag</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] constexpr bool HasWatchFlag(WatcherChangeTypes value,
                                              WatcherChangeTypes flag) noexcept
    {
        return (static_cast<Int32>(value) & static_cast<Int32>(flag)) != 0;
    }

    /// <summary>一条变更通知</summary>
    struct FileSystemWatcherEvent
    {
        /// <summary>保存 <c>ChangeType</c> 的状态；类型与取值范围见声明。</summary>
        WatcherChangeTypes ChangeType = WatcherChangeTypes::Changed;
        String FullPath;      // 变更后的完整路径
        String OldFullPath;   // 仅 Renamed 有意义
        String Name;          // 文件名（不含目录）
    };

    /// <summary>类型 <c>FileSystemWatcher</c>：职责与用法见下列公开成员。</summary>
    class FileSystemWatcher
    {
    private:
        /// <summary>保存 <c>directory</c> 的状态；类型与取值范围见声明。</summary>
        String directory;
        /// <summary>保存 <c>filter</c> 的状态；类型与取值范围见声明。</summary>
        String filter;
        /// <summary>保存 <c>includeSubdirectories</c> 的状态；类型与取值范围见声明。</summary>
        bool includeSubdirectories = false;
        /// <summary>保存 <c>changeTypes</c> 的状态；类型与取值范围见声明。</summary>
        WatcherChangeTypes changeTypes = WatcherChangeTypes::All;

        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable condition;
        /// <summary>保存 <c>pending</c> 的状态；类型与取值范围见声明。</summary>
        std::deque<FileSystemWatcherEvent> pending;
        /// <summary>保存 <c>worker</c> 的状态；类型与取值范围见声明。</summary>
        std::thread worker;
        std::atomic<bool> running{false};

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
        HANDLE directoryHandle = INVALID_HANDLE_VALUE;
#endif

        // ---- 通配符匹配（* 与 ?）------------------------------------------
        /// <summary>提供 <c>WildcardMatch</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pattern">其类型与用途由方法签名决定。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool WildcardMatch(const char* pattern, const char* text) noexcept
        {
            const char* starPattern = nullptr;
            const char* starText = nullptr;
            while (*text != '\0')
            {
                if (*pattern == '?' || (*pattern != '\0' &&
                                        std::tolower(static_cast<unsigned char>(*pattern)) ==
                                            std::tolower(static_cast<unsigned char>(*text))))
                {
                    ++pattern;
                    ++text;
                }
                else if (*pattern == '*')
                {
                    starPattern = pattern++;
                    starText = text;
                }
                else if (starPattern != nullptr)
                {
                    pattern = starPattern + 1;
                    text = ++starText;
                }
                else
                {
                    return false;
                }
            }
            while (*pattern == '*')
            {
                ++pattern;
            }
            return *pattern == '\0';
        }

        /// <summary>把另一个对象的内容合并进当前对象；冲突处理见实现。</summary>
        /// <param name="directoryPath">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String CombinePath(const String& directoryPath, const char* name)
        {
            StringBuilder builder;
            builder.Append(directoryPath.CStr(), directoryPath.Length());
            if (!directoryPath.IsEmpty() && directoryPath[directoryPath.Length() - 1] != '\\' &&
                directoryPath[directoryPath.Length() - 1] != '/')
            {
                builder.Append('\\');
            }
            builder.Append(name);
            return builder.ToStringMove();
        }

        void Enqueue(WatcherChangeTypes type, const String& fullPath, const String& oldFullPath,
                     const String& name)
        {
            if (!HasWatchFlag(changeTypes, type))
            {
                return;
            }
            {
                std::lock_guard<std::mutex> guard(mutex);
                FileSystemWatcherEvent entry;
                entry.ChangeType = type;
                entry.FullPath = fullPath;
                entry.OldFullPath = oldFullPath;
                entry.Name = name;
                pending.push_back(std::move(entry));
                if (pending.size() > 4096)
                {
                    pending.pop_front();   // 防止无人消费时无限增长
                }
            }
            condition.notify_all();
        }

        /// <summary>提供 <c>WorkerLoop</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WorkerLoop();

    public:
        /// <summary>提供 <c>FileSystemWatcher</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="pathFilter">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FileSystemWatcher(const String& path, const String& pathFilter = String("*.*"));

        /// <summary>构造 <c>FileSystemWatcher</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const FileSystemWatcher&amp;</c>。</param>
        FileSystemWatcher(const FileSystemWatcher&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        FileSystemWatcher& operator=(const FileSystemWatcher&) = delete;

        /// <summary>提供 <c>~FileSystemWatcher</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~FileSystemWatcher();

        // ---- 配置 ----------------------------------------------------------

        /// <summary>提供 <c>Path</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Path() const noexcept { return directory; }
        /// <summary>提供 <c>Filter</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Filter() const noexcept { return filter; }
        /// <summary>提供 <c>IncludeSubdirectories</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IncludeSubdirectories() const noexcept { return includeSubdirectories; }
        /// <summary>提供 <c>NotifyTypes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] WatcherChangeTypes NotifyTypes() const noexcept { return changeTypes; }

        /// <summary>设置 <c>SetFilter</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetFilter(const String& value) { filter = value; }
        /// <summary>设置 <c>SetIncludeSubdirectories</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetIncludeSubdirectories(bool value) { includeSubdirectories = value; }
        /// <summary>设置 <c>SetNotifyTypes</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetNotifyTypes(WatcherChangeTypes value) { changeTypes = value; }

        /// <summary>开始/停止监视（对应 EnableRaisingEvents）</summary>
        /// <param name="enabled">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetEnableRaisingEvents(bool enabled);

        /// <summary>提供 <c>EnableRaisingEvents</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool EnableRaisingEvents() const noexcept { return running.load(); }

        // ---- 取事件 --------------------------------------------------------

        /// <summary>等待一条变更；超时返回 false</summary>
        [[nodiscard]] bool WaitForChange(FileSystemWatcherEvent& event,
                                         /// <summary>保存 <c>millisecondsTimeout</c> 的状态；类型与取值范围见声明。</summary>
                                         Int32 millisecondsTimeout = -1);

        /// <summary>已排队但尚未取走的条数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType PendingCount() const;
    };
}  // namespace ASL::IO

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
namespace ASL::IO
{
    namespace Implementation
    {
        /// <summary>执行 <c>ToWidePath</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] inline std::wstring ToWidePath(const String& text)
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

        /// <summary>从输入构造或解析出 <c>FromWidePath</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="characters">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String FromWidePath(const wchar_t* text, SizeType characters)
        {
            if (text == nullptr || characters == 0)
            {
                return String();
            }
            const int byteCount = ::WideCharToMultiByte(CP_UTF8, 0, text,
                                                        static_cast<int>(characters), nullptr, 0,
                                                        nullptr, nullptr);
            if (byteCount <= 0)
            {
                return String();
            }
            std::string buffer(static_cast<ASL::SizeType>(byteCount), '\0');
            ::WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(characters), buffer.data(),
                                  byteCount, nullptr, nullptr);
            return String(buffer.c_str(), static_cast<ASL::SizeType>(byteCount));
        }
    }  // namespace Implementation

    /// <summary>函数 <c>FileSystemWatcher</c>：按参数完成对应操作。</summary>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <param name="pathFilter">输入参数 <c>pathFilter</c>。</param>
    /// <returns>操作结果。</returns>
    inline FileSystemWatcher::FileSystemWatcher(const String& path, const String& pathFilter)
        : directory(path)
        , filter(pathFilter)
    {
        if (directory.IsEmpty())
        {
            Runtime::ThrowHelper::Throw<Runtime::ArgumentNullException>(String("path"));
        }
        if (!Directory::Exists(directory))
        {
            Runtime::ThrowHelper::Throw<Runtime::DirectoryNotFoundException>(String("Directory not found: ") + directory);
        }
    }

    /// <summary>函数 <c>~FileSystemWatcher</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline FileSystemWatcher::~FileSystemWatcher()
    {
        SetEnableRaisingEvents(false);
    }

    /// <summary>函数 <c>SetEnableRaisingEvents</c>：按参数完成对应操作。</summary>
    /// <param name="enabled">输入参数 <c>enabled</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemWatcher::SetEnableRaisingEvents(bool enabled)
    {
        if (enabled == running.load())
        {
            return;
        }
        if (enabled)
        {
            running.store(true);
            worker = std::thread([this]() { WorkerLoop(); });
            return;
        }

        running.store(false);
        {
            std::lock_guard<std::mutex> guard(mutex);
            if (directoryHandle != INVALID_HANDLE_VALUE)
            {
                // 取消挂起的读，否则 ReadDirectoryChangesW 会一直阻塞
                (void)::CancelIoEx(directoryHandle, nullptr);
            }
        }
        if (worker.joinable())
        {
            worker.join();
        }
    }

    /// <summary>函数 <c>WorkerLoop</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void FileSystemWatcher::WorkerLoop()
    {
        String nativePath = directory;
        for (SizeType i = 0; i < nativePath.Length(); ++i)
        {
            if (nativePath[i] == '/')
            {
                nativePath = nativePath.SubString(0, i) + String("\\") +
                             nativePath.SubString(i + 1);
            }
        }
        const std::wstring wideDirectory = Implementation::ToWidePath(nativePath);
        HANDLE handle = ::CreateFileW(wideDirectory.c_str(), FILE_LIST_DIRECTORY,
                                      FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                      nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        {
            std::lock_guard<std::mutex> guard(mutex);
            directoryHandle = handle;
        }
        if (handle == INVALID_HANDLE_VALUE)
        {
            running.store(false);
            return;
        }

        const DWORD filterFlags = FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME |
                                  FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE;
        // FILE_NOTIFY_INFORMATION 要求 4 字节对齐，所以缓冲区必须按 DWORD 申请
        std::vector<DWORD> buffer(16 * 1024);   // 64 KB
        BYTE* bytes = reinterpret_cast<BYTE*>(buffer.data());
        const DWORD bufferBytes = static_cast<DWORD>(buffer.size() * sizeof(DWORD));

        while (running.load())
        {
            DWORD returned = 0;
            const BOOL ok = ::ReadDirectoryChangesW(handle, bytes, bufferBytes,
                                                    includeSubdirectories ? 1 : 0,
                                                    filterFlags, &returned, nullptr, nullptr);
            if (!ok || returned == 0)
            {
                break;   // 句柄被关闭 / 取消
            }

            const BYTE* cursor = bytes;
            String pendingOldPath;
            for (;;)
            {
                // 直接在缓冲区上取指针：FILE_NOTIFY_INFORMATION 的 FileName 是
                // 柔性数组，memcpy 到局部副本只会拿到第一个 WCHAR，后面全是栈上垃圾。
                const FILE_NOTIFY_INFORMATION* info =
                    reinterpret_cast<const FILE_NOTIFY_INFORMATION*>(cursor);
                const SizeType characters = info->FileNameLength / sizeof(wchar_t);
                const String name = Implementation::FromWidePath(info->FileName, characters);
                const String fullPath = CombinePath(directory, name.CStr());

                switch (info->Action)
                {
                case FILE_ACTION_ADDED:
                    if (WildcardMatch(filter.CStr(), name.CStr()))
                    {
                        Enqueue(WatcherChangeTypes::Created, fullPath, String(), name);
                    }
                    break;
                case FILE_ACTION_REMOVED:
                    if (WildcardMatch(filter.CStr(), name.CStr()))
                    {
                        Enqueue(WatcherChangeTypes::Deleted, fullPath, String(), name);
                    }
                    break;
                case FILE_ACTION_MODIFIED:
                    if (WildcardMatch(filter.CStr(), name.CStr()))
                    {
                        Enqueue(WatcherChangeTypes::Changed, fullPath, String(), name);
                    }
                    break;
                case FILE_ACTION_RENAMED_OLD_NAME:
                    pendingOldPath = fullPath;
                    break;
                case FILE_ACTION_RENAMED_NEW_NAME:
                    if (WildcardMatch(filter.CStr(), name.CStr()))
                    {
                        Enqueue(WatcherChangeTypes::Renamed, fullPath, pendingOldPath, name);
                    }
                    pendingOldPath = String();
                    break;
                default:
                    break;
                }

                if (info->NextEntryOffset == 0)
                {
                    break;
                }
                cursor += info->NextEntryOffset;
            }
        }

        {
            std::lock_guard<std::mutex> guard(mutex);
            directoryHandle = INVALID_HANDLE_VALUE;
        }
        ::CloseHandle(handle);
        running.store(false);
        condition.notify_all();
    }

    /// <summary>函数 <c>WaitForChange</c>：按参数完成对应操作。</summary>
    /// <param name="event">输入参数 <c>event</c>。</param>
    /// <param name="millisecondsTimeout">输入参数 <c>millisecondsTimeout</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool FileSystemWatcher::WaitForChange(FileSystemWatcherEvent& event,
                                                 Int32 millisecondsTimeout)
    {
        std::unique_lock<std::mutex> lock(mutex);
        const auto ready = [this]() { return !pending.empty() || !running.load(); };
        if (millisecondsTimeout < 0)
        {
            condition.wait(lock, ready);
        }
        else if (!condition.wait_for(lock, std::chrono::milliseconds(millisecondsTimeout), ready))
        {
            return false;
        }
        if (pending.empty())
        {
            return false;
        }
        event = pending.front();
        pending.pop_front();
        return true;
    }

    /// <summary>函数 <c>PendingCount</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline SizeType FileSystemWatcher::PendingCount() const
    {
        std::lock_guard<std::mutex> guard(mutex);
        return static_cast<SizeType>(pending.size());
    }
}  // namespace ASL::IO

#else  // 非 Windows：类型存在，但构造即抛

namespace ASL::IO
{
    /// <summary>函数 <c>FileSystemWatcher</c>：按参数完成对应操作。</summary>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <param name="pathFilter">输入参数 <c>pathFilter</c>。</param>
    /// <returns>操作结果。</returns>
    inline FileSystemWatcher::FileSystemWatcher(const String& path, const String& pathFilter)
        : directory(path)
        , filter(pathFilter)
    {
        Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
            "FileSystemWatcher requires Windows.");
    }

    /// <summary>函数 <c>~FileSystemWatcher</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline FileSystemWatcher::~FileSystemWatcher() = default;

    /// <summary>函数 <c>SetEnableRaisingEvents</c>：按参数完成对应操作。</summary>
    /// <param name="enabled">输入参数 <c>enabled</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemWatcher::SetEnableRaisingEvents(bool enabled)
    {
        (void)enabled;
        Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
            "FileSystemWatcher requires Windows.");
    }

    /// <summary>函数 <c>WorkerLoop</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void FileSystemWatcher::WorkerLoop()
    {
    }

    /// <summary>函数 <c>WaitForChange</c>：按参数完成对应操作。</summary>
    /// <param name="event">输入参数 <c>event</c>。</param>
    /// <param name="millisecondsTimeout">输入参数 <c>millisecondsTimeout</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool FileSystemWatcher::WaitForChange(FileSystemWatcherEvent& event,
                                                 Int32 millisecondsTimeout)
    {
        (void)event;
        (void)millisecondsTimeout;
        Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
            "FileSystemWatcher requires Windows.");
    }

    /// <summary>函数 <c>PendingCount</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline SizeType FileSystemWatcher::PendingCount() const
    {
        return 0;
    }
}  // namespace ASL::IO

#endif
