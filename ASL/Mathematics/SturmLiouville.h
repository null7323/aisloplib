#pragma once

// ============================================================================
//  ASL/Mathematics/SturmLiouville.h
//  Mathematics —— 一维 Sturm–Liouville 特征值问题（Dirichlet 边界）
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  求 `-(p(x) y')' + q(x) y = λ w(x) y`，`a < x < b`，`y(a) = y(b) = 0`
//  的前 k 个最小特征值 λ 与对应特征函数 y（在内部格点上的采样）。
//  要求 p(x) > 0、w(x) > 0（问题椭圆、权重正定）。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  1. 用**守恒型有限差分**离散 `-(p y')'`：在半格点取 `p_{i±1/2}`，
//     得到对称三对角矩阵；q 加对角、w 作质量矩阵。这样离散保持算子的
//     对称性（自伴），特征值恒为实数，可直接复用 Jacobi 特征分解。
//  2. 权重 w≠1 时是广义特征值问题 `A y = λ W y`。做对称化
//     `B = W^{-1/2} A W^{-1/2}`、`z = W^{1/2} y` 转成标准对称问题，
//     复用 `MatrixDecomposition::JacobiEigen`，再 `y = W^{-1/2} z` 还原。
//  3. Jacobi 求**全谱**（O(N³)），因此本实现定位于中小网格（N ≤ 数百），
//     与"教学 / 中等精度工程计算"匹配；超大网格应改用 Lanczos/Sturm 二分。
//     特征向量按"最大绝对值分量归一化为 +1"输出，便于与解析解比形状。
//  4. 刻意不依赖 BoundaryValue.h：那是初/边值"求 y"，这里是"求谱"，
//     两者离散思路相近但API语义不同，分头文件保持聚合头可按需包含。
//
//  与其他模块的边界
//  --------------------------------------------------------------------------
//  * 依赖 Matrix / MatrixDecomposition::JacobiEigen / ScalarTraits（同 Mathematics 门类）；
//  * 与 BoundaryValue.h 并列：BVP 指定边界值求唯一解，这里齐次边界只在离散谱上有非零解；
//  * 纯 CPU、header-only、无平台分支。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "Matrix.h"
#include "MatrixDecomposition.h"
#include "ScalarTraits.h"

#include <cmath>
#include <type_traits>
#include <utility>

namespace ASL::Mathematics
{
    /// <summary>Sturm–Liouville 问题的求解结果。</summary>
    /// <typeparam name="T">标量类型（浮点）。</typeparam>
    template <typename T>
    struct SturmSolution
    {
        /// <summary>内部格点坐标（不含两端，共 GridPoints 个）。</summary>
        Collections::List<T> Grid;
        /// <summary>最小的 EigenCount 个特征值（升序）。</summary>
        Collections::List<T> EigenValues;
        /// <summary>特征向量矩阵：第 j 列对应 EigenValues[j]，按最大分量归一化。</summary>
        Matrix<T> EigenVectors;
        /// <summary>Jacobi 分解实际扫描轮数。</summary>
        SizeType Sweeps = 0;
    };

