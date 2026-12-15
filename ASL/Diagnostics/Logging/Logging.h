#pragma once

// ============================================================================
//  ASL/Diagnostics/Logging/Logging.h
//  日志（对应 Microsoft.Extensions.Logging 的核心形状）
//
//  结构
//  --------------------------------------------------------------------------
//    LogLevel       —— Trace / Debug / Information / Warning / Error / Critical / None
//    LogRecord      —— 一条日志（级别、分类、消息、时间戳、线程 id、异常文本）
//    ILogSink       —— 输出目标（控制台 / 文件 / 调试器 / 自定义）
//    ILogger        —— 写日志的入口，按分类创建
//    LoggerFactory  —— 组装：注册 sink、设置最低级别、创建 logger
//    AsyncLogSink   —— 把同步 sink 包成"后台线程 + 队列"，业务线程不阻塞
//
//  设计取舍
//  --------------------------------------------------------------------------
//    * sink 用抽象基类而不是 Delegate：需要在析构时 Flush / 停止线程；
//    * 级别过滤在 Logger 里做一次，sink 不再重复判断（避免重复字符串拼接）；
//    * 文件 sink 按大小轮转，保留 maxFiles 份历史（path.1 最新）；
//    * 全部接口线程安全：sink 内部各自加锁，工厂的注册表改动也在锁内。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Delegate.h"
#include "../../Core/Types.h"
#include "../../IO/Directory.h"
#include "../../IO/File.h"
#include "../../IO/Path.h"
#include "../../Runtime/Console.h"
#include "../../String.h"
#include "../../Threading/ConcurrentQueue.h"
#include "../../Time/DateTime.h"

#include <atomic>
#include <cstdio>
#include <mutex>
#include <thread>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../../Internal/WindowsAnsiMapping.h"
#else
    #include <unistd.h>
#endif

namespace ASL::Diagnostics::Logging
{
    // ========================================================================
    //  LogLevel
    // ========================================================================
    /// <summary>
    /// 日志严重级别，数值从 0 递增到 6，因此可以直接用 <c>&gt;=</c> 与最低级别比较来做阈值过滤。
    /// </summary>
    /// <remarks>
    /// Trace 最啰嗦、Critical 最严重；None 不是一个真实的日志级别，而是"关闭输出"的哨兵值——
    /// 它大于所有级别，把它设为最低级别时不会放过任何记录。数值与 .NET 的 <c>Microsoft.Extensions.Logging.LogLevel</c> 一致。
    /// </remarks>
    enum class LogLevel : UInt8
    {
        /// <summary>枚举值 <c>Trace</c>。</summary>
        Trace = 0,
        /// <summary>枚举值 <c>Debug</c>。</summary>
        Debug = 1,
        /// <summary>枚举值 <c>Information</c>。</summary>
        Information = 2,
        /// <summary>枚举值 <c>Warning</c>。</summary>
        Warning = 3,
        /// <summary>枚举值 <c>Error</c>。</summary>
        Error = 4,
        /// <summary>枚举值 <c>Critical</c>。</summary>
        Critical = 5,
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 6
    };

    /// <summary>固定宽度的级别名（便于列对齐）</summary>
    // ---- LogLevelExtensions 的枚举/类型辅助 ----
    /// <summary>级别到"定宽名字"与"控制台颜色"的静态映射，供所有 sink 共用，避免各处重复 switch。</summary>
    class LogLevelExtensions
    {
    public:
    /// <summary>取级别的定宽名字，宽度固定 5 个字符，便于多行日志的方括号列对齐。</summary>
    /// <param name="level">任意级别；越界值（不是合法的 LogLevel 枚举值）会落到 default 分支。</param>
    /// <returns>静态存储期的常量字符串，不需要释放：TRACE / DEBUG / INFO （含补位空格）/ WARN  / ERROR / FATAL / NONE ；越界值返回 <c>?????</c>。</returns>
    /// <remarks>
    /// 与 .NET 的三字母缩写不同：这里 Error 显示为 ERROR、Critical 显示为 FATAL，
    /// 后者更贴近运维直觉，但按名字匹配日志时要注意这一点。
    /// </remarks>
    [[nodiscard]] static inline const char* Name(LogLevel level) noexcept
    {
        switch (level)
        {
        case LogLevel::Trace: return "TRACE";
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Information: return "INFO ";
        case LogLevel::Warning: return "WARN ";
        case LogLevel::Error: return "ERROR";
        case LogLevel::Critical: return "FATAL";
        case LogLevel::None: return "NONE ";
        default: return "?????";
        }
    }

    /// <summary>给级别挑一个控制台前景色：越严重越显眼（黄-红-品红），Trace 用暗灰以免刷屏。</summary>
    /// <param name="level">任意级别；越界值落到 default 分支。</param>
    /// <returns>ConsoleColor 枚举值：Trace=DarkGray、Debug=Gray、Information=White、Warning=Yellow、Error=Red、Critical=Magenta，其余 Gray。</returns>
    /// <remarks>只映射颜色、不写控制台；实际着色由 ConsoleLogSink 在 useColor 为 true 时完成。</remarks>
    [[nodiscard]] static inline Runtime::ConsoleColor Color(LogLevel level) noexcept
    {
        switch (level)
        {
        case LogLevel::Trace: return Runtime::ConsoleColor::DarkGray;
        case LogLevel::Debug: return Runtime::ConsoleColor::Gray;
        case LogLevel::Information: return Runtime::ConsoleColor::White;
        case LogLevel::Warning: return Runtime::ConsoleColor::Yellow;
        case LogLevel::Error: return Runtime::ConsoleColor::Red;
        case LogLevel::Critical: return Runtime::ConsoleColor::Magenta;
        default: return Runtime::ConsoleColor::Gray;
        }
    }
    };

