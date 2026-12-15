#pragma once

// ============================================================================
//  ASL/Diagnostics/Tracing/EventSource.h
//  结构化事件源（对应 System.Diagnostics.Tracing）
//
//    EventLevel / EventKeywords / EventOpcode  —— 事件的级别 / 关键字 / 操作码
//    EventWrittenEventArgs                     —— 一次事件的载荷
//    EventListener                             —— 订阅者基类（OnEventWritten）
//    EventSource                               —— 事件源：按名字注册、按级别过滤
//    EventCounter                              —— 单调累加计数器（可被监听者读取）
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 事件源之间通过静态注册表联系：EventSource 注册自己（裸指针，不持有所有权），
//    EventListener 订阅后即可收到所有源的事件；
//  * 未启用（Enabled == false / 级别不够）时 WriteEvent 立即返回，
//    这条路径只有一次原子读，开销可以忽略；
//  * 没有共享指针：源与监听者的生命周期由调用方负责，注册表只做登记与摘除。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../Runtime/Guid.h"
#include "../../String.h"

#include <atomic>
#include <functional>
#include <mutex>
#include <utility>

namespace ASL::Diagnostics::Tracing
{
    // ========================================================================
    //  枚举
    // ========================================================================
    /// <summary>类型 <c>EventLevel</c>：职责与用法见下列公开成员。</summary>
    enum class EventLevel : UInt8
    {
        /// <summary>枚举值 <c>LogAlways</c>。</summary>
        LogAlways = 0,
        /// <summary>枚举值 <c>Critical</c>。</summary>
        Critical = 1,
        /// <summary>枚举值 <c>Error</c>。</summary>
        Error = 2,
        /// <summary>枚举值 <c>Warning</c>。</summary>
        Warning = 3,
        /// <summary>枚举值 <c>Informational</c>。</summary>
        Informational = 4,
        /// <summary>枚举值 <c>Verbose</c>。</summary>
        Verbose = 5
    };

