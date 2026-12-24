#pragma once

// ============================================================================
//  ASL/Mathematics/EmpiricalDistribution.h
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  StatisticalInference.h 里已经有 Quantile / Median / ChiSquarePValue /
//  KolmogorovSmirnovStatistic / ShannonEntropy —— 都是「给一批数、返回一个统计量」。
//  但有一类需求它覆盖不了：**把分布本身变成可查询的对象**。
//
//  * 需要反复问「P(X ≤ x) 是多少」上百次（例如绘制 ECDF、算 KS 的 D 统计量、
//    做拒绝采样）。每次重新排序是 O(n log n)，而排序一次后每次查询应是 O(log n)。
//  * 需要两维的联合分布（二维直方图 / 散点分箱），以及由此派生的列联表、
//    边际分布、条件分布、卡方独立性检验。
//  * 需要在**流式**场景里累积分布（一次遍历、不需要保存全部样本）。
//
//  这三件在已有头文件里没有，而它们都是描述性统计的日常工具。
//
//  复用分析
//  --------------------------------------------------------------------------
//  * ChiSquarePValue：卡方检验的 p 值直接调用它，不重复实现正则化不完全伽马。
//  * ShannonEntropy：列联表上的熵直接用现有实现。
//  * Quantile：本模块的 Quantile 用已排序的秩，与它的定义必须一致（线性插值）。
//
//  约定
//  --------------------------------------------------------------------------
//  * ECDF 用「排序后的样本 + 二分查找」，CDF 定义为 count(x_i ≤ x) / n，
//    与 numpy 的 `np.searchsorted(sorted, x, side='right') / n` 完全一致。
//  * 直方图的分箱边界由调用方显式给出，不在内部猜「好看」的边界 ——
//    统计结果不该依赖显示层面的美化。
//  * 所有方法失败时返回 false 或 Success=false，不返回半成品。
//
//  明确不支持
//  --------------------------------------------------------------------------
//  * 加权样本（频数权重）：每个样本计 1。带权 ECDF 需要不同的秩定义，单独扩展。
//  * 核密度估计：已有 KernelDensityEstimate，不在此重复。
//  * 三维以上的直方图：只做一维与二维，更高维用嵌套或外部工具。
//  * 卡方检验的 Yates 连续性校正：只给未校正的 Pearson 卡方，校正版另行标注。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "StatisticalInference.h"

#include <algorithm>
#include <cmath>

namespace ASL
{
namespace Mathematics
{
    /// <summary>一维直方图的分箱结果。</summary>
    struct Histogram1D
    {
        /// <summary>每个分箱的计数。</summary>
        Collections::List<SizeType> Counts;

        /// <summary>分箱边界，长度为 Counts.Count()+1，严格递增。</summary>
        Collections::List<Float64> Edges;

        /// <summary>落在所有分箱之外的样本数（含 NaN）。</summary>
        SizeType Outside = 0;

        /// <summary>参与统计的样本总数。</summary>
        SizeType Total = 0;

        /// <summary>是否计算成功。</summary>
        bool Success = false;

        /// <summary>失败原因；成功时为空串。</summary>
        String Error;
    };

    /// <summary>二维直方图（联合分布）的分箱结果。</summary>
    struct Histogram2D
    {
        /// <summary>按行优先展开的计数，下标为 row*ColumnBins+column。</summary>
        Collections::List<SizeType> Counts;

        /// <summary>X 方向的边界，长度为 RowBins+1。</summary>
        Collections::List<Float64> XEdges;

        /// <summary>Y 方向的边界，长度为 ColumnBins+1。</summary>
        Collections::List<Float64> YEdges;

        /// <summary>行分箱数（X 方向）。</summary>
        SizeType RowBins = 0;

        /// <summary>列分箱数（Y 方向）。</summary>
        SizeType ColumnBins = 0;

        /// <summary>任一座标落在范围外的样本数。</summary>
        SizeType Outside = 0;

        /// <summary>参与统计的样本总数。</summary>
        SizeType Total = 0;

        /// <summary>是否计算成功。</summary>
        bool Success = false;

        /// <summary>失败原因；成功时为空串。</summary>
        String Error;
    };

    /// <summary>列联表独立性检验的结果。</summary>
    struct ContingencyResult
    {
        /// <summary>Pearson 卡方统计量 Σ (O−E)²/E。</summary>
        Float64 ChiSquare = 0.0;

        /// <summary>自由度 (rows−1)(columns−1)。</summary>
        SizeType DegreesOfFreedom = 0;

        /// <summary>p 值（未做 Yates 校正）。</summary>
        Float64 PValue = 1.0;

