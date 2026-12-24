#pragma once

// ============================================================================
//  ASL/Diagnostics/Diagnostics.h
//  Diagnostics 门类汇总头
//
//    * Debug.h             —— Debug / Debugger（调试输出、断言、断点）
//    * Trace.h             —— TraceSource / TraceListener / Trace（框架诊断事件）
//    * Activity.h          —— Activity / ActivitySource / ActivityScope（链路追踪）
//    * StackTrace.h        —— StackTrace / StackFrame（调用栈捕获）
//    * Stopwatch.h         —— Stopwatch（单调时钟计时）
//    * Process.h           —— Process / ProcessStartInfo（进程信息与启动）
//    * Logging/Logging.h   —— 应用日志（级别、sink、轮转、异步、工厂）
//    * Tracing/EventSource.h —— 结构化事件源（EventSource / EventListener / EventCounter）
//    * CodeAnalysis.h      —— 可空性 / 流分析标注（MaybeNull / NotNullWhen …）
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Diagnostics.Debug / Debugger        → Debug / Debugger
//    System.Diagnostics.Trace / TraceSource     → Trace / TraceSource
//    System.Diagnostics.StackTrace              → StackTrace
//    System.Diagnostics.Stopwatch               → Stopwatch
//    System.Diagnostics.Process                 → Process
//    System.Diagnostics.Activity                → Activity
//    Microsoft.Extensions.Logging               → Diagnostics::Logging
//    System.Diagnostics.Metrics                 → Diagnostics::Metrics
//    System.Diagnostics.Tracing                 → Diagnostics::Tracing
// ============================================================================

#include "Debug.h"
#include "Stopwatch.h"
#include "StackTrace.h"
#include "Process.h"
#include "Activity.h"
#include "Trace.h"
#include "Logging/Logging.h"
#include "Metrics.h"
#include "PrometheusExporter.h"
#include "HexDump.h"
#include "Tracing/EventSource.h"
#include "CodeAnalysis.h"
#include "HeapSnapshot.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
#include "EventLog.h"
#endif

// ---- 合并自 Diagnostics/EmaMeter.h ----
// ============================================================================
//  ASL/Diagnostics/EmaMeter.h
//  指数滑动平均（EWMA）计量器：首样本对齐、固定增量公式与参数钳制
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Diagnostics
{
    /// <summary>指数滑动平均计量器（非线程安全，适合单线程统计热点）。</summary>
    class EmaMeter final
    {
    public:
        /// <summary>用平滑系数构造计量器。</summary>
        /// <param name="alpha">平滑系数（0..1，越大约束越弱；越界被钳制）。</param>
        explicit EmaMeter(Float64 alpha = 0.2) noexcept
            : alpha_(ClampAlpha(alpha))
        {
        }

        /// <summary>清空计数与均值，回到未采样状态。</summary>
        void Reset() noexcept
        {
            value_ = 0.0;
            count_ = 0;
            samples_ = 0;
        }

        /// <summary>加入一个样本；首个样本直接作为初值。</summary>
        /// <param name="sample">样本值。</param>
        void Update(Float64 sample) noexcept
        {
            if (count_ == 0)
            {
                value_ = sample;
                count_ = 1;
            }
            else
            {
                value_ += alpha_ * (sample - value_);
            }
            ++samples_;
        }

        /// <summary>是否已采样至少一次。</summary>
        /// <returns>已采样返回 true。</returns>
        [[nodiscard]] bool IsPrimed() const noexcept { return count_ != 0; }

        /// <summary>当前指数平均。</summary>
        /// <returns>均值；未采样时为 0。</returns>
        [[nodiscard]] Float64 Value() const noexcept { return value_; }

        /// <summary>累计样本数。</summary>
        /// <returns>样本总数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_; }

        /// <summary>当前平滑系数。</summary>
        /// <returns>0..1 之间的系数。</returns>
        [[nodiscard]] Float64 Alpha() const noexcept { return alpha_; }

        /// <summary>修改平滑系数。</summary>
        /// <param name="alpha">新系数，越界被钳制到 0..1。</param>
        void SetAlpha(Float64 alpha) noexcept { alpha_ = ClampAlpha(alpha); }

        /// <summary>纯函数形式推进一次均值。</summary>
        /// <param name="current">当前均值。</param>
        /// <param name="sample">新样本。</param>
        /// <param name="alpha">平滑系数（越界被钳制）。</param>
        /// <returns>更新后的均值。</returns>
        [[nodiscard]] static Float64 Step(Float64 current, Float64 sample,
                                          Float64 alpha) noexcept
        {
            const Float64 clamped = ClampAlpha(alpha);
            return current + clamped * (sample - current);
        }

    private:
        /// <summary>把系数钳制到 0..1；NaN 视为 0。</summary>
        /// <param name="value">输入系数。</param>
        /// <returns>钳制结果。</returns>
        [[nodiscard]] static Float64 ClampAlpha(Float64 value) noexcept
        {
            if (!(value >= 0.0)) { return 0.0; }
            if (value > 1.0) { return 1.0; }
            return value;
        }

        Float64 alpha_ = 0.2;
        Float64 value_ = 0.0;
        SizeType count_ = 0;
        SizeType samples_ = 0;
    };
}  // namespace ASL::Diagnostics

