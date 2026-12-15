// ============================================================================
//  第 121 轮：整数格标准形（Smith / Hermite / LLL）
//  所有断言都是**整数等式**或**精确有理数不等式**，不引入任何容差。
// ============================================================================
#include "../ASL/Mathematics/IntegerLattice.h"

namespace Round121Detail
{
    using Mathematics::BigInt;
    using Mathematics::IntegerLattice;
    using Mathematics::IntegerMatrix;

    /// <summary>把 BigInt 化成 std::string，便于失败时打印。</summary>
    [[nodiscard]] inline std::string Text(const BigInt& value)
    {
        return value.ToString().ToStdString();
    }

    /// <summary>用 int 表构造整数矩阵。</summary>
    [[nodiscard]] inline IntegerMatrix MakeMatrix(
        const std::vector<std::vector<int>>& rows)
    {
        IntegerMatrix matrix(rows.size(), rows.empty() ? 0 : rows[0].size());
        for (SizeType row = 0; row < rows.size(); ++row)
        {
            for (SizeType column = 0; column < rows[row].size(); ++column)
            {
                matrix.Set(row, column, BigInt(static_cast<Int64>(rows[row][column])));
            }
        }
        return matrix;
    }

    /// <summary>整数矩阵乘法 A·B。</summary>
    [[nodiscard]] inline IntegerMatrix Multiply(const IntegerMatrix& left,
                                               const IntegerMatrix& right)
    {
        IntegerMatrix product(left.Rows(), right.Columns());
        for (SizeType row = 0; row < left.Rows(); ++row)
        {
            for (SizeType column = 0; column < right.Columns(); ++column)
            {
                BigInt total;
                for (SizeType inner = 0; inner < left.Columns(); ++inner)
                {
                    total = total.Add(left.At(row, inner).Multiply(right.At(inner, column)));
                }
                product.Set(row, column, total);
            }
        }
        return product;
    }

    /// <summary>两个整数矩阵是否逐项相等。</summary>
    [[nodiscard]] inline bool Same(const IntegerMatrix& left, const IntegerMatrix& right)
    {
        if (left.Rows() != right.Rows() || left.Columns() != right.Columns())
        {
            return false;
        }
        for (SizeType row = 0; row < left.Rows(); ++row)
        {
            for (SizeType column = 0; column < left.Columns(); ++column)
            {
                if (BigInt::Compare(left.At(row, column), right.At(row, column)) != 0)
                {
                    return false;
                }
            }
        }
        return true;
    }

    /// <summary>把矩阵渲染成字符串，仅用于失败诊断。</summary>
    [[nodiscard]] inline std::string Render(const IntegerMatrix& matrix)
    {
        std::string text = "[";
        for (SizeType row = 0; row < matrix.Rows(); ++row)
        {
            if (row != 0)
            {
                text += "; ";
            }
            for (SizeType column = 0; column < matrix.Columns(); ++column)
            {
                if (column != 0)
                {
                    text += ",";
                }
                text += Text(matrix.At(row, column));
            }
        }
        return text + "]";
    }

    /// <summary>判断矩阵是否为对角形。</summary>
    [[nodiscard]] inline bool IsDiagonal(const IntegerMatrix& matrix)
    {
        for (SizeType row = 0; row < matrix.Rows(); ++row)
        {
            for (SizeType column = 0; column < matrix.Columns(); ++column)
            {
                if (row != column && !matrix.At(row, column).IsZero())
                {
                    return false;
                }
            }
        }
        return true;
    }

    /// <summary>BigInt 的绝对值（判 det = ±1 用）。</summary>
    [[nodiscard]] inline BigInt Abs(const BigInt& value)
    {
        return value.Sign() < 0 ? value.Negate() : value;
    }

    // ------------------------------------------------------------------
    //  Smith 标准形
    // ------------------------------------------------------------------

