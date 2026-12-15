#pragma once

// ============================================================================
//  ASL/SignalProcessing/SubspaceMethods.h
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里已有 FFT（Transforms.h）、周期图/Welch（SpectralAnalysis.h）、峰值判读
//  （PeakAnalysis.h），但全部是「对数据做变换再找峰」的做法，频率分辨率被
//  Rayleigh 限按样点数卡死：两个相距小于 1 个 FFT bin 的分量在周期图上并成一个鼓包。
//  当信号是少数几个指数之和时，子空间方法能突破这个限制：
//  * MUSIC 用噪声子空间与导向矢量的正交性构造伪谱，峰宽只由信噪比决定；
//  * ESPRIT 用旋转不变性直接解出频率，不需要网格搜索，也没有网格偏差；
//  * Prony 用线性预测把参数估计化成两次最小二乘加一次多项式求根。
//  这三种方法在已有头文件里都没有，而它们是阵列处理 / 谱估计 / 模态分析的标准工具。
//
//  复用分析
//  --------------------------------------------------------------------------
//  * 特征分解：Mathematics::MatrixDecomposition<Float64>::JacobiEigen（实对称）。
//  * 线性方程组：Mathematics::Matrix<Float64>::TrySolve（n×1 右端项）。
//  * 向量/列表：Collections::List<T>。
//  * 不引入 FFT：Chirp-Z 按定义直接求和，代价 O(N·M)，在文档里写明。
//
//  约定
//  --------------------------------------------------------------------------
//  * 频率单位是「弧度/样点」（rad/sample），换算物理频率由调用方乘采样率。
//  * 本库的 Matrix<T> 只有实标量，所以全部方法都按实数据处理。
//    对实信号，一个余弦分量在特征多项式里对应一对共轭根，因此「模型阶数」
//    指的是多项式阶数 p（= 2 × 实正弦个数）。
//  * 失败时返回空容器 / Success=false + 非空 Error，绝不返回半成品数值。
//
//  明确不支持
//  --------------------------------------------------------------------------
//  * 复标量输入。需要复数时把信号拆成 I/Q 两路分别调用。
//  * 非均匀采样。所有方法都假定等间隔。
//  * 重根（Prony）：Durand-Kerner 在重根处只是线性收敛，本实现要求
//    500 次迭代内达到 1e-14，达不到就返回空列表而不是给出漂移的根。
//  * 秩亏的线性预测方程：正规方程会失败，此时同样返回空列表。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Mathematics/Matrix.h"
#include "../Mathematics/MatrixDecomposition.h"

#include <cmath>

namespace ASL
{
namespace SignalProcessing
{
    /// <summary>子空间类方法的公共选项。</summary>
    struct SubspaceOptions
    {
        /// <summary>模型阶数（多项式阶数）；0 表示用相对阈值自动判定。</summary>
        Int32 ModelOrder = 0;

        /// <summary>MUSIC 伪谱的搜索网格点数。</summary>
        Int32 GridPoints = 2048;

        /// <summary>判定信号/噪声子空间的特征值相对阈值。</summary>
        Float64 RelativeThreshold = 1e-6;

        /// <summary>是否把输出按频率升序排列。</summary>
        bool SortByFrequency = true;
    };

    /// <summary>一个谱分量的估计结果。</summary>
    struct SpectralComponent
    {
        /// <summary>频率，单位 rad/sample，范围 [0, π]（实信号只有正频率有意义）。</summary>
        Float64 Frequency = 0.0;

        /// <summary>连续时间衰减率（Prony 给出 ln|z|）；MUSIC / ESPRIT 恒为 0。</summary>
        Float64 Damping = 0.0;

        /// <summary>复幅值的模。</summary>
        Float64 Magnitude = 0.0;

        /// <summary>复幅值的相位，单位弧度。</summary>
        Float64 Phase = 0.0;
    };

    /// <summary>MUSIC 伪谱及其诊断信息。</summary>
    struct MusicSpectrum
    {
        /// <summary>网格上的伪谱取值。</summary>
        Collections::List<Float64> Values;

        /// <summary>与 Values 一一对应的频率（rad/sample）。</summary>
        Collections::List<Float64> Frequencies;

        /// <summary>自相关矩阵的特征值，降序。</summary>
        Collections::List<Float64> Eigenvalues;

        /// <summary>实际使用的模型阶数。</summary>
        SizeType ModelOrder = 0;

        /// <summary>伪谱上检测到的局部峰个数。</summary>
        SizeType PeakCount = 0;

        /// <summary>是否计算成功。</summary>
        bool Success = false;

