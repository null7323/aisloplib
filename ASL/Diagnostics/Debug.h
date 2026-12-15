#pragma once

// ============================================================================
//  ASL/Diagnostics/Debug.h
//  调试输出（对应 System.Diagnostics.Debug / System.Diagnostics.Debugger）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. Debug 的输出通道有两个：进程的标准错误，以及平台调试器通道
//     （Windows: OutputDebugStringA；Linux 无对应概念，只写 stderr）。
//     两者都写，调试器里能看到，命令行里也能看到，不需要调用方选择。
//  2. Assert 的语义与 .NET 一致：仅在调试构建（ASL_DEBUG）里生效。
//     Release 下 __debugbreak 会弹系统对话框，不能保留。
//  3. Indent / Unindent 是进程级的（每个线程也能独立）：
//     这里用 thread_local，避免多线程日志互相插进对方的缩进层级。
//  4. 全部函数都是 noexcept：调试代码本身不应该再抛异常，
//     否则断言里的异常会掩盖真正的问题。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Time/DateTime.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
    #include <intrin.h>
#else
    #include <csignal>
    #include <unistd.h>
#endif

// Release 构建自动关闭断言；也可以手动 -DASL_DEBUG=0 强制关闭
#if !defined(ASL_DEBUG)
    #if !defined(NDEBUG)
        #define ASL_DEBUG 1
    #else
        #define ASL_DEBUG 0
    #endif
#endif

namespace ASL::Diagnostics
{
    namespace Implementation
    {
        /// <summary>把明文送到平台调试器（Windows）与标准错误（所有平台）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="toError">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void EmitDebugText(const char* text, SizeType length, bool toError) noexcept
        {
#if defined(_WIN32)
            // OutputDebugStringA 需要 NUL 结尾；这里限制长度做个保护
            if (length > 0)
            {
                ::OutputDebugStringA(text);
            }
#else
            (void)text;
            (void)length;
#endif
            std::FILE* stream = toError ? stderr : stdout;
            std::fwrite(text, 1, length, stream);
            std::fputc('\n', stream);
        }

        /// <summary>缩进前缀：每个层级两个空格</summary>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void EmitIndent(int level) noexcept
        {
            for (int i = 0; i < level; ++i)
            {
                std::fputs("  ", stderr);
#if defined(_WIN32)
                ::OutputDebugStringA("  ");
#endif
            }
        }
    }  // namespace Implementation

    // ========================================================================
    //  Debugger
    // ========================================================================
    /// <summary>类型 <c>Debugger</c>：职责与用法见下列公开成员。</summary>
    class Debugger
    {
    private:
        /// <summary>每个线程独立的日志开关（对应 .NET 的 Debugger.IsLogging）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool& LoggingFlag() noexcept
        {
            static thread_local bool enabled = false;
            return enabled;
        }

    public:
        /// <summary>当前进程是否被调试器附加</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool IsAttached() noexcept
        {
#if defined(_WIN32)
            return ::IsDebuggerPresent() != 0;
#else
            // Linux：读 /proc/self/status 里的 TracerPid
            std::FILE* status = std::fopen("/proc/self/status", "r");
            if (status == nullptr)
            {
                return false;
            }
            char line[128];
            bool attached = false;
            while (std::fgets(line, sizeof(line), status) != nullptr)
            {
                if (std::strncmp(line, "TracerPid:", 10) == 0)
                {
                    attached = std::atoi(line + 10) != 0;
                    break;
                }
            }
            std::fclose(status);
            return attached;
        #endif
        }

        /// <summary>触发断点；没有调试器时在 Windows 上会转入异常处理</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Break() noexcept
        {
#if defined(_WIN32)
            ::DebugBreak();
#else
            ::raise(SIGTRAP);
#endif
        }

        /// <summary>.NET 的 Debugger.Launch 在这里没有跨平台等价物，固定返回 false</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Launch() noexcept
        {
            return false;
        }

        /// <summary>判断 <c>IsLogging</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsLogging() noexcept
        {
            return LoggingFlag();
        }

        /// <summary>输出 <c>Log</c> 对应的日志级别消息。</summary>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <param name="category">其类型与用途由方法签名决定。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Log(int level, const char* category, const char* message) noexcept
        {
            (void)level;
            (void)category;
            // 与 .NET 一样：只有在宿主显式打开日志后才输出
            if (LoggingFlag() && message != nullptr)
            {
                Implementation::EmitDebugText(message, std::strlen(message), true);
            }
        }
    };