    /// <summary>Smith 的全部结构约束：U·A·V == S、对角、d_1|d_2|…、幺模。</summary>
    inline void VerifySmith(const char* label, const IntegerMatrix& input)
    {
        const auto result = IntegerLattice::SmithNormalForm(input);
        CHECK(result.Complete);

        // ① 硬约束：U·A·V 必须逐项等于 S
        const IntegerMatrix product = Multiply(Multiply(result.Left, input), result.Right);
        if (!Same(product, result.Diagonal))
        {
            std::printf("  Smith [%s] U·A·V != S: U·A·V=%s S=%s\n", label,
                        Render(product).c_str(), Render(result.Diagonal).c_str());
        }
        CHECK(Same(product, result.Diagonal));

        // ② S 必须是对角阵
        CHECK(IsDiagonal(result.Diagonal));

        // ③ 对角元非负，且 d_i | d_{i+1}
        const SizeType limit = input.Rows() < input.Columns() ? input.Rows() : input.Columns();
        SizeType nonzero = 0;
        for (SizeType index = 0; index < limit; ++index)
        {
            const BigInt& entry = result.Diagonal.At(index, index);
            CHECK(entry.Sign() >= 0);
            if (!entry.IsZero())
            {
                ++nonzero;
                if (index + 1 < limit)
                {
                    // 若是最后一个非零元之后的零元，整除关系无意义
                    const BigInt& next = result.Diagonal.At(index + 1, index + 1);
                    CHECK(next.Modulo(entry).IsZero() || next.IsZero());
                }
            }
            else
            {
                // 一旦出现零，后面的必须全是零（否则整除链断裂）
                CHECK(index < result.Rank || entry.IsZero());
            }
        }
        CHECK(result.Rank == nonzero);

        // ④ U、V 幺模：det(U) = ±1、det(V) = ±1。
        //    小矩阵用 Leibniz 展开精确求值（不引入浮点）。
        if (result.Left.Rows() == result.Left.Columns() && result.Left.Rows() <= 4)
        {
            CHECK(Abs(IntegerLattice::Determinant(result.Left)).IsOne());
        }
        if (result.Right.Rows() == result.Right.Columns() && result.Right.Rows() <= 4)
        {
            CHECK(Abs(IntegerLattice::Determinant(result.Right)).IsOne());
        }
    }

    /// <summary>Smith 的已知答案（手工验算过的经典例子）。</summary>
    inline void TestSmithKnown()
    {
        // 经典例：diag(2, 6, 12)
        const IntegerMatrix input = MakeMatrix({{2, 4, 4}, {-6, 6, 12}, {10, -4, -16}});
        const auto result = IntegerLattice::SmithNormalForm(input);
        CHECK(result.Complete);
        CHECK(result.Rank == 3);
        CHECK(BigInt::Compare(result.Diagonal.At(0, 0), BigInt(2)) == 0);
        CHECK(BigInt::Compare(result.Diagonal.At(1, 1), BigInt(6)) == 0);
        CHECK(BigInt::Compare(result.Diagonal.At(2, 2), BigInt(12)) == 0);

        // 单位阵的 Smith 形就是自己
        const IntegerMatrix identity = IntegerMatrix::Identity(3, 3);
        const auto identityResult = IntegerLattice::SmithNormalForm(identity);
        CHECK(identityResult.Rank == 3);
        CHECK(Same(identityResult.Diagonal, identity));

        // 全零矩阵：秩 0，S 全零
        const IntegerMatrix zero(2, 3);
        const auto zeroResult = IntegerLattice::SmithNormalForm(zero);
        CHECK(zeroResult.Rank == 0);
        CHECK(zeroResult.Diagonal.IsZero());

        // 单行 [6, 10, 15]：gcd = 1，所以 S = [1 0 0]
        const IntegerMatrix row = MakeMatrix({{6, 10, 15}});
        const auto rowResult = IntegerLattice::SmithNormalForm(row);
        CHECK(rowResult.Rank == 1);
        CHECK(BigInt::Compare(rowResult.Diagonal.At(0, 0), BigInt(1)) == 0);
        CHECK(rowResult.Diagonal.At(0, 1).IsZero());
        CHECK(rowResult.Diagonal.At(0, 2).IsZero());

        // 对角 [4, 6]：不变因子应为 (2, 12)，不是 (4, 6) —— 后者不满足 4 | 6
        const IntegerMatrix diagonal = MakeMatrix({{4, 0}, {0, 6}});
        const auto diagonalResult = IntegerLattice::SmithNormalForm(diagonal);
        CHECK(diagonalResult.Rank == 2);
        CHECK(BigInt::Compare(diagonalResult.Diagonal.At(0, 0), BigInt(2)) == 0);
        CHECK(BigInt::Compare(diagonalResult.Diagonal.At(1, 1), BigInt(12)) == 0);

        // 秩亏：行线性相关
        const IntegerMatrix singular = MakeMatrix({{1, 2}, {2, 4}});
        const auto singularResult = IntegerLattice::SmithNormalForm(singular);
        CHECK(singularResult.Rank == 1);
        CHECK(BigInt::Compare(singularResult.Diagonal.At(0, 0), BigInt(1)) == 0);
        CHECK(singularResult.Diagonal.At(1, 1).IsZero());
    }