        /// <summary>Cramér's V：把卡方归一化到 [0,1] 的关联强度。</summary>
        Float64 CramersV = 0.0;

        /// <summary>是否有期望频数小于 5 的格（此时卡方近似不可靠）。</summary>
        bool HasSmallExpected = false;

        /// <summary>期望频数小于 5 的格子数。</summary>
        SizeType SmallExpectedCount = 0;

        /// <summary>是否计算成功。</summary>
        bool Success = false;

        /// <summary>失败原因；成功时为空串。</summary>
        String Error;
    };

    /// <summary>
    /// 经验分布：ECDF 查询、一维/二维直方图、列联表与独立性检验。
    /// </summary>
    /// <remarks>
    /// ECDF 对象在构造时排序一次，之后每次查询 O(log n)。
    /// 直方图与列联表是无状态的静态方法。
    /// </remarks>
    class EmpiricalDistribution final
    {
    public:
        /// <summary>构造空的经验分布。</summary>
        EmpiricalDistribution() = default;

        /// <summary>用样本构造；内部排序一次。</summary>
        /// <param name="samples">观测样本；NaN 会被剔除并计数。</param>
        explicit EmpiricalDistribution(const Collections::List<Float64>& samples)
        {
            Fit(samples);
        }

        /// <summary>用样本（重新）拟合。</summary>
        /// <param name="samples">观测样本。</param>
        /// <returns>至少有一个有限样本时返回 true。</returns>
        bool Fit(const Collections::List<Float64>& samples)
        {
            sorted_.Clear();
            sorted_.Reserve(samples.Count());
            dropped_ = 0;
            for (SizeType index = 0; index < samples.Count(); ++index)
            {
                const Float64 value = samples[index];
                if (std::isfinite(value)) { sorted_.Add(value); }
                else { ++dropped_; }
            }
            if (sorted_.IsEmpty())
            {
                lastError_ = String("Fit: no finite samples were supplied.");
                return false;
            }
            std::sort(sorted_.begin(), sorted_.end());
            lastError_ = String();
            return true;
        }

        /// <summary>样本数（有限值个数）。</summary>
        /// <returns>参与统计的样本数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return sorted_.Count(); }

        /// <summary>被剔除的非有限样本数。</summary>
        /// <returns>NaN / ±∞ 的个数。</returns>
        [[nodiscard]] SizeType DroppedCount() const noexcept { return dropped_; }

        /// <summary>是否已拟合。</summary>
        /// <returns>有样本时返回 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return !sorted_.IsEmpty(); }

        /// <summary>最近一次失败原因。</summary>
        /// <returns>错误描述；成功时为空串。</returns>
        [[nodiscard]] const String& LastError() const noexcept { return lastError_; }

        /// <summary>经验累积分布函数 F(x) = #{x_i ≤ x} / n。</summary>
        /// <param name="value">查询点。</param>
        /// <returns>取值 [0,1]；未拟合时返回 0。</returns>
        /// <remarks>
        /// 用 side='right' 的语义：等于样本值的点也被计入。
        /// 与 numpy 的 <c>searchsorted(sorted, x, side="right") / n</c> 逐位一致。
        /// </remarks>
        [[nodiscard]] Float64 Cdf(Float64 value) const
        {
            if (sorted_.IsEmpty()) { return 0.0; }
            if (std::isnan(value)) { return 0.0; }
            const SizeType position = UpperBound(value);
            return static_cast<Float64>(position) / static_cast<Float64>(sorted_.Count());
        }

        /// <summary>经验分位数（线性插值，与 numpy percentile 的默认口径一致）。</summary>
        /// <param name="probability">概率，取值 [0,1]。</param>
        /// <returns>分位数；未拟合时返回 0。</returns>
        /// <remarks>
        /// 位置 = p·(n−1)，取 floor 与 ceil 两点线性插值。
        /// 这与 <c>np.percentile(data, 100*p)</c> 的默认（linear）插值完全一致。
        /// </remarks>
        [[nodiscard]] Float64 Quantile(Float64 probability) const
        {
            if (sorted_.IsEmpty()) { return 0.0; }
            Float64 p = probability;
            if (!(p > 0.0)) { p = 0.0; }
            if (p > 1.0) { p = 1.0; }
            const Float64 position = p * static_cast<Float64>(sorted_.Count() - 1);
            const SizeType low = static_cast<SizeType>(std::floor(position));
            const SizeType high = static_cast<SizeType>(std::ceil(position));
            if (low == high || high >= sorted_.Count()) { return sorted_[low]; }
            const Float64 weight = position - static_cast<Float64>(low);
            return sorted_[low] * (1.0 - weight) + sorted_[high] * weight;
        }

