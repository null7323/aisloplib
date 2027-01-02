#pragma once

// ============================================================================
//  ASL/Mathematics/DdSketch.h
//  DDSketch —— 相对误差有界的流式分位数草图（可合并）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  已有的估计器各有硬伤：
//    P2QuantileEstimator  每个实例只能跟踪**一个**分位数，且没有误差界；
//    StreamingStatistics  只给均值/方差/极值，不含分位数；
//    Sketches（Bloom / Count-Min / HyperLogLog）解决的是去重/频次/基数。
//  DDSketch 一次吸收数据后可回答**任意**分位数，且给出可证明的相对误差上界，
//  还能把多个分片（多线程 / 多机器 / 多个时间窗）的草图直接合并。
//
//  算法（Masson & Sankararaman, VLDB 2019）
//  --------------------------------------------------------------------------
//  设相对精度 α ∈ (0,1)，γ = (1+α)/(1-α)。对 v > 0：
//      bucket(v) = ceil(log_γ v)  →  记录在键 i 的计数里
//  桶 i 代表区间 (γ^(i-1), γ^i]；查询时返回该区间的代表值
//      2·γ^i / (γ+1)
//  它是区间的对数中点，因此任意返回值的相对误差 ≤ α。负值按 |v| 对称记录，
//  0 单独计数，所以符号不会被抹掉。
//
//  与「精确分位数」的差别
//  --------------------------------------------------------------------------
//  * Quantile(q) 返回的是桶代表值，误差上界 α（不是采样误差）；
//  * 桶数量随动态范围增长，约为 O(log_γ(max/min))。相对精度 1% 时，
//    跨越 6 个数量级约需 700 个桶，内存远小于保存全量样本；
//  * 若需要**精确**分位数，请用 sorted 容器或 QuickSelect。
//
//  行为约定
//  --------------------------------------------------------------------------
//  * α 必须严格在 (0,1)；构造/参数非法抛 ArgumentOutOfRange；
//  * 空草图 Quantile 抛 InvalidOperationException，TryQuantile 返回 false；
//  * Merge 要求两边 α 相同（按位比较），否则拒绝并返回 false；
//  * NaN / ±Inf 被忽略（不计入 Count），保证桶索引有限；
//  * 所有计数用 UInt64，Add(value, weight) 支持加权（权重 0 直接忽略）。
// ============================================================================

#include "../Collections/SortedDictionary.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <cmath>
#include <limits>

namespace ASL::Mathematics
{
    /// <summary>DDSketch：相对误差有界的流式分位数草图。</summary>
    class DdSketch final
    {
    public:
        /// <summary>默认相对精度 1%。</summary>
        static constexpr Float64 DefaultRelativeAccuracy = 0.01;

        /// <summary>构造空草图。</summary>
        /// <param name="relativeAccuracy">相对精度 α，严格位于 (0,1)。</param>
        explicit DdSketch(Float64 relativeAccuracy = DefaultRelativeAccuracy)
            : alpha(relativeAccuracy)
        {
            if (!(relativeAccuracy > 0.0 && relativeAccuracy < 1.0))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("relativeAccuracy");
            }
            gamma = (1.0 + relativeAccuracy) / (1.0 - relativeAccuracy);
            logGamma = std::log(gamma);
        }

        /// <summary>相对精度 α。</summary>
        [[nodiscard]] Float64 RelativeAccuracy() const noexcept { return alpha; }