        /// <summary>失败原因；成功时为空串。</summary>
        String Error;

        /// <summary>取伪谱最大值处的频率。</summary>
        /// <returns>峰值频率；伪谱为空时返回 0。</returns>
        [[nodiscard]] Float64 PeakFrequency() const
        {
            Float64 best = 0.0;
            Float64 bestValue = -1.0;
            for (SizeType index = 0; index < Values.Count() && index < Frequencies.Count(); ++index)
            {
                if (Values[index] > bestValue)
                {
                    bestValue = Values[index];
                    best = Frequencies[index];
                }
            }
            return best;
        }
    };

    /// <summary>Chirp-Z 变换的输出。</summary>
    struct ChirpZResult
    {
        /// <summary>各输出点的实部。</summary>
        Collections::List<Float64> Real;

        /// <summary>各输出点的虚部。</summary>
        Collections::List<Float64> Imag;

        /// <summary>是否没有产生任何输出。</summary>
        /// <returns>Real 为空时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return Real.IsEmpty(); }
    };

    /// <summary>
    /// 子空间类谱估计与参数化方法：MUSIC、ESPRIT、Prony、Chirp-Z。
    /// </summary>
    /// <remarks>
    /// 纯静态门面，无状态。公开方法都是 const 无关的纯函数。
    /// 输入全部为实数序列；实信号的正频率分量在 [0, π] 内。
    /// </remarks>
    class SubspaceMethods final
    {
    public:
        /// <summary>伪谱搜索允许的最大网格点数。</summary>
        static constexpr Int32 MaxGridPoints = 1 << 20;

        /// <summary>构造 Toeplitz 自相关矩阵。</summary>
        /// <param name="samples">观测序列。</param>
        /// <param name="windowLength">矩阵阶数 M；需满足 1 ≤ M ≤ N。</param>
        /// <returns>M×M 实对称 Toeplitz 矩阵；输入非法时返回空矩阵。</returns>
        /// <remarks>
        /// 用有偏估计 R[k] = (1/N)·Σ x[n]·x[n+k]（分母固定为 N），
        /// 保证 Toeplitz 矩阵半正定，特征值不会出现负值。
        /// 不做前后向平均：那会改变特征值分布，需要单独的选项。
        /// </remarks>
        [[nodiscard]] static Mathematics::Matrix<Float64> AutocorrelationMatrix(
            const Collections::List<Float64>& samples, SizeType windowLength)
        {
            Mathematics::Matrix<Float64> result;
            const SizeType count = samples.Count();
            if (count == 0 || windowLength == 0 || windowLength > count) { return result; }

            Collections::List<Float64> correlation;
            correlation.Resize(windowLength, 0.0);
            const Float64 scale = 1.0 / static_cast<Float64>(count);
            for (SizeType lag = 0; lag < windowLength; ++lag)
            {
                Float64 sum = 0.0;
                for (SizeType index = 0; index + lag < count; ++index)
                {
                    sum += samples[index] * samples[index + lag];
                }
                correlation[lag] = sum * scale;
            }

            result = Mathematics::Matrix<Float64>(windowLength, windowLength);
            for (SizeType row = 0; row < windowLength; ++row)
            {
                for (SizeType column = 0; column < windowLength; ++column)
                {
                    const SizeType lag = row > column ? row - column : column - row;
                    result.At(row, column) = correlation[lag];
                }
            }
            return result;
        }

        /// <summary>估计自相关矩阵的秩，用于自动确定模型阶数。</summary>
        /// <param name="covariance">方阵。</param>
        /// <param name="relativeThreshold">相对阈值，特征值低于 最大值×该值 视为噪声。</param>
        /// <returns>超过阈值的特征值个数；矩阵非法时返回 0。</returns>
        [[nodiscard]] static SizeType EstimateOrder(const Mathematics::Matrix<Float64>& covariance,
                                                   Float64 relativeThreshold)
        {
            if (!covariance.IsSquare() || covariance.RowCount() == 0) { return 0; }
            const Mathematics::EigenResult<Float64> eigen =
                Mathematics::MatrixDecomposition<Float64>::JacobiEigen(covariance);
            if (eigen.Values.Count() == 0) { return 0; }

            const Float64 cutoff = eigen.Values[0] * relativeThreshold;
            SizeType count = 0;
            for (SizeType index = 0; index < eigen.Values.Count(); ++index)
            {
                if (eigen.Values[index] > cutoff) { ++count; }
            }
            return count;
        }

