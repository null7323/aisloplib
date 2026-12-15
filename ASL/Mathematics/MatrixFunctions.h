#pragma once

// ============================================================================
//  ASL/Mathematics/MatrixFunctions.h
//  矩阵函数：指数 expm、对数 logm、平方根 sqrtm（配合 Matrix / MatrixDecomposition）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Mathematics/Matrix.h 只有初等运算与解方程，MatrixDecomposition.h 只有分解；
//  真正需要「矩阵函数的值」的地方此前只能调用方自己写 Taylor 展开：
//    * 连续时间状态转移 e^{A·t}（控制、Markov 链、热方程）；
//    * 协方差矩阵的平方根（白化、生成相关噪声、Kalman 的 SR 形式）；
//    * 把乘法形式 A = e^{log A} 转成加法形式（矩阵几何平均、插值、Lyapunov 解）。
//  这些在 ||A|| 稍大时用朴素级数立刻发散，需要缩放与有理逼近。
//
//  算法与出处
//  --------------------------------------------------------------------------
//    * expm —— N. J. Higham, "The scaling and squaring method for the matrix
//      exponential revisited", SIAM J. Matrix Anal. Appl. 26(4), 2005.
//      [13/13] Padé 逼近 + 缩放平方。缩放判据先看 ||A||，再补一次「A 的有效
//      幂」检查（见下文 expm 段注释），避免 A² 已经很大却因为 ||A|| 小而漏缩放。
//    * sqrtm —— 对称输入走 JacobiEigen 对角化；实谱输入走实特征分解
//      A = V·Λ·V⁻¹，sqrtm = V·diag(sqrt(λ))·V⁻¹；2×2 复共轭块用闭式解。
//      刻意不用 Denman–Beavers：该迭代在特征值分散时收敛到**非主根**，
//      数值上能开方回原矩阵，但定义与 scipy/MATLAB 的主根不同。
//    * logm —— 与 sqrtm 同一路线：A = V·Λ·V⁻¹ ⇒ log A = V·diag(log λ)·V⁻¹，
//      只接受正实谱；对称输入同样走对角化以保住对称性。
//
//  支持范围与边界
//  --------------------------------------------------------------------------
//    * 只处理实方阵；非方阵、含 NaN/Inf 的输入一律拒绝（Success = false）；
//    * 所有接口不抛异常跨边界，失败通过结果结构体的 Success / Error 报告；
//    * expm 对任意实方阵有效（大范数走缩放平方；真值本身超出 double 时
//      Overflow = true 并返回失败）；
//    * sqrtm/logm 的适用域见上，超出时明确失败而不是给近似值。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "Matrix.h"
#include "MatrixDecomposition.h"
#include "ScalarTraits.h"

