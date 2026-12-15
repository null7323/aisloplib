#pragma once

// ============================================================================
//  ASL/SignalProcessing/AdaptiveAnalysis.h
//  非平稳信号分析：经验模态分解（EMD）、瞬时属性（Hilbert）、重分配时频图、
//  Savitzky-Golay 平滑与求导、移动中位数去趋势
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//    同目录已有的 11 个头都建立在「信号平稳」这个前提上：
//      * Transforms.h 的 Stft 返回的是**实数幅度矩阵**（Magnitudes），不带相位，
//        因此既做不了重分配（重分配要求复 STFT 的实部/虚部），也做不了瞬时频率；
//      * SpectralAnalysis.h 是功率谱密度估计，输出的是 |X|² 的统计量，同样丢相位；
//      * PeakAnalysis.h 数的是「时域峰」，而 IMF 的定义要的是**局部极值**
//        （极大 + 极小）与过零数，口径不同；
//      * Filters.h / DigitalFilters.h 是线性时不变滤波，无法把
//        「5 Hz + 50 Hz」这种宽间隔双音按振荡尺度自适应的切开——EMD 正是为此存在。
//    本头补齐这一层：真正的筛过程 EMD（三次样条包络 + Cauchy 型停止判据）、
//    FFT 实现的解析信号 / 瞬时频率、带时间加权与窗导数 STFT 的重分配时频图、
//    Savitzky-Golay 最小二乘 FIR（系数只解一次法方程），以及移动中位数去趋势。
//
//  复用的既有组件
//  --------------------------------------------------------------------------
//    * Collections::List        —— 全部输入输出容器；
//    * Mathematics::Fourier     —— FftAny / InverseAny（任意长度 FFT），
//                                  解析信号与重分配都建在它上面；
//    * Mathematics::NaturalCubicSpline
//                               —— 自然三次样条 + 端点按样条端斜率线性外推，
//                                  正好是包络所需「extrema-extrapolated」边界；
//    * Windows::Create(Hann)    —— 重分配时频图的分析窗，与库内其余模块同一份
//                                  Hann 定义（对称窗，分母 length-1）。
//
//  边界约定（重要）
//  --------------------------------------------------------------------------
//    * 三次样条包络：结点取**局部极值**（首尾样本永不参与，平台取中点），
//      结点之间是自然三次样条（两端二阶导为 0），结点之外按端点一阶导做
//      **线性外推**——即「extrema-extrapolated」，不做 clamp、不做镜像。
//      极值少于 1 个时包络无定义，返回空列表；只有 1 个极值时退化为常数包络；
//      恰好 2 个极值时退化为直连线（与自然样条在该情形下的极限一致）。
//    * Hilbert：解析信号用 FFT 构造（k=0 与偶数长度的 Nyquist 频点保持原样、
//      正频率乘 2、负频率置 0），瞬时频率用相位差分（内部用中心差分、
//      两端用单边差分），因此**两端若干样本必然存在端点瞬态**。
//    * Savitzky-Golay：内部区间是纯 FIR 卷积，两端 hw 个样本改用
//      「对边缘 2hw+1 个样本做同阶最小二乘拟合、再求导求值」的填补规则
//      （与 scipy.signal.savgol_filter 的默认 mode='interp' 逐点同义）。
//
//  失败语义
//  --------------------------------------------------------------------------
//    * 全程不抛异常：空信号、长度 1/2、样本含 NaN/inf、采样率非正、参数越界
//      一律通过 Success/Error 或空列表报告，绝不留半成品；
//    * 结构体式返回值失败时约定：Imfs/HilbertResult 的序列为空、
//      Residual 等于输入（因此 Imfs + Residual 仍精确重构输入）；
//    * 返回 List 的静态函数在参数非法时返回**空列表**，调用方用 IsEmpty() 判别。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Mathematics/Fourier.h"
#include "../Mathematics/Interpolation.h"
#include "../String.h"
#include "Windows.h"

#include <cmath>
#include <cstddef>

namespace ASL::SignalProcessing
{
    namespace AdaptiveAnalysisDetail
    {
        /// <summary>2π 的双精度常量，与库内其他头文件保持同一串数字。</summary>
        inline constexpr Float64 TwoPi = 6.283185307179586476925286766559;

        /// <summary>π 的双精度常量，用于相位折叠与频率换算。</summary>
        inline constexpr Float64 PiValue = 3.141592653589793238462643383279;

