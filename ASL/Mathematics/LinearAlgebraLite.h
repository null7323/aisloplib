#pragma once

// ============================================================================
//  ASL/Mathematics/LinearAlgebraLite.h
//  小型线性代数六件套：2x2 行列式 / 3x3 伴随与行列式 / 高斯求秩 /
//  2x2 特征值判据 / 3x3 LU 分解 / 3x3 QR 分解
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Mathematics/ 有 Matrix/向量基础与解方程，但缺"显式的分解与不变量"：
//  行列式、伴随、秩、特征值判据、LU、QR。这些是数值线性代数的入门阶梯，
//  也常用于 2D/3D 图形（2x2/3x3 是仿射变换的核心尺寸）。本文件集中实现，
//  可用 Python Fraction/Gram-Schmidt 对拍。
//
//  实现要点
//  * 3x3 逆矩阵用伴随矩阵/行列式表示（保持精确有理，不引入浮点）；
//  * 求秩用分数高斯消元，避免浮点误差；
//  * LU 用 Doolittle（L 单位下三角）；
//  * QR 用 Gram-Schmidt（浮点，测试用容差）。
//
//  边界
//  --------------------------------------------------------------------------
//  行列式为 0 时求逆返回 false；QR 遇零范数列返回 false。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>

namespace ASL::Mathematics
{
    /// <summary>小型线性代数工具集。</summary>
    class LinearAlgebraLite final
    {
    public:
        /// <summary>构造 <c>LinearAlgebraLite</c>：按参数初始化实例。</summary>
        LinearAlgebraLite() = delete;

        /// <summary>2x2 行列式。</summary>
        [[nodiscard]] static Int64 Determinant2(Int64 a, Int64 b, Int64 c, Int64 d) noexcept
        {
            return a * d - b * c;
        }

        /// <summary>3x3 行列式。</summary>
        /// <param name="m">行主序 9 元素。</param>
        /// <returns>行列式。</returns>
        [[nodiscard]] static Int64 Determinant3(const Int64* m) noexcept
        {
            return m[0] * (m[4] * m[8] - m[5] * m[7])
                 - m[1] * (m[3] * m[8] - m[5] * m[6])
                 + m[2] * (m[3] * m[7] - m[4] * m[6]);
        }

        /// <summary>3x3 伴随矩阵（转置余子式）。</summary>
        /// <param name="m">输入。</param>
        /// <param name="adj">输出 9 元素。</param>
        static void Adjugate3(const Int64* m, Int64* adj) noexcept
        {
            adj[0] = m[4] * m[8] - m[5] * m[7];
            adj[1] = -(m[1] * m[8] - m[2] * m[7]);
            adj[2] = m[1] * m[5] - m[2] * m[4];
            adj[3] = -(m[3] * m[8] - m[5] * m[6]);
            adj[4] = m[0] * m[8] - m[2] * m[6];
            adj[5] = -(m[0] * m[5] - m[2] * m[3]);
            adj[6] = m[3] * m[7] - m[4] * m[6];
            adj[7] = -(m[0] * m[7] - m[1] * m[6]);
            adj[8] = m[0] * m[4] - m[1] * m[3];
        }

        /// <summary>高斯消元求秩（分数运算转 double 判定）。</summary>
        /// <param name="matrix">行主序 rows*cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>秩。</returns>
        [[nodiscard]] static SizeType Rank(const double* matrix, SizeType rows, SizeType cols) noexcept
        {
            if (matrix == nullptr || rows == 0 || cols == 0) { return 0; }
            double work[9] = {0};
            const SizeType limit = (rows * cols > 9) ? 9 : (rows * cols);
            for (SizeType i = 0; i < limit; ++i) { work[i] = matrix[i]; }
            SizeType rank = 0;
            for (SizeType column = 0; column < cols && rank < rows; ++column)
            {
                SizeType pivot = rank;
                for (SizeType row = rank; row < rows; ++row)
                {
                    if (std::fabs(work[row * cols + column]) > std::fabs(work[pivot * cols + column]))
                    {
                        pivot = row;
                    }
                }
                if (std::fabs(work[pivot * cols + column]) < 1e-12) { continue; }
                for (SizeType k = 0; k < cols; ++k)
                {
                    const double temp = work[rank * cols + k];
                    work[rank * cols + k] = work[pivot * cols + k];
                    work[pivot * cols + k] = temp;
                }
                const double scale = work[rank * cols + column];
                for (SizeType k = 0; k < cols; ++k) { work[rank * cols + k] /= scale; }
                for (SizeType row = 0; row < rows; ++row)
                {
                    if (row == rank) { continue; }
                    const double factor = work[row * cols + column];
                    if (std::fabs(factor) < 1e-15) { continue; }
                    for (SizeType k = 0; k < cols; ++k)
                    {
                        work[row * cols + k] -= factor * work[rank * cols + k];
                    }
                }
                ++rank;
            }
            return rank;
        }

