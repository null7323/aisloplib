#pragma once

// ============================================================================
//  ASL/Diagnostics/Activity.h
//  分布式跟踪的活动单元（对应 System.Diagnostics.Activity / ActivitySource）
//
//  作用
//  --------------------------------------------------------------------------
//  一次 Activity 表示"一段有时间区间的操作"：它带 128 位 TraceId、64 位 SpanId
//  与父 SpanId，三个 id 合起来就是 W3C Trace Context 的 traceparent 语义。
//  把活动树的 id 打给日志或 HTTP 头，就能把跨线程、跨进程的调用串成一条链。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. Current 用 thread_local 栈保存：同一线程可以嵌套 Start，Stop 时出栈，
//     退出作用域自动 Stop（RAII 包装见 ActivityScope）。
//  2. id 生成不依赖第三方库：TraceId 用 16 字节随机数，SpanId 用 8 字节随机数，
//     随机源是 Runtime::Random（非密码学用途，够用且无需系统调用）。
//  3. 默认不记录（IsRecording = false）时只维护 id 与时间，不收集 Tags，
//     避免在没接采集端时白付字符串哈希的代价。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Random.h"
#include "../String.h"
#include "../Time/DateTime.h"
#include "../Time/TimeSpan.h"

#include <array>
#include <atomic>
#include <mutex>

namespace ASL::Diagnostics
{
    /// <summary>活动 id 的随机源：每线程一个实例，生成 id 不需要加锁</summary>
    // ---- ActivityIdGenerator 的枚举/类型辅助 ----
    class ActivityIdGenerator
    {
    public:
    /// <summary>提供 <c>Random</c> 相关的功能；具体语义见实现。</summary>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline Runtime::Random& Random() noexcept
    {
        static thread_local Runtime::Random random;
        return random;
    }
    };

    // ========================================================================
    //  ActivityTraceId / ActivitySpanId
    // ========================================================================
    /// <summary>类型 <c>ActivitySpanId</c>：职责与用法见下列公开成员。</summary>
    class ActivitySpanId
    {
    private:
        std::array<Byte, 8> value{};

    public:
        /// <summary>提供 <c>ActivitySpanId</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ActivitySpanId() noexcept = default;

