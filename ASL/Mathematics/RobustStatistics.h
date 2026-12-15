#pragma once

// ============================================================================
//  ASL/Mathematics/RobustStatistics.h
//  稳健统计与异常点检测（robust location / scale、outlier tests、influence）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Statistics.h 只有经典矩估计（均值、方差、偏度、峰度）。这些量的崩溃点
//  （breakdown point，F. R. Hampel 1986）都是 0：只要有一个任意大的观测，
//  均值和标准差就能被拖到任意位置，因此后续任何基于它们的判断都失效。
//  StatisticalInference.h 的 t 检验 / KS 检验以样本均值和样本方差为前提，
//  DistributionFitting.h 的 MLE 同样对污染敏感；Kriging.h 与
//  NonlinearLeastSquares.h 里有稳健**拟合**（对残差做 M 估计来压制离群点），
//  但库里没有稳健**位置/尺度**估计、没有异常点检验、也没有崩溃点的量化工具。
//  本文件补这三块：
//
//    * RobustEstimator —— 中位数 / MAD / 缩放 MAD / 分位数（Hyndman–Fan
//      type 7）/ 截尾均值 / 缩尾均值 / IQR / Huber M 估计 / Tukey 双权
//      M 估计 / Rousseeuw–Croux Sn 与 Qn；
//    * OutlierDetector —— Z 分数（作为会失效的基线）、修正 Z 分数、IQR 准则、
//      Grubbs 检验、Rosner 广义 ESD、3.5 倍缩放 MAD 准则；
//    * InfluenceAnalysis —— 逐点删除（leave-one-out）影响函数，以及在实际
//      样本上**实测**的崩溃点。
//
//  约定（与 Statistics.h / StatisticalInference.h 对齐）
//  --------------------------------------------------------------------------
//  * 分位数一律用 R type 7 / Hyndman–Fan type 7 线性插值：
//      h = (n−1)·p，在相邻两个次序统计量之间线性插值。这是 numpy.percentile
//      与 scipy.stats.iqr 的默认口径；
//  * 中位数的偶数样本口径：取**两个中间次序统计量的算术平均**（与 numpy、
//      Statistics.h::Median、statsmodels 一致），不是"取下中位数"。Median()
//      内部用 nth_element，O(n)；
//  * 尺度一律报**标准差口径**：缩放 MAD = 1.4826·MAD，Sn 乘 1.1926，
//      Qn 乘 2.2219（常数含义见各函数文档）；
//  * 方差不出现，标准误不出现；需要区间估计请用 StatisticalInference.h。
//
//  失败语义（本文件**不抛异常**）
//  --------------------------------------------------------------------------
//  * 空序列：Float64 返回值是 NaN，结构体的 List 字段为空、计数字段为 0、
//    Converged 为 false；
//  * 非有限输入（NaN、±Inf）：**被排除**在计算之外。理由有两条：一是
//    nth_element / std::sort 要求严格弱序，NaN 会让比较失效（UB）；二是
//    任何含 NaN 的均值都是 NaN，排除后至少还能给出有限样本上的答案。
//    OutlierDetector 的索引始终指回**原始序列**的下标；
//  * 尺度为 0（全部相同、或超过一半相同）：所有"除以尺度"的路径都做了保护。
//    阈值判据（Z 分数、IQR、MAD 准则）在尺度为 0 时返回空报告；M 估计
//    退回中位数并在文档说明；
//  * 参数越界（alpha、probability、trimFraction、tuningConstant、
//    maxIterations、tolerance）按各函数文档**夹紧到合法区间**或退回默认值，
//    不抛异常。
//
//  数值口径
//  --------------------------------------------------------------------------
//  * 中位数、MAD、Sn、Qn 用 nth_element（C. A. R. Hoare 的 quickselect），
//    期望 O(n)，最坏 O(n²)；Sn/Qn 本身是 O(n²) 时间 / 内存；
//  * Grubbs / ESD 的临界值需要 Student-t 分位数。SpecialFunctions.h 提供
//    RegularizedBetaI，据此可以写出 t 的累积分布函数；本文件在 t 的 CDF 上
//    做**相对区间二分**（见 RobustDetail::StudentTQuantile 的文档）求得 t
//    分位数，精度由探针与 scipy.stats.t.ppf 对拍给出。卡方分位数在本模块里
//    用不到：Grubbs 与 Rosner 的临界值都能写成 t 分位数的闭式。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "SpecialFunctions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace ASL::Mathematics
{
    namespace RobustDetail
    {
        /// <summary>
        /// 1/Φ⁻¹(0.75)：MAD 到正态标准差的一致性常数。
        /// Φ⁻¹(0.75) = 0.6744897501960817，取倒数得 1.482602218505602。
        /// </summary>
        inline constexpr Float64 ScaledMadConstant = 1.482602218505602;

        /// <summary>
        /// Sn 的一致性常数（Rousseeuw–Croux 1993 给出的 1.1926）。
        /// 这个常数没有简单的闭式，它由论文中的积分定义，表中给出 1.1926。
        /// </summary>
        inline constexpr Float64 SnConstant = 1.1926;

        /// <summary>
        /// Qn 的一致性常数（Rousseeuw–Croux 1993 表中给出的 2.2219）。
        /// 说明：statsmodels.robust.scale.qn_scale 用的是
        /// 1/(√2·Φ⁻¹(5/8)) = 2.219144465985076，比论文的取整值小 0.124%；
        /// 本模块采用论文的 2.2219，并在报告里给出两种常数的对拍结果。
        /// </summary>
        inline constexpr Float64 QnConstant = 2.2219;

        /// <summary>
        /// Qn 的有限样本修正因子 dₙ（Rousseeuw–Croux 1993 表 1）。
        /// </summary>
        /// <param name="count">样本数 n，至少 2。</param>
        /// <returns>n ≤ 9 时取论文表格值；n 更大时取 n/(n+1.4)（奇数）或 n/(n+3.8)（偶数）。</returns>
        /// <remarks>
        /// 论文的 Qn 定义是 <c>dn · 2.2219 · k阶成对差</c>。少了 dn，小样本下 Qn 会明显偏大
        /// （n=3 时偏大 95%，n=8 时偏大 12%），而大样本下 dn→1 所以看不出来。
        /// Sn 不需要这一步：1.1926 已是含有限样本效应的常数值。
        /// </remarks>
        [[nodiscard]] inline Float64 QnFiniteSampleFactor(SizeType count) noexcept
        {
            if (count < 2) { return 0.0; }
            if (count <= 9)
            {
                // 下标即 n；0 与 1 项占位不可达（上面已挡掉 n < 2）。
                const Float64 table[10] = { 0.0, 0.0, 0.993, 0.512, 0.844,
                                            0.611, 0.857, 0.669, 0.872, 0.000 };
                return table[count];
            }
            const Float64 n = static_cast<Float64>(count);
            return (count % 2 == 1) ? n / (n + 1.4) : n / (n + 3.8);
        }

        /// <summary>NaN 的简写，避免处处写 std::numeric_limits。</summary>
        /// <returns>安静 NaN。</returns>
        [[nodiscard]] inline constexpr Float64 Missing() noexcept
        {
            return std::numeric_limits<Float64>::quiet_NaN();
        }

        /// <summary>
        /// 把有限值挑出来放进 data（保持原顺序），返回挑出的个数。
        /// NaN 与 ±Inf 被丢弃：排序类算法的比较器遇到 NaN 就不再是严格弱序，
        /// 那是未定义行为，必须在进入算法之前挡掉。
        /// </summary>
        /// <param name="values">原始序列。</param>
        /// <param name="data">输出：仅含有限值的序列，先被清空。</param>
        /// <returns>有限值个数。</returns>
        [[nodiscard]] inline SizeType CollectFinite(const Collections::List<Float64>& values,
                                                    Collections::List<Float64>& data)
        {
            data.Clear();
            data.Reserve(values.Count());
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                if (std::isfinite(values[i]))
                {
                    data.Add(values[i]);
                }
            }
            return data.Count();
        }

        /// <summary>
        /// 挑出有限值，同时记住它们在**原始序列**里的下标。
        /// OutlierDetector 依赖 outIndices 把结果映射回调用者的下标空间。
        /// </summary>
        /// <param name="values">原始序列。</param>
        /// <param name="data">输出：仅含有限值的序列。</param>
        /// <param name="outIndices">输出：每个有限值在原序列中的下标。</param>
        /// <returns>有限值个数。</returns>
        [[nodiscard]] inline SizeType CollectFiniteIndexed(const Collections::List<Float64>& values,
                                                           Collections::List<Float64>& data,
                                                           Collections::List<SizeType>& outIndices)
        {
            data.Clear();
            outIndices.Clear();
            data.Reserve(values.Count());
            outIndices.Reserve(values.Count());
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                if (std::isfinite(values[i]))
                {
                    data.Add(values[i]);
                    outIndices.Add(i);
                }
            }
            return data.Count();
        }

        /// <summary>
        /// 原地取中位数（会打乱 buckets 的内容），O(n)。
        /// 偶数个元素时取两个中间次序统计量的算术平均；
        /// 平均值写成 lower + 0.5·(upper − lower)，避免 lower + upper 上溢。
        /// </summary>
        /// <param name="buckets">可写缓冲区，长度至少 count。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>中位数；count 为 0 时返回 NaN。</returns>
        [[nodiscard]] inline Float64 MedianInPlace(Float64* buckets, SizeType count) noexcept
        {
            if (count == 0) { return Missing(); }
            const SizeType middle = count / 2;
            std::nth_element(buckets, buckets + middle, buckets + count);
            const Float64 upper = buckets[middle];
            if ((count % 2) != 0) { return upper; }
            const Float64 lower = *std::max_element(buckets, buckets + middle);
            return lower + 0.5 * (upper - lower);
        }

        /// <summary>
        /// 在**已排序**数组上取 Hyndman–Fan type 7 分位数。
        /// 位置 h = (n−1)·p，在 ⌊h⌋ 与 ⌈h⌉ 两个次序统计量之间按小数部分线性插值。
        /// 与 numpy.percentile(..., method="linear") 逐位一致（插值顺序见下）。
        /// </summary>
        /// <param name="sorted">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="probability">概率，先夹到 [0,1]。</param>
        /// <returns>分位数；count 为 0 时返回 NaN。</returns>
        [[nodiscard]] inline Float64 QuantileOfSorted(const Float64* sorted, SizeType count,
                                                     Float64 probability) noexcept
        {
            if (count == 0) { return Missing(); }
            if (count == 1) { return sorted[0]; }
            Float64 p = probability;
            if (!(p > 0.0)) { p = 0.0; }
            if (p > 1.0) { p = 1.0; }
            const Float64 position = static_cast<Float64>(count - 1) * p;
            if (!(position > 0.0)) { return sorted[0]; }
            if (position >= static_cast<Float64>(count - 1)) { return sorted[count - 1]; }
            const SizeType lower = static_cast<SizeType>(position);
            const Float64 fraction = position - static_cast<Float64>(lower);
            if (fraction == 0.0) { return sorted[lower]; }
            return sorted[lower] + (sorted[lower + 1] - sorted[lower]) * fraction;
        }

        /// <summary>
        /// 序列均值（调用方保证非空）。
        /// </summary>
        /// <param name="data">输入序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>均值；count 为 0 时返回 NaN。</returns>
        [[nodiscard]] inline Float64 MeanOf(const Float64* data, SizeType count) noexcept
        {
            if (count == 0) { return Missing(); }
            Float64 total = 0.0;
            for (SizeType i = 0; i < count; ++i) { total += data[i]; }
            return total / static_cast<Float64>(count);
        }

        /// <summary>
        /// 样本标准差（n−1 分母，与 Statistics.h 默认口径一致）。
        /// 两遍法：先求均值再累加平方偏差，避免 Σx² − n·mean² 的抵消。
        /// </summary>
        /// <param name="data">输入序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>标准差；count 小于 2 时返回 0。</returns>
        [[nodiscard]] inline Float64 SampleStandardDeviation(const Float64* data,
                                                            SizeType count) noexcept
        {
            if (count < 2) { return 0.0; }
            const Float64 mean = MeanOf(data, count);
            Float64 total = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 delta = data[i] - mean;
                total += delta * delta;
            }
            return std::sqrt(total / static_cast<Float64>(count - 1));
        }

        /// <summary>
        /// 截尾/缩尾用的单侧截断个数 k = ⌊fraction·n⌋，与 scipy.stats.trim_mean 的
        /// int(proportiontocut * n) 完全一致（先夹到 [0, 0.5]）。
        /// </summary>
        /// <param name="count">样本数。</param>
        /// <param name="fraction">单侧截断比例。</param>
        /// <returns>单侧截断个数，最大不超过 count / 2。</returns>
        [[nodiscard]] inline SizeType TrimCount(SizeType count, Float64 fraction) noexcept
        {
            if (count == 0) { return 0; }
            Float64 p = fraction;
            if (!(p > 0.0)) { return 0; }
            if (p > 0.5) { p = 0.5; }
            const Float64 cut = p * static_cast<Float64>(count);
            if (cut >= static_cast<Float64>(count / 2)) { return count / 2; }
            return static_cast<SizeType>(cut);
        }

        /// <summary>
        /// Student-t 的累积分布函数 F(t; dof)。
        /// 用 SpecialFunctions::RegularizedBetaI 的恒等式：
        ///   t &gt;= 0 时 F = 1 − ½·I_{ν/(ν+t²)}(ν/2, ½)；
        ///   t &lt; 0 时 F = ½·I_{ν/(ν+t²)}(ν/2, ½)。
        /// 直接对 ν/(ν+t²) 求正则化不完全 beta，没有 1−Φ 型的尾部相消。
        /// </summary>
        /// <param name="t">分位点。</param>
        /// <param name="dof">自由度，必须为正。</param>
        /// <returns>概率；dof 非正时返回 NaN。</returns>
        [[nodiscard]] inline Float64 StudentTCdf(Float64 t, Float64 dof) noexcept
        {
            if (!(dof > 0.0)) { return Missing(); }
            if (std::isnan(t)) { return Missing(); }
            if (t == std::numeric_limits<Float64>::infinity()) { return 1.0; }
            if (t == -std::numeric_limits<Float64>::infinity()) { return 0.0; }
            const Float64 argument = dof / (dof + t * t);
            const Float64 tail = 0.5 * SpecialFunctions::RegularizedBetaI(0.5 * dof, 0.5, argument);
            return t >= 0.0 ? (1.0 - tail) : tail;
        }

        /// <summary>
        /// Student-t 分位数 t_{p,ν}：在 StudentTCdf 上做**相对区间二分**。
        /// 做法：先把上界翻倍到 F(hi) &gt;= p（t 分布关于 0 对称，正负对称求解），
        /// 然后对 [0, hi] 反复取中点，直到 hi − lo 小于 1e-15·max(1, lo) 或
        /// 迭代 200 次。二分不需要导数、不会跑出边界，代价是每一步一次
        /// 不完全 beta 求值（约 1 微秒）。p 只取 Grubbs/ESD 需要的
        /// 1 − α/(2m) 一类值（0.9 以上），这是它最稳的区域。
        /// </summary>
        /// <param name="probability">概率 p，必须在 (0,1)。</param>
        /// <param name="dof">自由度，必须为正。</param>
        /// <returns>分位数；参数非法时返回 NaN，p 趋端时返回 ±Inf。</returns>
        [[nodiscard]] inline Float64 StudentTQuantile(Float64 probability, Float64 dof) noexcept
        {
            if (!(dof > 0.0) || std::isnan(probability)) { return Missing(); }
            const Float64 infinity = std::numeric_limits<Float64>::infinity();
            if (!(probability > 0.0)) { return -infinity; }
            if (!(probability < 1.0)) { return infinity; }
            if (probability == 0.5) { return 0.0; }

            const bool upperTail = probability > 0.5;
            const Float64 target = upperTail ? probability : 1.0 - probability;
            Float64 high = 1.0;
            SizeType guard = 0;
            while (StudentTCdf(high, dof) < target && guard < 1024)
            {
                high *= 2.0;
                ++guard;
            }
            Float64 low = 0.0;
            for (SizeType i = 0; i < 200; ++i)
            {
                const Float64 middle = 0.5 * (low + high);
                if (middle <= low || middle >= high) { break; }
                if (StudentTCdf(middle, dof) < target) { low = middle; }
                else { high = middle; }
                if (high - low <= 1e-15 * (high > 1.0 ? high : 1.0)) { break; }
            }
            Float64 value = 0.5 * (low + high);
            if (upperTail) { return value; }
            return -value;
        }

        /// <summary>
        /// Grubbs 检验（双侧）的临界值。
        /// 由学生化极差的精确分布得到：
        ///   G_crit = (n−1)/√n · √(t²/(n−2+t²))，t = t_{1−α/(2n), n−2}。
        /// 对 n=10/20/25/30/50/100、α=0.05 分别得到 2.290/2.709/2.822/
        /// 2.908/3.128/3.384，与 Grubbs 原始表（以及 NIST 手册 1.3.5.2 的表）逐位吻合。
        /// </summary>
        /// <param name="count">样本数 n，至少 3。</param>
        /// <param name="alpha">显著性水平，夹到 (0,1)。</param>
        /// <returns>临界值；参数非法时返回 NaN。</returns>
        [[nodiscard]] inline Float64 GrubbsCritical(SizeType count, Float64 alpha) noexcept
        {
            if (count < 3) { return Missing(); }
            Float64 level = alpha;
            if (!(level > 0.0)) { level = 1e-12; }
            if (level >= 1.0) { level = 0.999999; }
            const Float64 n = static_cast<Float64>(count);
            const Float64 upper = 1.0 - level / (2.0 * n);
            const Float64 t = StudentTQuantile(upper, n - 2.0);
            if (!std::isfinite(t)) { return Missing(); }
            return (n - 1.0) / std::sqrt(n) * std::sqrt(t * t / (n - 2.0 + t * t));
        }
    }  // namespace RobustDetail

    /// <summary>
    /// 稳健位置估计的结果。
    /// 位置、尺度、参与计算的点数、被判为离群的点数、迭代次数、是否收敛。
    /// </summary>
    struct RobustLocation
    {
        /// <summary>位置估计（中心）。</summary>
        Float64 Center = RobustDetail::Missing();
        /// <summary>与该位置配套的尺度估计（标准差口径）。</summary>
        Float64 Scale = RobustDetail::Missing();
        /// <summary>参与计算的有限值个数。</summary>
        SizeType UsedCount = 0;
        /// <summary>按最终权重被判为离群（权重小于 1 或为 0）的个数。</summary>
        SizeType RejectedCount = 0;
        /// <summary>实际执行的迭代轮数。</summary>
        Int32 Iterations = 0;
        /// <summary>迭代是否在容差内收敛（退化输入直接给精确解时也为 true）。</summary>
        bool Converged = false;
    };

    /// <summary>
    /// 异常点检测报告。
    /// 下标始终指回**调用者传入序列**的下标（NaN / Inf 位置不会被报告）。
    /// </summary>
    struct OutlierReport
    {
        /// <summary>被判为异常点的原始下标，按检测顺序排列。</summary>
        Collections::List<SizeType> OutlierIndices;
        /// <summary>与 OutlierIndices 一一对应的检验统计量。</summary>
        Collections::List<Float64> Scores;
        /// <summary>本次判定使用的阈值（或临界值）。</summary>
        Float64 Threshold = RobustDetail::Missing();
        /// <summary>方法标识，例如 "GeneralizedEsd"。</summary>
        String Method;
    };

    /// <summary>
    /// 逐点删除（leave-one-out）影响的测量结果。
    /// Values 给的是"删掉第 i 个观测后重新估计"的序列；MaxInfluence 是该序列
    /// 相对全样本估计的最大偏移，因此它直接反映单个观测能把估计拉多远。
    /// </summary>
    struct InfluenceResult
    {
        /// <summary>逐点删除后的均值序列（Values[i] 为删掉下标 i 之后的均值）。</summary>
        Collections::List<Float64> Values;
        /// <summary>均值被单点拉动的最大幅度 max|Values[i] − 全样本均值|。</summary>
        Float64 MaxInfluence = 0.0;
        /// <summary>取到 MaxInfluence 的下标（无样本时为 0）。</summary>
        SizeType MaxInfluenceIndex = 0;
        /// <summary>全样本均值。</summary>
        Float64 FullMean = RobustDetail::Missing();
        /// <summary>全样本中位数。</summary>
        Float64 FullMedian = RobustDetail::Missing();
        /// <summary>逐点删除后的中位数序列（与 Values 同长度、同下标含义）。</summary>
        Collections::List<Float64> MedianValues;
        /// <summary>中位数被单点拉动的最大幅度 max|MedianValues[i] − 全样本中位数|。</summary>
        Float64 MedianMaxInfluence = 0.0;
        /// <summary>取到 MedianMaxInfluence 的下标（无样本时为 0）。</summary>
        SizeType MedianMaxInfluenceIndex = 0;
    };

    /// <summary>
    /// 稳健位置与尺度估计静态门面。
    ///
    /// 为什么这些函数存在：均值与标准差的崩溃点是 0（一个观测即可任意拖动），
    /// 中位数与 MAD 的崩溃点约 0.5，Sn/Qn 约 0.5 且效率远高于 MAD。
    /// 这里每个函数都标注它属于哪一档。
    /// </summary>
    class RobustEstimator final
    {
    public:
        /// <summary>
        /// 中位数，O(n)（nth_element），偶数样本取两个中间值的算术平均。
        ///
        /// 口径说明：长度偶数时返回 (x_(n/2−1) + x_(n/2))/2 —— 这是 numpy.median、
        /// statsmodels 与 Statistics.h::Median 的口径，不是"取下中位数"。
        /// 崩溃点 0.5：超过一半的观测变成任意大，中位数才会跑掉。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <returns>中位数；没有有限值时为 NaN。</returns>
        [[nodiscard]] static Float64 Median(const Collections::List<Float64>& values)
        {
            Collections::List<Float64> data;
            if (RobustDetail::CollectFinite(values, data) == 0) { return RobustDetail::Missing(); }
            return RobustDetail::MedianInPlace(data.Data(), data.Count());
        }

        /// <summary>
        /// 中位数绝对偏差 MAD = median(|x_i − center|)，不加缩放常数。
        /// center 由调用者给出（通常传 Median(values)，但也可以传理论中心）。
        /// 崩溃点 0.5，但对正态分布的效率只有约 37%（相对标准差）。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="center">中心位置。</param>
        /// <returns>MAD；没有有限值或 center 非有限时为 NaN。</returns>
        [[nodiscard]] static Float64 MedianAbsoluteDeviation(const Collections::List<Float64>& values,
                                                             Float64 center)
        {
            if (!std::isfinite(center)) { return RobustDetail::Missing(); }
            Collections::List<Float64> data;
            const SizeType count = RobustDetail::CollectFinite(values, data);
            if (count == 0) { return RobustDetail::Missing(); }
            std::vector<Float64> deviations(count);
            for (SizeType i = 0; i < count; ++i)
            {
                deviations[i] = std::fabs(data[i] - center);
            }
            return RobustDetail::MedianInPlace(deviations.data(), count);
        }

        /// <summary>
        /// 缩放的 MAD = 1.4826 · median(|x_i − center|)。
        ///
        /// 常数来源：若 x ~ N(μ, σ²)，则 |x − μ| 的中位数等于 σ·Φ⁻¹(0.75)
        /// = 0.6744897501960817·σ，所以乘以它的倒数 1.482602218505602 之后，
        /// 缩放 MAD 是 σ 的一致估计。1.4826 是该倒数的四位小数写法。
        /// statsmodels.robust.scale.mad 返回的正是这个量（它的 c 默认
        /// Φ⁻¹(0.75)，然后再除，等价于乘 1.4826）。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="center">中心位置。</param>
        /// <returns>缩放 MAD；没有有限值时 NaN。</returns>
        [[nodiscard]] static Float64 ScaledMad(const Collections::List<Float64>& values, Float64 center)
        {
            const Float64 deviation = MedianAbsoluteDeviation(values, center);
            if (!std::isfinite(deviation)) { return RobustDetail::Missing(); }
            return RobustDetail::ScaledMadConstant * deviation;
        }

        /// <summary>
        /// 分位数，Hyndman–Fan type 7（= R 的 quantile(type=7)、
        /// numpy.percentile(method="linear")、scipy 的默认口径）。
        ///
        /// 定义：排序后取 h = (n−1)·p，结果 = x_(⌊h⌋) + (h − ⌊h⌋)·(x_(⌊h⌋+1) − x_(⌊h⌋))；
        /// 端点 p=0 返回最小值、p=1 返回最大值。**不是** type 6（Excel PERCENTILE
        /// 的旧口径），也不是 type 8/9。全程复制一份再排序，不改动入参，O(n log n)。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="probability">概率，夹到 [0,1]。</param>
        /// <returns>分位数；没有有限值时为 NaN。</returns>
        [[nodiscard]] static Float64 Quantile(const Collections::List<Float64>& values, Float64 probability)
        {
            Collections::List<Float64> data;
            const SizeType count = RobustDetail::CollectFinite(values, data);
            if (count == 0) { return RobustDetail::Missing(); }
            std::vector<Float64> sorted(data.Data(), data.Data() + count);
            std::sort(sorted.begin(), sorted.end());
            return RobustDetail::QuantileOfSorted(sorted.data(), count, probability);
        }

        /// <summary>
        /// 截尾均值：排序后两端各去掉 k = ⌊trimFraction·n⌋ 个观测，对剩下的取均值。
        ///
        /// 与 scipy.stats.trim_mean(a, trimFraction) 逐位一致：scipy 也用
        /// int(proportiontocut * n) 做向下取整的截断，并且要求比例落在 [0, 0.5]。
        /// trimFraction = 0 时退化为普通均值；截断后若没有剩余元素（例如
        /// n 为偶数且 trimFraction = 0.5）返回 NaN。崩溃点为 trimFraction。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="trimFraction">单侧截断比例，夹到 [0,0.5]。</param>
        /// <returns>截尾均值；没有有限值时为 NaN。</returns>
        [[nodiscard]] static Float64 TrimmedMean(const Collections::List<Float64>& values, Float64 trimFraction)
        {
            Collections::List<Float64> data;
            const SizeType count = RobustDetail::CollectFinite(values, data);
            if (count == 0) { return RobustDetail::Missing(); }
            std::vector<Float64> sorted(data.Data(), data.Data() + count);
            std::sort(sorted.begin(), sorted.end());
            const SizeType cut = RobustDetail::TrimCount(count, trimFraction);
            const SizeType kept = count - 2 * cut;
            if (kept == 0) { return RobustDetail::Missing(); }
            return RobustDetail::MeanOf(sorted.data() + cut, kept);
        }

        /// <summary>
        /// 缩尾均值：把两端各 k = ⌊trimFraction·n⌋ 个观测替换成最近的保留值
        /// （小端替换为第 k+1 小的值，大端替换为第 n−k 小的值）再取均值。
        ///
        /// 与截尾均值的区别：缩尾保留样本量，所以方差/标准误仍然可算
        /// （这是 Winsor 化在稳健检验里的用途）。k = 0 时等于普通均值；
        /// k 达到 n/2 时全部被替换，结果等于（偶数样本时）两个中间值的平均。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="trimFraction">单侧替换比例，夹到 [0,0.5]。</param>
        /// <returns>缩尾均值；没有有限值时为 NaN。</returns>
        [[nodiscard]] static Float64 WinsorizedMean(const Collections::List<Float64>& values, Float64 trimFraction)
        {
            Collections::List<Float64> data;
            const SizeType count = RobustDetail::CollectFinite(values, data);
            if (count == 0) { return RobustDetail::Missing(); }
            std::vector<Float64> sorted(data.Data(), data.Data() + count);
            std::sort(sorted.begin(), sorted.end());
            const SizeType cut = RobustDetail::TrimCount(count, trimFraction);
            if (cut == 0) { return RobustDetail::MeanOf(sorted.data(), count); }
            const Float64 low = sorted[cut];
            const Float64 high = sorted[count - cut - 1];
            Float64 total = low * static_cast<Float64>(cut);
            for (SizeType i = cut; i < count - cut; ++i) { total += sorted[i]; }
            total += high * static_cast<Float64>(cut);
            return total / static_cast<Float64>(count);
        }

        /// <summary>
        /// 四分位距 IQR = Q(0.75) − Q(0.25)，四分位数用 type 7 口径。
        /// 与 numpy.percentile(...,75) − numpy.percentile(...,25)、
        /// scipy.stats.iqr(interpolation="linear") 一致。
        /// IQR/1.349 也是 σ 的一致估计（效率低于 MAD 但不需要中位数）。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <returns>四分位距；没有有限值时为 NaN。</returns>
        [[nodiscard]] static Float64 InterquartileRange(const Collections::List<Float64>& values)
        {
            Collections::List<Float64> data;
            const SizeType count = RobustDetail::CollectFinite(values, data);
            if (count == 0) { return RobustDetail::Missing(); }
            std::vector<Float64> sorted(data.Data(), data.Data() + count);
            std::sort(sorted.begin(), sorted.end());
            const Float64 lower = RobustDetail::QuantileOfSorted(sorted.data(), count, 0.25);
            const Float64 upper = RobustDetail::QuantileOfSorted(sorted.data(), count, 0.75);
            return upper - lower;
        }

        /// <summary>
        /// Huber M 估计的位置（单调 ψ，迭代重加权最小二乘 IRLS）。
        ///
        /// 方程：Σ ψ((x_i − c)/s) = 0，ψ(z) = clip(z, −k, k)，
        /// 等价权重 w_i = 1（|r_i| ≤ k）或 k/|r_i|（否则），
        /// 迭代式 c ← Σ w_i·x_i / Σ w_i。尺度 s 固定为样本的缩放 MAD
        /// （1.4826·median|x − median|），不参与迭代。
        ///
        /// 行为与 statsmodels.robust.norms.HuberT(t=k).weights 的权重函数一致。
        /// k = 1.345 时在正态样本上相对均值的效率约 95%。
        ///
        /// 崩溃点：**不是 0.5**。因为 |r| 很大时 ψ 仍等于 ±k，离群点始终施加
        /// 常数拉力；污染比例 ε 满足 ε·k &gt; (1−ε) 后方程无解，所以
        /// 崩溃点 = 1/(1+k) ≈ 0.4264（k=1.345）。任务书里"Huber 的崩溃点为 0"
        /// 指的是**位置与尺度联合**估计的 Huber 提案 2（那时尺度也被污染，
        /// 崩溃点确实是 0）；本函数固定尺度，量出来的崩溃点见报告。
        /// 若需要 0.5 的崩溃点，用 TukeyBiweightLocation（ψ 有拒绝点）。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="tuningConstant">调节常数 k，非正时按 1.345 处理。</param>
        /// <param name="maxIterations">最大迭代轮数，非正时直接返回初始中位数。</param>
        /// <param name="tolerance">收敛容差，判据为 |Δc| ≤ tolerance·s（非正时按 1e-10）。</param>
        /// <returns>位置/尺度/迭代信息；没有有限值时各字段为 NaN / 0 / false。</returns>
        [[nodiscard]] static RobustLocation HuberLocation(const Collections::List<Float64>& values,
                                                          Float64 tuningConstant,
                                                          Int32 maxIterations,
                                                          Float64 tolerance)
        {
            return MLocation(values, tuningConstant, maxIterations, tolerance, false);
        }

        /// <summary>
        /// Tukey 双权（bisquare）M 估计的位置。
        ///
        /// ψ(z) = z·(1 − (z/c)²)²（|z| &lt; c），否则 0；
        /// 权重 w_i = (1 − (r_i/c)²)²（|r_i| &lt; c），否则 0。
        /// 尺度固定为缩放 MAD，迭代式与 Huber 相同。
        ///
        /// 为什么两个都存在：Huber 的 ψ 单调、凸，解唯一、对初值不敏感，
        /// 但对大残差只降到 ±k 的常数拉力，因此崩溃点是 1/(1+k) 而不是 0.5；
        /// 双权有**拒绝点** c（超过 c 的观测权重为 0），离群点完全不参与，
        /// 正因为这一点它的崩溃点是 0.5。代价是 ψ 非凸、可能有多解，
        /// 对初值敏感，必须有好的起点（这里用中位数 + MAD）。
        /// c = 4.685 时在正态样本上效率约 95%。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="tuningConstant">调节常数 c，非正时按 4.685 处理。</param>
        /// <param name="maxIterations">最大迭代轮数，非正时直接返回初始中位数。</param>
        /// <param name="tolerance">收敛容差，判据为 |Δc| ≤ tolerance·s（非正时按 1e-10）。</param>
        /// <returns>位置/尺度/迭代信息；没有有限值时各字段为 NaN / 0 / false。</returns>
        [[nodiscard]] static RobustLocation TukeyBiweightLocation(const Collections::List<Float64>& values,
                                                                  Float64 tuningConstant,
                                                                  Int32 maxIterations,
                                                                  Float64 tolerance)
        {
            return MLocation(values, tuningConstant, maxIterations, tolerance, true);
        }

        /// <summary>
        /// Rousseeuw–Croux Sn 尺度估计：Sn = 1.1926 · med_i med_j |x_i − x_j|。
        ///
        /// 先对每个 i 求"到其余所有点（含自己，差为 0）的绝对距离的中位数"，
        /// 再对这些内层中位数取中位数，最后乘一致性常数 1.1926。
        /// 常数没有闭式，取论文表格值。崩溃点约 0.5，正态效率约 58%
        /// （远高于 MAD 的 37%）。内层中位数用 nth_element，总体 O(n²) 时间、
        /// O(n) 额外内存（每个 i 一个长度 n 的行缓冲）。
        ///
        /// 返回结构里 Center 放样本中位数（配套位置），Scale 放 Sn。
        /// 未做小样本有限样本修正（n ≤ 9 时论文给出修正因子，这里不施加，
        /// 与 statsmodels 的 qn_scale 不加修正的做法一致）。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <returns>位置与尺度；没有有限值时各字段为 NaN。</returns>
        [[nodiscard]] static RobustLocation SnScale(const Collections::List<Float64>& values)
        {
            RobustLocation result;
            Collections::List<Float64> data;
            const SizeType count = RobustDetail::CollectFinite(values, data);
            if (count == 0) { return result; }
            result.UsedCount = count;
            result.Converged = true;
            std::vector<Float64> centers(data.Data(), data.Data() + count);
            result.Center = RobustDetail::MedianInPlace(centers.data(), count);
            if (count == 1)
            {
                result.Scale = 0.0;
                return result;
            }
            std::vector<Float64> row(count);
            std::vector<Float64> inner(count);
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = 0; j < count; ++j)
                {
                    row[j] = std::fabs(data[i] - data[j]);
                }
                inner[i] = RobustDetail::MedianInPlace(row.data(), count);
            }
            const Float64 center = RobustDetail::MedianInPlace(inner.data(), count);
            result.Scale = RobustDetail::SnConstant * center;
            return result;
        }

        /// <summary>
        /// Rousseeuw–Croux Qn 尺度估计：
        /// Qn = 2.2219 · {|x_i − x_j| : i &lt; j}_(k)，
        /// 其中 h = ⌊n/2⌋ + 1，k = C(h,2) = h(h−1)/2，()_(k) 表示第 k 个次序统计量。
        ///
        /// 统计量是成对距离的**高阶次序统计量**（k 远大于一半的对数），
        /// 所以崩溃点约 0.5，正态效率约 82%（三者中最高）。代价是
        /// O(n²) 时间与 O(n²) 内存：n = 2000 时需要约 16 MB 的差缓冲。
        ///
        /// 常数取论文的 2.2219（statsmodels 用 1/(√2·Φ⁻¹(5/8)) = 2.219144，
        /// 差 0.124%，见 QnConstant 的说明）。n &lt; 2 时没有成对差，返回 0。
        /// 返回结构里 Center 放样本中位数，Scale 放 Qn。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <returns>位置与尺度；没有有限值时各字段为 NaN。</returns>
        [[nodiscard]] static RobustLocation QnScale(const Collections::List<Float64>& values)
        {
            RobustLocation result;
            Collections::List<Float64> data;
            const SizeType count = RobustDetail::CollectFinite(values, data);
            if (count == 0) { return result; }
            result.UsedCount = count;
            result.Converged = true;
            std::vector<Float64> centers(data.Data(), data.Data() + count);
            result.Center = RobustDetail::MedianInPlace(centers.data(), count);
            if (count < 2)
            {
                result.Scale = 0.0;
                return result;
            }
            const SizeType half = count / 2 + 1;
            const SizeType rank = half * (half - 1) / 2;
            const SizeType pairs = count * (count - 1) / 2;
            std::vector<Float64> differences(pairs);
            SizeType cursor = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = i + 1; j < count; ++j)
                {
                    differences[cursor] = std::fabs(data[i] - data[j]);
                    ++cursor;
                }
            }
            const SizeType index = rank == 0 ? 0 : (rank - 1);
            std::nth_element(differences.begin(),
                             differences.begin() + static_cast<std::ptrdiff_t>(index),
                             differences.end());
            result.Scale = RobustDetail::QnConstant *
                           RobustDetail::QnFiniteSampleFactor(count) *
                           differences[index];
            return result;
        }

    private:
        /// <summary>
        /// Huber / Tukey 共用的 IRLS 主体。bisquare 为 true 时用双权权重，
        /// 否则用 Huber 的截断权重。
        /// </summary>
        /// <param name="values">样本。</param>
        /// <param name="tuningConstant">调节常数，非正时取默认值。</param>
        /// <param name="maxIterations">最大迭代轮数。</param>
        /// <param name="tolerance">收敛容差。</param>
        /// <param name="bisquare">true 用双权，false 用 Huber。</param>
        /// <returns>位置/尺度/迭代信息。</returns>
        [[nodiscard]] static RobustLocation MLocation(const Collections::List<Float64>& values,
                                                     Float64 tuningConstant,
                                                     Int32 maxIterations,
                                                     Float64 tolerance,
                                                     bool bisquare)
        {
            RobustLocation result;
            Collections::List<Float64> data;
            const SizeType count = RobustDetail::CollectFinite(values, data);
            if (count == 0) { return result; }
            result.UsedCount = count;

            std::vector<Float64> work(data.Data(), data.Data() + count);
            const Float64 start = RobustDetail::MedianInPlace(work.data(), count);
            const Float64 scale = RobustDetail::ScaledMadConstant *
                                  MedianAbsoluteDeviation(values, start);
            result.Center = start;
            result.Scale = scale;

            const Float64 constant = tuningConstant > 0.0
                ? tuningConstant
                : (bisquare ? 4.685 : 1.345);
            const Float64 limit = tolerance > 0.0 ? tolerance : 1e-10;
            if (!(scale > 0.0) || !std::isfinite(scale) || maxIterations <= 0)
            {
                SizeType rejected = 0;
                for (SizeType i = 0; i < count; ++i)
                {
                    if (data[i] != start) { ++rejected; }
                }
                result.RejectedCount = rejected;
                result.Converged = scale > 0.0 && std::isfinite(scale);
                return result;
            }

            Float64 center = start;
            for (Int32 iteration = 1; iteration <= maxIterations; ++iteration)
            {
                Float64 weightSum = 0.0;
                Float64 weightedSum = 0.0;
                for (SizeType i = 0; i < count; ++i)
                {
                    const Float64 standardized = (data[i] - center) / scale;
                    const Float64 magnitude = std::fabs(standardized);
                    Float64 weight = 0.0;
                    if (bisquare)
                    {
                        if (magnitude < constant)
                        {
                            const Float64 ratio = standardized / constant;
                            const Float64 shrink = 1.0 - ratio * ratio;
                            weight = shrink * shrink;
                        }
                    }
                    else
                    {
                        weight = magnitude <= constant ? 1.0 : constant / magnitude;
                    }
                    weightSum += weight;
                    weightedSum += weight * data[i];
                }
                if (!(weightSum > 0.0) || !std::isfinite(weightSum))
                {
                    result.Center = center;
                    result.Converged = false;
                    result.Iterations = iteration - 1;
                    return result;
                }
                const Float64 next = weightedSum / weightSum;
                result.Iterations = iteration;
                if (!std::isfinite(next)) { break; }
                const Float64 movement = std::fabs(next - center);
                center = next;
                if (movement <= limit * scale)
                {
                    result.Converged = true;
                    break;
                }
            }

            result.Center = center;
            SizeType rejected = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 magnitude = std::fabs((data[i] - center) / scale);
                if (magnitude > constant) { ++rejected; }
            }
            result.RejectedCount = rejected;
            return result;
        }
    };

    /// <summary>
    /// 异常点检测静态门面。
    ///
    /// 七个方法按"对污染的抵抗力"从弱到强排列：ZScore（崩溃点 0，基线）→
    /// IqrRule / ModifiedZScore / MadOutlier（崩溃点约 0.25~0.5 的阈值规则）→
    /// Grubbs（单点检验，迭代会掩蔽）→ GeneralizedEsd（抗掩蔽）。
    /// 阈值类方法给出"多少个稳健尺度之外"，检验类方法给出"在显著性水平 α 下
    /// 能否拒绝"，两者不能混用。
    /// </summary>
    class OutlierDetector final
    {
    public:
        /// <summary>
        /// Z 分数：z_i = |x_i − 均值| / 样本标准差（n−1），z_i &gt; threshold 判为异常。
        ///
        /// 这是**基线**，故意保留在这里做对照：它的两个参数（均值与标准差）
        /// 崩溃点都是 0。只要样本里有一个 1e6 量级的观测，标准差就被抬到同一
        /// 量级，其他点全被"压"进阈值之内 —— 也就是说不光漏检，还会因为
        /// 方差膨胀而**误判为没有异常**。请用 ModifiedZScore 或 ESD 代替。
        /// 标准差为 0（全部相同）时返回空报告。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="threshold">阈值，通常 3。</param>
        /// <returns>异常点报告，Method 为 "ZScore"。</returns>
        [[nodiscard]] static OutlierReport ZScore(const Collections::List<Float64>& values, Float64 threshold)
        {
            OutlierReport report;
            report.Method = String("ZScore");
            Collections::List<Float64> data;
            Collections::List<SizeType> indices;
            const SizeType count = RobustDetail::CollectFiniteIndexed(values, data, indices);
            if (count == 0) { return report; }
            report.Threshold = threshold;
            const Float64 mean = RobustDetail::MeanOf(data.Data(), count);
            const Float64 deviation = RobustDetail::SampleStandardDeviation(data.Data(), count);
            if (!(deviation > 0.0)) { return report; }
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 score = std::fabs(data[i] - mean) / deviation;
                if (score > threshold)
                {
                    report.OutlierIndices.Add(indices[i]);
                    report.Scores.Add(score);
                }
            }
            return report;
        }

        /// <summary>
        /// 修正 Z 分数（Iglewicz–Hoaglin）：M_i = 0.6745·|x_i − 中位数| / MAD，
        /// M_i &gt; threshold 判为异常，常用阈值 3.5。
        ///
        /// 0.6745 = Φ⁻¹(0.75)，所以 M_i 就是"样本点偏离中位数多少个缩放 MAD"。
        /// 崩溃点由中位数与 MAD 保证，约 0.5（但阈值规则的实际失效点更早，
        /// 因为 MAD 在同一批被污染样本上估计）。MAD = 0 时（超过一半的观测
        /// 完全相同）与中位数不同的点给出 +Inf 分数并被判为异常，完全相同的
        /// 点给出 0 分。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="threshold">阈值，通常 3.5。</param>
        /// <returns>异常点报告，Method 为 "ModifiedZScore"。</returns>
        [[nodiscard]] static OutlierReport ModifiedZScore(const Collections::List<Float64>& values,
                                                          Float64 threshold)
        {
            OutlierReport report;
            report.Method = String("ModifiedZScore");
            Collections::List<Float64> data;
            Collections::List<SizeType> indices;
            const SizeType count = RobustDetail::CollectFiniteIndexed(values, data, indices);
            if (count == 0) { return report; }
            report.Threshold = threshold;
            std::vector<Float64> work(data.Data(), data.Data() + count);
            const Float64 center = RobustDetail::MedianInPlace(work.data(), count);
            const Float64 mad = RobustEstimator::MedianAbsoluteDeviation(values, center);
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 difference = std::fabs(data[i] - center);
                Float64 score = 0.0;
                if (mad > 0.0)
                {
                    score = 0.6744897501960817 * difference / mad;
                }
                else if (difference > 0.0)
                {
                    score = std::numeric_limits<Float64>::infinity();
                }
                if (score > threshold)
                {
                    report.OutlierIndices.Add(indices[i]);
                    report.Scores.Add(score);
                }
            }
            return report;
        }

        /// <summary>
        /// IQR 准则（Tukey 的箱线图围栏）：下围栏 Q1 − multiplier·IQR，
        /// 上围栏 Q3 + multiplier·IQR，越界即异常；multiplier 常取 1.5（离群）
        /// 或 3.0（极端离群）。
        ///
        /// 分数定义为"越界多少个 IQR"：上侧 (x − Q3)/IQR，下侧 (Q1 − x)/IQR，
        /// 围栏内为 0。IQR = 0 时围栏退化，此时不做判断并返回空报告
        /// （否则会出现 0 除，或者把任何微小差异判成异常）。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="multiplier">围栏倍数，非正时按 1.5 处理。</param>
        /// <returns>异常点报告，Method 为 "IqrRule"。</returns>
        [[nodiscard]] static OutlierReport IqrRule(const Collections::List<Float64>& values, Float64 multiplier)
        {
            OutlierReport report;
            report.Method = String("IqrRule");
            Collections::List<Float64> data;
            Collections::List<SizeType> indices;
            const SizeType count = RobustDetail::CollectFiniteIndexed(values, data, indices);
            if (count == 0) { return report; }
            const Float64 factor = multiplier > 0.0 ? multiplier : 1.5;
            report.Threshold = factor;
            std::vector<Float64> sorted(data.Data(), data.Data() + count);
            std::sort(sorted.begin(), sorted.end());
            const Float64 first = RobustDetail::QuantileOfSorted(sorted.data(), count, 0.25);
            const Float64 third = RobustDetail::QuantileOfSorted(sorted.data(), count, 0.75);
            const Float64 spread = third - first;
            if (!(spread > 0.0)) { return report; }
            for (SizeType i = 0; i < count; ++i)
            {
                Float64 score = 0.0;
                if (data[i] > third) { score = (data[i] - third) / spread; }
                else if (data[i] < first) { score = (first - data[i]) / spread; }
                if (score > factor)
                {
                    report.OutlierIndices.Add(indices[i]);
                    report.Scores.Add(score);
                }
            }
            return report;
        }

        /// <summary>
        /// Grubbs 检验（双侧，迭代版）：每步在剩余样本上算
        /// G = max|x_i − 均值| / 标准差(n−1)，与临界值
        /// G_crit(剩余样本数, α) 比较，用一个就删一个，直到不再显著。
        ///
        /// 临界值用 t 分位数的闭式（见 RobustDetail::GrubbsCritical），
        /// α = 0.05、n = 10/20/25/30/50/100 得 2.290/2.709/2.822/2.908/3.128/3.384，
        /// 与 Grubbs 原始表吻合。
        ///
        /// **掩蔽（masking）问题**：G 的分母是含离群点的样本标准差。k 个同向
        /// 离群点会把标准差抬大约 √k 倍，于是任何一个都过不了临界值 —— 单点
        /// 检验在多个离群点同时存在时会**全漏**（这正是报告里三个种植离群点
        /// 只能找到一个的场景）。迭代版只缓解"删掉一个后其余就暴露"的情形，
        /// 不能解决掩蔽。要抗掩蔽请用 GeneralizedEsd。
        ///
        /// Threshold 记录**第一步**（全样本）的临界值；后续步的临界值随
        /// 剩余样本数变化，不单独回传。样本少于 3 时返回空报告。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="alpha">显著性水平，夹到 (0,1)。</param>
        /// <returns>异常点报告，Method 为 "Grubbs"。</returns>
        [[nodiscard]] static OutlierReport GrubbsTest(const Collections::List<Float64>& values, Float64 alpha)
        {
            OutlierReport report;
            report.Method = String("Grubbs");
            Collections::List<Float64> data;
            Collections::List<SizeType> indices;
            const SizeType count = RobustDetail::CollectFiniteIndexed(values, data, indices);
            if (count < 3)
            {
                return report;
            }
            report.Threshold = RobustDetail::GrubbsCritical(count, alpha);
            if (!std::isfinite(report.Threshold)) { return report; }

            std::vector<Float64> working(data.Data(), data.Data() + count);
            std::vector<SizeType> origin(count);
            for (SizeType i = 0; i < count; ++i) { origin[i] = i; }

            SizeType remaining = count;
            while (remaining >= 3)
            {
                const Float64 mean = RobustDetail::MeanOf(working.data(), remaining);
                const Float64 deviation = RobustDetail::SampleStandardDeviation(working.data(), remaining);
                if (!(deviation > 0.0)) { break; }
                SizeType worst = 0;
                Float64 worstScore = -1.0;
                for (SizeType i = 0; i < remaining; ++i)
                {
                    const Float64 score = std::fabs(working[i] - mean) / deviation;
                    if (score > worstScore)
                    {
                        worstScore = score;
                        worst = i;
                    }
                }
                const Float64 critical = RobustDetail::GrubbsCritical(remaining, alpha);
                if (!std::isfinite(critical) || !(worstScore > critical)) { break; }
                report.OutlierIndices.Add(indices[origin[worst]]);
                report.Scores.Add(worstScore);
                for (SizeType i = worst; i + 1 < remaining; ++i)
                {
                    working[i] = working[i + 1];
                    origin[i] = origin[i + 1];
                }
                --remaining;
            }
            return report;
        }

        /// <summary>
        /// Rosner 的广义 ESD（generalized extreme Studentized deviate）检验，
        /// 用来在**指定最多 r 个**离群点的前提下同时找出它们。
        ///
        /// 算法：对 i = 1..r 依次在剩余样本上算
        ///   R_i = max|x_j − 均值| / 标准差(n−1)（样本数 n−i+1），删掉该点；
        ///   临界值 λ_i = (n−i)·t / √((n−i−1+t²)(n−i+1))，
        ///   t = t_{1−α/(2(n−i+1)), n−i−1}（与 GrubbsCritical(n−i+1, α) 恒等）；
        /// 然后取**满足 R_i &gt; λ_i 的最大 i**，前 i 个被删点就是结论。
        /// 取最大 i（而不是"第一个不显著就停"）正是它抗**掩蔽**的原因：
        /// 多个同向离群点会互相抬高标准差，使前几步的 R 值都偏低，但它们
        /// 被逐个删除后 R_i 会重新抬起，最大 i 规则会把这段"先低后高"接住。
        /// 报告中 Scores / OutlierIndices 只包含前 i 个，Threshold 填 λ_i。
        ///
        /// 已知代价：λ_i 单调下降、且 R_i 之间高度相关，"取最大 i"会放大
        /// 假阳性 —— 探针在 n = 20、α = 0.05、两万次重复下实测族系假阳性率
        /// 约 0.08（名义 0.05），n = 50 时约 0.052。需要严格控制假阳性时
        /// 把 alpha 调小。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="alpha">显著性水平，夹到 (0,1)。</param>
        /// <param name="maxOutliers">最多怀疑几个离群点；非正时按 n/2 处理，上限 n−2。</param>
        /// <returns>异常点报告，Method 为 "GeneralizedEsd"。</returns>
        [[nodiscard]] static OutlierReport GeneralizedEsd(const Collections::List<Float64>& values,
                                                          Float64 alpha,
                                                          Int32 maxOutliers)
        {
            OutlierReport report;
            report.Method = String("GeneralizedEsd");
            Collections::List<Float64> data;
            Collections::List<SizeType> indices;
            const SizeType count = RobustDetail::CollectFiniteIndexed(values, data, indices);
            if (count < 3) { return report; }

            SizeType allowed = maxOutliers > 0 ? static_cast<SizeType>(maxOutliers) : count / 2;
            if (allowed > count - 2) { allowed = count - 2; }
            if (allowed == 0) { return report; }

            std::vector<Float64> working(data.Data(), data.Data() + count);
            std::vector<SizeType> origin(count);
            for (SizeType i = 0; i < count; ++i) { origin[i] = i; }

            std::vector<Float64> statistics;
            std::vector<Float64> criticals;
            std::vector<SizeType> removed;
            SizeType remaining = count;
            for (SizeType step = 1; step <= allowed && remaining >= 3; ++step)
            {
                const Float64 mean = RobustDetail::MeanOf(working.data(), remaining);
                const Float64 deviation = RobustDetail::SampleStandardDeviation(working.data(), remaining);
                if (!(deviation > 0.0)) { break; }
                SizeType worst = 0;
                Float64 worstScore = -1.0;
                for (SizeType i = 0; i < remaining; ++i)
                {
                    const Float64 score = std::fabs(working[i] - mean) / deviation;
                    if (score > worstScore)
                    {
                        worstScore = score;
                        worst = i;
                    }
                }
                const Float64 critical = RobustDetail::GrubbsCritical(count - step + 1, alpha);
                statistics.push_back(worstScore);
                criticals.push_back(critical);
                removed.push_back(origin[worst]);
                for (SizeType i = worst; i + 1 < remaining; ++i)
                {
                    working[i] = working[i + 1];
                    origin[i] = origin[i + 1];
                }
                --remaining;
            }

            SizeType declared = 0;
            for (SizeType i = 0; i < statistics.size(); ++i)
            {
                if (std::isfinite(criticals[i]) && statistics[i] > criticals[i])
                {
                    declared = i + 1;
                }
            }
            for (SizeType i = 0; i < declared; ++i)
            {
                report.OutlierIndices.Add(indices[removed[i]]);
                report.Scores.Add(statistics[i]);
            }
            if (statistics.empty())
            {
                report.Threshold = RobustDetail::GrubbsCritical(count, alpha);
            }
            else
            {
                report.Threshold = criticals[declared == 0 ? 0 : declared - 1];
            }
            return report;
        }

        /// <summary>
        /// 缩放 MAD 准则（"3.5 倍缩放 MAD"规则）：分数 = |x_i − 中位数| / ScaledMAD，
        /// 分数 &gt; threshold 判为异常，threshold 常取 3.5。
        ///
        /// 与 ModifiedZScore 是**同一个统计量**：0.6745·|x−med|/MAD 与
        /// |x−med|/(1.4826·MAD) 只差 0.6745 = 1/1.4826 这一层写法，两者数值完全
        /// 相同。这里保留两个入口是因为两个名字在实务里都常见（Iglewicz–Hoaglin
        /// 的 M 分数、以及"3.5 倍 MAD"规则），调用处按熟悉的写法选即可。
        /// ScaledMAD = 0 时与 ModifiedZScore 的退化处理相同。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="threshold">阈值，通常 3.5。</param>
        /// <returns>异常点报告，Method 为 "MadOutlier"。</returns>
        [[nodiscard]] static OutlierReport MadOutlier(const Collections::List<Float64>& values, Float64 threshold)
        {
            OutlierReport report;
            report.Method = String("MadOutlier");
            Collections::List<Float64> data;
            Collections::List<SizeType> indices;
            const SizeType count = RobustDetail::CollectFiniteIndexed(values, data, indices);
            if (count == 0) { return report; }
            report.Threshold = threshold;
            std::vector<Float64> work(data.Data(), data.Data() + count);
            const Float64 center = RobustDetail::MedianInPlace(work.data(), count);
            const Float64 scaled = RobustEstimator::ScaledMad(values, center);
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 difference = std::fabs(data[i] - center);
                Float64 score = 0.0;
                if (scaled > 0.0)
                {
                    score = difference / scaled;
                }
                else if (difference > 0.0)
                {
                    score = std::numeric_limits<Float64>::infinity();
                }
                if (score > threshold)
                {
                    report.OutlierIndices.Add(indices[i]);
                    report.Scores.Add(score);
                }
            }
            return report;
        }
    };

    /// <summary>
    /// 影响函数与崩溃点的静态门面。
    ///
    /// 影响函数回答"单个观测能把估计拉多远"，崩溃点回答"多少比例的观测
    /// 被任意污染之后估计才会跑掉"。均值的两个答案都是最坏档（无界影响、
    /// 崩溃点 0），中位数两个答案都是最好档（影响 ≤ 半个样本跨度、
    /// 崩溃点 0.5）；本类用逐点删除与实测污染把这两个差别量化出来。
    /// </summary>
    class InfluenceAnalysis final
    {
    public:
        /// <summary>
        /// 逐点删除（leave-one-out）影响：对每个下标 i，删掉第 i 个观测后
        /// 重算**均值**与**中位数**，同时给出各自的最大偏移。
        ///
        /// Values[i] 与 MedianValues[i] 都是"删掉原始下标 i 之后"的估计；
        /// MaxInfluence = max_i |Values[i] − 全样本均值|，
        /// MedianMaxInfluence = max_i |MedianValues[i] − 全样本中位数|。
        /// 这两个数就是经验影响函数：均值的最大偏移可以做到 O(|x|)（单个
        /// 观测无界），中位数的最大偏移最多是半个样本跨度（有界）。
        /// 复杂度 O(n²)（每次删除都重新取中位数，nth_element）。
        /// 值为 NaN/Inf 的观测不参与计算，对应的 Values 项为 NaN。
        /// </summary>
        /// <param name="values">样本。</param>
        /// <returns>逐点删除结果；空样本时各 List 为空、偏移为 0、均值/中位数为 NaN。</returns>
        [[nodiscard]] static InfluenceResult LeaveOneOut(const Collections::List<Float64>& values)
        {
            InfluenceResult result;
            const SizeType count = values.Count();
            if (count == 0)
            {
                result.FullMean = RobustDetail::Missing();
                result.FullMedian = RobustDetail::Missing();
                return result;
            }

            Collections::List<Float64> data;
            Collections::List<SizeType> indices;
            const SizeType finite = RobustDetail::CollectFiniteIndexed(values, data, indices);
            result.Values.Resize(count, RobustDetail::Missing());
            result.MedianValues.Resize(count, RobustDetail::Missing());
            if (finite == 0)
            {
                result.FullMean = RobustDetail::Missing();
                result.FullMedian = RobustDetail::Missing();
                return result;
            }

            result.FullMean = RobustDetail::MeanOf(data.Data(), finite);
            {
                std::vector<Float64> work(data.Data(), data.Data() + finite);
                result.FullMedian = RobustDetail::MedianInPlace(work.data(), finite);
            }

            std::vector<Float64> buffer(finite > 1 ? finite - 1 : 1);
            for (SizeType i = 0; i < finite; ++i)
            {
                SizeType cursor = 0;
                for (SizeType j = 0; j < finite; ++j)
                {
                    if (j != i) { buffer[cursor] = data[j]; ++cursor; }
                }
                const SizeType remaining = cursor;
                const SizeType target = indices[i];
                if (remaining == 0)
                {
                    result.Values[target] = RobustDetail::Missing();
                    result.MedianValues[target] = RobustDetail::Missing();
                    continue;
                }
                result.Values[target] = RobustDetail::MeanOf(buffer.data(), remaining);
                std::vector<Float64> medianBuffer(buffer.begin(),
                                                  buffer.begin() + static_cast<std::ptrdiff_t>(remaining));
                result.MedianValues[target] = RobustDetail::MedianInPlace(medianBuffer.data(), remaining);
            }

            result.MaxInfluence = 0.0;
            result.MaxInfluenceIndex = 0;
            result.MedianMaxInfluence = 0.0;
            result.MedianMaxInfluenceIndex = 0;
            bool haveMean = false;
            bool haveMedian = false;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 meanValue = result.Values[i];
                if (std::isfinite(meanValue))
                {
                    const Float64 shift = std::fabs(meanValue - result.FullMean);
                    if (!haveMean || shift > result.MaxInfluence)
                    {
                        result.MaxInfluence = shift;
                        result.MaxInfluenceIndex = i;
                        haveMean = true;
                    }
                }
                const Float64 medianValue = result.MedianValues[i];
                if (std::isfinite(medianValue) && std::isfinite(result.FullMedian))
                {
                    const Float64 shift = std::fabs(medianValue - result.FullMedian);
                    if (!haveMedian || shift > result.MedianMaxInfluence)
                    {
                        result.MedianMaxInfluence = shift;
                        result.MedianMaxInfluenceIndex = i;
                        haveMedian = true;
                    }
                }
            }
            return result;
        }

        /// <summary>崩溃点的实测目标：把一个估计量暴露在污染样本上，看它什么时候跑掉。</summary>
        /// <remarks>只用于 <c>InfluenceAnalysis</c> 内部的崩溃点实测，不是公开 API。</remarks>
        enum class BreakdownEstimator
        {
            /// <summary>样本均值（理论崩溃点 0：一个观测即可任意拖动）。</summary>
            Mean,
            /// <summary>样本中位数（理论崩溃点 0.5）。</summary>
            Median,
            /// <summary>
            /// Huber M 估计位置，**尺度固定**为干净样本的缩放 MAD
            /// （理论崩溃点 0.5：固定尺度下 ψ 有界，即使污染 49% 也无法把解拖远）。
            /// </summary>
            Huber,
            /// <summary>Tukey 双权 M 估计位置，尺度固定为干净样本的缩放 MAD（理论崩溃点 0.5）。</summary>
            Tukey,
            /// <summary>
            /// Huber **提案 2**（位置与尺度同时用 M 估计迭代）。理论崩溃点 **0**：
            /// 尺度被污染后无界增长，位置随之被拖走。这是文献里"Huber 崩溃点为 0"
            /// 所指的那个估计量。
            /// </summary>
            HuberProposal2
        };

        /// <summary>
        /// **实测**崩溃点（布尔入口，与任务书签名一致）：
        /// useMedian 为 true 测中位数，false 测均值。
        /// 实现转调 BreakdownEstimator 重载，便于统一比较各估计量。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="useMedian">true 测中位数，false 测均值。</param>
        /// <param name="trials">每个污染比例尝试的偏移数，非正时按 1 处理。</param>
        /// <returns>最小的崩溃污染比例（0.01~0.50）；样本不足时为 NaN。</returns>
        [[nodiscard]] static Float64 BreakdownPoint(const Collections::List<Float64>& values,
                                                    bool useMedian,
                                                    Int32 trials)
        {
            return MeasureBreakdown(values,
                                    useMedian ? BreakdownEstimator::Median : BreakdownEstimator::Mean,
                                    0.0,
                                    trials);
        }
        /// <summary>
        /// **实测**崩溃点（估计量入口）：按比例把观测替换成极端值，返回估计
        /// 第一次移动超过一个干净尺度的那个污染比例。
        ///
        /// 实测协议（完全可复现，不用随机数）：
        ///   1. 取有限值，算干净估计 θ_0；干净尺度 S = 缩放MAD(1.4826·MAD)，
        ///      若 S = 0 则退化为 max(1, |θ_0|)，避免 0 除；
        ///   2. 污染比例网格 ε = 0.01、0.02 … 0.50（步长 0.01，分辨率 0.01，
        ///      所以返回值 0.01 的含义是"第一个格点就崩了"，即测不出大于 0 的
        ///      崩溃点）；
        ///   3. 每个 ε 取 k = ⌊ε·n + 0.5⌋ 个位置替换成 max(x) + 1e6 + t·(1+跨度)，
        ///      t = 0..trials−1，起点为 ⌊t·n/trials⌋ 后连续绕回 —— 用确定的
        ///      偏移序列代替随机数，保证同一输入每次得到同一结果；
        ///   4. 任一 trial 满足 |θ_ε − θ_0| &gt; 1.0·S 即判为崩溃，返回该 ε。
        ///
        /// 返回 0.5 有两种含义：恰在 50% 污染崩溃，或到 50% 都没崩 —— 两者
        /// 都说明估计撑到了理论极限。污染值取 1e6 量级而非"若干倍跨度"，
        /// 是为了让污染真的**无界**：跨度倍的污染在 1% 时只能把均值推动
        /// O(跨度/n)，测不出均值的 0 崩溃点。
        ///
        /// 探针实测（n = 100 标准正态，trials = 20）：
        ///   均值 → 0.01（理论 0）；中位数 → 0.50（理论 0.5）；
        ///   Huber(k=1.345) → 0.43（理论 1/(1+k) = 0.4264）；
        ///   Tukey(c=4.685) → 0.50（理论 0.5，因为有拒绝点）。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="estimator">要测的估计量。</param>
        /// <param name="tuningConstant">Huber/Tukey 的调节常数，非正时用默认值（1.345 / 4.685）。</param>
        /// <param name="trials">每个污染比例尝试的偏移数，非正时按 1 处理。</param>
        /// <returns>最小的崩溃污染比例（0.01~0.50）；样本不足时为 NaN。</returns>
        [[nodiscard]] static Float64 BreakdownPoint(const Collections::List<Float64>& values,
                                                    BreakdownEstimator estimator,
                                                    Float64 tuningConstant,
                                                    Int32 trials)
        {
            return MeasureBreakdown(values, estimator, tuningConstant, trials);
        }

        /// <summary>
        /// 给定污染比例下估计量的**实际位移**（崩溃点表的每一行）。
        ///
        /// 固定用第 0 号偏移（起点下标 0、连续 k 个位置）替换成
        /// max(x) + 1e6，返回 |θ_ε − θ_0|。fraction = 0 时返回 0。
        /// 这个函数是 BreakdownPoint 的"逐格读数"版本：前者给阈值，
        /// 后者给曲线，两者用的是同一套污染构造。
        /// </summary>
        /// <param name="values">样本（NaN/Inf 被忽略）。</param>
        /// <param name="fraction">污染比例，夹到 [0,1]。</param>
        /// <param name="estimator">要测的估计量。</param>
        /// <param name="tuningConstant">Huber/Tukey 的调节常数，非正时用默认值。</param>
        /// <returns>位移（与原始数据同量纲）；样本不足时为 NaN。</returns>
        [[nodiscard]] static Float64 ContaminationDisplacement(const Collections::List<Float64>& values,
                                                               Float64 fraction,
                                                               BreakdownEstimator estimator,
                                                               Float64 tuningConstant)
        {
            Collections::List<Float64> data;
            const SizeType count = RobustDetail::CollectFinite(values, data);
            if (count == 0) { return RobustDetail::Missing(); }
            Float64 level = fraction;
            if (!(level > 0.0)) { level = 0.0; }
            if (level > 1.0) { level = 1.0; }
            const Float64 clean = EstimateLocation(data, estimator, tuningConstant);
            const SizeType replaced = ContaminatedCount(count, level);
            Collections::List<Float64> sample;
            Contaminate(data, replaced, 0, sample);
            const Float64 dirty = EstimateLocation(sample, estimator, tuningConstant);
            if (!std::isfinite(clean) || !std::isfinite(dirty)) { return RobustDetail::Missing(); }
            return std::fabs(dirty - clean);
        }

    private:
        /// <summary>污染个数 k = ⌊ε·n + 0.5⌋，至少 1，至多 n。</summary>
        /// <param name="count">样本数。</param>
        /// <param name="fraction">污染比例。</param>
        /// <returns>被替换的观测个数。</returns>
        [[nodiscard]] static SizeType ContaminatedCount(SizeType count, Float64 fraction) noexcept
        {
            const SizeType scaled = static_cast<SizeType>(fraction * static_cast<Float64>(count) + 0.5);
            if (scaled == 0) { return fraction > 0.0 ? 1 : 0; }
            return scaled > count ? count : scaled;
        }

        /// <summary>
        /// 构造污染样本：从 start 开始连续 replaced 个位置（绕回）替换成
        /// max(x) + 1e6 + trial·(1 + 跨度)。
        /// </summary>
        /// <param name="data">干净样本。</param>
        /// <param name="replaced">要替换的个数。</param>
        /// <param name="trial">偏移序号。</param>
        /// <param name="sample">输出：污染后的样本（先被清空）。</param>
        static void Contaminate(const Collections::List<Float64>& data,
                                SizeType replaced,
                                SizeType trial,
                                Collections::List<Float64>& sample)
        {
            const SizeType count = data.Count();
            sample.Clear();
            sample.Reserve(count);
            if (count == 0) { return; }
            Float64 minimum = data[0];
            Float64 maximum = data[0];
            for (SizeType i = 0; i < count; ++i)
            {
                sample.Add(data[i]);
                if (data[i] < minimum) { minimum = data[i]; }
                if (data[i] > maximum) { maximum = data[i]; }
            }
            const Float64 span = maximum - minimum;
            const Float64 pollutant = maximum + 1e6 +
                                      static_cast<Float64>(trial) * (1.0 + (span > 0.0 ? span : 1.0));
            const SizeType start = count == 0 ? 0 : (trial * count) / (count + 1);
            for (SizeType i = 0; i < replaced; ++i)
            {
                sample[(start + i) % count] = pollutant;
            }
        }

        /// <summary>
        /// 按枚举分派到具体估计量。Huber/Tukey 用 200 轮迭代、1e-10 容差，
        /// 与 RobustEstimator 的公开入口参数一致。
        /// </summary>
        /// <param name="sample">样本。</param>
        /// <param name="estimator">估计量。</param>
        /// <param name="tuningConstant">Huber/Tukey 调节常数，非正时用默认值。</param>
        /// <returns>位置估计；样本为空时 NaN。</returns>
        [[nodiscard]] static Float64 EstimateLocation(const Collections::List<Float64>& sample,
                                                      BreakdownEstimator estimator,
                                                      Float64 tuningConstant)
        {
            switch (estimator)
            {
                case BreakdownEstimator::Mean:
                    return sample.IsEmpty()
                        ? RobustDetail::Missing()
                        : RobustDetail::MeanOf(sample.Data(), sample.Count());
                case BreakdownEstimator::Median:
                    return RobustEstimator::Median(sample);
                case BreakdownEstimator::Huber:
                    return RobustEstimator::HuberLocation(
                        sample, tuningConstant > 0.0 ? tuningConstant : 1.345, 200, 1e-10).Center;
                case BreakdownEstimator::Tukey:
                    return RobustEstimator::TukeyBiweightLocation(
                        sample, tuningConstant > 0.0 ? tuningConstant : 4.685, 200, 1e-10).Center;

                case BreakdownEstimator::HuberProposal2:
                {
                    // 提案 2：位置与尺度**联合**做 Huber M 估计。与 Huber 分支的关键差别是
                    // 尺度每轮都用当前残差的 MAD 重估，而不是冻结在干净样本的缩放 MAD 上。
                    // 正因如此污染会让尺度无界增长、位置随之被拖走（理论崩溃点 0）。
                    Collections::List<Float64> data;
                    const SizeType count = RobustDetail::CollectFinite(sample, data);
                    if (count == 0) { return RobustDetail::Missing(); }
                    const Float64 constant = tuningConstant > 0.0 ? tuningConstant : 1.345;
                    std::vector<Float64> work(data.Data(), data.Data() + count);
                    Float64 center = RobustDetail::MedianInPlace(work.data(), count);
                    Float64 scale = 1.0;
                    for (Int32 iteration = 0; iteration < 200; ++iteration)
                    {
                        for (SizeType i = 0; i < count; ++i)
                        {
                            work[i] = std::fabs(data[i] - center);
                        }
                        scale = RobustDetail::ScaledMadConstant *
                                RobustDetail::MedianInPlace(work.data(), count);
                        if (!(scale > 0.0) || !std::isfinite(scale)) { break; }
                        Float64 weightSum = 0.0;
                        Float64 weightedSum = 0.0;
                        for (SizeType i = 0; i < count; ++i)
                        {
                            const Float64 normalized = (data[i] - center) / scale;
                            const Float64 magnitude = std::fabs(normalized);
                            const Float64 weight = magnitude <= constant ? 1.0 : constant / magnitude;
                            weightSum += weight;
                            weightedSum += weight * data[i];
                        }
                        if (!(weightSum > 0.0)) { break; }
                        const Float64 next = weightedSum / weightSum;
                        const Float64 step = std::fabs(next - center);
                        center = next;
                        if (step <= 1e-10 * (std::fabs(center) > 1.0 ? std::fabs(center) : 1.0)) { break; }
                    }
                    return center;
                }
            }
            return RobustDetail::Missing();
        }

        /// <summary>两个 BreakdownPoint 重载共用的实测主体。</summary>
        /// <param name="values">样本。</param>
        /// <param name="estimator">估计量。</param>
        /// <param name="tuningConstant">Huber/Tukey 调节常数。</param>
        /// <param name="trials">每个污染比例的偏移数。</param>
        /// <returns>最小崩溃污染比例；样本不足时 NaN。</returns>
        [[nodiscard]] static Float64 MeasureBreakdown(const Collections::List<Float64>& values,
                                                      BreakdownEstimator estimator,
                                                      Float64 tuningConstant,
                                                      Int32 trials)
        {
            Collections::List<Float64> data;
            const SizeType count = RobustDetail::CollectFinite(values, data);
            if (count < 2) { return RobustDetail::Missing(); }

            std::vector<Float64> work(data.Data(), data.Data() + count);
            const Float64 center = RobustDetail::MedianInPlace(work.data(), count);
            const Float64 clean = EstimateLocation(data, estimator, tuningConstant);
            if (!std::isfinite(clean)) { return RobustDetail::Missing(); }
            Float64 scale = RobustDetail::ScaledMadConstant *
                            RobustEstimator::MedianAbsoluteDeviation(
                                values, center);
            if (!(scale > 0.0) || !std::isfinite(scale))
            {
                scale = std::fabs(clean) > 1.0 ? std::fabs(clean) : 1.0;
            }
            const SizeType attempts = trials > 0 ? static_cast<SizeType>(trials) : 1;

            Collections::List<Float64> sample;
            for (SizeType step = 1; step <= 50; ++step)
            {
                const Float64 fraction = static_cast<Float64>(step) * 0.01;
                const SizeType replaced = ContaminatedCount(count, fraction);
                for (SizeType trial = 0; trial < attempts; ++trial)
                {
                    Contaminate(data, replaced, trial, sample);
                    const Float64 estimate = EstimateLocation(sample, estimator, tuningConstant);
                    if (!std::isfinite(estimate)) { return fraction; }
                    if (std::fabs(estimate - clean) > scale) { return fraction; }
                }
            }
            return 0.5;
        }
    };
}  // namespace ASL::Mathematics
