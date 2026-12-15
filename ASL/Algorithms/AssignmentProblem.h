#pragma once

// ============================================================================
//  ASL/Algorithms/AssignmentProblem.h
//  最小费用指派：匈牙利算法（Kuhn–Munkres 势函数版，O(n³)）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  本库已有最大流（Mathematics/GraphAdvanced.h 的 FlowNetwork / BipartiteMatcher）
//  与线性规划（Mathematics/LinearProgramming.h 的单纯形 + 分支定界），但都没有
//  一个真正的指派求解器：
//    * 二部匹配只回答「能否匹配 / 最多匹配多少」，不带权重，做最小费用指派还得
//      自己搭费用流图；
//    * 把指派写成 LP（每行每列和为 1、x ≥ 0）再走单纯形，得到的解只在浮点意义
//      下接近可行，取整后既可能不可行也可能不是最优，整数成本因此拿不到「精确」
//      保证；而且 n 到几百时单纯形远比 O(n³) 的匈牙利慢。
//  所以这里补上带 u / v / p / way 势函数的匈牙利算法：方阵边长 n 时做 n 次增广，
//  每次 O(n²)，总计 O(n³)，整数成本下全程只用加减与比较，结果精确。
//
//  实现选择
//  --------------------------------------------------------------------------
//  * 采用 Kuhn–Munkres 的「最短增广路 + 势函数」形式（e-maxx 版 u/v/p/way 数组）。
//    每一步用当前势把松弛量规整成非负 reduced cost，不需要显式等子图搜索，
//    额外内存只有 O(n)；
//  * 矩形矩阵补零到方阵：行多于列时多出来的是「哑列」（代价 0，吸收无法指派的
//    行，结果里记为哨兵 Unassigned）；列多于行时多出来的是「哑行」（代价 0，
//    吸收闲置的列）。补出来的行列代价恒为 0，不改变原矩阵上的最优值，也不会
//    出现在 RowToColumn 里；
//  * 求最大收益时内部对成本取负再最小化，返回的 TotalCost 仍是原矩阵上选中元素
//    之和（即最大值），不会把负号漏给调用方；
//  * 禁忌指派不「跳过该边」，而是把该格代价抬到一个有限大值 M =
//    2·(n+2)·(maxAbs+1)。M 大于任何可行解的总和，所以只要还存在可行指派，
//    最优解就不会选中禁忌格；求解后逐格核对，即可判定是否真的无解。
//
//  数值约定
//  --------------------------------------------------------------------------
//  * 整数成本（含 unsigned，宽度不超过 64 位）：内部用 Int64 做势函数与松弛量，
//    零浮点，结果精确，TotalCostInteger 给出精确总和。为了让 |u|、|v|、
//    reduced cost 这些中间量都不越界，要求（无掩码时）max|cost| ≤ 2^62 /
//    (4·(n+2))，（有掩码时）max|cost| ≤ 2^62 / (8·(n+2)²)；超出时返回 false 并
//    报错，绝不静默溢出。参考值：n = 100 时无掩码约 1.1e16、有掩码约 5.5e13，
//    n = 1000 时无掩码约 1.1e15，都远大于常见的 Int32 权重；
//  * 浮点成本（float / double / long double）：内部统一按 double 计算。比较松弛
//    量时用绝对容差 epsilon（AssignmentOptions::Epsilon，默认 1e-12），即只在
//    「比已知最优值小 eps 以上」时才刷新最短路边。容差会累积成约 n·epsilon 的
//    对偶偏差，因此最优值有同量级误差（指派本身永远是合法排列）；需要严格
//    字典序平局判定时请改用整数成本；
//  * 成本中出现 NaN、+inf、-inf 一律拒绝（返回 false）。非有限值一旦进入势函数
//    会让 delta 变成 NaN，算法仍会「跑完」并静默返回垃圾指派，所以必须在入口
//    拦掉。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全部入口都是「bool 返回 + AssignmentResult + error 字符串」，不抛异常。
//  失败原因：空矩阵 / 空指针、非有限成本、整数幅值超出精确预算、禁忌掩码形状
//  与成本矩阵不符、rows 多于 columns 但禁止部分指派、禁忌掩码下无可行指派、
//  势函数溢出（浮点极端量级）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Mathematics/Matrix.h"
#include "../String.h"

#include <cmath>
#include <limits>
#include <string>
#include <type_traits>

