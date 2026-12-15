#pragma once

// ============================================================================
//  Extension/ProgressReporter.h
//  进度快照、吞吐与 ETA 估算（注入时钟的纯计算）
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    StopwatchScope 只测一次作用域耗时，TokenBucket 管限流；库里没有
//    「已完成 / 总量 → 百分比、速率、预计剩余时间」这一层。手写 ETA 最容易
//    错在：用系统时钟导致测试不可重现、时间倒退或进度倒退时除零、
//    瞬时速率抖动让剩余时间来回跳、以及完成后仍显示一个正数 ETA。
//
//  设计约定
//  --------------------------------------------------------------------------
//    * 所有时间由调用方以秒为单位注入（nowSeconds），本类**不读系统时钟**，
//      因此同样的输入序列永远得到同样的输出，可直接做单元测试；
//    * 进度只能单调不减、时间只能单调不减；违反返回 false 且不改状态；
//    * 平均速率 = 已完成 / 总耗时；平滑速率用指数加权
//      (alpha * 瞬时 + (1 - alpha) * 上次平滑)，alpha 在 0 到 1 之间；
//    * ETA 优先用平滑速率，不可得时回退平均速率，两者都不可得时为 -1；
//      完成时恒为 0；
//    * 完成量超过总量时裁剪到总量，不报错。
//
//  命名空间按功能命名为 ASL::Diagnostics，不带 Extension 层。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace ASL::Diagnostics
{
    /// <summary>一次进度快照。</summary>
    struct ProgressSnapshot
    {
        /// <summary>完成比例，0 到 1。</summary>
        Float64 Fraction = 0.0;
        /// <summary>完成百分比，0 到 100。</summary>
        Float64 Percent = 0.0;
        /// <summary>从首次 Update 起经过的秒数。</summary>
        Float64 ElapsedSeconds = 0.0;
        /// <summary>平均速率（项 / 秒）。</summary>
        Float64 ItemsPerSecond = 0.0;
        /// <summary>指数加权平滑速率（项 / 秒）。</summary>
        Float64 SmoothedItemsPerSecond = 0.0;
        /// <summary>预计剩余秒数；-1 表示无法估计，完成时恒为 0。</summary>
        Float64 EtaSeconds = -1.0;
        /// <summary>已完成量（裁剪后）。</summary>
        Int64 Completed = 0;
        /// <summary>总量。</summary>
        Int64 Total = 0;
        /// <summary>是否已完成。</summary>
        bool IsComplete = false;
    };

    /// <summary>进度报告器。</summary>
    class ProgressReporter final
    {
    private:
        /// <summary>总量。</summary>
        Int64 total_ = 0;
        /// <summary>已完成量。</summary>
        Int64 completed_ = 0;
        /// <summary>平滑系数。</summary>
        Float64 alpha_ = 0.2;
        /// <summary>首次采样的时刻。</summary>
        Float64 startedSeconds_ = 0.0;
        /// <summary>上次采样的时刻。</summary>
        Float64 lastSeconds_ = 0.0;
        /// <summary>上次采样的完成量。</summary>
        Int64 lastCompleted_ = 0;
        /// <summary>上次平滑速率。</summary>
        Float64 smoothedRate_ = 0.0;
        /// <summary>是否已有采样。</summary>
        bool hasSample_ = false;
        /// <summary>构造参数是否合法。</summary>
        bool valid_ = false;
        /// <summary>最近一次快照。</summary>
        ProgressSnapshot snapshot_;

    public:
        /// <summary>构造进度报告器。</summary>
        /// <param name="total">总量，须大于 0。</param>
        /// <param name="smoothing">平滑系数，须在 0 到 1 之间。</param>
        explicit ProgressReporter(Int64 total, Float64 smoothing = 0.2)
            : total_(total), alpha_(smoothing)
        {
            valid_ = total > 0 && std::isfinite(smoothing) && smoothing > 0.0 &&
                     smoothing <= 1.0;
            if (valid_) { snapshot_.Total = total; }
        }

        /// <summary>构造参数是否合法。</summary>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return valid_; }

        /// <summary>总量。</summary>
        /// <returns>总量。</returns>
        [[nodiscard]] Int64 Total() const noexcept { return total_; }

        /// <summary>当前完成量。</summary>
        /// <returns>完成量。</returns>
        [[nodiscard]] Int64 Completed() const noexcept { return completed_; }

        /// <summary>重置进度（保留总量与平滑系数）。</summary>
        /// <param name="total">新的总量，须大于 0。</param>
        /// <returns>参数合法时 true。</returns>
        bool Reset(Int64 total)
        {
            if (total <= 0) { return false; }
            total_ = total;
            completed_ = 0;
            startedSeconds_ = 0.0;
            lastSeconds_ = 0.0;
            lastCompleted_ = 0;
            smoothedRate_ = 0.0;
            hasSample_ = false;
            valid_ = true;
            snapshot_ = ProgressSnapshot();
            snapshot_.Total = total;
            return true;
        }

        /// <summary>上报一次进度。</summary>
        /// <param name="completed">累计完成量，超过总量会裁剪。</param>
        /// <param name="nowSeconds">当前时刻（秒）。</param>
        /// <param name="snapshot">成功时写入快照。</param>
        /// <returns>参数单调且配置合法时 true。</returns>
        bool Update(Int64 completed, Float64 nowSeconds, ProgressSnapshot& snapshot)
        {
            if (!valid_ || completed < 0 || !std::isfinite(nowSeconds)) { return false; }
            if (hasSample_ && (completed < completed_ || nowSeconds < lastSeconds_))
            {
                return false;
            }
            const Int64 clamped = std::min(completed, total_);
            const Float64 elapsed = hasSample_ ? nowSeconds - startedSeconds_ : 0.0;
            const Float64 deltaTime = hasSample_ ? nowSeconds - lastSeconds_ : 0.0;
            const Int64 deltaItems = hasSample_ ? clamped - lastCompleted_ : 0;
            Float64 instant = 0.0;
            if (deltaTime > 0.0 && deltaItems > 0)
            {
                instant = static_cast<Float64>(deltaItems) / deltaTime;
                if (alpha_ >= 1.0 || smoothedRate_ <= 0.0)
                {
                    smoothedRate_ = instant;
                }
                else
                {
                    smoothedRate_ = alpha_ * instant + (1.0 - alpha_) * smoothedRate_;
                }
            }
            const Float64 average = elapsed > 0.0
                                        ? static_cast<Float64>(clamped) / elapsed
                                        : 0.0;
            const Float64 rate = smoothedRate_ > 0.0 ? smoothedRate_ : average;
            Float64 eta = -1.0;
            if (clamped >= total_) { eta = 0.0; }
            else if (rate > 0.0)
            {
                eta = static_cast<Float64>(total_ - clamped) / rate;
            }

            ProgressSnapshot current;
            current.Total = total_;
            current.Completed = clamped;
            current.Fraction = static_cast<Float64>(clamped) / static_cast<Float64>(total_);
            current.Percent = current.Fraction * 100.0;
            current.ElapsedSeconds = elapsed;
            current.ItemsPerSecond = average;
            current.SmoothedItemsPerSecond = smoothedRate_;
            current.EtaSeconds = eta;
            current.IsComplete = clamped >= total_;

            completed_ = clamped;
            lastCompleted_ = clamped;
            lastSeconds_ = nowSeconds;
            if (!hasSample_)
            {
                startedSeconds_ = nowSeconds;
                hasSample_ = true;
            }
            snapshot_ = current;
            snapshot = current;
            return true;
        }

        /// <summary>按增量上报进度。</summary>
        /// <param name="increment">本次新增的完成量，须非负。</param>
        /// <param name="nowSeconds">当前时刻（秒）。</param>
        /// <param name="snapshot">成功时写入快照。</param>
        /// <returns>成功时 true。</returns>
        bool Tick(Int64 increment, Float64 nowSeconds, ProgressSnapshot& snapshot)
        {
            if (increment < 0) { return false; }
            return Update(completed_ + increment, nowSeconds, snapshot);
        }

        /// <summary>取最近一次快照（不推进时间）。</summary>
        /// <returns>快照。</returns>
        [[nodiscard]] ProgressSnapshot Snapshot() const noexcept { return snapshot_; }

        /// <summary>格式化秒数为 MM:SS 或 HH:MM:SS。</summary>
        /// <param name="seconds">秒数；负数或非有限返回 --:--。</param>
        /// <returns>时长文本。</returns>
        [[nodiscard]] static String FormatDuration(Float64 seconds)
        {
            if (!std::isfinite(seconds) || seconds < 0.0 || seconds >= 360000.0)
            {
                return String("--:--");
            }
            const Int64 total = static_cast<Int64>(seconds);
            const Int64 hours = total / 3600;
            const Int64 minutes = (total % 3600) / 60;
            const Int64 secs = total % 60;
            char buffer[32];
            if (hours > 0)
            {
                std::snprintf(buffer, sizeof(buffer), "%02lld:%02lld:%02lld",
                              static_cast<long long>(hours),
                              static_cast<long long>(minutes),
                              static_cast<long long>(secs));
            }
            else
            {
                std::snprintf(buffer, sizeof(buffer), "%02lld:%02lld",
                              static_cast<long long>(minutes),
                              static_cast<long long>(secs));
            }
            return String(buffer);
        }

        /// <summary>格式化为人类可读的一行进度。</summary>
        /// <param name="snapshot">快照。</param>
        /// <returns>形如 "50.0% (100/200) 10.0/s ETA 00:10" 的文本。</returns>
        [[nodiscard]] static String Format(const ProgressSnapshot& snapshot)
        {
            char buffer[160];
            const char* etaText = snapshot.IsComplete
                                      ? "done"
                                      : (snapshot.EtaSeconds < 0.0 ? "--:--" : nullptr);
            if (etaText != nullptr)
            {
                std::snprintf(buffer, sizeof(buffer), "%.1f%% (%lld/%lld) %.1f/s ETA %s",
                              snapshot.Percent, static_cast<long long>(snapshot.Completed),
                              static_cast<long long>(snapshot.Total),
                              snapshot.ItemsPerSecond, etaText);
            }
            else
            {
                const String duration = FormatDuration(snapshot.EtaSeconds);
                const std::string eta(duration.Data(), duration.Length());
                std::snprintf(buffer, sizeof(buffer), "%.1f%% (%lld/%lld) %.1f/s ETA %s",
                              snapshot.Percent, static_cast<long long>(snapshot.Completed),
                              static_cast<long long>(snapshot.Total),
                              snapshot.ItemsPerSecond, eta.c_str());
            }
            return String(buffer);
        }
    };
}  // namespace ASL::Diagnostics