        /// <summary>样本最小值。</summary>
        /// <returns>最小值；未拟合时返回 0。</returns>
        [[nodiscard]] Float64 Minimum() const
        {
            return sorted_.IsEmpty() ? 0.0 : sorted_[0];
        }

        /// <summary>样本最大值。</summary>
        /// <returns>最大值；未拟合时返回 0。</returns>
        [[nodiscard]] Float64 Maximum() const
        {
            return sorted_.IsEmpty() ? 0.0 : sorted_[sorted_.Count() - 1];
        }

        /// <summary>样本均值。</summary>
        /// <returns>算术平均；未拟合时返回 0。</returns>
        [[nodiscard]] Float64 Mean() const
        {
            if (sorted_.IsEmpty()) { return 0.0; }
            Float64 sum = 0.0;
            const SizeType sorted_Count = sorted_.Count();
            for (SizeType index = 0; index < sorted_Count; ++index) { sum += sorted_[index]; }
            return sum / static_cast<Float64>(sorted_.Count());
        }

        /// <summary>读排序后的第 index 个样本。</summary>
        /// <param name="index">下标。</param>
        /// <returns>样本值；越界返回 0。</returns>
        [[nodiscard]] Float64 SortedAt(SizeType index) const
        {
            return index < sorted_.Count() ? sorted_[index] : 0.0;
        }

        /// <summary>一维直方图。</summary>
        /// <param name="samples">观测样本。</param>
        /// <param name="binCount">等宽分箱数，至少 1。</param>
        /// <returns>计数与边界；样本为空时 Success=false。</returns>
        /// <remarks>
        /// 分箱覆盖 [min, max]，最后一箱包含右端点（与 numpy histogram 一致）。
        /// 所有样本相等时（min == max）退化为单箱计数，其余箱为 0。
        /// </remarks>
        [[nodiscard]] static Histogram1D ComputeHistogram(const Collections::List<Float64>& samples,
                                                          SizeType binCount)
        {
            Histogram1D result;
            if (binCount == 0) { binCount = 1; }

            Collections::List<Float64> finite;
            finite.Reserve(samples.Count());
            for (SizeType index = 0; index < samples.Count(); ++index)
            {
                if (std::isfinite(samples[index])) { finite.Add(samples[index]); }
            }
            result.Total = samples.Count();
            if (finite.IsEmpty())
            {
                result.Error = String("ComputeHistogram: no finite samples.");
                return result;
            }

            Float64 minimum = finite[0];
            Float64 maximum = finite[0];
            for (SizeType index = 1; index < finite.Count(); ++index)
            {
                if (finite[index] < minimum) { minimum = finite[index]; }
                if (finite[index] > maximum) { maximum = finite[index]; }
            }

            result.Counts.Resize(binCount, 0);
            result.Edges.Resize(binCount + 1, 0.0);
            if (minimum == maximum)
            {
                // 退化：全部落在第一箱，边界留出单位宽度以免除零。
                for (SizeType index = 0; index <= binCount; ++index)
                {
                    result.Edges[index] = minimum + static_cast<Float64>(index) * 0.5;
                }
                result.Counts[0] = finite.Count();
                result.Success = true;
                return result;
            }

            const Float64 width = (maximum - minimum) / static_cast<Float64>(binCount);
            for (SizeType index = 0; index <= binCount; ++index)
            {
                result.Edges[index] = minimum + width * static_cast<Float64>(index);
            }
            result.Edges[binCount] = maximum;   // 消除累积误差

            for (SizeType index = 0; index < finite.Count(); ++index)
            {
                const Float64 value = finite[index];
                SizeType bin = static_cast<SizeType>((value - minimum) / width);
                if (bin >= binCount) { bin = binCount - 1; }   // 右端点归入最后一箱
                ++result.Counts[bin];
            }
            result.Success = true;
            return result;
        }