        /// <summary>
        /// 判断整个序列是否全部为有限样本。
        /// </summary>
        /// <param name="values">待检查的序列。</param>
        /// <returns>每个样本都满足 isfinite 时为 true；空序列也算 true。</returns>
        [[nodiscard]] inline bool IsFiniteSeries(const Collections::List<Float64>& values) noexcept
        {
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                if (!std::isfinite(values[index]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>
        /// 找出信号的局部极大与局部极小下标（平台合并为一个极值，取平台中点）。
        /// </summary>
        /// <param name="signal">输入信号。</param>
        /// <param name="maxima">输出：局部极大值下标，严格递增。</param>
        /// <param name="minima">输出：局部极小值下标，严格递增。</param>
        /// <remarks>
        /// 与 PeakAnalysis.h 的寻峰口径一致：首尾样本永远不算极值，因此长度小于 3
        /// 的信号没有任何极值。判据是「严格高于左邻、严格高于右侧平台之后的下一项」；
        /// 平台若一直延伸到末样本则不算极值。整个过程只做一次线性扫描。
        /// </remarks>
        inline void FindExtrema(const Collections::List<Float64>& signal,
                                Collections::List<Int32>& maxima,
                                Collections::List<Int32>& minima)
        {
            maxima.Clear();
            minima.Clear();
            const SizeType count = signal.Count();
            if (count < 3)
            {
                return;
            }
            SizeType index = 1;
            while (index + 1 < count)
            {
                const SizeType plateauEnd = [&signal, index, count]() noexcept
                {
                    SizeType probe = index;
                    while (probe + 1 < count && signal[probe + 1] == signal[index])
                    {
                        ++probe;
                    }
                    return probe;
                }();
                if (plateauEnd + 1 >= count)
                {
                    // 平台一直延伸到末样本，右侧没有下坡，构不成极值，后面也不会再有。
                    break;
                }
                const Float64 candidate = signal[index];
                const Float64 left = signal[index - 1];
                const Float64 right = signal[plateauEnd + 1];
                const Int32 reported = static_cast<Int32>(index + (plateauEnd - index) / 2);
                if (candidate > left && candidate > right)
                {
                    maxima.PushBack(reported);
                }
                else if (candidate < left && candidate < right)
                {
                    minima.PushBack(reported);
                }
                index = plateauEnd + 1;
            }
        }

        /// <summary>
        /// 用过给定结点的三次样条求包络（自然边界 + 端点线性外推）。
        /// </summary>
        /// <param name="signal">被求包络的信号。</param>
        /// <param name="knots">样条结点下标（严格递增），通常来自 FindExtrema。</param>
        /// <param name="envelope">输出：与 signal 等长的包络。</param>
        /// <returns>结点为空时返回 false 并清空 envelope；其余情形返回 true。</returns>
        /// <remarks>
        /// 结点数 1 时输出常数包络；结点数 2 时输出两点直线（含外推斜率）；
        /// 结点数不小于 3 时交给 NaturalCubicSpline，它在 [首结点, 末结点] 之外
        /// 按端点一阶导线性外推，正是 EMD 所需要的「extrema-extrapolated」边界。
        /// </remarks>
        [[nodiscard]] inline bool BuildEnvelope(const Collections::List<Float64>& signal,
                                                const Collections::List<Int32>& knots,
                                                Collections::List<Float64>& envelope)
        {
            envelope.Clear();
            const SizeType count = signal.Count();
            const SizeType knotCount = knots.Count();
            if (count == 0 || knotCount == 0)
            {
                return false;
            }
            envelope.Resize(count, 0.0);
            if (knotCount == 1)
            {
                const Float64 level = signal[static_cast<SizeType>(knots[0])];
                for (SizeType index = 0; index < count; ++index)
                {
                    envelope[index] = level;
                }
                return true;
            }
            if (knotCount == 2)
            {
                const Float64 firstX = static_cast<Float64>(knots[0]);
                const Float64 secondX = static_cast<Float64>(knots[1]);
                const Float64 firstY = signal[static_cast<SizeType>(knots[0])];
                const Float64 secondY = signal[static_cast<SizeType>(knots[1])];
                const Float64 slope = (secondY - firstY) / (secondX - firstX);
                for (SizeType index = 0; index < count; ++index)
                {
                    envelope[index] = firstY + slope * (static_cast<Float64>(index) - firstX);
                }
                return true;
            }
            Collections::List<Float64> nodes;
            Collections::List<Float64> values;
            nodes.Resize(knotCount, 0.0);
            values.Resize(knotCount, 0.0);
            for (SizeType index = 0; index < knotCount; ++index)
            {
                const SizeType knot = static_cast<SizeType>(knots[index]);
                nodes[index] = static_cast<Float64>(knot);
                values[index] = signal[knot];
            }
            Mathematics::NaturalCubicSpline<Float64> spline;
            spline.Fit(nodes, values);
            for (SizeType index = 0; index < count; ++index)
            {
                envelope[index] = spline.Evaluate(static_cast<Float64>(index));
            }
            return true;
        }

        /// <summary>
        /// 计算 Cauchy 型筛停止指标：前后两次候选的平方差能量与前一次的平方能量之比。
        /// </summary>
        /// <param name="previous">上一次的候选分量。</param>
        /// <param name="current">本次筛出的候选分量。</param>
        /// <returns>指标值；前一次能量为 0（全零信号）时返回 0，表示已收敛。</returns>
        [[nodiscard]] inline Float64 SiftChangeMeasure(const Collections::List<Float64>& previous,
                                                       const Collections::List<Float64>& current) noexcept
        {
            const SizeType count = previous.Count() < current.Count() ? previous.Count()
                                                                      : current.Count();
            Float64 differenceEnergy = 0.0;
            Float64 referenceEnergy = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 difference = previous[index] - current[index];
                differenceEnergy += difference * difference;
                referenceEnergy += previous[index] * previous[index];
            }
            if (referenceEnergy <= 0.0)
            {
                return 0.0;
            }
            return differenceEnergy / referenceEnergy;
        }

        /// <summary>
        /// 就地求解 order 阶线性方程组（部分主元的高斯消元）。
        /// </summary>
        /// <param name="matrix">行主序的 order×order 系数矩阵，会被覆盖。</param>
        /// <param name="order">方程阶数。</param>
        /// <param name="right">右端向量，返回时被解向量覆盖。</param>
        /// <returns>矩阵相对非奇异时返回 true；主元退化（小于最大元乘 1e-14）返回 false。</returns>
        [[nodiscard]] inline bool SolveLinearSystem(Collections::List<Float64>& matrix, SizeType order,
                                                    Collections::List<Float64>& right)
        {
            if (order == 0 || matrix.Count() < order * order || right.Count() < order)
            {
                return false;
            }
            Float64 scale = 0.0;
            for (SizeType index = 0; index < order * order; ++index)
            {
                scale = std::fmax(scale, std::fabs(matrix[index]));
            }
            const Float64 tolerance = (scale > 0.0) ? scale * 1e-14 : 0.0;
            for (SizeType column = 0; column < order; ++column)
            {
                SizeType pivot = column;
                Float64 best = std::fabs(matrix[column * order + column]);
                for (SizeType row = column + 1; row < order; ++row)
                {
                    const Float64 candidate = std::fabs(matrix[row * order + column]);
                    if (candidate > best)
                    {
                        best = candidate;
                        pivot = row;
                    }
                }
                if (best <= tolerance)
                {
                    return false;
                }
                if (pivot != column)
                {
                    for (SizeType k = 0; k < order; ++k)
                    {
                        const Float64 temporary = matrix[column * order + k];
                        matrix[column * order + k] = matrix[pivot * order + k];
                        matrix[pivot * order + k] = temporary;
                    }
                    const Float64 temporary = right[column];
                    right[column] = right[pivot];
                    right[pivot] = temporary;
                }
                const Float64 diagonal = matrix[column * order + column];
                for (SizeType row = column + 1; row < order; ++row)
                {
                    const Float64 factor = matrix[row * order + column] / diagonal;
                    if (factor == 0.0)
                    {
                        continue;
                    }
                    for (SizeType k = column; k < order; ++k)
                    {
                        matrix[row * order + k] -= factor * matrix[column * order + k];
                    }
                    right[row] -= factor * right[column];
                }
            }
            for (SizeType step = order; step > 0; --step)
            {
                const SizeType row = step - 1;
                Float64 value = right[row];
                for (SizeType column = row + 1; column < order; ++column)
                {
                    value -= matrix[row * order + column] * right[column];
                }
                right[row] = value / matrix[row * order + row];
            }
            return true;
        }

        /// <summary>
        /// 构造法方程的 Gram 矩阵：gram[i][j] = Σ abscissae[n]^(i+j)。
        /// </summary>
        /// <param name="abscissae">拟合自变量的取值序列。</param>
        /// <param name="order">多项式阶数加一（基函数个数）。</param>
        /// <param name="gram">输出：行主序 order×order 矩阵。</param>
        /// <returns>输入合法时返回 true。</returns>
        [[nodiscard]] inline bool BuildGramMatrix(const Collections::List<Float64>& abscissae,
                                                  SizeType order, Collections::List<Float64>& gram)
        {
            gram.Clear();
            if (order == 0 || abscissae.Count() == 0)
            {
                return false;
            }
            gram.Resize(order * order, 0.0);
            for (SizeType row = 0; row < order; ++row)
            {
                for (SizeType column = row; column < order; ++column)
                {
                    Float64 sum = 0.0;
                    for (SizeType index = 0; index < abscissae.Count(); ++index)
                    {
                        const Float64 base = abscissae[index];
                        const SizeType exponent = row + column;
                        Float64 power = 1.0;
                        for (SizeType step = 0; step < exponent; ++step)
                        {
                            power *= base;
                        }
                        sum += power;
                    }
                    gram[row * order + column] = sum;
                    gram[column * order + row] = sum;
                }
            }
            return true;
        }

        /// <summary>
        /// 去除信号均值，避免重分配与 SG 的高阶幂被直流分量放大。
        /// </summary>
        /// <param name="values">输入序列。</param>
        /// <returns>与输入等长、均值归零的新序列；空输入返回空列表。</returns>
        [[nodiscard]] inline Collections::List<Float64> RemoveMean(
            const Collections::List<Float64>& values)
        {
            Collections::List<Float64> result;
            const SizeType count = values.Count();
            if (count == 0)
            {
                return result;
            }
            Float64 sum = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                sum += values[index];
            }
            const Float64 mean = sum / static_cast<Float64>(count);
            result.Resize(count, 0.0);
            for (SizeType index = 0; index < count; ++index)
            {
                result[index] = values[index] - mean;
            }
            return result;
        }
    }  // namespace AdaptiveAnalysisDetail