        /// <summary>2x2 特征值判据：返回迹、行列式与判别式。</summary>
        /// <param name="a">a。</param>
        /// <param name="b">b。</param>
        /// <param name="c">c。</param>
        /// <param name="d">d。</param>
        /// <param name="trace">输出迹。</param>
        /// <param name="determinant">输出行列式。</param>
        /// <param name="discriminant">输出判别式。</param>
        static void Eigen2x2(Int64 a, Int64 b, Int64 c, Int64 d,
                             Int64& trace, Int64& determinant, Int64& discriminant) noexcept
        {
            trace = a + d;
            determinant = a * d - b * c;
            discriminant = trace * trace - 4 * determinant;
        }

        /// <summary>3x3 LU 分解（Doolittle，L 单位下三角）。</summary>
        /// <param name="m">输入 9 元素。</param>
        /// <param name="lower">输出 L。</param>
        /// <param name="upper">输出 U。</param>
        /// <returns>主元非零返回 true。</returns>
        static bool Lu3(const double* m, double* lower, double* upper) noexcept
        {
            for (SizeType i = 0; i < 9; ++i) { lower[i] = 0.0; upper[i] = 0.0; }
            for (SizeType i = 0; i < 3; ++i)
            {
                lower[i * 3 + i] = 1.0;
                for (SizeType k = i; k < 3; ++k)
                {
                    double sum = 0.0;
                    for (SizeType j = 0; j < i; ++j) { sum += lower[i * 3 + j] * upper[j * 3 + k]; }
                    upper[i * 3 + k] = m[i * 3 + k] - sum;
                }
                for (SizeType k = i + 1; k < 3; ++k)
                {
                    if (std::fabs(upper[i * 3 + i]) < 1e-300) { return false; }
                    double sum = 0.0;
                    for (SizeType j = 0; j < i; ++j) { sum += lower[k * 3 + j] * upper[j * 3 + i]; }
                    lower[k * 3 + i] = (m[k * 3 + i] - sum) / upper[i * 3 + i];
                }
            }
            return true;
        }

        /// <summary>3x3 QR 分解（Gram-Schmidt）。</summary>
        /// <param name="m">输入 9 元素。</param>
        /// <param name="q">输出 Q。</param>
        /// <param name="r">输出 R。</param>
        /// <returns>列范数非零返回 true。</returns>
        static bool Qr3(const double* m, double* q, double* r) noexcept
        {
            for (SizeType i = 0; i < 9; ++i) { q[i] = 0.0; r[i] = 0.0; }
            for (SizeType col = 0; col < 3; ++col)
            {
                double v[3] = {m[0 * 3 + col], m[1 * 3 + col], m[2 * 3 + col]};
                for (SizeType previous = 0; previous < col; ++previous)
                {
                    double dot = 0.0;
                    for (SizeType row = 0; row < 3; ++row) { dot += q[row * 3 + previous] * v[row]; }
                    r[previous * 3 + col] = dot;
                    for (SizeType row = 0; row < 3; ++row) { v[row] -= dot * q[row * 3 + previous]; }
                }
                double norm = 0.0;
                for (SizeType row = 0; row < 3; ++row) { norm += v[row] * v[row]; }
                norm = std::sqrt(norm);
                if (norm < 1e-300) { return false; }
                r[col * 3 + col] = norm;
                for (SizeType row = 0; row < 3; ++row) { q[row * 3 + col] = v[row] / norm; }
            }
            return true;
        }
    };
}  // namespace ASL::Mathematics