    namespace Implementation
    {
        /// <summary>取当前线程的标识，写入 LogRecord 以便排查并发问题。</summary>
        /// <returns>Windows 下是 GetCurrentThreadId 的 DWORD；POSIX 下是 pthread_self 的整数值（两者都只保证进程内唯一，不保证跨平台可读）。</returns>
        /// <remarks>无锁、无分配；POSIX 上把 pthread_t 强转成 UInt64 在部分平台可能损失精度，仅作日志用途。</remarks>
        [[nodiscard]] inline UInt64 CurrentThreadId() noexcept
        {
#if defined(_WIN32)
            return static_cast<UInt64>(::GetCurrentThreadId());
#else
            return static_cast<UInt64>(::pthread_self());
#endif
        }

        /// <summary>把无符号整数以十进制写入 builder，左补 '0' 到指定宽度（用于时间戳与线程 id）。</summary>
        /// <param name="builder">接收输出的构建器，追加写入。</param>
        /// <param name="value">要格式化的非负整数。</param>
        /// <param name="width">最小总宽度；实际位数已超过宽度时原样输出（不截断）。</param>
        /// <remarks>缓冲区固定 24 字节，足够容纳 UInt64 的 20 位十进制；snprintf 失败时静默返回，不写任何内容。</remarks>
        inline void AppendPadded(StringBuilder& builder, UInt64 value, int width)
        {
            char buffer[24];
            int written = std::snprintf(buffer, sizeof(buffer), "%llu",
                                        static_cast<unsigned long long>(value));
            if (written < 0)
            {
                return;
            }
            for (int i = written; i < width; ++i)
            {
                builder.Append('0');
            }
            builder.Append(buffer, static_cast<SizeType>(written));
        }
    }  // namespace Implementation

    // ========================================================================
    //  LogRecord
    // ========================================================================
    /// <summary>类型 <c>LogRecord</c>：职责与用法见下列公开成员。</summary>
    struct LogRecord
    {
        /// <summary>本条日志的严重级别，用于过滤与着色。</summary>
        LogLevel Level;
        /// <summary>分类名（通常为类型名或模块名），可空；为空时格式化输出会省略分类方括号。</summary>
        String Category;
        /// <summary>已格式化好的消息正文（本库不做消息模板与参数替换）。</summary>
        String Message;
        /// <summary>记录创建时刻的本地时间；默认构造时为 DateTime 的零值。</summary>
        Time::DateTime Timestamp;
        /// <summary>创建该记录的线程标识；默认构造时为 0。</summary>
        UInt64 ThreadId;

        /// <summary>占位构造：级别取 Information，时间戳与线程 id 留空，供后台线程复用对象再逐字段赋值。</summary>
        LogRecord() noexcept
            : Level(LogLevel::Information)
            , ThreadId(0)
        {}

        /// <summary>常用构造：填好级别、分类与消息，并自动打上当前本地时间与当前线程 id。</summary>
        /// <param name="level">严重级别；None 也会被原样保存，但 Logger 不会发出 None 的记录。</param>
        /// <param name="category">分类名，按值移动进来，可为空串。</param>
        /// <param name="message">消息正文，按值移动进来；不追加换行，换行由 sink 负责。</param>
        LogRecord(LogLevel level, String category, String message)
            : Level(level)
            , Category(std::move(category))
            , Message(std::move(message))
            , Timestamp(Time::DateTime::Now())
            , ThreadId(Implementation::CurrentThreadId())
        {}
    };

    // ========================================================================
    //  ILogSink
    // ========================================================================
    /// <summary>类型 <c>ILogSink</c>：职责与用法见下列公开成员。</summary>
    class ILogSink
    {
    public:
        /// <summary>构造函数，无状态；子类不应依赖构造期做 I/O（文件 sink 自己在构造里打开文件）。</summary>
        ILogSink() = default;
        /// <summary>禁止拷贝：sink 通常持有互斥量与文件句柄，拷贝会把它们复制成两份。</summary>
        ILogSink(const ILogSink&) = delete;
        /// <summary>禁止拷贝赋值，理由同拷贝构造。</summary>
        ILogSink& operator=(const ILogSink&) = delete;

        /// <summary>虚析构：派生 sink 需要在析构里关闭文件或 join 后台线程，必须通过基类指针删除。</summary>
        virtual ~ILogSink() = default;

        /// <summary>写一条日志；实现必须自行保证线程安全</summary>
        /// <param name="record">已构造好的日志记录（级别、分类、消息、时间戳、线程 id）；只读，sink 不应修改。</param>
        /// <remarks>
        /// Logger 在持锁状态下依次调用各 sink，因此实现里不要回调 Logger / LoggerFactory（std::mutex 不可重入，会死锁）；
        /// 也不要做长时间阻塞操作——需要重 I/O 时套一层 AsyncLogSink。
        /// </remarks>
        virtual void Write(const LogRecord& record) = 0;

        /// <summary>把缓冲刷到目的地（默认无事可做）</summary>
        /// <remarks>默认实现为空；文件 sink 调用 fflush，异步 sink 转发给被包装的 sink。LoggerFactory 析构时会调一次。</remarks>
        virtual void Flush()
        {}