// ---- 合并自 Diagnostics/ThroughputStats.h ----
// ============================================================================
//  ASL/Diagnostics/ThroughputStats.h
//  滑动窗口吞吐统计：外部环形样本、总和数据与极值/均值查询
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  性能监控常只需最近 N 次采样的总量、峰值与平均值，而不需要保留历史
//  对象。本文件在调用方 UInt64 数组上维护环形窗口与累加和，Add 为 O(1)
//  写点与 O(n) 窗口极值重算，均值以浮点输出，零额外分配。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Diagnostics
{
    /// <summary>绑定外部数组的滑动窗口数值统计器。</summary>
    class ThroughputStats final
    {
    public:
        /// <summary>构造未绑定的空统计器。</summary>
        ThroughputStats() noexcept = default;

        /// <summary>绑定样本数组并清空统计。</summary>
        /// <param name="samples">UInt64 样本数组。</param>
        /// <param name="capacity">窗口容量。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt64* samples, SizeType capacity) noexcept
        {
            if (samples == nullptr || capacity == 0) { return false; }
            samples_ = samples;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空窗口与累计和。</summary>
        void Clear() noexcept
        {
            count_ = 0;
            head_ = 0;
            sum_ = 0;
        }

        /// <summary>当前窗口样本数。</summary>
        /// <returns>不超过容量的样本数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>窗口容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>加入一个样本，满窗口时覆盖最旧样本。</summary>
        /// <param name="value">样本值。</param>
        /// <returns>未绑定返回 false；成功返回 true。</returns>
        [[nodiscard]] bool Add(UInt64 value) noexcept
        {
            if (samples_ == nullptr) { return false; }
            if (count_ < capacity_)
            {
                samples_[(head_ + count_) % capacity_] = value;
                ++count_;
                sum_ += value;
            }
            else
            {
                sum_ += value - samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1) % capacity_;
            }
            return true;
        }

        /// <summary>窗口内所有样本之和（UInt64 自然回绕）。</summary>
        /// <returns>累加和。</returns>
        [[nodiscard]] UInt64 Sum() const noexcept { return sum_; }

        /// <summary>窗口最小值。</summary>
        /// <param name="value">成功时写入最小值。</param>
        /// <returns>窗口非空返回 true。</returns>
        [[nodiscard]] bool Min(UInt64& value) const noexcept
        {
            if (count_ == 0) { return false; }
            UInt64 best = samples_[head_];
            for (SizeType i = 1; i < count_; ++i)
            {
                const UInt64 current = samples_[(head_ + i) % capacity_];
                if (current < best) { best = current; }
            }
            value = best;
            return true;
        }

        /// <summary>窗口最大值。</summary>
        /// <param name="value">成功时写入最大值。</param>
        /// <returns>窗口非空返回 true。</returns>
        [[nodiscard]] bool Max(UInt64& value) const noexcept
        {
            if (count_ == 0) { return false; }
            UInt64 best = samples_[head_];
            for (SizeType i = 1; i < count_; ++i)
            {
                const UInt64 current = samples_[(head_ + i) % capacity_];
                if (current > best) { best = current; }
            }
            value = best;
            return true;
        }

        /// <summary>计算窗口均值。</summary>
        /// <param name="value">成功时写入均值。</param>
        /// <returns>窗口非空返回 true。</returns>
        [[nodiscard]] bool Average(double& value) const noexcept
        {
            if (count_ == 0) { return false; }
            value = static_cast<double>(sum_) / static_cast<double>(count_);
            return true;
        }

    private:
        UInt64* samples_ = nullptr;
        SizeType capacity_ = 0;
        SizeType count_ = 0;
        SizeType head_ = 0;
        UInt64 sum_ = 0;
    };
}  // namespace ASL::Diagnostics

