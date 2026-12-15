#pragma once

// ============================================================================
//  Extension/StopwatchScope.h
//  StopwatchScope —— RAII 计时作用域
//
//  用法
//  --------------------------------------------------------------------------
//      double elapsed = 0;
//      {
//          StopwatchScope timer(elapsed);   // 析构时写入毫秒数
//          DoWork();
//      }
//
//  也可以传回调，在函数返回 / 异常展开时都会触发：
//      StopwatchScope timer([](double ms) { Log(ms); });
//
//  底层用主库 Diagnostics::Stopwatch（steady_clock），因此不受系统时钟调整
//  影响；析构是 noexcept，回调抛出的异常会被吞掉（RAII 析构不能抛）。
//  不可拷贝；支持移动，移动后源对象不再计时。
// ============================================================================

#include "../../ASL/Core/Delegate.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Diagnostics/Stopwatch.h"

#include <functional>
#include <utility>

namespace ASL::Diagnostics
{
    /// <summary>作用域计时器；离开作用域时把耗时交给回调或引用。</summary>
    class StopwatchScope final
    {
    private:
        /// <summary>计时器。</summary>
        Stopwatch stopwatch_;
        /// <summary>析构回调。</summary>
        Delegate<void(double)> onExit_;
        /// <summary>是否仍负责写回（移动后置 false）。</summary>
        bool active_;

    public:
        /// <summary>构造并把毫秒耗时写到引用。</summary>
        /// <param name="out">耗时输出（毫秒）。</param>
        explicit StopwatchScope(double& out)
            : stopwatch_()
            , onExit_([&out](double ms) { out = ms; })
            , active_(true)
        {
            stopwatch_.Start();
        }

        /// <summary>构造并指定析构回调。</summary>
        /// <param name="onExit">接收毫秒数的回调。</param>
        explicit StopwatchScope(Delegate<void(double)> onExit)
            : stopwatch_()
            , onExit_(std::move(onExit))
            , active_(true)
        {
            stopwatch_.Start();
        }

        /// <summary>析构：停止计时并触发回调（吞掉回调异常）。</summary>
        ~StopwatchScope() noexcept
        {
            if (!active_)
            {
                return;
            }
            stopwatch_.Stop();
            if (onExit_)
            {
                try
                {
                    onExit_(stopwatch_.ElapsedMilliseconds());
                }
                catch (...)
                {
                    // RAII 析构不抛异常
                }
            }
        }

        /// <summary>不可拷贝。</summary>
        StopwatchScope(const StopwatchScope&) = delete;

        /// <summary>不可拷贝赋值。</summary>
        StopwatchScope& operator=(const StopwatchScope&) = delete;

        /// <summary>移动构造：所有权转给新对象。</summary>
        /// <param name="other">源计时器。</param>
        StopwatchScope(StopwatchScope&& other) noexcept
            : stopwatch_(std::move(other.stopwatch_))
            , onExit_(std::move(other.onExit_))
            , active_(other.active_)
        {
            other.active_ = false;
        }

        /// <summary>不可移动赋值（计时起点已在构造时确定）。</summary>
        StopwatchScope& operator=(StopwatchScope&&) = delete;

        /// <summary>查询当前累计耗时（不必等到析构）。</summary>
        /// <returns>毫秒。</returns>
        [[nodiscard]] double ElapsedMilliseconds() const noexcept
        {
            return stopwatch_.ElapsedMilliseconds();
        }

        /// <summary>重新从零计时。</summary>
        void Restart() noexcept
        {
            stopwatch_.Restart();
        }

        /// <summary>提前结束并触发回调；之后析构不再重复触发。</summary>
        void Complete()
        {
            if (!active_)
            {
                return;
            }
            active_ = false;
            stopwatch_.Stop();
            if (onExit_)
            {
                onExit_(stopwatch_.ElapsedMilliseconds());
            }
        }
    };
}