        /// <summary>全零表示"无父级"</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            for (Byte byte : value)
            {
                if (byte != 0)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>提供 <c>Bytes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const std::array<Byte, 8>& Bytes() const noexcept
        {
            return value;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToHexString() const
        {
            static constexpr char digits[] = "0123456789abcdef";
            char buffer[17];
            for (SizeType i = 0; i < 8; ++i)
            {
                buffer[i * 2] = digits[(value[i] >> 4) & 0x0F];
                buffer[i * 2 + 1] = digits[value[i] & 0x0F];
            }
            buffer[16] = '\0';
            return String(buffer, 16);
        }

        /// <summary>16 位十六进制串；非法长度或字符返回空 id</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static ActivitySpanId Parse(const String& text)
        {
            ActivitySpanId id;
            if (text.Length() != 16)
            {
                return id;
            }
            for (SizeType i = 0; i < 8; ++i)
            {
                int high = HexDigit(text[i * 2]);
                int low = HexDigit(text[i * 2 + 1]);
                if (high < 0 || low < 0)
                {
                    return ActivitySpanId();
                }
                id.value[i] = static_cast<Byte>((high << 4) | low);
            }
            return id;
        }

        /// <summary>构造并返回 <c>CreateId</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ActivitySpanId CreateId()
        {
            ActivitySpanId id;
            Runtime::Random& random = ActivityIdGenerator::Random();
            for (SizeType i = 0; i < 8; i += 4)
            {
                UInt32 chunk = static_cast<UInt32>(random.NextInt64() & 0xFFFFFFFFll);
                id.value[i] = static_cast<Byte>(chunk & 0xFF);
                id.value[i + 1] = static_cast<Byte>((chunk >> 8) & 0xFF);
                id.value[i + 2] = static_cast<Byte>((chunk >> 16) & 0xFF);
                id.value[i + 3] = static_cast<Byte>((chunk >> 24) & 0xFF);
            }
            return id;
        }

        /// <summary>提供 <c>HexDigit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static int HexDigit(char character) noexcept
        {
            if (character >= '0' && character <= '9')
            {
                return character - '0';
            }
            if (character >= 'a' && character <= 'f')
            {
                return character - 'a' + 10;
            }
            if (character >= 'A' && character <= 'F')
            {
                return character - 'A' + 10;
            }
            return -1;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const ActivitySpanId& other) const noexcept
        {
            return value == other.value;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const ActivitySpanId& other) const noexcept
        {
            return !(*this == other);
        }
    };

    /// <summary>类型 <c>ActivityTraceId</c>：职责与用法见下列公开成员。</summary>
    class ActivityTraceId
    {
    private:
        std::array<Byte, 16> value{};

    public:
        /// <summary>提供 <c>ActivityTraceId</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ActivityTraceId() noexcept = default;

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            for (Byte byte : value)
            {
                if (byte != 0)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>提供 <c>Bytes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const std::array<Byte, 16>& Bytes() const noexcept
        {
            return value;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToHexString() const
        {
            static constexpr char digits[] = "0123456789abcdef";
            char buffer[33];
            for (SizeType i = 0; i < 16; ++i)
            {
                buffer[i * 2] = digits[(value[i] >> 4) & 0x0F];
                buffer[i * 2 + 1] = digits[value[i] & 0x0F];
            }
            buffer[32] = '\0';
            return String(buffer, 32);
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ActivityTraceId Parse(const String& text)
        {
            ActivityTraceId id;
            if (text.Length() != 32)
            {
                return id;
            }
            for (SizeType i = 0; i < 16; ++i)
            {
                int high = ActivitySpanId::HexDigit(text[i * 2]);
                int low = ActivitySpanId::HexDigit(text[i * 2 + 1]);
                if (high < 0 || low < 0)
                {
                    return ActivityTraceId();
                }
                id.value[i] = static_cast<Byte>((high << 4) | low);
            }
            return id;
        }

        /// <summary>构造并返回 <c>CreateId</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ActivityTraceId CreateId()
        {
            ActivityTraceId id;
            Runtime::Random& random = ActivityIdGenerator::Random();
            for (SizeType i = 0; i < 16; i += 4)
            {
                UInt32 chunk = static_cast<UInt32>(random.NextInt64() & 0xFFFFFFFFll);
                id.value[i] = static_cast<Byte>(chunk & 0xFF);
                id.value[i + 1] = static_cast<Byte>((chunk >> 8) & 0xFF);
                id.value[i + 2] = static_cast<Byte>((chunk >> 16) & 0xFF);
                id.value[i + 3] = static_cast<Byte>((chunk >> 24) & 0xFF);
            }
            return id;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const ActivityTraceId& other) const noexcept
        {
            return value == other.value;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const ActivityTraceId& other) const noexcept
        {
            return !(*this == other);
        }
    };

    // ========================================================================
    //  状态与事件
    // ========================================================================
    /// <summary>类型 <c>ActivityStatusCode</c>：职责与用法见下列公开成员。</summary>
    enum class ActivityStatusCode : UInt8
    {
        /// <summary>枚举值 <c>Unset</c>。</summary>
        Unset = 0,
        /// <summary>枚举值 <c>Ok</c>。</summary>
        Ok = 1,
        /// <summary>枚举值 <c>Error</c>。</summary>
        Error = 2
    };

    /// <summary>类型 <c>ActivityEvent</c>：职责与用法见下列公开成员。</summary>
    struct ActivityEvent
    {
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        String Name;
        /// <summary>保存 <c>Timestamp</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime Timestamp;
        /// <summary>保存 <c>Tags</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<String, String> Tags;

        /// <summary>提供 <c>ActivityEvent</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ActivityEvent() = default;

        /// <summary>提供 <c>ActivityEvent</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ActivityEvent(String name)
            : Name(std::move(name))
            , Timestamp(Time::DateTime::UtcNow())
        {}
    };

    // ========================================================================
    //  Activity
    // ========================================================================
    /// <summary>类型 <c>Activity</c>：职责与用法见下列公开成员。</summary>
    class Activity
    {
    private:
        /// <summary>保存 <c>operationName</c> 的状态；类型与取值范围见声明。</summary>
        String operationName;
        /// <summary>保存 <c>traceId</c> 的状态；类型与取值范围见声明。</summary>
        ActivityTraceId traceId;
        /// <summary>保存 <c>spanId</c> 的状态；类型与取值范围见声明。</summary>
        ActivitySpanId spanId;
        /// <summary>保存 <c>parentSpanId</c> 的状态；类型与取值范围见声明。</summary>
        ActivitySpanId parentSpanId;
        /// <summary>保存 <c>parentId</c> 的状态；类型与取值范围见声明。</summary>
        String parentId;
        /// <summary>保存 <c>startTimeUtc</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime startTimeUtc;
        /// <summary>保存 <c>duration</c> 的状态；类型与取值范围见声明。</summary>
        Time::TimeSpan duration;
        /// <summary>保存 <c>recording</c> 的状态；类型与取值范围见声明。</summary>
        bool recording;
        /// <summary>保存 <c>stopped</c> 的状态；类型与取值范围见声明。</summary>
        bool stopped;
        /// <summary>保存 <c>status</c> 的状态；类型与取值范围见声明。</summary>
        ActivityStatusCode status;
        /// <summary>保存 <c>statusDescription</c> 的状态；类型与取值范围见声明。</summary>
        String statusDescription;
        /// <summary>保存 <c>tags</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<String, String> tags;
        /// <summary>保存 <c>events</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<ActivityEvent> events;
        /// <summary>保存 <c>previous</c> 的状态；类型与取值范围见声明。</summary>
        Activity* previous;

        /// <summary>每个线程的活动栈顶</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Activity*& CurrentSlot() noexcept
        {
            static thread_local Activity* current = nullptr;
            return current;
        }

    public:
        /// <summary>提供 <c>Activity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Activity() noexcept
            : startTimeUtc(Time::DateTime::UtcNow())
            , duration(Time::TimeSpan::Zero())
            , recording(false)
            , stopped(false)
            , status(ActivityStatusCode::Unset)
            , previous(nullptr)
        {}

        /// <summary>提供 <c>Activity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="isRecording">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Activity(String name, bool isRecording = false)
            : operationName(std::move(name))
            , traceId(ActivityTraceId::CreateId())
            , spanId(ActivitySpanId::CreateId())
            , startTimeUtc(Time::DateTime::UtcNow())
            , duration(Time::TimeSpan::Zero())
            , recording(isRecording)
            , stopped(false)
            , status(ActivityStatusCode::Unset)
            , previous(nullptr)
        {}

        // Activity 会被线程栈引用，禁止拷贝，避免"两个 Current"指向不同对象
        /// <summary>构造 <c>Activity</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Activity&amp;</c>。</param>
        Activity(const Activity&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Activity& operator=(const Activity&) = delete;

        /// <summary>提供 <c>~Activity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Activity() = default;

        // --------------------------------------------------------------------
        // 身份
        // --------------------------------------------------------------------
        /// <summary>提供 <c>OperationName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& OperationName() const noexcept
        {
            return operationName;
        }

        /// <summary>输出 <c>TraceId</c> 对应的日志级别消息。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const ActivityTraceId& TraceId() const noexcept
        {
            return traceId;
        }

        /// <summary>子活动继承父活动的 TraceId 时使用</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetTraceId(const ActivityTraceId& value) noexcept
        {
            traceId = value;
        }

        /// <summary>提供 <c>SpanId</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const ActivitySpanId& SpanId() const noexcept
        {
            return spanId;
        }

        /// <summary>提供 <c>ParentSpanId</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const ActivitySpanId& ParentSpanId() const noexcept
        {
            return parentSpanId;
        }

        /// <summary>设置 <c>SetParentSpanId</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetParentSpanId(const ActivitySpanId& value) noexcept
        {
            parentSpanId = value;
        }

        /// <summary>W3C 形式的活动 id："00-&lt;trace&gt;-&lt;span&gt;-&lt;flags&gt;"</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Id() const
        {
            StringBuilder builder;
            builder.Append("00-");
            builder.Append(traceId.ToHexString().CStr());
            builder.Append('-');
            builder.Append(spanId.ToHexString().CStr());
            builder.Append("-01");
            return builder.ToStringMove();
        }

        /// <summary>父活动的 id（无父级时为空）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& ParentId() const noexcept
        {
            return parentId;
        }

        /// <summary>设置 <c>SetParentId</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetParentId(const String& value)
        {
            parentId = value;
        }

        // --------------------------------------------------------------------
        // 时间与状态
        // --------------------------------------------------------------------
        /// <summary>提供 <c>StartTimeUtc</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Time::DateTime StartTimeUtc() const noexcept
        {
            return startTimeUtc;
        }

        /// <summary>提供 <c>Duration</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Time::TimeSpan Duration() const noexcept
        {
            if (!stopped)
            {
                return Time::DateTime::UtcNow() - startTimeUtc;
            }
            return duration;
        }

        /// <summary>判断 <c>IsRecording</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsRecording() const noexcept
        {
            return recording;
        }

        /// <summary>判断当前对象是否具有 <c>HasStopped</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasStopped() const noexcept
        {
            return stopped;
        }

        /// <summary>提供 <c>Status</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ActivityStatusCode Status() const noexcept
        {
            return status;
        }

        /// <summary>设置 <c>SetStatus</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="code">其类型与用途由方法签名决定。</param>
        /// <param name="description">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetStatus(ActivityStatusCode code, const String& description = String())
        {
            status = code;
            statusDescription = description;
        }

        /// <summary>提供 <c>StatusDescription</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& StatusDescription() const noexcept
        {
            return statusDescription;
        }

        /// <summary>设置 <c>SetTag</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetTag(const String& key, const String& value)
        {
            if (!recording)
            {
                return;
            }
            tags[key] = value;
        }

        /// <summary>提供 <c>Tags</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::Dictionary<String, String>& Tags() const noexcept
        {
            return tags;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="activityEvent">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddEvent(const ActivityEvent& activityEvent)
        {
            if (!recording)
            {
                return;
            }
            events.PushBack(activityEvent);
        }

        /// <summary>提供 <c>Events</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<ActivityEvent>& Events() const noexcept
        {
            return events;
        }

        // --------------------------------------------------------------------
        // 生命周期
        // --------------------------------------------------------------------
        /// <summary>设为当前活动，返回自身便于链式调用</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Activity* Start()
        {
            previous = CurrentSlot();
            CurrentSlot() = this;
            return this;
        }

        /// <summary>结束并出栈；重复调用安全</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Stop()
        {
            if (stopped)
            {
                return;
            }
            duration = Time::DateTime::UtcNow() - startTimeUtc;
            stopped = true;
            if (CurrentSlot() == this)
            {
                CurrentSlot() = previous;
            }
        }

        /// <summary>当前线程的活动（无则 nullptr）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Activity* Current() noexcept
        {
            return CurrentSlot();
        }

        /// <summary>显式设置当前活动（跨线程传递时用）</summary>
        /// <param name="activity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SetCurrent(Activity* activity) noexcept
        {
            CurrentSlot() = activity;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append(operationName.CStr(), operationName.Length());
            builder.Append(" [");
            builder.Append(Id().CStr());
            builder.Append("] ");
            builder.Append(static_cast<Int64>(Duration().TotalMilliseconds()));
            builder.Append(" ms");
            return builder.ToStringMove();
        }
    };

    /// <summary>RAII 包装：离开作用域自动 Stop，异常路径也安全</summary>
    class ActivityScope
    {
    private:
        /// <summary>保存 <c>activity</c> 的状态；类型与取值范围见声明。</summary>
        Activity* activity;

    public:
        /// <summary>提供 <c>ActivityScope</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ActivityScope(Activity* target) noexcept
            : activity(target)
        {
            if (activity != nullptr)
            {
                activity->Start();
            }
        }

        /// <summary>提供 <c>~ActivityScope</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~ActivityScope()
        {
            if (activity != nullptr)
            {
                activity->Stop();
            }
        }

        /// <summary>构造 <c>ActivityScope</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ActivityScope&amp;</c>。</param>
        ActivityScope(const ActivityScope&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ActivityScope& operator=(const ActivityScope&) = delete;

        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Activity* Get() const noexcept
        {
            return activity;
        }
    };

    // ========================================================================
    //  ActivitySource
    // ========================================================================
    /// <summary>类型 <c>ActivitySource</c>：职责与用法见下列公开成员。</summary>
    class ActivitySource
    {
    private:
        /// <summary>保存 <c>sourceName</c> 的状态；类型与取值范围见声明。</summary>
        String sourceName;
        /// <summary>保存 <c>sourceVersion</c> 的状态；类型与取值范围见声明。</summary>
        String sourceVersion;
        /// <summary>保存 <c>recording</c> 的状态；类型与取值范围见声明。</summary>
        bool recording;

    public:
        /// <summary>提供 <c>ActivitySource</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="version">其类型与用途由方法签名决定。</param>
        /// <param name="isRecording">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ActivitySource(String name, String version = String("1.0.0"), bool isRecording = true)
            : sourceName(std::move(name))
            , sourceVersion(std::move(version))
            , recording(isRecording)
        {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return sourceName;
        }

        /// <summary>提供 <c>Version</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Version() const noexcept
        {
            return sourceVersion;
        }

        /// <summary>判断当前对象是否具有 <c>HasListeners</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasListeners() const noexcept
        {
            return recording;
        }

        /// <summary>创建活动：自动继承当前活动的 TraceId 与 SpanId 作为父级</summary>
        /// <param name="operationName">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] Activity* StartActivity(const String& operationName)
        {
            Activity* parent = Activity::Current();
            Activity* created = new Activity(operationName, recording);
            if (parent != nullptr)
            {
                created->SetParentSpanId(parent->SpanId());
                created->SetParentId(parent->Id());
                // 子活动复用父活动的 TraceId：这是把调用串成一条链的关键
                created->SetTraceId(parent->TraceId());
            }
            return created;
        }

        /// <summary>提供 <c>StopActivity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="activity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void StopActivity(Activity* activity)
        {
            if (activity == nullptr)
            {
                return;
            }
            activity->Stop();
            delete activity;
        }
    };
}  // namespace ASL::Diagnostics