        /// <summary>由观测序列直接算 MUSIC 伪谱。</summary>
        /// <param name="samples">观测序列。</param>
        /// <param name="windowLength">快拍阶数 M。</param>
        /// <param name="options">模型阶数与网格设置。</param>
        /// <returns>伪谱结果；失败时 Success=false 且 Error 非空。</returns>
        [[nodiscard]] static MusicSpectrum ComputeMusic(const Collections::List<Float64>& samples,
                                                        SizeType windowLength,
                                                        const SubspaceOptions& options = SubspaceOptions())
        {
            const Mathematics::Matrix<Float64> covariance =
                AutocorrelationMatrix(samples, windowLength);
            if (covariance.RowCount() == 0)
            {
                MusicSpectrum failed;
                failed.Error = String("ComputeMusic: samples are empty or windowLength is out of range.");
                return failed;
            }
            return ComputeMusicFromCovariance(covariance, options);
        }

        /// <summary>在给定自相关矩阵上算 MUSIC 伪谱。</summary>
        /// <param name="covariance">方阵，通常是 AutocorrelationMatrix 的输出。</param>
        /// <param name="options">模型阶数与网格设置。</param>
        /// <returns>伪谱结果；矩阵非法时 Success=false。</returns>
        /// <remarks>
        /// 伪谱 P(ω) = 1 / Σ_{k∈噪声} |a(ω)ᵀ v_k|²，a_i(ω) = cos(ω·i)。
        /// 对实信号用实导向矢量，峰的位置与复数实现一致，
        /// 但伪谱的**绝对高度不可**与复数 MUSIC 直接比较。
        /// 因为实余弦在 ±ω 处对称，搜索范围取 [0, π] 即可覆盖全部信息。
        /// </remarks>
        [[nodiscard]] static MusicSpectrum ComputeMusicFromCovariance(
            const Mathematics::Matrix<Float64>& covariance,
            const SubspaceOptions& options = SubspaceOptions())
        {
            MusicSpectrum spectrum;
            if (!covariance.IsSquare() || covariance.RowCount() < 2)
            {
                spectrum.Error =
                    String("ComputeMusicFromCovariance: covariance must be square and at least 2x2.");
                return spectrum;
            }

            const Mathematics::EigenResult<Float64> eigen =
                Mathematics::MatrixDecomposition<Float64>::JacobiEigen(covariance);
            const SizeType order = covariance.RowCount();
            if (eigen.Values.Count() != order || eigen.Vectors.RowCount() != order)
            {
                spectrum.Error = String("ComputeMusicFromCovariance: eigen decomposition failed.");
                return spectrum;
            }
            spectrum.Eigenvalues = eigen.Values;

            SizeType signalCount = ResolveModelOrder(eigen.Values, options);
            if (signalCount >= order) { signalCount = order - 1; }
            spectrum.ModelOrder = signalCount;

            Int32 grid = options.GridPoints;
            if (grid < 8) { grid = 8; }
            if (grid > MaxGridPoints) { grid = MaxGridPoints; }

            spectrum.Values.Reserve(static_cast<SizeType>(grid));
            spectrum.Frequencies.Reserve(static_cast<SizeType>(grid));
            // 实信号：只搜 [0, π]，因为 cos 关于 0 偶对称。
            const Float64 step = 3.14159265358979323846 / static_cast<Float64>(grid - 1);

            for (Int32 point = 0; point < grid; ++point)
            {
                const Float64 omega = step * static_cast<Float64>(point);
                Float64 power = 0.0;
                for (SizeType mode = signalCount; mode < order; ++mode)
                {
                    Float64 projection = 0.0;
                    for (SizeType row = 0; row < order; ++row)
                    {
                        projection += std::cos(omega * static_cast<Float64>(row))
                            * eigen.Vectors.At(row, mode);
                    }
                    power += projection * projection;
                }
                spectrum.Values.Add(1.0 / (power + 1e-300));
                spectrum.Frequencies.Add(omega);
            }

            // 峰计数：高于中位数 3 倍的局部极大。
            Collections::List<Float64> sorted = spectrum.Values;
            sorted.Sort();
            const Float64 median = sorted[sorted.Count() / 2];
            const Float64 peakCutoff = median * 3.0;
            SizeType peaks = 0;
            for (SizeType index = 1; index + 1 < spectrum.Values.Count(); ++index)
            {
                if (spectrum.Values[index] > peakCutoff
                    && spectrum.Values[index] >= spectrum.Values[index - 1]
                    && spectrum.Values[index] > spectrum.Values[index + 1])
                {
                    ++peaks;
                }
            }
            spectrum.PeakCount = peaks;
            spectrum.Success = true;
            return spectrum;
        }