    /// <summary>经验模态分解的结果。</summary>
    struct ImfResult final
    {
        /// <summary>分解是否成功；成功表示至少筛出一个 IMF。</summary>
        bool Success = false;
        /// <summary>按频率由高到低排列的本征模态函数，每个 IMF 与输入等长。</summary>
        Collections::List<Collections::List<Float64>> Imfs;
        /// <summary>残余趋势；<c>Imfs</c> 之和加上它就是原信号（失败时等于输入）。</summary>
        Collections::List<Float64> Residual;
        /// <summary>累计执行的筛（sift）迭代次数，跨所有 IMF 求和。</summary>
        Int32 TotalSifts = 0;
        /// <summary>失败原因；成功时为空字符串。</summary>
        String Error;
    };

    /// <summary>
    /// 经验模态分解（EMD）。静态门面，无状态。
    /// </summary>
    /// <remarks>
    /// 实现的是 Huang 等人 1998 年原文里的筛过程，而不是「减去滑动平均」这类
    /// 简化替代：每一轮筛都重新找局部极值、用三次样条连成上下包络、取两者均值
    /// 再相减，停止用 Cauchy 型指标
    /// <c>Σ(h_prev − h_new)² / Σ h_prev²</c> 与阈值比较。
    /// 外层把当前残余当作下一轮输入，直到残余的局部极大或局部极小少于 2 个。
    /// </remarks>
    class EmpiricalModeDecomposition final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        EmpiricalModeDecomposition() = delete;

        /// <summary>
        /// 把信号分解为一组本征模态函数与一个残余趋势。
        /// </summary>
        /// <param name="signal">待分解的实值信号，长度至少 5 且样本必须全部有限。</param>
        /// <param name="maxImfs">最多提取的 IMF 个数，必须不小于 1。</param>
        /// <param name="maxSifts">单个 IMF 内最多迭代的筛次数，必须不小于 1。</param>
        /// <param name="siftTolerance">筛停止阈值，必须为正的有限值；文献常用 0.2 到 0.3。</param>
        /// <returns>
        /// 分解结果。失败时 <c>Success</c> 为 false、<c>Error</c> 给出原因，且
        /// <c>Imfs</c> 为空、<c>Residual</c> 等于输入，因此 Imfs 之和加 Residual
        /// 仍精确等于输入。信号没有足够的极值（常数、单调、长度不足）也视为失败。
        /// </returns>
        [[nodiscard]] static ImfResult Decompose(const Collections::List<Float64>& signal,
                                                 Int32 maxImfs, Int32 maxSifts,
                                                 Float64 siftTolerance)
        {
            ImfResult result;
            const SizeType count = signal.Count();
            if (count < 5)
            {
                result.Residual = signal;
                result.Error = String("EmpiricalModeDecomposition: signal needs at least 5 samples.");
                return result;
            }
            if (!AdaptiveAnalysisDetail::IsFiniteSeries(signal))
            {
                result.Residual = signal;
                result.Error = String("EmpiricalModeDecomposition: signal contains NaN or infinity.");
                return result;
            }
            if (maxImfs < 1 || maxSifts < 1)
            {
                result.Residual = signal;
                result.Error = String("EmpiricalModeDecomposition: maxImfs and maxSifts must be >= 1.");
                return result;
            }
            if (!std::isfinite(siftTolerance) || siftTolerance <= 0.0)
            {
                result.Residual = signal;
                result.Error = String("EmpiricalModeDecomposition: siftTolerance must be positive.");
                return result;
            }

            Collections::List<Float64> residue = signal;
            Collections::List<Int32> maxima;
            Collections::List<Int32> minima;
            Collections::List<Float64> upper;
            Collections::List<Float64> lower;
            Collections::List<Float64> candidate;
            Int32 totalSifts = 0;

            for (Int32 imfIndex = 0; imfIndex < maxImfs; ++imfIndex)
            {
                AdaptiveAnalysisDetail::FindExtrema(residue, maxima, minima);
                if (maxima.Count() < 2 || minima.Count() < 2)
                {
                    break;  // 残余已经是趋势（极值不足），无法再连包络
                }
                Collections::List<Float64> component = residue;
                bool siftFailed = false;
                for (Int32 sift = 0; sift < maxSifts; ++sift)
                {
                    AdaptiveAnalysisDetail::FindExtrema(component, maxima, minima);
                    if (maxima.Count() < 1 || minima.Count() < 1)
                    {
                        siftFailed = true;
                        break;
                    }
                    if (!AdaptiveAnalysisDetail::BuildEnvelope(component, maxima, upper) ||
                        !AdaptiveAnalysisDetail::BuildEnvelope(component, minima, lower))
                    {
                        siftFailed = true;
                        break;
                    }
                    candidate.Resize(count, 0.0);
                    for (SizeType index = 0; index < count; ++index)
                    {
                        candidate[index] = component[index] - 0.5 * (upper[index] + lower[index]);
                    }
                    if (!AdaptiveAnalysisDetail::IsFiniteSeries(candidate))
                    {
                        result.Error =
                            String("EmpiricalModeDecomposition: sift diverged to NaN or infinity.");
                        result.Imfs.Clear();
                        result.Residual = signal;
                        result.TotalSifts = totalSifts;
                        return result;
                    }
                    const Float64 change =
                        AdaptiveAnalysisDetail::SiftChangeMeasure(component, candidate);
                    component = candidate;
                    ++totalSifts;
                    if (change < siftTolerance)
                    {
                        break;
                    }
                }
                if (siftFailed)
                {
                    result.Error = String(
                        "EmpiricalModeDecomposition: envelope undefined (too few extrema in a sift).");
                    result.Imfs.Clear();
                    result.Residual = signal;
                    result.TotalSifts = totalSifts;
                    return result;
                }
                result.Imfs.PushBack(component);
                for (SizeType index = 0; index < count; ++index)
                {
                    residue[index] -= component[index];
                }
            }

            result.Residual = residue;
            result.TotalSifts = totalSifts;
            if (result.Imfs.Count() == 0)
            {
                result.Success = false;
                result.Error = String(
                    "EmpiricalModeDecomposition: fewer than 2 local maxima or 2 local minima; "
                    "no IMF can be sifted.");
                return result;
            }
            result.Success = true;
            return result;
        }

        /// <summary>
        /// 用局部极大值拟合上包络。
        /// </summary>
        /// <param name="signal">输入信号，长度至少 3。</param>
        /// <returns>
        /// 与输入等长的上包络；没有局部极大值（单调或常数信号）时返回空列表。
        /// </returns>
        /// <remarks>
        /// 结点是局部极大值下标，结点之间是自然三次样条（端点二阶导为 0），
        /// 首末结点之外按结点处的样条斜率**线性外推**。只有一个极大值时返回常数。
        /// </remarks>
        [[nodiscard]] static Collections::List<Float64> EnvelopeUpper(
            const Collections::List<Float64>& signal)
        {
            Collections::List<Int32> maxima;
            Collections::List<Int32> minima;
            AdaptiveAnalysisDetail::FindExtrema(signal, maxima, minima);
            Collections::List<Float64> envelope;
            if (!AdaptiveAnalysisDetail::BuildEnvelope(signal, maxima, envelope))
            {
                envelope.Clear();
            }
            return envelope;
        }

        /// <summary>
        /// 用局部极小值拟合下包络。
        /// </summary>
        /// <param name="signal">输入信号，长度至少 3。</param>
        /// <returns>
        /// 与输入等长的下包络；没有局部极小值（单调或常数信号）时返回空列表。
        /// </returns>
        /// <remarks>边界规则与 EnvelopeUpper 完全相同（自然三次样条 + 端点线性外推）。</remarks>
        [[nodiscard]] static Collections::List<Float64> EnvelopeLower(
            const Collections::List<Float64>& signal)
        {
            Collections::List<Int32> maxima;
            Collections::List<Int32> minima;
            AdaptiveAnalysisDetail::FindExtrema(signal, maxima, minima);
            Collections::List<Float64> envelope;
            if (!AdaptiveAnalysisDetail::BuildEnvelope(signal, minima, envelope))
            {
                envelope.Clear();
            }
            return envelope;
        }