namespace ASL::Algorithms
{
    /// <summary>
    /// 逐格禁忌掩码：标记哪些 (行, 列) 组合允许参与指派。
    /// </summary>
    /// <remarks>
    /// 行主序存储，1 表示允许、0 表示禁忌。默认构造（Rows / Columns 均为 0）
    /// 表示「不使用掩码」，此时全部组合都允许；一旦启用，形状必须与成本矩阵
    /// 完全一致，否则求解直接失败。
    /// </remarks>
    struct AssignmentMask final
    {
        /// <summary>掩码行数；0 表示不使用掩码。</summary>
        SizeType Rows = 0;

        /// <summary>掩码列数；0 表示不使用掩码。</summary>
        SizeType Columns = 0;

        /// <summary>行主序标志位，1 = 允许、0 = 禁忌，长度应为 Rows * Columns。</summary>
        Collections::List<Byte> Allowed;

        /// <summary>构造一个「全部允许」的掩码。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <returns>所有格子都允许的掩码。</returns>
        [[nodiscard]] static AssignmentMask AllTrue(SizeType rows, SizeType columns)
        {
            AssignmentMask mask;
            mask.Rows = rows;
            mask.Columns = columns;
            mask.Allowed.Resize(rows * columns, Byte(1));
            return mask;
        }

        /// <summary>设置某一格是否允许参与指派。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <param name="allowed">true 表示允许，false 表示禁忌。</param>
        /// <returns>下标有效并写入成功返回 true；越界或标志位缺失返回 false。</returns>
        [[nodiscard]] bool SetAllowed(SizeType row, SizeType column, bool allowed)
        {
            if (row >= Rows || column >= Columns)
            {
                return false;
            }
            const SizeType index = row * Columns + column;
            if (index >= Allowed.Count())
            {
                return false;
            }
            Allowed[index] = allowed ? Byte(1) : Byte(0);
            return true;
        }

        /// <summary>查询某一格是否允许参与指派。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>允许返回 true；越界或标志位缺失按禁忌处理，返回 false。</returns>
        [[nodiscard]] bool IsAllowed(SizeType row, SizeType column) const noexcept
        {
            if (row >= Rows || column >= Columns)
            {
                return false;
            }
            const SizeType index = row * Columns + column;
            if (index >= Allowed.Count())
            {
                return false;
            }
            return Allowed[index] != 0;
        }
    };

    /// <summary>指派求解选项：方向、矩形策略、浮点容差与禁忌掩码。</summary>
    struct AssignmentOptions final
    {
        /// <summary>
        /// 是否求最大收益。为 true 时内部对成本取负再最小化；返回的 TotalCost
        /// 仍是原矩阵上选中元素之和（即最大化的目标值）。
        /// </summary>
        bool Maximize = false;

        /// <summary>
        /// 行数多于列数时是否允许部分指派。为 true 时最多 columns 行被指派，
        /// 其余行在 RowToColumn 中记为 AssignmentResult::Unassigned；
        /// 为 false 时这种形状直接报错。
        /// </summary>
        bool AllowPartialAssignment = true;

        /// <summary>
        /// 浮点成本的绝对容差（默认 1e-12），只在浮点路径生效；整数路径恒按 0
        /// 处理，即严格比较。取值必须是有限非负数，否则报错。
        /// </summary>
        Float64 Epsilon = 1.0e-12;

        /// <summary>
        /// 禁忌指派掩码。Rows / Columns 均为 0 表示全部允许；否则形状必须与
        /// 成本矩阵一致，且被禁的格子不参与最优解。
        /// </summary>
        AssignmentMask Forbidden;
    };

    /// <summary>一次指派求解的结果。</summary>
    struct AssignmentResult final
    {
        /// <summary>「该行没有对应列」的哨兵值，等于 SizeType(-1)。</summary>
        static constexpr SizeType Unassigned = static_cast<SizeType>(-1);

        /// <summary>求解是否成功。</summary>
        bool Success = false;

        /// <summary>失败原因；成功时为空字符串。</summary>
        String Error;

        /// <summary>
        /// 行到列的映射，长度等于成本矩阵行数。元素是原矩阵列下标；该行未参与
        /// 指派时为哨兵 Unassigned。行数不多于列数时每行都能拿到列。
        /// </summary>
        Collections::List<SizeType> RowToColumn;