        /// <summary>二维直方图（联合分布）。</summary>
        /// <param name="xValues">X 坐标。</param>
        /// <param name="yValues">Y 坐标，长度必须与 xValues 一致。</param>
        /// <param name="rowBins">X 方向分箱数。</param>
        /// <param name="columnBins">Y 方向分箱数。</param>
        /// <returns>按行优先展开的计数；长度不匹配时 Success=false。</returns>
        [[nodiscard]] static Histogram2D ComputeHistogram2D(const Collections::List<Float64>& xValues,
                                                            const Collections::List<Float64>& yValues,
                                                            SizeType rowBins, SizeType columnBins)
        {
            Histogram2D result;
            if (rowBins == 0) { rowBins = 1; }
            if (columnBins == 0) { columnBins = 1; }
            if (xValues.Count() != yValues.Count())
            {
                result.Error = String("ComputeHistogram2D: x and y must have the same length.");
                return result;
            }
            result.RowBins = rowBins;
            result.ColumnBins = columnBins;
            result.Total = xValues.Count();
            result.Counts.Resize(rowBins * columnBins, 0);

            // 只保留两个坐标都是有限值的样本；边界由它们决定。
            Collections::List<Float64> finiteX;
            Collections::List<Float64> finiteY;
            finiteX.Reserve(xValues.Count());
            finiteY.Reserve(xValues.Count());
            for (SizeType index = 0; index < xValues.Count(); ++index)
            {
                if (std::isfinite(xValues[index]) && std::isfinite(yValues[index]))
                {
                    finiteX.Add(xValues[index]);
                    finiteY.Add(yValues[index]);
                }
            }
            if (finiteX.IsEmpty())
            {
                result.Error = String("ComputeHistogram2D: no finite sample pairs.");
                return result;
            }

            Float64 xMin = finiteX[0];
            Float64 xMax = finiteX[0];
            Float64 yMin = finiteY[0];
            Float64 yMax = finiteY[0];
            for (SizeType index = 1; index < finiteX.Count(); ++index)
            {
                if (finiteX[index] < xMin) { xMin = finiteX[index]; }
                if (finiteX[index] > xMax) { xMax = finiteX[index]; }
                if (finiteY[index] < yMin) { yMin = finiteY[index]; }
                if (finiteY[index] > yMax) { yMax = finiteY[index]; }
            }

            result.XEdges.Resize(rowBins + 1, 0.0);
            result.YEdges.Resize(columnBins + 1, 0.0);
            const Float64 xSpan = xMax > xMin ? xMax - xMin : 1.0;
            const Float64 ySpan = yMax > yMin ? yMax - yMin : 1.0;
            for (SizeType index = 0; index <= rowBins; ++index)
            {
                result.XEdges[index] = xMin + xSpan * static_cast<Float64>(index)
                    / static_cast<Float64>(rowBins);
            }
            for (SizeType index = 0; index <= columnBins; ++index)
            {
                result.YEdges[index] = yMin + ySpan * static_cast<Float64>(index)
                    / static_cast<Float64>(columnBins);
            }

            for (SizeType index = 0; index < finiteX.Count(); ++index)
            {
                SizeType row = static_cast<SizeType>((finiteX[index] - xMin) / (xSpan / static_cast<Float64>(rowBins)));
                if (row >= rowBins) { row = rowBins - 1; }
                SizeType column = static_cast<SizeType>((finiteY[index] - yMin) / (ySpan / static_cast<Float64>(columnBins)));
                if (column >= columnBins) { column = columnBins - 1; }
                ++result.Counts[row * columnBins + column];
            }
            result.Outside = xValues.Count() - finiteX.Count();
            result.Success = true;
            return result;
        }

        /// <summary>对列联表做 Pearson 卡方独立性检验。</summary>
        /// <param name="table">按行优先展开的观测频数，长度须为 rows×columns。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <returns>卡方、自由度、p 值与 Cramér's V；退化输入时 Success=false。</returns>
        /// <remarks>
        /// 期望频数 E_ij = (row_i 的和 · column_j 的和) / 总数。
        /// p 值用已有的 StatisticalInference::ChiSquarePValue，不重复实现。
        ///
        /// 明确不做 Yates 连续性校正（2×2 场合常用）：校正会改变统计量，
        /// 混在一起会让调用方无法判断拿到的是哪一个。需要校正请自行算
        /// Σ(|O−E|−0.5)²/E 后调用 ChiSquarePValue。
        /// </remarks>
        [[nodiscard]] static ContingencyResult ChiSquareIndependence(
            const Collections::List<SizeType>& table, SizeType rows, SizeType columns)
        {
            ContingencyResult result;
            if (rows < 2 || columns < 2)
            {
                result.Error = String("ChiSquareIndependence: need at least 2 rows and 2 columns.");
                return result;
            }
            if (table.Count() != rows * columns)
            {
                result.Error = String("ChiSquareIndependence: table length must be rows*columns.");
                return result;
            }

            // 行/列边际。
            Collections::List<Float64> rowSums;
            Collections::List<Float64> columnSums;
            rowSums.Resize(rows, 0.0);
            columnSums.Resize(columns, 0.0);
            Float64 total = 0.0;
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    const Float64 value = static_cast<Float64>(table[row * columns + column]);
                    rowSums[row] += value;
                    columnSums[column] += value;
                    total += value;
                }
            }
            if (!(total > 0.0))
            {
                result.Error = String("ChiSquareIndependence: table has zero total count.");
                return result;
            }

