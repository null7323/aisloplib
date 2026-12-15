#pragma once

// ============================================================================
//  ASL/Diagnostics/Trace.h
//  跟踪（对应 System.Diagnostics.TraceSource / Trace / TraceListener）
//
//  与 Logging 的分工
//  --------------------------------------------------------------------------
//    * Logging 面向"应用运行日志"：结构化记录、级别过滤、异步落盘；
//    * Trace 面向"框架内部诊断"：事件带 id 与事件类型（Start/Stop/Error），
//      可以按 source 单独开关，监听器（listener）可以在运行时增删。
//    两者都建立在 Diagnostics 门类下，需要同时用时把 TraceListener 包成一个
//    ILogSink 即可，这里不做双向适配，避免耦合。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. TraceListener 是抽象基类，Write / WriteLine / TraceEvent 都可覆写；
//     默认实现把内容送到 stderr，子类只需要覆写真正关心的那个。
//  2. TraceSource 拥有它注册的监听器（与 .NET 的 Listeners 集合语义一致），
//     析构时统一 flush + delete，调用方不需要自己管生命周期。
//  3. 事件过滤分两级：source 的 SourceLevels 决定"这个 source 要不要产生事件"，
//     监听器自己的 Filter 决定"这个监听器要不要接收"，与 .NET 相同。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../IO/File.h"
#include "../IO/FileSystem.h"
#include "../IO/Stream.h"
#include "../Runtime/Console.h"
#include "../String.h"
#include "../Time/DateTime.h"
#include "Debug.h"

#include <cstdarg>
#include <cstdio>
#include <mutex>

namespace ASL::Diagnostics
{
    // ========================================================================
    //  TraceEventType / SourceLevels
    // ========================================================================
    /// <summary>类型 <c>TraceEventType</c>：职责与用法见下列公开成员。</summary>
    enum class TraceEventType : Int32
    {
        /// <summary>枚举值 <c>Critical</c>。</summary>
        Critical = 1,
        /// <summary>枚举值 <c>Error</c>。</summary>
        Error = 2,
        /// <summary>枚举值 <c>Warning</c>。</summary>
        Warning = 3,
        /// <summary>枚举值 <c>Information</c>。</summary>
        Information = 4,
        /// <summary>枚举值 <c>Verbose</c>。</summary>
        Verbose = 5,
        /// <summary>枚举值 <c>Start</c>。</summary>
        Start = 0x0100,
        /// <summary>枚举值 <c>Stop</c>。</summary>
        Stop = 0x0200,
        /// <summary>枚举值 <c>Suspend</c>。</summary>
        Suspend = 0x0400,
        /// <summary>枚举值 <c>Resume</c>。</summary>
        Resume = 0x0800,
        /// <summary>枚举值 <c>Transfer</c>。</summary>
        Transfer = 0x1000
    };

    /// <summary>类型 <c>SourceLevels</c>：职责与用法见下列公开成员。</summary>
    enum class SourceLevels : Int32
    {
        /// <summary>枚举值 <c>Off</c>。</summary>
        Off = 0,
        /// <summary>枚举值 <c>Critical</c>。</summary>
        Critical = 0x01,
        /// <summary>枚举值 <c>Error</c>。</summary>
        Error = 0x03,
        /// <summary>枚举值 <c>Warning</c>。</summary>
        Warning = 0x07,
        /// <summary>枚举值 <c>Information</c>。</summary>
        Information = 0x0F,
        /// <summary>枚举值 <c>Verbose</c>。</summary>
        Verbose = 0x1F,
        /// <summary>枚举值 <c>All</c>。</summary>
        All = -1
    };