        /// <summary>
        /// 原矩阵上选中元素之和（最大化时是最大收益，同样是元素本身之和）。
        /// 浮点路径有约 n·epsilon 的舍入误差；整数路径取精确值时读
        /// TotalCostInteger（该字段只是把同一个整数折成 double）。
        /// </summary>
        Float64 TotalCost = 0.0;

        /// <summary>整数成本时的精确总和（Int64 累加，零浮点）；浮点成本恒为 0。</summary>
        Int64 TotalCostInteger = 0;

        /// <summary>TotalCostInteger 是否有效，即输入成本是否为整数类型。</summary>
        bool TotalCostExact = false;

        /// <summary>求解时使用的方阵边长，等于 max(行数, 列数)。</summary>
        SizeType Size = 0;

        /// <summary>原始成本矩阵的行数。</summary>
        SizeType RowCount = 0;

        /// <summary>原始成本矩阵的列数。</summary>
        SizeType ColumnCount = 0;

        /// <summary>实际被指派的行数，等于选中格子数（不含哨兵行）。</summary>
        SizeType AssignedCount = 0;
    };

    // ========================================================================
    //  AssignmentProblem
    // ========================================================================
    /// <summary>最小费用（或最大收益）指派求解器：匈牙利算法，O(n³)。</summary>
    /// <remarks>
    /// 无状态工具类。Solve 系列是最小化方向，SolveMaximize 系列是最大化方向
    /// （会把 options.Maximize 强制置为 true）。矩形矩阵按「补零到方阵」求解，
    /// 原矩阵下标在 RowToColumn 中原样保留，哑行哑列不会出现在结果里。
    /// </remarks>
    class AssignmentProblem final
    {
    private:
        /// <summary>是否为有限值；整数类型恒为 true。</summary>
        /// <typeparam name="Scalar">标量类型。</typeparam>
        /// <param name="value">待检查的值。</param>
        /// <returns>有限返回 true。</returns>
        template <typename Scalar>
        [[nodiscard]] static bool IsFiniteValue(const Scalar& value) noexcept
        {
            if constexpr (std::is_floating_point_v<Scalar>)
            {
                return std::isfinite(value);
            }
            else
            {
                static_cast<void>(value);
                return true;
            }
        }

        /// <summary>整数的幅值；用无符号运算，避免对最小值取负时溢出。</summary>
        /// <param name="value">有符号整数。</param>
        /// <returns>绝对值的位模式。</returns>
        [[nodiscard]] static UInt64 IntegralMagnitude(Int64 value) noexcept
        {
            return value < 0 ? (static_cast<UInt64>(0) - static_cast<UInt64>(value))
                             : static_cast<UInt64>(value);
        }

        /// <summary>把「固定前缀 + 十进制下标」拼成错误文本。</summary>
        /// <param name="prefix">固定前缀。</param>
        /// <param name="index">要拼进去的下标。</param>
        /// <returns>拼好的字符串。</returns>
        [[nodiscard]] static String IndexedError(const char* prefix, SizeType index)
        {
            const std::string message = std::string(prefix) + std::to_string(index);
            return String(message.c_str());
        }

        /// <summary>势函数与松弛量使用的「无穷大」哨兵。</summary>
        /// <typeparam name="Work">整数或浮点工作类型。</typeparam>
        /// <returns>浮点为 +inf；整数为 Int64 最大值除以 4，留出加减余量。</returns>
        template <typename Work>
        [[nodiscard]] static Work WorkInfinity() noexcept
        {
            if constexpr (std::is_floating_point_v<Work>)
            {
                return std::numeric_limits<Work>::infinity();
            }
            else
            {
                return std::numeric_limits<Work>::max() / static_cast<Work>(4);
            }
        }

        /// <summary>本轮取到的 delta 能否用于推进势函数。</summary>
        /// <typeparam name="Work">整数或浮点工作类型。</typeparam>
        /// <param name="step">本轮最小松弛量。</param>
        /// <returns>仍是有限真实值（未被哨兵或非有限值污染）时返回 true。</returns>
        /// <remarks>浮点路径同时挡掉 NaN 与 ±inf，避免势函数被污染后静默出错。</remarks>
        template <typename Work>
        [[nodiscard]] static bool IsUsableStep(const Work& step) noexcept
        {
            if constexpr (std::is_floating_point_v<Work>)
            {
                return std::isfinite(step);
            }
            else
            {
                return step != WorkInfinity<Work>();
            }
        }