        /// <summary>便于调试的名字</summary>
        /// <returns>静态字符串，用于诊断输出（如 "console" / "file" / "async"）；基类默认返回 "sink"。</returns>
        [[nodiscard]] virtual const char* Name() const noexcept
        {
            return "sink";
        }
    };

    // ========================================================================
    //  默认格式化：2026-11-01 13:38:37.123 [INFO ] [Category] message
    // ========================================================================
    /// <summary>类型 <c>LogFormatter</c>：职责与用法见下列公开成员。</summary>
    class LogFormatter
    {
    public:
        /// <summary>配置默认格式化样式；两个开关都只影响本对象，可安全地在多线程间共享（Format 只读）。</summary>
        /// <param name="includeTimestamp">true（默认）在行首输出 <c>yyyy-MM-dd HH:mm:ss.fff</c>。</param>
        /// <param name="includeThread">true 在分类之后输出 <c>[t&lt;线程id&gt;]</c>；默认 false，减少行宽。</param>
        explicit LogFormatter(bool includeTimestamp = true, bool includeThread = false) noexcept
            : timestamp(includeTimestamp)
            , thread(includeThread)
        {}

        /// <summary>把一条日志渲染成单行文本，顺序为：时间戳 → [级别] → [分类] → [线程] → 消息。</summary>
        /// <param name="record">要格式化的记录；只读，不会被修改。</param>
        /// <returns>不含换行的单行字符串（换行由各 sink 追加）；分类为空时跳过分类方括号。</returns>
        /// <remarks>纯函数、无锁、无 I/O；每次调用分配一个 StringBuilder，按消息长度线性耗时。</remarks>
        [[nodiscard]] String Format(const LogRecord& record) const
        {
            StringBuilder builder;

            if (timestamp)
            {
                const Time::DateTime& moment = record.Timestamp;
                Implementation::AppendPadded(builder, static_cast<UInt64>(moment.Year()), 4);
                builder.Append('-');
                Implementation::AppendPadded(builder, moment.Month(), 2);
                builder.Append('-');
                Implementation::AppendPadded(builder, moment.Day(), 2);
                builder.Append(' ');
                Implementation::AppendPadded(builder, moment.Hour(), 2);
                builder.Append(':');
                Implementation::AppendPadded(builder, moment.Minute(), 2);
                builder.Append(':');
                Implementation::AppendPadded(builder, moment.Second(), 2);
                builder.Append('.');
                Implementation::AppendPadded(builder, moment.Millisecond(), 3);
                builder.Append(' ');
            }

            builder.Append('[');
            builder.Append(LogLevelExtensions::Name(record.Level));
            builder.Append(']');
            builder.Append(' ');

            if (!record.Category.IsEmpty())
            {
                builder.Append('[');
                builder.Append(record.Category);
                builder.Append(']');
                builder.Append(' ');
            }

            if (thread)
            {
                builder.Append("[t");
                Implementation::AppendPadded(builder, record.ThreadId, 1);
                builder.Append("] ");
            }

            builder.Append(record.Message);
            return builder.ToStringMove();
        }

    private:
        /// <summary>是否在行首输出时间戳；构造时设定，之后不变。</summary>
        bool timestamp;
        /// <summary>是否输出线程 id 字段；构造时设定，默认关闭。</summary>
        bool thread;
    };

    // ========================================================================
    //  ConsoleLogSink
    // ========================================================================
    /// <summary>类型 <c>ConsoleLogSink</c>：职责与用法见下列公开成员。</summary>
    class ConsoleLogSink : public ILogSink
    {
    private:
        /// <summary>串行化写控制台，避免多线程输出交错、以及前景色被别的线程中途改掉。</summary>
        std::mutex mutex;
        /// <summary>行格式化器，使用默认样式（带时间戳、不带线程 id）。</summary>
        LogFormatter formatter;
        /// <summary>是否按级别给整行着色；false 时只写文本，适合重定向到文件或 CI。</summary>
        bool useColor;

    public:
        /// <summary>创建控制台 sink；构造后即可直接 Write，不需要额外初始化。</summary>
        /// <param name="color">true（默认）按级别切换前景色并在写完后复位；false 输出纯文本。</param>
        explicit ConsoleLogSink(bool color = true)
            : useColor(color)
        {}

        /// <summary>格式化一行并写到标准输出（WriteLine 自动换行），可选着色。</summary>
        /// <param name="record">要输出的记录；只读取，不修改。</param>
        /// <remarks>线程安全（内部持锁）。注意本函数在 Logger 的锁内被调用，因此不要在这里写日志或调用 LoggerFactory。</remarks>
        void Write(const LogRecord& record) override
        {
            String line = formatter.Format(record);

            std::lock_guard<std::mutex> guard(mutex);
            if (useColor)
            {
                Runtime::Console::SetForegroundColor(LogLevelExtensions::Color(record.Level));
            }
            Runtime::Console::WriteLine(line);
            if (useColor)
            {
                Runtime::Console::ResetColor();
            }
        }

        /// <summary>sink 名字。</summary>
        /// <returns>固定返回 <c>console</c>。</returns>
        [[nodiscard]] const char* Name() const noexcept override
        {
            return "console";
        }
    };

