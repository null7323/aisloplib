#pragma once

// ============================================================================
//  ASL/Numerics/Statistics.h
//  描述统计 / 分位数 / 直方图 / 相关与线性回归（纯计算，无状态）
//
//  与 ASL/Mathematics/Statistics.h 的分工
//  --------------------------------------------------------------------------
//  * Mathematics/Statistics.h 面向泛型 Span 与流式累加器，偏基础设施；
//  * 本头面向少量具体类型（double、Collections::List）的"一次算完"接口，
//    强调可直接交付的结果对象（DescriptiveStatistics / LinearModel）与
//    可打印文本（ToText / ToAscii），不依赖异常与第三方库。
//
//  口径约定
//  --------------------------------------------------------------------------
//  * 方差 / 标准差 / 协方差统一取**样本**口径（除以 n−1）；n 不足 2 时记 0，
//    不抛异常。这与 numpy 默认 ddof=1、Python statistics.variance 一致。
//  * 偏度取**总体**三阶中心矩定义 g1 = m3 / m2^(3/2)，不做无偏修正；
//    峰度取**超额**峰度 g2 = m4 / m2² − 3。m2 = 0（常量序列）时二者均记 0。
//  * 分位数采用 R type 7 / numpy 默认 linear 口径：位置 h = (n−1)·p，
//    在相邻次序统计量之间线性插值；p 先钳制到 [0, 1]。
//  * 所有排序都在内部副本上进行，不修改调用者数据，也不要求调用者预排序
//    （Quantiles::Value 例外：它接收的就是已排序数组）。
//
//  数值稳定性
//  --------------------------------------------------------------------------
//  * 均值与中心矩用两遍法：先求均值，再累加偏差的幂。相比 Σx^k 的单遍展开，
//    避免了"大均值 + 小方差"时灾难性相消；样本规模在 1e6 以内时 double
//    的相对误差通常在 1e-14 量级。
//  * 相关系数算出后钳制到 [−1, 1]，抵消舍入造成的 1+ε。
//  * 多元回归用正规方程 + 部分主元高斯消元；主元小于矩阵量级 1e-12 时判定
//    为奇异并返回 false，绝不写入半成品系数。
//
//  边界约定
//  --------------------------------------------------------------------------
//  * 空输入不抛异常：统计量返回 0，分位数返回 0，直方图返回全零计数。
//  * NaN / ±Inf 不做过滤：它们会按 IEEE 规则传播到均值、方差等结果；排序时
//    NaN 统一排在末尾，避免破坏严格弱序。需要干净结果时请先清洗输入。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <system_error>

namespace ASL::Numerics
{
    namespace StatisticsDetail
    {
        /// <summary>把 double 按最短往返形式追加到文本（不依赖 locale）。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">待追加的数值。</param>
        inline void AppendNumber(String& text, double value)
        {
            char buffer[64] = {};
            const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
            if (result.ec == std::errc())
            {
                text.Append(buffer, static_cast<SizeType>(result.ptr - buffer));
            }
            else
            {
                text.Append("nan");
            }
        }

        /// <summary>升序比较器：NaN 视为最大，保证严格弱序。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>left 应排在 right 之前时为 true。</returns>
        inline bool AscendingLess(double left, double right) noexcept
        {
            if (std::isnan(left)) { return false; }
            if (std::isnan(right)) { return true; }
            return left < right;
        }

        /// <summary>返回升序排序后的副本，不修改入参。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度相同的已排序新列表。</returns>
        inline Collections::List<double> SortedCopy(const double* values, SizeType count)
        {
            Collections::List<double> copy;
            if (values == nullptr || count == 0) { return copy; }
            copy.Reserve(count);
            for (SizeType i = 0; i < count; ++i) { copy.Add(values[i]); }
            if (count > 1)
            {
                std::sort(copy.Data(), copy.Data() + count, AscendingLess);
            }
            return copy;
        }

        /// <summary>返回升序排序后的副本（List 重载）。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度相同的已排序新列表。</returns>
        inline Collections::List<double> SortedCopy(const Collections::List<double>& values)
        {
            return SortedCopy(values.Data(), values.Count());
        }

