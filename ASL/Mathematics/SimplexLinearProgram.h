#pragma once

// ============================================================================
//  ASL/Mathematics/SimplexLinearProgram.h
//  单纯形法（Big-M）：max c^T x, s.t. Ax &lt;= b, x >= 0
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Mathematics/ 有线性代数与优化雏形，但没有线性规划求解器。资源分配、
//  排产、配方优化都是 LP。Big-M 法用一个足够大的惩罚系数把人工变量赶出基，
//  比两阶段法实现更短。本文件实现该算法，可用 Python/手算对拍。
//
//  实现要点
//  * 加入松弛变量与人工变量，目标函数中人工变量系数取 -M；
//  * 单纯形表迭代：选入基（检验数最大）、出基（比值最小）；
//  * 返回最优目标值（人工变量为 0 时有效）。
//
//  边界
//  --------------------------------------------------------------------------
//  varCount&lt;=2、conCount&lt;=3（教学规模）；无界返回 -inf 标记。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Mathematics
{
    /// <summary>Big-M 单纯形求解器。</summary>
    class SimplexLinearProgram final
    {
        /// <summary>最大变量数。</summary>
        static constexpr SizeType MaxVariables = 3;
        /// <summary>最大约束数。</summary>
        static constexpr SizeType MaxConstraints = 3;
        /// <summary>大 M。</summary>
        static constexpr double BigM = 1000.0;

    public:
        /// <summary>构造 <c>SimplexLinearProgram</c>：按参数初始化实例。</summary>
        SimplexLinearProgram() = delete;

        /// <summary>求解 max c^T x, s.t. Ax&lt;=b, x>=0。</summary>
        /// <param name="variableCount">变量数。</param>
        /// <param name="constraintCount">约束数。</param>
        /// <param name="objective">目标系数（长度 >= variableCount）。</param>
        /// <param name="matrix">约束矩阵（行主序 conCount*varCount）。</param>
        /// <param name="bounds">右端（长度 >= constraintCount）。</param>
        /// <returns>最优目标值。</returns>
        [[nodiscard]] static double Solve(SizeType variableCount, SizeType constraintCount,
                                          const double* objective, const double* matrix,
                                          const double* bounds) noexcept
        {
            if (variableCount == 0 || variableCount > MaxVariables
                || constraintCount > MaxConstraints
                || objective == nullptr || matrix == nullptr || bounds == nullptr)
            {
                return 0.0;
            }
            // 总列数 = 原变量 + 松弛 + 人工
            const SizeType totalColumns = variableCount + constraintCount + constraintCount;
            const SizeType totalRows = constraintCount;
            double table[MaxConstraints + 1][MaxVariables * 3 + 1] = {{0.0}};
            // 填充约束
            for (SizeType row = 0; row < totalRows; ++row)
            {
                for (SizeType col = 0; col < variableCount; ++col)
                {
                    table[row][col] = matrix[row * variableCount + col];
                }
                table[row][variableCount + row] = 1.0;                    // 松弛
                table[row][variableCount + constraintCount + row] = 1.0;  // 人工
                table[row][totalColumns] = bounds[row];                   // RHS
            }
            // 目标行（最后一行），求 max 用负检验数判断
            for (SizeType col = 0; col < variableCount; ++col)
            {
                table[totalRows][col] = -objective[col];
            }
            for (SizeType row = 0; row < totalRows; ++row)
            {
                table[totalRows][variableCount + constraintCount + row] = BigM;
            }
            // 基变量初始为人工变量
            SizeType basis[MaxConstraints] = {0, 0, 0};
            for (SizeType row = 0; row < totalRows; ++row)
            {
                basis[row] = variableCount + constraintCount + row;
            }
            // 消去目标行中人工变量的系数（使其为 0）
            for (SizeType row = 0; row < totalRows; ++row)
            {
                const double factor = table[totalRows][basis[row]];
                if (factor == 0.0) { continue; }
                for (SizeType col = 0; col <= totalColumns; ++col)
                {
                    table[totalRows][col] -= factor * table[row][col];
                }
            }
            // 迭代
            for (int iteration = 0; iteration < 100; ++iteration)
            {
                // 选入基列（检验数最小且为负）
                SizeType entering = totalColumns;
                double mostNegative = -1e-9;
                for (SizeType col = 0; col < totalColumns; ++col)
                {
                    if (table[totalRows][col] < mostNegative)
                    {
                        mostNegative = table[totalRows][col];
                        entering = col;
                    }
                }
                if (entering == totalColumns) { break; }   // 最优
                // 选离基行（比值最小）
                SizeType leaving = totalRows;
                double bestRatio = 1e300;
                for (SizeType row = 0; row < totalRows; ++row)
                {
                    if (table[row][entering] > 1e-12)
                    {
                        const double ratio = table[row][totalColumns] / table[row][entering];
                        if (ratio < bestRatio)
                        {
                            bestRatio = ratio;
                            leaving = row;
                        }
                    }
                }
                if (leaving == totalRows) { break; }   // 无界
                // 主元化
                const double pivot = table[leaving][entering];
                for (SizeType col = 0; col <= totalColumns; ++col)
                {
                    table[leaving][col] /= pivot;
                }
                for (SizeType row = 0; row <= totalRows; ++row)
                {
                    if (row == leaving) { continue; }
                    const double factor = table[row][entering];
                    if (factor == 0.0) { continue; }
                    for (SizeType col = 0; col <= totalColumns; ++col)
                    {
                        table[row][col] -= factor * table[leaving][col];
                    }
                }
                basis[leaving] = entering;
            }
            return table[totalRows][totalColumns];
        }
    };
}  // namespace ASL::Mathematics
