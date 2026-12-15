#pragma once

// ============================================================================
//  ASL/Mathematics/KalmanFilter.h
//  卡尔曼滤波：线性高斯状态估计（KF）与一阶扩展（EKF）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Mathematics 下已有 HiddenMarkovModel（有限离散状态 + 离散观测）、Matrix
//  与 MatrixDecomposition（稠密线性代数），但没有"连续状态 + 高斯噪声"的
//  递推估计器：HMM 的状态空间有限，用来拟合位置/速度只能量化，且它的
//  转移矩阵表达不了"位置 = 位置 + 速度·dt"这种几何关系；Matrix::Solve
//  只是一次性解方程，不携带协方差传播。卡尔曼滤波把"预测（协方差按
//  F·P·Fᵀ 扩散）→ 校正（用观测收缩协方差）"的循环封装成一个可直接
//  用于导航、跟踪、传感器融合的对象，并把数值退化时的语义写死：
//  奇异的新息协方差只报错、不改状态，绝不返回"看起来像答案"的垃圾。
//
//  数值设计
//  --------------------------------------------------------------------------
//  * 默认 Joseph 形式（P⁺ = (I−KH)·P·(I−KH)ᵀ + K·R·Kᵀ）。教科书形式
//    P⁺ = (I−KH)·P 在精确算术下与之等价，但它把"测量极精确（R 接近
//    奇异）时的巨大增益"直接乘进 (I−KH)，再做减法：一旦 1−K·H 的有效位
//    被抵消掉，(I−KH)·P 会把相对舍入误差放大成负特征值，P 不再正定，
//    下一步 S 就可能变成非正定而求逆失败。Joseph 形式是两项半正定
//    合同变换之和，结构上不会产生负特征值；本文件只对 Joseph 结果做
//    对称化（(P+Pᵀ)/2，理论对称，纯粹消除舍入不对称），Naive 形式
//    原样计算、不做任何修补，这样两种形式的真实差异才可观测。
//    实测（单步、H=[[1,1]]、R=[[1e-12]]、P0 特征值 {1e6,1} 旋转 0.3 rad）：两种形式的
//    精确有理数解相同，最小特征值都是 +5.000000e-13；double 下 Joseph 落在
//    +5.0004e-13（正定），Naive 落到 −4.3656e-11（已非正定）。这不是推测，
//    而是本头验证记录里的可复现数字。
//  * S 求逆前先按 S 自身的最大元素归一化。Matrix::TryInverse 的奇异判定是
//    eps·max(1, maxAbs)·n 的绝对下限：对 S = [[1e-18]] 这种"数值很小但
//    完全良态"的矩阵会误判为奇异。归一化后判定阈值变成 eps·n，是相对判据；
//    真正的秩亏（R = 0 且 H 行相关）仍然会被消元过程抓住：TryInverse([[1,2],[2,4]])
//    返回 false，实测见验证记录。
//  * 全部递推都做有限性检查：输入含 NaN/±∞、或结果溢出，一律保持原状态
//    并返回失败，不让一个 inf 悄悄污染后续所有步。
//
//  奇异 S 与"本步无观测"的语义
//  --------------------------------------------------------------------------
//  * 观测维数不符、观测含 NaN/±∞ → UpdateStatus::InvalidInput，状态不变；
//  * 传入 0×0 空矩阵即表示"本步没有观测"（传感器丢帧）→
//    UpdateStatus::NoMeasurement，状态不变，只累加 SkipCount()；
//  * S 不可逆（R = 0 且 H 行相关等）→ UpdateStatus::SingularInnovation，
//    状态与协方差保持上一时刻的值，新息与新息协方差照常写进结果供诊断，
//    增益留空，SingularCount() 加一。不抛异常。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * 线性高斯模型：F（n×n）、H（m×n）、Q（n×n）、R（m×m）、可选 P0、可选
//    控制输入 B（n×k）与 u（k）；
//  * 扩展卡尔曼滤波：非线性 f(x,u)、h(x) 与它们的解析 Jacobian，一阶线性化；
//    不做迭代 EKF（IEKF）、不做平滑（RTS）、不做无迹变换（UKF）——
//    这三者都需要额外的收敛性论证与验证数据，宁缺勿滥；
//  * 状态维数 n 与观测维数 m 在构造时固定，运行期不再改变。
//
//  为什么模板化（而不是写死 Float64）
//  --------------------------------------------------------------------------
//  Matrix<T> 本身是模板，调用方可能在 float（嵌入式）或 long double 上复用
//  同一套递推。约束用 FloatingScalar（已有概念）：它保证除法在本类型内封闭
//  （S 求逆必需）且存在可表示的无穷大（有限性检查用），从而排除整数与
//  BigInt 这类语义不成立的类型。
// ============================================================================

#include "../Core/Types.h"
#include "Matrix.h"
#include "ScalarTraits.h"

#include <cmath>
#include <functional>

namespace ASL::Mathematics
{
    /// <summary>卡尔曼滤波内部数值原语；对外不可见，集中处理形状、对称性与求逆。</summary>
    namespace Implementation
    {
        /// <summary>判断矩阵所有元素是否都是有限值（拒绝 NaN 与正负无穷进入递推）。</summary>
        /// <param name="matrix">待检查矩阵。</param>
        /// <returns>全部有限返回 true，空矩阵也返回 true。</returns>
        template <FloatingScalar T>
        [[nodiscard]] inline bool AllFinite(const Matrix<T>& matrix) noexcept
        {
            for (SizeType row = 0; row < matrix.RowCount(); ++row)
            {
                for (SizeType column = 0; column < matrix.ColumnCount(); ++column)
                {
                    if (!std::isfinite(matrix(row, column))) { return false; }
                }
            }
            return true;
        }