    // ========================================================================
    //  FileLogSink —— 追加写入，按大小轮转
    // ========================================================================
    /// <summary>类型 <c>FileLogSink</c>：职责与用法见下列公开成员。</summary>
    class FileLogSink : public ILogSink
    {
    private:
        /// <summary>串行化写入与轮转，保证同一行不会被两个线程交叉写入。</summary>
        std::mutex mutex;
        /// <summary>行格式化器，使用默认样式（带时间戳、不带线程 id）。</summary>
        LogFormatter formatter;
        /// <summary>目标文件路径；轮转产生的历史文件是本路径加 <c>.1</c>、<c>.2</c> 后缀。</summary>
        String path;
        /// <summary>单个文件的字节上限；&lt;= 0 表示永不轮转（文件可以无限增长）。</summary>
        Int64 maximumBytes;
        /// <summary>历史文件份数，构造时已保证 &gt;= 1；轮转保留 path.1 ~ path.N，path.1 最新。</summary>
        int maximumFiles;
        /// <summary>当前文件已写入的字节数，打开已有文件时由文件长度初始化。</summary>
        Int64 currentBytes;
        /// <summary>文件句柄；nullptr 表示尚未打开或打开失败，Write 时会尝试重开。</summary>
        std::FILE* handle;

        /// <summary>关闭句柄（若有）并置空；调用方必须已持 mutex，析构路径下也安全。</summary>
        /// <remarks>不抛异常（noexcept）；fclose 的返回值被忽略，落盘失败无法从这里感知。</remarks>
        void CloseNoLock() noexcept
        {
            if (handle != nullptr)
            {
                std::fclose(handle);
                handle = nullptr;
            }
        }

        /// <summary>以追加方式打开文件。MSVC 把 fopen 标为不安全，改用 fopen_s。</summary>
        /// <param name="fileName">以 UTF-8 单字节解释的文件路径，必须已是窄字符串；不做编码转换。</param>
        /// <returns>成功时返回可写句柄（追加模式），失败（目录不存在、无权限、被占用）返回 nullptr，不抛异常。</returns>
        [[nodiscard]] static std::FILE* OpenAppend(const char* fileName)
        {
#if defined(_MSC_VER)
            std::FILE* file = nullptr;
            if (::fopen_s(&file, fileName, "ab") != 0)
            {
                return nullptr;
            }
            return file;
#else
            return std::fopen(fileName, "ab");
#endif
        }

        /// <summary>打开目标文件并把 currentBytes 初始化为已有文件长度；调用方必须已持 mutex。</summary>
        /// <returns>true 表示句柄就绪；false 表示打开失败（此时 handle 为 nullptr，currentBytes 不变）。</returns>
        /// <remarks>追加模式下用 fseek/ftell 求长度；fseek 失败时把 currentBytes 视为 0，后续轮转判断会偏乐观。</remarks>
        [[nodiscard]] bool OpenNoLock()
        {
            handle = OpenAppend(path.CStr());
            if (handle == nullptr)
            {
                return false;
            }

            // 追加模式下 ftell 给出的就是已有长度
            if (std::fseek(handle, 0, SEEK_END) == 0)
            {
                long position = std::ftell(handle);
                currentBytes = position > 0 ? static_cast<Int64>(position) : 0;
            }
            else
            {
                currentBytes = 0;
            }
            return true;
        }

        /// <summary>轮转：path.(n-1) -&gt; path.n ... path -&gt; path.1，然后重新打开 path</summary>
        /// <remarks>
        /// 调用方必须已持 mutex 且已关闭句柄（函数开头会再关一次）。
        /// 逐级覆盖：目标文件先删除再移动，因此 path.N 的旧内容会被丢弃；
        /// 移动或删除失败被静默忽略（文件被别的进程占用时会退化，不报错）。
        /// </remarks>
        void RotateNoLock()
        {
            CloseNoLock();

            for (int index = maximumFiles - 1; index >= 1; --index)
            {
                String from = NumberedPath(index);
                String to = NumberedPath(index + 1);
                if (IO::File::Exists(from))
                {
                    (void)IO::File::Delete(to);
                    (void)IO::File::Move(from, to);
                }
            }

            String first = NumberedPath(1);
            if (IO::File::Exists(path))
            {
                (void)IO::File::Delete(first);
                (void)IO::File::Move(path, first);
            }

            currentBytes = 0;
            (void)OpenNoLock();
        }

        /// <summary>拼出第 index 份历史文件的路径，规则是 <c>path.&lt;index&gt;</c>（不补零，故按字符串排序不是时间序）。</summary>
        /// <param name="index">历史文件序号，从 1 开始；1 表示最近一次轮转出来的文件。</param>
        /// <returns>新建的字符串，如 <c>logs/app.log.3</c>；不做存在性检查。</returns>
        [[nodiscard]] String NumberedPath(int index) const
        {
            StringBuilder builder;
            builder.Append(path);
            builder.Append('.');
            builder.Append(static_cast<Int64>(index));
            return builder.ToStringMove();
        }

    public:
        /// <summary>maximumBytes &lt;= 0 表示不轮转；maximumFiles 至少为 1</summary>
        /// <param name="filePath">目标文件路径；父目录不存在时会尝试逐级创建（创建失败则后续写入被静默丢弃）。</param>
        /// <param name="maximumBytes">单文件字节上限，默认 10 MB；&lt;= 0 表示永不轮转。单位是写入字节数，含行尾换行。</param>
        /// <param name="maximumFiles">保留的历史份数，默认 5；小于 1 会被夹到 1。</param>
        /// <remarks>构造时即打开文件（失败也不抛异常，只是 Write 时什么都不会落盘）；追加模式下不会截断已有内容。</remarks>
        FileLogSink(const String& filePath, Int64 maximumBytes = 10 * 1024 * 1024, int maximumFiles = 5)
            : path(filePath)
            , maximumBytes(maximumBytes)
            , maximumFiles(maximumFiles < 1 ? 1 : maximumFiles)
            , currentBytes(0)
            , handle(nullptr)
        {
            String directory = IO::Path::GetDirectoryName(path);
            if (!directory.IsEmpty() && !IO::Directory::Exists(directory))
            {
                (void)IO::Directory::CreateDirectory(directory);
            }
            (void)OpenNoLock();
        }

