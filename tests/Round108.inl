#include "../ASL/Mathematics/SparseRecovery.h"
#include <cstdio>
#include <cmath>

// 第 108 轮测试区：稀疏恢复（压缩感知 + 低维矩阵补全）
void TestRound108()
{
    using namespace ASL;
    using namespace ASL::Mathematics;

    // --------------------------------------------------------- 软阈值
    {
        CHECK_SECTION("Math108 / sparse recovery: soft threshold contracts to zero");

        CHECK(SparseRecovery<Float64>::SoftThreshold(5.0, 2.0) == 3.0);
        CHECK(SparseRecovery<Float64>::SoftThreshold(-5.0, 2.0) == -3.0);
        // 边界：|x| == λ 必须归零，而不是留下 ±0 之外的残值
        CHECK(SparseRecovery<Float64>::SoftThreshold(2.0, 2.0) == 0.0);
        CHECK(SparseRecovery<Float64>::SoftThreshold(-2.0, 2.0) == 0.0);
        CHECK(SparseRecovery<Float64>::SoftThreshold(1.0, 2.0) == 0.0);
        // λ ≤ 0 是恒等映射（近端算子退化为投影到全空间）
        CHECK(SparseRecovery<Float64>::SoftThreshold(1.5, 0.0) == 1.5);
        CHECK(SparseRecovery<Float64>::SoftThreshold(1.5, -1.0) == 1.5);
    }

    // --------------------------------------------------------- OMP
    {
        CHECK_SECTION("Math108 / sparse recovery: OMP recovers the planted support");

        const SizeType m = 20, n = 60;
        UInt64 state = 0x5EED1070ULL;
        Matrix<Float64> a(m, n);
        for (SizeType row = 0; row < m; ++row)
        {
            for (SizeType column = 0; column < n; ++column)
            {
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                a.At(row, column) =
                    static_cast<Float64>(state >> 11) / 9007199254740992.0 * 2.0 - 1.0;
            }
        }

        const SizeType support[4] = {5, 18, 33, 47};
        const Float64 values[4] = {2.5, -1.75, 0.9, 3.1};
        Matrix<Float64> truth(n, 1);
        for (SizeType index = 0; index < 4; ++index)
        {
            truth.At(support[index], 0) = values[index];
        }

        Matrix<Float64> b(m, 1);
        for (SizeType row = 0; row < m; ++row)
        {
            Float64 sum = 0.0;
            for (SizeType column = 0; column < n; ++column)
            {
                sum += a.At(row, column) * truth.At(column, 0);
            }
            b.At(row, 0) = sum;
        }

        OmpOptions options;
        options.Sparsity = 4;
        const auto result =
            SparseRecovery<Float64>::OrthogonalMatchingPursuit(a, b, options);

        CHECK(result.Success);
        CHECK(result.Error.IsEmpty());
        CHECK(result.Iterations == 4);
        CHECK(result.Support.Count() == 4);
        // 支撑集必须精确命中，且按**升序**返回（头文件的约定）。
        // 这是第 108 轮修掉的缺陷：旧实现返回贪心的选取顺序
        // （例如 47,5,33,18），与文档不符，按下标比对时全部错位。
        SizeType expectedSupport[4] = {support[0], support[1], support[2], support[3]};
        for (SizeType outer = 0; outer < 4; ++outer)
        {
            for (SizeType inner = outer + 1; inner < 4; ++inner)
            {
                if (expectedSupport[inner] < expectedSupport[outer])
                {
                    const SizeType swap = expectedSupport[outer];
                    expectedSupport[outer] = expectedSupport[inner];
                    expectedSupport[inner] = swap;
                }
            }
        }
        for (SizeType index = 0; index < 4; ++index)
        {
            CHECK(result.Support[index] == expectedSupport[index]);
        }
        // 系数必须与真值一致，残差到机器精度
        for (SizeType index = 0; index < n; ++index)
        {
            CHECK(std::fabs(result.Signal.At(index, 0) - truth.At(index, 0)) < 1e-12);
        }
        CHECK(result.RelativeResidual < 1e-13);
        // ‖x‖₁ 必须与信号一致（8.25 = 2.5+1.75+0.9+3.1）
        CHECK(std::fabs(result.L1Norm - 8.25) < 1e-12);

        // 秩/稀疏度超过 min(m,n) 必须被夹住而不是越界
        OmpOptions oversized;
        oversized.Sparsity = 1000;
        const auto clamped =
            SparseRecovery<Float64>::OrthogonalMatchingPursuit(a, b, oversized);
        CHECK(clamped.Success);
        CHECK(clamped.Iterations <= m);
    }

    // --------------------------------------------------------- ISTA / FISTA
    {
        CHECK_SECTION("Math108 / sparse recovery: ISTA and FISTA reach the L1 optimum");

        const SizeType m = 30, n = 80;
        UInt64 state = 0x5EED1071ULL;
        Matrix<Float64> a(m, n);
        for (SizeType row = 0; row < m; ++row)
        {
            for (SizeType column = 0; column < n; ++column)
            {
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                a.At(row, column) =
                    static_cast<Float64>(state >> 11) / 9007199254740992.0 * 2.0 - 1.0;
            }
        }
        const SizeType support[5] = {7, 19, 31, 52, 68};
        const Float64 values[5] = {1.8, -2.2, 1.1, -0.7, 2.9};
        Matrix<Float64> truth(n, 1);
        for (SizeType index = 0; index < 5; ++index)
        {
            truth.At(support[index], 0) = values[index];
        }
        Matrix<Float64> b(m, 1);
        for (SizeType row = 0; row < m; ++row)
        {
            Float64 sum = 0.0;
            for (SizeType column = 0; column < n; ++column)
            {
                sum += a.At(row, column) * truth.At(column, 0);
            }
            b.At(row, 0) = sum;
        }

        IterativeShrinkageOptions fista;
        fista.Accelerated = true;
        fista.MaximumIterations = 5000;
        fista.Tolerance = 1e-13;
        const auto accelerated =
            SparseRecovery<Float64>::IterativeShrinkage(a, b, fista);
        CHECK(accelerated.Success);
        CHECK(accelerated.Signal.RowCount() == n);

        // λ 默认 = 0.01·‖Aᵀb‖∞ = 3.193613e-01（numpy 复核值）
        // 该 λ 会**故意**让残差停在 1.93e-02，而不是压到 0 ——
        // 用 200k 轮 numpy 参考 FISTA 复核：残差 1.929680e-02、目标 2.747838，
        // 与本实现逐位一致。把它断言成「必须收敛到 0」是错的。
        CHECK(std::fabs(accelerated.RelativeResidual - 1.929680e-02) < 1e-6);
        CHECK(std::fabs(accelerated.L1Norm - 8.508337) < 1e-5);

        IterativeShrinkageOptions ista;
        ista.Accelerated = false;
        ista.MaximumIterations = 5000;
        ista.Tolerance = 1e-13;
        const auto plain = SparseRecovery<Float64>::IterativeShrinkage(a, b, ista);
        CHECK(plain.Success);
        // 两者必须收敛到同一个最优点（加速只改变速度，不改变答案）
        CHECK(std::fabs(plain.RelativeResidual - accelerated.RelativeResidual) < 1e-10);
        CHECK(std::fabs(plain.L1Norm - accelerated.L1Norm) < 1e-10);
        // FISTA 用更少的迭代达到同样精度
        CHECK(accelerated.Iterations <= plain.Iterations);

        // 显式给一个更小的 λ：残差应当更低（正则化更弱）
        IterativeShrinkageOptions weak = fista;
        weak.Lambda = 1e-4;
        const auto sharper = SparseRecovery<Float64>::IterativeShrinkage(a, b, weak);
        CHECK(sharper.Success);
        CHECK(sharper.RelativeResidual < accelerated.RelativeResidual);
    }

    // --------------------------------------------------------- 矩阵补全
    {
        CHECK_SECTION("Math108 / sparse recovery: low-rank matrix completion");

        const SizeType rows = 12, columns = 10;
        Matrix<Float64> truth(rows, columns);
        for (SizeType row = 0; row < rows; ++row)
        {
            for (SizeType column = 0; column < columns; ++column)
            {
                truth.At(row, column) =
                    3.0 * std::sin(0.4 * static_cast<Float64>(row + 1)) *
                        std::cos(0.3 * static_cast<Float64>(column + 1)) +
                    1.5 * std::cos(0.7 * static_cast<Float64>(row + 1)) *
                        std::sin(0.55 * static_cast<Float64>(column + 1));
            }
        }

        UInt64 state = 0x5EED1072ULL;
        Matrix<Float64> mask(rows, columns);
        Matrix<Float64> observed(rows, columns);
        SizeType observedCount = 0;
        for (SizeType row = 0; row < rows; ++row)
        {
            for (SizeType column = 0; column < columns; ++column)
            {
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                if ((state % 100) < 60)
                {
                    mask.At(row, column) = 1.0;
                    observed.At(row, column) = truth.At(row, column);
                    ++observedCount;
                }
            }
        }
        CHECK(observedCount == 80);

        MatrixCompletionOptions options;
        options.MaximumIterations = 2000;
        options.Tolerance = 1e-12;
        const auto result =
            SparseRecovery<Float64>::CompleteMatrix(observed, mask, options);

        CHECK(result.Success);
        CHECK(result.Completed.RowCount() == rows);
        CHECK(result.Completed.ColumnCount() == columns);
        // λ 自动取 0.01·(观测元素均方根)
        CHECK(result.Lambda > 0.0);
        CHECK(result.Lambda < 1.0);

        // 必须真的迭代过。这条是第 108 轮修掉的缺陷：
        // 旧实现先回填再测变化量，已观测位置的差值恒为 0，
        // 于是第 2 轮就退出，补全结果几乎全零（隐藏位置误差 0.998）。
        CHECK(result.Iterations > 10);

        // 观测位置必须被精确回填
        Float64 worstObserved = 0.0;
        for (SizeType row = 0; row < rows; ++row)
        {
            for (SizeType column = 0; column < columns; ++column)
            {
                if (mask.At(row, column) == 0.0) { continue; }
                worstObserved = std::fmax(
                    worstObserved,
                    std::fabs(result.Completed.At(row, column) - truth.At(row, column)));
            }
        }
        CHECK(worstObserved == 0.0);

        // 隐藏位置（真正的泛化度量）：numpy 参考 soft-impute 在同一 λ 下是 0.177，
        // 本实现实测 0.186，取 3 倍容差。
        Float64 missedSquared = 0.0;
        Float64 missedTotal = 0.0;
        for (SizeType row = 0; row < rows; ++row)
        {
            for (SizeType column = 0; column < columns; ++column)
            {
                if (mask.At(row, column) != 0.0) { continue; }
                const Float64 delta = result.Completed.At(row, column) -
                                      truth.At(row, column);
                missedSquared += delta * delta;
                missedTotal += truth.At(row, column) * truth.At(row, column);
            }
        }
        const Float64 hiddenError = std::sqrt(missedSquared / missedTotal);
        CHECK(hiddenError < 0.25);

        // 数值秩必须对**软阈值解**（回填之前）来量，那样才反映 λ 的作用。
        // numpy 参考 soft-impute 在 λ = 1.407848e-02 下收缩后的矩阵秩也是 4。
        // 这是第 108 轮修掉的第二个缺陷：旧实现对回填后的矩阵测秩，
        // 而回填会把秩抬回 min(rows, columns) = 10，λ 再大也测不出差别。
        CHECK(result.NumericalRank == 4);

        // 更强的正则化必须把数值秩压下来（这是核范数的定义性行为）
        MatrixCompletionOptions strong = options;
        strong.Lambda = 0.5;
        const auto lowRank =
            SparseRecovery<Float64>::CompleteMatrix(observed, mask, strong);
        CHECK(lowRank.Success);
        CHECK(lowRank.NumericalRank < result.NumericalRank);
    }

    // --------------------------------------------------------- 退化输入
    {
        CHECK_SECTION("Math108 / sparse recovery: degenerate inputs reject cleanly");

        Matrix<Float64> empty;
        Matrix<Float64> column(3, 1);
        OmpOptions omp;
        IterativeShrinkageOptions ista;
        MatrixCompletionOptions completion;

        CHECK(!SparseRecovery<Float64>::OrthogonalMatchingPursuit(
                   empty, empty, omp).Success);

        Matrix<Float64> a(3, 4);
        CHECK(!SparseRecovery<Float64>::OrthogonalMatchingPursuit(
                   a, empty, omp).Success);

        OmpOptions zeroSparsity;
        zeroSparsity.Sparsity = 0;
        CHECK(!SparseRecovery<Float64>::OrthogonalMatchingPursuit(
                   a, column, zeroSparsity).Success);

        // b 全零：零解是**精确解**，不是失败
        Matrix<Float64> zeros(3, 1);
        OmpOptions two;
        two.Sparsity = 2;
        const auto zeroResult =
            SparseRecovery<Float64>::OrthogonalMatchingPursuit(a, zeros, two);
        CHECK(zeroResult.Success);
        CHECK(zeroResult.L1Norm == 0.0);

        CHECK(!SparseRecovery<Float64>::IterativeShrinkage(empty, empty, ista).Success);

        // A 恒为零：没有任何可用的方向
        Matrix<Float64> zeroMatrix(3, 4);
        CHECK(!SparseRecovery<Float64>::IterativeShrinkage(
                   zeroMatrix, column, ista).Success);

        Matrix<Float64> shaped(4, 5);
        Matrix<Float64> noMask(4, 5);
        CHECK(!SparseRecovery<Float64>::CompleteMatrix(
                   shaped, noMask, completion).Success);

        Matrix<Float64> wrongMask(3, 3);
        CHECK(!SparseRecovery<Float64>::CompleteMatrix(
                   shaped, wrongMask, completion).Success);
    }
}
