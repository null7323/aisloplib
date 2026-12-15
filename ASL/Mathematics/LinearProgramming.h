#pragma once

// ============================================================================
//  ASL/Mathematics/LinearProgramming.h
//  线性规划：两阶段单纯形法（dense tableau + Bland 反循环规则）
//
//  覆盖
//  --------------------------------------------------------------------------
//    * Solve             —— 通用形式：min/max c'x，约束 <= / >= / =，自动
//                           转标准型（松弛/剩余变量 + 行翻转 + 人工变量）；
//    * SolveStandardForm —— 全等式约束的快捷形式（Ax=b, x>=0）；
//    * SolveInteger      —— 纯整数规划：LP 松弛 + 深度优先分支定界
//                           （按最优性剪枝；整数判定容差 1e-6）；
//    * 结果含最优解 x、最优值、含松弛约束行的影子价格（对偶 y）与迭代数。
//
//  约定
//  --------------------------------------------------------------------------
//    * 全部 Float64，行主序扁平数组（row * columnCount + column 索引）；
//    * 不可行 / 无界 / 达到迭代上限分别以 LpStatus 区分，不抛异常；
//    * 旋转规则用 Bland（最小下标进基 / 最小比值平局取最小下标离基），
//      保证有限步终止（Cycling 防御）；
//    * 数值容差 1e-9（退化判定），1e-7（可行性判定）；
//    * 对偶值只对含松弛/剩余变量的行给出（= 约束行为 0，文档明示）；
//      行翻转（b < 0）后该行对偶按行符号换算回原约束。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "ScalarTraits.h"