        /// <summary>析构时持锁关闭文件句柄；未写入的数据依赖此前的 fflush（Write 每次都会刷）。</summary>
        ~FileLogSink() override
        {
            std::lock_guard<std::mutex> guard(mutex);
            CloseNoLock();
        }

        /// <summary>格式化并追加一行（自带换行），必要时先轮转；句柄丢失时会尝试重新打开。</summary>
        /// <param name="record">要写入的记录；只读取，不修改。</param>
        /// <remarks>
        /// 线程安全（内部持锁），每行一次 fwrite + fflush，因此吞吐受磁盘延迟限制——高频场景请套 AsyncLogSink。
        /// 打开失败或写入失败都静默忽略，不会抛异常，也不会重试。
        /// </remarks>
        void Write(const LogRecord& record) override
        {
            String line = formatter.Format(record);
            String withNewline = line + String("\n");

            std::lock_guard<std::mutex> guard(mutex);

            if (maximumBytes > 0 && currentBytes + static_cast<Int64>(withNewline.Length()) > maximumBytes)
            {
                RotateNoLock();
            }
            if (handle == nullptr && !OpenNoLock())
            {
                return;
            }

            std::fwrite(withNewline.Data(), 1, withNewline.Length(), handle);
            std::fflush(handle);
            currentBytes += static_cast<Int64>(withNewline.Length());
        }

        /// <summary>把用户态缓冲刷到操作系统；不 fsync，断电时最后若干行仍可能丢失。</summary>
        /// <remarks>线程安全（内部持锁）；句柄为空时什么也不做。</remarks>
        void Flush() override
        {
            std::lock_guard<std::mutex> guard(mutex);
            if (handle != nullptr)
            {
                std::fflush(handle);
            }
        }

        /// <summary>sink 名字。</summary>
        /// <returns>固定返回 <c>file</c>。</returns>
        [[nodiscard]] const char* Name() const noexcept override
        {
            return "file";
        }
    };

    // ========================================================================
    //  DebugLogSink —— 输出到调试器（Windows 下是 OutputDebugString）
    // ========================================================================
    /// <summary>类型 <c>DebugLogSink</c>：职责与用法见下列公开成员。</summary>
    class DebugLogSink : public ILogSink
    {
    private:
        /// <summary>行格式化器，使用默认样式（带时间戳、不带线程 id）。</summary>
        LogFormatter formatter;

    public:
        /// <summary>交给调试器输出：Windows 走 OutputDebugStringA（DebugView / VS 输出窗口可见），其它平台写到 stderr。</summary>
        /// <param name="record">要输出的记录；只读取，不修改。</param>
        /// <remarks>无锁：两个线程同时写时行内容可能交错，但每条记录仍是一次完整写入。Windows 下未附加调试器时等于丢弃。</remarks>
        void Write(const LogRecord& record) override
        {
            String line = formatter.Format(record) + String("\n");
#if defined(_WIN32)
            ::OutputDebugStringA(line.CStr());
#else
            std::fwrite(line.Data(), 1, line.Length(), stderr);
            std::fflush(stderr);
#endif
        }

        /// <summary>sink 名字。</summary>
        /// <returns>固定返回 <c>debug</c>。</returns>
        [[nodiscard]] const char* Name() const noexcept override
        {
            return "debug";
        }
    };

    // ========================================================================
    //  AsyncLogSink —— 把同步 sink 包成异步
    //
    //  业务线程只做一次入队；后台线程负责格式化与落盘。
    //  队列满时丢弃并记数（绝不阻塞业务线程），这个取舍在日志场景更安全。
    // ========================================================================
    /// <summary>类型 <c>AsyncLogSink</c>：职责与用法见下列公开成员。</summary>
    class AsyncLogSink : public ILogSink
    {
    private:
        /// <summary>被包装的同步 sink；按引用持有，因此它的生命周期必须覆盖本对象。</summary>
        ILogSink& inner;
        /// <summary>无界并发队列（内部为互斥量 + 条件变量，并非无锁）；业务线程只做一次入队，Close 之后 Dequeue 返回 false 让后台线程退出。</summary>
        Threading::ConcurrentQueue<LogRecord> queue;
        /// <summary>后台消费线程，构造时启动，Stop 或析构时 join。</summary>
        std::thread worker;
        /// <summary>运行标志；false 后 Write 直接丢弃，不再入队。</summary>
        std::atomic<bool> running;
        /// <summary>丢弃计数。当前实现未在入队失败时递增（Enqueue 的返回值被忽略），因此通常恒为 0。</summary>
        std::atomic<UInt64> dropped;

        /// <summary>后台线程主循环：不断出队并转交给 inner，直到队列被 Close 且已排空。</summary>
        /// <remarks>复用同一个 LogRecord 实例接收出队元素，避免每条日志都重新构造；inner.Write 抛异常会终止线程。</remarks>
        void Loop()
        {
            LogRecord record;
            while (queue.Dequeue(record))
            {
                inner.Write(record);
            }
        }