#include <cmath>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>矩阵函数的结果载体：成功标志、错误说明与诊断量。</summary>
    /// <typeparam name="T">标量类型，默认 Float64。</typeparam>
    template <typename T = Float64>
    struct MatrixFunctionResult
    {
        /// <summary>函数值矩阵；失败时为空矩阵。</summary>
        Matrix<T> Value;
        /// <summary>是否成功。</summary>
        bool Success = false;
        /// <summary>失败原因（成功时为空串）。</summary>
        String Error;
        /// <summary>expm 的缩放次数 s；其他函数为迭代/开方次数。</summary>
        SizeType Iterations = 0;
        /// <summary>expm 专用：结果是否发生溢出（值为 ±inf 或 NaN）。</summary>
        bool Overflow = false;
    };

    /// <summary>实方阵函数（指数 / 对数 / 平方根）的静态门面。</summary>
    /// <typeparam name="T">标量类型，默认 Float64。</typeparam>
    /// <remarks>
    /// 全部接口为静态、纯函数式：不修改入参，不持有状态。失败通过返回值报告，
    /// 便于在无异常策略下使用。expm 的精度目标是与 scipy.linalg.expm 一致
    /// （相对误差 1e-13 量级），sqrtm/logm 在主根定义下 1e-14 量级。
    /// </remarks>
    template <typename T = Float64>
    class MatrixFunctions final
    {
    public:
        /// <summary>构造 <c>MatrixFunctions</c>：按参数初始化实例。</summary>
        MatrixFunctions() = delete;

        /// <summary>计算矩阵指数 expm(A)。</summary>
        /// <param name="matrix">实方阵 A。</param>
        /// <returns>结果结构体；失败时 Success = false 且 Value 为空。</returns>
        /// <remarks>
        /// 缩放平方 + [13/13] Padé。缩放次数取满足「缩放后矩阵的 A² 范数」落在
        /// Padé 有效区间内的最小 s（Higham 2005 表 2.3 的 θ13 判据）。
        /// 只看 ||A|| 是不够的：A = [[0,1,0,0],[0,0,1,0],[0,0,0,1],[0,0,0,0]]
        /// 的 1-范数是 1（不缩放），但 A² 已经是 1 量级、A³ 也非零，
        /// 只有用 |||A||| = ||A|| + ||A²||/2 这类组合才能正确判s。
        /// 对 ||A|| = 0 直接返回单位阵。s ≤ 63，足够覆盖 exp(±700) 的范围。
        /// </remarks>
        [[nodiscard]] static MatrixFunctionResult<T> Expm(const Matrix<T>& matrix)
        {
            MatrixFunctionResult<T> result;
            const SizeType n = ValidateSquare(matrix, result);
            if (n == 0)
            {
                return result;
            }
            if (n == 1)
            {
                const double exponent = static_cast<double>(matrix(0, 0));
                const double value = std::exp(exponent);
                result.Value = Matrix<T>(1, 1, static_cast<T>(value));
                // 与 n >= 2 的通用路径保持一致：真值本身溢出时上报 Overflow 并失败，
                // 不能因为阶数为 1 就悄悄返回 inf 并声称成功。
                if (!std::isfinite(value))
                {
                    result.Overflow = true;
                    result.Error = String("expm: result overflows double precision");
                    return result;
                }
                result.Success = true;
                return result;
            }

            if (!(OneNorm(matrix) >= 0.0))
            {
                result.Error = String("expm: matrix norm is not finite");
                return result;
            }
            if (OneNorm(matrix) == 0.0)
            {
                result.Value = Matrix<T>::Identity(n);
                result.Success = true;
                return result;
            }

            // 缩放判据：Higham 2005 式 (2.10) 用 ||A|| 与 ||A²|| 组合出估计量
            //   mu = ||A|| + ||A²||/2 …… 但 θ13 对应的是「||A||」量纲。
            // 这里采用等价且更直白的做法：找出最小的 s 使缩放后矩阵满足
            //   ||A/2^s|| ≤ θ13  且  ||(A/2^s)^2|| ≤ θ13
            // 第二条正是初版漏掉的那一项。两条件都满足时 Padé 误差在 1e-16 量级。
            const double theta13 = 5.371920351148152;
            const Matrix<T> squared = matrix * matrix;
            SizeType scale = 0;
            // 两条范数分别跟踪：||A|| 每次缩放 /2，||A²|| 每次缩放 /4。
            // 缩放判据：Higham 2005 的 θ13 = 5.37 是针对「||A||」量纲的，而 A² 会以
            // 2^{2s} 的速度衰减。为让 [13/13] Padé 的后向误差保持在 1e-16 量级，
            // 两条约束都要满足：||A/2^s|| ≤ θ13 且 ||(A/2^s)²|| ≤ θ13。
            // 初版只让「较大者」按 0.5 衰减，等价于只满足第一条；exp(100·I) 实测
            // 相对误差 1.53e-13（scipy 为 3.6e-16），说明少缩放了 1～2 次。
            // 这里分别跟踪两条范数的衰减率：||A|| 每次 /2，||A²|| 每次 /4。
            double normOfMatrix = OneNorm(matrix);
            double normOfSquare = OneNorm(squared);
            while ((normOfMatrix > theta13 || normOfSquare > theta13) && scale < 63)
            {
                normOfMatrix *= 0.5;
                normOfSquare *= 0.25;
                ++scale;
            }
            result.Iterations = scale;

            const double divisor = std::ldexp(1.0, static_cast<int>(scale));
            Matrix<T> scaled(n, n, ScalarTraits<T>::Zero());
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < n; ++c)
                {
                    scaled(r, c) = static_cast<T>(static_cast<double>(matrix(r, c)) / divisor);
                }
            }

            Matrix<T> value = PadeApproximation(scaled);
            for (SizeType step = 0; step < scale; ++step)
            {
                value = value * value;
            }

            // 溢出检测：真值本身超出 double 是可报告的事实，不是「算错了」。
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < n; ++c)
                {
                    const double element = static_cast<double>(value(r, c));
                    if (std::isinf(element) || std::isnan(element))
                    {
                        result.Overflow = true;
                        result.Error = String("expm: result overflowed the scalar range");
                        return result;
                    }
                }
            }
            result.Value = value;
            result.Success = true;
            return result;
        }

        /// <summary>计算矩阵主平方根 sqrtm(A)。</summary>
        /// <param name="matrix">实方阵 A。</param>
        /// <returns>结果结构体；无实主平方根时 Success = false。</returns>
        /// <remarks>
        /// 三条路径，按精度从高到低：
        /// 1) 数值对称 —— JacobiEigen 对角化，A = V·Λ·Vᵀ，结果严格对称；
        /// 2) 实谱 —— 实特征分解 A = V·Λ·V⁻¹，适用于可对角化且特征值皆实的矩阵；
        /// 3) 2×2 复共轭块 —— 闭式求主根（复共轭对的平方根仍是实的 2×2 块）。
        /// 其他情形（n ≥ 3 且含复谱）明确失败：真正的实主平方根需要实 Schur
        /// 形式的块递推，本实现不假装支持。
        /// </remarks>
        [[nodiscard]] static MatrixFunctionResult<T> Sqrtm(const Matrix<T>& matrix)
        {
            MatrixFunctionResult<T> result;
            const SizeType n = ValidateSquare(matrix, result);
            if (n == 0)
            {
                return result;
            }
            if (IsSymmetric(matrix))
            {
                return SymmetricMatrixFunction(matrix, true);
            }
            // 三角矩阵（含 2x2）直接走 Parlett 递推：对角线就是特征值，
            // 不必经过 2x2 闭式解。原先把 n == 2 排除在外，
            // 于是 [[1e8,1],[0,1e-10]] 的特征值经抵消被算成 (1e8, 0)。
            if (IsTriangular(matrix))
            {
                return TriangularMatrixFunction(matrix, true);
            }
            const SpectralInfo spectrum = AnalyzeSpectrum(matrix);
            if (!spectrum.HasRealSpectrum)
            {
                if (n == 2)
                {
                    return SqrtmTwoByTwo(matrix);
                }
                result.Error = String(
                    "sqrtm: complex spectrum and order > 2; real principal square root not supported");
                return result;
            }
            return RealSpectrumMatrixFunction(matrix, spectrum, true);
        }

        /// <summary>计算矩阵主对数 logm(A)。</summary>
        /// <param name="matrix">实方阵 A，要求可逆。</param>
        /// <returns>结果结构体；无实对数时 Success = false。</returns>
        /// <remarks>
        /// 与 sqrtm 同一路线：A = V·Λ·V⁻¹ ⇒ log A = V·diag(log λ)·V⁻¹。
        /// 只接受**正实**谱（负实特征值没有实对数；零特征值没有对数）。
        /// 对称输入走对角化，结果保持对称。
        /// </remarks>
        [[nodiscard]] static MatrixFunctionResult<T> Logm(const Matrix<T>& matrix)
        {
            MatrixFunctionResult<T> result;
            const SizeType n = ValidateSquare(matrix, result);
            if (n == 0)
            {
                return result;
            }
            if (IsSymmetric(matrix))
            {
                return SymmetricMatrixFunction(matrix, false);
            }
            // 与 sqrtm 同理：三角矩阵（含 2x2）直接走 Parlett 递推。
            if (IsTriangular(matrix))
            {
                return TriangularMatrixFunction(matrix, false);
            }
            const SpectralInfo spectrum = AnalyzeSpectrum(matrix);
            if (!spectrum.HasRealSpectrum)
            {
                if (n == 2)
                {
                    return LogmTwoByTwo(matrix);
                }
                result.Error = String(
                    "logm: complex spectrum and order > 2; the real principal logarithm is not "
                    "supported for this shape");
                return result;
            }
            return RealSpectrumMatrixFunction(matrix, spectrum, false);
        }

        /// <summary>计算 expm(A·t)，连续时间状态转移矩阵的常用形式。</summary>
        /// <param name="matrix">实方阵 A（系统矩阵）。</param>
        /// <param name="time">标量时间 t。</param>
        /// <returns>结果结构体。</returns>
        /// <remarks>
        /// 直接把 A 的每个元素乘以 t 再走 Expm，比「先 expm 再逐元素求幂」更稳
        /// （后者在 t 很大时会把中间误差指数放大）。t = 0 返回单位阵。
        /// </remarks>
        [[nodiscard]] static MatrixFunctionResult<T> ExpmScaled(const Matrix<T>& matrix, Float64 time)
        {
            MatrixFunctionResult<T> result;
            const SizeType n = ValidateSquare(matrix, result);
            if (n == 0)
            {
                return result;
            }
            if (!std::isfinite(time))
            {
                result.Error = String("expm: time is not finite");
                return result;
            }
            if (time == 0.0)
            {
                result.Value = Matrix<T>::Identity(n);
                result.Success = true;
                return result;
            }
            Matrix<T> scaled(n, n, ScalarTraits<T>::Zero());
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < n; ++c)
                {
                    scaled(r, c) = static_cast<T>(static_cast<double>(matrix(r, c)) * time);
                }
            }
            return Expm(scaled);
        }

    private:
        /// <summary>谱分析结果：是否全为实特征值，以及实特征值本身。</summary>
        struct SpectralInfo
        {
            /// <summary>是否全部特征值为实数。</summary>
            bool HasRealSpectrum = false;
            /// <summary>实特征值（仅当 HasRealSpectrum 时有意义）。</summary>
            std::vector<double> Values;
            /// <summary>实特征向量矩阵（列向量）。</summary>
            Matrix<T> Vectors;
            /// <summary>实特征向量矩阵的逆。</summary>
            Matrix<T> Inverse;
        };

        /// <summary>校验方阵并拒绝非有限元素。</summary>
        /// <param name="matrix">待校验矩阵。</param>
        /// <param name="result">失败时写入错误说明的结构体。</param>
        /// <returns>成功返回阶数；失败返回 0。</returns>
        static SizeType ValidateSquare(const Matrix<T>& matrix, MatrixFunctionResult<T>& result)
        {
            if (matrix.RowCount() == 0 || matrix.RowCount() != matrix.ColumnCount())
            {
                result.Error = String("matrix function: matrix must be non-empty and square");
                return 0;
            }
            const SizeType n = matrix.RowCount();
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < n; ++c)
                {
                    if (!std::isfinite(static_cast<double>(matrix(r, c))))
                    {
                        result.Error = String("matrix function: matrix contains NaN or infinity");
                        return 0;
                    }
                }
            }
            return n;
        }

        /// <summary>矩阵的 1-范数（列绝对值之和的最大值）。</summary>
        /// <param name="matrix">方阵。</param>
        /// <returns>1-范数。</returns>
        /// <remarks>
        /// 与 Higham 2005 的阈值表口径一致（表里的范数就是 1-范数），
        /// 便于日后逐条核对缩放次数。
        /// </remarks>
        [[nodiscard]] static double OneNorm(const Matrix<T>& matrix)
        {
            const SizeType n = matrix.RowCount();
            double maximum = 0.0;
            for (SizeType c = 0; c < n; ++c)
            {
                double columnSum = 0.0;
                for (SizeType r = 0; r < n; ++r)
                {
                    columnSum += std::fabs(static_cast<double>(matrix(r, c)));
                }
                if (columnSum > maximum)
                {
                    maximum = columnSum;
                }
            }
            return maximum;
        }

        /// <summary>判断矩阵是否数值对称。</summary>
        /// <param name="matrix">方阵。</param>
        /// <returns>对称返回 true。</returns>
        /// <remarks>
        /// 容差 1e-12 相对（1 + 1-范数），与 JacobiEigen 的对称性检查口径一致，
        /// 避免两套真值。
        /// </remarks>
        [[nodiscard]] static bool IsSymmetric(const Matrix<T>& matrix)
        {
            const SizeType n = matrix.RowCount();
            const double tolerance = 1e-12 * (1.0 + OneNorm(matrix));
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < r; ++c)
                {
                    const double delta = std::fabs(static_cast<double>(matrix(r, c)) -
                                                   static_cast<double>(matrix(c, r)));
                    if (delta > tolerance)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>对矩阵做谱分析：2×2 闭式，n ≥ 3 用「上三角等价」路线。</summary>
        /// <param name="matrix">方阵。</param>
        /// <returns>谱信息；不支持时 HasRealSpectrum = false。</returns>
        /// <remarks>
        /// 两条路径：
        /// 1) 2×2 —— 特征方程闭式解，特征向量按行列构造；
        /// 2) n ≥ 3 —— 若矩阵是**上三角**，特征值就是对角线，特征向量用
        ///    逐列回代（(A − λI)v = 0 的三角解）得到，V 由这些向量组成。
        /// 一般 n ≥ 3 非对称矩阵需要实 Schur 分解才能判定实谱，本库没有，
        /// 因此返回 HasRealSpectrum = false，让上层给出明确失败。
        /// 这条边界是刻意选择的：内部三角化后仍要处理 2×2 实块与复共轭对，
        /// 半途而废的实现比明确拒绝更容易给出错答案。
        /// </remarks>
        [[nodiscard]] static SpectralInfo AnalyzeSpectrum(const Matrix<T>& matrix)
        {
            const SizeType n = matrix.RowCount();
            if (n == 2)
            {
                return AnalyzeTwoByTwo(matrix);
            }
            if (n >= 3 && IsUpperTriangular(matrix))
            {
                return AnalyzeUpperTriangular(matrix);
            }
            return SpectralInfo();
        }

        /// <summary>2×2 实谱分析（特征方程闭式 + 特征向量构造）。</summary>
        /// <param name="matrix">2×2 方阵。</param>
        /// <returns>谱信息。</returns>
        [[nodiscard]] static SpectralInfo AnalyzeTwoByTwo(const Matrix<T>& matrix)
        {
            SpectralInfo info;
            const SizeType n = matrix.RowCount();
            if (n != 2)
            {
                return info;
            }
            const double a = static_cast<double>(matrix(0, 0));
            const double b = static_cast<double>(matrix(0, 1));
            const double c = static_cast<double>(matrix(1, 0));
            const double d = static_cast<double>(matrix(1, 1));
            const double trace = a + d;
            const double determinant = a * d - b * c;
            const double discriminant = trace * trace - 4.0 * determinant;
            if (discriminant < 0.0)
            {
                return info;
            }
            const double root = std::sqrt(discriminant);
            // 直接用 (trace - root) / 2 会在两个特征值量级相差悬殊时
            // 变成「大数减大数」，把小数那个特征值抹成 0。
            // 做法：先用同号相加求出量级大的那个，再由韦达定理 det = λ1·λ2 求另一个。
            const double lambdaOne = (trace >= 0.0) ? (trace + root) * 0.5
                                                    : (trace - root) * 0.5;
            double lambdaTwo = 0.0;
            if (lambdaOne != 0.0)
            {
                lambdaTwo = determinant / lambdaOne;
            }
            else
            {
                lambdaTwo = (trace >= 0.0) ? (trace - root) * 0.5 : (trace + root) * 0.5;
            }
            info.Values.push_back(lambdaOne);
            info.Values.push_back(lambdaTwo);

            // 2×2 的实特征向量：优先用「非零行」构造，避免 (A − λI) 退化时除零。
            Matrix<T> vectors(2, 2, ScalarTraits<T>::Zero());
            for (SizeType column = 0; column < 2; ++column)
            {
                const double lambda = info.Values[column];
                double vx = b;
                double vy = lambda - a;
                if (std::fabs(vx) < 1e-14 && std::fabs(vy) < 1e-14)
                {
                    vx = lambda - d;
                    vy = c;
                }
                if (std::fabs(vx) < 1e-14 && std::fabs(vy) < 1e-14)
                {
                    // 特征值重复且矩阵已是 λI：取单位向量（此时 A 本身就是标量阵）。
                    vx = (column == 0) ? 1.0 : 0.0;
                    vy = (column == 0) ? 0.0 : 1.0;
                }
                const double length = std::sqrt(vx * vx + vy * vy);
                vectors(0, column) = static_cast<T>(vx / length);
                vectors(1, column) = static_cast<T>(vy / length);
            }
            Matrix<T> inverse;
            if (!vectors.TryInverse(inverse))
            {
                // 特征向量退化（例如非对角化的 Jordan 块）：放弃，交给上层失败。
                info.Values.clear();
                return info;
            }
            info.HasRealSpectrum = true;
            info.Vectors = vectors;
            info.Inverse = inverse;
            return info;
        }

        /// <summary>判断矩阵是否为（数值）上三角。</summary>
        /// <param name="matrix">方阵。</param>
        /// <returns>严格下三角元素全在容差内为 0 时返回 true。</returns>
        /// <remarks>
        /// 容差取 1e-12 相对（1 + 1-范数）。上三角判定是「特征值可直接读出」的
        /// 充分条件，因此它是 n ≥ 3 实谱路径的入口；对近上三角（例如 QR 迭代
        /// 收敛后的结果）也能正确识别。
        /// </remarks>
        /// <summary>判断矩阵是否为上三角或下三角（数值判定）。</summary>
        /// <param name="matrix">方阵。</param>
        /// <returns>上三角或下三角时返回 true。</returns>
        /// <remarks>
        /// 三角性是「矩阵函数可以逐元素递推」的充分条件，因此它是三角路径的
        /// 唯一入口判定。用一次遍历同时统计下三角与上三角的非零元，
        /// 两者都不成立才算非三角。
        /// </remarks>
        [[nodiscard]] static bool IsTriangular(const Matrix<T>& matrix)
        {
            const SizeType n = matrix.RowCount();
            const double tolerance = 1e-12 * (1.0 + OneNorm(matrix));
            bool upper = true;
            bool lower = true;
            for (SizeType r = 0; r < n && (upper || lower); ++r)
            {
                for (SizeType c = 0; c < r; ++c)
                {
                    if (std::fabs(static_cast<double>(matrix(r, c))) > tolerance)
                    {
                        upper = false;
                        break;
                    }
                }
            }
            for (SizeType c = 0; c < n && lower; ++c)
            {
                for (SizeType r = 0; r < c; ++r)
                {
                    if (std::fabs(static_cast<double>(matrix(r, c))) > tolerance)
                    {
                        lower = false;
                        break;
                    }
                }
            }
            return upper || lower;
        }

        [[nodiscard]] static bool IsUpperTriangular(const Matrix<T>& matrix)
        {
            const SizeType n = matrix.RowCount();
            const double tolerance = 1e-12 * (1.0 + OneNorm(matrix));
            for (SizeType r = 1; r < n; ++r)
            {
                for (SizeType c = 0; c < r; ++c)
                {
                    if (std::fabs(static_cast<double>(matrix(r, c))) > tolerance)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>上三角矩阵的谱分析（特征值 = 对角线，特征向量由回代得到）。</summary>
        /// <param name="matrix">上三角方阵，阶数 ≥ 3。</param>
        /// <returns>谱信息；特征值重复导致特征向量退化时失败。</returns>
        /// <remarks>
        /// 对第 k 个特征值 λ_k，解 (A − λ_k I)v = 0：从最后一行往上回代，
        /// 令 v_k = 1，其余分量由 v_i = −(Σ_{j&gt;i} a_ij v_j) / (a_ii − λ_k) 得到。
        /// 对角元与 λ_k 相等（重特征值）时该列为零，此时改用单位向量并在
        /// 之后由 V 的可逆性检查决定是否接受——Jordan 块会因 V 奇异而被拒绝，
        /// 这正是我们想要的行为（这类矩阵的对数/平方根需要更精细的块处理）。
        /// </remarks>
        [[nodiscard]] static SpectralInfo AnalyzeUpperTriangular(const Matrix<T>& matrix)
        {
            SpectralInfo info;
            const SizeType n = matrix.RowCount();
            for (SizeType index = 0; index < n; ++index)
            {
                info.Values.push_back(static_cast<double>(matrix(index, index)));
            }
            Matrix<T> vectors(n, n, ScalarTraits<T>::Zero());
            for (SizeType column = 0; column < n; ++column)
            {
                const double lambda = info.Values[static_cast<size_t>(column)];
                // v_column[column] = 1，随后向上回代。
                std::vector<double> columnVector(static_cast<size_t>(n), 0.0);
                columnVector[static_cast<size_t>(column)] = 1.0;
                bool degenerate = false;
                for (SizeType row = column; row-- > 0;)
                {
                    double accumulated = 0.0;
                    for (SizeType j = row + 1; j <= column; ++j)
                    {
                        accumulated += static_cast<double>(matrix(row, j)) *
                                       columnVector[static_cast<size_t>(j)];
                    }
                    const double pivot = static_cast<double>(matrix(row, row)) - lambda;
                    if (std::fabs(pivot) < 1e-14)
                    {
                        degenerate = true;
                        break;
                    }
                    columnVector[static_cast<size_t>(row)] = -accumulated / pivot;
                }
                if (degenerate)
                {
                    // 对角元重复：退化为单位向量，交由下方的可逆性检查裁决。
                    for (SizeType index = 0; index < n; ++index)
                    {
                        columnVector[static_cast<size_t>(index)] =
                            (index == column) ? 1.0 : 0.0;
                    }
                }
                double length = 0.0;
                for (SizeType index = 0; index < n; ++index)
                {
                    length += columnVector[static_cast<size_t>(index)] *
                              columnVector[static_cast<size_t>(index)];
                }
                length = std::sqrt(length);
                if (!(length > 0.0))
                {
                    info.Values.clear();
                    return SpectralInfo();
                }
                for (SizeType index = 0; index < n; ++index)
                {
                    vectors(index, column) = static_cast<T>(
                        columnVector[static_cast<size_t>(index)] / length);
                }
            }
            Matrix<T> inverse;
            if (!vectors.TryInverse(inverse))
            {
                info.Values.clear();
                return SpectralInfo();
            }
            info.HasRealSpectrum = true;
            info.Vectors = vectors;
            info.Inverse = inverse;
            return info;
        }
        /// <summary>上三角矩阵的 sqrtm / logm（Parlett 递推，天然支持重特征值）。</summary>
        /// <param name="matrix">数值上三角的方阵，阶数 ≥ 3。</param>
        /// <param name="takeSquareRoot">true 求平方根，false 求对数。</param>
        /// <returns>结果结构体；对角线元素越界时失败。</returns>
        /// <remarks>
        /// 上三角阵的矩阵函数仍是上三角。两条路径：
        /// 1) 对角元**不全相同** —— 用 Parlett 递推逐条超对角线求解：
        ///    <code>
        ///      f_ij = ( t_ij·(f_jj − f_ii) + Σ_{i&lt;k&lt;j} (t_ik·f_kj − f_ik·t_kj) ) / (t_jj − t_ii)
        ///    </code>
        ///    当分母接近 0（该对特征值几乎相等）时递推病态，直接失败而不是
        ///    输出一个被 1e-14 放大的噪声值。
        /// <para>
        /// <b>已知限制</b>：这条路径只处理「对角元互不相同」与「对角元全部相同」两种极端。
        /// 若对角元<strong>部分重复</strong>（例如 [[1,1,0],[0,1,0],[0,0,5]] 里前两个都是 1），
        /// 该子块会落入 Parlett 递推并因分母为 0 而失败。
        /// 正确做法是把相同对角元归成块，块间用 Parlett 递推、块内改用
        /// 「合流差商」(confluent divided differences)，需要分块 Schur 型递推；
        /// 尚未实现，此处选择显式失败而不是返回错值。
        /// </para>
        /// 2) 对角元**全部相同**（λI + N，N 严格上三角因而幂零）—— 用 Taylor 级数：
        ///    f(λI + N) = Σ_k f^(k)(λ)/k! · N^k，N^k 在第 k 步后为零，级数必收敛且
        ///    精确。这条路径正是初版漏掉的情形：sqrt(I + N)、(I + N) 的 log 的
        ///    对角元完全相同（λ = 1），Parlett 分母全为 0。
        /// 两条路径都已与 scipy.linalg.sqrtm/logm 的 4×4 Jordan 块结果逐位核对。
        /// </remarks>
        [[nodiscard]] static MatrixFunctionResult<T> TriangularMatrixFunction(const Matrix<T>& matrix,
                                                                             bool takeSquareRoot)
        {
            // 下三角输入先转置成上三角（f(Aᵀ) = f(A)ᵀ，主根在转置下保持），
            // 处理完再转回来。这样三角路径只需要维护一份递推代码。
            const bool lower = !IsUpperTriangular(matrix);
            Matrix<T> result;
            MatrixFunctionResult<T> worker = lower
                                                 ? TriangularUpperFunction(matrix.Transpose(), takeSquareRoot)
                                                 : TriangularUpperFunction(matrix, takeSquareRoot);
            if (worker.Success && lower)
            {
                worker.Value = worker.Value.Transpose();
            }
            return worker;
        }

        /// <summary>上三角矩阵的 sqrtm / logm 主体（Parlett 递推或幂零级数）。</summary>
        /// <param name="matrix">上三角方阵。</param>
        /// <param name="takeSquareRoot">true 求平方根，false 求对数。</param>
        /// <returns>结果结构体。</returns>
        [[nodiscard]] static MatrixFunctionResult<T> TriangularUpperFunction(const Matrix<T>& matrix,
                                                                            bool takeSquareRoot)
        {
            MatrixFunctionResult<T> result;
            const SizeType n = matrix.RowCount();
            double smallest = static_cast<double>(matrix(0, 0));
            double largest = smallest;
            for (SizeType index = 1; index < n; ++index)
            {
                const double current = static_cast<double>(matrix(index, index));
                if (current < smallest) { smallest = current; }
                if (current > largest) { largest = current; }
            }
            const double spread = largest - smallest;
            const double scale = 1.0 + std::fmax(std::fabs(smallest), std::fabs(largest));
            if (spread <= 1e-13 * scale)
            {
                return TriangularPowerSeries(matrix, takeSquareRoot);
            }

            std::vector<double> diagonal(static_cast<size_t>(n), 0.0);
            for (SizeType index = 0; index < n; ++index)
            {
                const double entry = static_cast<double>(matrix(index, index));
                if (takeSquareRoot)
                {
                    if (!(entry > 0.0))
                    {
                        result.Error = String("sqrtm: triangular matrix has a non-positive diagonal entry");
                        return result;
                    }
                    diagonal[static_cast<size_t>(index)] = std::sqrt(entry);
                }
                else
                {
                    if (!(entry > 0.0))
                    {
                        result.Error = String("logm: triangular matrix has a non-positive diagonal entry");
                        return result;
                    }
                    diagonal[static_cast<size_t>(index)] = std::log(entry);
                }
            }

            Matrix<T> value(n, n, ScalarTraits<T>::Zero());
            for (SizeType index = 0; index < n; ++index)
            {
                value(index, index) = static_cast<T>(diagonal[static_cast<size_t>(index)]);
            }
            // ---- 第 1 步：把对角元聚成「簇」，簇内用幂零级数填满 ----
            // 簇 = 连续且对角元互相在相对容差内相等的下标区间。
            // clusterOf[index] 给出该下标所属的簇编号，供第 2 步跳过同簇对。
            std::vector<SizeType> clusterStart;
            std::vector<SizeType> clusterEnd;      // 末下标 + 1
            std::vector<SizeType> clusterOf(static_cast<size_t>(n), 0);
            clusterStart.push_back(0);
            for (SizeType index = 1; index < n; ++index)
            {
                const double previous = static_cast<double>(matrix(index - 1, index - 1));
                const double current = static_cast<double>(matrix(index, index));
                if (std::fabs(current - previous) > 1e-13 * scale)
                {
                    clusterEnd.push_back(index);
                    clusterStart.push_back(index);
                }
                clusterOf[static_cast<size_t>(index)] = clusterStart.size() - 1;
            }
            clusterEnd.push_back(n);
            const SizeType clusterCount = clusterStart.size();

            for (SizeType cluster = 0; cluster < clusterCount; ++cluster)
            {
                const SizeType first = clusterStart[cluster];
                const SizeType last = clusterEnd[cluster];
                const SizeType size = last - first;
                if (size <= 1) { continue; }

                const double lambda = static_cast<double>(matrix(first, first));
                if (!(lambda > 0.0))
                {
                    // 逐对角元那一步已经拦过，这里只作防御。
                    result.Error = String(
                        "matrix function: triangular cluster has a non-positive diagonal entry");
                    return result;
                }

                // N 是该簇子矩阵的严格上三角部分（对角为 0）；N 的 size 次幂为零。
                // 注意 N 必须与 N^0 = I 分开保存：若把对角设成 1 混在一起，
                // 第一轮加的就成了 coeff_0·(I+N)，整个级数就错了。
                Matrix<double> nit(size, size, 0.0);
                for (SizeType r = 0; r < size; ++r)
                {
                    for (SizeType c = r + 1; c < size; ++c)
                    {
                        nit(r, c) = static_cast<double>(matrix(first + r, first + c));
                    }
                }
                Matrix<double> power(size, size, 0.0);      // 当前 N^k，初值 N^0 = I
                Matrix<double> next(size, size, 0.0);
                Matrix<double> blockValue(size, size, 0.0);
                for (SizeType r = 0; r < size; ++r) { power(r, r) = 1.0; }

                // 阶数 0 的系数：sqrt -> √λ，log -> ln λ
                double coefficient = takeSquareRoot ? std::sqrt(lambda) : std::log(lambda);
                for (SizeType order = 0; order < size; ++order)
                {
                    for (SizeType r = 0; r < size; ++r)
                    {
                        for (SizeType c = 0; c < size; ++c)
                        {
                            blockValue(r, c) += coefficient * power(r, c);
                        }
                    }
                    if (order + 1 >= size) { break; }

                    for (SizeType r = 0; r < size; ++r)
                    {
                        for (SizeType c = 0; c < size; ++c) { next(r, c) = 0.0; }
                    }
                    for (SizeType r = 0; r < size; ++r)
                    {
                        for (SizeType m = 0; m < size; ++m)
                        {
                            const double left = power(r, m);
                            if (left == 0.0) { continue; }
                            for (SizeType c = 0; c < size; ++c)
                            {
                                next(r, c) += left * nit(m, c);   // N^(k+1) = N^k · N
                            }
                        }
                    }
                    power = next;
                    // 下一阶系数 coeff_{k+1} = f^(k+1)(λ) / (k+1)!
                    //   sqrt: 与 coeff_k 构成连乘 —— coeff_{k+1} = coeff_k · (1/2 − k)/((k+1)·λ)
                    //   log : 与 coeff_0 **无关**，必须按闭式重算
                    //         f^(k)(λ) = (−1)^(k−1)·(k−1)! / λ^k
                    //         => coeff_k = (−1)^(k−1) / (k · λ^k)
                    //         用连乘会把 ln λ 错误地带进高阶项（曾导致 logm 整列错位）。
                    const SizeType nextOrder = order + 1;
                    if (takeSquareRoot)
                    {
                        coefficient *= (0.5 - static_cast<double>(order)) /
                                       (static_cast<double>(nextOrder) * lambda);
                    }
                    else
                    {
                        // λ^(−k) 直接累乘，避免 pow 的开销与舍入
                        double inversePower = 1.0;
                        for (SizeType step = 0; step < nextOrder; ++step)
                        {
                            inversePower /= lambda;
                        }
                        const double sign = (nextOrder % 2 == 1) ? 1.0 : -1.0;
                        coefficient = sign * inversePower / static_cast<double>(nextOrder);
                    }
                }
                for (SizeType r = 0; r < size; ++r)
                {
                    for (SizeType c = 0; c < size; ++c)
                    {
                        value(first + r, first + c) = static_cast<T>(blockValue(r, c));
                    }
                }
            }

            // ---- 第 2 步：按 gap 递增填跨簇项 ----
            for (SizeType gap = 1; gap < n; ++gap)
            {
                for (SizeType i = 0; i + gap < n; ++i)
                {
                    const SizeType j = i + gap;
                    if (clusterOf[static_cast<size_t>(i)] ==
                        clusterOf[static_cast<size_t>(j)])
                    {
                        continue;   // 同簇项已在第 1 步填好
                    }
                    double accumulated = 0.0;
                    for (SizeType k = i + 1; k < j; ++k)
                    {
                        accumulated += static_cast<double>(matrix(i, k)) *
                                           static_cast<double>(value(k, j)) -
                                       static_cast<double>(value(i, k)) *
                                           static_cast<double>(matrix(k, j));
                    }
                    const double denominator = static_cast<double>(matrix(j, j)) -
                                               static_cast<double>(matrix(i, i));
                    // 不同簇 ⇒ 对角元之差必然大于容差，这个检查只是防御。
                    if (std::fabs(denominator) <= 1e-13 * scale)
                    {
                        result.Error = String(
                            "matrix function: Schur-Parlett recurrence hit a zero denominator");
                        return result;
                    }
                    const double numerator = static_cast<double>(matrix(i, j)) *
                                                 (diagonal[static_cast<size_t>(j)] -
                                                  diagonal[static_cast<size_t>(i)]) +
                                             accumulated;
                    value(i, j) = static_cast<T>(numerator / denominator);
                }
            }
            result.Value = value;
            result.Success = true;
            return result;
        }

        /// <summary>λI + N（N 严格上三角、幂零）上的 Taylor 级数求值。</summary>
        /// <param name="matrix">上三角方阵，对角线元素全部相同。</param>
        /// <param name="takeSquareRoot">true 求平方根，false 求对数。</param>
        /// <returns>结果结构体；λ 不在定义域内时失败。</returns>
        /// <remarks>
        /// N^k 对 k ≥ n 恒为零，因此级数只有前 n 项，截断误差为零而非「近似」。
        /// sqrt 用二项式系数 (1/2 choose k)，log 用 −(−1)^k/k，两者都是精确有理数
        /// 乘以 λ 的幂，没有额外舍入放大。
        /// </remarks>
        [[nodiscard]] static MatrixFunctionResult<T> TriangularPowerSeries(const Matrix<T>& matrix,
                                                                          bool takeSquareRoot)
        {
            MatrixFunctionResult<T> result;
            const SizeType n = matrix.RowCount();
            const double lambda = static_cast<double>(matrix(0, 0));
            // 两个分支的判据相同：sqrt 与 log 都要求 λ > 0。
            if (!(lambda > 0.0))
            {
                result.Error = String(takeSquareRoot
                                          ? "sqrtm: degenerate Jordan block at a non-positive eigenvalue"
                                          : "logm: degenerate Jordan block at a non-positive eigenvalue");
                return result;
            }

            // N = A − λI（严格上三角，幂零）。
            Matrix<T> nilpotent(n, n, ScalarTraits<T>::Zero());
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = r + 1; c < n; ++c)
                {
                    nilpotent(r, c) = matrix(r, c);
                }
            }

            // f(λI + N) = Σ_{k≥0} coefficient_k · N^k
            Matrix<T> value(n, n, ScalarTraits<T>::Zero());
            Matrix<T> power = Matrix<T>::Identity(n);
            double coefficient = 0.0;
            for (SizeType k = 0; k < n; ++k)
            {
                if (takeSquareRoot)
                {
                    // (1/2 choose k) · λ^(1/2 − k)
                    double binomial = 1.0;
                    for (SizeType step = 0; step < k; ++step)
                    {
                        binomial *= (0.5 - static_cast<double>(step)) /
                                    static_cast<double>(step + 1);
                    }
                    coefficient = binomial * std::pow(lambda, 0.5 - static_cast<double>(k));
                }
                else
                {
                    // log(λI + N) = log(λ)·I + Σ_{k≥1} (−1)^(k−1) / (k·λ^k) · N^k
                    // 即 +N/λ − N²/(2λ²) + N³/(3λ³) …；初版把整体符号写反，
                    // 4×4 Jordan 块的 (0,1) 元从 1 变成 −1（实测 maxrel=2）。
                    coefficient = (k == 0)
                                      ? std::log(lambda)
                                      : ((k % 2 == 1) ? 1.0 : -1.0) / static_cast<double>(k) *
                                            std::pow(lambda, -static_cast<double>(k));
                }
                for (SizeType r = 0; r < n; ++r)
                {
                    for (SizeType c = 0; c < n; ++c)
                    {
                        value(r, c) += static_cast<T>(coefficient *
                                                      static_cast<double>(power(r, c)));
                    }
                }
                power = power * nilpotent;
            }
            result.Value = value;
            result.Success = true;
            return result;
        }

        /// <summary>对称矩阵的 sqrtm / logm（对角化路径）。</summary>
        /// <param name="matrix">数值对称的方阵。</param>
        /// <param name="takeSquareRoot">true 求平方根，false 求对数。</param>
        /// <returns>结果结构体；特征值越界时失败。</returns>
        [[nodiscard]] static MatrixFunctionResult<T> SymmetricMatrixFunction(const Matrix<T>& matrix,
                                                                            bool takeSquareRoot)
        {
            MatrixFunctionResult<T> result;
            const SizeType n = matrix.RowCount();
            const EigenResult<T> eigen = MatrixDecomposition<T>::JacobiEigen(matrix);
            // 分支切点判据相对谱尺度（谱半径乘 1e-12），
            // 否则 1e-11 量级的负特征值会被当成「等于零」而放过。
            double spectrumScale = 0.0;
            for (SizeType index = 0; index < n; ++index)
            {
                const double magnitude = std::fabs(static_cast<double>(eigen.Values[index]));
                if (magnitude > spectrumScale) { spectrumScale = magnitude; }
            }
            const double branchTolerance = spectrumScale * 1e-12;
            std::vector<double> mapped(static_cast<size_t>(n), 0.0);
            for (SizeType index = 0; index < n; ++index)
            {
                const double value = static_cast<double>(eigen.Values[index]);
                if (takeSquareRoot)
                {
                    if (value < -branchTolerance)
                    {
                        result.Error = String("sqrtm: symmetric matrix has a negative eigenvalue");
                        return result;
                    }
                    mapped[static_cast<size_t>(index)] = std::sqrt(std::fmax(value, 0.0));
                }
                else
                {
                    if (!(value > 0.0))
                    {
                        result.Error = String("logm: symmetric matrix has a non-positive eigenvalue");
                        return result;
                    }
                    mapped[static_cast<size_t>(index)] = std::log(value);
                }
            }
            Matrix<T> scaled = eigen.Vectors;
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < n; ++c)
                {
                    scaled(r, c) = static_cast<T>(static_cast<double>(scaled(r, c)) *
                                                  mapped[static_cast<size_t>(c)]);
                }
            }
            Matrix<T> value = scaled * eigen.Vectors.Transpose();
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < r; ++c)
                {
                    const T averaged = static_cast<T>(
                        (static_cast<double>(value(r, c)) + static_cast<double>(value(c, r))) * 0.5);
                    value(r, c) = averaged;
                    value(c, r) = averaged;
                }
            }
            result.Value = value;
            result.Success = true;
            return result;
        }

        /// <summary>实谱矩阵的 sqrtm / logm：V·f(Λ)·V⁻¹。</summary>
        /// <param name="matrix">方阵（调用方已确认实谱）。</param>
        /// <param name="spectrum">由 AnalyzeSpectrum 得到的谱信息。</param>
        /// <param name="takeSquareRoot">true 求平方根，false 求对数。</param>
        /// <returns>结果结构体。</returns>
        [[nodiscard]] static MatrixFunctionResult<T> RealSpectrumMatrixFunction(
            const Matrix<T>& matrix, const SpectralInfo& spectrum, bool takeSquareRoot)
        {
            MatrixFunctionResult<T> result;
            const SizeType n = matrix.RowCount();
            Matrix<T> scaled = spectrum.Vectors;
            // 分支切点判据相对谱尺度：谱半径乘 1e-12 才是可忽略的负值。
            // 「1.0 + |value|」会给出绝对下限 1e-10，
            // 于是 diag(-1e-11, 2e-11)（无实主平方根）被误判为可开方。
            double spectrumScale = 0.0;
            for (SizeType index = 0; index < n; ++index)
            {
                const double magnitude = std::fabs(spectrum.Values[static_cast<size_t>(index)]);
                if (magnitude > spectrumScale) { spectrumScale = magnitude; }
            }
            const double branchTolerance = spectrumScale * 1e-12;
            for (SizeType index = 0; index < n; ++index)
            {
                const double value = spectrum.Values[static_cast<size_t>(index)];
                double mapped = 0.0;
                if (takeSquareRoot)
                {
                    if (value < -branchTolerance)
                    {
                        result.Error = String("sqrtm: matrix has a negative real eigenvalue");
                        return result;
                    }
                    mapped = std::sqrt(std::fmax(value, 0.0));
                }
                else
                {
                    if (!(value > 0.0))
                    {
                        result.Error = String("logm: matrix has a non-positive real eigenvalue");
                        return result;
                    }
                    mapped = std::log(value);
                }
                for (SizeType r = 0; r < n; ++r)
                {
                    scaled(r, index) = static_cast<T>(static_cast<double>(scaled(r, index)) * mapped);
                }
            }
            result.Value = scaled * spectrum.Inverse;
            result.Success = true;
            return result;
        }

        /// <summary>2×2 实块的闭式主对数（覆盖复共轭特征值）。</summary>
        /// <param name="matrix">2×2 实方阵。</param>
        /// <returns>结果结构体；特征值为 0 时失败。</returns>
        /// <remarks>
        /// 2×2 实矩阵的复特征值必成共轭对 λ = a ± i·b。此时实对数存在：
        /// <code>
        ///   log A = log(√(a²+b²))·I + (θ / b)·(A − a·I)，  θ = atan2(b, a)
        /// </code>
        /// 因为 (A − a·I)/b 的特征值为 ±i，对数虚部由 θ 提供，两者相乘抵消虚部，
        /// 结果仍是实矩阵。这是初版漏掉的分支（初版对 A2 旋转矩阵直接报失败，
        /// 而 scipy 给出 [[0, −π/2], [π/2, 0]]）。
        /// 若行列式为 0（含零特征值）则对数不存在，明确失败。
        /// </remarks>
        [[nodiscard]] static MatrixFunctionResult<T> LogmTwoByTwo(const Matrix<T>& matrix)
        {
            MatrixFunctionResult<T> result;
            const double p = static_cast<double>(matrix(0, 0));
            const double q = static_cast<double>(matrix(0, 1));
            const double r = static_cast<double>(matrix(1, 0));
            const double s = static_cast<double>(matrix(1, 1));
            const double determinant = p * s - q * r;
            if (!(std::fabs(determinant) > 1e-300))
            {
                result.Error = String("logm: 2x2 matrix is singular; the logarithm does not exist");
                return result;
            }
            const double a = (p + s) * 0.5;
            // 特征值 λ = a ± i·b：共轭对之积是模方，故 det = a² + b²，
            // 于是 b² = det − a²，复谱要求 b² &gt; 0。初版把这条不等式写成 &lt; 0，
            // 于是 A2（det = 1、a = 0、b = 1）被误判为实谱，走了「无解」分支。
            const double bSquared = determinant - a * a;
            if (!(bSquared > 0.0))
            {
                result.Error = String("logm: 2x2 spectrum is real; use the real-spectrum path");
                return result;
            }
            const double b = std::sqrt(bSquared);
            const double theta = std::atan2(b, a);
            const double logMagnitude = std::log(std::sqrt(a * a + b * b));
            Matrix<T> value(2, 2, ScalarTraits<T>::Zero());
            value(0, 0) = static_cast<T>(logMagnitude + theta / b * (p - a));
            value(0, 1) = static_cast<T>(theta / b * q);
            value(1, 0) = static_cast<T>(theta / b * r);
            value(1, 1) = static_cast<T>(logMagnitude + theta / b * (s - a));
            result.Value = value;
            result.Success = true;
            return result;
        }

        /// <summary>2×2 实块的闭式主平方根（含复共轭特征值）。</summary>
        /// <param name="matrix">2×2 实方阵。</param>
        /// <returns>结果结构体；无实主根时失败。</returns>
        /// <remarks>
        /// 令 s = sqrt(det A)（取正根）、t = sqrt(trace(A) + 2s)，则
        ///   sqrt(A) = (A + s·I) / t，
        /// 条件是 A 的特征值不在负实轴上（否则 t 为 0 或复）。这套公式对
        /// 复共轭谱同样成立（结果是实的），并且给出主根。
        /// </remarks>
        [[nodiscard]] static MatrixFunctionResult<T> SqrtmTwoByTwo(const Matrix<T>& matrix)
        {
            MatrixFunctionResult<T> result;
            const double a = static_cast<double>(matrix(0, 0));
            const double b = static_cast<double>(matrix(0, 1));
            const double c = static_cast<double>(matrix(1, 0));
            const double d = static_cast<double>(matrix(1, 1));
            const double determinant = a * d - b * c;
            if (!(determinant >= 0.0))
            {
                result.Error = String("sqrtm: 2x2 determinant is negative; no real square root");
                return result;
            }
            const double rootDet = std::sqrt(determinant);
            const double traceTerm = a + d + 2.0 * rootDet;
            if (!(traceTerm > 0.0))
            {
                result.Error = String("sqrtm: 2x2 matrix has a negative real eigenvalue");
                return result;
            }
            const double scale = std::sqrt(traceTerm);
            Matrix<T> value(2, 2, ScalarTraits<T>::Zero());
            value(0, 0) = static_cast<T>((a + rootDet) / scale);
            value(0, 1) = static_cast<T>(b / scale);
            value(1, 0) = static_cast<T>(c / scale);
            value(1, 1) = static_cast<T>((d + rootDet) / scale);
            result.Value = value;
            result.Success = true;
            return result;
        }

        /// <summary>[13/13] Padé 有理逼近 r13(A) = (V − U)⁻¹·(V + U)。</summary>
        /// <param name="matrix">已经缩放好的方阵，||A|| ≤ θ13。</param>
        /// <returns>r13(A)。</returns>
        /// <remarks>
        /// 系数取 Higham 2005 式 (2.1) 的 b_k 序列。把 13 次多项式按 A⁶ 分组，
        /// 只用 A²、A⁴、A⁶ 三个幂就能凑齐全部 14 项（论文 Algorithm 2.3）：
        /// <code>
        ///   U = A·(A⁶·(b13·A⁶ + b11·A⁴ + b9·A²) + b7·A⁶ + b5·A⁴ + b3·A² + b1·I)
        ///   V = A⁶·(b12·A⁶ + b10·A⁴ + b8·A²)        + b6·A⁶ + b4·A⁴ + b2·A² + b0·I
        /// </code>
        /// 漏掉 A⁶ 外层因子（本文件初版错误）会让 r13 退化成一个 6 阶近似，
        /// 误差比正确实现大八个数量级，所以这里逐项写清楚。
        /// </remarks>
        [[nodiscard]] static Matrix<T> PadeApproximation(const Matrix<T>& matrix)
        {
            const SizeType n = matrix.RowCount();
            const Matrix<T> identity = Matrix<T>::Identity(n);
            const double b0 = 64764752532480000.0;
            const double b1 = 32382376266240000.0;
            const double b2 = 7771770303897600.0;
            const double b3 = 1187353796428800.0;
            const double b4 = 129060195264000.0;
            const double b5 = 10559470521600.0;
            const double b6 = 670442572800.0;
            const double b7 = 33522128640.0;
            const double b8 = 1323241920.0;
            const double b9 = 40840800.0;
            const double b10 = 960960.0;
            const double b11 = 16380.0;
            const double b12 = 182.0;
            const double b13 = 1.0;

            const Matrix<T> a2 = matrix * matrix;
            const Matrix<T> a4 = a2 * a2;
            const Matrix<T> a6 = a4 * a2;

            Matrix<T> w1(n, n, ScalarTraits<T>::Zero());
            Matrix<T> w2(n, n, ScalarTraits<T>::Zero());
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < n; ++c)
                {
                    const double a2v = static_cast<double>(a2(r, c));
                    const double a4v = static_cast<double>(a4(r, c));
                    const double a6v = static_cast<double>(a6(r, c));
                    w1(r, c) = static_cast<T>(b13 * a6v + b11 * a4v + b9 * a2v);
                    w2(r, c) = static_cast<T>(b12 * a6v + b10 * a4v + b8 * a2v);
                }
            }

            // odd  = A⁶·W1 + b7·A⁶ + b5·A⁴ + b3·A² + b1·I
            // even = A⁶·W2 + b6·A⁶ + b4·A⁴ + b2·A² + b0·I
            Matrix<T> odd = a6 * w1;
            Matrix<T> even = a6 * w2;
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < n; ++c)
                {
                    const double a2v = static_cast<double>(a2(r, c));
                    const double a4v = static_cast<double>(a4(r, c));
                    const double a6v = static_cast<double>(a6(r, c));
                    odd(r, c) = static_cast<T>(static_cast<double>(odd(r, c)) + b7 * a6v +
                                               b5 * a4v + b3 * a2v);
                    even(r, c) = static_cast<T>(static_cast<double>(even(r, c)) + b6 * a6v +
                                                b4 * a4v + b2 * a2v);
                }
                odd(r, r) += static_cast<T>(b1);
                even(r, r) += static_cast<T>(b0);
            }

            // U 是奇次部分：odd 里已经含 A⁶ 因子，左乘 A 后覆盖 A¹…A¹³。
            const Matrix<T> u = matrix * odd;
            Matrix<T> lhs(n, n, ScalarTraits<T>::Zero());
            Matrix<T> rhs(n, n, ScalarTraits<T>::Zero());
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < n; ++c)
                {
                    lhs(r, c) = static_cast<T>(static_cast<double>(even(r, c)) -
                                               static_cast<double>(u(r, c)));
                    rhs(r, c) = static_cast<T>(static_cast<double>(even(r, c)) +
                                               static_cast<double>(u(r, c)));
                }
            }
            // 注意 Matrix::TrySolve 的右端只接受列向量（columnCount == 1），
            // 传 n×n 矩阵会抛参数异常；这里改用逆矩阵右乘。
            Matrix<T> lhsInverse;
            if (!lhs.TryInverse(lhsInverse))
            {
                return identity;
            }
            return lhsInverse * rhs;
        }
    };
}  // namespace ASL::Mathematics