    // ---- TraceEventTypeExtensions 的枚举/类型辅助 ----
    /// <summary>类型 <c>TraceEventTypeExtensions</c>：职责与用法见下列公开成员。</summary>
    class TraceEventTypeExtensions
    {
    public:
    /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
    /// <param name="type">类型标识。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline const char* Name(TraceEventType type) noexcept
    {
        switch (type)
        {
        case TraceEventType::Critical: return "Critical";
        case TraceEventType::Error: return "Error";
        case TraceEventType::Warning: return "Warning";
        case TraceEventType::Information: return "Information";
        case TraceEventType::Verbose: return "Verbose";
        case TraceEventType::Start: return "Start";
        case TraceEventType::Stop: return "Stop";
        case TraceEventType::Suspend: return "Suspend";
        case TraceEventType::Resume: return "Resume";
        case TraceEventType::Transfer: return "Transfer";
        default: return "Unknown";
        }
    }

    /// <summary>
    /// 事件类型 → 单个位（不是 SourceLevels 的组合值）
    ///
    /// SourceLevels 的语义是"掩码"：Warning = Critical|Error|Warning。
    /// 判断某个事件是否启用必须用"事件对应的那一位"与掩码相与，
    /// 而不能拿组合值去与掩码比较（否则 Warning 掩码会错误地放行 Verbose）。
    /// </summary>
    /// <param name="type">类型标识。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline Int32 Bit(TraceEventType type) noexcept
    {
        switch (type)
        {
        case TraceEventType::Critical: return 0x01;
        case TraceEventType::Error: return 0x02;
        case TraceEventType::Warning: return 0x04;
        case TraceEventType::Information:
        case TraceEventType::Start:
        case TraceEventType::Stop:
        case TraceEventType::Suspend:
        case TraceEventType::Resume:
        case TraceEventType::Transfer:
            return 0x08;
        case TraceEventType::Verbose: return 0x10;
        default: return 0x10;
        }
    }
    };

    /// <summary>判断 <c>IsEnabled</c> 描述的条件是否成立。</summary>
    /// <param name="level">其类型与用途由方法签名决定。</param>
    /// <param name="type">类型标识。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline bool IsEnabled(SourceLevels level, TraceEventType type) noexcept
    {
        if (level == SourceLevels::Off)
        {
            return false;
        }
        if (level == SourceLevels::All)
        {
            return true;
        }
        Int32 mask = static_cast<Int32>(level);
        return (mask & TraceEventTypeExtensions::Bit(type)) != 0;
    }

    // ========================================================================
    //  TraceEventCache —— 事件发生的上下文（时间、线程、进程）
    // ========================================================================
    /// <summary>类型 <c>TraceEventCache</c>：职责与用法见下列公开成员。</summary>
    struct TraceEventCache
    {
        /// <summary>保存 <c>Timestamp</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime Timestamp;
        /// <summary>保存 <c>ThreadId</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 ThreadId;
        /// <summary>保存 <c>ProcessId</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 ProcessId;

        /// <summary>输出 <c>TraceEventCache</c> 对应的日志级别消息。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TraceEventCache() noexcept
            : ThreadId(0)
            , ProcessId(0)
        {}

        /// <summary>提供 <c>Capture</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static TraceEventCache Capture()
        {
            TraceEventCache cache;
            cache.Timestamp = Time::DateTime::Now();
#if defined(_WIN32)
            cache.ThreadId = static_cast<UInt64>(::GetCurrentThreadId());
            cache.ProcessId = static_cast<UInt32>(::GetCurrentProcessId());
#else
            cache.ThreadId = static_cast<UInt64>(::pthread_self());
            cache.ProcessId = static_cast<UInt32>(::getpid());
#endif
            return cache;
        }
    };

    // ========================================================================
    //  TraceListener
    // ========================================================================
    /// <summary>类型 <c>TraceListener</c>：职责与用法见下列公开成员。</summary>
    class TraceListener
    {
    private:
        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        String name;
        /// <summary>保存 <c>indentLevel</c> 的状态；类型与取值范围见声明。</summary>
        int indentLevel;

    protected:
        /// <summary>保存 <c>syncRoot</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex syncRoot;