    public:
        /// <summary>包装一个同步 sink 并立即启动后台线程；此后 Write 只入队，业务线程不再等 I/O。</summary>
        /// <param name="target">被包装的 sink，按引用保存；调用方必须保证它比本对象活得久。</param>
        /// <remarks>队列无界，因此消费跟不上时内存会持续增长（不会阻塞生产者）。</remarks>
        explicit AsyncLogSink(ILogSink& target)
            : inner(target)
            , running(true)
            , dropped(0)
        {
            worker = std::thread([this]() { Loop(); });
        }

        /// <summary>析构时自动 Stop()：先停止接收新日志，再等后台线程把队列排空并 Flush 内层 sink。</summary>
        ~AsyncLogSink() override
        {
            Stop();
        }

        /// <summary>把记录放入队列后立即返回；已停止时静默丢弃。</summary>
        /// <param name="record">要写出的记录，按值复制进队列（因此调用方可以立即修改自己的副本）。</param>
        /// <remarks>
        /// 不等待 I/O，但会短暂持队列内部的互斥量并做一次记录拷贝，因此每条约一次加锁 + 一次分配的开销。
        /// 不做级别过滤，过滤已在 Logger 里完成。
        /// </remarks>
        void Write(const LogRecord& record) override
        {
            if (!running.load(std::memory_order_relaxed))
            {
                return;
            }
            queue.Enqueue(record);
        }

        /// <summary>停止后台线程并等它把剩余日志写完</summary>
        /// <remarks>幂等（用 compare_exchange 保证只执行一次）：先关队列让 Dequeue 返回 false，再 join，最后 Flush 内层 sink。</remarks>
        void Stop()
        {
            bool expected = true;
            if (!running.compare_exchange_strong(expected, false))
            {
                return;
            }
            queue.Close();
            if (worker.joinable())
            {
                worker.join();
            }
            inner.Flush();
        }

        /// <summary>直接转发给内层 sink（本对象自身没有缓冲，队列由后台线程消费）。</summary>
        /// <remarks>异步语义：队列里尚未消费的记录不会被这次调用刷出，需要确定性落盘请先 Stop。</remarks>
        void Flush() override
        {
            inner.Flush();
        }

        /// <summary>被丢弃的记录数。</summary>
        /// <returns>当前实现从不递增该计数，故恒为 0（保留接口以便将来接入队列满策略）。</returns>
        [[nodiscard]] UInt64 DroppedCount() const noexcept
        {
            return dropped.load();
        }

        /// <summary>sink 名字。</summary>
        /// <returns>固定返回 <c>async</c>。</returns>
        [[nodiscard]] const char* Name() const noexcept override
        {
            return "async";
        }
    };

    // ========================================================================
    //  ILogger
    // ========================================================================
    /// <summary>类型 <c>ILogger</c>：职责与用法见下列公开成员。</summary>
    class ILogger
    {
    public:
        /// <summary>虚析构：ILogger 由 LoggerFactory 以值返回，派生实现要保证析构里能安全停掉自身资源。</summary>
        virtual ~ILogger() = default;

        /// <summary>写出指定级别的日志，是本接口唯一的写入原语。</summary>
        /// <param name="level">日志级别；低于 Logger 配置的最低级别时被静默丢弃。</param>
        /// <param name="message">已拼接好的消息正文；本库不做 "{Name}" 之类的模板替换。</param>
        /// <remarks>
        /// 便利方法（Trace/Debug/...）都转调本函数，因此实现只需在这里做级别判断与分发。
        /// 调用可能阻塞在 sink 的 I/O 上（除非套了 AsyncLogSink），不要在持锁路径里写日志。
        /// </remarks>
        virtual void Log(LogLevel level, const String& message) = 0;

        /// <summary>判断某级别是否会被真正写出，用于在拼接昂贵消息前做短路。</summary>
        /// <param name="level">要检查的级别。</param>
        /// <returns>true 表示该级别会通过过滤；None 恒为 false。</returns>
        [[nodiscard]] virtual bool IsEnabled(LogLevel level) const = 0;

        /// <summary>本 logger 的分类名。</summary>
        /// <returns>创建时传入的分类字符串的常量引用，标识日志来源（通常为类型名或模块名）。</returns>
        [[nodiscard]] virtual const String& Category() const = 0;

        /// <summary>写 Trace 级日志：最细粒度的诊断细节，默认最低级别下通常被过滤。</summary>
        /// <param name="message">消息正文，按值传入后由 Log 组装成记录。</param>
        /// <remarks>等价于 <c>Log(LogLevel::Trace, message)</c>；不做级别预判，过滤在 Log 内部完成。</remarks>
        void Trace(const String& message) { Log(LogLevel::Trace, message); }
        /// <summary>写 Debug 级日志：开发期排障用的中间状态。</summary>
        /// <param name="message">消息正文。</param>
        void Debug(const String& message) { Log(LogLevel::Debug, message); }
        /// <summary>写 Information 级日志：正常的业务里程碑，是默认输出的最低级别。</summary>
        /// <param name="message">消息正文。</param>
        void Information(const String& message) { Log(LogLevel::Information, message); }
        /// <summary>写 Warning 级日志：可恢复的异常情况，需要关注但不影响继续运行。</summary>
        /// <param name="message">消息正文。</param>
        void Warning(const String& message) { Log(LogLevel::Warning, message); }
        /// <summary>写 Error 级日志：功能失败，需要人工介入排查。</summary>
        /// <param name="message">消息正文。</param>
        void Error(const String& message) { Log(LogLevel::Error, message); }
        /// <summary>写 Critical 级日志：进程级故障或数据损坏风险，格式化时显示为 FATAL。</summary>
        /// <param name="message">消息正文。</param>
        void Critical(const String& message) { Log(LogLevel::Critical, message); }
    };

