#include "../ASL/Mathematics/TensorDecomposition.h"
#include <cstdio>
#include <cmath>

// 第 107 轮测试区：张量分解（CP / Tucker / HOSVD）
void TestRound107()
{
    using namespace ASL;
    using namespace ASL::Mathematics;

    // ---------------------------------------------------------------- 展开与折回
    {
        CHECK_SECTION("Math107 / tensor: unfold, fold, mode product");

        Collections::List<SizeType> shape;
        shape.Add(2); shape.Add(3); shape.Add(4);
        Tensor<Float64> tensor(shape);
        for (SizeType index = 0; index < tensor.Data.Count(); ++index)
        {
            tensor.Data[index] = static_cast<Float64>(index) * 0.125 - 1.0;
        }

        CHECK(tensor.Order() == 3);
        CHECK(tensor.Count() == 24);
        CHECK(!tensor.IsEmpty());

        // Unfold 的行数 = shape[mode]，列数 = 其余维之积
        for (SizeType mode = 0; mode < 3; ++mode)
        {
            const auto unfolded = TensorDecomposition<Float64>::Unfold(tensor, mode);
            CHECK(unfolded.RowCount() == shape[mode]);

            SizeType expected = 1;
            for (SizeType index = 0; index < 3; ++index)
            {
                if (index != mode) { expected *= shape[index]; }
            }
            CHECK(unfolded.ColumnCount() == expected);

            // Fold 必须与 Unfold 严格互逆（同一个内存序，差值应为 0）
            const auto back = TensorDecomposition<Float64>::Fold(unfolded, shape, mode);
            CHECK(back.Count() == tensor.Count());
            Float64 worst = 0.0;
            for (SizeType index = 0; index < tensor.Count(); ++index)
            {
                worst = std::fmax(worst, std::fabs(tensor.Data[index] - back.Data[index]));
            }
            CHECK(worst == 0.0);
        }

        // 与 numpy 的 np.moveaxis(X, mode, 0).reshape(...) 逐位一致：
        // Unfold(0) 的第 0 行就是原来的前 12 个元素（最后一维变化最快）
        const auto unfolded0 = TensorDecomposition<Float64>::Unfold(tensor, 0);
        CHECK(unfolded0.At(0, 0) == tensor.Data[0]);
        CHECK(unfolded0.At(0, 11) == tensor.Data[11]);
        CHECK(unfolded0.At(1, 0) == tensor.Data[12]);

        // ModeProduct：m 的列数必须等于 shape[mode]
        Matrix<Float64> matrix(5, 3);
        for (SizeType row = 0; row < 5; ++row)
        {
            for (SizeType column = 0; column < 3; ++column)
            {
                matrix.At(row, column) = 0.25 * static_cast<Float64>(row + 1) -
                                         0.1 * static_cast<Float64>(column + 1);
            }
        }
        const auto product = TensorDecomposition<Float64>::ModeProduct(tensor, matrix, 1);
        CHECK(product.Order() == 3);
        CHECK(product.Shape[0] == 2);
        CHECK(product.Shape[1] == 5);
        CHECK(product.Shape[2] == 4);

        // 用展开矩阵独立验算：product 的 mode-1 展开 = m · 原张量的 mode-1 展开
        const auto productUnfolded = TensorDecomposition<Float64>::Unfold(product, 1);
        const auto sourceUnfolded = TensorDecomposition<Float64>::Unfold(tensor, 1);
        Float64 worst = 0.0;
        for (SizeType row = 0; row < 5; ++row)
        {
            for (SizeType column = 0; column < sourceUnfolded.ColumnCount(); ++column)
            {
                Float64 sum = 0.0;
                for (SizeType inner = 0; inner < 3; ++inner)
                {
                    sum += matrix.At(row, inner) * sourceUnfolded.At(inner, column);
                }
                worst = std::fmax(worst, std::fabs(productUnfolded.At(row, column) - sum));
            }
        }
        CHECK(worst < 1e-14);

        // 非法参数一律返回空，不抛异常
        CHECK(TensorDecomposition<Float64>::Unfold(tensor, 5).RowCount() == 0);
        Matrix<Float64> wrongWidth(2, 2);
        CHECK(TensorDecomposition<Float64>::ModeProduct(tensor, wrongWidth, 1).IsEmpty());
    }

    // ---------------------------------------------------------------- CP-ALS
    {
        CHECK_SECTION("Math107 / tensor: CP-ALS recovers a planted rank-3 tensor");

        // 精确的秩 3 张量：X = Σ_r λ_r a_r ∘ b_r ∘ c_r
        Collections::List<SizeType> shape;
        shape.Add(5); shape.Add(6); shape.Add(4);
        Tensor<Float64> tensor(shape);

        const SizeType rank = 3;
        const Float64 weights[3] = {3.0, 2.0, 1.0};
        Matrix<Float64> factors[3] = {
            Matrix<Float64>(5, rank), Matrix<Float64>(6, rank), Matrix<Float64>(4, rank)};

        for (SizeType component = 0; component < rank; ++component)
        {
            for (SizeType index = 0; index < 5; ++index)
            {
                factors[0].At(index, component) =
                    std::sin(0.7 * static_cast<Float64>((index + 1) * (component + 1)) + 0.3);
            }
            for (SizeType index = 0; index < 6; ++index)
            {
                factors[1].At(index, component) =
                    std::cos(0.5 * static_cast<Float64>((index + 1) * (component + 1)) - 0.2);
            }
            for (SizeType index = 0; index < 4; ++index)
            {
                factors[2].At(index, component) =
                    std::sin(1.1 * static_cast<Float64>((index + 1) * (component + 1)) + 1.7);
            }
        }

        Collections::List<SizeType> indices;
        indices.Resize(3, 0);
        for (SizeType i = 0; i < 5; ++i)
        {
            for (SizeType j = 0; j < 6; ++j)
            {
                for (SizeType k = 0; k < 4; ++k)
                {
                    Float64 sum = 0.0;
                    for (SizeType component = 0; component < rank; ++component)
                    {
                        sum += weights[component] * factors[0].At(i, component) *
                               factors[1].At(j, component) * factors[2].At(k, component);
                    }
                    indices[0] = i; indices[1] = j; indices[2] = k;
                    tensor.Set(indices, sum);
                }
            }
        }

        CpOptions options;
        options.Rank = rank;
        options.MaximumIterations = 3000;
        options.Tolerance = 1e-13;
        const auto result = TensorDecomposition<Float64>::CpAls(tensor, options);

        CHECK(result.Success);
        CHECK(result.Error.IsEmpty());
        CHECK(result.Factors.Count() == 3);
        CHECK(result.Weights.Count() == rank);
        CHECK(result.DegenerateRanks == 0);

        // 因子列必须单位范数
        for (SizeType mode = 0; mode < 3; ++mode)
        {
            for (SizeType component = 0; component < rank; ++component)
            {
                Float64 sum = 0.0;
                for (SizeType row = 0; row < result.Factors[mode].RowCount(); ++row)
                {
                    const Float64 value = result.Factors[mode].At(row, component);
                    sum += value * value;
                }
                CHECK(std::fabs(std::sqrt(sum) - 1.0) < 1e-12);
            }
        }

        // 权重必须降序
        for (SizeType index = 1; index < result.Weights.Count(); ++index)
        {
            CHECK(std::fabs(result.Weights[index - 1]) >=
                  std::fabs(result.Weights[index]) - 1e-12);
        }

        // 关键断言：自报误差必须与实测重构误差一致。
        // 这条是第 107 轮修掉的缺陷：旧实现用 ‖X‖² − Σλ² 当残差，
        // 丢掉了因子之间（非正交）的交叉项，于是自报 0 而实测 0.633。
        const auto rebuilt = result.Reconstruct(tensor);
        Float64 residual = 0.0;
        Float64 total = 0.0;
        for (SizeType index = 0; index < tensor.Count(); ++index)
        {
            const Float64 delta = tensor.Data[index] - rebuilt.Data[index];
            residual += delta * delta;
            total += tensor.Data[index] * tensor.Data[index];
        }
        const Float64 measured = std::sqrt(residual) / std::sqrt(total);
        CHECK(std::fabs(measured - result.RelativeError) < 1e-12);
        // 张量是精确的秩 3，必须恢复到机器精度
        CHECK(measured < 1e-10);

        // 秩过大必须干净失败（不抛异常、带错误信息）
        Collections::List<SizeType> tiny;
        tiny.Add(3); tiny.Add(2); tiny.Add(2);
        Tensor<Float64> small(tiny);
        for (SizeType index = 0; index < small.Count(); ++index)
        {
            small.Data[index] = 0.1 * static_cast<Float64>(index) - 0.5;
        }
        CpOptions oversized;
        oversized.Rank = 100;
        const auto rejected = TensorDecomposition<Float64>::CpAls(small, oversized);
        CHECK(!rejected.Success);
        CHECK(!rejected.Error.IsEmpty());
    }

    // ---------------------------------------------------------------- HOSVD / HOOI
    {
        CHECK_SECTION("Math107 / tensor: HOSVD and HOOI (Tucker)");

        // 多线性张量：可分解成三个模式的函数之积，因此 Tucker 秩为 1
        Collections::List<SizeType> shape;
        shape.Add(6); shape.Add(5); shape.Add(4);
        Tensor<Float64> tensor(shape);
        Collections::List<SizeType> indices;
        indices.Resize(3, 0);
        for (SizeType i = 0; i < 6; ++i)
        {
            for (SizeType j = 0; j < 5; ++j)
            {
                for (SizeType k = 0; k < 4; ++k)
                {
                    indices[0] = i; indices[1] = j; indices[2] = k;
                    tensor.Set(indices, std::sin(0.9 * static_cast<Float64>(i) + 0.4) *
                                        std::cos(0.6 * static_cast<Float64>(j) - 0.2) *
                                        std::sin(1.3 * static_cast<Float64>(k) + 0.8));
                }
            }
        }

        // 满秩 HOSVD 必须精确
        TuckerOptions full;
        full.Ranks.Add(6); full.Ranks.Add(5); full.Ranks.Add(4);
        const auto exact = TensorDecomposition<Float64>::Hosvd(tensor, full);
        CHECK(exact.Success);
        CHECK(exact.Iterations == 0);
        CHECK(exact.RelativeError < 1e-14);
        for (SizeType mode = 0; mode < 3; ++mode)
        {
            CHECK(exact.ExplainedEnergy[mode] > 0.999999);
        }

        // 截断：秩 (3,3,2) 时每个模式组合起来会丢能量，但分解本身必须成功
        TuckerOptions truncated;
        truncated.Ranks.Add(3); truncated.Ranks.Add(3); truncated.Ranks.Add(2);
        const auto hosvd = TensorDecomposition<Float64>::Hosvd(tensor, truncated);
        CHECK(hosvd.Success);
        CHECK(hosvd.Core.Order() == 3);
        CHECK(hosvd.Core.Shape[0] == 3);
        CHECK(hosvd.Core.Shape[1] == 3);
        CHECK(hosvd.Core.Shape[2] == 2);

        const auto hooi = TensorDecomposition<Float64>::TuckerHooi(tensor, truncated);
        CHECK(hooi.Success);
        CHECK(hooi.Core.Order() == 3);
        CHECK(hooi.Core.Shape[0] == 3);

        // HOOI 从 HOSVD 出发迭代改进，误差不可能变大
        CHECK(hooi.RelativeError <= hosvd.RelativeError + 1e-12);

        // 因子列必须正交归一。这条是第 107 轮修掉的缺陷：
        // JacobiSvd 的停机判据只保证「列内积足够小」，实测残差 7.4e-4，
        // 现在显式补一次修正 Gram-Schmidt，残差降到 4.4e-16。
        for (SizeType mode = 0; mode < 3; ++mode)
        {
            const Matrix<Float64>& f = hooi.Factors[mode];
            CHECK(f.RowCount() == shape[mode]);
            for (SizeType p = 0; p < f.ColumnCount(); ++p)
            {
                for (SizeType q = 0; q < f.ColumnCount(); ++q)
                {
                    Float64 sum = 0.0;
                    for (SizeType row = 0; row < f.RowCount(); ++row)
                    {
                        sum += f.At(row, p) * f.At(row, q);
                    }
                    const Float64 target = (p == q) ? 1.0 : 0.0;
                    CHECK(std::fabs(sum - target) < 1e-12);
                }
            }
        }

        // 自报误差必须与实测重构误差一致（因子正交时 ‖G‖ = ‖X̂‖）
        const auto rebuilt = hooi.Reconstruct(tensor);
        CHECK(rebuilt.Order() == 3);
        Float64 residual = 0.0;
        Float64 total = 0.0;
        for (SizeType index = 0; index < tensor.Count(); ++index)
        {
            const Float64 delta = tensor.Data[index] - rebuilt.Data[index];
            residual += delta * delta;
            total += tensor.Data[index] * tensor.Data[index];
        }
        const Float64 measured = std::sqrt(residual) / std::sqrt(total);
        CHECK(std::fabs(measured - hooi.RelativeError) < 1e-12);
    }

    // ---------------------------------------------------------------- 退化输入
    {
        CHECK_SECTION("Math107 / tensor: degenerate input handling");

        Tensor<Float64> empty;
        CHECK(empty.IsEmpty());
        CHECK(empty.Order() == 0);

        CpOptions cpOptions;
        TuckerOptions tuckerOptions;
        CHECK(!TensorDecomposition<Float64>::CpAls(empty, cpOptions).Success);
        CHECK(!TensorDecomposition<Float64>::Hosvd(empty, tuckerOptions).Success);
        CHECK(!TensorDecomposition<Float64>::TuckerHooi(empty, tuckerOptions).Success);

        // 一阶张量（向量）不是矩阵/张量分解的对象
        Collections::List<SizeType> flat;
        flat.Add(7);
        Tensor<Float64> vector(flat);
        CHECK(!TensorDecomposition<Float64>::CpAls(vector, cpOptions).Success);
        CHECK(!TensorDecomposition<Float64>::Hosvd(vector, tuckerOptions).Success);

        // 秩为 0 必须被拒
        Collections::List<SizeType> square;
        square.Add(3); square.Add(3);
        Tensor<Float64> matrix(square);
        CpOptions zeroRank;
        zeroRank.Rank = 0;
        CHECK(!TensorDecomposition<Float64>::CpAls(matrix, zeroRank).Success);

        // 二阶张量的展开就是普通矩阵
        const auto unfolded = TensorDecomposition<Float64>::Unfold(matrix, 0);
        CHECK(unfolded.RowCount() == 3);
        CHECK(unfolded.ColumnCount() == 3);

        // 元素访问
        Collections::List<SizeType> shape;
        shape.Add(2); shape.Add(3);
        Tensor<Float64> small(shape);
        Collections::List<SizeType> at;
        at.Add(1); at.Add(2);
        CHECK(small.Set(at, 4.5));
        CHECK(small.At(at) == 4.5);
        at[0] = 5;
        CHECK(small.At(at) == 0.0);        // 越界读返回 0
        CHECK(!small.Set(at, 1.0));        // 越界写返回 false
    }
}