        /// <summary>
        /// 统计局部极值（极大加极小）的总个数。
        /// </summary>
        /// <param name="signal">输入信号。</param>
        /// <returns>极值个数；首尾样本不算极值，长度小于 3 时返回 0。</returns>
        [[nodiscard]] static Int32 CountExtrema(const Collections::List<Float64>& signal)
        {
            Collections::List<Int32> maxima;
            Collections::List<Int32> minima;
            AdaptiveAnalysisDetail::FindExtrema(signal, maxima, minima);
            return static_cast<Int32>(maxima.Count() + minima.Count());
        }

        /// <summary>
        /// 统计过零点个数（相邻样本符号变化次数）。
        /// </summary>
        /// <param name="signal">输入信号。</param>
        /// <returns>符号变化次数；零按非负数处理；长度小于 2 时返回 0。</returns>
        /// <remarks>
        /// 与 CountExtrema 一起构成 IMF 的定义判据：合格的 IMF 必须满足
        /// 极值个数与过零数之差不超过 1。
        /// </remarks>
        [[nodiscard]] static Int32 CountZeroCrossings(const Collections::List<Float64>& signal)
        {
            const SizeType count = signal.Count();
            if (count < 2)
            {
                return 0;
            }
            Int32 crossings = 0;
            bool negative = signal[0] < 0.0;
            for (SizeType index = 1; index < count; ++index)
            {
                const bool currentNegative = signal[index] < 0.0;
                if (currentNegative != negative)
                {
                    ++crossings;
                    negative = currentNegative;
                }
            }
            return crossings;
        }
    };

    /// <summary>解析信号分析（Hilbert 变换）的结果。</summary>
    struct HilbertResult final
    {
        /// <summary>瞬时幅度 |z[n]|，与输入等长。</summary>
        Collections::List<Float64> Amplitude;
        /// <summary>解缠后的瞬时相位（弧度），与输入等长，可以超出 [-π, π]。</summary>
        Collections::List<Float64> Phase;
        /// <summary>瞬时频率（Hz），与输入等长；由相位差分得到。</summary>
        Collections::List<Float64> InstantaneousFrequency;
        /// <summary>输入合法且解析信号构造成功时为 true。</summary>
        bool Success = false;
        /// <summary>失败原因；成功时为空字符串。</summary>
        String Error;
    };

    /// <summary>
    /// Hilbert 变换与解析信号。静态门面，无状态。
    /// </summary>
    /// <remarks>
    /// 解析信号按频域定义构造：对实信号做 FFT，保留直流与（偶数长度下的）
    /// Nyquist 频点、把正频率乘 2、把负频率置 0，再做逆 FFT 得到复数序列
    /// <c>z[n] = x[n] + i·H(x)[n]</c>。瞬时频率取相位差分的导数，
    /// 内部样本用中心差分、两端用单边差分，因此两端的取值天然带端点瞬态。
    /// </remarks>
    class HilbertTransform final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        HilbertTransform() = delete;

        /// <summary>
        /// 求解析信号并给出瞬时幅度、瞬时相位与瞬时频率。
        /// </summary>
        /// <param name="signal">实值信号，长度至少 4 且样本必须全部有限。</param>
        /// <param name="sampleRate">采样率（Hz），必须是正的有限值。</param>
        /// <returns>
        /// 分析结果；失败时 <c>Success</c> 为 false、三个序列均为空、<c>Error</c> 给出原因。
        /// </returns>
        /// <remarks>
        /// 相位用 std::remainder 逐点解缠，因此不会在 ±π 处跳变；
        /// 瞬时频率为 <c>(φ[n+1] − φ[n−1])·fs/(4π)</c>（两端改用单边差商）。
        /// </remarks>
        [[nodiscard]] static HilbertResult Analyze(const Collections::List<Float64>& signal,
                                                   Float64 sampleRate)
        {
            HilbertResult result;
            const SizeType count = signal.Count();
            if (count < 4)
            {
                result.Error = String("HilbertTransform: signal needs at least 4 samples.");
                return result;
            }
            if (!std::isfinite(sampleRate) || sampleRate <= 0.0)
            {
                result.Error = String("HilbertTransform: sampleRate must be positive and finite.");
                return result;
            }
            if (!AdaptiveAnalysisDetail::IsFiniteSeries(signal))
            {
                result.Error = String("HilbertTransform: signal contains NaN or infinity.");
                return result;
            }

            Collections::List<Mathematics::ComplexValue<Float64>> spectrum =
                Mathematics::Fourier::FftAny<Float64>(signal.Data(), count);
            // 单边化：k = 0 与偶数长度的 k = n/2 是自镜像边，乘 1；正频率乘 2；
            // 负频率（k 大于 n/2）置 0。奇数长度时只有直流是自镜像边。
            const SizeType half = count / 2;
            for (SizeType bin = 0; bin < count; ++bin)
            {
                Float64 factor = 0.0;
                if (bin == 0)
                {
                    factor = 1.0;
                }
                else if ((count % 2 == 0) && bin == half)
                {
                    factor = 1.0;
                }
                else if (bin < half)
                {
                    factor = 2.0;
                }
                spectrum[bin] = spectrum[bin] * factor;
            }
            const Collections::List<Mathematics::ComplexValue<Float64>> analytic =
                Mathematics::Fourier::InverseAny<Float64>(spectrum.Data(), count);

            result.Amplitude.Resize(count, 0.0);
            result.Phase.Resize(count, 0.0);
            result.InstantaneousFrequency.Resize(count, 0.0);

            Float64 previousRaw = std::atan2(analytic[0].Imaginary, analytic[0].Real);
            result.Phase[0] = previousRaw;
            for (SizeType index = 1; index < count; ++index)
            {
                const Float64 raw = std::atan2(analytic[index].Imaginary, analytic[index].Real);
                const Float64 delta = std::remainder(raw - previousRaw,
                                                     AdaptiveAnalysisDetail::TwoPi);
                result.Phase[index] = result.Phase[index - 1] + delta;
                previousRaw = raw;
            }
            for (SizeType index = 0; index < count; ++index)
            {
                result.Amplitude[index] =
                    std::hypot(analytic[index].Real, analytic[index].Imaginary);
            }

            const Float64 scale = sampleRate / (2.0 * AdaptiveAnalysisDetail::TwoPi);
            for (SizeType index = 0; index < count; ++index)
            {
                Float64 rate = 0.0;
                if (index == 0)
                {
                    rate = result.Phase[1] - result.Phase[0];
                }
                else if (index + 1 == count)
                {
                    rate = result.Phase[count - 1] - result.Phase[count - 2];
                }
                else
                {
                    rate = 0.5 * (result.Phase[index + 1] - result.Phase[index - 1]);
                }
                result.InstantaneousFrequency[index] = rate * scale;
            }
            result.Success = true;
            return result;
        }