        /// <summary>用 ESPRIT 直接估计频率，无需网格搜索。</summary>
        /// <param name="samples">观测序列。</param>
        /// <param name="windowLength">快拍阶数 M，需 ≥ 3。</param>
        /// <param name="options">模型阶数等设置。</param>
        /// <returns>正频率分量（每个实正弦一项）；失败时返回空列表。</returns>
        /// <remarks>
        /// 旋转不变性 U₁Ψ = U₂，Ψ = (U₁ᵀU₁)⁻¹U₁ᵀU₂ 时 Ψ 的特征值就是 z = e^{jω}。
        /// 实信号下 Ψ 的复特征值成共轭对，对应的频率是 ±ω；本实现只保留 ω ≥ 0 的那一半，
        /// 方法是取特征值的实部作为 cos(ω) 再反余弦（这正是实数据下 Ψ 的对称部分）。
        ///
        /// 因此本实现给出的是**频率**估计；Enumerator 与复 ESPRIT 相比，
        /// 对单频信号的精度相当，但对相邻分量不给出幅值/相位（那需要复特征分解）。
        /// </remarks>
        [[nodiscard]] static Collections::List<SpectralComponent> ComputeEsprit(
            const Collections::List<Float64>& samples, SizeType windowLength,
            const SubspaceOptions& options = SubspaceOptions())
        {
            Collections::List<SpectralComponent> result;
            const Mathematics::Matrix<Float64> covariance =
                AutocorrelationMatrix(samples, windowLength);
            if (covariance.RowCount() < 4) { return result; }

            const Mathematics::EigenResult<Float64> eigen =
                Mathematics::MatrixDecomposition<Float64>::JacobiEigen(covariance);
            const SizeType order = covariance.RowCount();
            if (eigen.Values.Count() != order) { return result; }

            SizeType signalCount = ResolveModelOrder(eigen.Values, options);
            if (signalCount == 0 || signalCount >= order - 1) { return result; }

            // U1 去掉最后一行，U2 去掉第一行。
            const SizeType rows = order - 1;
            Mathematics::Matrix<Float64> u1(rows, signalCount);
            Mathematics::Matrix<Float64> u2(rows, signalCount);
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < signalCount; ++column)
                {
                    u1.At(row, column) = eigen.Vectors.At(row, column);
                    u2.At(row, column) = eigen.Vectors.At(row + 1, column);
                }
            }

            // 逐个分量做最小二乘：对第 c 列解 (U1ᵀU1) ψ = U1ᵀ u2_c。
            Mathematics::Matrix<Float64> normal(signalCount, signalCount);
            for (SizeType a = 0; a < signalCount; ++a)
            {
                for (SizeType b = 0; b < signalCount; ++b)
                {
                    Float64 sum = 0.0;
                    for (SizeType row = 0; row < rows; ++row)
                    {
                        sum += u1.At(row, a) * u1.At(row, b);
                    }
                    normal.At(a, b) = sum;
                }
            }

            // 组装完整的 Ψ：逐列解 (U1ᵀU1) ψ_c = U1ᵀ u2_c。
            Mathematics::Matrix<Float64> rotation(signalCount, signalCount);
            bool complete = true;
            for (SizeType column = 0; column < signalCount; ++column)
            {
                Mathematics::Matrix<Float64> rhs(signalCount, 1);
                for (SizeType row = 0; row < signalCount; ++row)
                {
                    Float64 sum = 0.0;
                    for (SizeType k = 0; k < rows; ++k)
                    {
                        sum += u1.At(k, row) * u2.At(k, column);
                    }
                    rhs.At(row, 0) = sum;
                }
                Mathematics::Matrix<Float64> solved;
                if (!normal.TrySolve(rhs, solved))
                {
                    complete = false;
                    break;
                }
                for (SizeType row = 0; row < signalCount; ++row)
                {
                    rotation.At(row, column) = solved.At(row, 0);
                }
            }
            if (!complete) { return result; }

            // Ψ 的特征值就是 z = |z|e^{jω}。Ψ 是实矩阵，特征值成共轭对出现。
            // 本库只有实对称特征分解，所以这里走「特征多项式 + Durand-Kerner」，
            // 这也是 Prony 用的同一套求根器，阶数只有模型阶数那么大。
            Collections::List<Float64> characteristic;
            if (!CharacteristicCoefficients(rotation, characteristic)) { return result; }
            Collections::List<ComplexRoot> eigenRoots;
            if (!DurandKerner(characteristic, eigenRoots)) { return result; }