        /// <summary>按当前缩进层级写出前缀</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteIndent()
        {
            for (int i = 0; i < indentLevel; ++i)
            {
                WriteCore("  ");
            }
        }

        /// <summary>子类覆写这个：真正的输出原语（无锁、无缩进）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void WriteCore(const char* text)
        {
            std::fputs(text, stderr);
        }

    public:
        /// <summary>输出 <c>TraceListener</c> 对应的日志级别消息。</summary>
        /// <param name="listenerName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TraceListener(String listenerName = String("TraceListener"))
            : name(std::move(listenerName))
            , indentLevel(0)
        {}

        /// <summary>提供 <c>~TraceListener</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~TraceListener() = default;

        /// <summary>构造 <c>TraceListener</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const TraceListener&amp;</c>。</param>
        TraceListener(const TraceListener&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        TraceListener& operator=(const TraceListener&) = delete;

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return name;
        }

        /// <summary>设置 <c>SetName</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetName(const String& value)
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            name = value;
        }

        /// <summary>提供 <c>IndentLevel</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] int IndentLevel() const noexcept
        {
            return indentLevel;
        }

        /// <summary>设置 <c>SetIndentLevel</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetIndentLevel(int level) noexcept
        {
            indentLevel = level < 0 ? 0 : level;
        }

        /// <summary>提供 <c>Indent</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Indent() noexcept
        {
            ++indentLevel;
        }

        /// <summary>提供 <c>Unindent</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Unindent() noexcept
        {
            if (indentLevel > 0)
            {
                --indentLevel;
            }
        }