        /// <summary>
        /// 只求 Hilbert 变换（解析信号的虚部）。
        /// </summary>
        /// <param name="signal">实值信号，长度至少 2 且样本必须全部有限。</param>
        /// <returns>
        /// 与输入等长的正交分量；输入非法（长度小于 2、含 NaN/inf）时返回空列表。
        /// </returns>
        [[nodiscard]] static Collections::List<Float64> Quadrature(
            const Collections::List<Float64>& signal)
        {
            Collections::List<Float64> result;
            const SizeType count = signal.Count();
            if (count < 2 || !AdaptiveAnalysisDetail::IsFiniteSeries(signal))
            {
                return result;
            }
            Collections::List<Mathematics::ComplexValue<Float64>> spectrum =
                Mathematics::Fourier::FftAny<Float64>(signal.Data(), count);
            const SizeType half = count / 2;
            for (SizeType bin = 0; bin < count; ++bin)
            {
                Float64 factor = 0.0;
                if (bin == 0)
                {
                    factor = 1.0;
                }
                else if ((count % 2 == 0) && bin == half)
                {
                    factor = 1.0;
                }
                else if (bin < half)
                {
                    factor = 2.0;
                }
                spectrum[bin] = spectrum[bin] * factor;
            }
            const Collections::List<Mathematics::ComplexValue<Float64>> analytic =
                Mathematics::Fourier::InverseAny<Float64>(spectrum.Data(), count);
            result.Resize(count, 0.0);
            for (SizeType index = 0; index < count; ++index)
            {
                result[index] = analytic[index].Imaginary;
            }
            return result;
        }
    };

    /// <summary>重分配时频图中的一个点。</summary>
    struct ReassignedPoint final
    {
        /// <summary>重分配后的时间坐标（秒）。</summary>
        Float64 Time = 0.0;
        /// <summary>重分配后的频率坐标（Hz）。</summary>
        Float64 Frequency = 0.0;
        /// <summary>该点对应的加窗 DFT 幅度（未归一化，仅供加权与阈值比较）。</summary>
        Float64 Magnitude = 0.0;
    };

    /// <summary>
    /// 重分配短时傅里叶变换（reassigned spectrogram）。静态门面，无状态。
    /// </summary>
    /// <remarks>
    /// <para>推导（本实现采用的定义，务必与公式对照阅读）。设帧起点为 s、帧内下标为
    /// n = 0..L−1、分析窗为实对称窗 h[n]（本类固定用 Windows::Create 的 Hann，
    /// 即 h[n] = 0.5 − 0.5·cos(2πn/(L−1))，端点 h[0] = h[L−1] = 0），
    /// 单帧的离散短时谱为 S(ω) = Σ_n x[s+n]·h[n]·exp(−iωn)。</para>
    /// <para>对单频分量 x[n] = A·exp(i(θ + ω0·n)) 有 S(ω) = A·exp(iθ)·Ĥ(ω − ω0)，
    /// 其中 Ĥ(ν) = Σ_n h[n]·exp(−iνn)。于是：</para>
    /// <para>（一）**时间加权谱** S_T(ω) = Σ_n n·h[n]·x[n]·exp(−iωn)。
    /// 因为 Σ_n n·h[n]·exp(−iνn) = i·dĤ/dν，且 h 关于 c = (L−1)/2 对称，
    /// 可推出 S_T(ω)/S(ω) = c + i·Ĥ′(ν)/Ĥ(ν)。Ĥ 为实偶函数、
    /// Ĥ′ 为实奇函数，故虚部为纯虚、实部恰为窗中心 c。
    /// 因此 <c>t̂ = s + Re{S_T(ω)/S(ω)}</c> 给出该分量在本帧内的
    /// 时间重心（以样本为单位）。</para>
    /// <para>（二）**窗导数谱** S_D(ω) = Σ_n h′[n]·x[n]·exp(−iωn)，h′ = dh/dn。
    /// 分部积分给出 ∫h′(t)·exp(−iνt)dt = iν·Ĥ(ν)，离散求和同形，
    /// 故 S_D(ω)/S(ω) = i·(ω − ω0)，即 Im{S_D/S} = ω − ω0。
    /// 因此 <c>f̂ = (k − Im{S_D(ω_k)/S(ω_k)}·L/(2π))·fs/L</c>（单位 Hz）。</para>
    /// <para>说明：教科书上常见的写法是 <c>t̂ = t − Re{STFT_{T_h}/STFT_h}</c>，
    /// 那是**全局时间约定** S(t,ω) = ∫x(τ)h(τ−t)exp(−iωτ)dτ 下的形式；本实现用的是
    /// 逐帧局部约定（复指数以帧起点计），两者相差一个 exp(iωt) 相位因子，
    /// 时间项的符号因此相反。上面两段是本实现在局部约定下的完整推导。</para>
    /// <para>Hann 窗取**对称**版本（分母 L−1）而不是周期版本，正是为了让
    /// h′ 在两端也为 0，分部积分的边界项才真正消失；周期 Hann 在 n = L−1 处
    /// 不为零，会留下一个随频率线性增长的边界误差。</para>
    /// </remarks>
    class ReassignedSpectrogram final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        ReassignedSpectrogram() = delete;

        /// <summary>相对幅度阈值：低于该帧最大幅度的频点不参与重分配。</summary>
        static constexpr Float64 DefaultRelativeThreshold = 1e-3;

        /// <summary>
        /// 计算信号的重分配时频表示。
        /// </summary>
        /// <param name="signal">实值信号，长度不小于 windowSize 且样本全部有限。</param>
        /// <param name="windowSize">帧长度（样本数），必须不小于 4。</param>
        /// <param name="hopSize">帧移（样本数），必须不小于 1。</param>
        /// <param name="sampleRate">采样率（Hz），必须是正的有限值。</param>
        /// <returns>
        /// 重分配点列表，按帧、帧内按频点升序排列。参数非法或信号过短时返回空列表。
        /// </returns>
        /// <remarks>
        /// 每一帧对 k = 0..windowSize/2 的所有频点求 t̂ 与 f̂；幅度低于
        /// <c>DefaultRelativeThreshold</c> 乘该帧最大幅度的频点被丢弃（否则弱频点的
        /// 相位噪声会把点散布到整张时频平面上）。f̂ 可能落在 [0, Nyquist] 之外，
        /// 这里**不做截断**，如实报出，便于调用方按自己的口径过滤。
        /// </remarks>
        [[nodiscard]] static Collections::List<ReassignedPoint> Compute(
            const Collections::List<Float64>& signal, Int32 windowSize, Int32 hopSize,
            Float64 sampleRate)
        {
            Collections::List<ReassignedPoint> points;
            const SizeType count = signal.Count();
            if (windowSize < 4 || hopSize < 1 || count < static_cast<SizeType>(windowSize))
            {
                return points;
            }
            if (!std::isfinite(sampleRate) || sampleRate <= 0.0)
            {
                return points;
            }
            if (!AdaptiveAnalysisDetail::IsFiniteSeries(signal))
            {
                return points;
            }

            const SizeType frameLength = static_cast<SizeType>(windowSize);
            const SizeType hop = static_cast<SizeType>(hopSize);
            const Collections::List<Float64> shape =
                Windows::Create(WindowType::Hann, frameLength);

            // Hann 的解析导数；对称窗（分母 L−1）保证两端取值同为 0。
            const Float64 omega = AdaptiveAnalysisDetail::TwoPi / static_cast<Float64>(frameLength - 1);
            Collections::List<Float64> timeWeight;
            Collections::List<Float64> slope;
            timeWeight.Resize(frameLength, 0.0);
            slope.Resize(frameLength, 0.0);
            for (SizeType index = 0; index < frameLength; ++index)
            {
                const Float64 position = static_cast<Float64>(index);
                timeWeight[index] = position * shape[index];
                slope[index] = 0.5 * omega * std::sin(omega * position) * static_cast<Float64>(frameLength - 1) /
                               static_cast<Float64>(frameLength - 1);
            }

            const SizeType binCount = frameLength / 2 + 1;
            const Float64 binToHertz = sampleRate / static_cast<Float64>(frameLength);
            // 相位差分到频率的换算因子：Im{S_D/S} 的单位是「弧度/样本」。
            const Float64 phaseToBins = static_cast<Float64>(frameLength) /
                                        AdaptiveAnalysisDetail::TwoPi;

            Collections::List<Mathematics::ComplexValue<Float64>> plain;
            Collections::List<Mathematics::ComplexValue<Float64>> weighted;
            Collections::List<Mathematics::ComplexValue<Float64>> derivative;
            Collections::List<Float64> buffer;
            buffer.Resize(frameLength, 0.0);
            plain.Resize(frameLength, Mathematics::ComplexValue<Float64>(0.0, 0.0));
            weighted.Resize(frameLength, Mathematics::ComplexValue<Float64>(0.0, 0.0));
            derivative.Resize(frameLength, Mathematics::ComplexValue<Float64>(0.0, 0.0));

            for (SizeType start = 0; start + frameLength <= count; start += hop)
            {
                for (SizeType index = 0; index < frameLength; ++index)
                {
                    buffer[index] = signal[start + index];
                }
                for (SizeType index = 0; index < frameLength; ++index)
                {
                    const Float64 sample = buffer[index];
                    plain[index] = Mathematics::ComplexValue<Float64>(sample * shape[index], 0.0);
                    weighted[index] =
                        Mathematics::ComplexValue<Float64>(sample * timeWeight[index], 0.0);
                    derivative[index] =
                        Mathematics::ComplexValue<Float64>(sample * slope[index], 0.0);
                }
                const Collections::List<Mathematics::ComplexValue<Float64>> plainSpectrum =
                    Mathematics::Fourier::FftAny<Float64>(plain.Data(), frameLength);
                const Collections::List<Mathematics::ComplexValue<Float64>> weightedSpectrum =
                    Mathematics::Fourier::FftAny<Float64>(weighted.Data(), frameLength);
                const Collections::List<Mathematics::ComplexValue<Float64>> derivativeSpectrum =
                    Mathematics::Fourier::FftAny<Float64>(derivative.Data(), frameLength);

                Float64 peak = 0.0;
                for (SizeType bin = 0; bin < binCount; ++bin)
                {
                    peak = std::fmax(peak, plainSpectrum[bin].Magnitude());
                }
                const Float64 floor = peak * DefaultRelativeThreshold;
                if (!(peak > 0.0))
                {
                    continue;
                }
                for (SizeType bin = 0; bin < binCount; ++bin)
                {
                    const Mathematics::ComplexValue<Float64>& value = plainSpectrum[bin];
                    const Float64 magnitude = value.Magnitude();
                    if (magnitude <= floor)
                    {
                        continue;
                    }
                    const Float64 denominator = magnitude * magnitude;
                    // Re{S_T·conj(S)} / |S|²
                    const Float64 realPart =
                        (weightedSpectrum[bin].Real * value.Real +
                         weightedSpectrum[bin].Imaginary * value.Imaginary) /
                        denominator;
                    // Im{S_D·conj(S)} / |S|²  =  ω − ω0（弧度/样本）
                    const Float64 imaginaryPart =
                        (derivativeSpectrum[bin].Imaginary * value.Real -
                         derivativeSpectrum[bin].Real * value.Imaginary) /
                        denominator;
                    ReassignedPoint point;
                    point.Time = (static_cast<Float64>(start) + realPart) / sampleRate;
                    point.Frequency =
                        (static_cast<Float64>(bin) - imaginaryPart * phaseToBins) * binToHertz;
                    point.Magnitude = magnitude;
                    points.PushBack(point);
                }
            }
            return points;
        }
    };

    /// <summary>
    /// Savitzky-Golay 平滑与求导。静态门面，无状态。
    /// </summary>
    /// <remarks>
    /// <para>窗口长度固定为 <c>2·halfWidth + 1</c>（永远是奇数，可逆性最好），
    /// 中心样本位于窗口正中。系数由「对窗口内样本做 degree 阶最小二乘多项式拟合、
    /// 在中心求值（或求导后求值）」得到的线性泛函确定：法方程
    /// <c>G u = m!·e_m</c>，其中 <c>G[i][j] = Σ_n v_n^(i+j)</c>、
    /// <c>v_n = (n − halfWidth)/halfWidth</c> 为归一化自变量，
    /// 最终 FIR 系数为 <c>a_n = halfWidth^(−m)·Σ_i u_i·v_n^i</c>。
    /// 归一化使 Gram 矩阵的条件数只随阶数增长、不随窗宽增长。</para>
    /// <para>法方程**只解一次**，之后就是一次 FIR 卷积，绝不逐样本重做拟合。</para>
    /// <para>边界：内部区间 [halfWidth, N−1−halfWidth] 用卷积；两端各 halfWidth 个
    /// 样本改用「对边缘 2·halfWidth+1 个样本做同阶最小二乘拟合，再对拟合多项式
    /// 求 m 阶导并求值」的规则，与 scipy.signal.savgol_filter 的默认
    /// mode='interp' 逐点同义。</para>
    /// <para>不支持的输入：窗口长度大于信号长度（返回空列表）；
    /// polynomialOrder 大于等于窗口长度（返回空列表）；
    /// derivativeOrder 大于 polynomialOrder（返回空列表，scipy 在该情形返回全零窗）。
    /// 使用者应保证 polynomialOrder 不大于 8 且 halfWidth 不大于 50，
    /// 再大时法方程的条件数会让系数失去意义。</para>
    /// </remarks>
    class SavitzkyGolay final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        SavitzkyGolay() = delete;

        /// <summary>
        /// 计算窗口长度 2·halfWidth+1 的 Savitzky-Golay FIR 系数。
        /// </summary>
        /// <param name="halfWidth">半窗宽（样本数），必须不小于 0。</param>
        /// <param name="polynomialOrder">拟合多项式的阶数，必须小于窗口长度。</param>
        /// <param name="derivativeOrder">求导阶数，必须不小于 0 且不大于 polynomialOrder。</param>
        /// <param name="coefficients">
        /// 输出：长度为 2·halfWidth+1 的系数，按「点积序」排列，
        /// 即 <c>coefficients[j]</c> 乘的是窗口内第 j 个样本（最左端）。
        /// 与 scipy.signal.savgol_coeffs(..., use='dot') 的顺序相同。
        /// 失败时被清空。
        /// </param>
        /// <returns>参数合法且法方程非奇异时返回 true。</returns>
        [[nodiscard]] static bool TryGetCoefficients(Int32 halfWidth, Int32 polynomialOrder,
                                                     Int32 derivativeOrder,
                                                     Collections::List<Float64>& coefficients)
        {
            coefficients.Clear();
            if (halfWidth < 0 || polynomialOrder < 0 || derivativeOrder < 0)
            {
                return false;
            }
            const SizeType windowLength = static_cast<SizeType>(2 * halfWidth + 1);
            if (static_cast<SizeType>(polynomialOrder) >= windowLength)
            {
                return false;
            }
            if (derivativeOrder > polynomialOrder)
            {
                return false;
            }
            const SizeType order = static_cast<SizeType>(polynomialOrder) + 1;

            // 归一化自变量 v_n = (n − halfWidth)/halfWidth ∈ [−1, 1]；
            // halfWidth 为 0 时窗长只有 1，v_0 取 0，退化成「取样本本身」。
            Collections::List<Float64> abscissae;
            abscissae.Resize(windowLength, 0.0);
            const Float64 scale = static_cast<Float64>(halfWidth);
            for (SizeType index = 0; index < windowLength; ++index)
            {
                abscissae[index] = (scale > 0.0)
                                       ? (static_cast<Float64>(index) - scale) / scale
                                       : 0.0;
            }
            Collections::List<Float64> gram;
            if (!AdaptiveAnalysisDetail::BuildGramMatrix(abscissae, order, gram))
            {
                return false;
            }
            // 右端向量 = m!·e_m：对归一化多项式 P(v) 而言，P 的 m 阶导在 v=0 处
            // 等于 m!·c_m，而 u = G⁻¹(m!·e_m) 正是把「取 m 阶导」写成对样本的线性泛函。
            Collections::List<Float64> right;
            right.Resize(order, 0.0);
            Float64 factorial = 1.0;
            for (Int32 step = 2; step <= derivativeOrder; ++step)
            {
                factorial *= static_cast<Float64>(step);
            }
            right[static_cast<SizeType>(derivativeOrder)] = factorial;
            if (!AdaptiveAnalysisDetail::SolveLinearSystem(gram, order, right))
            {
                return false;
            }

            Collections::List<Float64> result;
            result.Resize(windowLength, 0.0);
            Float64 normalizer = 1.0;
            for (Int32 step = 0; step < derivativeOrder; ++step)
            {
                normalizer /= scale;  // 由 v 单位换算回样本单位：d/dt = (1/halfWidth)·d/dv
            }
            for (SizeType index = 0; index < windowLength; ++index)
            {
                Float64 value = 0.0;
                Float64 power = 1.0;
                for (SizeType term = 0; term < order; ++term)
                {
                    value += right[term] * power;
                    power *= abscissae[index];
                }
                result[index] = value * normalizer;
            }
            coefficients = result;
            return true;
        }

        /// <summary>
        /// 对信号做 Savitzky-Golay 平滑（零阶导）。
        /// </summary>
        /// <param name="signal">输入信号，长度必须不小于 2·halfWidth+1。</param>
        /// <param name="halfWidth">半窗宽，必须不小于 0。</param>
        /// <param name="polynomialOrder">拟合多项式阶数，必须小于窗口长度。</param>
        /// <returns>与输入等长的平滑结果；参数非法或信号过短时返回空列表。</returns>
        /// <remarks>等价于 Derivative(signal, halfWidth, polynomialOrder, 0)。</remarks>
        [[nodiscard]] static Collections::List<Float64> Smooth(
            const Collections::List<Float64>& signal, Int32 halfWidth, Int32 polynomialOrder)
        {
            return Derivative(signal, halfWidth, polynomialOrder, 0);
        }

        /// <summary>
        /// 对信号做 Savitzky-Golay 求导滤波。
        /// </summary>
        /// <param name="signal">输入信号，长度必须不小于 2·halfWidth+1。</param>
        /// <param name="halfWidth">半窗宽，必须不小于 0。</param>
        /// <param name="polynomialOrder">拟合多项式阶数，必须小于窗口长度。</param>
        /// <param name="derivativeOrder">求导阶数，必须不小于 0 且不大于 polynomialOrder。</param>
        /// <returns>
        /// 与输入等长的结果，单位是「信号单位 / 样本^derivativeOrder」；
        /// 参数非法或信号过短时返回空列表。
        /// </returns>
        [[nodiscard]] static Collections::List<Float64> Derivative(
            const Collections::List<Float64>& signal, Int32 halfWidth, Int32 polynomialOrder,
            Int32 derivativeOrder)
        {
            Collections::List<Float64> result;
            const SizeType count = signal.Count();
            if (!AdaptiveAnalysisDetail::IsFiniteSeries(signal))
            {
                return result;
            }
            Collections::List<Float64> coefficients;
            if (!TryGetCoefficients(halfWidth, polynomialOrder, derivativeOrder, coefficients))
            {
                return result;
            }
            const SizeType windowLength = coefficients.Count();
            if (count < windowLength)
            {
                return result;
            }
            const SizeType radius = static_cast<SizeType>(halfWidth);
            result.Resize(count, 0.0);

            // 内部：纯 FIR 卷积，系数只算一次。
            for (SizeType index = radius; index + radius < count; ++index)
            {
                Float64 sum = 0.0;
                for (SizeType tap = 0; tap < windowLength; ++tap)
                {
                    sum += coefficients[tap] * signal[index - radius + tap];
                }
                result[index] = sum;
            }

            // 两端：对边缘 windowLength 个样本做同阶最小二乘拟合，再求 m 阶导求值。
            const Collections::List<Float64> leftEdge = FitEdgeDerivative(
                signal, 0, windowLength, polynomialOrder, derivativeOrder);
            const Collections::List<Float64> rightEdge = FitEdgeDerivative(
                signal, count - windowLength, windowLength, polynomialOrder, derivativeOrder);
            if (leftEdge.Count() == windowLength && rightEdge.Count() == windowLength)
            {
                for (SizeType index = 0; index < radius; ++index)
                {
                    result[index] = leftEdge[index];
                }
                for (SizeType index = 0; index < radius; ++index)
                {
                    result[count - radius + index] = rightEdge[windowLength - radius + index];
                }
            }
            else
            {
                // 拟合退化时用最靠近的样本值兜底，绝不留未初始化单元。
                for (SizeType index = 0; index < radius; ++index)
                {
                    result[index] = result[radius];
                }
                for (SizeType index = 0; index < radius; ++index)
                {
                    result[count - radius + index] = result[count - radius - 1];
                }
            }
            return result;
        }

    private:
        /// <summary>
        /// 对 [start, start+blockLength) 这一块做 degree 阶最小二乘拟合，
        /// 返回其 derivativeOrder 阶导数在块内每个位置上的值。
        /// </summary>
        /// <param name="signal">完整信号。</param>
        /// <param name="start">块的起始下标。</param>
        /// <param name="blockLength">块长度，等于窗口长度。</param>
        /// <param name="degree">多项式阶数。</param>
        /// <param name="derivativeOrder">求导阶数，不大于 degree。</param>
        /// <returns>
        /// 长度为 blockLength 的导数序列；法方程奇异时返回空列表。
        /// </returns>
        [[nodiscard]] static Collections::List<Float64> FitEdgeDerivative(
            const Collections::List<Float64>& signal, SizeType start, SizeType blockLength,
            Int32 degree, Int32 derivativeOrder)
        {
            Collections::List<Float64> values;
            const SizeType order = static_cast<SizeType>(degree) + 1;
            if (blockLength == 0 || signal.Count() < start + blockLength)
            {
                return values;
            }
            // 自变量缩放到 [−1, 1]：u = 0..blockLength−1 映射到 v = 2u/(L−1) − 1。
            Collections::List<Float64> abscissae;
            abscissae.Resize(blockLength, 0.0);
            const Float64 span = static_cast<Float64>(blockLength - 1);
            for (SizeType index = 0; index < blockLength; ++index)
            {
                abscissae[index] = (span > 0.0)
                                       ? (2.0 * static_cast<Float64>(index) / span) - 1.0
                                       : 0.0;
            }
            Collections::List<Float64> gram;
            if (!AdaptiveAnalysisDetail::BuildGramMatrix(abscissae, order, gram))
            {
                return values;
            }
            Collections::List<Float64> right;
            right.Resize(order, 0.0);
            for (SizeType row = 0; row < order; ++row)
            {
                Float64 sum = 0.0;
                for (SizeType index = 0; index < blockLength; ++index)
                {
                    Float64 power = 1.0;
                    for (SizeType step = 0; step < row; ++step)
                    {
                        power *= abscissae[index];
                    }
                    sum += power * signal[start + index];
                }
                right[row] = sum;
            }
            if (!AdaptiveAnalysisDetail::SolveLinearSystem(gram, order, right))
            {
                return values;
            }
            // 由 v 换回 u：u = (L−1)/2·(v+1) ⇒ d/du = 2/(L−1)·d/dv。
            Float64 chain = 1.0;
            for (Int32 step = 0; step < derivativeOrder; ++step)
            {
                chain *= (span > 0.0) ? 2.0 / span : 0.0;
            }
            // 归一化后残余的浮点误差里，多项式本身的 m 阶导系数为 k!/(k−m)!。
            Collections::List<Float64> factorials;
            factorials.Resize(order, 0.0);
            factorials[0] = 1.0;
            for (SizeType index = 1; index < order; ++index)
            {
                factorials[index] = factorials[index - 1] * static_cast<Float64>(index);
            }
            values.Resize(blockLength, 0.0);
            for (SizeType index = 0; index < blockLength; ++index)
            {
                Float64 sum = 0.0;
                for (SizeType term = static_cast<SizeType>(derivativeOrder); term < order; ++term)
                {
                    const Float64 ratio = factorials[term] / factorials[term - static_cast<SizeType>(derivativeOrder)];
                    Float64 power = 1.0;
                    for (SizeType step = 0; step + static_cast<SizeType>(derivativeOrder) < term; ++step)
                    {
                        power *= abscissae[index];
                    }
                    sum += right[term] * ratio * power;
                }
                values[index] = sum * chain;
            }
            return values;
        }
    };

    /// <summary>
    /// 非平稳信号的自适应分析门面：主瞬时频率估计与移动中位数去趋势。
    /// </summary>
    /// <remarks>
    /// 这里只放跨模块的组合逻辑：先做 Hilbert 分析，再按瞬时幅度平方加权统计
    /// 瞬时频率的众数；以及用移动中位数估计慢变趋势。单点算法请直接用
    /// HilbertTransform / EmpiricalModeDecomposition / SavitzkyGolay。
    /// </remarks>
    class AdaptiveAnalysis final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        AdaptiveAnalysis() = delete;

        /// <summary>主瞬时频率直方图的默认分层数。</summary>
        static constexpr Int32 DefaultFrequencyBins = 256;

        /// <summary>
        /// 求信号的主导瞬时频率及其幅度。
        /// </summary>
        /// <param name="signal">实值信号，长度至少 4 且样本必须全部有限。</param>
        /// <param name="sampleRate">采样率（Hz），必须是正的有限值。</param>
        /// <param name="frequency">输出：主导瞬时频率（Hz）。</param>
        /// <param name="amplitude">输出：主导频带内的平均瞬时幅度。</param>
        /// <returns>分析成功时为 true；失败时两个输出都被置 0。</returns>
        /// <remarks>
        /// 算法：对信号做 HilbertTransform::Analyze，把瞬时频率按
        /// [0, Nyquist] 均分成 DefaultFrequencyBins 个格子，每格累加
        /// |幅度|² 作为权重；取权重最大的格子，再把该格子及其左右各一格内的
        /// 所有样本按 |幅度|² 加权平均，得到亚格精度的频率与平均幅度。
        /// 对单音信号它等于该音频率；对双音信号它给出能量较大的那个。
        /// </remarks>
        [[nodiscard]] static bool TryGetDominant(const Collections::List<Float64>& signal,
                                                 Float64 sampleRate, Float64& frequency,
                                                 Float64& amplitude)
        {
            frequency = 0.0;
            amplitude = 0.0;
            const HilbertResult analysis = HilbertTransform::Analyze(signal, sampleRate);
            if (!analysis.Success)
            {
                return false;
            }
            const SizeType count = analysis.InstantaneousFrequency.Count();
            if (count == 0)
            {
                return false;
            }
            const Int32 binCount = DefaultFrequencyBins;
            const Float64 nyquist = 0.5 * sampleRate;
            if (!(nyquist > 0.0))
            {
                return false;
            }
            Collections::List<Float64> weights;
            weights.Resize(static_cast<SizeType>(binCount), 0.0);
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = analysis.InstantaneousFrequency[index];
                if (!std::isfinite(value))
                {
                    continue;
                }
                const Float64 normalized = value / nyquist;
                if (normalized < 0.0 || normalized >= 1.0)
                {
                    continue;
                }
                SizeType bin = static_cast<SizeType>(normalized * static_cast<Float64>(binCount));
                if (bin >= static_cast<SizeType>(binCount))
                {
                    bin = static_cast<SizeType>(binCount) - 1;
                }
                const Float64 gain = analysis.Amplitude[index];
                weights[bin] += gain * gain;
            }
            SizeType best = 0;
            for (SizeType bin = 1; bin < static_cast<SizeType>(binCount); ++bin)
            {
                if (weights[bin] > weights[best])
                {
                    best = bin;
                }
            }
            if (!(weights[best] > 0.0))
            {
                return false;
            }
            const Float64 cellWidth = nyquist / static_cast<Float64>(binCount);
            const SizeType lowBin = (best > 0) ? best - 1 : 0;
            const SizeType highBin = (best + 1 < static_cast<SizeType>(binCount))
                                         ? best + 1
                                         : static_cast<SizeType>(binCount) - 1;
            const Float64 lowEdge = static_cast<Float64>(lowBin) * cellWidth;
            const Float64 highEdge = static_cast<Float64>(highBin + 1) * cellWidth;
            Float64 weightedFrequency = 0.0;
            Float64 weightedAmplitude = 0.0;
            Float64 totalWeight = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = analysis.InstantaneousFrequency[index];
                if (!(value >= lowEdge) || !(value < highEdge))
                {
                    continue;
                }
                const Float64 gain = analysis.Amplitude[index];
                const Float64 weight = gain * gain;
                weightedFrequency += weight * value;
                weightedAmplitude += weight * gain;
                totalWeight += weight;
            }
            if (!(totalWeight > 0.0))
            {
                frequency = static_cast<Float64>(best) * cellWidth;
                amplitude = std::sqrt(weights[best]);
                return true;
            }
            frequency = weightedFrequency / totalWeight;
            amplitude = weightedAmplitude / totalWeight;
            return true;
        }

        /// <summary>
        /// 用移动中位数估计信号的慢变趋势。
        /// </summary>
        /// <param name="signal">输入信号。</param>
        /// <param name="window">窗口长度（样本数）；偶数会被向上取成奇数，小于 1 视为 1。</param>
        /// <returns>
        /// 与输入等长的趋势序列；空输入返回空列表。调用方用输入减去它即完成去趋势。
        /// </returns>
        /// <remarks>
        /// 每个位置取 [i − r, i + r]（r = window/2）在数组边界处截断后的中位数；
        /// 截断后元素个数为偶数时取中间两个的平均值。中位数对尖峰不敏感，
        /// 因此比移动平均更不易把脉冲拖进趋势里。复杂度 O(N·window·log window)。
        /// </remarks>
        [[nodiscard]] static Collections::List<Float64> Trend(const Collections::List<Float64>& signal,
                                                              Int32 window)
        {
            Collections::List<Float64> trend;
            const SizeType count = signal.Count();
            if (count == 0)
            {
                return trend;
            }
            Int32 width = window;
            if (width < 1)
            {
                width = 1;
            }
            if (width % 2 == 0)
            {
                ++width;  // 强制奇数，窗口才关于中心对称
            }
            const SizeType radius = static_cast<SizeType>(width) / 2;
            trend.Resize(count, 0.0);
            Collections::List<Float64> windowValues;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType first = (index > radius) ? index - radius : 0;
                const SizeType last = (index + radius < count) ? index + radius : count - 1;
                windowValues.Clear();
                for (SizeType probe = first; probe <= last; ++probe)
                {
                    windowValues.PushBack(signal[probe]);
                }
                windowValues.Sort([](const Float64& left, const Float64& right)
                {
                    return left < right;
                });
                const SizeType size = windowValues.Count();
                if (size == 0)
                {
                    trend[index] = 0.0;
                }
                else if (size % 2 == 1)
                {
                    trend[index] = windowValues[size / 2];
                }
                else
                {
                    trend[index] = 0.5 * (windowValues[size / 2 - 1] + windowValues[size / 2]);
                }
            }
            return trend;
        }
    };
}  // namespace ASL::SignalProcessing