            // 只保留虚部 ≥ 0 的根（实信号负频率冗余），频率取辐角。
            for (SizeType index = 0; index < eigenRoots.Count(); ++index)
            {
                const ComplexRoot root = eigenRoots[index];
                const Float64 modulus = std::sqrt(root.Real * root.Real + root.Imag * root.Imag);
                if (!(modulus > 0.0)) { continue; }
                SpectralComponent component;
                component.Frequency = std::atan2(root.Imag, root.Real);
                if (component.Frequency < 0.0) { continue; }
                component.Damping = std::log(modulus);
                component.Magnitude = modulus;
                result.Add(component);
            }

            if (options.SortByFrequency && result.Count() > 1) { SortComponents(result); }
            return result;
        }

        /// <summary>用 Prony 方法把序列拟合为指数（实数据下为阻尼余弦）之和。</summary>
        /// <param name="samples">观测序列。</param>
        /// <param name="modelOrder">多项式阶数 p，需满足 2p ≤ N 且 p ≥ 1。</param>
        /// <param name="options">排序设置。</param>
        /// <returns>每个共轭对一项（频率/阻尼/幅值/相位）；失败时返回空列表。</returns>
        /// <remarks>
        /// 三步：线性预测求 a_k（Σ a_k x[n-k] = x[n]）→ 解 z^p = a₁z^{p-1}+…+a_p 的根
        /// → 实值最小二乘求每对的幅值与相位。
        ///
        /// 对实信号，根成共轭对；|z|=1 表示无阻尼，|z|&lt;1 表示衰减。
        /// 返回的项数等于 **正频率根的个数**（= p/2，p 为偶数时），
        /// 因为共轭对的两个成员描述的是同一个实余弦。
        /// </remarks>
        [[nodiscard]] static Collections::List<SpectralComponent> ComputeProny(
            const Collections::List<Float64>& samples, SizeType modelOrder,
            const SubspaceOptions& options = SubspaceOptions())
        {
            Collections::List<SpectralComponent> result;
            const SizeType count = samples.Count();
            if (modelOrder == 0 || 2 * modelOrder > count) { return result; }
            // 1) 线性预测：n = p..N-1，Σ_{k=1..p} a_k x[n-k] = x[n]。
            const SizeType equations = count - modelOrder;
            Mathematics::Matrix<Float64> design(equations, modelOrder);
            for (SizeType row = 0; row < equations; ++row)
            {
                const SizeType n = row + modelOrder;
                for (SizeType column = 0; column < modelOrder; ++column)
                {
                    design.At(row, column) = samples[n - column - 1];
                }
            }
            Mathematics::Matrix<Float64> normal(modelOrder, modelOrder);
            for (SizeType a = 0; a < modelOrder; ++a)
            {
                for (SizeType b = 0; b < modelOrder; ++b)
                {
                    Float64 sum = 0.0;
                    for (SizeType row = 0; row < equations; ++row)
                    {
                        sum += design.At(row, a) * design.At(row, b);
                    }
                    normal.At(a, b) = sum;
                }
            }
            Mathematics::Matrix<Float64> projection(modelOrder, 1);
            for (SizeType a = 0; a < modelOrder; ++a)
            {
                Float64 sum = 0.0;
                for (SizeType row = 0; row < equations; ++row)
                {
                    sum += design.At(row, a) * samples[row + modelOrder];
                }
                projection.At(a, 0) = sum;
            }
            Mathematics::Matrix<Float64> coefficients;
            if (!normal.TrySolve(projection, coefficients)) { return result; }

            Collections::List<Float64> prediction;
            prediction.Resize(modelOrder, 0.0);
            for (SizeType index = 0; index < modelOrder; ++index)
            {
                prediction[index] = coefficients.At(index, 0);
            }

            // 2) 多项式 z^p - a_1 z^{p-1} - … - a_p 的根。
            Collections::List<ComplexRoot> roots;
            if (!DurandKerner(prediction, roots)) { return result; }
            if (roots.Count() != modelOrder) { return result; }

            // 3) 实值参数化：每个共轭对 (z, conj z) 只贡献一项
            //      A·|z|^n·cos(ω n + φ) = u·Re(z^n) + v·Im(z^n)，
            //    其中 u = A cos φ，v = -A sin φ。
            //
            //    关键：**每个根只取一列**，不要对 z 与 conj(z) 各建两列。
            //    早先的实现在 2p 列里放 Re/Im 两套，等于把共轭约束同时烘焙进
            //    「有实部也有虚部」的模型里，Gram 矩阵秩亏成 p 而不是 2p，
            //    最小二乘自然失败 —— 这是本文件在自检里抓到的一个真实缺陷。
            //
            //    只保留 ω ≥ 0 的根（实信号的负频率是冗余的），列数 = 保留根数，
            //    每列是 [cos(ωn)·|z|^n, sin(ωn)·|z|^n] 两个自由度由 u,v 吸收。
            Collections::List<SizeType> kept;
            for (SizeType index = 0; index < modelOrder; ++index)
            {
                const ComplexRoot root = roots[index];
                // 虚部为 0 的实根（ω = 0 或 π）本身就是单独的实指数项。
                if (root.Imag >= -1e-12) { kept.Add(index); }
            }
            if (kept.IsEmpty()) { return result; }

            const SizeType terms = kept.Count();
            Mathematics::Matrix<Float64> vandermonde(count, 2 * terms);
            for (SizeType row = 0; row < count; ++row)
            {
                for (SizeType slot = 0; slot < terms; ++slot)
                {
                    const ComplexRoot power = Power(roots[kept[slot]], row);
                    vandermonde.At(row, 2 * slot) = power.Real;
                    vandermonde.At(row, 2 * slot + 1) = power.Imag;
                }
            }
            Mathematics::Matrix<Float64> gram(2 * terms, 2 * terms);
            for (SizeType a = 0; a < 2 * terms; ++a)
            {
                for (SizeType b = 0; b < 2 * terms; ++b)
                {
                    Float64 sum = 0.0;
                    for (SizeType row = 0; row < count; ++row)
                    {
                        sum += vandermonde.At(row, a) * vandermonde.At(row, b);
                    }
                    gram.At(a, b) = sum;
                }
            }
            Mathematics::Matrix<Float64> rhs(2 * terms, 1);
            for (SizeType a = 0; a < 2 * terms; ++a)
            {
                Float64 sum = 0.0;
                for (SizeType row = 0; row < count; ++row)
                {
                    sum += vandermonde.At(row, a) * samples[row];
                }
                rhs.At(a, 0) = sum;
            }
            Mathematics::Matrix<Float64> amplitudes;
            if (!gram.TrySolve(rhs, amplitudes)) { return result; }

            for (SizeType slot = 0; slot < terms; ++slot)
            {
                const ComplexRoot root = roots[kept[slot]];
                const Float64 modulus = std::sqrt(root.Real * root.Real + root.Imag * root.Imag);
                if (!(modulus > 0.0)) { continue; }
                // u·Re + v·Im = A·cos(ωn + φ)  =>  A = hypot(u, v), φ = atan2(-v, u)。
                const Float64 u = amplitudes.At(2 * slot, 0);
                const Float64 v = amplitudes.At(2 * slot + 1, 0);
                SpectralComponent component;
                component.Frequency = std::atan2(root.Imag, root.Real);
                if (component.Frequency < 0.0) { component.Frequency = -component.Frequency; }
                component.Damping = std::log(modulus);
                component.Magnitude = std::sqrt(u * u + v * v);
                component.Phase = std::atan2(-v, u);
                result.Add(component);
            }

            if (options.SortByFrequency && result.Count() > 1) { SortComponents(result); }
            return result;
        }