        /// <summary>不带换行</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Write(const String& message)
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            WriteIndent();
            WriteCore(message.CStr());
        }

        /// <summary>带换行</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void WriteLine(const String& message)
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            WriteIndent();
            WriteCore(message.CStr());
            WriteCore("\n");
        }

        /// <summary>结构化事件：默认格式 "source [Type id]: message"</summary>
        virtual void TraceEvent(const TraceEventCache& cache, const String& source,
                                TraceEventType type, int id, const String& message)
        {
            (void)cache;
            StringBuilder builder;
            builder.Append(source.CStr(), source.Length());
            builder.Append(" [");
            builder.Append(TraceEventTypeExtensions::Name(type));
            builder.Append(' ');
            builder.Append(static_cast<Int64>(id));
            builder.Append("]: ");
            builder.Append(message.CStr(), message.Length());
            WriteLine(builder.ToString());
        }

        /// <summary>原始数据事件（默认按字符串处理）</summary>
        virtual void TraceData(const TraceEventCache& cache, const String& source,
                               TraceEventType type, int id, const String& data)
        {
            TraceEvent(cache, source, type, id, data);
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Flush()
        {}

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Close()
        {
            Flush();
        }
    };

    // ========================================================================
    //  DefaultTraceListener —— 送到平台调试器通道（Windows: OutputDebugString）
    // ========================================================================
    /// <summary>类型 <c>DefaultTraceListener</c>：职责与用法见下列公开成员。</summary>
    class DefaultTraceListener final : public TraceListener
    {
    protected:
        /// <summary>执行 <c>WriteCore</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteCore(const char* text) override
        {
            std::fputs(text, stderr);
#if defined(_WIN32)
            ::OutputDebugStringA(text);
#endif
        }

    public:
        /// <summary>提供 <c>DefaultTraceListener</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DefaultTraceListener()
            : TraceListener(String("Default"))
        {}
    };

    // ========================================================================
    //  ConsoleTraceListener —— 带颜色的控制台输出
    // ========================================================================
    /// <summary>类型 <c>ConsoleTraceListener</c>：职责与用法见下列公开成员。</summary>
    class ConsoleTraceListener final : public TraceListener
    {
    private:
        /// <summary>保存 <c>useErrorStream</c> 的状态；类型与取值范围见声明。</summary>
        bool useErrorStream;

    public:
        /// <summary>提供 <c>ConsoleTraceListener</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="toStandardError">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ConsoleTraceListener(bool toStandardError = false)
            : TraceListener(String("Console"))
            , useErrorStream(toStandardError)
        {}

        /// <summary>函数 <c>TraceEvent</c>：按参数完成对应操作。</summary>
        /// <param name="cache">输入参数 <c>cache</c>。</param>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="type">输入参数 <c>type</c>。</param>
        /// <param name="id">输入参数 <c>id</c>。</param>
        /// <param name="message">输入参数 <c>message</c>。</param>
        /// <returns>操作结果。</returns>
        void TraceEvent(const TraceEventCache& cache, const String& source,
                        TraceEventType type, int id, const String& message) override
        {
            (void)cache;
            StringBuilder builder;
            builder.Append('[');
            builder.Append(TraceEventTypeExtensions::Name(type));
            builder.Append("] ");
            builder.Append(source.CStr(), source.Length());
            builder.Append(": ");
            builder.Append(message.CStr(), message.Length());

            if (useErrorStream)
            {
                Runtime::Console::WriteErrorLine(builder.ToString());
                return;
            }

            switch (type)
            {
            case TraceEventType::Critical:
            case TraceEventType::Error:
                Runtime::Console::SetForegroundColor(Runtime::ConsoleColor::Red);
                break;
            case TraceEventType::Warning:
                Runtime::Console::SetForegroundColor(Runtime::ConsoleColor::Yellow);
                break;
            case TraceEventType::Start:
            case TraceEventType::Stop:
                Runtime::Console::SetForegroundColor(Runtime::ConsoleColor::Cyan);
                break;
            default:
                break;
            }
            Runtime::Console::WriteLine(builder.ToString());
            Runtime::Console::ResetColor();
            (void)id;
        }
    };

    // ========================================================================
    //  TextWriterTraceListener —— 追加写文件（路径为空时写 stdout）
    // ========================================================================
    /// <summary>类型 <c>TextWriterTraceListener</c>：职责与用法见下列公开成员。</summary>
    class TextWriterTraceListener final : public TraceListener
    {
    private:
        /// <summary>保存 <c>stream</c> 的状态；类型与取值范围见声明。</summary>
        IO::FileStream stream;
        /// <summary>保存 <c>ownsStream</c> 的状态；类型与取值范围见声明。</summary>
        bool ownsStream;

    protected:
        /// <summary>执行 <c>WriteCore</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteCore(const char* text) override
        {
            if (ownsStream && stream.IsOpen())
            {
                SizeType length = std::strlen(text);
                (void)stream.Write(text, length);
            }
            else
            {
                std::fputs(text, stdout);
            }
        }

    public:
        /// <summary>path 为空 → 输出到标准输出，方便临时打开</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TextWriterTraceListener(const String& path)
            : TraceListener(path.IsEmpty() ? String("Console.Out") : path)
            , ownsStream(false)
        {
            if (!path.IsEmpty())
            {
                ownsStream = stream.Open(path, "ab");
            }
        }

        /// <summary>提供 <c>~TextWriterTraceListener</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~TextWriterTraceListener() override
        {
            Close();
        }

        /// <summary>判断 <c>IsOpen</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return !ownsStream || stream.IsOpen();
        }

        /// <summary>立即落盘（flush 由调用方在关键点触发，避免每条日志一次 syscall）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Flush() override
        {
            std::fflush(stdout);
            if (ownsStream)
            {
                stream.Flush();
            }
        }

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close() override
        {
            if (ownsStream)
            {
                stream.Flush();
                stream.Close();
            }
            else
            {
                std::fflush(stdout);
            }
        }
    };

    // ========================================================================
    //  TraceSource
    // ========================================================================
    /// <summary>类型 <c>TraceSource</c>：职责与用法见下列公开成员。</summary>
    class TraceSource
    {
    private:
        /// <summary>保存 <c>sourceName</c> 的状态；类型与取值范围见声明。</summary>
        String sourceName;
        /// <summary>保存 <c>level</c> 的状态；类型与取值范围见声明。</summary>
        SourceLevels level;
        /// <summary>保存 <c>listeners</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<TraceListener*> listeners;
        /// <summary>保存 <c>syncRoot</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex syncRoot;

    public:
        /// <summary>输出 <c>TraceSource</c> 对应的日志级别消息。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="sourceLevel">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TraceSource(String name, SourceLevels sourceLevel = SourceLevels::Information)
            : sourceName(std::move(name))
            , level(sourceLevel)
        {}

        /// <summary>提供 <c>~TraceSource</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~TraceSource()
        {
            for (TraceListener* listener : listeners)
            {
                if (listener != nullptr)
                {
                    listener->Flush();
                    delete listener;
                }
            }
        }

        /// <summary>构造 <c>TraceSource</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const TraceSource&amp;</c>。</param>
        TraceSource(const TraceSource&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        TraceSource& operator=(const TraceSource&) = delete;

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return sourceName;
        }

        /// <summary>提供 <c>Level</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SourceLevels Level() const noexcept
        {
            return level;
        }

        /// <summary>设置 <c>SetLevel</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetLevel(SourceLevels value) noexcept
        {
            level = value;
        }

        /// <summary>注册监听器并移交所有权</summary>
        /// <param name="listener">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddListener(TraceListener* listener)
        {
            if (listener == nullptr)
            {
                return;
            }
            std::lock_guard<std::mutex> lock(syncRoot);
            listeners.PushBack(listener);
        }

        /// <summary>移除 <c>RemoveListener</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="listener">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool RemoveListener(TraceListener* listener)
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            for (SizeType i = 0; i < listeners.Count(); ++i)
            {
                if (listeners[i] == listener)
                {
                    listeners.Erase(listeners.Begin() + i);
                    delete listener;
                    return true;
                }
            }
            return false;
        }

        /// <summary>提供 <c>ListenerCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ListenerCount() const noexcept
        {
            return listeners.Count();
        }

        /// <summary>提供 <c>ShouldTrace</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="type">类型标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ShouldTrace(TraceEventType type) const noexcept
        {
            return IsEnabled(level, type);
        }

        /// <summary>输出 <c>TraceEvent</c> 对应的日志级别消息。</summary>
        /// <param name="type">类型标识。</param>
        /// <param name="id">外部标识符，用于在堆或表中稳定定位元素。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TraceEvent(TraceEventType type, int id, const String& message)
        {
            if (!ShouldTrace(type))
            {
                return;
            }
            TraceEventCache cache = TraceEventCache::Capture();

            // 复制指针列表再回调：监听器内部可能再次操作 TraceSource
            Collections::List<TraceListener*> snapshot;
            {
                std::lock_guard<std::mutex> lock(syncRoot);
                snapshot = listeners;
            }
            for (TraceListener* listener : snapshot)
            {
                if (listener != nullptr)
                {
                    listener->TraceEvent(cache, sourceName, type, id, message);
                }
            }
        }

        /// <summary>函数 <c>TraceEvent</c>：按参数完成对应操作。</summary>
        /// <param name="type">输入参数 <c>type</c>。</param>
        /// <param name="id">输入参数 <c>id</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <param name="arg4">输入参数 <c>...</c>。</param>
        /// <returns>操作结果。</returns>
        void TraceEvent(TraceEventType type, int id, const char* format, ...)
        {
            if (!ShouldTrace(type))
            {
                return;
            }
            char buffer[1024];
            va_list arguments;
            va_start(arguments, format);
            int written = std::vsnprintf(buffer, sizeof(buffer), format, arguments);
            va_end(arguments);
            if (written < 0)
            {
                return;
            }
            if (static_cast<SizeType>(written) >= sizeof(buffer))
            {
                written = static_cast<int>(sizeof(buffer)) - 1;
            }
            TraceEvent(type, id, String(buffer, static_cast<SizeType>(written)));
        }

        /// <summary>输出 <c>TraceInformation</c> 对应的日志级别消息。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TraceInformation(const String& message) { TraceEvent(TraceEventType::Information, 0, message); }
        /// <summary>输出 <c>TraceWarning</c> 对应的日志级别消息。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TraceWarning(const String& message) { TraceEvent(TraceEventType::Warning, 0, message); }
        /// <summary>输出 <c>TraceError</c> 对应的日志级别消息。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TraceError(const String& message) { TraceEvent(TraceEventType::Error, 0, message); }
        /// <summary>输出 <c>TraceVerbose</c> 对应的日志级别消息。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TraceVerbose(const String& message) { TraceEvent(TraceEventType::Verbose, 0, message); }

        /// <summary>Start/Stop 配对使用，便于在监听器里还原调用区间</summary>
        /// <param name="operation">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TraceStart(const String& operation)
        {
            TraceEvent(TraceEventType::Start, 1, operation);
        }

        /// <summary>输出 <c>TraceStop</c> 对应的日志级别消息。</summary>
        /// <param name="operation">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void TraceStop(const String& operation)
        {
            TraceEvent(TraceEventType::Stop, 2, operation);
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Flush()
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            for (TraceListener* listener : listeners)
            {
                if (listener != nullptr)
                {
                    listener->Flush();
                }
            }
        }
    };

    // ========================================================================
    //  Trace —— 全局静态门面（对应 System.Diagnostics.Trace）
    // ========================================================================
    /// <summary>类型 <c>Trace</c>：职责与用法见下列公开成员。</summary>
    class Trace final
    {
    private:
        /// <summary>
        /// 全局 source 的持有者：TraceSource 不可拷贝/移动（析构要 flush 监听器），
        /// 所以不能靠"构造后返回"来初始化，必须原地构造。
        /// </summary>
        struct GlobalHolder
        {
            /// <summary>保存 <c>Source</c> 的状态；类型与取值范围见声明。</summary>
            TraceSource Source;

            /// <summary>提供 <c>GlobalHolder</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            GlobalHolder()
                : Source(String("Trace"), SourceLevels::Information)
            {
                Source.AddListener(new DefaultTraceListener());
            }
        };

        /// <summary>inline 函数里的静态局部变量在整个进程内唯一（跨 TU 共享）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static TraceSource& GlobalSource()
        {
            static GlobalHolder holder;
            return holder.Source;
        }

    public:
        /// <summary>提供 <c>Source</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static TraceSource& Source() noexcept
        {
            return GlobalSource();
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteLine(const String& message)
        {
            GlobalSource().TraceEvent(TraceEventType::Information, 0, message);
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteLine(const char* message)
        {
            WriteLine(String(message));
        }

        /// <summary>执行 <c>WriteError</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteError(const String& message)
        {
            GlobalSource().TraceEvent(TraceEventType::Error, 0, message);
        }

        /// <summary>执行 <c>WriteWarning</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteWarning(const String& message)
        {
            GlobalSource().TraceEvent(TraceEventType::Warning, 0, message);
        }

        /// <summary>执行 <c>WriteInformation</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteInformation(const String& message)
        {
            GlobalSource().TraceEvent(TraceEventType::Information, 0, message);
        }

        /// <summary>执行 <c>WriteVerbose</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteVerbose(const String& message)
        {
            GlobalSource().TraceEvent(TraceEventType::Verbose, 0, message);
        }

        /// <summary>设置 <c>SetLevel</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SetLevel(SourceLevels level) noexcept
        {
            GlobalSource().SetLevel(level);
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Flush()
        {
            GlobalSource().Flush();
        }
    };
}  // namespace ASL::Diagnostics
