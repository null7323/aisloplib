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

        public:
        /// <summary>Murmur3 64 位雪崩混合（无分支、无随机访问）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>混合后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Mix64(UInt64 value) noexcept
        {
            value ^= value >> 33;
            value *= 0xFF51AFD7ED558CCDull;
            value ^= value >> 33;
            value *= 0xC4CEB9FE1A85EC53ull;
            return value ^ (value >> 33);
        }

        /// <summary>32 位整数扩位混合（低位分辨率友好）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>混合后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Mix32(UInt32 value) noexcept
        {
            UInt64 v = static_cast<UInt64>(value) * 0x9E3779B97F4A7C15ull;
            v = (v ^ (v >> 30)) * 0xBF58476D1CE4E5B9ull;
            return v ^ (v >> 27);
        }

        /// <summary>顺序敏感哈希组合（黄金比例混合）。</summary>
        /// <param name="seed">已有哈希。</param>
        /// <param name="value">待混入的值。</param>
        /// <returns>组合后的哈希。</returns>
        [[nodiscard]] static UInt64 CombineHash(UInt64 seed, UInt64 value) noexcept
        {
            return Mix64(seed ^ (value + 0x9E3779B97F4A7C15ull + (seed << 6) + (seed >> 2)));
        }

        /// <summary>短字节序列快速非密码学指纹（FNV-1a + 末尾雪崩）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="seed">可选种子。</param>
        /// <returns>64 位指纹；空输入返回种子混合值。</returns>
        [[nodiscard]] static UInt64 HashBytesLite(const UInt8* data, SizeType length, UInt64 seed = 0) noexcept
        {
            UInt64 hash = seed == 0 ? 0xCBF29CE484222325ull : seed;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    hash = (hash ^ static_cast<UInt64>(data[i])) * 0x100000001B3ull;
                }
            }
            return Mix64(hash);
        }

        /// <summary>以空字符结尾字符串的快速指纹。</summary>
        /// <param name="text">输入 C 字符串，可为 nullptr。</param>
        /// <returns>64 位指纹。</returns>
        [[nodiscard]] static UInt64 HashStringLite(const char* text) noexcept
        {
            if (text == nullptr) { return Mix64(0xCBF29CE484222325ull); }
            UInt64 hash = 0xCBF29CE484222325ull;
            for (const char* cursor = text; *cursor != '\0'; ++cursor)
            {
                hash = (hash ^ static_cast<UInt64>(static_cast<unsigned char>(*cursor))) * 0x100000001B3ull;
            }
            return Mix64(hash);
        }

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
#include "MetricPerfKernels.h"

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

        public:
        /// <summary>从 64 位字中提取任意位段；width 为 0 返回 0。</summary>
        /// <param name="value">源字。</param>
        /// <param name="offset">起始位。</param>
        /// <param name="width">位宽。</param>
        /// <returns>提取的位段值。</returns>
        [[nodiscard]] static UInt64 ExtractBits(UInt64 value, SizeType offset, SizeType width) noexcept
        {
            if (width == 0 || offset >= 64) { return 0; }
            const UInt64 shifted = value >> offset;
            const UInt64 mask = width >= 64 - offset ? (~0ull << (64 - offset)) : ((1ull << width) - 1ull);
            return shifted & mask;
        }

        /// <summary>把位段写入目标字的指定位置（先清零再写入）。</summary>
        /// <param name="target">目标字。</param>
        /// <param name="field">待写入位段。</param>
        /// <param name="offset">起始位。</param>
        /// <param name="width">位宽。</param>
        /// <returns>更新后的字。</returns>
        [[nodiscard]] static UInt64 InsertBits(UInt64 target, UInt64 field, SizeType offset, SizeType width) noexcept
        {
            if (width == 0 || offset >= 64) { return target; }
            const UInt64 mask = width >= 64 - offset ? (~0ull << (64 - offset)) : ((1ull << width) - 1ull);
            return (target & ~(mask << offset)) | ((field & mask) << offset);
        }

        /// <summary>整数最高置位位置加一（0 返回 0）。</summary>
        /// <param name="value">输入无符号整数。</param>
        /// <returns>有效二进制位数。</returns>
        [[nodiscard]] static SizeType BitLength(UInt64 value) noexcept
        {
            SizeType bits = 0;
            while (value != 0) { ++bits; value >>= 1; }
            return bits;
        }

        /// <summary>向上取整到 2 的幂（不超过 2 的 63 次方）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>不小于输入的最小 2 的幂。</returns>
        [[nodiscard]] static UInt64 RoundUpPow2(UInt64 value) noexcept
        {
            if (value <= 1) { return 1; }
            if (value > (1ull << 63)) { return 1ull << 63; }
            UInt64 result = 1;
            while (result < value) { result <<= 1; }
            return result;
        }

        /// <summary>按 2 的幂对齐向下取整；alignment 非 2 的幂时退化为加法取模。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="alignment">对齐粒度。</param>
        /// <returns>对齐后的值。</returns>
        [[nodiscard]] static UInt64 AlignDown(UInt64 value, UInt64 alignment) noexcept
        {
            if (alignment == 0) { return value; }
            if ((alignment & (alignment - 1)) == 0) { return value & ~(alignment - 1); }
            return value - (value % alignment);
        }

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

        public:
        /// <summary>两个 64 位字的汉明距离（SWAR 位计数）。</summary>
        /// <param name="left">左侧字。</param>
        /// <param name="right">右侧字。</param>
        /// <returns>不同位的个数。</returns>
        [[nodiscard]] static SizeType HammingDistance(UInt64 left, UInt64 right) noexcept
        {
            UInt64 diff = left ^ right;
            diff = diff - ((diff >> 1) & 0x5555555555555555ull);
            diff = (diff & 0x3333333333333333ull) + ((diff >> 2) & 0x3333333333333333ull);
            diff = (diff + (diff >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<SizeType>((diff * 0x0101010101010101ull) >> 56);
        }

        /// <summary>两个位集的 Jaccard 相似度（交集除以并集）。</summary>
        /// <param name="left">左侧位集。</param>
        /// <param name="right">右侧位集。</param>
        /// <returns>0 到 1 的相似度。</returns>
        [[nodiscard]] static double JaccardBits(UInt64 left, UInt64 right) noexcept
        {
            const UInt64 both = left & right;
            const UInt64 either = left | right;
            if (either == 0) { return 1.0; }
            SizeType inter = 0, uni = 0;
            for (UInt64 v = both; v != 0; v &= v - 1) { ++inter; }
            for (UInt64 v = either; v != 0; v &= v - 1) { ++uni; }
            return static_cast<double>(inter) / static_cast<double>(uni);
        }

        /// <summary>带上限截断的编辑距离（第二串不超过 64 字符，超过上限返回 limit + 1）。</summary>
        /// <param name="first">第一串。</param>
        /// <param name="firstLength">第一串长度。</param>
        /// <param name="second">第二串。</param>
        /// <param name="secondLength">第二串长度，须不大于 64。</param>
        /// <param name="limit">距离上限。</param>
        /// <returns>编辑距离；超过上限或未支持长度返回 limit + 1。</returns>
        [[nodiscard]] static SizeType BoundedLevenshteinLite(const char* first, SizeType firstLength, const char* second, SizeType secondLength, SizeType limit) noexcept
        {
            if (first == nullptr || second == nullptr || secondLength > 64) { return limit + 1; }
            SizeType previous[65], current[65];
            for (SizeType j = 0; j <= secondLength; ++j) { previous[j] = j; }
            for (SizeType i = 1; i <= firstLength; ++i)
            {
                current[0] = i;
                SizeType rowBest = current[0];
                for (SizeType j = 1; j <= secondLength; ++j)
                {
                    const SizeType cost = first[i - 1] == second[j - 1] ? 0u : 1u;
                    SizeType best = previous[j] + 1;
                    if (current[j - 1] + 1 < best) { best = current[j - 1] + 1; }
                    if (previous[j - 1] + cost < best) { best = previous[j - 1] + cost; }
                    current[j] = best;
                    if (best < rowBest) { rowBest = best; }
                }
                if (rowBest > limit) { return limit + 1; }
                for (SizeType j = 0; j <= secondLength; ++j) { previous[j] = current[j]; }
            }
            return previous[secondLength] > limit ? limit + 1 : previous[secondLength];
        }

        /// <summary>基于字节直方图的近似相似度（允许精度损失，线性时间）。</summary>
        /// <param name="first">第一串。</param>
        /// <param name="firstLength">第一串长度。</param>
        /// <param name="second">第二串。</param>
        /// <param name="secondLength">第二串长度。</param>
        /// <returns>0 到 1 的相似度。</returns>
        [[nodiscard]] static double ApproxSimilarity(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
        {
            if (first == nullptr || second == nullptr || firstLength == 0 || secondLength == 0) { return 0.0; }
            SizeType histA[256] = {};
            SizeType histB[256] = {};
            for (SizeType i = 0; i < firstLength; ++i)
            {
                ++histA[static_cast<unsigned char>(first[i])];
            }
            for (SizeType i = 0; i < secondLength; ++i)
            {
                ++histB[static_cast<unsigned char>(second[i])];
            }
            SizeType distance = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                distance += histA[i] > histB[i] ? histA[i] - histB[i] : histB[i] - histA[i];
            }
            const SizeType scale = firstLength > secondLength ? firstLength : secondLength;
            return 1.0 - 0.5 * static_cast<double>(distance) / static_cast<double>(scale);
        }

        /// <summary>公共前缀长度（每次比较 8 字节块的快速路径）。</summary>
        /// <param name="first">第一串。</param>
        /// <param name="firstLength">第一串长度。</param>
        /// <param name="second">第二串。</param>
        /// <param name="secondLength">第二串长度。</param>
        /// <returns>公共前缀字符数。</returns>
        [[nodiscard]] static SizeType CommonPrefixLength(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
        {
            if (first == nullptr || second == nullptr) { return 0; }
            const SizeType limit = firstLength < secondLength ? firstLength : secondLength;
            SizeType index = 0;
            while (index + 8 <= limit)
            {
                UInt64 a = 0, b = 0;
                for (SizeType k = 0; k < 8; ++k)
                {
                    a |= static_cast<UInt64>(static_cast<unsigned char>(first[index + k])) << (k * 8);
                    b |= static_cast<UInt64>(static_cast<unsigned char>(second[index + k])) << (k * 8);
                }
                if (a != b) { break; }
                index += 8;
            }
            while (index < limit && first[index] == second[index]) { ++index; }
            return index;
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