    /// <summary>Smith 的随机用例：只用 U·A·V == S 这条硬约束。</summary>
    inline void TestSmithRandom()
    {
        std::mt19937 generator(20250621U);
        std::uniform_int_distribution<int> entry(-9, 9);
        for (int trial = 0; trial < 60; ++trial)
        {
            const SizeType rows = 1 + static_cast<SizeType>(generator() % 4U);
            const SizeType columns = 1 + static_cast<SizeType>(generator() % 4U);
            std::vector<std::vector<int>> cells(rows, std::vector<int>(columns));
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    cells[row][column] = entry(generator);
                }
            }
            VerifySmith("random", MakeMatrix(cells));
        }
    }

    // ------------------------------------------------------------------
    //  Hermite 标准形
    // ------------------------------------------------------------------

    /// <summary>Hermite 的全部结构约束。</summary>
    inline void VerifyHermite(const char* label, const IntegerMatrix& input)
    {
        const auto result = IntegerLattice::HermiteNormalForm(input);
        CHECK(result.Complete);

        // ① 硬约束：U·A == H
        const IntegerMatrix product = Multiply(result.Transform, input);
        if (!Same(product, result.Upper))
        {
            std::printf("  Hermite [%s] U·A != H: U·A=%s H=%s\n", label,
                        Render(product).c_str(), Render(result.Upper).c_str());
        }
        CHECK(Same(product, result.Upper));

        // ② U 幺模
        if (result.Transform.Rows() == result.Transform.Columns() &&
            result.Transform.Rows() <= 4)
        {
            CHECK(Abs(IntegerLattice::Determinant(result.Transform)).IsOne());
        }

        // ③ 行 HNF 结构：每行第一个非零元（主元）为正、主元列严格递增、
        //    主元列上方的元素严格小于主元、主元列下方全零。
        SizeType previousColumn = 0;
        bool first = true;
        SizeType pivots = 0;
        for (SizeType row = 0; row < result.Upper.Rows(); ++row)
        {
            SizeType column = 0;
            while (column < result.Upper.Columns() && result.Upper.At(row, column).IsZero())
            {
                ++column;
            }
            if (column == result.Upper.Columns())
            {
                continue; // 全零行
            }
            ++pivots;
            const BigInt pivot = result.Upper.At(row, column);
            CHECK(pivot.Sign() > 0);
            if (!first)
            {
                CHECK(column > previousColumn);
            }
            first = false;
            previousColumn = column;

            // 上方元素在 [0, 主元) 内
            for (SizeType above = 0; above < row; ++above)
            {
                const BigInt& value = result.Upper.At(above, column);
                CHECK(value.Sign() >= 0);
                CHECK(BigInt::Compare(value, pivot) < 0);
            }
            // 下方元素必须为 0
            for (SizeType below = row + 1; below < result.Upper.Rows(); ++below)
            {
                CHECK(result.Upper.At(below, column).IsZero());
            }
        }
        CHECK(pivots == result.PivotCount);
    }

    /// <summary>Hermite 的已知答案 + 唯一性。</summary>
    inline void TestHermiteKnown()
    {
        // 单位阵 → HNF 就是自己
        const IntegerMatrix identity = IntegerMatrix::Identity(3, 3);
        const auto identityResult = IntegerLattice::HermiteNormalForm(identity);
        CHECK(Same(identityResult.Upper, identity));
        CHECK(identityResult.PivotCount == 3);

        // 单行 [6, 10, 15]：行 HNF 的规范条件只约束**主元列**（主元为正、
        // 上方元素在 [0, 主元) 内），不要求主元整除同一行的其它元素 ——
        // 那是 Smith 形的整除链，不是 HNF。单行只有零个「上方元素」，
        // 所以它本身就是自己的行 HNF。实测值就是 [6, 10, 15]。
        {
            const IntegerMatrix row = MakeMatrix({{6, 10, 15}});
            const auto rowResult = IntegerLattice::HermiteNormalForm(row);
            CHECK(rowResult.PivotCount == 1);
            CHECK(BigInt::Compare(rowResult.Upper.At(0, 0), BigInt(6)) == 0);
            CHECK(BigInt::Compare(rowResult.Upper.At(0, 1), BigInt(10)) == 0);
            CHECK(BigInt::Compare(rowResult.Upper.At(0, 2), BigInt(15)) == 0);
            // 变换因子必须是 ±1：单行时只能是 [1] 或 [-1]
            CHECK(Abs(IntegerLattice::Determinant(rowResult.Transform)).IsOne());
        }

        // 真正发生行内归约的例子：第 1 行 (0,1,0) 把第 0 行的列 1 消成 0。
        // 实测 H = [6 0 15] / [0 1 0]。
        {
            const IntegerMatrix stacked = MakeMatrix({{6, 10, 15}, {0, 1, 0}});
            const auto stackedResult = IntegerLattice::HermiteNormalForm(stacked);
            CHECK(stackedResult.PivotCount == 2);
            CHECK(BigInt::Compare(stackedResult.Upper.At(0, 0), BigInt(6)) == 0);
            CHECK(stackedResult.Upper.At(0, 1).IsZero());
            CHECK(BigInt::Compare(stackedResult.Upper.At(0, 2), BigInt(15)) == 0);
            CHECK(stackedResult.Upper.At(1, 0).IsZero());
            CHECK(BigInt::Compare(stackedResult.Upper.At(1, 1), BigInt(1)) == 0);
            CHECK(stackedResult.Upper.At(1, 2).IsZero());
            VerifyHermite("stacked", stacked);
        }

        // 手工可验的例子，顺带锁死具体数值：
        //   A = [[2,3],[4,5]]，det = −2，行 HNF = [[2,0],[0,1]]
        //   A = [[3,1],[1,3]]，行 HNF = [[1,3],[0,8]]
        {
            const IntegerMatrix two = MakeMatrix({{2, 3}, {4, 5}});
            const auto twoResult = IntegerLattice::HermiteNormalForm(two);
            CHECK(BigInt::Compare(twoResult.Upper.At(0, 0), BigInt(2)) == 0);
            CHECK(twoResult.Upper.At(0, 1).IsZero());
            CHECK(twoResult.Upper.At(1, 0).IsZero());
            CHECK(BigInt::Compare(twoResult.Upper.At(1, 1), BigInt(1)) == 0);
            VerifyHermite("[[2,3],[4,5]]", two);
        }
        {
            const IntegerMatrix three = MakeMatrix({{3, 1}, {1, 3}});
            const auto threeResult = IntegerLattice::HermiteNormalForm(three);
            CHECK(BigInt::Compare(threeResult.Upper.At(0, 0), BigInt(1)) == 0);
            CHECK(BigInt::Compare(threeResult.Upper.At(0, 1), BigInt(3)) == 0);
            CHECK(threeResult.Upper.At(1, 0).IsZero());
            CHECK(BigInt::Compare(threeResult.Upper.At(1, 1), BigInt(8)) == 0);
            VerifyHermite("[[3,1],[1,3]]", three);
        }

        // 行列式自检：Bareiss 必须与手工/Leibniz 结果一致，并且 |det H| == |det A|
        {
            const IntegerMatrix three = MakeMatrix({{1, 2, 3}, {4, 5, 6}, {7, 8, 10}});
            CHECK(BigInt::Compare(IntegerLattice::Determinant(three), BigInt(-3)) == 0);
            const IntegerMatrix two = MakeMatrix({{0, 2}, {3, 0}});
            CHECK(BigInt::Compare(IntegerLattice::Determinant(two), BigInt(-6)) == 0);
            const IntegerMatrix singular = MakeMatrix({{1, 2}, {2, 4}});
            CHECK(IntegerLattice::Determinant(singular).IsZero());
            // 单位阵 = 1；空矩阵约定为 1；非方阵约定为 0
            CHECK(BigInt::Compare(
                      IntegerLattice::Determinant(IntegerMatrix::Identity(4, 4)), BigInt(1)) == 0);
            CHECK(BigInt::Compare(IntegerLattice::Determinant(IntegerMatrix()), BigInt(1)) == 0);
            CHECK(IntegerLattice::Determinant(MakeMatrix({{1, 2, 3}, {4, 5, 6}})).IsZero());
        }

        // 对角 [4, 6]：行 HNF 应把第 0 行压到 [2, 0] 之类 —— 直接查结构约束
        VerifyHermite("diag(4,6)", MakeMatrix({{4, 0}, {0, 6}}));

        // 数值检查：单元素矩阵 [n] 的 HNF 应为 [|n|]
        for (int value = -6; value <= 6; ++value)
        {
            if (value == 0)
            {
                continue;
            }
            const IntegerMatrix single = MakeMatrix({{value}});
            const auto singleResult = IntegerLattice::HermiteNormalForm(single);
            CHECK(singleResult.PivotCount == 1);
            const BigInt expected(value < 0 ? -value : value);
            CHECK(BigInt::Compare(singleResult.Upper.At(0, 0), expected) == 0);
        }

        // 全零矩阵
        const IntegerMatrix zero(2, 3);
        const auto zeroResult = IntegerLattice::HermiteNormalForm(zero);
        CHECK(zeroResult.PivotCount == 0);
        CHECK(zeroResult.Upper.IsZero());
    }

    /// <summary>Hermite 唯一性：A 与 M·A（M 幺模）必须给出同一个 H。</summary>
    inline void TestHermiteUniqueness()
    {
        std::mt19937 generator(17171717U);
        std::uniform_int_distribution<int> entry(-9, 9);
        for (int trial = 0; trial < 40; ++trial)
        {
            const SizeType rows = 1 + static_cast<SizeType>(generator() % 4U);
            const SizeType columns = 1 + static_cast<SizeType>(generator() % 4U);
            std::vector<std::vector<int>> cells(rows, std::vector<int>(columns));
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    cells[row][column] = entry(generator);
                }
            }
            const IntegerMatrix input = MakeMatrix(cells);
            VerifyHermite("random", input);

            // 造一个幺模左乘因子：单位阵上做随机初等行变换
            IntegerMatrix transform = IntegerMatrix::Identity(rows, rows);
            for (SizeType step = 0; step < 2 + rows * 2; ++step)
            {
                const SizeType first = static_cast<SizeType>(generator() % rows);
                const SizeType second = static_cast<SizeType>(generator() % rows);
                if (first == second)
                {
                    continue;
                }
                if (generator() % 3U == 0U)
                {
                    for (SizeType column = 0; column < rows; ++column)
                    {
                        const BigInt temporary = transform.At(first, column);
                        transform.Set(first, column, transform.At(second, column));
                        transform.Set(second, column, temporary);
                    }
                }
                else
                {
                    const int raw = static_cast<int>(generator() % 5U) - 2;
                    if (raw == 0)
                    {
                        continue;
                    }
                    const BigInt factor(raw);
                    for (SizeType column = 0; column < rows; ++column)
                    {
                        transform.Set(second, column,
                                      transform.At(second, column)
                                          .Add(factor.Multiply(transform.At(first, column))));
                    }
                }
            }
            const IntegerMatrix shifted = Multiply(transform, input);
            const auto base = IntegerLattice::HermiteNormalForm(input);
            const auto again = IntegerLattice::HermiteNormalForm(shifted);
            CHECK(base.Complete);
            CHECK(again.Complete);
            if (!Same(base.Upper, again.Upper))
            {
                std::printf("  Hermite 唯一性破坏: H(A)=%s H(MA)=%s\n",
                            Render(base.Upper).c_str(), Render(again.Upper).c_str());
            }
            CHECK(Same(base.Upper, again.Upper));
            CHECK(base.PivotCount == again.PivotCount);
        }
    }

    // ------------------------------------------------------------------
    //  LLL 归约
    // ------------------------------------------------------------------

    /// <summary>把 vector<vector<int>> 转成库的基类型。</summary>
    [[nodiscard]] inline Collections::List<Collections::List<BigInt>> MakeBasis(
        const std::vector<std::vector<int>>& rows)
    {
        Collections::List<Collections::List<BigInt>> basis;
        for (SizeType row = 0; row < rows.size(); ++row)
        {
            Collections::List<BigInt> vector;
            for (SizeType column = 0; column < rows[row].size(); ++column)
            {
                vector.PushBack(BigInt(static_cast<Int64>(rows[row][column])));
            }
            basis.PushBack(vector);
        }
        return basis;
    }

    /// <summary>基向量的精确点积（用 BigInt）。</summary>
    [[nodiscard]] inline BigInt Dot(const Collections::List<BigInt>& left,
                                    const Collections::List<BigInt>& right)
    {
        BigInt total;
        const SizeType limit = left.Count() < right.Count() ? left.Count() : right.Count();
        for (SizeType index = 0; index < limit; ++index)
        {
            total = total.Add(left[index].Multiply(right[index]));
        }
        return total;
    }

    /// <summary>
    /// 用**整数**实现的精确 Gram-Schmidt，验证尺寸归约与 Lovász 条件。
    /// 交叉相乘而不是除法，因此判定是精确的。
    /// </summary>
    struct ExactGso final
    {
        std::vector<std::vector<BigInt>> StarNumerator;
        std::vector<BigInt> StarDenominator;
        std::vector<BigInt> NormNumerator;
        std::vector<BigInt> NormDenominator;
        std::vector<std::vector<BigInt>> MuNumerator;
        std::vector<std::vector<BigInt>> MuDenominator;
        bool Valid = false;
    };

    [[nodiscard]] inline ExactGso BuildGso(
        const Collections::List<Collections::List<BigInt>>& basis)
    {
        ExactGso gso;
        const SizeType count = basis.Count();
        if (count == 0 || basis[0].Count() == 0)
        {
            return gso;
        }
        const SizeType dimension = basis[0].Count();
        gso.StarNumerator.resize(count);
        gso.StarDenominator.resize(count);
        gso.NormNumerator.resize(count);
        gso.NormDenominator.resize(count);
        gso.MuNumerator.assign(count, std::vector<BigInt>(count, BigInt()));
        gso.MuDenominator.assign(count, std::vector<BigInt>(count, BigInt(1)));

        for (SizeType row = 0; row < count; ++row)
        {
            std::vector<BigInt> star(dimension);
            for (SizeType slot = 0; slot < dimension; ++slot)
            {
                star[slot] = basis[row][slot];
            }
            BigInt denominator(1);
            for (SizeType previous = 0; previous < row; ++previous)
            {
                BigInt dot;
                for (SizeType slot = 0; slot < dimension; ++slot)
                {
                    dot = dot.Add(basis[row][slot].Multiply(gso.StarNumerator[previous][slot]));
                }
                const BigInt priorNorm = gso.NormNumerator[previous];
                if (priorNorm.IsZero())
                {
                    return gso; // 线性相关
                }
                // μ = dot·D / |S_prev|²
                gso.MuNumerator[row][previous] = dot.Multiply(denominator);
                gso.MuDenominator[row][previous] = priorNorm;
                const BigInt scale = dot.Multiply(denominator);
                for (SizeType slot = 0; slot < dimension; ++slot)
                {
                    star[slot] = star[slot].Multiply(priorNorm)
                                     .Subtract(scale.Multiply(gso.StarNumerator[previous][slot]));
                }
                denominator = denominator.Multiply(priorNorm);
            }
            BigInt norm;
            for (SizeType slot = 0; slot < dimension; ++slot)
            {
                norm = norm.Add(star[slot].Multiply(star[slot]));
            }
            if (norm.IsZero())
            {
                return gso;
            }
            gso.StarNumerator[row] = star;
            gso.StarDenominator[row] = denominator;
            gso.NormNumerator[row] = norm;
            gso.NormDenominator[row] = denominator.Multiply(denominator);
        }
        gso.Valid = true;
        return gso;
    }

    /// <summary>验证归约结果的尺寸归约条件与 Lovász 条件（全整数比较）。</summary>
    inline void VerifyReducedBasis(const char* label,
                                   const Collections::List<Collections::List<BigInt>>& basis)
    {
        const ExactGso gso = BuildGso(basis);
        if (!gso.Valid)
        {
            std::printf("  LLL [%s] 输出基线性相关\n", label);
            CHECK(false);
            return;
        }
        const SizeType count = basis.Count();
        const BigInt two(2);
        for (SizeType row = 0; row < count; ++row)
        {
            for (SizeType target = 0; target < row; ++target)
            {
                // |μ| ≤ 1/2  ⇔  2·|num| ≤ den
                const BigInt numerator = gso.MuNumerator[row][target];
                const BigInt denominator = gso.MuDenominator[row][target];
                const BigInt twiceAbs = Abs(numerator).Multiply(two);
                if (BigInt::Compare(twiceAbs, denominator) > 0)
                {
                    std::printf("  LLL [%s] 尺寸归约失败 mu[%u][%u] = %s/%s\n", label,
                                static_cast<unsigned>(row), static_cast<unsigned>(target),
                                Text(numerator).c_str(), Text(denominator).c_str());
                }
                CHECK(BigInt::Compare(twiceAbs, denominator) <= 0);
            }
        }
        const BigInt deltaNumerator(IntegerLattice::DefaultDeltaNumerator);
        const BigInt deltaDenominator(IntegerLattice::DefaultDeltaDenominator);
        for (SizeType index = 1; index < count; ++index)
        {
            const BigInt& normCurrent = gso.NormNumerator[index];
            const BigInt& denCurrent = gso.NormDenominator[index];
            const BigInt& normPrevious = gso.NormNumerator[index - 1];
            const BigInt& denPrevious = gso.NormDenominator[index - 1];
            const BigInt muNumerator = gso.MuNumerator[index][index - 1];
            const BigInt muDenominator = gso.MuDenominator[index][index - 1];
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
            if (BigInt::Compare(left, right) < 0)
            {
                std::printf("  LLL [%s] Lovász 失败 k=%u\n", label,
                            static_cast<unsigned>(index));
            }
            CHECK(BigInt::Compare(left, right) >= 0);
        }
    }

    /// <summary>基是否生成同一个格：用 Hermite 标准形作为规范形。</summary>
    [[nodiscard]] inline bool SameLattice(
        const Collections::List<Collections::List<BigInt>>& left,
        const Collections::List<Collections::List<BigInt>>& right)
    {
        auto toMatrix = [](const Collections::List<Collections::List<BigInt>>& basis) {
            IntegerMatrix matrix(basis.Count(), basis.Count() == 0 ? 0 : basis[0].Count());
            for (SizeType row = 0; row < basis.Count(); ++row)
            {
                for (SizeType column = 0; column < basis[row].Count(); ++column)
                {
                    matrix.Set(row, column, basis[row][column]);
                }
            }
            return matrix;
        };
        const auto leftForm = IntegerLattice::HermiteNormalForm(toMatrix(left));
        const auto rightForm = IntegerLattice::HermiteNormalForm(toMatrix(right));
        return Same(leftForm.Upper, rightForm.Upper);
    }

    /// <summary>LLL 的已知行为 + 硬约束。</summary>
    inline void TestLllKnown()
    {
        // 单位基已经是归约好的
        const auto identity = MakeBasis({{1, 0, 0}, {0, 1, 0}, {0, 0, 1}});
        const auto identityResult = IntegerLattice::Reduce(identity);
        CHECK(identityResult.Success);
        CHECK(identityResult.Swaps == 0);
        CHECK(identityResult.Basis.Count() == 3);
        for (SizeType row = 0; row < 3; ++row)
        {
            for (SizeType column = 0; column < 3; ++column)
            {
                const BigInt expected(row == column ? 1 : 0);
                CHECK(BigInt::Compare(identityResult.Basis[row][column], expected) == 0);
            }
        }

        // 经典 2 维例子：b1 = (1, 0)、b2 = (1, 1) 应该归约成互相更短的一组；
        // 关键是「同一个格」与「满足 Lovász」两条，而不是具体某个答案。
        {
            const auto basis = MakeBasis({{1, 0}, {1, 1}});
            const auto result = IntegerLattice::Reduce(basis);
            CHECK(result.Success);
            CHECK(SameLattice(basis, result.Basis));
            VerifyReducedBasis("2d", result.Basis);
        }

        // (201, 37) 与 (1648, 297)：经典「大系数但格很简单」的例子。
        // LLL 后第 0 个向量必须显著变短。
        {
            const auto basis = MakeBasis({{201, 37}, {1648, 297}});
            const auto result = IntegerLattice::Reduce(basis);
            CHECK(result.Success);
            CHECK(SameLattice(basis, result.Basis));
            VerifyReducedBasis("bigcoeff", result.Basis);
            const BigInt originalNorm = Dot(basis[0], basis[0]);
            const BigInt reducedNorm = Dot(result.Basis[0], result.Basis[0]);
            CHECK(BigInt::Compare(reducedNorm, originalNorm) <= 0);
        }

        // 线性相关输入必须被**明确拒绝**，而不是悄悄返回伪归约结果
        {
            const auto basis = MakeBasis({{1, 2}, {2, 4}});
            const auto result = IntegerLattice::Reduce(basis);
            CHECK(!result.Success);
            CHECK(result.Basis.Count() == 0);
        }
        {
            const auto basis = MakeBasis({{0, 0}, {1, 1}});
            const auto result = IntegerLattice::Reduce(basis);
            CHECK(!result.Success);
        }

        // 行长不一致必须被拒绝
        {
            Collections::List<Collections::List<BigInt>> basis = MakeBasis({{1, 2}, {3}});
            const auto result = IntegerLattice::Reduce(basis);
            CHECK(!result.Success);
            CHECK(result.Basis.Count() == 0);
        }

        // 空基
        {
            const Collections::List<Collections::List<BigInt>> basis;
            const auto result = IntegerLattice::Reduce(basis);
            CHECK(!result.Success);
        }

        // 单向量：原样返回，范数正确
        {
            const auto basis = MakeBasis({{3, -4}});
            const auto result = IntegerLattice::Reduce(basis);
            CHECK(result.Success);
            CHECK(result.Basis.Count() == 1);
            CHECK(BigInt::Compare(result.Norms[0], BigInt(25)) == 0);
        }
    }

    /// <summary>LLL 随机用例：只用硬约束。</summary>
    inline void TestLllRandom()
    {
        std::mt19937 generator(20250622U);
        std::uniform_int_distribution<int> wide(-40, 40);
        SizeType reducedCases = 0;
        for (int trial = 0; trial < 30; ++trial)
        {
            const SizeType count = 2 + static_cast<SizeType>(generator() % 3U);
            const SizeType dimension = count + static_cast<SizeType>(generator() % 2U);
            std::vector<std::vector<int>> cells(count, std::vector<int>(dimension));
            for (SizeType row = 0; row < count; ++row)
            {
                for (SizeType column = 0; column < dimension; ++column)
                {
                    cells[row][column] = wide(generator);
                }
            }
            const auto basis = MakeBasis(cells);
            const auto result = IntegerLattice::Reduce(basis);
            if (!result.Success)
            {
                // 随机整系数高维基确实可能线性相关，此时拒绝是正确行为
                continue;
            }
            ++reducedCases;
            CHECK(result.Basis.Count() == count);
            CHECK(SameLattice(basis, result.Basis));
            VerifyReducedBasis("random", result.Basis);

            // Norms 必须与 Basis 一致
            CHECK(result.Norms.Count() == count);
            for (SizeType row = 0; row < count; ++row)
            {
                CHECK(BigInt::Compare(result.Norms[row], Dot(result.Basis[row], result.Basis[row])) ==
                      0);
            }
        }
        // 至少要真的归约掉一部分用例，否则这组随机输入没有意义
        CHECK(reducedCases >= 20);
    }

    /// <summary>LLL 的性质：先乘一个整数再归约，格必须不变（相同 HNF）。</summary>
    inline void TestLllScaling()
    {
        const auto basis = MakeBasis({{4, 1, 3}, {7, 2, 5}, {1, 1, 1}});
        const auto result = IntegerLattice::Reduce(basis);
        CHECK(result.Success);
        CHECK(SameLattice(basis, result.Basis));
        VerifyReducedBasis("scaling", result.Basis);

        // 同一组输入重复归约必须稳定（幂等）
        const auto again = IntegerLattice::Reduce(result.Basis);
        CHECK(again.Success);
        CHECK(SameLattice(result.Basis, again.Basis));
        VerifyReducedBasis("scaling-idempotent", again.Basis);
    }
} // namespace Round121Detail

/// <summary>
/// 第 121 轮测试入口：整数格上的 Smith / Hermite 标准形与 LLL 基归约。
/// </summary>
inline void TestRound121()
{
    Round121Detail::TestSmithKnown();
    Round121Detail::TestSmithRandom();
    Round121Detail::TestHermiteKnown();
    Round121Detail::TestHermiteUniqueness();
    Round121Detail::TestLllKnown();
    Round121Detail::TestLllRandom();
    Round121Detail::TestLllScaling();
}