        /// <summary>把 p 钳制到 [0, 1]；NaN 视为 0。</summary>
        /// <param name="p">原始分位点。</param>
        /// <returns>落在闭区间 [0, 1] 内的分位点。</returns>
        inline double ClampProbability(double p) noexcept
        {
            if (!(p >= 0.0)) { return 0.0; }
            if (p > 1.0) { return 1.0; }
            return p;
        }
    }  // namespace StatisticsDetail

    /// <summary>
    /// 一组样本的描述统计量（样本方差口径，空输入全部记 0）。
    /// </summary>
    /// <remarks>
    /// 适合一次性汇总；需要在线累加或分块合并时请用
    /// <c>ASL::Mathematics::Statistics::RunningStatistics</c>。
    /// </remarks>
    struct DescriptiveStatistics
    {
        /// <summary>样本个数。</summary>
        SizeType Count = 0;

        /// <summary>算术平均值；Count 为 0 时记 0。</summary>
        double Mean = 0.0;

        /// <summary>
        /// 样本方差（除以 n−1）；Count 小于 2 时记 0。
        /// </summary>
        double Variance = 0.0;

        /// <summary>样本标准差（Variance 的平方根）。</summary>
        double StandardDeviation = 0.0;

        /// <summary>最小值；空输入记 0。</summary>
        double Minimum = 0.0;

        /// <summary>最大值；空输入记 0。</summary>
        double Maximum = 0.0;

        /// <summary>中位数；偶数个样本取中间两个的平均值。</summary>
        double Median = 0.0;

        /// <summary>
        /// 总体三阶矩偏度 g1 = m3 / m2^(3/2)；m2 为 0 时记 0。
        /// </summary>
        double Skewness = 0.0;

        /// <summary>
        /// 超额峰度 g2 = m4 / m2² − 3（正态分布为 0）；m2 为 0 时记 0。
        /// </summary>
        double Kurtosis = 0.0;

        /// <summary>从裸数组计算全部统计量。</summary>
        /// <param name="values">样本数组；允许为 nullptr（此时按空输入处理）。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>填充好的统计量；空输入各字段均为 0。</returns>
        /// <remarks>
        /// 两遍法：先求均值，再累加二阶至四阶中心矩。复杂度 O(n)，排序求中位数
        /// 另需 O(n log n) 时间与 O(n) 临时空间。
        /// </remarks>
        [[nodiscard]] static DescriptiveStatistics Compute(const double* values, SizeType count)
        {
            DescriptiveStatistics result;
            result.Count = count;
            if (values == nullptr || count == 0) { return result; }

            double total = 0.0;
            double minimum = values[0];
            double maximum = values[0];
            for (SizeType i = 0; i < count; ++i)
            {
                const double value = values[i];
                total += value;
                if (value < minimum) { minimum = value; }
                if (value > maximum) { maximum = value; }
            }
            const double mean = total / static_cast<double>(count);
            result.Mean = mean;

            double m2 = 0.0;
            double m3 = 0.0;
            double m4 = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double delta = values[i] - mean;
                const double squared = delta * delta;
                m2 += squared;
                m3 += squared * delta;
                m4 += squared * squared;
            }

            if (count >= 2)
            {
                result.Variance = m2 / static_cast<double>(count - 1);
                result.StandardDeviation = std::sqrt(result.Variance);
            }

            result.Minimum = minimum;
            result.Maximum = maximum;

            const Collections::List<double> sorted = StatisticsDetail::SortedCopy(values, count);
            const SizeType middle = count / 2;
            if ((count % 2) != 0)
            {
                result.Median = sorted[middle];
            }
            else
            {
                result.Median = (sorted[middle - 1] + sorted[middle]) / 2.0;
            }

            const double n = static_cast<double>(count);
            const double populationM2 = m2 / n;
            if (populationM2 > 0.0)
            {
                const double populationM3 = m3 / n;
                const double populationM4 = m4 / n;
                result.Skewness = populationM3 / (populationM2 * std::sqrt(populationM2));
                result.Kurtosis = populationM4 / (populationM2 * populationM2) - 3.0;
            }
            return result;
        }

        /// <summary>从 List 计算全部统计量。</summary>
        /// <param name="values">样本列表。</param>
        /// <returns>填充好的统计量；空列表各字段均为 0。</returns>
        [[nodiscard]] static DescriptiveStatistics Compute(const Collections::List<double>& values)
        {
            return Compute(values.Data(), values.Count());
        }

