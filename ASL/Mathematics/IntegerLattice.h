#pragma once

// ============================================================================
//  ASL/Mathematics/IntegerLattice.h
//  整数格上的三种标准形：Smith 标准形 / Hermite 标准形 / LLL 格基归约
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `Mathematics/Matrix.h` 已经能在整数环上算行列式与秩（Bareiss 无除法消元），
//  但那只是**一个数**。整数矩阵真正的结构信息在标准形里：
//
//  * **Smith 标准形**（S = U·A·V，U/V 幺模）：对角线上是初等因子 d_1 | d_2 | …，
//    由此直接读出秩、逆是否存在、Z^n / A·Z^n 的群结构。解线性丢番图方程组
//    （A·x = b 有整数解 ⇔ 每个 d_i 整除 b 的对应分量）也靠它。
//  * **Hermite 标准形**（H = U·A，U 幺模）：上三角、主元为正、主元上方元素严格
//    小于主元。这是**格**的规范形 —— 同一个格只有唯一一个 HNF，因此可以做
//    「两个整系数格是否相同」的判定。密码分析、整数规划、Coppersmith 类攻击都靠它。
//  * **LLL 格基归约**：把任意一组格基变成「短且近似正交」的一组，是
//    LLL/CVP/CVP 类算法与格密码（NTRU、LWE）的基础设施。
//
//  逐关键字确认 `SmithNormalForm` / `HermiteNormalForm` / `LllReduce` /
//  `Bareiss`（作为独立入口）在全部 800+ 头里 MISSING。
//
//  与现有代码的关系
//  --------------------------------------------------------------------------
//  本模块**不重复实现**算术：所有元素运算都委托给 `BigInt`（它与 `Matrix<T>` 的
//  整数 Bareiss 路径共享同一套标量语义）。这里只负责「消元顺序」与「幺模变换」，
//  也就是标准形算法真正容易写错的那部分。
//
//  为什么全部用 BigInt 而不是 Int64
//  --------------------------------------------------------------------------
//  LLL 的中间量（Gram 矩阵的 GSO 系数 μ 与范数）在浮点下会失真，而整数实现的
//  Gram-Schmidt 里 μ 的分母会迅速超过 64 位；Smith 消元的余数链同理。
//  用 BigInt 换来的是**可验证的正确性**：本模块的所有输出都能用「整数等式
//  逐项成立」检查（U·A·V == S），不需要任何容差。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全模块不抛异常。矩阵为空、行数与列数不一致时算法提前返回并把输出留空；
//  调用方可通过输出是否为预期的形状判断成功与否。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "BigInt.h"

namespace ASL::Mathematics
{
    /// <summary>一个整数矩阵（行主序），元素为 BigInt。</summary>
    /// <remarks>
    /// 刻意不用 `Matrix&lt;BigInt&gt;`：那个类型带着浮点/整数两套消元的模板分派，
    /// 而标准形算法只需要「存、取、行列数」，自己定义反而更小更快。
    /// </remarks>
    class IntegerMatrix final
    {
    public:
        /// <summary>构造 0×0 空矩阵。</summary>
        IntegerMatrix() noexcept = default;

        /// <summary>构造 rows×columns 的全零矩阵。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        IntegerMatrix(SizeType rows, SizeType columns)
        {
            Resize(rows, columns);
        }

        /// <summary>重设尺寸并清零（覆盖原有内容）。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        void Resize(SizeType rows, SizeType columns)
        {
            rows_ = rows;
            columns_ = columns;
            cells_.Clear();
            cells_.Resize(rows * columns);
        }

        /// <summary>行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] SizeType Rows() const noexcept { return rows_; }

        /// <summary>列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] SizeType Columns() const noexcept { return columns_; }

        /// <summary>元素总数。</summary>
        /// <returns>行数 × 列数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return cells_.Count(); }

        /// <summary>是否为空矩阵。</summary>
        /// <returns>任一维为 0 时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return rows_ == 0 || columns_ == 0;
        }

        /// <summary>读取元素。</summary>
        /// <param name="row">行号。</param>
        /// <param name="column">列号。</param>
        /// <returns>该位置元素的常量引用；越界返回一个静态零。</returns>
        [[nodiscard]] const BigInt& At(SizeType row, SizeType column) const
        {
            if (row >= rows_ || column >= columns_)
            {
                return Zero();
            }
            return cells_[row * columns_ + column];
        }

        /// <summary>写入元素。</summary>
        /// <param name="row">行号。</param>
        /// <param name="column">列号。</param>
        /// <param name="value">新值；越界时静默忽略。</param>
        void Set(SizeType row, SizeType column, const BigInt& value)
        {
            if (row >= rows_ || column >= columns_)
            {
                return;
            }
            cells_[row * columns_ + column] = value;
        }

        /// <summary>静态零：供 At 越界返回，避免每个调用点都造临时对象。</summary>
        /// <returns>值为 0 的 BigInt 引用。</returns>
        [[nodiscard]] static const BigInt& Zero() noexcept
        {
            static const BigInt zero;
            return zero;
        }

        /// <summary>生成 rows×columns 的单位阵（只对正方形是「单位」）。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <returns>主对角为 1、其余为 0 的矩阵。</returns>
        [[nodiscard]] static IntegerMatrix Identity(SizeType rows, SizeType columns)
        {
            IntegerMatrix identity(rows, columns);
            const SizeType limit = rows < columns ? rows : columns;
            for (SizeType index = 0; index < limit; ++index)
            {
                identity.Set(index, index, BigInt(1));
            }
            return identity;
        }