    /// <summary>类型 <c>EventKeywords</c>：职责与用法见下列公开成员。</summary>
    enum class EventKeywords : UInt64
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>All</c>。</summary>
        All = 0xFFFFFFFFFFFFFFFFull
    };

    /// <summary>类型 <c>EventOpcode</c>：职责与用法见下列公开成员。</summary>
    enum class EventOpcode : UInt8
    {
        /// <summary>枚举值 <c>Info</c>。</summary>
        Info = 0,
        /// <summary>枚举值 <c>Start</c>。</summary>
        Start = 1,
        /// <summary>枚举值 <c>Stop</c>。</summary>
        Stop = 2,
        /// <summary>枚举值 <c>DataCollectionStart</c>。</summary>
        DataCollectionStart = 3,
        /// <summary>枚举值 <c>DataCollectionStop</c>。</summary>
        DataCollectionStop = 4,
        /// <summary>枚举值 <c>Extension</c>。</summary>
        Extension = 5,
        /// <summary>枚举值 <c>Reply</c>。</summary>
        Reply = 6,
        /// <summary>枚举值 <c>Resume</c>。</summary>
        Resume = 7,
        /// <summary>枚举值 <c>Suspend</c>。</summary>
        Suspend = 8,
        /// <summary>枚举值 <c>Send</c>。</summary>
        Send = 9,
        /// <summary>枚举值 <c>Receive</c>。</summary>
        Receive = 10
    };

    /// <summary>级别名称（日志输出时使用）</summary>
    class EventLevelExtensions
    {
    public:
        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const char* Name(EventLevel level) noexcept
        {
            switch (level)
            {
            case EventLevel::Critical: return "Critical";
            case EventLevel::Error: return "Error";
            case EventLevel::Warning: return "Warning";
            case EventLevel::Informational: return "Informational";
            case EventLevel::Verbose: return "Verbose";
            case EventLevel::LogAlways:
            default: return "LogAlways";
            }
        }
    };

    // ========================================================================
    //  EventWrittenEventArgs
    // ========================================================================
    /// <summary>类型 <c>EventWrittenEventArgs</c>：职责与用法见下列公开成员。</summary>
    class EventWrittenEventArgs
    {
    public:
        /// <summary>保存 <c>SourceName</c> 的状态；类型与取值范围见声明。</summary>
        String SourceName;
        /// <summary>保存 <c>EventName</c> 的状态；类型与取值范围见声明。</summary>
        String EventName;
        /// <summary>保存 <c>EventId</c> 的状态；类型与取值范围见声明。</summary>
        Int32 EventId;
        /// <summary>保存 <c>Level</c> 的状态；类型与取值范围见声明。</summary>
        EventLevel Level;
        /// <summary>保存 <c>Keywords</c> 的状态；类型与取值范围见声明。</summary>
        EventKeywords Keywords;
        /// <summary>保存 <c>Opcode</c> 的状态；类型与取值范围见声明。</summary>
        EventOpcode Opcode;
        /// <summary>保存 <c>Message</c> 的状态；类型与取值范围见声明。</summary>
        String Message;

        /// <summary>提供 <c>EventWrittenEventArgs</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        EventWrittenEventArgs()
            : EventId(0)
            , Level(EventLevel::Informational)
            , Keywords(EventKeywords::None)
            , Opcode(EventOpcode::Info)
        {}

        /// <summary>构造 <c>EventWrittenEventArgs</c>：按参数初始化实例。</summary>
        /// <param name="sourceName">输入参数 <c>sourceName</c>。</param>
        /// <param name="eventName">输入参数 <c>eventName</c>。</param>
        /// <param name="eventId">输入参数 <c>eventId</c>。</param>
        /// <param name="level">输入参数 <c>level</c>。</param>
        /// <param name="message">输入参数 <c>message</c>。</param>
        EventWrittenEventArgs(const String& sourceName, const String& eventName, Int32 eventId,
                              EventLevel level, const String& message)
            : SourceName(sourceName)
            , EventName(eventName)
            , EventId(eventId)
            , Level(level)
            , Keywords(EventKeywords::None)
            , Opcode(EventOpcode::Info)
            , Message(message)
        {}
    };

    class EventSource;

    // ========================================================================
    //  EventListener
    // ========================================================================
    class EventListener
    {
    private:
        /// <summary>保存 <c>enabled</c> 的状态；类型与取值范围见声明。</summary>
        bool enabled;

        /// <summary>提供 <c>RegistryMutex</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static std::mutex& RegistryMutex()
        {
            static std::mutex instance;
            return instance;
        }

        /// <summary>全局监听表：只保存裸指针，不接管生命周期</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Collections::List<EventListener*>& Registry()
        {
            static Collections::List<EventListener*> instance;
            return instance;
        }

        /// <summary>提供 <c>Snapshot</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Collections::List<EventListener*> Snapshot()
        {
            std::lock_guard<std::mutex> lock(RegistryMutex());
            return Registry();
        }

    public:
        /// <summary>提供 <c>EventListener</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        EventListener()
            : enabled(false)
        {}

        /// <summary>提供 <c>~EventListener</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~EventListener()
        {
            DisableEvents();
        }

        /// <summary>函数 <c>EventListener</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const EventListener&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        EventListener(const EventListener&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        EventListener& operator=(const EventListener&) = delete;

        /// <summary>订阅所有事件源</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnableEvents()
        {
            std::lock_guard<std::mutex> lock(RegistryMutex());
            if (enabled)
            {
                return;
            }
            Registry().PushBack(this);
            enabled = true;
        }

        /// <summary>提供 <c>DisableEvents</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DisableEvents()
        {
            std::lock_guard<std::mutex> lock(RegistryMutex());
            if (!enabled)
            {
                return;
            }
            Collections::List<EventListener*>& registry = Registry();
            for (SizeType i = 0; i < registry.Count(); ++i)
            {
                if (registry[i] == this)
                {
                    registry.Erase(registry.Begin() + i);
                    break;
                }
            }
            enabled = false;
        }

        /// <summary>判断 <c>IsEnabled</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEnabled() const noexcept
        {
            return enabled;
        }

        /// <summary>订阅者覆写此函数处理事件；异常不会影响事件源</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        virtual void OnEventWritten(const EventWrittenEventArgs& args)
        {
            (void)args;
        }

        /// <summary>广播给所有已启用的监听者（供 EventSource 调用）</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static void Dispatch(const EventWrittenEventArgs& args)
        {
            Collections::List<EventListener*> listeners = Snapshot();
            for (EventListener* listener : listeners)
            {
                if (listener == nullptr)
                {
                    continue;
                }
                try
                {
                    listener->OnEventWritten(args);
                }
                catch (...)
                {
                    // 监听者抛出的异常不能影响业务线程
                }
            }
        }
    };

    // ========================================================================
    //  EventSource
    // ========================================================================
    /// <summary>类型 <c>EventSource</c>：职责与用法见下列公开成员。</summary>
    class EventSource
    {
    private:
        /// <summary>保存 <c>sourceName</c> 的状态；类型与取值范围见声明。</summary>
        String sourceName;
        /// <summary>保存 <c>sourceId</c> 的状态；类型与取值范围见声明。</summary>
        Runtime::Guid sourceId;
        /// <summary>保存 <c>minimumLevel</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<UInt8> minimumLevel;

    public:
        /// <summary>提供 <c>EventSource</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit EventSource(const String& name)
            : sourceName(name)
            , sourceId(Runtime::Guid::NewGuid())
            , minimumLevel(static_cast<UInt8>(EventLevel::Informational))
        {}

        /// <summary>提供 <c>~EventSource</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~EventSource() = default;

        /// <summary>构造 <c>EventSource</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const EventSource&amp;</c>。</param>
        EventSource(const EventSource&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        EventSource& operator=(const EventSource&) = delete;

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return sourceName;
        }

        /// <summary>提供 <c>Id</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Runtime::Guid& Id() const noexcept
        {
            return sourceId;
        }

        /// <summary>打开事件：低于 level 的事件会被直接丢弃</summary>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnableEvents(EventLevel level = EventLevel::Informational) noexcept
        {
            minimumLevel.store(static_cast<UInt8>(level), std::memory_order_release);
        }

        /// <summary>提供 <c>DisableEvents</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DisableEvents() noexcept
        {
            minimumLevel.store(static_cast<UInt8>(EventLevel::LogAlways), std::memory_order_release);
        }

        /// <summary>提供 <c>Level</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] EventLevel Level() const noexcept
        {
            return static_cast<EventLevel>(minimumLevel.load(std::memory_order_acquire));
        }

        /// <summary>该级别的事件是否会被输出（热路径上只有一次原子读）</summary>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsEnabled(EventLevel level = EventLevel::Informational) const noexcept
        {
            return static_cast<UInt8>(level) <= minimumLevel.load(std::memory_order_relaxed);
        }

        // --------------------------------------------------------------------
        // 写入
        // --------------------------------------------------------------------
        /// <summary>执行 <c>WriteEvent</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="eventId">其类型与用途由方法签名决定。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteEvent(Int32 eventId, const String& message)
        {
            WriteEvent(eventId, EventLevel::Informational, String(), message);
        }

        /// <summary>函数 <c>WriteEvent</c>：按参数完成对应操作。</summary>
        /// <param name="eventId">输入参数 <c>eventId</c>。</param>
        /// <param name="level">输入参数 <c>level</c>。</param>
        /// <param name="eventName">输入参数 <c>eventName</c>。</param>
        /// <param name="message">输入参数 <c>message</c>。</param>
        /// <returns>操作结果。</returns>
        void WriteEvent(Int32 eventId, EventLevel level, const String& eventName,
                        const String& message)
        {
            if (!IsEnabled(level))
            {
                return;
            }
            EventWrittenEventArgs args(sourceName, eventName.IsEmpty() ? String("Event") : eventName,
                                       eventId, level, message);
            EventListener::Dispatch(args);
        }

        /// <summary>执行 <c>WriteEvent</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="eventId">其类型与用途由方法签名决定。</param>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteEvent(Int32 eventId, EventLevel level, const String& message)
        {
            WriteEvent(eventId, level, String(), message);
        }
    };

    // ========================================================================
    //  EventCounter —— 单调累加计数器
    // ========================================================================
    /// <summary>类型 <c>EventCounter</c>：职责与用法见下列公开成员。</summary>
    class EventCounter
    {
    private:
        /// <summary>保存 <c>counterName</c> 的状态；类型与取值范围见声明。</summary>
        String counterName;
        /// <summary>保存 <c>owner</c> 的状态；类型与取值范围见声明。</summary>
        EventSource* owner;
        /// <summary>保存 <c>total</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<Int64> total;
        /// <summary>保存 <c>observations</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<Int64> observations;

    public:
        /// <summary>提供 <c>EventCounter</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        EventCounter(const String& name, EventSource& source) noexcept
            : counterName(name)
            , owner(&source)
            , total(0)
            , observations(0)
        {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return counterName;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(Int64 value = 1) noexcept
        {
            total.fetch_add(value, std::memory_order_relaxed);
            observations.fetch_add(1, std::memory_order_relaxed);
        }

        /// <summary>提供 <c>Total</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Int64 Total() const noexcept
        {
            return total.load(std::memory_order_relaxed);
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int64 Count() const noexcept
        {
            return observations.load(std::memory_order_relaxed);
        }

        /// <summary>提供 <c>Mean</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double Mean() const noexcept
        {
            Int64 count = observations.load(std::memory_order_relaxed);
            return count == 0 ? 0.0 : static_cast<double>(total.load(std::memory_order_relaxed)) /
                                          static_cast<double>(count);
        }

        /// <summary>把当前值作为一次事件写入所属事件源</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteMetric()
        {
            if (owner == nullptr || !owner->IsEnabled(EventLevel::Informational))
            {
                return;
            }
            StringBuilder builder;
            builder.Append(counterName.CStr(), counterName.Length());
            builder.Append(" total=");
            builder.Append(Total());
            builder.Append(" count=");
            builder.Append(Count());
            owner->WriteEvent(0, EventLevel::Informational, String("EventCounter"),
                              builder.ToString());
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            total.store(0, std::memory_order_relaxed);
            observations.store(0, std::memory_order_relaxed);
        }
    };
}  // namespace ASL::Diagnostics::Tracing