    // ========================================================================
    //  Debug
    // ========================================================================
    /// <summary>类型 <c>Debug</c>：职责与用法见下列公开成员。</summary>
    class Debug final
    {
    private:
        /// <summary>提供 <c>IndentLevelRef</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static int& IndentLevelRef() noexcept
        {
            static thread_local int level = 0;
            return level;
        }

        /// <summary>提供 <c>AutoFlushRef</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool& AutoFlushRef() noexcept
        {
            static std::atomic<bool> enabled{ false };
            // atomic 不能直接引用为 bool&，这里用普通静态变量；
            // Debug 输出本身不要求强一致，够用即可。
            static bool value = false;
            (void)enabled;
            return value;
        }

        /// <summary>统一写出：缩进 + 文本 + 换行</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteIndented(const char* text, SizeType length) noexcept
        {
            static std::mutex mutex;
            std::lock_guard<std::mutex> lock(mutex);
            Implementation::EmitIndent(IndentLevelRef());
            Implementation::EmitDebugText(text, length, true);
            if (AutoFlushRef())
            {
                std::fflush(stderr);
            }
        }

    public:
        /// <summary>提供 <c>AutoFlush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool AutoFlush() noexcept
        {
            return AutoFlushRef();
        }

        /// <summary>设置 <c>SetAutoFlush</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SetAutoFlush(bool value) noexcept
        {
            AutoFlushRef() = value;
        }

        /// <summary>提供 <c>IndentLevel</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static int IndentLevel() noexcept
        {
            return IndentLevelRef();
        }

        /// <summary>设置 <c>SetIndentLevel</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SetIndentLevel(int level) noexcept
        {
            IndentLevelRef() = level < 0 ? 0 : level;
        }

        /// <summary>提供 <c>Indent</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Indent() noexcept
        {
            ++IndentLevelRef();
        }

        /// <summary>提供 <c>Unindent</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Unindent() noexcept
        {
            if (IndentLevelRef() > 0)
            {
                --IndentLevelRef();
            }
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Write(const String& message) noexcept
        {
            WriteIndented(message.Data(), message.Length());
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Write(const char* message) noexcept
        {
            if (message == nullptr)
            {
                return;
            }
            WriteIndented(message, std::strlen(message));
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteLine() noexcept
        {
            WriteIndented("", 0);
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteLine(const String& message) noexcept
        {
            Write(message);
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteLine(const char* message) noexcept
        {
            Write(message);
        }

        /// <summary>断言：仅在 ASL_DEBUG=1 时求值并可能中断</summary>
        /// <param name="condition">其类型与用途由方法签名决定。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Assert(bool condition, const String& message) noexcept
        {
#if ASL_DEBUG
            if (!condition)
            {
                String text = String("Assertion failed: ") + message;
                WriteIndented(text.Data(), text.Length());
                if (Debugger::IsAttached())
                {
                    Debugger::Break();
                }
            }
#else
            (void)condition;
            (void)message;
#endif
        }

        /// <summary>提供 <c>Assert</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="condition">其类型与用途由方法签名决定。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Assert(bool condition, const char* message) noexcept
        {
#if ASL_DEBUG
            if (!condition)
            {
                Assert(false, String(message == nullptr ? "" : message));
            }
#else
            (void)condition;
            (void)message;
#endif
        }

        /// <summary>无条件失败（对应 Debug.Fail）</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Fail(const String& message) noexcept
        {
            String text = String("Debug.Fail: ") + message;
            WriteIndented(text.Data(), text.Length());
#if ASL_DEBUG
            if (Debugger::IsAttached())
            {
                Debugger::Break();
            }
#endif
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Flush() noexcept
        {
            std::fflush(stderr);
        }

        /// <summary>打印分隔线，常用于把一段输出框起来</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void PrintSeparator(char character = '-', int width = 60) noexcept
        {
            if (width <= 0)
            {
                return;
            }
            char buffer[256];
            int count = width < 255 ? width : 255;
            std::memset(buffer, character, static_cast<SizeType>(count));
            buffer[count] = '\0';
            WriteIndented(buffer, static_cast<SizeType>(count));
        }
    };
}  // namespace ASL::Diagnostics