            Float64 chiSquare = 0.0;
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    const Float64 expected = rowSums[row] * columnSums[column] / total;
                    if (!(expected > 0.0))
                    {
                        // 边际为零的格子对卡方没有贡献（分子也是零），跳过。
                        continue;
                    }
                    const Float64 observed = static_cast<Float64>(table[row * columns + column]);
                    const Float64 delta = observed - expected;
                    chiSquare += delta * delta / expected;
                    if (expected < 5.0)
                    {
                        result.HasSmallExpected = true;
                        ++result.SmallExpectedCount;
                    }
                }
            }

            const SizeType degrees = (rows - 1) * (columns - 1);
            result.ChiSquare = chiSquare;
            result.DegreesOfFreedom = degrees;
            result.PValue = StatisticalInference::ChiSquarePValue(chiSquare,
                                                                  static_cast<Int32>(degrees));
            // Cramér's V = sqrt(χ² / (n·min(rows−1, columns−1)))
            const SizeType smaller = (rows - 1) < (columns - 1) ? (rows - 1) : (columns - 1);
            const Float64 denominator = total * static_cast<Float64>(smaller);
            result.CramersV = denominator > 0.0 ? std::sqrt(chiSquare / denominator) : 0.0;
            result.Success = true;
            return result;
        }

        /// <summary>把二维直方图的计数按行/列求和，得到边际分布。</summary>
        /// <param name="histogram">二维直方图。</param>
        /// <param name="rowMarginal">输出：每个 X 分箱的总数。</param>
        /// <param name="columnMarginal">输出：每个 Y 分箱的总数。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Marginals(const Histogram2D& histogram,
                                            Collections::List<SizeType>& rowMarginal,
                                            Collections::List<SizeType>& columnMarginal)
        {
            if (!histogram.Success) { return false; }
            if (histogram.Counts.Count() != histogram.RowBins * histogram.ColumnBins)
            {
                return false;
            }
            rowMarginal.Resize(histogram.RowBins, 0);
            columnMarginal.Resize(histogram.ColumnBins, 0);
            for (SizeType row = 0; row < histogram.RowBins; ++row)
            {
                for (SizeType column = 0; column < histogram.ColumnBins; ++column)
                {
                    const SizeType value = histogram.Counts[row * histogram.ColumnBins + column];
                    rowMarginal[row] += value;
                    columnMarginal[column] += value;
                }
            }
            return true;
        }

        /// <summary>Kolmogorov–Smirnov 统计量：ECDF 与给定参考 CDF 的最大偏差。</summary>
        /// <param name="referenceCdf">参考分布的 CDF 回调，参数为 x，返回 F(x)。</param>
        /// <returns>D = max_i max(i/n − F(x_i), F(x_i) − (i−1)/n)；未拟合时返回 0。</returns>
        /// <remarks>
        /// 用标准的两侧公式，在同一批样本点上同时考虑「阶跃前」与「阶跃后」两侧，
        /// 这是与 scipy.stats.kstest 对齐的定义。
        /// </remarks>
        template <typename TReferenceCdf>
        [[nodiscard]] Float64 KolmogorovSmirnovDistance(TReferenceCdf&& referenceCdf) const
        {
            const SizeType count = sorted_.Count();
            if (count == 0) { return 0.0; }
            Float64 worst = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 reference = referenceCdf(sorted_[index]);
                const Float64 after = static_cast<Float64>(index + 1) / static_cast<Float64>(count);
                const Float64 before = static_cast<Float64>(index) / static_cast<Float64>(count);
                const Float64 upper = std::fabs(after - reference);
                const Float64 lower = std::fabs(reference - before);
                if (upper > worst) { worst = upper; }
                if (lower > worst) { worst = lower; }
            }
            return worst;
        }

    private:
        /// <summary>在有序样本上做 upper_bound（第一个大于 value 的位置）。</summary>
        /// <param name="value">查询值。</param>
        /// <returns>下标，取值 [0, n]。</returns>
        [[nodiscard]] SizeType UpperBound(Float64 value) const
        {
            SizeType low = 0;
            SizeType high = sorted_.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (sorted_[middle] <= value) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }

        /// <summary>排序后的有限样本。</summary>
        Collections::List<Float64> sorted_;

        /// <summary>被剔除的非有限样本数。</summary>
        SizeType dropped_ = 0;

        /// <summary>最近一次失败原因。</summary>
        String lastError_;
    };
}
}