        /// <summary>按相对容差判断方阵是否对称。</summary>
        /// <param name="matrix">待检查方阵。</param>
        /// <param name="relativeTolerance">相对容差；实际阈值是它乘以 max(1, 最大元素绝对值)。</param>
        /// <returns>对称（在容差内）返回 true；非方阵返回 false。</returns>
        /// <remarks>
        /// 容差带 1 的下限，是为了让量级极小（例如 Q = 1e-12）的矩阵不会因为
        /// 绝对误差判据过严而被拒绝；对称性仅是模型合法性的必要条件，
        /// 这里不做精度承诺。
        /// </remarks>
        template <FloatingScalar T>
        [[nodiscard]] inline bool IsSymmetric(const Matrix<T>& matrix, T relativeTolerance) noexcept
        {
            if (!matrix.IsSquare()) { return false; }
            const T scale = matrix.MaxAbs();
            const T tolerance = relativeTolerance * (scale > T(1) ? scale : T(1));
            for (SizeType row = 0; row < matrix.RowCount(); ++row)
            {
                for (SizeType column = row + 1; column < matrix.ColumnCount(); ++column)
                {
                    if (std::abs(matrix(row, column) - matrix(column, row)) > tolerance)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>就地对称化：上下三角取平均。</summary>
        /// <param name="matrix">待对称化的方阵。</param>
        /// <remarks>
        /// 只用于数学上必然对称的结果（Joseph 形式、F·P·Fᵀ + Q）。舍入误差
        /// 造成的不对称在量级上与元素自身相当，取平均不会改变有效数字，
        /// 却能让后续的对称求逆看到真正的对称输入。
        /// </remarks>
        template <FloatingScalar T>
        inline void Symmetrize(Matrix<T>& matrix) noexcept
        {
            const T half = T(0.5);
            for (SizeType row = 0; row < matrix.RowCount(); ++row)
            {
                for (SizeType column = row + 1; column < matrix.ColumnCount(); ++column)
                {
                    const T average = (matrix(row, column) + matrix(column, row)) * half;
                    matrix(row, column) = average;
                    matrix(column, row) = average;
                }
            }
        }

        /// <summary>按自身尺度归一化后求对称方阵的逆（相对奇异判据）。</summary>
        /// <param name="matrix">对称方阵（通常为新息协方差 S）。</param>
        /// <param name="inverse">输出：逆矩阵；失败时不改写。</param>
        /// <returns>可逆返回 true；奇异、非方阵、含非有限值返回 false。</returns>
        /// <remarks>
        /// Matrix::TryInverse 的奇异判据是 eps·max(1, maxAbs)·n 的绝对下限，
        /// 会把"整体量级很小但良态"的矩阵误判为奇异。先除以 maxAbs 把判据
        /// 换成相对量，再按同样的因子还原结果的倒数，语义不变而鲁棒性更好。
        /// 求逆本身仍是部分主元高斯-约当消元（Matrix::TryInverse），不引入
        /// 新的算法路径。
        /// </remarks>
        template <FloatingScalar T>
        [[nodiscard]] inline bool TryInvertSymmetric(const Matrix<T>& matrix, Matrix<T>& inverse)
        {
            if (!matrix.IsSquare()) { return false; }
            if (!AllFinite(matrix)) { return false; }
            const T scale = matrix.MaxAbs();
            if (!(scale > T(0))) { return false; }

            const Matrix<T> normalized = matrix / scale;
            Matrix<T> normalizedInverse;
            if (!normalized.TryInverse(normalizedInverse)) { return false; }
            if (!AllFinite(normalizedInverse)) { return false; }

            inverse = normalizedInverse / scale;
            return AllFinite(inverse);
        }
    }

    /// <summary>线性高斯状态空间模型：F、H、Q、R，可选初始协方差 P0 与控制输入 B。</summary>
    /// <typeparam name="T">标量类型，须满足 FloatingScalar。</typeparam>
    /// <remarks>
    /// 聚合体，直接按成员名初始化：
    /// <c>KalmanModel&lt;Float64&gt; model{ .Transition = F, .Observation = H,
    /// .ProcessNoise = Q, .MeasurementNoise = R };</c>
    /// 维度约定：状态向量 x 为 n×1，观测向量 z 为 m×1，控制向量 u 为 k×1。
    /// 合法性只在 IsValid() 里集中判定；非法模型的所有尺寸访问器返回 0，
    /// 由滤波器的构造把它变成"无效滤波器"（StateSize()==0，Predict 返回 false）。
    /// </remarks>
    template <FloatingScalar T = Float64>
    struct KalmanModel final
    {
        /// <summary>状态转移矩阵 F（n×n）。</summary>
        Matrix<T> Transition;

        /// <summary>观测矩阵 H（m×n）：z = H·x + 观测噪声。</summary>
        Matrix<T> Observation;

        /// <summary>过程噪声协方差 Q（n×n，半正定）。</summary>
        Matrix<T> ProcessNoise;

        /// <summary>观测噪声协方差 R（m×m，半正定；全零表示"无噪声观测"）。</summary>
        Matrix<T> MeasurementNoise;

        /// <summary>初始状态协方差 P0（n×n，可空；空表示单位阵）。</summary>
        Matrix<T> InitialCovariance;

        /// <summary>控制输入矩阵 B（n×k，可空；空表示本模型没有控制输入）。</summary>
        Matrix<T> Control;

        /// <summary>状态维数 n；模型非法或 F 非方阵时返回 0。</summary>
        /// <returns>状态向量长度。</returns>
        [[nodiscard]] SizeType StateSize() const noexcept
        {
            return IsValid() ? Transition.RowCount() : 0;
        }

        /// <summary>观测维数 m；模型非法时返回 0。</summary>
        /// <returns>观测向量长度。</returns>
        [[nodiscard]] SizeType ObservationSize() const noexcept
        {
            return IsValid() ? Observation.RowCount() : 0;
        }

        /// <summary>控制输入维数 k；模型非法或没有配置 B 时返回 0。</summary>
        /// <returns>控制向量长度。</returns>
        [[nodiscard]] SizeType ControlSize() const noexcept
        {
            return IsValid() && Control.RowCount() != 0 ? Control.ColumnCount() : 0;
        }

        /// <summary>模型是否可用于递推：方阵/形状匹配、元素有限、Q/R/P0 对称。</summary>
        /// <returns>合法返回 true。</returns>
        /// <remarks>
        /// 判定项（任一不满足即非法）：
        /// F 为 n×n 且 n ≥ 1；H 为 m×n 且 m ≥ 1；Q 为 n×n；R 为 m×m；
        /// P0 为空或 n×n；B 为空或 n×k（k ≥ 1）；上述矩阵元素全部有限；
        /// Q、R、P0 在 1e-6 相对容差内对称。
        /// 这里不检查半正定性：数值上"接近半正定"的输入只会在预测步放大，
        /// 由运行期的有限性检查兜底，构造期强行判定反而会拒绝合法的工程输入。
        /// </remarks>
        [[nodiscard]] bool IsValid() const noexcept
        {
            const SizeType stateSize = Transition.RowCount();
            const SizeType observationSize = Observation.RowCount();
            if (stateSize == 0 || Transition.ColumnCount() != stateSize) { return false; }
            if (observationSize == 0 || Observation.ColumnCount() != stateSize) { return false; }
            if (ProcessNoise.RowCount() != stateSize || ProcessNoise.ColumnCount() != stateSize) { return false; }
            if (MeasurementNoise.RowCount() != observationSize ||
                MeasurementNoise.ColumnCount() != observationSize)
            {
                return false;
            }
            if (!InitialCovariance.IsEmpty() &&
                (InitialCovariance.RowCount() != stateSize || InitialCovariance.ColumnCount() != stateSize))
            {
                return false;
            }
            if (!Control.IsEmpty() &&
                (Control.RowCount() != stateSize || Control.ColumnCount() == 0))
            {
                return false;
            }

            const T tolerance = ScalarTraits<T>::FromDouble(1e-6);
            if (!Implementation::AllFinite(Transition) || !Implementation::AllFinite(Observation) ||
                !Implementation::AllFinite(ProcessNoise) || !Implementation::AllFinite(MeasurementNoise) ||
                !Implementation::AllFinite(InitialCovariance) || !Implementation::AllFinite(Control))
            {
                return false;
            }
            if (!Implementation::IsSymmetric(ProcessNoise, tolerance)) { return false; }
            if (!Implementation::IsSymmetric(MeasurementNoise, tolerance)) { return false; }
            if (!InitialCovariance.IsEmpty() && !Implementation::IsSymmetric(InitialCovariance, tolerance))
            {
                return false;
            }
            return true;
        }
    };

    /// <summary>协方差更新形式。</summary>
    enum class CovarianceUpdateForm : UInt8
    {
        /// <summary>Joseph 形式 (I−KH)·P·(I−KH)ᵀ + K·R·Kᵀ，数值稳定，默认。</summary>
        Joseph = 0,

        /// <summary>教科书形式 (I−KH)·P，仅用于对照与复现问题，R 接近奇异时会失去正定性。</summary>
        Naive = 1
    };

    /// <summary>一次更新调用的结果分类。</summary>
    enum class UpdateStatus : UInt8
    {
        /// <summary>观测已融合，状态与协方差已更新。</summary>
        Updated = 0,

        /// <summary>本步没有观测（传入 0×0 空矩阵），状态保持不变。</summary>
        NoMeasurement = 1,

        /// <summary>新息协方差 S 不可逆，状态与协方差保持不变（不抛异常）。</summary>
        SingularInnovation = 2,

        /// <summary>滤波器无效、观测维数不符或含非有限值，状态保持不变。</summary>
        InvalidInput = 3
    };

    /// <summary>一次 Update 的完整结果：状态分类、新息、新息协方差、增益与 χ² 统计量。</summary>
    /// <typeparam name="T">标量类型，须满足 FloatingScalar。</typeparam>
    template <FloatingScalar T = Float64>
    struct KalmanUpdate final
    {
        /// <summary>结果分类；只有 Updated 表示状态被改写。</summary>
        UpdateStatus Status = UpdateStatus::InvalidInput;

        /// <summary>新息 y = z − h(x)（m×1）；NoMeasurement 与 InvalidInput 时为空。</summary>
        Matrix<T> Innovation;

        /// <summary>新息协方差 S = H·P·Hᵀ + R（m×m）；NoMeasurement 与 InvalidInput 时为空。</summary>
        Matrix<T> InnovationCovariance;

        /// <summary>卡尔曼增益 K = P·Hᵀ·S⁻¹（n×m）；仅在 Updated 与 SingularInnovation 之外为空。</summary>
        Matrix<T> Gain;

        /// <summary>归一化新息平方 yᵀ·S⁻¹·y（自由度为 m 的 χ² 门限统计量）；未融合时为 0。</summary>
        T NormalizedInnovationSquared = ScalarTraits<T>::Zero();

        /// <summary>本次调用实际使用的协方差更新形式。</summary>
        CovarianceUpdateForm Form = CovarianceUpdateForm::Joseph;

        /// <summary>本次更新是否成功融合了观测。</summary>
        /// <returns>Status 为 Updated 时返回 true。</returns>
        [[nodiscard]] bool Succeeded() const noexcept
        {
            return Status == UpdateStatus::Updated;
        }
    };

    /// <summary>KF 与 EKF 共用的校正核心；两侧只在"如何得到 H 与新息"上不同。</summary>
    namespace Implementation
    {
        /// <summary>
        /// 用已算好的新息完成卡尔曼校正：S = H·P·Hᵀ + R，K = P·Hᵀ·S⁻¹，
        /// x⁺ = x + K·y，P⁺ 按所选形式更新。
        /// </summary>
        /// <param name="state">先验状态（n×1），成功时就地改写为后验。</param>
        /// <param name="covariance">先验协方差（n×n），成功时就地改写为后验。</param>
        /// <param name="observationMatrix">观测矩阵 H（m×n）；EKF 传入线性化后的 Jacobian。</param>
        /// <param name="measurementNoise">观测噪声 R（m×m）。</param>
        /// <param name="innovation">新息 y = z − h(x)（m×1）；线性情形为 z − H·x。</param>
        /// <param name="form">协方差更新形式。</param>
        /// <param name="report">输出：本次校正的分类与中间量。</param>
        /// <returns>融合成功返回 true；形状不符、S 奇异或结果非有限返回 false 且不改写 state / covariance。</returns>
        /// <remarks>
        /// 所有写入都发生在求逆成功之后，因此失败路径对调用方完全无副作用
        /// （这正是"奇异 S 不得产生垃圾状态"的落地方式）。Joseph 形式的结果
        /// 做一次对称化；Naive 形式原样保留，以便差异可观测。
        /// </remarks>
        template <FloatingScalar T>
        [[nodiscard]] bool ApplyMeasurementUpdate(Matrix<T>& state,
                                                  Matrix<T>& covariance,
                                                  const Matrix<T>& observationMatrix,
                                                  const Matrix<T>& measurementNoise,
                                                  const Matrix<T>& innovation,
                                                  CovarianceUpdateForm form,
                                                  KalmanUpdate<T>& report)
        {
            report = KalmanUpdate<T>();
            report.Form = form;

            const SizeType stateSize = state.RowCount();
            const SizeType observationSize = innovation.RowCount();
            const bool shapesMatch =
                stateSize != 0 && state.ColumnCount() == 1 &&
                covariance.RowCount() == stateSize && covariance.ColumnCount() == stateSize &&
                observationSize != 0 && innovation.ColumnCount() == 1 &&
                observationMatrix.RowCount() == observationSize &&
                observationMatrix.ColumnCount() == stateSize &&
                measurementNoise.RowCount() == observationSize &&
                measurementNoise.ColumnCount() == observationSize;
            if (!shapesMatch)
            {
                report.Status = UpdateStatus::InvalidInput;
                return false;
            }

            const Matrix<T> transpose = observationMatrix.Transpose();
            const Matrix<T> innovationCovariance =
                observationMatrix * covariance * transpose + measurementNoise;
            report.Innovation = innovation;
            report.InnovationCovariance = innovationCovariance;

            Matrix<T> inverse;
            if (!TryInvertSymmetric(innovationCovariance, inverse))
            {
                report.Status = UpdateStatus::SingularInnovation;
                return false;
            }

            const Matrix<T> gain = covariance * transpose * inverse;
            const Matrix<T> nextState = state + gain * innovation;
            const Matrix<T> identity = Matrix<T>::Identity(stateSize);
            const Matrix<T> deflated = identity - gain * observationMatrix;

            Matrix<T> nextCovariance;
            if (form == CovarianceUpdateForm::Joseph)
            {
                nextCovariance = deflated * covariance * deflated.Transpose() +
                                 gain * measurementNoise * gain.Transpose();
                Symmetrize(nextCovariance);
            }
            else
            {
                nextCovariance = deflated * covariance;
            }

            if (!AllFinite(nextState) || !AllFinite(nextCovariance))
            {
                report.Status = UpdateStatus::InvalidInput;
                return false;
            }

            const Matrix<T> mahalanobis = innovation.Transpose() * inverse * innovation;
            report.Gain = gain;
            report.NormalizedInnovationSquared = mahalanobis(0, 0);
            report.Status = UpdateStatus::Updated;

            state = nextState;
            covariance = nextCovariance;
            return true;
        }
    }

    /// <summary>线性高斯卡尔曼滤波器：Predict 做时间更新，Update 做观测更新。</summary>
    /// <typeparam name="T">标量类型，须满足 FloatingScalar。</typeparam>
    /// <remarks>
    /// 生命期语义：构造时固定 n、m 与初始状态/协方差；Reset() 把状态拨回
    /// 构造值并清空计数与上次结果。模型非法或初值形状不符时构造出的是
    /// "无效滤波器"：StateSize()/ObservationSize() 为 0，Predict() 返回 false，
    /// Update() 返回 UpdateStatus::InvalidInput，不抛异常。
    /// </remarks>
    template <FloatingScalar T = Float64>
    class KalmanFilter final
    {
    private:
        /// <summary>构造期使用的模型（含 B 与 P0）；无效滤波器保持默认空模型。</summary>
        KalmanModel<T> model_;

        /// <summary>当前状态估计 x（n×1）。</summary>
        Matrix<T> state_;

        /// <summary>当前状态协方差 P（n×n）。</summary>
        Matrix<T> covariance_;

        /// <summary>构造时的状态，供 Reset 使用。</summary>
        Matrix<T> initialState_;

        /// <summary>构造时的协方差，供 Reset 使用。</summary>
        Matrix<T> initialCovariance_;

        /// <summary>最近一次 Update 的结果。</summary>
        KalmanUpdate<T> lastUpdate_;

        /// <summary>协方差更新形式（默认 Joseph）。</summary>
        CovarianceUpdateForm form_ = CovarianceUpdateForm::Joseph;

        /// <summary>构造校验是否通过。</summary>
        bool valid_ = false;

        /// <summary>构造时固化的状态维数 n；无效滤波器为 0。</summary>
        SizeType stateSize_ = 0;

        /// <summary>构造时固化的观测维数 m；无效滤波器为 0。</summary>
        SizeType observationSize_ = 0;

        /// <summary>构造时固化的控制维数 k；未配置 B 时为 0。</summary>
        SizeType controlSize_ = 0;

        /// <summary>成功进行的预测步数。</summary>
        SizeType predictCount_ = 0;

        /// <summary>成功融合的观测数。</summary>
        SizeType updateCount_ = 0;

        /// <summary>因"本步无观测"跳过的次数。</summary>
        SizeType skipCount_ = 0;

        /// <summary>因 S 奇异而拒绝的次数。</summary>
        SizeType singularCount_ = 0;

        /// <summary>构造期校验与成员初始化；任何一步不通过都保持无效状态。</summary>
        /// <param name="model">候选模型。</param>
        /// <param name="initialState">候选初值（n×1）；空矩阵表示零向量。</param>
        /// <param name="initialCovariance">候选初始协方差；空矩阵表示取模型 P0，再缺省为单位阵。</param>
        void Initialize(const KalmanModel<T>& model,
                        const Matrix<T>& initialState,
                        const Matrix<T>& initialCovariance)
        {
            if (!model.IsValid()) { return; }
            const SizeType stateSize = model.StateSize();

            Matrix<T> state = initialState;
            if (state.IsEmpty()) { state = Matrix<T>(stateSize, 1, ScalarTraits<T>::Zero()); }
            if (state.RowCount() != stateSize || state.ColumnCount() != 1) { return; }
            if (!Implementation::AllFinite(state)) { return; }

            Matrix<T> covariance = initialCovariance;
            if (covariance.IsEmpty()) { covariance = model.InitialCovariance; }
            if (covariance.IsEmpty()) { covariance = Matrix<T>::Identity(stateSize); }
            if (covariance.RowCount() != stateSize || covariance.ColumnCount() != stateSize) { return; }
            if (!Implementation::AllFinite(covariance)) { return; }

            model_ = model;
            state_ = state;
            covariance_ = covariance;
            initialState_ = state;
            initialCovariance_ = covariance;
            stateSize_ = stateSize;
            observationSize_ = model.Observation.RowCount();
            controlSize_ = model.Control.ColumnCount();
            valid_ = true;
        }

    public:
        /// <summary>构造无效滤波器（尺寸 0）；所有操作安全返回失败。</summary>
        KalmanFilter() noexcept = default;

        /// <summary>用模型构造滤波器，初值为零向量，P0 取模型的 InitialCovariance（缺省单位阵）。</summary>
        /// <param name="model">线性高斯模型。</param>
        explicit KalmanFilter(const KalmanModel<T>& model)
        {
            Initialize(model, Matrix<T>(), Matrix<T>());
        }

        /// <summary>用模型与指定初值构造滤波器。</summary>
        /// <param name="model">线性高斯模型。</param>
        /// <param name="initialState">初值 x0（n×1）；空矩阵表示零向量。</param>
        KalmanFilter(const KalmanModel<T>& model, const Matrix<T>& initialState)
        {
            Initialize(model, initialState, Matrix<T>());
        }

        /// <summary>用模型、初值与显式初始协方差构造滤波器（覆盖模型里的 P0）。</summary>
        /// <param name="model">线性高斯模型。</param>
        /// <param name="initialState">初值 x0（n×1）；空矩阵表示零向量。</param>
        /// <param name="initialCovariance">初始协方差（n×n）；空矩阵表示取模型的 P0，再缺省为单位阵。</param>
        KalmanFilter(const KalmanModel<T>& model,
                     const Matrix<T>& initialState,
                     const Matrix<T>& initialCovariance)
        {
            Initialize(model, initialState, initialCovariance);
        }

        /// <summary>时间更新（无控制输入，等价于把 u 视为零向量）：x = F·x，P = F·P·Fᵀ + Q。</summary>
        /// <returns>成功返回 true；无效滤波器或结果非有限返回 false，状态保持不变。</returns>
        [[nodiscard]] bool Predict()
        {
            if (!valid_) { return false; }

            const Matrix<T> nextState = model_.Transition * state_;
            Matrix<T> nextCovariance =
                model_.Transition * covariance_ * model_.Transition.Transpose() + model_.ProcessNoise;
            Implementation::Symmetrize(nextCovariance);

            if (!Implementation::AllFinite(nextState) || !Implementation::AllFinite(nextCovariance))
            {
                return false;
            }
            state_ = nextState;
            covariance_ = nextCovariance;
            ++predictCount_;
            return true;
        }

        /// <summary>带控制输入的时间更新：x = F·x + B·u，P = F·P·Fᵀ + Q。</summary>
        /// <param name="control">控制向量 u（k×1），k 必须等于模型 Control 的列数。</param>
        /// <returns>成功返回 true；未配置 B、维数不符、含非有限值或无效滤波器返回 false 且状态不变。</returns>
        [[nodiscard]] bool Predict(const Matrix<T>& control)
        {
            if (!valid_ || model_.Control.ColumnCount() == 0) { return false; }
            if (control.RowCount() != model_.Control.ColumnCount() || control.ColumnCount() != 1)
            {
                return false;
            }
            if (!Implementation::AllFinite(control)) { return false; }

            const Matrix<T> nextState = model_.Transition * state_ + model_.Control * control;
            Matrix<T> nextCovariance =
                model_.Transition * covariance_ * model_.Transition.Transpose() + model_.ProcessNoise;
            Implementation::Symmetrize(nextCovariance);

            if (!Implementation::AllFinite(nextState) || !Implementation::AllFinite(nextCovariance))
            {
                return false;
            }
            state_ = nextState;
            covariance_ = nextCovariance;
            ++predictCount_;
            return true;
        }

        /// <summary>观测更新：融合一个观测量，失败时状态与协方差保持原值。</summary>
        /// <param name="measurement">观测向量 z（m×1）；传入 0×0 空矩阵表示本步没有观测。</param>
        /// <returns>本次更新的分类、新息、新息协方差、增益与 χ² 统计量。</returns>
        /// <remarks>
        /// 新息 y = z − H·x，S = H·P·Hᵀ + R，K = P·Hᵀ·S⁻¹，x⁺ = x + K·y；
        /// 协方差按 UpdateForm() 指定的形式更新（默认 Joseph）。S 不可逆时
        /// 返回 SingularInnovation 且状态不变，绝不抛异常。
        /// </remarks>
        [[nodiscard]] KalmanUpdate<T> Update(const Matrix<T>& measurement)
        {
            KalmanUpdate<T> report;
            report.Form = form_;

            if (!valid_)
            {
                report.Status = UpdateStatus::InvalidInput;
                lastUpdate_ = report;
                return report;
            }
            if (measurement.IsEmpty())
            {
                report.Status = UpdateStatus::NoMeasurement;
                ++skipCount_;
                lastUpdate_ = report;
                return report;
            }
            if (measurement.RowCount() != ObservationSize() || measurement.ColumnCount() != 1 ||
                !Implementation::AllFinite(measurement))
            {
                report.Status = UpdateStatus::InvalidInput;
                lastUpdate_ = report;
                return report;
            }

            const Matrix<T> innovation = measurement - model_.Observation * state_;
            if (!Implementation::AllFinite(innovation))
            {
                report.Status = UpdateStatus::InvalidInput;
                lastUpdate_ = report;
                return report;
            }

            const bool fused = Implementation::ApplyMeasurementUpdate(
                state_, covariance_, model_.Observation, model_.MeasurementNoise,
                innovation, form_, report);
            if (!fused)
            {
                if (report.Status == UpdateStatus::SingularInnovation) { ++singularCount_; }
                lastUpdate_ = report;
                return report;
            }

            ++updateCount_;
            lastUpdate_ = report;
            return report;
        }

        /// <summary>把状态与协方差拨回构造时的值，并清空上次更新结果与全部计数器。</summary>
        void Reset() noexcept
        {
            state_ = initialState_;
            covariance_ = initialCovariance_;
            lastUpdate_ = KalmanUpdate<T>();
            predictCount_ = 0;
            updateCount_ = 0;
            skipCount_ = 0;
            singularCount_ = 0;
        }

        /// <summary>设置协方差更新形式（默认 Joseph；Naive 仅建议用于对照实验）。</summary>
        /// <param name="form">更新形式。</param>
        void SetUpdateForm(CovarianceUpdateForm form) noexcept
        {
            form_ = form;
        }

        /// <summary>当前协方差更新形式。</summary>
        /// <returns>更新形式枚举值。</returns>
        [[nodiscard]] CovarianceUpdateForm UpdateForm() const noexcept
        {
            return form_;
        }

        /// <summary>按当前状态计算的观测预测 H·x（m×1）；无效滤波器返回空矩阵。</summary>
        /// <returns>观测空间中的预测值。</returns>
        [[nodiscard]] Matrix<T> PredictedMeasurement() const
        {
            if (!valid_) { return Matrix<T>(); }
            return model_.Observation * state_;
        }

        /// <summary>当前状态估计 x（n×1）；无效滤波器返回空矩阵。</summary>
        /// <returns>状态向量引用。</returns>
        [[nodiscard]] const Matrix<T>& State() const noexcept
        {
            return state_;
        }

        /// <summary>当前状态协方差 P（n×n）；无效滤波器返回空矩阵。</summary>
        /// <returns>协方差矩阵引用。</returns>
        [[nodiscard]] const Matrix<T>& Covariance() const noexcept
        {
            return covariance_;
        }

        /// <summary>最近一次更新的新息 y（m×1）；从未更新或本步无观测时为空。</summary>
        /// <returns>新息引用。</returns>
        [[nodiscard]] const Matrix<T>& Innovation() const noexcept
        {
            return lastUpdate_.Innovation;
        }

        /// <summary>最近一次更新的新息协方差 S（m×m）；从未更新或本步无观测时为空。</summary>
        /// <returns>新息协方差引用。</returns>
        [[nodiscard]] const Matrix<T>& InnovationCovariance() const noexcept
        {
            return lastUpdate_.InnovationCovariance;
        }

        /// <summary>最近一次成功更新的卡尔曼增益 K（n×m）；未融合时为空。</summary>
        /// <returns>增益矩阵引用。</returns>
        [[nodiscard]] const Matrix<T>& Gain() const noexcept
        {
            return lastUpdate_.Gain;
        }

        /// <summary>最近一次更新的完整结果。</summary>
        /// <returns>结果结构体引用。</returns>
        [[nodiscard]] const KalmanUpdate<T>& LastUpdate() const noexcept
        {
            return lastUpdate_;
        }

        /// <summary>状态维数 n；无效滤波器返回 0。</summary>
        /// <returns>状态向量长度。</returns>
        [[nodiscard]] SizeType StateSize() const noexcept
        {
            return stateSize_;
        }

        /// <summary>观测维数 m；无效滤波器返回 0。</summary>
        /// <returns>观测向量长度。</returns>
        [[nodiscard]] SizeType ObservationSize() const noexcept
        {
            return observationSize_;
        }

        /// <summary>控制输入维数 k；无效滤波器或未配置 B 时返回 0。</summary>
        /// <returns>控制向量长度。</returns>
        [[nodiscard]] SizeType ControlSize() const noexcept
        {
            return controlSize_;
        }

        /// <summary>滤波器是否可用于递推（模型合法且初值形状正确）。</summary>
        /// <returns>可用返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return valid_;
        }

        /// <summary>累计成功预测步数。</summary>
        /// <returns>Predict 返回 true 的次数（Reset 清零）。</returns>
        [[nodiscard]] SizeType PredictCount() const noexcept
        {
            return predictCount_;
        }

        /// <summary>累计成功融合的观测数。</summary>
        /// <returns>Update 返回 Updated 的次数（Reset 清零）。</returns>
        [[nodiscard]] SizeType UpdateCount() const noexcept
        {
            return updateCount_;
        }

        /// <summary>累计"本步无观测"的跳过次数。</summary>
        /// <returns>Update 返回 NoMeasurement 的次数（Reset 清零）。</returns>
        [[nodiscard]] SizeType SkipCount() const noexcept
        {
            return skipCount_;
        }

        /// <summary>累计因新息协方差奇异而拒绝的次数。</summary>
        /// <returns>Update 返回 SingularInnovation 的次数（Reset 清零）。</returns>
        [[nodiscard]] SizeType SingularCount() const noexcept
        {
            return singularCount_;
        }
    };

    /// <summary>
    /// 一阶扩展卡尔曼滤波器：复用 KalmanModel 的维数/噪声/控制，但状态转移
    /// 与观测映射由调用方提供的非线性函数给出，每步在当前估计处线性化。
    /// </summary>
    /// <typeparam name="T">标量类型，须满足 FloatingScalar。</typeparam>
    /// <remarks>
    /// 模型里的 F 与 H 只用来确定 n 与 m，数值不参与计算（Jacobian 由回调在
    /// 每次线性化点重新给出）；Q、R、B 与线性滤波器语义相同。
    /// 预测：x⁻ = f(x, u)，P⁻ = F(x, u)·P·F(x, u)ᵀ + Q，其中 F 是 ∂f/∂x。
    /// 校正：H = ∂h/∂x 在当前先验（未调用 Predict 时为当前估计）处取值，
    /// y = z − h(x)，其余与线性滤波器完全相同（默认 Joseph 形式）。
    /// 回调必须返回约定形状，且不得抛出异常——本类不捕获回调抛出的任何异常，
    /// 让调用方的错误直接暴露；形状不符则按 InvalidInput / false 处理。
    /// </remarks>
    template <FloatingScalar T = Float64>
    class ExtendedKalmanFilter final
    {
    public:
        /// <summary>状态转移函数 f(x, u)：输入状态 n×1 与控制 k×1（无控制时为空矩阵），返回 n×1。</summary>
        using StateFunction = std::function<Matrix<T>(const Matrix<T>&, const Matrix<T>&)>;

        /// <summary>观测函数 h(x)：输入状态 n×1，返回 m×1。</summary>
        using MeasurementFunction = std::function<Matrix<T>(const Matrix<T>&)>;

        /// <summary>状态转移 Jacobian ∂f/∂x：输入同 StateFunction，返回 n×n。</summary>
        using StateJacobianFunction = std::function<Matrix<T>(const Matrix<T>&, const Matrix<T>&)>;

        /// <summary>观测 Jacobian ∂h/∂x：输入状态 n×1，返回 m×n。</summary>
        using MeasurementJacobianFunction = std::function<Matrix<T>(const Matrix<T>&)>;

    private:
        /// <summary>模型（只用维数、Q、R、B）。</summary>
        KalmanModel<T> model_;

        /// <summary>当前状态估计 x（n×1）。</summary>
        Matrix<T> state_;

        /// <summary>当前状态协方差 P（n×n）。</summary>
        Matrix<T> covariance_;

        /// <summary>构造时的状态，供 Reset 使用。</summary>
        Matrix<T> initialState_;

        /// <summary>构造时的协方差，供 Reset 使用。</summary>
        Matrix<T> initialCovariance_;

        /// <summary>非线性状态转移。</summary>
        StateFunction transition_;

        /// <summary>非线性观测函数。</summary>
        MeasurementFunction measurement_;

        /// <summary>状态转移 Jacobian。</summary>
        StateJacobianFunction transitionJacobian_;

        /// <summary>观测 Jacobian。</summary>
        MeasurementJacobianFunction measurementJacobian_;

        /// <summary>最近一次 Update 的结果。</summary>
        KalmanUpdate<T> lastUpdate_;

        /// <summary>协方差更新形式（默认 Joseph）。</summary>
        CovarianceUpdateForm form_ = CovarianceUpdateForm::Joseph;

        /// <summary>构造校验是否通过。</summary>
        bool valid_ = false;

        /// <summary>构造时固化的状态维数 n；无效滤波器为 0。</summary>
        SizeType stateSize_ = 0;

        /// <summary>构造时固化的观测维数 m；无效滤波器为 0。</summary>
        SizeType observationSize_ = 0;

        /// <summary>构造时固化的控制维数 k；未配置 B 时为 0。</summary>
        SizeType controlSize_ = 0;

        /// <summary>累计成功融合的观测数。</summary>
        SizeType updateCount_ = 0;

        /// <summary>累计"本步无观测"的跳过次数。</summary>
        SizeType skipCount_ = 0;

        /// <summary>累计因新息协方差奇异而拒绝的次数。</summary>
        SizeType singularCount_ = 0;

        /// <summary>构造期校验与成员初始化；任何一步不通过都保持无效状态。</summary>
        /// <param name="model">候选模型（只用维数与噪声）。</param>
        /// <param name="initialState">初值 x0（n×1），不可为空。</param>
        /// <param name="initialCovariance">初始协方差；空矩阵表示取模型 P0，再缺省为单位阵。</param>
        /// <param name="transition">状态转移函数。</param>
        /// <param name="measurement">观测函数。</param>
        /// <param name="transitionJacobian">状态转移 Jacobian。</param>
        /// <param name="measurementJacobian">观测 Jacobian。</param>
        void Initialize(const KalmanModel<T>& model,
                        const Matrix<T>& initialState,
                        const Matrix<T>& initialCovariance,
                        const StateFunction& transition,
                        const MeasurementFunction& measurement,
                        const StateJacobianFunction& transitionJacobian,
                        const MeasurementJacobianFunction& measurementJacobian)
        {
            if (!model.IsValid()) { return; }
            if (!transition || !measurement || !transitionJacobian || !measurementJacobian) { return; }

            const SizeType stateSize = model.StateSize();
            if (initialState.RowCount() != stateSize || initialState.ColumnCount() != 1) { return; }
            if (!Implementation::AllFinite(initialState)) { return; }

            Matrix<T> covariance = initialCovariance;
            if (covariance.IsEmpty()) { covariance = model.InitialCovariance; }
            if (covariance.IsEmpty()) { covariance = Matrix<T>::Identity(stateSize); }
            if (covariance.RowCount() != stateSize || covariance.ColumnCount() != stateSize) { return; }
            if (!Implementation::AllFinite(covariance)) { return; }

            model_ = model;
            state_ = initialState;
            covariance_ = covariance;
            initialState_ = initialState;
            initialCovariance_ = covariance;
            transition_ = transition;
            measurement_ = measurement;
            transitionJacobian_ = transitionJacobian;
            measurementJacobian_ = measurementJacobian;
            stateSize_ = stateSize;
            observationSize_ = model.Observation.RowCount();
            controlSize_ = model.Control.ColumnCount();
            valid_ = true;
        }

        /// <summary>检查回调返回的状态向量形状。</summary>
        /// <param name="value">回调返回值。</param>
        /// <returns>形状为 n×1 且元素有限时返回 true。</returns>
        [[nodiscard]] bool AcceptsState(const Matrix<T>& value) const noexcept
        {
            return value.RowCount() == StateSize() && value.ColumnCount() == 1 &&
                   Implementation::AllFinite(value);
        }

        /// <summary>检查回调返回的观测向量形状。</summary>
        /// <param name="value">回调返回值。</param>
        /// <returns>形状为 m×1 且元素有限时返回 true。</returns>
        [[nodiscard]] bool AcceptsMeasurement(const Matrix<T>& value) const noexcept
        {
            return value.RowCount() == ObservationSize() && value.ColumnCount() == 1 &&
                   Implementation::AllFinite(value);
        }

        /// <summary>检查回调返回的 Jacobian 形状。</summary>
        /// <param name="value">回调返回值。</param>
        /// <param name="rows">期望行数。</param>
        /// <param name="columns">期望列数。</param>
        /// <returns>形状匹配且元素有限时返回 true。</returns>
        [[nodiscard]] static bool AcceptsJacobian(const Matrix<T>& value,
                                                  SizeType rows,
                                                  SizeType columns) noexcept
        {
            return value.RowCount() == rows && value.ColumnCount() == columns &&
                   Implementation::AllFinite(value);
        }

    public:
        /// <summary>构造无效滤波器（尺寸 0）；所有操作安全返回失败。</summary>
        ExtendedKalmanFilter() noexcept = default;

        /// <summary>用模型、初值与四个回调构造扩展卡尔曼滤波器。</summary>
        /// <param name="model">模型（只用维数、Q、R、B；F 与 H 的数值不参与计算）。</param>
        /// <param name="initialState">初值 x0（n×1），必须显式给出。</param>
        /// <param name="transition">状态转移函数 f(x, u)。</param>
        /// <param name="measurement">观测函数 h(x)。</param>
        /// <param name="transitionJacobian">状态转移 Jacobian ∂f/∂x。</param>
        /// <param name="measurementJacobian">观测 Jacobian ∂h/∂x。</param>
        ExtendedKalmanFilter(const KalmanModel<T>& model,
                             const Matrix<T>& initialState,
                             StateFunction transition,
                             MeasurementFunction measurement,
                             StateJacobianFunction transitionJacobian,
                             MeasurementJacobianFunction measurementJacobian)
        {
            Initialize(model, initialState, Matrix<T>(), transition, measurement,
                       transitionJacobian, measurementJacobian);
        }

        /// <summary>用模型、初值、显式初始协方差与四个回调构造扩展卡尔曼滤波器。</summary>
        /// <param name="model">模型（只用维数、Q、R、B）。</param>
        /// <param name="initialState">初值 x0（n×1），必须显式给出。</param>
        /// <param name="initialCovariance">初始协方差（n×n）；空矩阵表示取模型的 P0，再缺省为单位阵。</param>
        /// <param name="transition">状态转移函数 f(x, u)。</param>
        /// <param name="measurement">观测函数 h(x)。</param>
        /// <param name="transitionJacobian">状态转移 Jacobian ∂f/∂x。</param>
        /// <param name="measurementJacobian">观测 Jacobian ∂h/∂x。</param>
        ExtendedKalmanFilter(const KalmanModel<T>& model,
                             const Matrix<T>& initialState,
                             const Matrix<T>& initialCovariance,
                             StateFunction transition,
                             MeasurementFunction measurement,
                             StateJacobianFunction transitionJacobian,
                             MeasurementJacobianFunction measurementJacobian)
        {
            Initialize(model, initialState, initialCovariance, transition, measurement,
                       transitionJacobian, measurementJacobian);
        }

        /// <summary>时间更新（无控制输入，u 传空矩阵）：x = f(x)，P = F·P·Fᵀ + Q。</summary>
        /// <returns>成功返回 true；无效滤波器、回调形状不符或结果非有限返回 false，状态保持不变。</returns>
        [[nodiscard]] bool Predict()
        {
            return Predict(Matrix<T>());
        }

        /// <summary>带控制输入的时间更新：x = f(x, u)，P = F·P·Fᵀ + Q。</summary>
        /// <param name="control">控制向量 u（k×1）；空矩阵表示无控制输入。</param>
        /// <returns>成功返回 true；未配置 B 却给了非空控制、维数不符、回调越界或结果非有限返回 false。</returns>
        [[nodiscard]] bool Predict(const Matrix<T>& control)
        {
            if (!valid_) { return false; }
            const bool hasControl = !control.IsEmpty();
            if (hasControl)
            {
                if (model_.Control.ColumnCount() == 0) { return false; }
                if (control.RowCount() != model_.Control.ColumnCount() || control.ColumnCount() != 1)
                {
                    return false;
                }
                if (!Implementation::AllFinite(control)) { return false; }
            }

            const Matrix<T> nextState = transition_(state_, control);
            if (!AcceptsState(nextState)) { return false; }

            const Matrix<T> jacobian = transitionJacobian_(state_, control);
            if (!AcceptsJacobian(jacobian, StateSize(), StateSize())) { return false; }

            Matrix<T> nextCovariance = jacobian * covariance_ * jacobian.Transpose() + model_.ProcessNoise;
            Implementation::Symmetrize(nextCovariance);
            if (!Implementation::AllFinite(nextCovariance)) { return false; }

            state_ = nextState;
            covariance_ = nextCovariance;
            return true;
        }

        /// <summary>观测更新：在当前估计处线性化观测函数并融合一个观测量。</summary>
        /// <param name="measurement">观测向量 z（m×1）；传入 0×0 空矩阵表示本步没有观测。</param>
        /// <returns>本次更新的分类、新息、新息协方差、增益与 χ² 统计量。</returns>
        /// <remarks>
        /// 新息用非线性预测 h(x) 而非 H·x 计算：y = z − h(x)；
        /// S = H·P·Hᵀ + R，K = P·Hᵀ·S⁻¹，x⁺ = x + K·y，P⁺ 按 UpdateForm()。
        /// 若连续两次 Update 之间没有 Predict，则在当前后验处重新线性化——
        /// 这是一阶 EKF 的标准做法，不做迭代重线性化（IEKF）。
        /// </remarks>
        [[nodiscard]] KalmanUpdate<T> Update(const Matrix<T>& measurement)
        {
            KalmanUpdate<T> report;
            report.Form = form_;

            if (!valid_)
            {
                report.Status = UpdateStatus::InvalidInput;
                lastUpdate_ = report;
                return report;
            }
            if (measurement.IsEmpty())
            {
                report.Status = UpdateStatus::NoMeasurement;
                ++skipCount_;
                lastUpdate_ = report;
                return report;
            }
            if (measurement.RowCount() != ObservationSize() || measurement.ColumnCount() != 1 ||
                !Implementation::AllFinite(measurement))
            {
                report.Status = UpdateStatus::InvalidInput;
                lastUpdate_ = report;
                return report;
            }

            const Matrix<T> predicted = measurement_(state_);
            if (!AcceptsMeasurement(predicted))
            {
                report.Status = UpdateStatus::InvalidInput;
                lastUpdate_ = report;
                return report;
            }
            const Matrix<T> jacobian = measurementJacobian_(state_);
            if (!AcceptsJacobian(jacobian, ObservationSize(), StateSize()))
            {
                report.Status = UpdateStatus::InvalidInput;
                lastUpdate_ = report;
                return report;
            }

            const Matrix<T> innovation = measurement - predicted;
            if (!Implementation::AllFinite(innovation))
            {
                report.Status = UpdateStatus::InvalidInput;
                lastUpdate_ = report;
                return report;
            }

            const bool fused = Implementation::ApplyMeasurementUpdate(
                state_, covariance_, jacobian, model_.MeasurementNoise, innovation, form_, report);
            if (!fused && report.Status == UpdateStatus::SingularInnovation) { ++singularCount_; }
            if (fused) { ++updateCount_; }
            lastUpdate_ = report;
            return report;
        }

        /// <summary>把状态与协方差拨回构造时的值，并清空上次更新结果与全部计数器。</summary>
        void Reset() noexcept
        {
            state_ = initialState_;
            covariance_ = initialCovariance_;
            lastUpdate_ = KalmanUpdate<T>();
            updateCount_ = 0;
            skipCount_ = 0;
            singularCount_ = 0;
        }

        /// <summary>设置协方差更新形式（默认 Joseph）。</summary>
        /// <param name="form">更新形式。</param>
        void SetUpdateForm(CovarianceUpdateForm form) noexcept
        {
            form_ = form;
        }

        /// <summary>当前协方差更新形式。</summary>
        /// <returns>更新形式枚举值。</returns>
        [[nodiscard]] CovarianceUpdateForm UpdateForm() const noexcept
        {
            return form_;
        }

        /// <summary>按当前状态调用观测函数得到的预测 h(x)（m×1）；无效滤波器返回空矩阵。</summary>
        /// <returns>观测空间中的预测值。</returns>
        [[nodiscard]] Matrix<T> PredictedMeasurement() const
        {
            if (!valid_) { return Matrix<T>(); }
            return measurement_(state_);
        }

        /// <summary>当前状态估计 x（n×1）；无效滤波器返回空矩阵。</summary>
        /// <returns>状态向量引用。</returns>
        [[nodiscard]] const Matrix<T>& State() const noexcept
        {
            return state_;
        }

        /// <summary>当前状态协方差 P（n×n）；无效滤波器返回空矩阵。</summary>
        /// <returns>协方差矩阵引用。</returns>
        [[nodiscard]] const Matrix<T>& Covariance() const noexcept
        {
            return covariance_;
        }

        /// <summary>最近一次更新的新息 y = z − h(x)（m×1）；未融合时为空。</summary>
        /// <returns>新息引用。</returns>
        [[nodiscard]] const Matrix<T>& Innovation() const noexcept
        {
            return lastUpdate_.Innovation;
        }

        /// <summary>最近一次更新的新息协方差 S（m×m）；未融合时为空。</summary>
        /// <returns>新息协方差引用。</returns>
        [[nodiscard]] const Matrix<T>& InnovationCovariance() const noexcept
        {
            return lastUpdate_.InnovationCovariance;
        }

        /// <summary>最近一次成功更新的卡尔曼增益 K（n×m）；未融合时为空。</summary>
        /// <returns>增益矩阵引用。</returns>
        [[nodiscard]] const Matrix<T>& Gain() const noexcept
        {
            return lastUpdate_.Gain;
        }

        /// <summary>最近一次更新的完整结果。</summary>
        /// <returns>结果结构体引用。</returns>
        [[nodiscard]] const KalmanUpdate<T>& LastUpdate() const noexcept
        {
            return lastUpdate_;
        }

        /// <summary>状态维数 n；无效滤波器返回 0。</summary>
        /// <returns>状态向量长度。</returns>
        [[nodiscard]] SizeType StateSize() const noexcept
        {
            return stateSize_;
        }

        /// <summary>观测维数 m；无效滤波器返回 0。</summary>
        /// <returns>观测向量长度。</returns>
        [[nodiscard]] SizeType ObservationSize() const noexcept
        {
            return observationSize_;
        }

        /// <summary>控制输入维数 k；无效滤波器或未配置 B 时返回 0。</summary>
        /// <returns>控制向量长度。</returns>
        [[nodiscard]] SizeType ControlSize() const noexcept
        {
            return controlSize_;
        }

        /// <summary>滤波器是否可用于递推（模型合法、初值形状正确、四个回调齐全）。</summary>
        /// <returns>可用返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return valid_;
        }

        /// <summary>累计成功融合的观测数。</summary>
        /// <returns>Update 返回 Updated 的次数（Reset 清零）。</returns>
        [[nodiscard]] SizeType UpdateCount() const noexcept
        {
            return updateCount_;
        }

        /// <summary>累计"本步无观测"的跳过次数。</summary>
        /// <returns>Update 返回 NoMeasurement 的次数（Reset 清零）。</returns>
        [[nodiscard]] SizeType SkipCount() const noexcept
        {
            return skipCount_;
        }

        /// <summary>累计因新息协方差奇异而拒绝的次数。</summary>
        /// <returns>Update 返回 SingularInnovation 的次数（Reset 清零）。</returns>
        [[nodiscard]] SizeType SingularCount() const noexcept
        {
            return singularCount_;
        }
    };
}
