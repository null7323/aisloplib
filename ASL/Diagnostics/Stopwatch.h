#pragma once

// ============================================================================
//  ASL/Diagnostics/Stopwatch.h
//  高精度计时器
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 使用单调时钟（Windows: QueryPerformanceCounter / POSIX: CLOCK_MONOTONIC），
//     不受系统时间调整影响，适合测量耗时。
//  2. 内部只保存"起始计数"与"累计 tick"，Start/Stop 可反复调用，
//     Elapsed 在任何时刻都能取到累计值。
//  3. 时钟频率与 tick 的换算在首次使用时完成一次（函数内静态变量）。
// ============================================================================

#include "../Core/Types.h"
#include "../Time/TimeSpan.h"

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#else
    #include <ctime>
#endif

namespace ASL::Diagnostics
{
    // 计时结果统一用 ASL::Time::TimeSpan 表达（与 .NET 的 Stopwatch.Elapsed 一致）
    /// <summary>别名 <c>Time::TimeSpan</c>：等价于声明中的目标类型。</summary>
    using Time::TimeSpan;

    namespace Implementation
    {
        /// <summary>单调计数器当前值</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Int64 QueryPerformanceTicks() noexcept
        {
#if defined(_WIN32)
            LARGE_INTEGER counter;
            QueryPerformanceCounter(&counter);
            return static_cast<Int64>(counter.QuadPart);
#else
            timespec now{};
            clock_gettime(CLOCK_MONOTONIC, &now);
            return static_cast<Int64>(now.tv_sec) * 1000000000ll + static_cast<Int64>(now.tv_nsec);
#endif
        }

        /// <summary>每秒的计数器刻度数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Int64 QueryPerformanceFrequency() noexcept
        {
#if defined(_WIN32)
            static const Int64 frequency = []() -> Int64
            {
                LARGE_INTEGER value;
                QueryPerformanceFrequency(&value);
                return static_cast<Int64>(value.QuadPart);
            }();
            return frequency;
#else
            return 1000000000ll;   // 纳秒
#endif
        }

        /// <summary>把计数器差值换算成 TimeSpan tick（100ns）</summary>
        /// <param name="counterDelta">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Int64 CounterToTimeSpanTicks(Int64 counterDelta) noexcept
        {
            Int64 frequency = QueryPerformanceFrequency();
            if (frequency <= 0)
            {
                return 0;
            }
            // 用 double 做一次换算：计数器差值在 2^53 以内时整数精确，
            // 换算结果的误差不超过 1 个 tick（100 ns），远小于测量本身。
            double scaled = static_cast<double>(counterDelta) *
                            static_cast<double>(TimeSpan::TicksPerSecond) /
                            static_cast<double>(frequency);
            return static_cast<Int64>(scaled);
        }
    }  // namespace Implementation

    /// <summary>类型 <c>Stopwatch</c>：职责与用法见下列公开成员。</summary>
    class Stopwatch final
    {
    private:
        /// <summary>保存 <c>startCounter</c> 的状态；类型与取值范围见声明。</summary>
        Int64 startCounter;
        Int64 accumulatedTicks;   // 已累计的 TimeSpan tick
        /// <summary>保存 <c>running</c> 的状态；类型与取值范围见声明。</summary>
        bool running;

    public:
        /// <summary>提供 <c>Stopwatch</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Stopwatch() noexcept
            : startCounter(0)
            , accumulatedTicks(0)
            , running(false)
        {}

        /// <summary>创建并立即开始计时</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Stopwatch StartNew() noexcept
        {
            Stopwatch stopwatch;
            stopwatch.Start();
            return stopwatch;
        }

        /// <summary>提供 <c>Start</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Start() noexcept
        {
            if (running)
            {
                return;
            }
            startCounter = Implementation::QueryPerformanceTicks();
            running = true;
        }

        /// <summary>提供 <c>Stop</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Stop() noexcept
        {
            if (!running)
            {
                return;
            }
            accumulatedTicks += Implementation::CounterToTimeSpanTicks(
                Implementation::QueryPerformanceTicks() - startCounter);
            running = false;
        }

        /// <summary>清零并继续计时（未在运行则同时开始）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Restart() noexcept
        {
            accumulatedTicks = 0;
            startCounter = Implementation::QueryPerformanceTicks();
            running = true;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            accumulatedTicks = 0;
            startCounter = 0;
            running = false;
        }

        /// <summary>判断 <c>IsRunning</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsRunning() const noexcept
        {
            return running;
        }

        /// <summary>提供 <c>Elapsed</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TimeSpan Elapsed() const noexcept
        {
            Int64 ticks = accumulatedTicks;
            if (running)
            {
                ticks += Implementation::CounterToTimeSpanTicks(
                    Implementation::QueryPerformanceTicks() - startCounter);
            }
            return TimeSpan::FromTicks(ticks);
        }

        /// <summary>提供 <c>ElapsedTicks</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 ElapsedTicks() const noexcept
        {
            return Elapsed().Ticks();
        }

        /// <summary>提供 <c>ElapsedMilliseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double ElapsedMilliseconds() const noexcept
        {
            return Elapsed().TotalMilliseconds();
        }

        /// <summary>提供 <c>ElapsedSeconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double ElapsedSeconds() const noexcept
        {
            return Elapsed().TotalSeconds();
        }

        /// <summary>提供 <c>ElapsedMicroseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double ElapsedMicroseconds() const noexcept
        {
            return Elapsed().TotalMicroseconds();
        }
    };

    /// <summary>作用域计时：构造时启动、析构时停止，并把结果累加到目标变量</summary>
    class ScopedTimer
    {
    private:
        /// <summary>保存 <c>stopwatch</c> 的状态；类型与取值范围见声明。</summary>
        Stopwatch stopwatch;
        /// <summary>保存 <c>targetMilliseconds</c> 的状态；类型与取值范围见声明。</summary>
        double* targetMilliseconds;

    public:
        /// <summary>提供 <c>ScopedTimer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ScopedTimer(double& target) noexcept
            : targetMilliseconds(&target)
        {
            stopwatch.Start();
        }

        /// <summary>构造 <c>ScopedTimer</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ScopedTimer&amp;</c>。</param>
        ScopedTimer(const ScopedTimer&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ScopedTimer& operator=(const ScopedTimer&) = delete;

        /// <summary>提供 <c>~ScopedTimer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~ScopedTimer()
        {
            stopwatch.Stop();
            if (targetMilliseconds != nullptr)
            {
                *targetMilliseconds += stopwatch.ElapsedMilliseconds();
            }
        }
    };
}  // namespace ASL::Diagnostics