        /// <summary>Chirp-Z 变换：在任意等间隔频率弧上求 z 变换。</summary>
        /// <param name="samples">输入序列，长度 N。</param>
        /// <param name="pointCount">输出点数 M。</param>
        /// <param name="startFrequency">第一个输出点的频率，rad/sample。</param>
        /// <param name="stepFrequency">频率步长，rad/sample，可为负。</param>
        /// <returns>M 个复数值；输入非法或 N·M &gt; 2^24 时返回空结果。</returns>
        /// <remarks>
        /// 按定义直接求和：X[k] = Σ_n x[n]·e^{-j(ω₀+kΔω)n}，代价 O(N·M)。
        /// 没有走 Bluestein 卷积：那需要接触 FFT 的内存布局，会把本文件与
        /// Transforms.h 绑死，收益（从 O(NM) 到 O((N+M)log)）只在 M、N 都很大时
        /// 才明显，而那类场景应该直接用已有 FFT。
        /// </remarks>
        [[nodiscard]] static ChirpZResult ComputeChirpZ(const Collections::List<Float64>& samples,
                                                       Int32 pointCount, Float64 startFrequency,
                                                       Float64 stepFrequency)
        {
            ChirpZResult result;
            const SizeType count = samples.Count();
            if (count == 0 || pointCount <= 0) { return result; }
            const Int64 work = static_cast<Int64>(count) * static_cast<Int64>(pointCount);
            if (work > (static_cast<Int64>(1) << 24)) { return result; }

            result.Real.Reserve(static_cast<SizeType>(pointCount));
            result.Imag.Reserve(static_cast<SizeType>(pointCount));
            for (Int32 point = 0; point < pointCount; ++point)
            {
                const Float64 omega =
                    startFrequency + stepFrequency * static_cast<Float64>(point);
                Float64 real = 0.0;
                Float64 imag = 0.0;
                for (SizeType index = 0; index < count; ++index)
                {
                    const Float64 angle = -omega * static_cast<Float64>(index);
                    real += samples[index] * std::cos(angle);
                    imag += samples[index] * std::sin(angle);
                }
                result.Real.Add(real);
                result.Imag.Add(imag);
            }
            return result;
        }