    // ========================================================================
    //  LoggerFactory
    // ========================================================================
    class LoggerFactory;

    namespace Implementation
    {
        /// <summary>所有 logger 共享同一份配置；logger 本身只是一个轻量的"视图"</summary>
        struct LoggerCore
        {
            /// <summary>保护 sinks 与 minimumLevel；Logger::Log 在持锁期间遍历 sink 并写出。</summary>
            mutable std::mutex mutex;
            /// <summary>已注册的 sink 指针（不拥有所有权，顺序即调用顺序）。</summary>
            Collections::List<ILogSink*> sinks;
            /// <summary>最低输出级别；低于它的记录被直接丢弃，默认 Information。</summary>
            LogLevel minimumLevel;

            /// <summary>构造共享配置：最低级别取 Information，sink 列表为空（此时写日志什么也不会发生）。</summary>
            LoggerCore() noexcept
                : minimumLevel(LogLevel::Information)
            {}
        };
    }  // namespace Implementation

    /// <summary>类型 <c>Logger</c>：职责与用法见下列公开成员。</summary>
    class Logger : public ILogger
    {
    private:
        /// <summary>指向工厂内部共享配置的裸指针（不拥有所有权）；工厂必须先于本 logger 存活。</summary>
        Implementation::LoggerCore* core;
        /// <summary>本 logger 的分类名，创建后不变。</summary>
        String category;

    public:
        /// <summary>绑定一份共享配置与分类名；通常通过 LoggerFactory::CreateLogger 获得，而不是直接构造。</summary>
        /// <param name="sharedCore">共享配置的地址；允许为 nullptr（此时所有写入与 IsEnabled 都静默失败，便于做空对象）。</param>
        /// <param name="categoryName">分类名，按值移动进来，写入每条日志记录的分类字段。</param>
        Logger(Implementation::LoggerCore* sharedCore, String categoryName)
            : core(sharedCore)
            , category(std::move(categoryName))
        {}

        /// <summary>判断该级别当前是否会真正输出，可在拼接昂贵消息之前调用。</summary>
        /// <param name="level">要检查的级别。</param>
        /// <returns>true 表示等级不低于配置的最低级别且不是 None；core 为 nullptr 时恒为 false。</returns>
        /// <remarks>持锁读取最低级别，因此反映的是"此刻"的配置；随后的 Log 调用可能因配置变化而结论不同。</remarks>
        [[nodiscard]] bool IsEnabled(LogLevel level) const override
        {
            if (core == nullptr)
            {
                return false;
            }
            std::lock_guard<std::mutex> guard(core->mutex);
            return level >= core->minimumLevel && level != LogLevel::None;
        }

        /// <summary>本 logger 的分类名。</summary>
        /// <returns>创建时传入的分类字符串的常量引用，与 logger 同生命周期。</returns>
        [[nodiscard]] const String& Category() const override
        {
            return category;
        }

        /// <summary>按级别过滤后把记录分发给所有已注册的 sink。</summary>
        /// <param name="level">日志级别；低于最低级别或等于 None 时直接丢弃。</param>
        /// <param name="message">消息正文，按值复制进 LogRecord。</param>
        /// <remarks>
        /// 级别判断与写出在同一把锁内完成——不能先调 IsEnabled 再进锁，std::mutex 不可重入会死锁。
        /// 因此本函数在持锁期间执行所有 sink 的 I/O，慢 sink 会串行阻塞全部线程；需要吞吐时套 AsyncLogSink。
        /// core 为 nullptr 或未注册 sink 时静默返回。
        /// </remarks>
        void Log(LogLevel level, const String& message) override
        {
            if (core == nullptr)
            {
                return;
            }

            // 注意：不能先调 IsEnabled 再加锁——两者都会锁 core->mutex，
            // 而 std::mutex 不可重入，会直接死锁。判定与写出放在同一把锁里。
            std::lock_guard<std::mutex> guard(core->mutex);
            if (level < core->minimumLevel || level == LogLevel::None)
            {
                return;
            }

            LogRecord record(level, category, message);
            for (SizeType i = 0; i < core->sinks.Count(); ++i)
            {
                core->sinks[i]->Write(record);
            }
        }
    };

    /// <summary>类型 <c>LoggerFactory</c>：职责与用法见下列公开成员。</summary>
    class LoggerFactory
    {
    private:
        /// <summary>共享配置（sink 列表 + 最低级别）；CreateLogger 返回的 Logger 都指向它，因此工厂不可移动或拷贝。</summary>
        Implementation::LoggerCore core;
        Collections::List<ILogSink*> ownedSinks;   // 仅用于 FlushAll
        /// <summary>保护 ownedSinks，只在 AddSink 与 FlushAll 里使用（core.mutex 另管 sinks）。</summary>
        std::mutex ownedMutex;

    public:
        /// <summary>创建空工厂：没有任何 sink、最低级别为 Information；此时写日志会被过滤或无人接收。</summary>
        LoggerFactory() = default;

        /// <summary>禁止拷贝：Logger 持有指向内部 core 的指针，拷贝会让它们指向错误的实例。</summary>
        LoggerFactory(const LoggerFactory&) = delete;
        /// <summary>禁止拷贝赋值，理由同拷贝构造。</summary>
        LoggerFactory& operator=(const LoggerFactory&) = delete;

