#pragma once

// ============================================================================
//  ASL/Diagnostics/EventLog.h
//  Windows 事件日志 —— 对应 System.Diagnostics.EventLog
//
//  说明
//  --------------------------------------------------------------------------
//  * 只在 Windows + ASL_ENABLE_PLATFORM_BINDINGS 下可用；
//  * 写入使用 ReportEvent（需要已注册的事件源；未注册时系统会记录一条
//    "描述找不到"的事件，这是 Windows 的既有行为）；
//  * 读取使用 OpenEventLogW + ReadEventLogW（旧式 API，与 .NET
//    EventLog.GetEntries 的语义对应）。消息文本取自记录里自带的插入字符串：
//    真正把事件 ID 展开成"人话"需要事件源的 MessageFile DLL，
//    那属于 FormatMessage 的活，本库不做——与 .NET 在缺少消息 DLL 时的
//    降级行为一致。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Time/DateTime.h"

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

namespace ASL::Diagnostics
{
    /// <summary>类型 <c>EventLogEntryType</c>：职责与用法见下列公开成员。</summary>
    enum class EventLogEntryType : UInt16
    {
        /// <summary>枚举值 <c>Error</c>。</summary>
        Error = EVENTLOG_ERROR_TYPE,
        /// <summary>枚举值 <c>Warning</c>。</summary>
        Warning = EVENTLOG_WARNING_TYPE,
        /// <summary>枚举值 <c>Information</c>。</summary>
        Information = EVENTLOG_INFORMATION_TYPE,
        /// <summary>枚举值 <c>SuccessAudit</c>。</summary>
        SuccessAudit = EVENTLOG_AUDIT_SUCCESS,
        /// <summary>枚举值 <c>FailureAudit</c>。</summary>
        FailureAudit = EVENTLOG_AUDIT_FAILURE
    };

    /// <summary>一条日志记录（对应 .NET 的 EventLogEntry）</summary>
    struct EventLogEntry
    {
        /// <summary>保存 <c>EventId</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 EventId = 0;
        /// <summary>保存 <c>EntryType</c> 的状态；类型与取值范围见声明。</summary>
        EventLogEntryType EntryType = EventLogEntryType::Information;
        /// <summary>保存 <c>Category</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 Category = 0;
        /// <summary>保存 <c>TimeGenerated</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime TimeGenerated;
        /// <summary>保存 <c>Source</c> 的状态；类型与取值范围见声明。</summary>
        String Source;
        /// <summary>保存 <c>Message</c> 的状态；类型与取值范围见声明。</summary>
        String Message;
    };

    /// <summary>类型 <c>EventLog</c>：职责与用法见下列公开成员。</summary>
    class EventLog
    {
    public:
        /// <summary>提供 <c>EventLog</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        EventLog() = default;

        /// <summary>提供 <c>EventLog</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="logName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        EventLog(String source, String logName = String("Application"))
            : sourceName(std::move(source))
            , log(logName)
        {}

        /// <summary>提供 <c>Source</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Source() const noexcept { return sourceName; }
        /// <summary>输出 <c>Log</c> 对应的日志级别消息。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Log() const noexcept { return log; }

        /// <summary>设置 <c>SetSource</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetSource(const String& value) { sourceName = value; }
        /// <summary>设置 <c>SetLog</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetLog(const String& value) { log = value; }

        /// <summary>写一条事件；失败抛 Runtime::IOException</summary>
        void WriteEntry(const String& message,
                        EventLogEntryType type = EventLogEntryType::Information,
                        UInt16 category = 0,
                        UInt32 eventId = 1)
        {
            if (sourceName.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("source");
            }
            const std::wstring wideSource = ToWide(sourceName);
            HANDLE handle = ::RegisterEventSourceW(nullptr, wideSource.c_str());
            if (handle == nullptr)
            {
                Runtime::ThrowHelpers::ThrowIOException("RegisterEventSource failed.");
            }
            const std::wstring wideMessage = ToWide(message);
            const wchar_t* strings[1] = { wideMessage.c_str() };
            const BOOL ok = ::ReportEventW(handle, static_cast<WORD>(type), category, eventId,
                                           nullptr, 1, 0, strings, nullptr);
            ::DeregisterEventSource(handle);
            if (!ok)
            {
                Runtime::ThrowHelpers::ThrowIOException("ReportEvent failed.");
            }
        }

