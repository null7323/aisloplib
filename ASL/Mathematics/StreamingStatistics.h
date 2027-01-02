#pragma once

// ============================================================================
//  ASL/Mathematics/StreamingStatistics.h
//  单遍 / 常数内存的流式统计工具
//
//  内容
//  --------------------------------------------------------------------------
//    * ExponentialMovingAverage —— EMA（指数加权移动平均）
//    * SlidingWindowStatistics  —— 固定窗口的均值 / 方差 / 极值（环形缓冲）
//    * StreamingMoments         —— Welford 在线方差，支持两批结果 Merge
//    * P2QuantileEstimator      —— P² 算法，O(1) 内存估计任意分位数
//
//  为什么不用「保存全部样本再排序」
//  --------------------------------------------------------------------------
//    日志/监控/嵌入式场景里数据量无上界，内存必须 O(1)。EMA、Welford 与
//    P² 都只保留少量状态；滑动窗口保留最近 N 个值是为了精确的窗口语义。
//    P² 是近似算法（五个标记点的抛物线插值），不是精确分位数。
//    注意：SlidingWindowStatistics 用「和 / 平方和」做增量淘汰，数值量级
//    极大且方差极小时会有浮点抵消；这种场景请用 StreamingMoments（Welford）。
// ============================================================================