        /// <summary>样本总数（含权重）。</summary>
        [[nodiscard]] UInt64 Count() const noexcept { return count; }

        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return count == 0; }

        /// <summary>当前占用的桶数（正负合计，不含 0 桶）。</summary>
        [[nodiscard]] SizeType BucketCount() const noexcept
        {
            return positive.Count() + negative.Count();
        }

        /// <summary>加入一个样本。</summary>
        void Add(Float64 value)
        {
            Add(value, 1);
        }

        /// <summary>加入带权重的样本。</summary>
        /// <param name="value">样本值；NaN / ±Inf 被忽略。</param>
        /// <param name="weight">权重，0 表示忽略。</param>
        void Add(Float64 value, UInt64 weight)
        {
            if (weight == 0) { return; }
            if (!std::isfinite(value)) { return; }

            if (value > 0.0)
            {
                Increment(positive, BucketIndex(value), weight);
            }
            else if (value < 0.0)
            {
                Increment(negative, BucketIndex(-value), weight);
            }
            else
            {
                zeroCount += weight;
            }
            count += weight;
            if (count == weight || value < minimum) { minimum = value; }
            if (count == weight || value > maximum) { maximum = value; }
        }

        /// <summary>合并另一个同精度草图。</summary>
        /// <returns>精度不一致时返回 false，且不修改自身。</returns>
        bool Merge(const DdSketch& other)
        {
            if (alpha != other.alpha) { return false; }
            if (other.count == 0) { return true; }

            MergeInto(positive, other.positive);
            MergeInto(negative, other.negative);
            zeroCount += other.zeroCount;
            if (count == 0)
            {
                minimum = other.minimum;
                maximum = other.maximum;
            }
            else
            {
                if (other.minimum < minimum) { minimum = other.minimum; }
                if (other.maximum > maximum) { maximum = other.maximum; }
            }
            count += other.count;
            return true;
        }

        /// <summary>查询分位数；空草图抛 InvalidOperationException。</summary>
        /// <param name="q">分位数，必须在 [0,1]。</param>
        [[nodiscard]] Float64 Quantile(Float64 q) const
        {
            Float64 result = 0.0;
            if (!TryQuantile(q, result))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("DdSketch is empty");
            }
            return result;
        }

        /// <summary>查询分位数；空草图或 q 越界返回 false。</summary>
        [[nodiscard]] bool TryQuantile(Float64 q, Float64& result) const
        {
            if (!(q >= 0.0 && q <= 1.0)) { return false; }
            if (count == 0) { return false; }

            // rank 为 1-based：第 ceil(q * count) 个样本（q=0 时取第 1 个）
            UInt64 rank = static_cast<UInt64>(std::ceil(q * static_cast<Float64>(count)));
            if (rank == 0) { rank = 1; }
            if (rank > count) { rank = count; }

            // 负值区间在前（按数值升序 = 绝对值**降序**），随后是 0，再是正值
            const UInt64 belowZero = negativeTotal();
            if (rank <= belowZero)
            {
                result = SelectFromNegative(rank);
                return true;
            }
            rank -= belowZero;
            if (rank <= zeroCount)
            {
                result = 0.0;
                return true;
            }
            rank -= zeroCount;
            result = SelectFrom(positive, rank);
            return true;
        }

        /// <summary>最小值（无样本时为 0）。</summary>
        [[nodiscard]] Float64 Minimum() const noexcept { return count == 0 ? 0.0 : minimum; }
        /// <summary>最大值（无样本时为 0）。</summary>
        [[nodiscard]] Float64 Maximum() const noexcept { return count == 0 ? 0.0 : maximum; }

        /// <summary>清空所有桶但保留精度设置。</summary>
        void Clear() noexcept
        {
            positive.Clear();
            negative.Clear();
            zeroCount = 0;
            count = 0;
            minimum = 0.0;
            maximum = 0.0;
        }

    private:
        /// <summary>别名 <c>Buckets</c>：等价于声明中的目标类型。</summary>
        using Buckets = Collections::SortedDictionary<Int32, UInt64>;

        /// <summary>v &gt; 0 的桶下标；用 log 定位后再按精确边界校正，避免浮点抖动错桶。</summary>
        [[nodiscard]] Int32 BucketIndex(Float64 value) const noexcept
        {
            Int32 index = static_cast<Int32>(std::ceil(std::log(value) / logGamma));
            // 桶 i 的覆盖区间是 (γ^(i-1), γ^i]；用真实边界校正，而不是代表值
            // （代表值 2γ^i/(γ+1) 比上界小约 2α，直接比较会系统性地偏桶）。
            while (Boundary(index - 1) >= value) { --index; }   // value ≤ γ^(index-1) → 桶太小
            while (Boundary(index) < value) { ++index; }        // value > γ^index → 桶太大
            return index;
        }

        /// <summary>γ^i（桶 i 的闭区间上界）。</summary>
        [[nodiscard]] Float64 Boundary(Int32 index) const noexcept
        {
            return std::pow(gamma, static_cast<Float64>(index));
        }

        /// <summary>桶代表值 2·γ^i/(γ+1)。</summary>
        [[nodiscard]] Float64 Representative(Int32 index) const noexcept
        {
            return 2.0 * std::pow(gamma, static_cast<Float64>(index)) / (gamma + 1.0);
        }

        static void Increment(Buckets& buckets, Int32 index, UInt64 weight)
        {
            UInt64 current = 0;
            if (buckets.TryGetValue(index, current))
            {
                buckets.SetItem(index, current + weight);
            }
            else
            {
                buckets.Add(index, weight);
            }
        }

        static void MergeInto(Buckets& destination, const Buckets& source)
        {
            for (auto it = source.CBegin(); it != source.CEnd(); ++it)
            {
                const Int32 key = (*it).First;
                const UInt64 value = (*it).Second;
                UInt64 current = 0;
                if (destination.TryGetValue(key, current)) { destination.SetItem(key, current + value); }
                else { destination.Add(key, value); }
            }
        }

        [[nodiscard]] UInt64 negativeTotal() const noexcept
        {
            UInt64 total = 0;
            for (auto it = negative.CBegin(); it != negative.CEnd(); ++it)
            {
                total += (*it).Second;
            }
            return total;
        }

        /// <summary>在升序桶里找第 rank 个样本（1-based）的代表值。</summary>
        [[nodiscard]] Float64 SelectFrom(const Buckets& buckets, UInt64 rank) const
        {
            UInt64 accumulated = 0;
            for (auto it = buckets.CBegin(); it != buckets.CEnd(); ++it)
            {
                accumulated += (*it).Second;
                if (accumulated >= rank)
                {
                    return Representative((*it).First);
                }
            }
            return 0.0;
        }

        /// <summary>
        /// 负值样本按**数值升序**排列，等价于按绝对值**降序**；
        /// 而桶按 |v| 升序存储，所以这里从尾部向前累计。
        /// </summary>
        [[nodiscard]] Float64 SelectFromNegative(UInt64 rank) const
        {
            UInt64 accumulated = 0;
            for (auto it = negative.RBegin(); it != negative.REnd(); ++it)
            {
                accumulated += (*it).Second;
                if (accumulated >= rank)
                {
                    return -Representative((*it).First);
                }
            }
            return 0.0;
        }

        Float64 alpha = DefaultRelativeAccuracy;
        Float64 gamma = 1.0;
        Float64 logGamma = 1.0;
        Float64 minimum = 0.0;
        Float64 maximum = 0.0;
        UInt64 count = 0;
        UInt64 zeroCount = 0;
        Buckets positive;
        Buckets negative;
    };
}  // namespace ASL::Mathematics