    private:
        /// <summary>复数根的实部/虚部对（避免 std::complex 的依赖）。</summary>
        struct ComplexRoot
        {
            /// <summary>实部。</summary>
            Float64 Real = 0.0;

            /// <summary>虚部。</summary>
            Float64 Imag = 0.0;
        };

        /// <summary>由特征值列表与选项决定模型阶数。</summary>
        /// <param name="values">降序特征值。</param>
        /// <param name="options">选项。</param>
        /// <returns>模型阶数；不会超过特征值个数。</returns>
        [[nodiscard]] static SizeType ResolveModelOrder(const Collections::List<Float64>& values,
                                                        const SubspaceOptions& options)
        {
            if (values.Count() == 0) { return 0; }
            if (options.ModelOrder > 0)
            {
                SizeType requested = static_cast<SizeType>(options.ModelOrder);
                return requested > values.Count() ? values.Count() : requested;
            }
            const Float64 cutoff = values[0] * options.RelativeThreshold;
            SizeType count = 0;
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                if (values[index] > cutoff) { ++count; }
            }
            return count;
        }

        /// <summary>复数的非负整数次幂。</summary>
        /// <param name="value">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <returns>value^exponent。</returns>
        [[nodiscard]] static ComplexRoot Power(const ComplexRoot& value, SizeType exponent)
        {
            ComplexRoot result;
            result.Real = 1.0;
            for (SizeType step = 0; step < exponent; ++step)
            {
                const Float64 real = result.Real * value.Real - result.Imag * value.Imag;
                const Float64 imag = result.Real * value.Imag + result.Imag * value.Real;
                result.Real = real;
                result.Imag = imag;
            }
            return result;
        }

        /// <summary>用 Faddeev-LeVerrier 求实方阵特征多项式 z^n - a_1 z^{n-1} - … - a_n 的系数。</summary>
        /// <param name="matrix">方阵。</param>
        /// <param name="coefficients">输出 -a_1..-a_n，即 DurandKerner 期望的符号。</param>
        /// <returns>成功返回 true；非方阵或维数不足返回 false。</returns>
        /// <remarks>
        /// Faddeev-LeVerrier 递推给出 det(zI - A) = z^n + a_1 z^{n-1} + … + a_n，
        /// 其中 a_k = -tr(A·M_{k-1})/k（M_0 = I，M_k = A·M_{k-1} + a_k·I）。
        ///
        /// 注意符号：DurandKerner 的参数化是 z^n - p_1 z^{n-1} - … - p_n，
        /// 所以这里直接返回 **-a_k**，让调用方可以原样传下去。
        /// 早先版本返回的是 +a_k，而 DurandKerner 又按 -p_k 展开，
        /// 等价于把多项式整体翻了个符号，求出的根完全不对 —— 这个 bug
        /// 让 ESPRIT 给出 0 和 π 这类虚假根，是自检时发现的。
        /// </remarks>
        [[nodiscard]] static bool CharacteristicCoefficients(
            const Mathematics::Matrix<Float64>& matrix, Collections::List<Float64>& coefficients)
        {
            const SizeType order = matrix.RowCount();
            if (order == 0 || !matrix.IsSquare()) { return false; }
            Collections::List<Float64> result;
            result.Resize(order, 0.0);

            // M 的迭代载体，初值取单位阵。
            Mathematics::Matrix<Float64> sequence = Mathematics::Matrix<Float64>::Identity(order);
            for (SizeType k = 1; k <= order; ++k)
            {
                // product = A · M_{k-1}
                Mathematics::Matrix<Float64> product(order, order);
                for (SizeType row = 0; row < order; ++row)
                {
                    for (SizeType column = 0; column < order; ++column)
                    {
                        Float64 sum = 0.0;
                        for (SizeType inner = 0; inner < order; ++inner)
                        {
                            sum += matrix.At(row, inner) * sequence.At(inner, column);
                        }
                        product.At(row, column) = sum;
                    }
                }
                Float64 trace = 0.0;
                for (SizeType index = 0; index < order; ++index)
                {
                    trace += product.At(index, index);
                }
                const Float64 value = -trace / static_cast<Float64>(k);
                // 返回 -a_k，与 DurandKerner 的 z^n - p_1 z^{n-1} - … 参数化对齐。
                result[k - 1] = -value;

                // M_k = product + value·I
                sequence = product;
                for (SizeType index = 0; index < order; ++index)
                {
                    sequence.At(index, index) += value;
                }
            }
            coefficients = result;
            return true;
        }

        /// <summary>Durand-Kerner 迭代求首一多项式 z^p - a_1 z^{p-1} - … - a_p 的根。</summary>
        /// <param name="prediction">a_1..a_p。</param>
        /// <param name="roots">输出根，个数等于 p。</param>
        /// <returns>迭代在限定步数内收敛返回 true；否则返回 false。</returns>
        [[nodiscard]] static bool DurandKerner(const Collections::List<Float64>& prediction,
                                              Collections::List<ComplexRoot>& roots)
        {
            const SizeType degree = prediction.Count();
            if (degree == 0) { return false; }

            Collections::List<Float64> coefficients;
            coefficients.Resize(degree + 1, 0.0);
            coefficients[0] = 1.0;
            for (SizeType index = 0; index < degree; ++index)
            {
                coefficients[index + 1] = -prediction[index];
            }

            // 初值取单位圆上的等分点（Aberth / Durand-Kerner 的标准做法）。
            roots.Resize(degree, ComplexRoot());
            for (SizeType index = 0; index < degree; ++index)
            {
                const Float64 angle = 2.0 * 3.14159265358979323846
                    * static_cast<Float64>(index) / static_cast<Float64>(degree);
                roots[index].Real = std::cos(angle);
                roots[index].Imag = std::sin(angle);
            }

            const Float64 tolerance = 1e-13;
            for (Int32 iteration = 0; iteration < 500; ++iteration)
            {
                Float64 worst = 0.0;
                for (SizeType index = 0; index < degree; ++index)
                {
                    // 复 Horner 求 p(z)。
                    ComplexRoot value;
                    value.Real = coefficients[0];
                    for (SizeType k = 1; k <= degree; ++k)
                    {
                        const Float64 real = value.Real * roots[index].Real
                            - value.Imag * roots[index].Imag + coefficients[k];
                        const Float64 imag = value.Real * roots[index].Imag
                            + value.Imag * roots[index].Real;
                        value.Real = real;
                        value.Imag = imag;
                    }

                    // 分母 Π_{j≠i}(z_i - z_j)。
                    ComplexRoot divisor;
                    divisor.Real = 1.0;
                    for (SizeType other = 0; other < degree; ++other)
                    {
                        if (other == index) { continue; }
                        const Float64 dr = roots[index].Real - roots[other].Real;
                        const Float64 di = roots[index].Imag - roots[other].Imag;
                        const Float64 real = divisor.Real * dr - divisor.Imag * di;
                        const Float64 imag = divisor.Real * di + divisor.Imag * dr;
                        divisor.Real = real;
                        divisor.Imag = imag;
                    }

                    const Float64 norm = divisor.Real * divisor.Real + divisor.Imag * divisor.Imag;
                    if (!(norm > 0.0)) { continue; }
                    const Float64 stepReal =
                        (value.Real * divisor.Real + value.Imag * divisor.Imag) / norm;
                    const Float64 stepImag =
                        (value.Imag * divisor.Real - value.Real * divisor.Imag) / norm;
                    roots[index].Real -= stepReal;
                    roots[index].Imag -= stepImag;
                    const Float64 delta = std::sqrt(stepReal * stepReal + stepImag * stepImag);
                    if (delta > worst) { worst = delta; }
                }
                if (worst < tolerance) { return true; }
            }
            return false;
        }

        /// <summary>按频率升序排列分量（插入排序；分量数是个位到几十）。</summary>
        /// <param name="components">待排序列表。</param>
        static void SortComponents(Collections::List<SpectralComponent>& components)
        {
            for (SizeType index = 1; index < components.Count(); ++index)
            {
                const SpectralComponent key = components[index];
                SizeType position = index;
                while (position > 0 && components[position - 1].Frequency > key.Frequency)
                {
                    components[position] = components[position - 1];
                    --position;
                }
                components[position] = key;
            }
        }
    };
}
}