#include "../Core/Types.h"
#include "ScalarTraits.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>指数加权移动平均（EMA）。</summary>
    template <typename T = Float64>
    class ExponentialMovingAverage final
    {
    private:
        /// <summary>平滑系数 alpha。</summary>
        T alpha_ = ScalarTraits<T>::Zero();
        /// <summary>当前均值。</summary>
        T value_ = ScalarTraits<T>::Zero();
        /// <summary>已加入的样本数。</summary>
        UInt64 count_ = 0;

    public:
        /// <summary>按平滑系数构造。</summary>
        /// <param name="alpha">alpha，必须在 (0,1]。</param>
        explicit ExponentialMovingAverage(T alpha) : alpha_(alpha)
        {
            if (!(alpha > ScalarTraits<T>::Zero() && alpha <= ScalarTraits<T>::One()))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("alpha");
            }
        }

        /// <summary>按等效窗口跨度构造，alpha = 2 / (span + 1)。</summary>
        /// <param name="span">窗口跨度，至少 1。</param>
        /// <returns>EMA 实例。</returns>
        [[nodiscard]] static ExponentialMovingAverage FromSpan(SizeType span)
        {
            if (span == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("span");
            }
            return ExponentialMovingAverage(ScalarTraits<T>::FromDouble(2.0) / (ScalarTraits<T>::FromSize(span) + ScalarTraits<T>::One()));
        }

        /// <summary>平滑系数。</summary>
        /// <returns>alpha。</returns>
        [[nodiscard]] T Alpha() const noexcept { return alpha_; }

        /// <summary>已加入样本数。</summary>
        /// <returns>样本数。</returns>
        [[nodiscard]] UInt64 Count() const noexcept { return count_; }

        /// <summary>当前 EMA 值（尚无样本时为 0）。</summary>
        /// <returns>EMA。</returns>
        [[nodiscard]] T Value() const noexcept { return value_; }

        /// <summary>加入一个样本。</summary>
        /// <param name="sample">样本值。</param>
        void Add(T sample) noexcept
        {
            if (count_ == 0) { value_ = sample; }
            else { value_ += alpha_ * (sample - value_); }
            ++count_;
        }

        /// <summary>重置状态。</summary>
        void Reset() noexcept
        {
            value_ = ScalarTraits<T>::Zero();
            count_ = 0;
        }
    };

    /// <summary>固定容量滑动窗口统计（精确窗口语义）。</summary>
    template <typename T = Float64>
    class SlidingWindowStatistics final
    {
    private:
        /// <summary>环形缓冲。</summary>
        std::vector<T> buffer_;
        /// <summary>窗口容量。</summary>
        SizeType capacity_ = 0;
        /// <summary>下一个写入位置。</summary>
        SizeType head_ = 0;
        /// <summary>当前有效样本数。</summary>
        SizeType count_ = 0;
        /// <summary>窗口内求和。</summary>
        T sum_ = ScalarTraits<T>::Zero();
        /// <summary>窗口内平方和。</summary>
        T squareSum_ = ScalarTraits<T>::Zero();

    public:
        /// <summary>按容量构造。</summary>
        /// <param name="capacity">窗口容量，至少 1。</param>
        explicit SlidingWindowStatistics(SizeType capacity)
            : buffer_(capacity, ScalarTraits<T>::Zero()), capacity_(capacity)
        {
            if (capacity == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("capacity");
            }
        }

        /// <summary>窗口容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>当前窗口内样本数。</summary>
        /// <returns>样本数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>窗口是否已满。</summary>
        /// <returns>已满时 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept { return count_ == capacity_; }

        /// <summary>窗口内求和。</summary>
        /// <returns>和。</returns>
        [[nodiscard]] T Sum() const noexcept { return sum_; }

        /// <summary>加入一个样本，超过容量时淘汰最旧样本。</summary>
        /// <param name="sample">样本值。</param>
        void Add(T sample) noexcept
        {
            if (count_ == capacity_)
            {
                const T evicted = buffer_[head_];
                sum_ -= evicted;
                squareSum_ -= evicted * evicted;
            }
            else
            {
                ++count_;
            }
            buffer_[head_] = sample;
            sum_ += sample;
            squareSum_ += sample * sample;
            head_ = (head_ + 1) % capacity_;
        }

        /// <summary>窗口内均值（空窗口为 0）。</summary>
        /// <returns>均值。</returns>
        [[nodiscard]] T Mean() const noexcept
        {
            return count_ == 0 ? ScalarTraits<T>::Zero() : sum_ / ScalarTraits<T>::FromSize(count_);
        }

        /// <summary>窗口内总体方差（空窗口为 0）。</summary>
        /// <returns>方差。</returns>
        [[nodiscard]] T Variance() const noexcept
        {
            if (count_ == 0) { return ScalarTraits<T>::Zero(); }
            const T n = ScalarTraits<T>::FromSize(count_);
            const T mean = sum_ / n;
            const T value = squareSum_ / n - mean * mean;
            return value > ScalarTraits<T>::Zero() ? value : ScalarTraits<T>::Zero();
        }

        /// <summary>窗口内总体标准差。</summary>
        /// <returns>标准差。</returns>
        [[nodiscard]] T StandardDeviation() const noexcept
        {
            return ScalarTraits<T>::Sqrt(Variance());
        }

        /// <summary>窗口内最小值（空窗口为 0，O(N) 扫描）。</summary>
        /// <returns>最小值。</returns>
        [[nodiscard]] T Minimum() const noexcept
        {
            if (count_ == 0) { return ScalarTraits<T>::Zero(); }
            T best = buffer_[0];
            for (SizeType i = 1; i < count_; ++i)
            {
                if (buffer_[i] < best) { best = buffer_[i]; }
            }
            return best;
        }

        /// <summary>窗口内最大值（空窗口为 0，O(N) 扫描）。</summary>
        /// <returns>最大值。</returns>
        [[nodiscard]] T Maximum() const noexcept
        {
            if (count_ == 0) { return ScalarTraits<T>::Zero(); }
            T best = buffer_[0];
            for (SizeType i = 1; i < count_; ++i)
            {
                if (buffer_[i] > best) { best = buffer_[i]; }
            }
            return best;
        }

        /// <summary>清空窗口。</summary>
        void Clear() noexcept
        {
            head_ = 0;
            count_ = 0;
            sum_ = ScalarTraits<T>::Zero();
            squareSum_ = ScalarTraits<T>::Zero();
        }
    };

    /// <summary>Welford 在线均值 / 方差累加器，可合并两批统计。</summary>
    template <typename T = Float64>
    class StreamingMoments final
    {
    private:
        /// <summary>样本数。</summary>
        UInt64 count_ = 0;
        /// <summary>当前均值。</summary>
        T mean_ = ScalarTraits<T>::Zero();
        /// <summary>离差平方和 M2。</summary>
        T m2_ = ScalarTraits<T>::Zero();
        /// <summary>最小值。</summary>
        T minimum_ = ScalarTraits<T>::Zero();
        /// <summary>最大值。</summary>
        T maximum_ = ScalarTraits<T>::Zero();

    public:
        /// <summary>构造空累加器。</summary>
        StreamingMoments() = default;

        /// <summary>样本数。</summary>
        /// <returns>样本数。</returns>
        [[nodiscard]] UInt64 Count() const noexcept { return count_; }

        /// <summary>当前均值（无样本为 0）。</summary>
        /// <returns>均值。</returns>
        [[nodiscard]] T Mean() const noexcept { return mean_; }

        /// <summary>最小值（无样本为 0）。</summary>
        /// <returns>最小值。</returns>
        [[nodiscard]] T Minimum() const noexcept { return minimum_; }

        /// <summary>最大值（无样本为 0）。</summary>
        /// <returns>最大值。</returns>
        [[nodiscard]] T Maximum() const noexcept { return maximum_; }

        /// <summary>样本方差（无偏，n-1 分母；样本不足 2 时为 0）。</summary>
        /// <returns>样本方差。</returns>
        [[nodiscard]] T Variance() const noexcept
        {
            return count_ < 2 ? ScalarTraits<T>::Zero() : m2_ / ScalarTraits<T>::FromSize(count_ - 1);
        }

        /// <summary>总体方差（n 分母）。</summary>
        /// <returns>总体方差。</returns>
        [[nodiscard]] T PopulationVariance() const noexcept
        {
            return count_ == 0 ? ScalarTraits<T>::Zero() : m2_ / ScalarTraits<T>::FromSize(count_);
        }

        /// <summary>样本标准差。</summary>
        /// <returns>标准差。</returns>
        [[nodiscard]] T StandardDeviation() const noexcept
        {
            return ScalarTraits<T>::Sqrt(Variance());
        }

        /// <summary>加入一个样本。</summary>
        /// <param name="sample">样本值。</param>
        void Add(T sample) noexcept
        {
            ++count_;
            const T delta = sample - mean_;
            mean_ += delta / ScalarTraits<T>::FromSize(count_);
            m2_ += delta * (sample - mean_);
            if (count_ == 1) { minimum_ = sample; maximum_ = sample; }
            else
            {
                if (sample < minimum_) { minimum_ = sample; }
                if (sample > maximum_) { maximum_ = sample; }
            }
        }

        /// <summary>合并另一批统计（Chan 并行方差公式）。</summary>
        /// <param name="other">另一批统计。</param>
        void Merge(const StreamingMoments& other) noexcept
        {
            if (other.count_ == 0) { return; }
            if (count_ == 0)
            {
                *this = other;
                return;
            }
            const T leftCount = ScalarTraits<T>::FromSize(count_);
            const T rightCount = ScalarTraits<T>::FromSize(other.count_);
            const T total = leftCount + rightCount;
            const T delta = other.mean_ - mean_;
            m2_ += other.m2_ + delta * delta * leftCount * rightCount / total;
            mean_ += delta * rightCount / total;
            count_ += other.count_;
            if (other.minimum_ < minimum_) { minimum_ = other.minimum_; }
            if (other.maximum_ > maximum_) { maximum_ = other.maximum_; }
        }

        /// <summary>清空统计。</summary>
        void Clear() noexcept
        {
            count_ = 0;
            mean_ = ScalarTraits<T>::Zero();
            m2_ = ScalarTraits<T>::Zero();
            minimum_ = ScalarTraits<T>::Zero();
            maximum_ = ScalarTraits<T>::Zero();
        }
    };

    /// <summary>P² 单遍分位数估计器（五个标记点，O(1) 内存）。</summary>
    template <typename T = Float64>
    class P2QuantileEstimator final
    {
    private:
        /// <summary>目标分位数 p。</summary>
        T quantile_ = ScalarTraits<T>::FromDouble(0.5);
        /// <summary>标记高度 q。</summary>
        T heights_[5] = {ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero()};
        /// <summary>标记实际位置 n。</summary>
        T positions_[5] = {ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero()};
        /// <summary>标记目标位置 n'。</summary>
        T desired_[5] = {ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero()};
        /// <summary>期望位置增量 dn'。</summary>
        T increments_[5] = {ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero()};
        /// <summary>已加入样本数。</summary>
        UInt64 count_ = 0;
        /// <summary>前五个样本（初始化用）。</summary>
        std::vector<T> initial_;

        /// <summary>抛物线插值后的新标记高度。</summary>
        /// <param name="index">标记下标。</param>
        /// <param name="direction">调整方向 ±1。</param>
        /// <returns>新高度。</returns>
        [[nodiscard]] T Parabolic(SizeType index, T direction) const noexcept
        {
            const T a = positions_[index] - positions_[index - 1];
            const T b = positions_[index + 1] - positions_[index];
            if (a <= ScalarTraits<T>::Zero() || b <= ScalarTraits<T>::Zero()) { return heights_[index]; }
            const T term = (a + direction) *
                                 (heights_[index + 1] - heights_[index]) / b +
                                 (b - direction) *
                                 (heights_[index] - heights_[index - 1]) / a;
            return heights_[index] + direction * term /
                   (positions_[index + 1] - positions_[index - 1]);
        }

        /// <summary>线性插值后的新标记高度。</summary>
        /// <param name="index">标记下标。</param>
        /// <param name="direction">调整方向 ±1。</param>
        /// <returns>新高度。</returns>
        [[nodiscard]] T Linear(SizeType index, T direction) const noexcept
        {
            const SizeType target = static_cast<SizeType>(
                static_cast<Int64>(index) + static_cast<Int64>(direction));
            const T denominator = positions_[target] - positions_[index];
            if (denominator == ScalarTraits<T>::Zero()) { return heights_[index]; }
            return heights_[index] + direction *
                   (heights_[target] - heights_[index]) / denominator;
        }

    public:
        /// <summary>按目标分位数构造。</summary>
        /// <param name="quantile">分位数 p，必须在 (0,1)。</param>
        explicit P2QuantileEstimator(T quantile) : quantile_(quantile)
        {
            if (!(quantile > ScalarTraits<T>::Zero() && quantile < ScalarTraits<T>::One()))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("quantile");
            }
            initial_.reserve(5);
            const T p = quantile;
            desired_[0] = ScalarTraits<T>::One();
            desired_[1] = ScalarTraits<T>::One() + ScalarTraits<T>::FromDouble(2.0) * p;
            desired_[2] = ScalarTraits<T>::One() + 4.0 * p;
            desired_[3] = ScalarTraits<T>::FromDouble(3.0) + ScalarTraits<T>::FromDouble(2.0) * p;
            desired_[4] = 5.0;
            increments_[0] = ScalarTraits<T>::Zero();
            increments_[1] = p / ScalarTraits<T>::FromDouble(2.0);
            increments_[2] = p;
            increments_[3] = (ScalarTraits<T>::One() + p) / ScalarTraits<T>::FromDouble(2.0);
            increments_[4] = ScalarTraits<T>::One();
        }

        /// <summary>目标分位数。</summary>
        /// <returns>p。</returns>
        [[nodiscard]] T Quantile() const noexcept { return quantile_; }

        /// <summary>已加入样本数。</summary>
        /// <returns>样本数。</returns>
        [[nodiscard]] UInt64 Count() const noexcept { return count_; }

        /// <summary>五个标记点是否已完成初始化（样本数 &gt;= 5）。</summary>
        /// <returns>已就绪时 true。</returns>
        [[nodiscard]] bool IsReady() const noexcept { return count_ >= 5; }

        /// <summary>加入一个样本。</summary>
        /// <param name="sample">样本值。</param>
        void Add(T sample)
        {
            if (count_ < 5)
            {
                initial_.push_back(sample);
                ++count_;
                if (count_ == 5)
                {
                    std::sort(initial_.begin(), initial_.end());
                    for (SizeType i = 0; i < 5; ++i)
                    {
                        heights_[i] = initial_[i];
                        positions_[i] = ScalarTraits<T>::FromSize(i + 1);
                    }
                }
                return;
            }

            SizeType cell = 3;
            if (sample < heights_[0])
            {
                heights_[0] = sample;
                cell = 0;
            }
            else if (sample >= heights_[4])
            {
                heights_[4] = sample;
                cell = 3;
            }
            else
            {
                for (SizeType i = 0; i < 4; ++i)
                {
                    if (sample < heights_[i + 1]) { cell = i; break; }
                }
            }
            for (SizeType i = cell + 1; i < 5; ++i) { positions_[i] += ScalarTraits<T>::One(); }
            for (SizeType i = 0; i < 5; ++i) { desired_[i] += increments_[i]; }

            for (SizeType i = 1; i < 4; ++i)
            {
                T delta = desired_[i] - positions_[i];
                const bool upward = delta >= ScalarTraits<T>::One() && positions_[i + 1] - positions_[i] > ScalarTraits<T>::One();
                const bool downward = delta <= (ScalarTraits<T>::Zero() - ScalarTraits<T>::One()) && positions_[i - 1] - positions_[i] < (ScalarTraits<T>::Zero() - ScalarTraits<T>::One());
                if (!upward && !downward) { continue; }
                const T direction = delta >= ScalarTraits<T>::Zero() ? ScalarTraits<T>::One() : (ScalarTraits<T>::Zero() - ScalarTraits<T>::One());
                delta = direction;
                T candidate = Parabolic(i, direction);
                if (!(heights_[i - 1] < candidate && candidate < heights_[i + 1]))
                {
                    candidate = Linear(i, direction);
                }
                heights_[i] = candidate;
                positions_[i] += direction;
            }
            ++count_;
        }

        /// <summary>当前分位数估计值。</summary>
        /// <returns>估计分位数。</returns>
        [[nodiscard]] T Estimate() const
        {
            if (count_ == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("P2QuantileEstimator has no samples");
            }
            if (count_ < 5)
            {
                std::vector<T> sorted = initial_;
                std::sort(sorted.begin(), sorted.end());
                const SizeType index = static_cast<SizeType>(
                    quantile_ * ScalarTraits<T>::FromSize(sorted.size() - 1));
                return sorted[index];
            }
            return heights_[2];
        }

        /// <summary>清空状态。</summary>
        void Clear() noexcept
        {
            count_ = 0;
            initial_.clear();
            for (SizeType i = 0; i < 5; ++i)
            {
                heights_[i] = ScalarTraits<T>::Zero();
                positions_[i] = ScalarTraits<T>::Zero();
            }
            desired_[0] = ScalarTraits<T>::One();
            desired_[1] = ScalarTraits<T>::One() + ScalarTraits<T>::FromDouble(2.0) * quantile_;
            desired_[2] = ScalarTraits<T>::One() + 4.0 * quantile_;
            desired_[3] = ScalarTraits<T>::FromDouble(3.0) + ScalarTraits<T>::FromDouble(2.0) * quantile_;
            desired_[4] = 5.0;
        }
    };
}