        /// <summary>
        /// 整数路径的幅值预算：确认势函数与松弛量的全部中间值都能放进 Int64。
        /// </summary>
        /// <param name="maxBits">成本的最大幅值（无符号）。</param>
        /// <param name="n">方阵边长。</param>
        /// <param name="hasMask">是否启用禁忌掩码（掩码会把单格代价抬到大 M）。</param>
        /// <param name="span">输出：实际写入工作矩阵的最大幅值（无掩码时为 maxBits，
        /// 有掩码时为大 M）。</param>
        /// <returns>能安全放进 Int64 时返回 true。</returns>
        /// <remarks>
        /// 势函数满足 u ≥ 0、v ≤ 0 且 |u|、|v| ≤ n·M（因为 Σu + Σv 等于已匹配
        /// 代价之和），因此 reduced cost 不超过 3·n·M；这里按 4·(n+2)·M ≤ 2^62
        /// 留出余量，只做保守拒绝，绝不冒险。
        /// </remarks>
        [[nodiscard]] static bool IntegerSpan(UInt64 maxBits, SizeType n, bool hasMask,
                                              UInt64& span) noexcept
        {
            constexpr UInt64 budget = static_cast<UInt64>(1) << 62;
            const UInt64 side = static_cast<UInt64>(n) + static_cast<UInt64>(2);
            const UInt64 rowFactor = static_cast<UInt64>(4) * side;
            if (!hasMask)
            {
                if (maxBits > budget / rowFactor)
                {
                    return false;
                }
                span = maxBits;
                return true;
            }
            // 大 M = 2·(n+2)·(maxAbs+1)，再乘上 4·(n+2) 的势函数余量仍须留在 2^62 内。
            const UInt64 scale = static_cast<UInt64>(2) * side;
            if (maxBits >= budget / scale)
            {
                return false;
            }
            span = scale * (maxBits + static_cast<UInt64>(1));
            return span <= budget / rowFactor;
        }

        /// <summary>
        /// 匈牙利算法主体：方阵、1 基数组（u/v 为行/列势，p 为列→行，way 为回溯）。
        /// </summary>
        /// <typeparam name="Work">整数或浮点工作类型。</typeparam>
        /// <param name="cost">n×n 行主序代价，元素必须是有限值。</param>
        /// <param name="n">方阵边长，至少为 1。</param>
        /// <param name="epsilon">松弛量比较的绝对容差；整数路径传 0。</param>
        /// <param name="matched">输出：长度 n+1，matched[column] 为 1 基行号（0 表示空闲）。</param>
        /// <returns>成功返回 true；势函数或松弛量失去有限性时返回 false。</returns>
        /// <remarks>
        /// 每轮为一行找最短增广路：把 delta 加到已用列的 u、从 v 中减去，未用列的
        /// 松弛量同步减去 delta，于是全部 reduced cost 保持非负；碰到空闲列后沿
        /// way 反向回溯完成增广。每次 do 循环至少新标记一个已用列，因此单轮最多
        /// n 次迭代，必然终止（存在零代价平局时同样如此）。
        /// </remarks>
        template <typename Work>
        [[nodiscard]] static bool RunHungarian(const Collections::List<Work>& cost, SizeType n,
                                               Work epsilon, Collections::List<SizeType>& matched)
        {
            const SizeType width = n + 1;
            const Work infinity = WorkInfinity<Work>();
            Collections::List<Work> rowPotential(width, Work(0));
            Collections::List<Work> columnPotential(width, Work(0));
            Collections::List<Work> minSlack(width, infinity);
            Collections::List<SizeType> way(width, SizeType(0));
            Collections::List<Byte> used(width, Byte(0));
            matched.Resize(width, SizeType(0));

            for (SizeType row = 1; row <= n; ++row)
            {
                matched[0] = row;
                SizeType freeColumn = 0;
                for (SizeType column = 0; column <= n; ++column)
                {
                    minSlack[column] = infinity;
                    used[column] = Byte(0);
                    way[column] = SizeType(0);
                }

                do
                {
                    used[freeColumn] = Byte(1);
                    const SizeType currentRow = matched[freeColumn];
                    Work delta = infinity;
                    SizeType nextColumn = 0;
                    for (SizeType column = 1; column <= n; ++column)
                    {
                        if (used[column] != 0)
                        {
                            continue;
                        }
                        const Work slack = cost[(currentRow - 1) * n + (column - 1)] -
                                           rowPotential[currentRow] - columnPotential[column];
                        if (slack < minSlack[column] - epsilon)
                        {
                            minSlack[column] = slack;
                            way[column] = freeColumn;
                        }
                        if (minSlack[column] < delta)
                        {
                            delta = minSlack[column];
                            nextColumn = column;
                        }
                    }
                    if (nextColumn == 0 || !IsUsableStep(delta))
                    {
                        return false;
                    }
                    for (SizeType column = 0; column <= n; ++column)
                    {
                        if (used[column] != 0)
                        {
                            rowPotential[matched[column]] += delta;
                            columnPotential[column] -= delta;
                        }
                        else
                        {
                            minSlack[column] -= delta;
                        }
                    }
                    freeColumn = nextColumn;
                } while (matched[freeColumn] != 0);

                while (freeColumn != 0)
                {
                    const SizeType previous = way[freeColumn];
                    matched[freeColumn] = matched[previous];
                    freeColumn = previous;
                }
            }
            return true;
        }