    /// <summary>求解一维 Sturm–Liouville 特征值问题（Dirichlet 边界）。</summary>
    /// <typeparam name="TP">p(x) 可调用对象（需 &gt; 0）。</typeparam>
    /// <typeparam name="TQ">q(x) 可调用对象。</typeparam>
    /// <typeparam name="TW">w(x) 可调用对象（需 &gt; 0）。</typeparam>
    /// <typeparam name="T">标量类型（浮点）。</typeparam>
    /// <param name="p">刚度系数 p(x)。</param>
    /// <param name="q">势项 q(x)。</param>
    /// <param name="w">权重 w(x)。</param>
    /// <param name="a">左端点。</param>
    /// <param name="b">右端点，须大于 a。</param>
    /// <param name="gridPoints">内部格点数 N（端点另计，须 ≥ 2）。</param>
    /// <param name="eigenCount">要求的最小特征值个数（1..N）。</param>
    /// <param name="maxSweeps">Jacobi 最大扫描轮数。</param>
    /// <returns>特征值（升序）、特征向量与网格。</returns>
    /// <remarks>
    /// `w=1` 时就是标准问题 `-y'' = λ y`；`[0, π]` 上解析谱为 `λₙ = n²`，
    /// `[0, L]` 上为 `λₙ = (nπ/L)²`。特征向量按最大绝对值分量归一化为 +1，
    /// 与解析解（如 sin(nπx/L)）直接比形状即可。
    /// </remarks>
    template <typename TP, typename TQ, typename TW, typename T>
    [[nodiscard]] SturmSolution<T> SolveSturmLiouville(
        TP&& p, TQ&& q, TW&& w,
        T a, T b, SizeType gridPoints, SizeType eigenCount,
        SizeType maxSweeps = 100)
    {
        static_assert(std::is_floating_point_v<T>,
                      "SolveSturmLiouville requires a floating-point type.");
        if (!(b > a))
        {
            Runtime::ThrowHelpers::ThrowArgument("Right endpoint must exceed left endpoint.", "b");
        }
        if (gridPoints < 2)
        {
            Runtime::ThrowHelpers::ThrowArgument("At least two interior grid points are required.",
                                                "gridPoints");
        }
        if (eigenCount == 0 || eigenCount > gridPoints)
        {
            Runtime::ThrowHelpers::ThrowArgumentOutOfRange("eigenCount");
        }

        const T h = (b - a) / static_cast<T>(gridPoints + 1);
        const T invH2 = T(1) / (h * h);

        // 构造对称矩阵 B = W^{-1/2} A W^{-1/2}。
        // A 的对角 = (p_{i+1/2}+p_{i-1/2})/h² + q_i，
        // A 的相邻 = -p_{i±1/2}/h²；W = diag(w_i)。
        Matrix<T> matrix(gridPoints, gridPoints, ScalarTraits<T>::Zero());
        std::vector<T> sqrtW(gridPoints);
        for (SizeType i = 0; i < gridPoints; ++i)
        {
            const T x = a + h * static_cast<T>(i + 1);
            const T wi = w(x);
            if (!(wi > T(0)) || !std::isfinite(wi))
            {
                Runtime::ThrowHelpers::ThrowArgument("w(x) must be positive and finite.", "w");
            }
            sqrtW[i] = std::sqrt(wi);
        }
        for (SizeType i = 0; i < gridPoints; ++i)
        {
            const T x = a + h * static_cast<T>(i + 1);
            const T pLeft = p(a + h * static_cast<T>(i) + h / T(2));
            const T pRight = p(a + h * static_cast<T>(i + 1) + h / T(2));
            if (!(pLeft > T(0)) || !(pRight > T(0)) || !std::isfinite(pLeft) ||
                !std::isfinite(pRight))
            {
                Runtime::ThrowHelpers::ThrowArgument("p(x) must be positive and finite.", "p");
            }
            const T diagonal = (pLeft + pRight) * invH2 + q(x);
            matrix(i, i) = diagonal / (sqrtW[i] * sqrtW[i]);
            if (i + 1 < gridPoints)
            {
                const T off = -pRight * invH2 / (sqrtW[i] * sqrtW[i + 1]);
                matrix(i, i + 1) = off;
                matrix(i + 1, i) = off;   // 对称
            }
        }

        const EigenResult<T> eig =
            MatrixDecomposition<T>::JacobiEigen(matrix, maxSweeps);

        SturmSolution<T> solution;
        solution.Sweeps = eig.Sweeps;
        solution.Grid.Reserve(gridPoints);
        for (SizeType i = 0; i < gridPoints; ++i)
        {
            solution.Grid.Add(a + h * static_cast<T>(i + 1));
        }
        solution.EigenVectors = Matrix<T>(gridPoints, eigenCount, ScalarTraits<T>::Zero());

        // eig.Values 降序；最小的 eigenCount 个在尾部，取出后反转为升序。
        for (SizeType k = 0; k < eigenCount; ++k)
        {
            const SizeType sourceColumn = eig.Values.Count() - 1 - k;
            solution.EigenValues.Add(eig.Values[sourceColumn]);

            T maxAbs = ScalarTraits<T>::Zero();
            std::vector<T> y(gridPoints);
            for (SizeType i = 0; i < gridPoints; ++i)
            {
                y[i] = eig.Vectors(i, sourceColumn) / sqrtW[i];   // z = W^{1/2} y ⇒ y = W^{-1/2} z
                const T magnitude = ScalarTraits<T>::Abs(y[i]);
                if (magnitude > maxAbs) { maxAbs = magnitude; }
            }
            const T column = k;
            if (maxAbs > ScalarTraits<T>::Zero())
            {
                for (SizeType i = 0; i < gridPoints; ++i)
                {
                    solution.EigenVectors(i, column) = y[i] / maxAbs;
                }
            }
        }
        return solution;
    }
}  // namespace ASL::Mathematics