        /// <summary>
        /// 读取日志条目（对应 EventLog.GetEntries）；
        /// newerFirst 为 true 时从最新一条开始，最多返回 maxCount 条
        /// </summary>
        [[nodiscard]] static Collections::List<EventLogEntry> GetEntries(
            const String& logName, SizeType maxCount = 64, bool newerFirst = true)
        {
            Collections::List<EventLogEntry> entries;
            if (logName.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("logName");
            }

            const std::wstring wideLog = ToWide(logName);
            HANDLE handle = ::OpenEventLogW(nullptr, wideLog.c_str());
            if (handle == nullptr)
            {
                Runtime::ThrowHelpers::ThrowIOException("OpenEventLog failed.");
            }

            // 8KB 是微软文档里建议的初始缓冲；不够时按 ERROR_INSUFFICIENT_BUFFER 加倍
            Collections::List<Byte> buffer;
            buffer.Resize(8192);
            DWORD flags = EVENTLOG_SEQUENTIAL_READ |
                          (newerFirst ? EVENTLOG_BACKWARDS_READ : EVENTLOG_FORWARDS_READ);

            while (entries.Count() < maxCount)
            {
                DWORD read = 0;
                DWORD needed = 0;
                const BOOL ok = ::ReadEventLogW(handle, flags, 0, buffer.Data(),
                                                static_cast<DWORD>(buffer.Count()), &read, &needed);
                if (!ok)
                {
                    const DWORD error = ::GetLastError();
                    if (error == ERROR_INSUFFICIENT_BUFFER && needed > buffer.Count())
                    {
                        buffer.Resize(needed);
                        continue;
                    }
                    if (error == ERROR_HANDLE_EOF)
                    {
                        break;
                    }
                    ::CloseEventLog(handle);
                    Runtime::ThrowHelpers::ThrowIOException("ReadEventLog failed.");
                }
                if (read == 0)
                {
                    break;
                }

                DWORD offset = 0;
                while (offset < read && entries.Count() < maxCount)
                {
                    const DWORD length =
                        *reinterpret_cast<const DWORD*>(buffer.Data() + offset);
                    if (length < sizeof(EVENTLOGRECORD) || offset + length > read)
                    {
                        break;
                    }
                    const auto* record =
                        reinterpret_cast<const EVENTLOGRECORD*>(buffer.Data() + offset);

                    EventLogEntry entry;
                    entry.EventId = static_cast<UInt32>(record->EventID & 0xFFFFu);
                    entry.EntryType = static_cast<EventLogEntryType>(record->EventType);
                    entry.Category = record->EventCategory;
                    entry.TimeGenerated =
                        Time::DateTime::FromUnixTimeSeconds(static_cast<Int64>(record->TimeGenerated));

                    // 字符串区：NumStrings 个以 NUL 分隔的 UTF-16 串
                    const Byte* strings = buffer.Data() + offset + record->StringOffset;
                    const Byte* stringsEnd = buffer.Data() + offset + length;
                    for (WORD index = 0; index < record->NumStrings && strings + 1 < stringsEnd;
                         ++index)
                    {
                        const wchar_t* text = reinterpret_cast<const wchar_t*>(strings);
                        SizeType characters = 0;
                        while (strings + (characters + 1) * sizeof(wchar_t) <= stringsEnd &&
                               text[characters] != L'\0')
                        {
                            ++characters;
                        }
                        if (characters > 0)
                        {
                            if (!entry.Message.IsEmpty())
                            {
                                entry.Message = entry.Message + String(" ");
                            }
                            entry.Message = entry.Message + FromWide(text, characters);
                        }
                        strings += (characters + 1) * sizeof(wchar_t);
                        if (strings >= stringsEnd)
                        {
                            break;
                        }
                    }

                    entries.PushBack(entry);
                    offset += length;
                }
            }
            ::CloseEventLog(handle);
            return entries;
        }

        /// <summary>读取当前实例配置的日志（等价于 GetEntries(log)）</summary>
        /// <param name="maxCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<EventLogEntry> Entries(SizeType maxCount = 64) const
        {
            return GetEntries(log, maxCount);
        }

        /// <summary>枚举注册表里的日志名（Application / System / Security / 自定义日志）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<String> LogNames()
        {
            Collections::List<String> names;
            HKEY root = nullptr;
            if (::RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                                L"SYSTEM\\CurrentControlSet\\Services\\EventLog", 0, KEY_READ,
                                &root) != ERROR_SUCCESS)
            {
                return names;
            }
            for (DWORD index = 0;; ++index)
            {
                wchar_t name[256] = {};
                DWORD length = 256;
                const LSTATUS status = ::RegEnumKeyExW(root, index, name, &length, nullptr,
                                                       nullptr, nullptr, nullptr);
                if (status != ERROR_SUCCESS)
                {
                    break;
                }
                names.PushBack(FromWide(name, length));
            }
            ::RegCloseKey(root);
            return names;
        }

        /// <summary>事件源注册在哪个日志下（对应 EventLog.LogNameFromSourceName）；找不到返回空串</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String LogNameFromSourceName(const String& source)
        {
            if (source.IsEmpty())
            {
                return String();
            }
            const std::wstring wideSource = ToWide(source);
            for (const String& logName : LogNames())
            {
                const std::wstring path = std::wstring(L"SYSTEM\\CurrentControlSet\\Services\\EventLog\\") +
                                          ToWide(logName) + L"\\" + wideSource;
                HKEY key = nullptr;
                if (::RegOpenKeyExW(HKEY_LOCAL_MACHINE, path.c_str(), 0, KEY_READ, &key) ==
                    ERROR_SUCCESS)
                {
                    ::RegCloseKey(key);
                    return logName;
                }
            }
            return String();
        }

        /// <summary>事件源是否存在（对应 EventLog.SourceExists）——任意日志下注册过都算</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool SourceExists(const String& source)
        {
            return !LogNameFromSourceName(source).IsEmpty();
        }

    private:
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
        /// <param name="characters">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String FromWide(const wchar_t* text, SizeType characters)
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

        /// <summary>保存 <c>sourceName</c> 的状态；类型与取值范围见声明。</summary>
        String sourceName;
        /// <summary>保存 <c>log</c> 的状态；类型与取值范围见声明。</summary>
        String log = String("Application");
    };
}  // namespace ASL::Diagnostics

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