        /// <summary>
        /// 全部入口共用的实现：校验输入、补零到方阵、跑匈牙利、回填结果。
        /// </summary>
        /// <typeparam name="T">成本元素类型（整数或浮点）。</typeparam>
        /// <param name="cost">行主序成本，长度至少 rows * columns。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <param name="options">求解选项。</param>
        /// <param name="result">输出结果。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool SolveImpl(const T* cost, SizeType rows, SizeType columns,
                                            const AssignmentOptions& options,
                                            AssignmentResult& result, String& error)
        {
            static_assert(std::is_arithmetic_v<T>,
                          "AssignmentProblem needs an arithmetic cost type (integer or floating point).");
            static_assert(!std::is_integral_v<T> || sizeof(T) <= sizeof(Int64),
                          "Integral costs wider than 64 bits are not supported (the solver works in Int64).");

            using Work = std::conditional_t<std::is_integral_v<T>, Int64, double>;

            result = AssignmentResult();
            error = String();
            result.RowCount = rows;
            result.ColumnCount = columns;

            if (rows == 0 || columns == 0)
            {
                error = String("AssignmentProblem: cost matrix is empty (rows and columns must be non-zero)");
                return false;
            }
            if (cost == nullptr)
            {
                error = String("AssignmentProblem: cost pointer is null");
                return false;
            }

            const bool hasMask = options.Forbidden.Rows != 0 || options.Forbidden.Columns != 0;
            if (hasMask && (options.Forbidden.Rows != rows || options.Forbidden.Columns != columns))
            {
                error = String("AssignmentProblem: forbidden mask size does not match the cost matrix");
                return false;
            }

            // Epsilon 恒为 Float64，因此无论如何都先做一次几何校验：整数路径会
            // 忽略它的数值，但非法值仍然报错，避免调用方以为容差生效了。
            if (!std::isfinite(options.Epsilon) || options.Epsilon < 0.0)
            {
                error = String("AssignmentProblem: Epsilon must be finite and non-negative");
                return false;
            }
            Work epsilon = Work(0);
            if constexpr (std::is_floating_point_v<Work>)
            {
                epsilon = static_cast<Work>(options.Epsilon);
            }

            const SizeType n = rows > columns ? rows : columns;
            if (n > std::numeric_limits<SizeType>::max() / n)
            {
                error = String("AssignmentProblem: matrix too large (n * n overflows SizeType)");
                return false;
            }
            if (rows > columns && !options.AllowPartialAssignment)
            {
                error = String("AssignmentProblem: rows > columns while AllowPartialAssignment is false");
                return false;
            }

            // 第一遍：拒绝非有限值，求出幅值上界；整数路径同时做 Int64 溢出预算。
            // forbiddenCost 是禁忌格使用的大 M（未启用掩码时不参与计算）。
            const SizeType total = rows * columns;
            Work maxMagnitude = Work(0);
            Work forbiddenCost = Work(0);
            if constexpr (std::is_floating_point_v<T>)
            {
                for (SizeType index = 0; index < total; ++index)
                {
                    const double value = static_cast<double>(cost[index]);
                    if (!std::isfinite(value))
                    {
                        error = IndexedError("AssignmentProblem: non-finite cost at flat index ", index);
                        return false;
                    }
                    const double magnitude = std::fabs(value);
                    if (!(magnitude <= static_cast<double>(maxMagnitude)))
                    {
                        maxMagnitude = static_cast<Work>(magnitude);
                    }
                }
                if (hasMask)
                {
                    forbiddenCost = static_cast<Work>(2.0 * static_cast<double>(n + 2)) *
                                    (maxMagnitude + static_cast<Work>(1));
                    if (!IsFiniteValue(forbiddenCost))
                    {
                        error = String("AssignmentProblem: costs too large to build a finite "
                                       "forbidden-assignment sentinel");
                        return false;
                    }
                }
            }
            else
            {
                UInt64 maxBits = 0;
                for (SizeType index = 0; index < total; ++index)
                {
                    UInt64 magnitude = 0;
                    if constexpr (std::is_signed_v<T>)
                    {
                        magnitude = IntegralMagnitude(static_cast<Int64>(cost[index]));
                    }
                    else
                    {
                        magnitude = static_cast<UInt64>(cost[index]);
                    }
                    if (magnitude > maxBits)
                    {
                        maxBits = magnitude;
                    }
                }
                UInt64 spanBits = 0;
                if (!IntegerSpan(maxBits, n, hasMask, spanBits))
                {
                    error = String("AssignmentProblem: integer costs exceed the exact Int64 budget "
                                   "for this size (magnitude must stay below 2^62 / (4 * (n + 2)), "
                                   "and below 2^62 / (8 * (n + 2)^2) when a forbidden mask is used)");
                    return false;
                }
                maxMagnitude = static_cast<Work>(maxBits);
                forbiddenCost = hasMask ? static_cast<Work>(spanBits) : Work(0);
            }

            // 补零到 n×n：哑行 / 哑列代价 0，不改变原矩阵上的最优值。
            Collections::List<Work> work(n * n, Work(0));
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    const bool allowed = !hasMask || options.Forbidden.IsAllowed(row, column);
                    Work value = static_cast<Work>(cost[row * columns + column]);
                    if (options.Maximize)
                    {
                        value = -value;
                    }
                    if (!allowed)
                    {
                        value = forbiddenCost;
                    }
                    work[row * n + column] = value;
                }
            }

            Collections::List<SizeType> matched;
            if (!RunHungarian(work, n, epsilon, matched))
            {
                error = String("AssignmentProblem: numerical failure while updating potentials "
                               "(cost magnitudes overflow the working range)");
                return false;
            }

            // matched[column] 是 1 基行号；哑行与哑列折叠成 Unassigned。
            result.RowToColumn = Collections::List<SizeType>(rows, AssignmentResult::Unassigned);
            for (SizeType column = 1; column <= n; ++column)
            {
                const SizeType matchedRow = matched[column];
                if (matchedRow == 0 || matchedRow > rows || column > columns)
                {
                    continue;
                }
                result.RowToColumn[matchedRow - 1] = column - 1;
            }

            Work totalCost = Work(0);
            for (SizeType row = 0; row < rows; ++row)
            {
                const SizeType column = result.RowToColumn[row];
                if (column == AssignmentResult::Unassigned)
                {
                    continue;
                }
                if (hasMask && !options.Forbidden.IsAllowed(row, column))
                {
                    error = String("AssignmentProblem: no feasible assignment exists for the given "
                                   "forbidden mask");
                    result.RowToColumn.Clear();
                    result.TotalCost = 0.0;
                    return false;
                }
                totalCost += static_cast<Work>(cost[row * columns + column]);
                ++result.AssignedCount;
            }

            result.Size = n;
            result.Success = true;
            result.TotalCost = static_cast<Float64>(totalCost);
            if constexpr (std::is_integral_v<T>)
            {
                result.TotalCostExact = true;
                result.TotalCostInteger = static_cast<Int64>(totalCost);
            }
            return true;
        }

    public:
        /// <summary>最小化方向求解方阵或矩形成本矩阵。</summary>
        /// <typeparam name="T">成本元素类型（整数或浮点）。</typeparam>
        /// <param name="cost">行主序成本矩阵。</param>
        /// <param name="result">输出结果；失败时只保证 Error 与形状字段有意义。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>等价于传入默认构造的 AssignmentOptions。</remarks>
        template <typename T>
        [[nodiscard]] static bool Solve(const Mathematics::Matrix<T>& cost, AssignmentResult& result,
                                        String& error)
        {
            return SolveImpl(cost.Data(), cost.RowCount(), cost.ColumnCount(), AssignmentOptions(),
                             result, error);
        }

        /// <summary>带选项的最小化方向求解。</summary>
        /// <typeparam name="T">成本元素类型（整数或浮点）。</typeparam>
        /// <param name="cost">行主序成本矩阵。</param>
        /// <param name="options">求解选项（方向、矩形策略、容差、禁忌掩码）。</param>
        /// <param name="result">输出结果。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool Solve(const Mathematics::Matrix<T>& cost,
                                        const AssignmentOptions& options, AssignmentResult& result,
                                        String& error)
        {
            return SolveImpl(cost.Data(), cost.RowCount(), cost.ColumnCount(), options, result, error);
        }

        /// <summary>最小化方向求解行主序扁平数组。</summary>
        /// <typeparam name="T">成本元素类型（整数或浮点）。</typeparam>
        /// <param name="cost">行主序成本，长度至少 rows * columns；不能为空指针。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <param name="result">输出结果。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool Solve(const T* cost, SizeType rows, SizeType columns,
                                        AssignmentResult& result, String& error)
        {
            return SolveImpl(cost, rows, columns, AssignmentOptions(), result, error);
        }

        /// <summary>带选项的最小化方向求解行主序扁平数组。</summary>
        /// <typeparam name="T">成本元素类型（整数或浮点）。</typeparam>
        /// <param name="cost">行主序成本，长度至少 rows * columns；不能为空指针。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <param name="options">求解选项。</param>
        /// <param name="result">输出结果。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool Solve(const T* cost, SizeType rows, SizeType columns,
                                        const AssignmentOptions& options, AssignmentResult& result,
                                        String& error)
        {
            return SolveImpl(cost, rows, columns, options, result, error);
        }

        /// <summary>最大化方向求解方阵或矩形成本矩阵。</summary>
        /// <typeparam name="T">成本（收益）元素类型（整数或浮点）。</typeparam>
        /// <param name="cost">行主序成本矩阵。</param>
        /// <param name="result">输出结果；TotalCost 是选中元素之和（即最大收益）。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool SolveMaximize(const Mathematics::Matrix<T>& cost,
                                                AssignmentResult& result, String& error)
        {
            AssignmentOptions options;
            options.Maximize = true;
            return SolveImpl(cost.Data(), cost.RowCount(), cost.ColumnCount(), options, result, error);
        }

        /// <summary>带选项的最大化方向求解方阵或矩形成本矩阵。</summary>
        /// <typeparam name="T">成本（收益）元素类型（整数或浮点）。</typeparam>
        /// <param name="cost">行主序成本矩阵。</param>
        /// <param name="options">求解选项；其中 Maximize 会被强制置为 true。</param>
        /// <param name="result">输出结果。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool SolveMaximize(const Mathematics::Matrix<T>& cost,
                                                const AssignmentOptions& options,
                                                AssignmentResult& result, String& error)
        {
            AssignmentOptions effective = options;
            effective.Maximize = true;
            return SolveImpl(cost.Data(), cost.RowCount(), cost.ColumnCount(), effective, result,
                             error);
        }

        /// <summary>最大化方向求解行主序扁平数组。</summary>
        /// <typeparam name="T">成本（收益）元素类型（整数或浮点）。</typeparam>
        /// <param name="cost">行主序成本，长度至少 rows * columns；不能为空指针。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <param name="result">输出结果。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool SolveMaximize(const T* cost, SizeType rows, SizeType columns,
                                                AssignmentResult& result, String& error)
        {
            AssignmentOptions options;
            options.Maximize = true;
            return SolveImpl(cost, rows, columns, options, result, error);
        }

        /// <summary>带选项的最大化方向求解行主序扁平数组。</summary>
        /// <typeparam name="T">成本（收益）元素类型（整数或浮点）。</typeparam>
        /// <param name="cost">行主序成本，长度至少 rows * columns；不能为空指针。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <param name="options">求解选项；其中 Maximize 会被强制置为 true。</param>
        /// <param name="result">输出结果。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool SolveMaximize(const T* cost, SizeType rows, SizeType columns,
                                                const AssignmentOptions& options,
                                                AssignmentResult& result, String& error)
        {
            AssignmentOptions effective = options;
            effective.Maximize = true;
            return SolveImpl(cost, rows, columns, effective, result, error);
        }
    };
}  // namespace ASL::Algorithms