        /// <summary>是否为全零。</summary>
        /// <returns>所有元素都是 0 时返回 true。</returns>
        [[nodiscard]] bool IsZero() const
        {
            for (SizeType slot = 0; slot < cells_.Count(); ++slot)
            {
                if (!cells_[slot].IsZero())
                {
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>行主序元素。</summary>
        Collections::List<BigInt> cells_;

        /// <summary>行数。</summary>
        SizeType rows_ = 0;

        /// <summary>列数。</summary>
        SizeType columns_ = 0;
    };

    /// <summary>Smith 标准形的结果：S 与两个幺模因子。</summary>
    struct SmithResult final
    {
        /// <summary>对角标准形 S（非对角元素全 0，对角满足 d_1 | d_2 | …）。</summary>
        IntegerMatrix Diagonal;

        /// <summary>左乘幺模矩阵 U，满足 U·A·V == S。</summary>
        IntegerMatrix Left;

        /// <summary>右乘幺模矩阵 V，满足 U·A·V == S。</summary>
        IntegerMatrix Right;

        /// <summary>秩（非零初等因子的个数）。</summary>
        SizeType Rank = 0;

        /// <summary>消元是否正常收敛（防御性标志，正常输入恒为 true）。</summary>
        bool Complete = true;
    };

    /// <summary>Hermite 标准形的结果：H 与左幺模因子。</summary>
    struct HermiteResult final
    {
        /// <summary>上阶梯形 H（主元为正，主元上方严格小于主元）。</summary>
        IntegerMatrix Upper;

        /// <summary>左乘幺模矩阵 U，满足 U·A == H。</summary>
        IntegerMatrix Transform;

        /// <summary>主元个数（对整数矩阵而言等于秩）。</summary>
        SizeType PivotCount = 0;

        /// <summary>消元是否正常收敛（防御性标志，正常输入恒为 true）。</summary>
        bool Complete = true;
    };

    /// <summary>LLL 归约的结果。</summary>
    struct LllResult final
    {
        /// <summary>归约后的基（每行一个格向量）。</summary>
        Collections::List<Collections::List<BigInt>> Basis;

        /// <summary>归约后基向量的平方范数。</summary>
        Collections::List<BigInt> Norms;

        /// <summary>归约过程中执行的交换次数（衡量工作量与归约质量）。</summary>
        SizeType Swaps = 0;

        /// <summary>输入是否为合法格基（各行等长且线性无关）。</summary>
        /// <remarks>
        /// 线性相关的输入不是格的基，GSO 会出现零正交向量，此时无法归约。这种情况下
        /// <c>Basis</c> 留空并把本标志置为 false，而不是悄悄返回一份伪归约结果。
        /// </remarks>
        bool Success = true;
    };

    /// <summary>
    /// 整数格算法：Smith / Hermite 标准形与 LLL 基归约。
    /// </summary>
    /// <remarks>
    /// 所有算法都是静态函数、无状态。数值全部走 `BigInt`，因此结果可被
    /// 「整数等式逐项成立」精确验证，不需要容差。
    /// </remarks>
    class IntegerLattice final
    {
    public:
        /// <summary>LLL 的默认 Lovász 参数（分子/分母形式，避免浮点）。</summary>
        /// <remarks>
        /// 教科书用 δ = 3/4。这里用整数比 3:4 参与比较，比较式化为
        /// `4·|b*_{k}|² ≥ (3 − 4·μ²)·|b*_{k−1}|²` 的等价整数形式。
        /// </remarks>
        static constexpr Int64 DefaultDeltaNumerator = 3;

        /// <summary>LLL 的默认 Lovász 参数分母。</summary>
        static constexpr Int64 DefaultDeltaDenominator = 4;

        /// <summary>禁止实例化。</summary>
        IntegerLattice() = delete;

        // ------------------------------------------------------------------
        //  基础工具
        // ------------------------------------------------------------------

        /// <summary>BigInt 的绝对值。</summary>
        /// <param name="value">输入。</param>
        /// <returns>|value|。</returns>
        [[nodiscard]] static BigInt Abs(const BigInt& value)
        {
            return value.Sign() < 0 ? value.Negate() : value;
        }

        /// <summary>非负 BigInt 的最大公约数。</summary>
        /// <param name="left">非负整数。</param>
        /// <param name="right">非负整数。</param>
        /// <returns>gcd(left, right)；两者为 0 时返回 0。</returns>
        [[nodiscard]] static BigInt Gcd(BigInt left, BigInt right)
        {
            if (left.Sign() < 0)
            {
                left = left.Negate();
            }
            if (right.Sign() < 0)
            {
                right = right.Negate();
            }
            while (!right.IsZero())
            {
                BigInt remainder = left.Modulo(right);
                left = right;
                right = remainder;
            }
            return left;
        }

        /// <summary>列向量（每行一个 BigInt），用于格向量的平方范数。</summary>
        /// <param name="vector">向量。</param>
        /// <returns>Σ v_i²。</returns>
        [[nodiscard]] static BigInt SquaredNorm(const Collections::List<BigInt>& vector)
        {
            BigInt total;
            for (SizeType slot = 0; slot < vector.Count(); ++slot)
            {
                total = total.Add(vector[slot].Multiply(vector[slot]));
            }
            return total;
        }

        // ------------------------------------------------------------------
        //  行列式
        // ------------------------------------------------------------------

        /// <summary>精确计算整数方阵的行列式（Bareiss 无除法消元）。</summary>
        /// <param name="matrix">方阵；非方阵返回 0。</param>
        /// <returns>行列式，精确整数。</returns>
        /// <remarks>
        /// Bareiss 算法每一步都做**整除法**：`a_ij ← (a_ij·a_kk − a_ik·a_kj) / previous`，
        /// 其中 `previous` 是上一轮的主元。在整数环上这个除法必然整除，因此全程
        /// 不出现分数，也不会像分数消元那样让分子分母同时膨胀。这比 Leibniz 展开
        /// 的 O(n!) 好得多，也比浮点 LU 更可靠 —— 后者无法判定 `det == ±1`。
        /// </remarks>
        [[nodiscard]] static BigInt Determinant(const IntegerMatrix& matrix)
        {
            if (matrix.Rows() != matrix.Columns())
            {
                return BigInt(); // 非方阵：按约定返回 0
            }
            const SizeType size = matrix.Rows();
            if (size == 0)
            {
                return BigInt(1); // 空矩阵的行列式约定为 1
            }
            IntegerMatrix work = matrix;
            BigInt previous(1);
            int sign = 1;
            for (SizeType pivot = 0; pivot + 1 < size; ++pivot)
            {
                // 主元为 0 时向下找一个非零行交换（行列式变号）
                if (work.At(pivot, pivot).IsZero())
                {
                    SizeType replacement = pivot + 1;
                    while (replacement < size && work.At(replacement, pivot).IsZero())
                    {
                        ++replacement;
                    }
                    if (replacement == size)
                    {
                        return BigInt(); // 整列为 0：行列式为 0
                    }
                    // 注意：不能调用 SwapRows(work, work, ...) —— 它会把同一个矩阵
                    // 当作 matrix 与 left 各交换一遍，两次交换互相抵消等于没换。
                    for (SizeType slot = 0; slot < size; ++slot)
                    {
                        const BigInt temporary = work.At(pivot, slot);
                        work.Set(pivot, slot, work.At(replacement, slot));
                        work.Set(replacement, slot, temporary);
                    }
                    sign = -sign;
                }
                const BigInt pivotValue = work.At(pivot, pivot);
                for (SizeType row = pivot + 1; row < size; ++row)
                {
                    for (SizeType column = pivot + 1; column < size; ++column)
                    {
                        /**
                         * a_ij ← (a_ij·a_kk − a_ik·a_kj) / previous。
                         * (row, pivot) 与 (pivot, column) 都不在 column > pivot 的
                         * 写回范围内，所以循环内读到的始终是**本轮**的值，无需保存。
                         * 整除法在整数环上必然整除 —— 这正是 Bareiss 的关键性质。
                         */
                        const BigInt numerator =
                            work.At(row, column)
                                .Multiply(pivotValue)
                                .Subtract(work.At(row, pivot).Multiply(work.At(pivot, column)));
                        if (previous.IsOne())
                        {
                            work.Set(row, column, numerator);
                        }
                        else
                        {
                            work.Set(row, column, numerator.Divide(previous));
                        }
                    }
                }
                // 清掉主元列下方（保持矩阵结构，便于下一步取主元）
                for (SizeType row = pivot + 1; row < size; ++row)
                {
                    work.Set(row, pivot, BigInt());
                }
                previous = pivotValue;
            }
            const BigInt result = work.At(size - 1, size - 1);
            return sign < 0 ? result.Negate() : result;
        }

        // ------------------------------------------------------------------
        //  Smith 标准形
        // ------------------------------------------------------------------

        /// <summary>计算 Smith 标准形 S = U·A·V。</summary>
        /// <param name="input">输入整数矩阵。</param>
        /// <returns>S、U、V 与秩；输入为空时返回空结果。</returns>
        /// <remarks>
        /// 算法是「反复用行/列初等变换把当前子矩阵的非零元压到 (k,k)，再用带余除法
        /// 把第 k 行第 k 列以外全部清成 0，若余数非零就换主元重来」。
        /// 每次操作都**同时**作用在 U（左）与 V（右）上，因此 U·A·V == S 恒成立；
        /// 测试就是拿这条等式当硬约束。
        /// </remarks>
        [[nodiscard]] static SmithResult SmithNormalForm(const IntegerMatrix& input)
        {
            SmithResult result;
            const SizeType rows = input.Rows();
            const SizeType columns = input.Columns();
            if (rows == 0 || columns == 0)
            {
                return result;
            }
            IntegerMatrix current = input;
            IntegerMatrix left = IntegerMatrix::Identity(rows, rows);
            IntegerMatrix right = IntegerMatrix::Identity(columns, columns);

            const SizeType limit = rows < columns ? rows : columns;
            SizeType pivot = 0;
            // 外层每轮至少消掉一行/一列，理论上必然收敛；这里加一条宽松护栏，
            // 只为了防止病态输入把调用方拖死，并且**显式报告**而不是静默出错。
            SizeType outerGuard = 0;
            const SizeType outerGuardLimit = 4096 + 256 * (rows + columns);
            while (pivot < limit)
            {
                if (++outerGuard > outerGuardLimit)
                {
                    result.Complete = false;
                    break;
                }
                /**
                 * 第一步：找到当前子矩阵里绝对值最小的非零元，把它换到 (pivot, pivot)。
                 * 取最小绝对值而不是任意非零元，是为了让后面的带余除法余数下降更快
                 * —— 否则小余数反复出现，循环会拖得很长。
                 */
                if (!MoveSmallestNonZero(current, left, right, pivot))
                {
                    break; // 子矩阵全零，秩到此为止
                }

                /**
                 * 第二步：清掉第 pivot 列与第 pivot 行的其余元素。
                 * 做法是对每个 target 行做「减去 q 倍 pivot 行」；若余数不为 0，
                 * 说明 pivot 不是该列的 gcd，此时把 target 行与 pivot 行交换
                 * （pivot 变成更小的余数）再继续 —— 这正是欧几里得算法。
                 */
                bool cleaned = false;
                SizeType guard = 0;
                const SizeType guardLimit = 64 * (rows + columns) + 256;
                while (!cleaned)
                {
                    if (++guard > guardLimit)
                    {
                        // 防御性退出：理论上欧几里得步数必然收敛，这里只是防止
                        // 上层喂进病态数据时无限循环。
                        break;
                    }
                    cleaned = true;

                    // 清列
                    for (SizeType row = 0; row < rows; ++row)
                    {
                        if (row == pivot)
                        {
                            continue;
                        }
                        const BigInt value = current.At(row, pivot);
                        if (value.IsZero())
                        {
                            continue;
                        }
                        const BigInt quotient = value.Divide(current.At(pivot, pivot));
                        AddRowMultiple(current, left, row, pivot, quotient.Negate());
                        if (!current.At(row, pivot).IsZero())
                        {
                            SwapRows(current, left, row, pivot);
                            cleaned = false;
                            break;
                        }
                    }
                    if (!cleaned)
                    {
                        continue;
                    }

                    // 清行
                    for (SizeType column = 0; column < columns; ++column)
                    {
                        if (column == pivot)
                        {
                            continue;
                        }
                        const BigInt value = current.At(pivot, column);
                        if (value.IsZero())
                        {
                            continue;
                        }
                        const BigInt quotient = value.Divide(current.At(pivot, pivot));
                        AddColumnMultiple(current, right, column, pivot, quotient.Negate());
                        if (!current.At(pivot, column).IsZero())
                        {
                            SwapColumns(current, right, column, pivot);
                            cleaned = false;
                            break;
                        }
                    }
                }

                /**
                 * 第三步：保证 (pivot, pivot) 为正，并让主元整除右侧子矩阵的全部元素。
                 * 若存在不被整除的元素，把它加到当前行上再来一轮（这一步对应
                 * 「d_k 必须整除后面所有元素」这条 Smith 形的不变量）。
                 */
                if (current.At(pivot, pivot).Sign() < 0)
                {
                    AddRowMultiple(current, left, pivot, pivot, BigInt(-2));
                }
                if (!MakePivotDivideRest(current, left, pivot, rows, columns))
                {
                    // 无法整除说明还有更小因子没提出来，退一步重做本层
                    continue;
                }
                ++pivot;
            }

            // 收尾：把对角转正
            for (SizeType index = 0; index < limit; ++index)
            {
                if (current.At(index, index).Sign() < 0)
                {
                    AddRowMultiple(current, left, index, index, BigInt(-2));
                }
            }

            result.Diagonal = current;
            result.Left = left;
            result.Right = right;
            for (SizeType index = 0; index < limit; ++index)
            {
                if (!current.At(index, index).IsZero())
                {
                    ++result.Rank;
                }
            }
            return result;
        }

        // ------------------------------------------------------------------
        //  Hermite 标准形
        // ------------------------------------------------------------------

        /// <summary>计算 Hermite 标准形 H = U·A（列 Hermite 形则转置后调用）。</summary>
        /// <param name="input">输入整数矩阵。</param>
        /// <returns>H、U 与主元个数；输入为空时返回空结果。</returns>
        /// <remarks>
        /// 行 Hermite 形：从左到右逐列造主元，主元为该列当前非零元的最大公约数
        /// （用扩展欧几里得把 gcd 提到主元行），主元取正，主元上方元素归约到
        /// `[0, 主元)` 区间。这三条合起来保证**同一个行格只有唯一一个 HNF**。
        /// </remarks>
        [[nodiscard]] static HermiteResult HermiteNormalForm(const IntegerMatrix& input)
        {
            HermiteResult result;
            const SizeType rows = input.Rows();
            const SizeType columns = input.Columns();
            if (rows == 0 || columns == 0)
            {
                return result;
            }
            IntegerMatrix current = input;
            IntegerMatrix left = IntegerMatrix::Identity(rows, rows);

            SizeType pivotRow = 0;
            for (SizeType column = 0; column < columns && pivotRow < rows; ++column)
            {
                /**
                 * 用扩展欧几里得把这一列 pivotRow 以下的元素合成 gcd 提到 pivotRow。
                 * 一步步两两合并：每次把 (a, b) 变成 (gcd(a,b), 0)。
                 */
                for (SizeType row = pivotRow + 1; row < rows; ++row)
                {
                    const BigInt upper = current.At(pivotRow, column);
                    const BigInt lower = current.At(row, column);
                    if (lower.IsZero())
                    {
                        continue;
                    }
                    if (upper.IsZero())
                    {
                        SwapRows(current, left, pivotRow, row);
                        continue;
                    }
                    BigInt x;
                    BigInt y;
                    const BigInt divisor = BigInt::ExtendedGcd(upper, lower, x, y);
                    /**
                     * 2×2 幺模变换：
                     *   new upper = x·upper + y·lower       = gcd
                     *   new lower = (−lower/g)·upper + (upper/g)·lower = 0
                     * 行列式为 x·(upper/g) + y·(lower/g) = (x·upper + y·lower)/g = 1，
                     * 因此它是幺模的 —— 这一点决定了 U 可逆且 det(U) = ±1。
                     */
                    const BigInt upperOverG = upper.Divide(divisor);
                    const BigInt lowerOverG = lower.Divide(divisor);
                    const BigInt newUpper = x.Multiply(upper).Add(y.Multiply(lower));
                    const BigInt newLower = lowerOverG.Multiply(upper).Subtract(
                        upperOverG.Multiply(lower));

                    // 逐列应用这个 2×2 变换（current 与 left 同步）
                    for (SizeType other = 0; other < columns; ++other)
                    {
                        const BigInt a = current.At(pivotRow, other);
                        const BigInt b = current.At(row, other);
                        current.Set(pivotRow, other,
                                    x.Multiply(a).Add(y.Multiply(b)));
                        current.Set(row, other,
                                    lowerOverG.Multiply(a).Subtract(upperOverG.Multiply(b)));
                    }
                    for (SizeType other = 0; other < rows; ++other)
                    {
                        const BigInt a = left.At(pivotRow, other);
                        const BigInt b = left.At(row, other);
                        left.Set(pivotRow, other, x.Multiply(a).Add(y.Multiply(b)));
                        left.Set(row, other,
                                 lowerOverG.Multiply(a).Subtract(upperOverG.Multiply(b)));
                    }
                    (void)newUpper;
                    (void)newLower;
                }

                const BigInt pivot = current.At(pivotRow, column);
                if (pivot.IsZero())
                {
                    continue; // 整列都是 0，这一列没有主元
                }
                // 主元取正
                if (pivot.Sign() < 0)
                {
                    AddRowMultiple(current, left, pivotRow, pivotRow, BigInt(-2));
                }
                const BigInt positivePivot = current.At(pivotRow, column);
                // 主元上方归约到 [0, 主元)
                for (SizeType row = 0; row < pivotRow; ++row)
                {
                    const BigInt value = current.At(row, column);
                    // 已经在 [0, 主元) 内就不必再归约（主元此处恒为正）。
                    if (value.Sign() >= 0 && BigInt::Compare(value, positivePivot) < 0)
                    {
                        continue;
                    }
                    // q = floor(value / pivot)，用「余数为负则减一」修正到 floor
                    BigInt quotient = value.Divide(positivePivot);
                    BigInt remainder = value.Modulo(positivePivot);
                    if (remainder.Sign() < 0)
                    {
                        // 余数为负说明当前除法是向零取整，需要再减 1 才是 floor
                        const BigInt one(1);
                        if (value.Sign() < 0)
                        {
                            quotient = quotient.Subtract(one);
                        }
                        remainder = value.Modulo(positivePivot);
                        if (remainder.Sign() < 0)
                        {
                            remainder = remainder.Add(positivePivot);
                        }
                    }
                    if (quotient.IsZero())
                    {
                        continue;
                    }
                    AddRowMultiple(current, left, row, pivotRow, quotient.Negate());
                }
                ++pivotRow;
            }

            result.Upper = current;
            result.Transform = left;
            result.PivotCount = pivotRow;
            return result;
        }

        // ------------------------------------------------------------------
        //  LLL 格基归约
        // ------------------------------------------------------------------

        /// <summary>LLL 归约（整数实现，Lovász 参数 3/4）。</summary>
        /// <param name="basis">输入基，每行一个格向量；所有行必须等长。</param>
        /// <returns>归约后的基、各向量平方范数与交换次数；输入非法时 <c>Success</c> 为 false。</returns>
        /// <remarks>
        /// 这是教科书式 LLL（显式 Gram–Schmidt），全程**不引入任何浮点**：正交化系数
        /// 与范数都写成「整数分子 + 正分母」的形式，尺寸归约与 Lovász 条件全部化归为
        /// 整数交叉相乘。因此结果可以用两条**整数命题**精确验证，不需要任何容差：
        /// 归约后的基与输入基生成同一个格（把输入基的每个向量用输出基整系数表出、
        /// 反之亦然），以及 Lovász 不等式逐项成立。
        ///
        /// 精确 GSO 的表示法：始终把第 i 个正交向量写成 <c>S_i / D_i</c>，其中
        /// <c>S_i</c> 是整数向量、<c>D_i</c> 是正整数。消去第 j 个分量时
        /// <c>S ← S·N_j − (D·⟨b_i,S_j⟩)·S_j</c>、<c>D ← D·N_j</c>，乘的是**当前
        /// 累积分母** D 而不是 S_j 自己的分母。漏掉这个因子会让第 3 个及以后向量的
        /// b*_i 系统性算错 —— 而 |b*_k|² 与 |b*_{k−1}|² 一旦取自不同的累积分母，
        /// Lovász 比较就完全失去意义，归约会在错误的时机交换向量。
        ///
        /// 每轮都把前 k+1 个向量的 GSO 整体重算。这是本实现唯一「不优化」的地方，
        /// 但它保证分母口径绝对统一；一旦某次尺寸归约改动了向量，旧的 μ 与范数全部
        /// 作废，必须重算。
        /// </remarks>
        [[nodiscard]] static LllResult Reduce(const Collections::List<Collections::List<BigInt>>& basis)
        {
            LllResult result;
            const SizeType count = basis.Count();
            if (count == 0)
            {
                result.Success = false;
                return result;
            }
            const SizeType dimension = basis[0].Count();
            if (dimension == 0)
            {
                result.Success = false;
                return result;
            }
            for (SizeType row = 0; row < count; ++row)
            {
                if (basis[row].Count() != dimension)
                {
                    result.Success = false; // 行长度不一致：拒绝而不是截断
                    return result;
                }
            }

            // 工作副本
            Collections::List<Collections::List<BigInt>> vectors;
            for (SizeType row = 0; row < count; ++row)
            {
                vectors.PushBack(basis[row]);
            }

            const BigInt deltaNumerator(DefaultDeltaNumerator);
            const BigInt deltaDenominator(DefaultDeltaDenominator);
            const BigInt two(2);

            SizeType index = 1;
            SizeType guard = 0;
            const SizeType guardLimit = 8192 + 1024 * count * count;
            while (index < count)
            {
                if (++guard > guardLimit)
                {
                    // LLL 的终止性有证明，正常输入绝不会走到这里。
                    result.Success = false;
                    return result;
                }

                GsoState gso;
                if (!ComputeGso(vectors, index + 1, gso))
                {
                    // 前 index+1 个向量线性相关 —— 输入不是格的基。
                    result.Success = false;
                    return result;
                }

                // 1) 尺寸归约：把 μ_{index,j} 归到 |μ| ≤ 1/2，j 从 index−1 递减
                bool reduced = false;
                for (SizeType step = 0; step < index; ++step)
                {
                    const SizeType source = index - 1 - step;
                    BigInt muNumerator;
                    BigInt muDenominator;
                    if (!ComputeMuFromGso(vectors, gso, index, source, muNumerator, muDenominator))
                    {
                        continue;
                    }
                    // |num/den| ≤ 1/2 等价于 2·|num| ≤ den
                    if (BigInt::Compare(Abs(muNumerator).Multiply(two), muDenominator) <= 0)
                    {
                        continue;
                    }
                    const BigInt quotient = RoundHalf(muNumerator, muDenominator);
                    if (quotient.IsZero())
                    {
                        continue;
                    }
                    SubtractRowMultiple(vectors[index], vectors[source], quotient);
                    reduced = true;
                    /**
                     * 一改向量，这一行的其它 μ 与所有范数都变了，必须跳出重算 GSO。
                     * 用陈旧数据继续归约会按已失效的 μ 反复减，既不收敛也不缩短基。
                     */
                    break;
                }
                if (reduced)
                {
                    continue;
                }

                // 2) Lovász 条件：|b*_k|² + μ²·|b*_{k−1}|² ≥ (3/4)·|b*_{k−1}|²
                BigInt muNumerator;
                BigInt muDenominator;
                if (!ComputeMuFromGso(vectors, gso, index, index - 1, muNumerator, muDenominator))
                {
                    result.Success = false;
                    return result;
                }
                if (!LovaszHoldsGso(gso, index, muNumerator, muDenominator, deltaNumerator,
                                    deltaDenominator))
                {
                    SwapVectors(vectors, index, index - 1);
                    ++result.Swaps;
                    if (index > 1)
                    {
                        --index;
                    }
                    continue;
                }
                ++index;
            }

            result.Basis = vectors;
            for (SizeType row = 0; row < vectors.Count(); ++row)
            {
                result.Norms.PushBack(SquaredNorm(vectors[row]));
            }
            return result;
        }

    private:
        /// <summary>交换两行，并同步作用到 left 变换矩阵。</summary>
        /// <param name="matrix">被操作矩阵。</param>
        /// <param name="left">左乘的累积变换。</param>
        /// <param name="first">第一行。</param>
        /// <param name="second">第二行。</param>
        static void SwapRows(IntegerMatrix& matrix, IntegerMatrix& left, SizeType first,
                             SizeType second)
        {
            for (SizeType column = 0; column < matrix.Columns(); ++column)
            {
                const BigInt temporary = matrix.At(first, column);
                matrix.Set(first, column, matrix.At(second, column));
                matrix.Set(second, column, temporary);
            }
            for (SizeType column = 0; column < left.Columns(); ++column)
            {
                const BigInt temporary = left.At(first, column);
                left.Set(first, column, left.At(second, column));
                left.Set(second, column, temporary);
            }
        }

        /// <summary>交换两列，并同步作用到 right 变换矩阵。</summary>
        /// <param name="matrix">被操作矩阵。</param>
        /// <param name="right">右乘的累积变换。</param>
        /// <param name="first">第一列。</param>
        /// <param name="second">第二列。</param>
        static void SwapColumns(IntegerMatrix& matrix, IntegerMatrix& right, SizeType first,
                                SizeType second)
        {
            for (SizeType row = 0; row < matrix.Rows(); ++row)
            {
                const BigInt temporary = matrix.At(row, first);
                matrix.Set(row, first, matrix.At(row, second));
                matrix.Set(row, second, temporary);
            }
            for (SizeType row = 0; row < right.Rows(); ++row)
            {
                const BigInt temporary = right.At(row, first);
                right.Set(row, first, right.At(row, second));
                right.Set(row, second, temporary);
            }
        }

        /// <summary>把 factor 倍的 source 行加到 target 行（同步 left）。</summary>
        /// <param name="matrix">被操作矩阵。</param>
        /// <param name="left">左乘的累积变换。</param>
        /// <param name="target">目标行。</param>
        /// <param name="source">源行。</param>
        /// <param name="factor">倍数。</param>
        static void AddRowMultiple(IntegerMatrix& matrix, IntegerMatrix& left, SizeType target,
                                   SizeType source, const BigInt& factor)
        {
            if (factor.IsZero())
            {
                return;
            }
            for (SizeType column = 0; column < matrix.Columns(); ++column)
            {
                matrix.Set(target, column,
                           matrix.At(target, column)
                               .Add(factor.Multiply(matrix.At(source, column))));
            }
            for (SizeType column = 0; column < left.Columns(); ++column)
            {
                left.Set(target, column,
                         left.At(target, column)
                             .Add(factor.Multiply(left.At(source, column))));
            }
        }

        /// <summary>把 factor 倍的 source 列加到 target 列（同步 right）。</summary>
        /// <param name="matrix">被操作矩阵。</param>
        /// <param name="right">右乘的累积变换。</param>
        /// <param name="target">目标列。</param>
        /// <param name="source">源列。</param>
        /// <param name="factor">倍数。</param>
        static void AddColumnMultiple(IntegerMatrix& matrix, IntegerMatrix& right,
                                      SizeType target, SizeType source, const BigInt& factor)
        {
            if (factor.IsZero())
            {
                return;
            }
            for (SizeType row = 0; row < matrix.Rows(); ++row)
            {
                matrix.Set(row, target,
                           matrix.At(row, target)
                               .Add(factor.Multiply(matrix.At(row, source))));
            }
            for (SizeType row = 0; row < right.Rows(); ++row)
            {
                right.Set(row, target,
                          right.At(row, target)
                              .Add(factor.Multiply(right.At(row, source))));
            }
        }

        /// <summary>把子矩阵里绝对值最小的非零元换到 (pivot, pivot)。</summary>
        /// <param name="matrix">被操作矩阵。</param>
        /// <param name="left">左乘的累积变换。</param>
        /// <param name="right">右乘的累积变换。</param>
        /// <param name="pivot">当前主元位置。</param>
        /// <returns>找到并换好了返回 true；子矩阵全零返回 false。</returns>
        static bool MoveSmallestNonZero(IntegerMatrix& matrix, IntegerMatrix& left,
                                        IntegerMatrix& right, SizeType pivot)
        {
            SizeType bestRow = pivot;
            SizeType bestColumn = pivot;
            bool found = false;
            BigInt bestValue;
            for (SizeType row = pivot; row < matrix.Rows(); ++row)
            {
                for (SizeType column = pivot; column < matrix.Columns(); ++column)
                {
                    const BigInt value = matrix.At(row, column);
                    if (value.IsZero())
                    {
                        continue;
                    }
                    /**
                     * 必须按**绝对值**比较。先按带符号过一道会把「绝对值更小但带符号
                     * 更大」的元素整体挡在门外（例如 best = −5、value = 3），主元就不再是
                     * 子矩阵的最小非零元，后面的带余除法随之变慢甚至反复震荡。
                     */
                    if (!found || BigInt::Compare(Abs(value), Abs(bestValue)) < 0)
                    {
                        bestRow = row;
                        bestColumn = column;
                        bestValue = value;
                        found = true;
                    }
                }
            }
            if (!found)
            {
                return false;
            }
            if (bestRow != pivot)
            {
                SwapRows(matrix, left, bestRow, pivot);
            }
            if (bestColumn != pivot)
            {
                SwapColumns(matrix, right, bestColumn, pivot);
            }
            return true;
        }

        /// <summary>保证主元整除右侧子矩阵的全部元素。</summary>
        /// <param name="matrix">被操作矩阵。</param>
        /// <param name="left">左乘的累积变换。</param>
        /// <param name="pivot">当前主元位置。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <returns>已经满足返回 true；存在不整除元素时把它加到主元行并返回 false。</returns>
        static bool MakePivotDivideRest(IntegerMatrix& matrix, IntegerMatrix& left,
                                        SizeType pivot, SizeType rows, SizeType columns)
        {
            const BigInt divisor = matrix.At(pivot, pivot);
            if (divisor.IsZero())
            {
                return true;
            }
            for (SizeType row = pivot + 1; row < rows; ++row)
            {
                for (SizeType column = pivot + 1; column < columns; ++column)
                {
                    const BigInt value = matrix.At(row, column);
                    if (value.IsZero())
                    {
                        continue;
                    }
                    if (value.Modulo(divisor).IsZero())
                    {
                        continue;
                    }
                    /**
                     * 把该行加进主元行。因为第 pivot 列已被清成 0，主元本身不变，
                     * 而右侧子矩阵里出现了新元素，下一轮带余除法会把更小的余数提到对角上。
                     */
                    AddRowMultiple(matrix, left, pivot, row, BigInt(1));
                    return false;
                }
            }
            return true;
        }

        /// <summary>四舍五入到最近整数（半数远离零）。</summary>
        /// <param name="numerator">分子。</param>
        /// <param name="denominator">正分母。</param>
        /// <returns>round(numerator/denominator)。</returns>
        static BigInt RoundHalf(const BigInt& numerator, const BigInt& denominator)
        {
            BigInt quotient = numerator.Divide(denominator);
            BigInt remainder = numerator.Modulo(denominator);
            const bool negative = numerator.Sign() < 0;
            if (negative)
            {
                remainder = remainder.Negate();
            }
            // |remainder|·2 ≥ denominator 时远离零取整
            if (BigInt::Compare(Abs(remainder).Multiply(BigInt(2)), denominator) >= 0)
            {
                quotient = negative ? quotient.Subtract(BigInt(1)) : quotient.Add(BigInt(1));
            }
            return quotient;
        }

        /// <summary>把 row 减去 factor 倍的 source（LLL 尺寸归约用）。</summary>
        /// <param name="row">被修改的行。</param>
        /// <param name="source">源行。</param>
        /// <param name="factor">倍数。</param>
        static void SubtractRowMultiple(Collections::List<BigInt>& row,
                                        const Collections::List<BigInt>& source,
                                        const BigInt& factor)
        {
            const SizeType limit = row.Count() < source.Count() ? row.Count() : source.Count();
            for (SizeType index = 0; index < limit; ++index)
            {
                row[index] = row[index].Subtract(factor.Multiply(source[index]));
            }
        }

        /// <summary>交换两个向量。</summary>
        /// <param name="vectors">向量表。</param>
        /// <param name="first">第一个下标。</param>
        /// <param name="second">第二个下标。</param>
        static void SwapVectors(Collections::List<Collections::List<BigInt>>& vectors,
                                SizeType first, SizeType second)
        {
            const Collections::List<BigInt> temporary = vectors[first];
            vectors[first] = vectors[second];
            vectors[second] = temporary;
        }

        /// <summary>精确 Gram–Schmidt 状态：每个量都是「整数分子 + 正分母」。</summary>
        /// <remarks>
        /// <c>Stars[i] / StarDenominators[i]</c> 是第 i 个正交向量 b*_i，且
        /// <c>|b*_i|² = NormNumerators[i] / NormDenominators[i]</c>，其中
        /// <c>NormDenominators[i] = StarDenominators[i]²</c>。
        /// 把分母一并存下来是关键：只有分子而没有分母，两个范数就无法比较大小。
        /// </remarks>
        struct GsoState final
        {
            /// <summary>b*_i 的分子。</summary>
            Collections::List<Collections::List<BigInt>> Stars;

            /// <summary>b*_i 的正分母。</summary>
            Collections::List<BigInt> StarDenominators;

            /// <summary>|b*_i|² 的分子，等于 |Stars[i]|²。</summary>
            Collections::List<BigInt> NormNumerators;

            /// <summary>|b*_i|² 的正分母，等于 StarDenominators[i]²。</summary>
            Collections::List<BigInt> NormDenominators;
        };

        /// <summary>计算前 count 个向量的精确 Gram–Schmidt 正交化。</summary>
        /// <param name="vectors">全部格向量。</param>
        /// <param name="count">参与正交化的前缀长度。</param>
        /// <param name="gso">输出：分子/分母对形式的正交基与范数。</param>
        /// <returns>所有 b*_i 非零返回 true；出现零正交向量（线性相关）返回 false。</returns>
        /// <remarks>
        /// 递推：设当前部分正交向量为 <c>S / D</c>，消去第 previous 个分量时
        /// <c>S ← S·N − (D·⟨b_row, S_prev⟩)·S_prev</c>、<c>D ← D·N</c>，
        /// 其中 <c>N = |S_prev|²</c>。因为 S_prev 与更早的正交向量都正交，
        /// 用原向量 b_row 算内积与用当前 S 算内积是等价的，所以这里直接用 b_row。
        /// </remarks>
        static bool ComputeGso(const Collections::List<Collections::List<BigInt>>& vectors,
                               SizeType count, GsoState& gso)
        {
            gso.Stars.Clear();
            gso.StarDenominators.Clear();
            gso.NormNumerators.Clear();
            gso.NormDenominators.Clear();
            if (count > vectors.Count())
            {
                return false;
            }
            for (SizeType row = 0; row < count; ++row)
            {
                Collections::List<BigInt> star = vectors[row]; // 拷贝
                BigInt denominator(1);
                for (SizeType previous = 0; previous < row; ++previous)
                {
                    const Collections::List<BigInt>& prior = gso.Stars[previous];
                    if (prior.Count() != star.Count())
                    {
                        return false; // 维度不一致：拒绝而不是补零
                    }
                    BigInt dot;
                    for (SizeType slot = 0; slot < star.Count(); ++slot)
                    {
                        dot = dot.Add(vectors[row][slot].Multiply(prior[slot]));
                    }
                    const BigInt priorNorm = gso.NormNumerators[previous];
                    if (priorNorm.IsZero())
                    {
                        return false;
                    }
                    // scale = D · ⟨b_row, S_prev⟩；乘 D 才能和 S 的分母对齐
                    const BigInt scale = dot.Multiply(denominator);
                    for (SizeType slot = 0; slot < star.Count(); ++slot)
                    {
                        star[slot] = star[slot].Multiply(priorNorm)
                                         .Subtract(scale.Multiply(prior[slot]));
                    }
                    denominator = denominator.Multiply(priorNorm);
                }
                const BigInt norm = SquaredNorm(star);
                if (norm.IsZero())
                {
                    return false; // b*_row = 0：线性相关
                }
                gso.Stars.PushBack(star);
                gso.StarDenominators.PushBack(denominator);
                gso.NormNumerators.PushBack(norm);
                gso.NormDenominators.PushBack(denominator.Multiply(denominator));
            }
            return true;
        }

        /// <summary>从 GSO 状态取 μ_{row,target} 的精确有理表示。</summary>
        /// <param name="vectors">全部格向量。</param>
        /// <param name="gso">已经算好的 GSO 状态。</param>
        /// <param name="row">被归约的向量下标。</param>
        /// <param name="target">参考向量下标，必须小于 row。</param>
        /// <param name="numerator">输出：分子。</param>
        /// <param name="denominator">输出：正分母。</param>
        /// <returns>可计算返回 true。</returns>
        /// <remarks>
        /// μ = ⟨b_row, b*_target⟩ / |b*_target|²，而 b*_target = S/D，于是
        /// ⟨b_row, b*_target⟩ = ⟨b_row, S⟩/D、|b*_target|² = |S|²/D²，代入得
        /// μ = ⟨b_row, S⟩·D / |S|²。分子上的 D 不能省 —— 漏掉它 μ 会被系统性
        /// 缩小 D 倍，尺寸归约于是判断「已经足够小」而整个不起作用。
        /// </remarks>
        static bool ComputeMuFromGso(const Collections::List<Collections::List<BigInt>>& vectors,
                                     const GsoState& gso, SizeType row, SizeType target,
                                     BigInt& numerator, BigInt& denominator)
        {
            numerator = BigInt();
            denominator = BigInt(1);
            if (target >= row || target >= gso.Stars.Count() || row >= vectors.Count())
            {
                return false;
            }
            const Collections::List<BigInt>& star = gso.Stars[target];
            const Collections::List<BigInt>& vector = vectors[row];
            const SizeType limit = vector.Count() < star.Count() ? vector.Count() : star.Count();
            BigInt dot;
            for (SizeType slot = 0; slot < limit; ++slot)
            {
                dot = dot.Add(vector[slot].Multiply(star[slot]));
            }
            const BigInt norm = gso.NormNumerators[target];
            if (norm.IsZero())
            {
                return false;
            }
            numerator = dot.Multiply(gso.StarDenominators[target]);
            denominator = norm;
            return true;
        }

        /// <summary>判断 Lovász 条件是否成立（精确整数交叉相乘）。</summary>
        /// <param name="gso">GSO 状态，index 与 index−1 必须在其中。</param>
        /// <param name="index">被检查的向量下标，必须 ≥ 1。</param>
        /// <param name="muNumerator">μ_{index,index−1} 的分子。</param>
        /// <param name="muDenominator">μ_{index,index−1} 的正分母。</param>
        /// <param name="deltaNumerator">δ 的分子。</param>
        /// <param name="deltaDenominator">δ 的分母。</param>
        /// <returns>条件成立返回 true。</returns>
        /// <remarks>
        /// 记 A = |b*_k|² = na/da、P = |b*_{k−1}|² = np/dp、μ = mn/md、δ = dn/dd。
        /// 条件 A + μ²·P ≥ δ·P 两边同乘正量 da·dp·md²·dd，得到纯整数比较
        ///   na·dp·md²·dd + mn²·np·da·dd ≥ dn·np·da·md²。
        /// 注意 da、dp 分别取各自范数自己的分母（即 D²），不能用同一个 D 代替 ——
        /// 相邻两个正交向量的累积分母一般不同，混用会让比较方向整体错位。
        /// </remarks>
        static bool LovaszHoldsGso(const GsoState& gso, SizeType index,
                                   const BigInt& muNumerator, const BigInt& muDenominator,
                                   const BigInt& deltaNumerator, const BigInt& deltaDenominator)
        {
            if (index == 0 || index >= gso.NormNumerators.Count())
            {
                return true;
            }
            const BigInt& normCurrent = gso.NormNumerators[index];
            const BigInt& denCurrent = gso.NormDenominators[index];
            const BigInt& normPrevious = gso.NormNumerators[index - 1];
            const BigInt& denPrevious = gso.NormDenominators[index - 1];
            const BigInt muSquared = muNumerator.Multiply(muNumerator);
            const BigInt muDenSquared = muDenominator.Multiply(muDenominator);
            BigInt left = normCurrent.Multiply(denPrevious)
                              .Multiply(muDenSquared)
                              .Multiply(deltaDenominator);
            left = left.Add(muSquared.Multiply(normPrevious)
                                .Multiply(denCurrent)
                                .Multiply(deltaDenominator));
            const BigInt right = normPrevious.Multiply(denCurrent)
                                     .Multiply(muDenSquared)
                                     .Multiply(deltaNumerator);
            return BigInt::Compare(left, right) >= 0;
        }
    };
} // namespace ASL::Mathematics