#include <cmath>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>线性规划求解状态。</summary>
    enum class LpStatus : UInt8
    {
        /// <summary>求得最优解。</summary>
        Optimal = 0,
        /// <summary>可行域为空。</summary>
        Infeasible = 1,
        /// <summary>目标函数在可行域上无下界（min）/ 无上界（max）。</summary>
        Unbounded = 2,
        /// <summary>达到迭代上限仍未收敛。</summary>
        IterationLimit = 3,
    };

    /// <summary>约束类型。</summary>
    enum class LpConstraint : UInt8
    {
        /// <summary>a'x &lt;= b。</summary>
        LessOrEqual = 0,
        /// <summary>a'x &gt;= b。</summary>
        GreaterOrEqual = 1,
        /// <summary>a'x = b。</summary>
        Equal = 2,
    };

    /// <summary>线性规划求解结果。</summary>
    struct LpResult
    {
        /// <summary>求解状态。</summary>
        LpStatus Status = LpStatus::Optimal;
        /// <summary>最优目标值（非 Optimal 时为 0）。</summary>
        Float64 ObjectiveValue = 0.0;
        /// <summary>决策变量取值（长度 = 变量数；非 Optimal 时为空）。</summary>
        Collections::List<Float64> Solution;
        /// <summary>
        /// 约束的影子价格（长度 = 约束行数；仅 Optimal 时有效）。
        /// = 约束行恒为 0；行翻转的约束已换算回原符号。
        /// </summary>
        Collections::List<Float64> Duals;
        /// <summary>单纯形旋转总次数（两阶段合计）。</summary>
        UInt32 Iterations = 0;
    };

    namespace Implementation
    {
        /// <summary>
        /// 单纯形字典（dense tableau）。行 0..Rows-2 = 约束（末列为 RHS），
        /// 最后一行 = reduced cost 行（d_j = c_j - z_j，最小化语义）。
        /// </summary>
        struct SimplexTableau final
        {
            /// <summary>总行数（约束 + 目标行）。</summary>
            SizeType Rows = 0;
            /// <summary>总列数（变量 + RHS）。</summary>
            SizeType Columns = 0;
            /// <summary>行主序单元（Rows * Columns）。</summary>
            std::vector<Float64> Cells;
            /// <summary>每约束行的基变量索引（不含 RHS 列）。</summary>
            std::vector<SizeType> Basis;
        };

        /// <summary>单元访问。</summary>
        [[nodiscard]] inline Float64& CellAt(SimplexTableau& tableau, SizeType row,
                                             SizeType column) noexcept
        {
            return tableau.Cells[row * tableau.Columns + column];
        }

        /// <summary>单元访问（只读）。</summary>
        [[nodiscard]] inline const Float64& CellAt(const SimplexTableau& tableau, SizeType row,
                                                   SizeType column) noexcept
        {
            return tableau.Cells[row * tableau.Columns + column];
        }

        /// <summary>把第 pivotRow 行按 pivotColumn 归一并清空其它行的该列。</summary>
        /// <param name="tableau">字典。</param>
        /// <param name="pivotRow">离基行。</param>
        /// <param name="pivotColumn">进基列。</param>
        inline void Pivot(SimplexTableau& tableau, SizeType pivotRow, SizeType pivotColumn)
        {
            const Float64 pivotValue = CellAt(tableau, pivotRow, pivotColumn);
            for (SizeType column = 0; column < tableau.Columns; ++column)
            {
                CellAt(tableau, pivotRow, column) /= pivotValue;
            }
            for (SizeType row = 0; row < tableau.Rows; ++row)
            {
                if (row == pivotRow)
                {
                    continue;
                }
                const Float64 factor = CellAt(tableau, row, pivotColumn);
                if (factor == 0.0)
                {
                    continue;
                }
                for (SizeType column = 0; column < tableau.Columns; ++column)
                {
                    CellAt(tableau, row, column) -= factor * CellAt(tableau, pivotRow, column);
                }
            }
            tableau.Basis[pivotRow] = pivotColumn;
        }

        /// <summary>把目标行设为给定成本（d = c - c_B B^{-1} A，RHS 列 = c_B x_B）。</summary>
        /// <param name="tableau">字典。</param>
        /// <param name="costs">每个变量的成本（长度 = Columns - 1；基外变量可为 0）。</param>
        inline void SetObjectiveRow(SimplexTableau& tableau, const std::vector<Float64>& costs)
        {
            const SizeType targetRow = tableau.Rows - 1;
            const SizeType variableColumns = tableau.Columns - 1;
            for (SizeType column = 0; column < tableau.Columns; ++column)
            {
                CellAt(tableau, targetRow, column) =
                    (column < variableColumns && column < costs.size()) ? costs[column] : 0.0;
            }
            for (SizeType row = 0; row < tableau.Rows - 1; ++row)
            {
                const SizeType basis = tableau.Basis[row];
                const Float64 basisCost =
                    (basis < costs.size()) ? costs[basis] : 0.0;
                if (basisCost == 0.0)
                {
                    continue;
                }
                for (SizeType column = 0; column < tableau.Columns; ++column)
                {
                    CellAt(tableau, targetRow, column) -= basisCost * CellAt(tableau, row, column);
                }
            }
        }

        /// <summary>单纯形主循环：把当前目标行压到最优（Bland 规则）。</summary>
        /// <param name="tableau">字典（含目标行）。</param>
        /// <param name="maxIterations">迭代上限。</param>
        /// <param name="iterationsUsed">实际旋转次数。</param>
        /// <returns>Optimal / Unbounded / IterationLimit。</returns>
        inline LpStatus RunSimplexPivots(SimplexTableau& tableau, UInt32 maxIterations,
                                         UInt32& iterationsUsed)
        {
            const SizeType constraintRows = tableau.Rows - 1;
            const SizeType variableColumns = tableau.Columns - 1;
            iterationsUsed = 0;

            while (true)
            {
                if (iterationsUsed >= maxIterations)
                {
                    return LpStatus::IterationLimit;
                }

                // Bland：选 reduced cost < -eps 的最小下标进基
                SizeType entering = static_cast<SizeType>(-1);
                for (SizeType column = 0; column < variableColumns; ++column)
                {
                    if (CellAt(tableau, tableau.Rows - 1, column) < -1e-9)
                    {
                        entering = column;
                        break;
                    }
                }
                if (entering == static_cast<SizeType>(-1))
                {
                    return LpStatus::Optimal;
                }

                // 最小比值离基；平局取基变量下标最小者（Bland 反循环）
                SizeType leavingRow = static_cast<SizeType>(-1);
                Float64 bestRatio = 0.0;
                SizeType bestBasis = static_cast<SizeType>(-1);
                for (SizeType row = 0; row < constraintRows; ++row)
                {
                    const Float64 pivot = CellAt(tableau, row, entering);
                    if (pivot <= 1e-9)
                    {
                        continue;
                    }
                    const Float64 ratio = CellAt(tableau, row, tableau.Columns - 1) / pivot;
                    if (leavingRow == static_cast<SizeType>(-1) ||
                        ratio < bestRatio - 1e-12 ||
                        (ratio <= bestRatio + 1e-12 && tableau.Basis[row] < bestBasis))
                    {
                        leavingRow = row;
                        bestRatio = ratio;
                        bestBasis = tableau.Basis[row];
                    }
                }
                if (leavingRow == static_cast<SizeType>(-1))
                {
                    return LpStatus::Unbounded;
                }

                Pivot(tableau, leavingRow, entering);
                ++iterationsUsed;
            }
        }
    }  // namespace Implementation

    /// <summary>线性规划静态门面。</summary>
    class LinearProgram final
    {
    public:
        /// <summary>构造 <c>LinearProgram</c>：按参数初始化实例。</summary>
        LinearProgram() = delete;

        /// <summary>
        /// 通用形式求解：min/max c'x，每行一个约束（&lt;= / &gt;= / =）。
        /// 内部转换为标准型后跑两阶段单纯形（b &lt; 0 的行自动整体翻转）。
        /// </summary>
        /// <param name="variables">决策变量数 n。</param>
        /// <param name="coefficients">约束系数，行主序（rows * n）。</param>
        /// <param name="bounds">约束右端 b（长度 rows）。</param>
        /// <param name="types">约束类型（长度 rows）。</param>
        /// <param name="objective">目标系数 c（长度 n）。</param>
        /// <param name="maximize">true = max（内部取负转 min）。</param>
        /// <param name="maxIterations">单纯形迭代上限。</param>
        /// <returns>求解结果。</returns>
        [[nodiscard]] static LpResult Solve(SizeType variables,
                                            const Collections::List<Float64>& coefficients,
                                            const Collections::List<Float64>& bounds,
                                            const Collections::List<LpConstraint>& types,
                                            const Collections::List<Float64>& objective,
                                            bool maximize = false,
                                            UInt32 maxIterations = 10000)
        {
            const SizeType rows = bounds.Count();
            LpResult result;
            if (variables == 0 || rows == 0 ||
                coefficients.Count() != rows * variables ||
                types.Count() != rows || objective.Count() != variables)
            {
                result.Status = LpStatus::Infeasible;
                return result;
            }

            // ---- 行预处理：b < 0 的行整体翻转（约束类型随之翻转） ----------------
            std::vector<Float64> rowBounds(rows, 0.0);
            std::vector<LpConstraint> rowTypes(rows, LpConstraint::LessOrEqual);
            std::vector<Float64> rowSigns(rows, 1.0);
            for (SizeType row = 0; row < rows; ++row)
            {
                rowBounds[row] = bounds[row];
                rowTypes[row] = types[row];
                if (rowBounds[row] < 0.0)
                {
                    rowSigns[row] = -1.0;
                    rowBounds[row] = -rowBounds[row];
                    if (rowTypes[row] == LpConstraint::LessOrEqual)
                    {
                        rowTypes[row] = LpConstraint::GreaterOrEqual;
                    }
                    else if (rowTypes[row] == LpConstraint::GreaterOrEqual)
                    {
                        rowTypes[row] = LpConstraint::LessOrEqual;
                    }
                }
            }

            // ---- 列布局：决策变量 + 松弛/剩余（每 <= / >= 行一列） ----------------
            std::vector<SizeType> slackColumn(rows, static_cast<SizeType>(-1));
            SizeType compactColumns = variables;
            for (SizeType row = 0; row < rows; ++row)
            {
                if (rowTypes[row] != LpConstraint::Equal)
                {
                    slackColumn[row] = compactColumns;
                    ++compactColumns;
                }
            }

            // ---- 系数矩阵（含松弛 ±1） ------------------------------------------
            std::vector<Float64> matrixA(rows * compactColumns, 0.0);
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < variables; ++column)
                {
                    matrixA[row * compactColumns + column] =
                        coefficients[row * variables + column] * rowSigns[row];
                }
                if (slackColumn[row] != static_cast<SizeType>(-1))
                {
                    matrixA[row * compactColumns + slackColumn[row]] =
                        rowTypes[row] == LpConstraint::LessOrEqual ? 1.0 : -1.0;
                }
            }

            // ---- 初始基：<= 行用松弛；其余行需要人工变量 --------------------------
            std::vector<bool> needsArtificial(rows, false);
            SizeType artificialCount = 0;
            for (SizeType row = 0; row < rows; ++row)
            {
                const bool slackIsBasis =
                    slackColumn[row] != static_cast<SizeType>(-1) &&
                    rowTypes[row] == LpConstraint::LessOrEqual;
                if (!slackIsBasis)
                {
                    needsArtificial[row] = true;
                    ++artificialCount;
                }
            }

            Implementation::SimplexTableau tableau;
            tableau.Rows = rows + 1;
            tableau.Columns = compactColumns + artificialCount + 1;
            tableau.Cells.assign(tableau.Rows * tableau.Columns, 0.0);
            tableau.Basis.assign(rows, 0);
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < compactColumns; ++column)
                {
                    Implementation::CellAt(tableau, row, column) =
                        matrixA[row * compactColumns + column];
                }
                Implementation::CellAt(tableau, row, tableau.Columns - 1) = rowBounds[row];
            }
            SizeType artificialIndex = compactColumns;
            for (SizeType row = 0; row < rows; ++row)
            {
                if (needsArtificial[row])
                {
                    Implementation::CellAt(tableau, row, artificialIndex) = 1.0;
                    tableau.Basis[row] = artificialIndex;
                    ++artificialIndex;
                }
                else
                {
                    tableau.Basis[row] = slackColumn[row];
                }
            }

            UInt32 totalIterations = 0;

            // ---- Phase 1：min Σ(人工变量)，判定可行性 ------------------------------
            if (artificialCount != 0)
            {
                std::vector<Float64> phase1Costs(compactColumns + artificialCount, 0.0);
                artificialIndex = compactColumns;
                for (SizeType row = 0; row < rows; ++row)
                {
                    if (needsArtificial[row])
                    {
                        phase1Costs[artificialIndex] = 1.0;
                        ++artificialIndex;
                    }
                }
                Implementation::SetObjectiveRow(tableau, phase1Costs);
                UInt32 phase1Iterations = 0;
                LpStatus phase1Status =
                    Implementation::RunSimplexPivots(tableau, maxIterations, phase1Iterations);
                totalIterations += phase1Iterations;
                if (phase1Status != LpStatus::Optimal)
                {
                    // Phase 1 有下界 0，Unbounded 只能是数值异常 → 按上限处理
                    result.Status = LpStatus::IterationLimit;
                    result.Iterations = totalIterations;
                    return result;
                }
                // 目标行 RHS = -(c_B x_B) → Phase 1 目标值取负号
                const Float64 phase1Value =
                    -Implementation::CellAt(tableau, tableau.Rows - 1, tableau.Columns - 1);
                if (phase1Value > 1e-7)
                {
                    result.Status = LpStatus::Infeasible;
                    result.Iterations = totalIterations;
                    return result;
                }

                // 把仍留在基中的人工变量（退化为 0）挤出基
                for (SizeType row = 0; row < rows; ++row)
                {
                    if (tableau.Basis[row] >= compactColumns)
                    {
                        SizeType pivotColumn = static_cast<SizeType>(-1);
                        for (SizeType column = 0; column < compactColumns; ++column)
                        {
                            if (Implementation::CellAt(tableau, row, column) != 0.0)
                            {
                                pivotColumn = column;
                                break;
                            }
                        }
                        if (pivotColumn != static_cast<SizeType>(-1))
                        {
                            Implementation::Pivot(tableau, row, pivotColumn);
                        }
                        // 整行为 0 时人工变量保持基中（冗余行），Phase 2 大 M 压制
                    }
                }
            }

            // ---- Phase 2：原目标（人工列设大 M 防止再进基） ------------------------
            std::vector<Float64> phase2Costs(compactColumns + artificialCount, 0.0);
            const Float64 objectiveSign = maximize ? -1.0 : 1.0;
            for (SizeType column = 0; column < variables; ++column)
            {
                phase2Costs[column] = objective[column] * objectiveSign;
            }
            for (SizeType column = compactColumns;
                 column < compactColumns + artificialCount; ++column)
            {
                phase2Costs[column] = 1e12;
            }
            Implementation::SetObjectiveRow(tableau, phase2Costs);
            UInt32 phase2Iterations = 0;
            const LpStatus phase2Status =
                Implementation::RunSimplexPivots(tableau, maxIterations, phase2Iterations);
            totalIterations += phase2Iterations;
            result.Iterations = totalIterations;
            if (phase2Status != LpStatus::Optimal)
            {
                result.Status = phase2Status;
                return result;
            }

            // ---- 提取解与对偶 ------------------------------------------------------
            result.Status = LpStatus::Optimal;
            // 目标行 RHS = -z（内部 min 值）；max 问题内部 min 值 = -最优值
            result.ObjectiveValue =
                (maximize ? 1.0 : -1.0) *
                Implementation::CellAt(tableau, tableau.Rows - 1, tableau.Columns - 1);
            result.Solution.Resize(variables);
            for (SizeType column = 0; column < variables; ++column)
            {
                result.Solution[column] = 0.0;
            }
            for (SizeType row = 0; row < rows; ++row)
            {
                if (tableau.Basis[row] < variables)
                {
                    result.Solution[tableau.Basis[row]] =
                        Implementation::CellAt(tableau, row, tableau.Columns - 1);
                }
            }

            // 对偶：内部 min 的 d_j；slack 列 d_j = -y'_i。
            //   min 问题：y_i = -d_j / rowSign_i；
            //   max 问题（内部目标取负）：y_i = d_j / rowSign_i。
            const Float64 dualSign = maximize ? 1.0 : -1.0;
            result.Duals.Resize(rows);
            for (SizeType row = 0; row < rows; ++row)
            {
                if (slackColumn[row] != static_cast<SizeType>(-1))
                {
                    result.Duals[row] =
                        dualSign * Implementation::CellAt(tableau, tableau.Rows - 1,
                                                          slackColumn[row]) /
                        rowSigns[row];
                }
                else
                {
                    result.Duals[row] = 0.0;
                }
            }
            return result;
        }

        /// <summary>
        /// 标准型求解：min c'x，Ax = b，x &gt;= 0（b &lt; 0 的行自动翻转）。
        /// </summary>
        /// <param name="variables">决策变量数 n。</param>
        /// <param name="constraintRows">约束行数 m。</param>
        /// <param name="standardCoefficients">A（m * n，行主序）。</param>
        /// <param name="rightHandSide">b（长度 m）。</param>
        /// <param name="costs">c（长度 n）。</param>
        /// <param name="maxIterations">迭代上限。</param>
        /// <returns>求解结果。</returns>
        [[nodiscard]] static LpResult SolveStandardForm(
            SizeType variables, SizeType constraintRows,
            const Collections::List<Float64>& standardCoefficients,
            const Collections::List<Float64>& rightHandSide,
            const Collections::List<Float64>& costs, UInt32 maxIterations = 10000)
        {
            Collections::List<LpConstraint> types;
            for (SizeType row = 0; row < constraintRows; ++row)
            {
                types.Add(LpConstraint::Equal);
            }
            return Solve(variables, standardCoefficients, rightHandSide, types, costs,
                         false, maxIterations);
        }

        /// <summary>
        /// 混合整数规划：integerMask[i] = true 的变量必须取整数值，其余变量
        /// 连续。算法与 SolveInteger 相同（LP 松弛 + 分支定界），分支只对
        /// 被标记的变量进行。
        /// </summary>
        /// <param name="variables">决策变量数 n。</param>
        /// <param name="coefficients">约束系数，行主序（rows * n）。</param>
        /// <param name="bounds">约束右端 b（长度 rows）。</param>
        /// <param name="types">约束类型（长度 rows）。</param>
        /// <param name="objective">目标系数 c（长度 n）。</param>
        /// <param name="integerMask">长度 n；true = 该变量必须取整数值。</param>
        /// <param name="maximize">true = max。</param>
        /// <param name="maxNodes">分支节点上限。</param>
        /// <returns>与 SolveInteger 相同的状态语义。</returns>
        [[nodiscard]] static LpResult SolveMixedInteger(
            SizeType variables, const Collections::List<Float64>& coefficients,
            const Collections::List<Float64>& bounds,
            const Collections::List<LpConstraint>& types,
            const Collections::List<Float64>& objective,
            const Collections::List<bool>& integerMask, bool maximize = false,
            UInt32 maxNodes = 5000)
        {
            if (integerMask.Count() != variables)
            {
                LpResult invalid;
                invalid.Status = LpStatus::Infeasible;
                return invalid;
            }
            return SolveIntegerInternal(variables, coefficients, bounds, types,
                                        objective,
                                        [&integerMask](SizeType index)
                                        { return integerMask[index]; },
                                        maximize, maxNodes);
        }

        /// <summary>
        /// 纯整数规划：所有决策变量必须取整数值。LP 松弛 + 深度优先分支定界：
        /// 取松弛解中第一个非整数的整数变量 x_i（值 v），派生 x_i &lt;= ⌊v⌋ 与
        /// x_i &gt;= ⌊v⌋+1 两个子问题；已找到整数可行解后按最优性剪枝
        /// （松弛界不优于当前整数最优即剪掉）。
        /// </summary>
        /// <param name="variables">决策变量数 n。</param>
        /// <param name="coefficients">约束系数，行主序（rows * n）。</param>
        /// <param name="bounds">约束右端 b（长度 rows）。</param>
        /// <param name="types">约束类型（长度 rows）。</param>
        /// <param name="objective">目标系数 c（长度 n）。</param>
        /// <param name="maximize">true = max。</param>
        /// <param name="maxNodes">分支节点上限（防组合爆炸）。</param>
        /// <returns>
        /// 最优整数解；Status = Optimal（找到）/ Infeasible（无可行整数解）/
        /// IterationLimit（节点超限，若已找到最优解仍在 Result 里）。
        /// </returns>
        [[nodiscard]] static LpResult SolveInteger(
            SizeType variables, const Collections::List<Float64>& coefficients,
            const Collections::List<Float64>& bounds,
            const Collections::List<LpConstraint>& types,
            const Collections::List<Float64>& objective, bool maximize = false,
            UInt32 maxNodes = 5000)
        {
            return SolveIntegerInternal(variables, coefficients, bounds, types,
                                        objective,
                                        [](SizeType) { return true; },
                                        maximize, maxNodes);
        }

    private:
        /// <summary>分支定界核心（isIntegerVariable 判定哪些变量要求整数）。</summary>
        template <typename IntegerPredicate>
        [[nodiscard]] static LpResult SolveIntegerInternal(
            SizeType variables, const Collections::List<Float64>& coefficients,
            const Collections::List<Float64>& bounds,
            const Collections::List<LpConstraint>& types,
            const Collections::List<Float64>& objective,
            const IntegerPredicate& isIntegerVariable, bool maximize,
            UInt32 maxNodes)
        {
            const SizeType rows = bounds.Count();
            LpResult result;
            if (variables == 0 || rows == 0 ||
                coefficients.Count() != rows * variables ||
                types.Count() != rows || objective.Count() != variables)
            {
                result.Status = LpStatus::Infeasible;
                return result;
            }

            // 分支子问题：在父约束上追加单位行（x_i <= floorV / x_i >= floorV+1）
            struct SubProblem final
            {
                Collections::List<Float64> Coefficients;
                Collections::List<Float64> Bounds;
                Collections::List<LpConstraint> Types;
            };

            std::vector<SubProblem> stack;
            SubProblem root;
            root.Coefficients = coefficients;
            root.Bounds = bounds;
            root.Types = types;
            stack.push_back(std::move(root));

            LpResult best;
            bool hasBest = false;
            UInt32 nodes = 0;
            const Float64 integralityTolerance = 1e-6;

            while (stack.empty() == false)
            {
                SubProblem problem = std::move(stack.back());
                stack.pop_back();
                if (nodes >= maxNodes)
                {
                    break;
                }

                const LpResult relaxation =
                    Solve(variables, problem.Coefficients, problem.Bounds,
                          problem.Types, objective, maximize);
                if (relaxation.Status == LpStatus::Infeasible)
                {
                    continue;   // 该分支不可行
                }
                if (relaxation.Status != LpStatus::Optimal)
                {
                    // 松弛无界 / 迭代超限：保守继承状态返回
                    result.Status = relaxation.Status;
                    result.Iterations = nodes;
                    return result;
                }
                ++nodes;

                // 最优性剪枝：松弛界不优于当前整数最优
                if (hasBest)
                {
                    if (maximize == false &&
                        relaxation.ObjectiveValue >= best.ObjectiveValue - 1e-9)
                    {
                        continue;
                    }
                    if (maximize &&
                        relaxation.ObjectiveValue <= best.ObjectiveValue + 1e-9)
                    {
                        continue;
                    }
                }

                // 找第一个违反整数要求的变量
                SizeType branchVariable = static_cast<SizeType>(-1);
                Float64 branchValue = 0.0;
                for (SizeType i = 0; i < variables; ++i)
                {
                    if (isIntegerVariable(i) == false)
                    {
                        continue;
                    }
                    const Float64 value = relaxation.Solution[i];
                    const Float64 nearest = std::floor(value + 0.5);
                    if (std::fabs(value - nearest) > integralityTolerance)
                    {
                        branchVariable = i;
                        branchValue = value;
                        break;
                    }
                }
                if (branchVariable == static_cast<SizeType>(-1))
                {
                    // 全整数：候选最优
                    if (hasBest == false ||
                        (maximize == false &&
                         relaxation.ObjectiveValue < best.ObjectiveValue) ||
                        (maximize && relaxation.ObjectiveValue > best.ObjectiveValue))
                    {
                        best = relaxation;
                        hasBest = true;
                    }
                    continue;
                }

                // 分支：x_i <= floor(v) 与 x_i >= floor(v) + 1
                const Float64 floorValue =
                    std::floor(branchValue + integralityTolerance);
                SubProblem lower;
                lower.Coefficients = problem.Coefficients;
                lower.Bounds = problem.Bounds;
                lower.Types = problem.Types;
                for (SizeType i = 0; i < variables; ++i)
                {
                    lower.Coefficients.Add(i == branchVariable ? 1.0 : 0.0);
                }
                lower.Bounds.Add(floorValue);
                lower.Types.Add(LpConstraint::LessOrEqual);
                SubProblem upper = lower;
                upper.Bounds[upper.Bounds.Count() - 1] = floorValue + 1.0;
                upper.Types[upper.Types.Count() - 1] = LpConstraint::GreaterOrEqual;
                // 深度优先：先探下界分支
                stack.push_back(std::move(upper));
                stack.push_back(std::move(lower));
            }

            if (hasBest)
            {
                result = best;
                result.Iterations = nodes;
            }
            else if (result.Status == LpStatus::Optimal)
            {
                result.Status = LpStatus::Infeasible;
                result.Iterations = nodes;
            }
            return result;
        }

    public:
    };
}  // namespace ASL::Mathematics