        /// <summary>析构时对所有已注册 sink 调一次 Flush，尽量把缓冲刷出去（不负责关闭 sink 本身）。</summary>
        ~LoggerFactory()
        {
            FlushAll();
        }

        /// <summary>注册一个 sink（不接管所有权，sink 必须比工厂活得久）</summary>
        /// <param name="sink">要注册的 sink；按引用保存，同一对象重复注册会被写出多次。</param>
        /// <returns>工厂自身的引用，便于链式调用（AddSink(a).AddSink(b)）。</returns>
        /// <remarks>sink 会在 Logger 的 core 锁内被调用，因此注册后不应再被并发析构；顺序即写日志时的调用顺序。</remarks>
        LoggerFactory& AddSink(ILogSink& sink)
        {
            {
                std::lock_guard<std::mutex> guard(core.mutex);
                core.sinks.PushBack(&sink);
            }
            {
                std::lock_guard<std::mutex> guard(ownedMutex);
                ownedSinks.PushBack(&sink);
            }
            return *this;
        }

        /// <summary>设置全局最低输出级别；对该工厂已创建和将来创建的 logger 同时生效（共享同一份 core）。</summary>
        /// <param name="level">最低级别，低于它的记录被丢弃；设为 None 可彻底关闭输出。</param>
        /// <returns>工厂自身的引用，便于链式调用。</returns>
        LoggerFactory& SetMinimumLevel(LogLevel level)
        {
            std::lock_guard<std::mutex> guard(core.mutex);
            core.minimumLevel = level;
            return *this;
        }

        /// <summary>读取当前最低输出级别。</summary>
        /// <returns>持锁读到的级别值，默认 Information。</returns>
        [[nodiscard]] LogLevel MinimumLevel() const
        {
            std::lock_guard<std::mutex> guard(core.mutex);
            return core.minimumLevel;
        }

        /// <summary>创建 logger；category 通常写类型名或模块名</summary>
        /// <param name="category">分类名，写入每条记录的分类字段；空串表示不分类（格式化时省略方括号）。</param>
        /// <returns>轻量的 Logger 值对象，内部只保存 core 指针与分类名，可自由复制和按值返回。</returns>
        /// <remarks>不检查分类是否重复创建；每次调用都返回新对象，但它们共享同一份 sink 配置。</remarks>
        [[nodiscard]] Logger CreateLogger(const String& category)
        {
            return Logger(&core, category);
        }

        /// <summary>对已注册的每个 sink 调一次 Flush（按注册顺序，逐个持锁，不加 core 锁）。</summary>
        /// <remarks>析构与手动调用都会走这里；重复调用安全。sink 的 Flush 抛异常会向外传播。</remarks>
        void FlushAll()
        {
            std::lock_guard<std::mutex> guard(ownedMutex);
            for (SizeType i = 0; i < ownedSinks.Count(); ++i)
            {
                ownedSinks[i]->Flush();
            }
        }

        /// <summary>进程级默认工厂：方便在任意位置写 Log::Information(...)</summary>
        /// <returns>函数内静态对象的引用；首次调用时构造，进程退出时析构（届时会 FlushAll）。</returns>
        /// <remarks>非线程安全的首次初始化由 C++11 的静态局部变量保证，多线程同时首次调用是安全的。</remarks>
        [[nodiscard]] static LoggerFactory& Default()
        {
            static LoggerFactory factory;
            return factory;
        }
    };

    // ========================================================================
    //  Log —— 默认工厂上的静态便捷入口
    // ========================================================================
    /// <summary>类型 <c>Log</c>：职责与用法见下列公开成员。</summary>
    class Log
    {
    public:
        /// <summary>禁止实例化：本类只作为静态入口，所有成员都是 static。</summary>
        Log() = delete;

        /// <summary>用默认工厂写一条 Information 日志，分类固定为 <c>ASL</c>。</summary>
        /// <param name="message">消息正文。</param>
        /// <remarks>每次调用都会临时创建一个 Logger（两个字段的小对象），未给默认工厂注册 sink 时什么也不会输出。</remarks>
        static void Information(const String& message)
        {
            LoggerFactory::Default().CreateLogger(String("ASL")).Information(message);
        }

        /// <summary>用默认工厂写一条 Warning 日志，分类固定为 <c>ASL</c>。</summary>
        /// <param name="message">消息正文。</param>
        static void Warning(const String& message)
        {
            LoggerFactory::Default().CreateLogger(String("ASL")).Warning(message);
        }

        /// <summary>用默认工厂写一条 Error 日志，分类固定为 <c>ASL</c>。</summary>
        /// <param name="message">消息正文。</param>
        static void Error(const String& message)
        {
            LoggerFactory::Default().CreateLogger(String("ASL")).Error(message);
        }

        /// <summary>用默认工厂写一条 Critical 日志，分类固定为 <c>ASL</c>（格式化显示为 FATAL）。</summary>
        /// <param name="message">消息正文。</param>
        static void Critical(const String& message)
        {
            LoggerFactory::Default().CreateLogger(String("ASL")).Critical(message);
        }

        /// <summary>用默认工厂写一条 Debug 日志，分类固定为 <c>ASL</c>。</summary>
        /// <param name="message">消息正文。</param>
        /// <remarks>默认最低级别是 Information，因此不调 SetMinimumLevel(Debug) 时这条会被过滤。</remarks>
        static void Debug(const String& message)
        {
            LoggerFactory::Default().CreateLogger(String("ASL")).Debug(message);
        }
    };
}  // namespace ASL::Diagnostics::Logging