// ---- 合并自 Diagnostics/EwmaFast.h（已移除 Fast 后缀）----
namespace ASL::Diagnostics
{
    /// <summary>指数加权移动平均（单状态更新，无分配）。</summary>
    /// <remarks>
    /// 更新式 y += alpha * (x - y) 在 alpha 较小时数值稳定，
    /// 且只需一次乘加；另给出由"半衰期样本数"换算 alpha 的辅助函数。
    /// </remarks>
    class Ewma final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ewma() = delete;
        /// <summary>更新一次。</summary>
        /// <param name="state">当前平均值（就地更新）。</param>
        /// <param name="sample">新样本。</param>
        /// <param name="alpha">平滑系数 (0,1]。</param>
        /// <returns>更新后的平均值。</returns>
        static double Update(double& state, double sample, double alpha) noexcept
        {
            state += alpha * (sample - state);
            return state;
        }
        /// <summary>批量更新。</summary>
        /// <param name="state">当前平均值。</param>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本数。</param>
        /// <param name="alpha">平滑系数。</param>
        /// <returns>更新后的平均值。</returns>
        static double UpdateAll(double& state, const double* samples, SizeType count,
                                double alpha) noexcept
        {
            if (samples == nullptr) { return state; }
            for (SizeType i = 0; i < count; ++i) { Update(state, samples[i], alpha); }
            return state;
        }
        /// <summary>按等效窗口长度换算 alpha。</summary>
        /// <param name="span">等效窗口样本数。</param>
        /// <returns>alpha = 2/(span+1)；非法输入返回 1。</returns>
        [[nodiscard]] static double AlphaForSpan(double span) noexcept
        {
            if (!(span > 0.0)) { return 1.0; }
            return 2.0 / (span + 1.0);
        }
        /// <summary>预热：直接用前 n 个样本的算术平均作为初值。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本数。</param>
        /// <returns>初值；空数组返回 0。</returns>
        [[nodiscard]] static double Seed(const double* samples, SizeType count) noexcept
        {
            if (samples == nullptr || count == 0) { return 0.0; }
            double sum = 0.0;
            for (SizeType i = 0; i < count; ++i) { sum += samples[i]; }
            return sum / static_cast<double>(count);
        }
    };
}

// ---- 合并自 Diagnostics/SampleDownFast.h（已移除 Fast 后缀）----
namespace ASL::Diagnostics
{
    /// <summary>等间隔抽样（保留首尾）。</summary>
    /// <remarks>
    /// 指标序列降采样时最关心趋势与端点；这里用定点步长
    /// （累加而不是每步乘法）选出近似等距的下标，并保证最后一个样本入选。
    /// </remarks>
    class SampleDown final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SampleDown() = delete;
        /// <summary>抽样到输出数组。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入的样本数。</returns>
        static SizeType Sample(const Int32* values, SizeType count, Int32* output,
                               SizeType capacity) noexcept
        {
            if (values == nullptr || output == nullptr || count == 0 || capacity == 0) { return 0; }
            if (count <= capacity)
            {
                for (SizeType i = 0; i < count; ++i) { output[i] = values[i]; }
                return count;
            }
            SizeType written = 0;
            SizeType index = 0;
            for (SizeType i = 0; i < capacity; ++i)
            {
                output[written++] = values[index];
                index += count / capacity;
                if (index >= count) { index = count - 1; }
            }
            output[capacity - 1] = values[count - 1];
            return written;
        }
        /// <summary>取指定比例的抽样下标。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="sampleCount">希望样本数。</param>
        /// <param name="index">第 index 个样本的原始下标。</param>
        /// <returns>调整后的样本数。</returns>
        [[nodiscard]] static SizeType SourceIndex(SizeType count, SizeType sampleCount,
                                                  SizeType index) noexcept
        {
            if (count == 0 || sampleCount == 0) { return 0; }
            if (sampleCount >= count) { return index < count ? index : count - 1; }
            const SizeType step = count / sampleCount;
            SizeType source = index * step;
            if (source >= count) { source = count - 1; }
            return source;
        }
        /// <summary>计算平均值（抽样后比较趋势时使用）。</summary>
        /// <param name="values">序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平均值；空序列返回 0。</returns>
        [[nodiscard]] static double Mean(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0.0; }
            double sum = 0.0;
            for (SizeType i = 0; i < count; ++i) { sum += static_cast<double>(values[i]); }
            return sum / static_cast<double>(count);
        }
    };
}