        /// <summary>输出单行可读文本，便于日志与调试。</summary>
        /// <returns>
        /// 形如 <c>Count=5 Mean=3 Variance=2.5 StandardDeviation=1.58114 ...</c>
        /// 的单行文本；浮点用最短往返表示，不依赖 locale。
        /// </returns>
        [[nodiscard]] String ToText() const
        {
            String text;
            text.Append("Count=");
            StatisticsDetail::AppendNumber(text, static_cast<double>(Count));
            text.Append(" Mean=");
            StatisticsDetail::AppendNumber(text, Mean);
            text.Append(" Variance=");
            StatisticsDetail::AppendNumber(text, Variance);
            text.Append(" StandardDeviation=");
            StatisticsDetail::AppendNumber(text, StandardDeviation);
            text.Append(" Minimum=");
            StatisticsDetail::AppendNumber(text, Minimum);
            text.Append(" Maximum=");
            StatisticsDetail::AppendNumber(text, Maximum);
            text.Append(" Median=");
            StatisticsDetail::AppendNumber(text, Median);
            text.Append(" Skewness=");
            StatisticsDetail::AppendNumber(text, Skewness);
            text.Append(" Kurtosis=");
            StatisticsDetail::AppendNumber(text, Kurtosis);
            return text;
        }
    };

    /// <summary>
    /// 分位数工具（线性插值，R type 7 / numpy 默认口径）。
    /// </summary>
    class Quantiles final
    {
    public:
        /// <summary>五数概括：最小值、下四分位、中位数、上四分位、最大值。</summary>
        struct FiveNumber
        {
            /// <summary>最小值。</summary>
            double Minimum = 0.0;
            /// <summary>下四分位（p = 0.25）。</summary>
            double Q1 = 0.0;
            /// <summary>中位数（p = 0.50）。</summary>
            double Median = 0.0;
            /// <summary>上四分位（p = 0.75）。</summary>
            double Q3 = 0.0;
            /// <summary>最大值。</summary>
            double Maximum = 0.0;
        };

        /// <summary>从已升序排序的数组计算单个分位数。</summary>
        /// <param name="sortedValues">升序数组；调用者保证有序。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="p">分位点，先钳制到 [0, 1]；NaN 视为 0。</param>
        /// <returns>插值结果；空输入或 nullptr 返回 0。</returns>
        /// <remarks>
        /// 位置 h = (n−1)·p，取相邻两个次序统计量线性插值。n = 1 时恒返回
        /// 唯一元素；p = 0 返回最小值，p = 1 返回最大值。
        /// </remarks>
        [[nodiscard]] static double Value(const double* sortedValues, SizeType count, double p)
        {
            if (sortedValues == nullptr || count == 0) { return 0.0; }
            const double probability = StatisticsDetail::ClampProbability(p);
            if (count == 1) { return sortedValues[0]; }

            const double position = static_cast<double>(count - 1) * probability;
            const SizeType lower = static_cast<SizeType>(std::floor(position));
            const SizeType upper = static_cast<SizeType>(std::ceil(position));
            if (lower == upper) { return sortedValues[lower]; }

            const double fraction = position - static_cast<double>(lower);
            return sortedValues[lower] +
                   (sortedValues[upper] - sortedValues[lower]) * fraction;
        }

        /// <summary>对一组数据计算多个分位数。</summary>
        /// <param name="values">原始数据（无需排序）。</param>
        /// <param name="ps">分位点列表；不要求有序，逐项独立计算。</param>
        /// <returns>与 ps 等长的分位数值列表；values 为空时返回全 0。</returns>
        /// <remarks>内部只排序一次（O(n log n)），随后每个分位点为 O(1)。</remarks>
        [[nodiscard]] static Collections::List<double> Values(const Collections::List<double>& values,
                                                              const Collections::List<double>& ps)
        {
            const Collections::List<double> sorted = StatisticsDetail::SortedCopy(values);
            Collections::List<double> result;
            result.Reserve(ps.Count());
            for (SizeType i = 0; i < ps.Count(); ++i)
            {
                result.Add(Value(sorted.Data(), sorted.Count(), ps[i]));
            }
            return result;
        }

        /// <summary>计算五数概括。</summary>
        /// <param name="values">原始数据（无需排序）。</param>
        /// <returns>最小值、Q1、中位数、Q3、最大值；空输入各字段为 0。</returns>
        /// <remarks>
        /// 四分位与中位数统一走 <see cref="Value"/> 的线性插值定义，因此偶数
        /// 样本不会出现两种不同的"中位数"口径。IQR 可直接用 Q3 − Q1 得到。
        /// </remarks>
        [[nodiscard]] static FiveNumber Summary(const Collections::List<double>& values)
        {
            FiveNumber summary;
            if (values.Count() == 0) { return summary; }

            const Collections::List<double> sorted = StatisticsDetail::SortedCopy(values);
            summary.Minimum = sorted[0];
            summary.Maximum = sorted[sorted.Count() - 1];
            summary.Q1 = Value(sorted.Data(), sorted.Count(), 0.25);
            summary.Median = Value(sorted.Data(), sorted.Count(), 0.5);
            summary.Q3 = Value(sorted.Data(), sorted.Count(), 0.75);
            return summary;
        }
    };

    /// <summary>
    /// 等宽直方图（左闭右开，最后一个箱子的右端闭合）。
    /// </summary>
    /// <remarks>
    /// 典型用法：<c>const Histogram histogram = Histogram::Build(data, n, 20);</c>。
    /// 构建后对象不可变，只提供只读查询与 ASCII 渲染。
    /// </remarks>
    class Histogram final
    {
    private:
        SizeType binCountValue = 0;
        double binWidthValue = 0.0;
        double lowerBoundValue = 0.0;
        Collections::List<UInt64> countsValue;
        SizeType modeBinValue = 0;

    public:
        /// <summary>构造空直方图（0 个箱，渲染时只有表头）。</summary>
        Histogram() = default;

        /// <summary>按等宽分箱统计频数。</summary>
        /// <param name="values">样本数组；nullptr 按空输入处理。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="bins">箱数；小于 1 时按 1 处理。</param>
        /// <returns>构建好的直方图。</returns>
        /// <remarks>
        /// 箱宽 = (最大值 − 最小值) / bins；最大值归入最后一箱，避免浮点除法
        /// 恰好得到 bins 时越界。所有值相同时箱宽记 0，全部计数并入首箱。
        /// 空输入的箱宽与下界均为 0。
        /// </remarks>
        [[nodiscard]] static Histogram Build(const double* values, SizeType count, SizeType bins)
        {
            if (bins < 1) { bins = 1; }

            Histogram histogram;
            histogram.binCountValue = bins;
            histogram.countsValue = Collections::List<UInt64>(bins, UInt64{ 0 });
            if (values == nullptr || count == 0) { return histogram; }

            double minimum = values[0];
            double maximum = values[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (values[i] < minimum) { minimum = values[i]; }
                if (values[i] > maximum) { maximum = values[i]; }
            }
            histogram.lowerBoundValue = minimum;

            if (!(maximum > minimum))
            {
                histogram.binWidthValue = 0.0;
                histogram.countsValue[0] = static_cast<UInt64>(count);
                histogram.modeBinValue = 0;
                return histogram;
            }

            histogram.binWidthValue = (maximum - minimum) / static_cast<double>(bins);
            for (SizeType i = 0; i < count; ++i)
            {
                const double position = (values[i] - minimum) / histogram.binWidthValue;
                SizeType index = 0;
                if (position >= static_cast<double>(bins - 1))
                {
                    index = bins - 1;
                }
                else if (position > 0.0)
                {
                    index = static_cast<SizeType>(position);
                }
                ++histogram.countsValue[index];
            }

            UInt64 peak = 0;
            for (SizeType i = 0; i < bins; ++i)
            {
                if (histogram.countsValue[i] > peak)
                {
                    peak = histogram.countsValue[i];
                    histogram.modeBinValue = i;
                }
            }
            return histogram;
        }

        /// <summary>箱数。</summary>
        /// <returns>构建时指定的箱数（至少 1）；默认构造的空直方图为 0。</returns>
        [[nodiscard]] SizeType BinCount() const noexcept { return binCountValue; }

        /// <summary>箱宽。</summary>
        /// <returns>等宽分箱的宽度；空输入或全部值相同时为 0。</returns>
        [[nodiscard]] double BinWidth() const noexcept { return binWidthValue; }

        /// <summary>第一箱的下界。</summary>
        /// <returns>样本最小值；空直方图为 0。</returns>
        [[nodiscard]] double LowerBound() const noexcept { return lowerBoundValue; }

        /// <summary>各箱频数。</summary>
        /// <returns>长度为 BinCount() 的只读计数列表。</returns>
        [[nodiscard]] const Collections::List<UInt64>& Counts() const noexcept { return countsValue; }

        /// <summary>众数箱下标。</summary>
        /// <returns>频数最大的箱下标；并列时取最小下标，空直方图为 0。</returns>
        [[nodiscard]] SizeType ModeBin() const noexcept { return modeBinValue; }

        /// <summary>渲染为 ASCII 条形图。</summary>
        /// <param name="maxWidth">最长条形的字符数；0 表示只显示数字。</param>
        /// <returns>
        /// 首行为 <c>Histogram bins=... width=... lower=...</c>，其后每箱一行，
        /// 形如 <c>[0, 2) ###### 6</c>。非空箱至少画一个 <c>#</c>，因此小频数
        /// 也可见；空箱不画条形。
        /// </returns>
        [[nodiscard]] String ToAscii(SizeType maxWidth = 40) const
        {
            String text;
            text.Append("Histogram bins=");
            StatisticsDetail::AppendNumber(text, static_cast<double>(binCountValue));
            text.Append(" width=");
            StatisticsDetail::AppendNumber(text, binWidthValue);
            text.Append(" lower=");
            StatisticsDetail::AppendNumber(text, lowerBoundValue);
            text.Append('\n');

            UInt64 peak = 0;
            const SizeType countsValueCount = countsValue.Count();
            for (SizeType i = 0; i < countsValueCount; ++i)
            {
                if (countsValue[i] > peak) { peak = countsValue[i]; }
            }

            for (SizeType i = 0; i < countsValue.Count(); ++i)
            {
                const double left = lowerBoundValue + binWidthValue * static_cast<double>(i);
                const double right = left + binWidthValue;
                text.Append('[');
                StatisticsDetail::AppendNumber(text, left);
                text.Append(", ");
                StatisticsDetail::AppendNumber(text, right);
                const bool lastBin = (i + 1 == countsValue.Count());
                text.Append((binWidthValue == 0.0 || lastBin) ? "]" : ")");
                text.Append(' ');

                SizeType barLength = 0;
                if (peak > 0 && countsValue[i] > 0 && maxWidth > 0)
                {
                    barLength = static_cast<SizeType>(std::llround(
                        static_cast<double>(countsValue[i]) / static_cast<double>(peak) *
                        static_cast<double>(maxWidth)));
                    if (barLength == 0) { barLength = 1; }
                }
                for (SizeType k = 0; k < barLength; ++k) { text.Append('#'); }
                if (barLength == 0) { text.Append(' '); }
                text.Append(' ');
                StatisticsDetail::AppendNumber(text, static_cast<double>(countsValue[i]));
                text.Append('\n');
            }
            return text;
        }
    };

    /// <summary>
    /// 相关与协方差工具（样本口径，长度不足或方差为 0 时返回 0）。
    /// </summary>
    class Correlation final
    {
    public:
        /// <summary>样本协方差（除以 n−1）。</summary>
        /// <param name="x">第一组观测。</param>
        /// <param name="y">第二组观测。</param>
        /// <param name="count">两组共同的观测个数。</param>
        /// <returns>协方差；count 小于 2 或指针为空时返回 0。</returns>
        /// <remarks>两遍法：先求各自均值，再累加偏差乘积，避免大均值相消。</remarks>
        [[nodiscard]] static double Covariance(const double* x, const double* y, SizeType count)
        {
            if (x == nullptr || y == nullptr || count < 2) { return 0.0; }

            double totalX = 0.0;
            double totalY = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                totalX += x[i];
                totalY += y[i];
            }
            const double meanX = totalX / static_cast<double>(count);
            const double meanY = totalY / static_cast<double>(count);

            double total = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += (x[i] - meanX) * (y[i] - meanY);
            }
            return total / static_cast<double>(count - 1);
        }

        /// <summary>皮尔逊相关系数。</summary>
        /// <param name="x">第一组观测。</param>
        /// <param name="y">第二组观测。</param>
        /// <param name="count">两组共同的观测个数。</param>
        /// <returns>
        /// 相关系数，落在 [−1, 1]；count 小于 2、指针为空、任一组方差为 0
        /// 或结果为 NaN 时返回 0。
        /// </returns>
        /// <remarks>
        /// 用协方差与两轴标准差的乘积计算，最后钳制到 [−1, 1] 以抵消舍入。
        /// 两组序列的长度由 count 统一指定，调用者须保证两个指针都至少有
        /// count 个可读元素（本接口无法单独检测长度不等）。
        /// </remarks>
        [[nodiscard]] static double Pearson(const double* x, const double* y, SizeType count)
        {
            if (x == nullptr || y == nullptr || count < 2) { return 0.0; }

            double totalX = 0.0;
            double totalY = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                totalX += x[i];
                totalY += y[i];
            }
            const double meanX = totalX / static_cast<double>(count);
            const double meanY = totalY / static_cast<double>(count);

            double covariance = 0.0;
            double varianceX = 0.0;
            double varianceY = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double deltaX = x[i] - meanX;
                const double deltaY = y[i] - meanY;
                covariance += deltaX * deltaY;
                varianceX += deltaX * deltaX;
                varianceY += deltaY * deltaY;
            }
            if (!(varianceX > 0.0) || !(varianceY > 0.0)) { return 0.0; }

            double result = covariance / (std::sqrt(varianceX) * std::sqrt(varianceY));
            if (std::isnan(result)) { return 0.0; }
            if (result > 1.0) { result = 1.0; }
            if (result < -1.0) { result = -1.0; }
            return result;
        }

        /// <summary>斯皮尔曼秩相关系数（并列取平均秩）。</summary>
        /// <param name="x">第一组观测。</param>
        /// <param name="y">第二组观测。</param>
        /// <param name="count">两组共同的观测个数。</param>
        /// <returns>
        /// 秩相关系数，落在 [−1, 1]；count 小于 2、指针为空、含非有限值
        /// 或秩方差为 0 时返回 0。
        /// </returns>
        /// <remarks>
        /// 先分别把 x、y 转成 1 基的平均秩（并列样本共享同一秩），再对秩求
        /// 皮尔逊相关。复杂度 O(n log n)，需要 O(n) 临时空间；不修改入参。
        /// </remarks>
        [[nodiscard]] static double Spearman(const double* x, const double* y, SizeType count)
        {
            if (x == nullptr || y == nullptr || count < 2) { return 0.0; }

            for (SizeType i = 0; i < count; ++i)
            {
                if (!std::isfinite(x[i]) || !std::isfinite(y[i])) { return 0.0; }
            }

            Collections::List<double> ranksX;
            Collections::List<double> ranksY;
            ranksX.Reserve(count);
            ranksY.Reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                ranksX.Add(0.0);
                ranksY.Add(0.0);
            }

            Collections::List<SizeType> order;
            order.Reserve(count);
            for (SizeType i = 0; i < count; ++i) { order.Add(i); }

            std::sort(order.Data(), order.Data() + count,
                      [x](SizeType left, SizeType right) { return x[left] < x[right]; });
            SizeType begin = 0;
            while (begin < count)
            {
                SizeType end = begin + 1;
                while (end < count && x[order[end]] == x[order[begin]]) { ++end; }
                const double averageRank =
                    (static_cast<double>(begin + 1) + static_cast<double>(end)) / 2.0;
                for (SizeType k = begin; k < end; ++k) { ranksX[order[k]] = averageRank; }
                begin = end;
            }

            std::sort(order.Data(), order.Data() + count,
                      [y](SizeType left, SizeType right) { return y[left] < y[right]; });
            begin = 0;
            while (begin < count)
            {
                SizeType end = begin + 1;
                while (end < count && y[order[end]] == y[order[begin]]) { ++end; }
                const double averageRank =
                    (static_cast<double>(begin + 1) + static_cast<double>(end)) / 2.0;
                for (SizeType k = begin; k < end; ++k) { ranksY[order[k]] = averageRank; }
                begin = end;
            }

            return Pearson(ranksX.Data(), ranksY.Data(), count);
        }
    };

    /// <summary>一元线性回归结果 y = Slope·x + Intercept。</summary>
    struct LinearModel
    {
        /// <summary>斜率。</summary>
        double Slope = 0.0;

        /// <summary>截距。</summary>
        double Intercept = 0.0;

        /// <summary>决定系数 R²，越接近 1 拟合越好。</summary>
        double RSquared = 0.0;

        /// <summary>在给定 x 处求预测值。</summary>
        /// <param name="x">自变量。</param>
        /// <returns>Slope·x + Intercept。</returns>
        [[nodiscard]] double Predict(double x) const noexcept { return Slope * x + Intercept; }
    };

    /// <summary>
    /// 最小二乘线性回归（一元与多元，正规方程求解）。
    /// </summary>
    class LinearRegression final
    {
    public:
        /// <summary>多元回归结果：系数按 [b0, b1, ..., bk] 排列，b0 为截距。</summary>
        struct MultiModel
        {
            /// <summary>回归系数；下标 0 为截距，其后依次对应各特征。</summary>
            Collections::List<double> Coefficients;

            /// <summary>决定系数 R²。</summary>
            double RSquared = 0.0;
        };

        /// <summary>拟合一元线性回归 y = Slope·x + Intercept。</summary>
        /// <param name="x">自变量数组。</param>
        /// <param name="y">因变量数组。</param>
        /// <param name="count">观测个数。</param>
        /// <returns>
        /// 拟合结果；count 小于 2、指针为空或 x 的方差为 0 时返回全 0 模型。
        /// </returns>
        /// <remarks>
        /// 斜率 = Σ(dx·dy) / Σdx²，截距 = ȳ − slope·x̄；R² 用
        /// 1 − SSres/SStot 计算（比 cov²/(varX·varY) 更稳）。SStot 为 0
        /// （y 为常量）时按完全拟合记 R² = 1。
        /// </remarks>
        [[nodiscard]] static LinearModel Fit(const double* x, const double* y, SizeType count)
        {
            LinearModel model;
            if (x == nullptr || y == nullptr || count < 2) { return model; }

            double totalX = 0.0;
            double totalY = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                totalX += x[i];
                totalY += y[i];
            }
            const double meanX = totalX / static_cast<double>(count);
            const double meanY = totalY / static_cast<double>(count);

            double covariance = 0.0;
            double varianceX = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double deltaX = x[i] - meanX;
                covariance += deltaX * (y[i] - meanY);
                varianceX += deltaX * deltaX;
            }
            if (!(varianceX > 0.0)) { return model; }

            model.Slope = covariance / varianceX;
            model.Intercept = meanY - model.Slope * meanX;

            double residual = 0.0;
            double total = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double delta = y[i] - model.Predict(x[i]);
                residual += delta * delta;
                const double centered = y[i] - meanY;
                total += centered * centered;
            }
            if (total > 0.0)
            {
                model.RSquared = 1.0 - residual / total;
                if (model.RSquared < 0.0) { model.RSquared = 0.0; }
                if (model.RSquared > 1.0) { model.RSquared = 1.0; }
            }
            else
            {
                model.RSquared = 1.0;
            }
            return model;
        }

        /// <summary>拟合多元线性回归 y = b0 + b1·x1 + ... + bk·xk。</summary>
        /// <param name="features">特征矩阵，按行排列：每行一条观测，列数相同。</param>
        /// <param name="targets">目标值，元素个数须等于 features 的行数。</param>
        /// <param name="out">成功时写入结果；失败时保持原值不变。</param>
        /// <returns>矩阵非奇异且参数合法时为 true，否则为 false。</returns>
        /// <remarks>
        /// 内部自动在特征矩阵左侧补一列 1（对应截距），用正规方程
        /// AᵀA·β = Aᵀy 加部分主元高斯消元求解。判定奇异的阈值为主元绝对值
        /// 不超过矩阵最大元素的 1e-12 倍。以下情况直接返回 false：行数为 0、
        /// 行数与 targets 不等、某行特征数不一致、特征数为 0、观测数少于
        /// 参数个数（n 小于 k+1）。复杂度 O(n·k² + k³)。
        /// </remarks>
        [[nodiscard]] static bool FitMultiple(const Collections::List<Collections::List<double>>& features,
                                              const Collections::List<double>& targets,
                                              MultiModel& out)
        {
            const SizeType rowCount = features.Count();
            if (rowCount == 0 || rowCount != targets.Count()) { return false; }

            const SizeType featureCount = features[0].Count();
            if (featureCount == 0) { return false; }
            const SizeType parameterCount = featureCount + 1;
            if (rowCount < parameterCount) { return false; }

            for (SizeType row = 0; row < rowCount; ++row)
            {
                if (features[row].Count() != featureCount) { return false; }
            }

            Collections::List<double> normal(parameterCount * parameterCount, 0.0);
            Collections::List<double> rightHandSide(parameterCount, 0.0);

            for (SizeType row = 0; row < rowCount; ++row)
            {
                const double target = targets[row];
                for (SizeType p = 0; p < parameterCount; ++p)
                {
                    const double valueP = (p == 0) ? 1.0 : features[row][p - 1];
                    rightHandSide[p] += valueP * target;
                    for (SizeType q = 0; q < parameterCount; ++q)
                    {
                        const double valueQ = (q == 0) ? 1.0 : features[row][q - 1];
                        normal[p * parameterCount + q] += valueP * valueQ;
                    }
                }
            }

            double scale = 0.0;
            for (SizeType i = 0; i < normal.Count(); ++i)
            {
                const double magnitude = std::abs(normal[i]);
                if (magnitude > scale) { scale = magnitude; }
            }
            const double tolerance = 1e-12 * (scale > 1.0 ? scale : 1.0);

            for (SizeType column = 0; column < parameterCount; ++column)
            {
                SizeType pivot = column;
                double pivotMagnitude = std::abs(normal[column * parameterCount + column]);
                for (SizeType row = column + 1; row < parameterCount; ++row)
                {
                    const double candidate = std::abs(normal[row * parameterCount + column]);
                    if (candidate > pivotMagnitude)
                    {
                        pivotMagnitude = candidate;
                        pivot = row;
                    }
                }
                if (pivotMagnitude <= tolerance) { return false; }

                if (pivot != column)
                {
                    for (SizeType j = 0; j < parameterCount; ++j)
                    {
                        const double temporary = normal[column * parameterCount + j];
                        normal[column * parameterCount + j] = normal[pivot * parameterCount + j];
                        normal[pivot * parameterCount + j] = temporary;
                    }
                    const double temporary = rightHandSide[column];
                    rightHandSide[column] = rightHandSide[pivot];
                    rightHandSide[pivot] = temporary;
                }

                const double diagonal = normal[column * parameterCount + column];
                for (SizeType row = column + 1; row < parameterCount; ++row)
                {
                    const double factor = normal[row * parameterCount + column] / diagonal;
                    if (factor == 0.0) { continue; }
                    normal[row * parameterCount + column] = 0.0;
                    for (SizeType j = column + 1; j < parameterCount; ++j)
                    {
                        normal[row * parameterCount + j] -=
                            factor * normal[column * parameterCount + j];
                    }
                    rightHandSide[row] -= factor * rightHandSide[column];
                }
            }

            Collections::List<double> coefficients(parameterCount, 0.0);
            for (SizeType offset = 0; offset < parameterCount; ++offset)
            {
                const SizeType row = parameterCount - 1 - offset;
                double sum = rightHandSide[row];
                for (SizeType j = row + 1; j < parameterCount; ++j)
                {
                    sum -= normal[row * parameterCount + j] * coefficients[j];
                }
                coefficients[row] = sum / normal[row * parameterCount + row];
            }

            double total = 0.0;
            double meanTarget = 0.0;
            for (SizeType row = 0; row < rowCount; ++row) { meanTarget += targets[row]; }
            meanTarget /= static_cast<double>(rowCount);
            for (SizeType row = 0; row < rowCount; ++row)
            {
                const double centered = targets[row] - meanTarget;
                total += centered * centered;
            }

            double residual = 0.0;
            for (SizeType row = 0; row < rowCount; ++row)
            {
                double predicted = coefficients[0];
                for (SizeType j = 0; j < featureCount; ++j)
                {
                    predicted += coefficients[j + 1] * features[row][j];
                }
                const double delta = targets[row] - predicted;
                residual += delta * delta;
            }

            MultiModel model;
            model.Coefficients = coefficients;
            if (total > 0.0)
            {
                model.RSquared = 1.0 - residual / total;
                if (model.RSquared < 0.0) { model.RSquared = 0.0; }
                if (model.RSquared > 1.0) { model.RSquared = 1.0; }
            }
            else
            {
                model.RSquared = 1.0;
            }

            out = model;
            return true;
        }
    };
}  // namespace ASL::Numerics
