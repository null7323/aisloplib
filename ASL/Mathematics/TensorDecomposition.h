#pragma once

// ============================================================================
//  ASL/Mathematics/TensorDecomposition.h
//  张量分解：mode-n 展开、CP（CANDECOMP/PARAFAC）、Tucker、HOSVD
//
//  为什么需要这个模块
//  --------------------------------------------------------------------------
//  库里的 `Matrix` / `SparseEigen` / `NonlinearLeastSquares` 都只处理**二阶**张量
//  （矩阵）。但很多真实数据是三阶甚至更高阶的：
//
//  * 彩色视频 = 高 × 宽 × 通道 × 时间
//  * 用户-商品-时间 = 三阶评分张量
//  * 化学光谱 = 样本 × 激发波长 × 发射波长
//
//  对这些数据强行 flatten 成矩阵会丢失模式结构，而"把每一维当成独立维度处理"
//  的朴素做法会得到一堆互不一致的因子矩阵。张量分解给出的正是
//  "每个模式一个因子矩阵 + 一个核心张量/权重向量"的一致分解。
//
//  两个主要分解
//  --------------------------------------------------------------------------
//  **CP（CANDECOMP/PARAFAC）**：把张量写成 R 个秩一张量之和
//      X ≈ Σ_{r=1..R} λ_r · a_r ∘ b_r ∘ c_r
//  优点：唯一（在温和条件下，Kruskal 定理），因子可解释。
//  缺点：确定秩是 NP-hard；ALS 可能停在退化解（两个因子趋于无穷、另一个趋于 0）。
//
//  **Tucker**：把张量写成核心张量乘以每个模式的因子矩阵
//      X ≈ G ×₁ A ×₂ B ×₃ C
//  优点：稳定，总能收敛到局部最优；核心张量 G 保留模式间的高阶交互。
//  缺点：不唯一（因子可任意旋转，只要核心张量同步反旋转）。
//  **HOSVD** 是 Tucker 的非迭代初始化：每个模式的因子矩阵取该模式展开矩阵的
//  **左奇异向量**。它是 Tucker 的一个合法解（不是最优），但对截断误差有
//  最优性质（Eckart-Young 在每个模式上独立成立）。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 数据表示用**扁平数组 + 形状向量**（row-major），不引入 N 维模板。
//    `Tensor<Float64>` 的 `Data[i]` 对应多维下标按行主序展开，
//    stride[k] = ∏_{j>k} shape[j]。
//  * mode-n 展开：把第 n 维变到第一维，其余维按原序展开成列。
//    即 `Unfold(X, n)(i_n, j)`，j 是其余维的混合下标。
//  * mode-n 乘积：`(X ×_n M)(i_1..i_n..i_N) = Σ_{i_n} X(...) · M(i_n', i_n)`，
//    即对第 n 维做一次矩阵乘。
//  * CP 的 ALS 每一步是解 R 个互相独立的线性最小二乘（Matricized 形式），
//    用已有的 `JacobiSvd` 求伪逆，不重复实现正规方程。
//  * 退化检测：ALS 收敛后若某个 λ_r / ‖a_r‖ 的比例失衡，报 `DegenerateRanks`。
//    这不是"失败"，而是 CP 的已知行为，显式报出来比静默给出垃圾因子好。
//
//  约定
//  --------------------------------------------------------------------------
//  * 所有分解的**分量按权重/能量降序**返回，便于直接截断。
//  * 因子矩阵的列是单位向量（CP 的权重放在 `Weights`，Tucker 的放在核心张量里）。
//  * 空张量、形状含 0、秩 ≤ 0 一律返回 `Success = false` + 明确 `Error`，
//    不抛异常（与 `OdeSolver`、`SubspaceMethods` 一致）。
//  * 迭代上限与容差都由 options 结构显式给出，不用魔数。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Math.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Mathematics/Matrix.h"
#include "../Mathematics/NumericalAlgebra.h"

namespace ASL::Mathematics
{
    /// <summary>张量的形状与数据（行主序扁平数组）。</summary>
    /// <remarks>
    /// <para>
    /// 下标换算：对形状 (s₀, s₁, …, s_{N-1})，线性下标
    /// = i₀·s₁·s₂·… + i₁·s₂·… + … + i_{N-1}。
    /// 也就是最后一维变化最快（row-major / C 顺序）。
    /// </para>
    /// <para>
    /// 不提供 N 维 operator()：那需要变长参数或 initializer_list，
    /// 前者在头文件库里容易退化成递归模板爆炸，后者每次调用都构造一个容器。
    /// 需要频繁访问时用 <see cref="Strides"/> 自己算下标，或先调用
    /// <see cref="Unfold"/> 转成矩阵。
    /// </para>
    /// </remarks>
    template <typename T = Float64>
    struct Tensor
    {
        /// <summary>每个模式的长度；空表示未初始化。</summary>
        Collections::List<SizeType> Shape;

        /// <summary>行主序扁平数据，长度 = ∏ Shape。</summary>
        Collections::List<T> Data;

        /// <summary>构造空张量。</summary>
        Tensor() = default;

        /// <summary>按给定形状构造零张量。</summary>
        /// <param name="shape">每个模式的长度。</param>
        explicit Tensor(const Collections::List<SizeType>& shape)
            : Shape(shape)
        {
            SizeType total = 1;
            for (SizeType index = 0; index < shape.Count(); ++index)
            {
                if (shape[index] == 0) { total = 0; break; }
                total *= shape[index];
            }
            Data.Resize(total, static_cast<T>(0));
        }

        /// <summary>按给定形状与初值构造。</summary>
        /// <param name="shape">每个模式的长度。</param>
        /// <param name="data">行主序数据；长度不足时余下补 0，超出时忽略。</param>
        Tensor(const Collections::List<SizeType>& shape, const Collections::List<T>& data)
            : Shape(shape)
        {
            SizeType total = 1;
            for (SizeType index = 0; index < shape.Count(); ++index)
            {
                if (shape[index] == 0) { total = 0; break; }
                total *= shape[index];
            }
            Data.Resize(total, static_cast<T>(0));
            const SizeType copy = data.Count() < total ? data.Count() : total;
            for (SizeType index = 0; index < copy; ++index) { Data[index] = data[index]; }
        }

        /// <summary>阶数（模式个数）。</summary>
        /// <returns>Shape 的长度。</returns>
        [[nodiscard]] SizeType Order() const noexcept { return Shape.Count(); }

        /// <summary>元素总数。</summary>
        /// <returns>Data 的长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return Data.Count(); }

        /// <summary>是否为空张量（无模式或任一模式长度为 0）。</summary>
        /// <returns>无法安全访问任何元素时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            if (Shape.IsEmpty() || Data.IsEmpty()) { return true; }
            const SizeType ShapeCount = Shape.Count();
            for (SizeType index = 0; index < ShapeCount; ++index)
            {
                if (Shape[index] == 0) { return true; }
            }
            return false;
        }

        /// <summary>按模式索引计算行主序步长。</summary>
        /// <returns>长度等于 Order() 的步长表；最后一维步长为 1。</returns>
        [[nodiscard]] Collections::List<SizeType> Strides() const
        {
            Collections::List<SizeType> strides;
            const SizeType order = Order();
            strides.Resize(order, 1);
            for (SizeType index = order; index > 1; --index)
            {
                strides[index - 2] = strides[index - 1] * Shape[index - 1];
            }
            return strides;
        }

        /// <summary>按多维下标读取元素。</summary>
        /// <param name="indices">长度必须等于 Order()。</param>
        /// <returns>元素值；下标非法时返回 0。</returns>
        [[nodiscard]] T At(const Collections::List<SizeType>& indices) const
        {
            if (indices.Count() != Order()) { return static_cast<T>(0); }
            const Collections::List<SizeType> strides = Strides();
            SizeType flat = 0;
            const SizeType indicesCount = indices.Count();
            for (SizeType index = 0; index < indicesCount; ++index)
            {
                if (indices[index] >= Shape[index]) { return static_cast<T>(0); }
                flat += indices[index] * strides[index];
            }
            return flat < Data.Count() ? Data[flat] : static_cast<T>(0);
        }

        /// <summary>按多维下标写入元素。</summary>
        /// <param name="indices">长度必须等于 Order()。</param>
        /// <param name="value">写入值。</param>
        /// <returns>下标合法且写入成功时返回 true。</returns>
        bool Set(const Collections::List<SizeType>& indices, T value)
        {
            if (indices.Count() != Order()) { return false; }
            const Collections::List<SizeType> strides = Strides();
            SizeType flat = 0;
            for (SizeType index = 0; index < indices.Count(); ++index)
            {
                if (indices[index] >= Shape[index]) { return false; }
                flat += indices[index] * strides[index];
            }
            if (flat >= Data.Count()) { return false; }
            Data[flat] = value;
            return true;
        }

        /// <summary>Frobenius 范数。</summary>
        /// <returns>所有元素平方和的平方根。</returns>
        [[nodiscard]] T FrobeniusNorm() const
        {
            T sum = static_cast<T>(0);
            const SizeType DataCount = Data.Count();
            for (SizeType index = 0; index < DataCount; ++index)
            {
                sum += Data[index] * Data[index];
            }
            return std::sqrt(sum);
        }
    };

    /// <summary>CP 分解结果。</summary>
    template <typename T = Float64>
    struct CpDecompositionResult
    {
        /// <summary>每个模式一个因子矩阵：Factor[n] 是 shape[n] × Rank。</summary>
        Collections::List<Matrix<T>> Factors;

        /// <summary>每个分量的权重 λ_r（降序，长度 = Rank）。</summary>
        Collections::List<T> Weights;

        /// <summary>实际迭代次数。</summary>
        SizeType Iterations = 0;

        /// <summary>最终的相对重构误差 ‖X − X̂‖_F / ‖X‖_F。</summary>
        T RelativeError = static_cast<T>(0);

        /// <summary>被判定为退化的分量个数（0 表示没有）。</summary>
        /// <remarks>
        /// CP-ALS 的经典失效模式：两个因子范数暴涨、第三个趋零，乘积不变
        /// 但单个因子已经没有意义。这里统计 |λ_r| 小于最大 |λ| 的 1e-6 倍
        /// 或者任一因子范数超出 1e6 的分量个数。
        /// </remarks>
        SizeType DegenerateRanks = 0;

        /// <summary>分解是否成功（收敛或达到迭代上限且残差有限）。</summary>
        bool Success = false;

        /// <summary>失败原因（成功时为空）。</summary>
        String Error;

        /// <summary>按给定秩重构完整张量。</summary>
        /// <param name="reference">参考张量（只用它的 Shape）。</param>
        /// <returns>重构张量；失败或未初始化时返回空张量。</returns>
        [[nodiscard]] Tensor<T> Reconstruct(const Tensor<T>& reference) const;
    };

    /// <summary>Tucker 分解结果。</summary>
    template <typename T = Float64>
    struct TuckerDecompositionResult
    {
        /// <summary>核心张量 G（形状 = 各模式的保留秩）。</summary>
        Tensor<T> Core;

        /// <summary>每个模式一个正交因子矩阵：Factors[n] 是 shape[n] × rank[n]。</summary>
        Collections::List<Matrix<T>> Factors;

        /// <summary>实际迭代次数（HOSVD 为 0）。</summary>
        SizeType Iterations = 0;

        /// <summary>最终的相对重构误差。</summary>
        T RelativeError = static_cast<T>(0);

        /// <summary>每个模式保留的能量比例（奇异值平方和 / 总和，降序前的原始比例）。</summary>
        Collections::List<T> ExplainedEnergy;

        /// <summary>分解是否成功。</summary>
        bool Success = false;

        /// <summary>失败原因（成功时为空）。</summary>
        String Error;

        /// <summary>按核心张量与因子重构完整张量。</summary>
        /// <param name="reference">参考张量（只用它的 Shape）。</param>
        /// <returns>重构张量；失败或未初始化时返回空张量。</returns>
        [[nodiscard]] Tensor<T> Reconstruct(const Tensor<T>& reference) const;
    };

    /// <summary>CP-ALS 的迭代控制参数。</summary>
    struct CpOptions
    {
        /// <summary>分量个数 R（秩）。</summary>
        SizeType Rank = 4;

        /// <summary>最大迭代轮数。</summary>
        SizeType MaximumIterations = 500;

        /// <summary>相对误差改善量低于此值时判为收敛。</summary>
        Float64 Tolerance = 1e-9;

        /// <summary>随机初值的种子（0 表示用固定默认种子，保证可复现）。</summary>
        UInt64 Seed = 0x5EED1060ULL;

        /// <summary>因子范数超过此值判为退化。</summary>
        Float64 DegenerateNormThreshold = 1e6;

        /// <summary>|λ_r| 低于最大 |λ| 的此比例时判为退化。</summary>
        Float64 DegenerateWeightRatio = 1e-6;
    };

    /// <summary>Tucker / HOSVD 的迭代控制参数。</summary>
    struct TuckerOptions
    {
        /// <summary>每个模式保留的秩；为空表示按 Tolerance 自动从奇异值确定。</summary>
        Collections::List<SizeType> Ranks;

        /// <summary>自动定秩时的奇异值能量截断阈值。</summary>
        Float64 Tolerance = 1e-9;

        /// <summary>HOOI 最大迭代轮数（HOSVD 固定为 0）。</summary>
        SizeType MaximumIterations = 200;

        /// <summary>核心张量相对变化低于此值时判为收敛。</summary>
        Float64 ConvergenceTolerance = 1e-10;
    };

    /// <summary>张量分解的静态方法集合。</summary>
    /// <remarks>
    /// 全部方法都是无状态的静态函数，与 <see cref="MatrixDecomposition"/>、
    /// <see cref="SubspaceMethods"/> 的组织方式一致。
    /// </remarks>
    template <typename T>
    class TensorDecomposition final
    {
    public:
        /// <summary>mode-n 展开（matricization）：把第 n 维放到行、其余维混合成列。</summary>
        /// <param name="tensor">输入张量，阶数 ≥ 1。</param>
        /// <param name="mode">展开的模式下标，0 起。</param>
        /// <returns>shape[mode] × (∏_{j≠mode} shape[j]) 的矩阵；参数非法时返回空矩阵。</returns>
        /// <remarks>
        /// 列下标的顺序遵循「其余维按原序、最后一维变化最快」，与 numpy 的
        /// <c>np.moveaxis(X, mode, 0).reshape(shape[mode], -1)</c> 一致。
        /// 这个一致性是外部 oracle 比对的前提，改动前必须同步改测试。
        /// </remarks>
        [[nodiscard]] static Matrix<T> Unfold(const Tensor<T>& tensor, SizeType mode);

        /// <summary>mode-n 展开的逆运算：把矩阵折回张量。</summary>
        /// <param name="matrix">展开后的矩阵，行数必须等于 shape[mode]。</param>
        /// <param name="shape">目标形状。</param>
        /// <param name="mode">折回的模式下标。</param>
        /// <returns>折回的张量；行列数不匹配时返回空张量。</returns>
        [[nodiscard]] static Tensor<T> Fold(const Matrix<T>& matrix,
                                            const Collections::List<SizeType>& shape,
                                            SizeType mode);

        /// <summary>mode-n 乘积 X ×_n M。</summary>
        /// <param name="tensor">输入张量。</param>
        /// <param name="matrix">左乘矩阵，列数必须等于 shape[mode]。</param>
        /// <param name="mode">作用在哪个模式上。</param>
        /// <returns>形状为「shape 但第 mode 维换成 matrix 行数」的张量；参数非法时为空。</returns>
        [[nodiscard]] static Tensor<T> ModeProduct(const Tensor<T>& tensor,
                                                   const Matrix<T>& matrix,
                                                   SizeType mode);

        /// <summary>CP 分解（交替最小二乘）。</summary>
        /// <param name="tensor">输入张量，阶数 ≥ 2。</param>
        /// <param name="options">秩、迭代上限、容差、随机种子。</param>
        /// <returns>因子矩阵、权重、迭代次数、相对误差与退化分量个数。</returns>
        /// <remarks>
        /// 每轮按序更新每个模式的因子矩阵：把当前模式的展开矩阵固定住、
        /// 其余因子做 Khatri-Rao 积，解一个 R 列的线性最小二乘。
        /// 用 <see cref="NumericalAlgebra::JacobiSvd"/> 求伪逆而不是正规方程，
        /// 因为 Khatri-Rao 积在秩接近维数时条件数很差，正规方程会把误差平方。
        /// </remarks>
        [[nodiscard]] static CpDecompositionResult<T> CpAls(const Tensor<T>& tensor,
                                                           const CpOptions& options);

        /// <summary>Tucker 分解（HOOI 迭代）。</summary>
        /// <param name="tensor">输入张量，阶数 ≥ 2。</param>
        /// <param name="options">各模式保留秩、自动定秩阈值、迭代上限。</param>
        /// <returns>核心张量、正交因子矩阵、迭代次数、相对误差与各模式解释能量比。</returns>
        [[nodiscard]] static TuckerDecompositionResult<T> TuckerHooi(
            const Tensor<T>& tensor, const TuckerOptions& options);

        /// <summary>HOSVD：非迭代的 Tucker 初始化（各模式取展开矩阵的左奇异向量）。</summary>
        /// <param name="tensor">输入张量，阶数 ≥ 2。</param>
        /// <param name="options">各模式保留秩或自动定秩阈值。</param>
        /// <returns>核心张量、因子矩阵、各模式解释能量比。</returns>
        /// <remarks>
        /// HOSVD 的核心张量**不是**对角/超对角的，也不保证最优截断 —— 它只是在每个
        /// 模式上单独最优。要得到最优 Tucker 需要接 HOOI 迭代。
        /// 这个区别在测试里被显式验证：HOSVD 的误差必须 ≥ HOOI 的误差。
        /// </remarks>
        [[nodiscard]] static TuckerDecompositionResult<T> Hosvd(const Tensor<T>& tensor,
                                                                const TuckerOptions& options);
    };

    // ------------------------------------------------------------------------
    //  实现
    // ------------------------------------------------------------------------

    template <typename T>
    /// <summary>函数 <c>Reconstruct</c>：按参数完成对应操作。</summary>
    /// <param name="reference">输入参数 <c>reference</c>。</param>
    /// <returns>操作结果。</returns>
    Tensor<T> CpDecompositionResult<T>::Reconstruct(const Tensor<T>& reference) const
    {
        Tensor<T> output;
        if (!Success || reference.IsEmpty() || Factors.IsEmpty()) { return output; }

        const SizeType order = reference.Order();
        if (Factors.Count() != order) { return output; }

        output = Tensor<T>(reference.Shape);
        const Collections::List<SizeType> strides = output.Strides();
        Collections::List<SizeType> indices;
        indices.Resize(order, 0);

        const SizeType rank = Weights.Count();
        for (SizeType flat = 0; flat < output.Data.Count(); ++flat)
        {
            // 把 flat 拆成多维下标
            SizeType remainder = flat;
            for (SizeType mode = 0; mode < order; ++mode)
            {
                indices[mode] = strides[mode] == 0 ? 0 : remainder / strides[mode];
                remainder = strides[mode] == 0 ? 0 : remainder % strides[mode];
            }

            T value = static_cast<T>(0);
            for (SizeType component = 0; component < rank; ++component)
            {
                T product = Weights[component];
                for (SizeType mode = 0; mode < order; ++mode)
                {
                    product *= Factors[mode].At(indices[mode], component);
                }
                value += product;
            }
            output.Data[flat] = value;
        }
        return output;
    }

    template <typename T>
    /// <summary>函数 <c>Reconstruct</c>：按参数完成对应操作。</summary>
    /// <param name="reference">输入参数 <c>reference</c>。</param>
    /// <returns>操作结果。</returns>
    Tensor<T> TuckerDecompositionResult<T>::Reconstruct(const Tensor<T>& reference) const
    {
        Tensor<T> output;
        if (!Success || reference.IsEmpty() || Factors.IsEmpty()) { return output; }
        if (Core.IsEmpty()) { return output; }

        const SizeType order = reference.Order();
        if (Factors.Count() != order || Core.Order() != order) { return output; }

        // 先按核心张量的形状展开成完整张量，再逐个模式乘回因子矩阵：
        //   X = G ×₁ A ×₂ B … 等价于对每个模式做一次「从保留秩映射回原维度」。
        Tensor<T> current = Core;
        for (SizeType mode = 0; mode < order; ++mode)
        {
            current = TensorDecomposition<T>::ModeProduct(current, Factors[mode], mode);
            if (current.IsEmpty()) { return output; }
        }
        if (current.Shape.Count() != reference.Shape.Count()) { return output; }
        for (SizeType mode = 0; mode < order; ++mode)
        {
            if (current.Shape[mode] != reference.Shape[mode]) { return output; }
        }
        return current;
    }

    template <typename T>
    /// <summary>函数 <c>Unfold</c>：按参数完成对应操作。</summary>
    /// <param name="tensor">输入参数 <c>tensor</c>。</param>
    /// <param name="mode">输入参数 <c>mode</c>。</param>
    /// <returns>操作结果。</returns>
    Matrix<T> TensorDecomposition<T>::Unfold(const Tensor<T>& tensor, SizeType mode)
    {
        Matrix<T> output;
        if (tensor.IsEmpty() || mode >= tensor.Order()) { return output; }

        const SizeType order = tensor.Order();
        const Collections::List<SizeType>& shape = tensor.Shape;
        const SizeType rows = shape[mode];

        SizeType columns = 1;
        for (SizeType index = 0; index < order; ++index)
        {
            if (index != mode) { columns *= shape[index]; }
        }

        output = Matrix<T>(rows, columns);
        const Collections::List<SizeType> strides = tensor.Strides();

        // 对「其余维」建立一套独立的下标枚举，最后一维变化最快。
        SizeType otherOrder = order - 1;
        Collections::List<SizeType> otherShape;
        Collections::List<SizeType> otherStrides;
        otherShape.Resize(otherOrder, 1);
        otherStrides.Resize(otherOrder, 1);
        {
            SizeType cursor = 0;
            for (SizeType index = 0; index < order; ++index)
            {
                if (index == mode) { continue; }
                otherShape[cursor++] = shape[index];
            }
            // 行主序步长：最后一维为 1
            SizeType running = 1;
            for (SizeType index = otherOrder; index > 0; --index)
            {
                otherStrides[index - 1] = running;
                running *= otherShape[index - 1];
            }
        }

        Collections::List<SizeType> indices;
        indices.Resize(order, 0);
        for (SizeType column = 0; column < columns; ++column)
        {
            SizeType remainder = column;
            SizeType cursor = 0;
            for (SizeType index = 0; index < order; ++index)
            {
                if (index == mode) { continue; }
                indices[index] = otherStrides[cursor] == 0
                    ? 0 : remainder / otherStrides[cursor];
                remainder = otherStrides[cursor] == 0
                    ? 0 : remainder % otherStrides[cursor];
                ++cursor;
            }

            for (SizeType row = 0; row < rows; ++row)
            {
                indices[mode] = row;
                SizeType flat = 0;
                for (SizeType index = 0; index < order; ++index)
                {
                    flat += indices[index] * strides[index];
                }
                output.At(row, column) = flat < tensor.Data.Count()
                    ? tensor.Data[flat] : static_cast<T>(0);
            }
        }
        return output;
    }

    template <typename T>
    /// <summary>函数 <c>Fold</c>：按参数完成对应操作。</summary>
    /// <param name="matrix">输入参数 <c>matrix</c>。</param>
    /// <param name="shape">输入参数 <c>shape</c>。</param>
    /// <param name="mode">输入参数 <c>mode</c>。</param>
    /// <returns>操作结果。</returns>
    Tensor<T> TensorDecomposition<T>::Fold(const Matrix<T>& matrix,
                                        const Collections::List<SizeType>& shape,
                                        SizeType mode)
    {
        Tensor<T> output;
        if (shape.IsEmpty() || mode >= shape.Count()) { return output; }
        if (matrix.RowCount() == 0 || matrix.ColumnCount() == 0) { return output; }
        if (matrix.RowCount() != shape[mode]) { return output; }

        SizeType expected = 1;
        for (SizeType index = 0; index < shape.Count(); ++index)
        {
            if (shape[index] == 0) { return output; }
            if (index != mode) { expected *= shape[index]; }
        }
        if (matrix.ColumnCount() != expected) { return output; }

        output = Tensor<T>(shape);
        const SizeType order = shape.Count();
        const Collections::List<SizeType> strides = output.Strides();

        Collections::List<SizeType> indices;
        indices.Resize(order, 0);
        const SizeType columns = matrix.ColumnCount();
        for (SizeType column = 0; column < columns; ++column)
        {
            SizeType remainder = column;
            SizeType running = 1;
            // 其余维按「最后一维变化最快」拆分，与 Unfold 严格互逆。
            Collections::List<SizeType> otherStrides;
            otherStrides.Resize(order, 0);
            for (SizeType index = order; index > 0; --index)
            {
                const SizeType dim = index - 1;
                if (dim == mode) { continue; }
                otherStrides[dim] = running;
                running *= shape[dim];
            }
            for (SizeType index = 0; index < order; ++index)
            {
                if (index == mode) { continue; }
                indices[index] = otherStrides[index] == 0
                    ? 0 : remainder / otherStrides[index];
                remainder = otherStrides[index] == 0
                    ? 0 : remainder % otherStrides[index];
            }

            for (SizeType row = 0; row < matrix.RowCount(); ++row)
            {
                indices[mode] = row;
                SizeType flat = 0;
                for (SizeType index = 0; index < order; ++index)
                {
                    flat += indices[index] * strides[index];
                }
                if (flat < output.Data.Count()) { output.Data[flat] = matrix.At(row, column); }
            }
        }
        return output;
    }

    template <typename T>
    /// <summary>函数 <c>ModeProduct</c>：按参数完成对应操作。</summary>
    /// <param name="tensor">输入参数 <c>tensor</c>。</param>
    /// <param name="matrix">输入参数 <c>matrix</c>。</param>
    /// <param name="mode">输入参数 <c>mode</c>。</param>
    /// <returns>操作结果。</returns>
    Tensor<T> TensorDecomposition<T>::ModeProduct(const Tensor<T>& tensor,
                                               const Matrix<T>& matrix,
                                               SizeType mode)
    {
        Tensor<T> output;
        if (tensor.IsEmpty() || mode >= tensor.Order()) { return output; }
        if (matrix.ColumnCount() != tensor.Shape[mode]) { return output; }
        if (matrix.RowCount() == 0) { return output; }

        // X ×_n M：先展开成 (shape[n] × rest)，乘完 M 后折回，
        // 形状里第 mode 维换成 M 的行数。这样只需要 Unfold/Fold 两个原语。
        const Matrix<T> unfolded = Unfold(tensor, mode);
        if (unfolded.RowCount() == 0) { return output; }

        Matrix<T> product = Matrix<T>(matrix.RowCount(), unfolded.ColumnCount());
        for (SizeType row = 0; row < matrix.RowCount(); ++row)
        {
            for (SizeType column = 0; column < unfolded.ColumnCount(); ++column)
            {
                T sum = static_cast<T>(0);
                for (SizeType inner = 0; inner < matrix.ColumnCount(); ++inner)
                {
                    sum += matrix.At(row, inner) * unfolded.At(inner, column);
                }
                product.At(row, column) = sum;
            }
        }

        Collections::List<SizeType> shape = tensor.Shape;
        shape[mode] = matrix.RowCount();
        return Fold(product, shape, mode);
    }
    // ------------------------------------------------------------------------
    //  CP-ALS / HOSVD / HOOI
    // ------------------------------------------------------------------------

    /// <summary>张量分解的内部辅助（不属于公开 API）。</summary>
    namespace TensorDetail
    {
        /// <summary>用固定种子的 xorshift64 填一个 [0,1) 矩阵（结果可复现）。</summary>
        template <typename T>
        Matrix<T> RandomFactor(SizeType rows, SizeType columns, UInt64 seed)
        {
            Matrix<T> output(rows, columns);
            UInt64 state = seed == 0 ? 1ULL : seed;
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    state ^= state << 13;
                    state ^= state >> 7;
                    state ^= state << 17;
                    output.At(row, column) = static_cast<T>(state >> 11) /
                        static_cast<T>(9007199254740992.0L);
                }
            }
            return output;
        }

        /// <summary>把矩阵每一列归一化；返回每列的原始范数。</summary>
        template <typename T>
        Collections::List<T> NormalizeColumns(Matrix<T>& matrix)
        {
            Collections::List<T> norms;
            norms.Resize(matrix.ColumnCount(), static_cast<T>(0));
            for (SizeType column = 0; column < matrix.ColumnCount(); ++column)
            {
                T sum = static_cast<T>(0);
                for (SizeType row = 0; row < matrix.RowCount(); ++row)
                {
                    const T value = matrix.At(row, column);
                    sum += value * value;
                }
                const T norm = std::sqrt(sum);
                norms[column] = norm;
                if (norm > static_cast<T>(0))
                {
                    for (SizeType row = 0; row < matrix.RowCount(); ++row)
                    {
                        matrix.At(row, column) = matrix.At(row, column) / norm;
                    }
                }
            }
            return norms;
        }

        /// <summary>把矩阵的列做成标准正交基（修正 Gram-Schmidt）。</summary>
        /// <remarks>
        /// 依赖于线性相关的列（新列在已有基上的投影几乎等于原列）会被置零后
        /// 用一个坐标轴向量补齐 —— 宁可给出一个任意的正交方向，也不要留下
        /// 一个范数接近 0 的「正交」列，那会让下游的范数计算全部失真。
        /// </remarks>
        template <typename T>
        void Orthonormalize(Matrix<T>& matrix)
        {
            const SizeType rows = matrix.RowCount();
            const SizeType columns = matrix.ColumnCount();
            if (rows == 0 || columns == 0) { return; }

            const T tiny = std::numeric_limits<T>::epsilon() *
                static_cast<T>(rows > 0 ? rows : 1);
            for (SizeType column = 0; column < columns; ++column)
            {
                // 对已有的正交列做两次投影（一次不够：MGS 的舍入会累积）。
                for (int pass = 0; pass < 2; ++pass)
                {
                    for (SizeType previous = 0; previous < column; ++previous)
                    {
                        T dot = static_cast<T>(0);
                        for (SizeType row = 0; row < rows; ++row)
                        {
                            dot += matrix.At(row, previous) * matrix.At(row, column);
                        }
                        for (SizeType row = 0; row < rows; ++row)
                        {
                            matrix.At(row, column) -= dot * matrix.At(row, previous);
                        }
                    }
                }

                T norm = static_cast<T>(0);
                for (SizeType row = 0; row < rows; ++row)
                {
                    const T value = matrix.At(row, column);
                    norm += value * value;
                }
                norm = std::sqrt(norm);

                if (norm > tiny)
                {
                    const T scale = static_cast<T>(1) / norm;
                    for (SizeType row = 0; row < rows; ++row)
                    {
                        matrix.At(row, column) *= scale;
                    }
                    continue;
                }

                // 退化列：找一个与所有已有列都近似正交的坐标轴。
                bool found = false;
                for (SizeType axis = 0; axis < rows && !found; ++axis)
                {
                    Collections::List<T> candidate;
                    candidate.Resize(rows, static_cast<T>(0));
                    candidate[axis] = static_cast<T>(1);
                    for (SizeType previous = 0; previous < column; ++previous)
                    {
                        T dot = static_cast<T>(0);
                        for (SizeType row = 0; row < rows; ++row)
                        {
                            dot += matrix.At(row, previous) * candidate[row];
                        }
                        for (SizeType row = 0; row < rows; ++row)
                        {
                            candidate[row] -= dot * matrix.At(row, previous);
                        }
                    }
                    T length = static_cast<T>(0);
                    for (SizeType row = 0; row < rows; ++row)
                    {
                        length += candidate[row] * candidate[row];
                    }
                    length = std::sqrt(length);
                    if (length <= tiny) { continue; }
                    const T scale = static_cast<T>(1) / length;
                    for (SizeType row = 0; row < rows; ++row)
                    {
                        matrix.At(row, column) = candidate[row] * scale;
                    }
                    found = true;
                }
                if (!found)
                {
                    for (SizeType row = 0; row < rows; ++row)
                    {
                        matrix.At(row, column) = static_cast<T>(0);
                    }
                }
            }
        }

        /// <summary>
        /// Khatri-Rao 积：A 是 m×r、B 是 n×r，结果是 (m·n)×r。
        /// </summary>
        /// <remarks>
        /// 行下标取 rowA·n + rowB，即 B 的行变化更快。这个顺序必须与
        /// <see cref="TensorDecomposition::Unfold"/> 的「最后一维变化最快」一致，
        /// 否则 CP-ALS 的最小二乘会对错列。
        /// </remarks>
        template <typename T>
        Matrix<T> KhatriRao(const Matrix<T>& lhs, const Matrix<T>& rhs)
        {
            Matrix<T> output;
            if (lhs.ColumnCount() != rhs.ColumnCount()) { return output; }
            const SizeType rank = lhs.ColumnCount();
            output = Matrix<T>(lhs.RowCount() * rhs.RowCount(), rank);
            for (SizeType rowA = 0; rowA < lhs.RowCount(); ++rowA)
            {
                for (SizeType rowB = 0; rowB < rhs.RowCount(); ++rowB)
                {
                    const SizeType row = rowA * rhs.RowCount() + rowB;
                    for (SizeType column = 0; column < rank; ++column)
                    {
                        output.At(row, column) =
                            lhs.At(rowA, column) * rhs.At(rowB, column);
                    }
                }
            }
            return output;
        }

        /// <summary>最小二乘 A·X ≈ B 的最小范数解（经 JacobiSvd 求伪逆）。</summary>
        template <typename T>
        Matrix<T> SolveLeastSquares(const Matrix<T>& a, const Matrix<T>& b)
        {
            Matrix<T> output;
            if (a.RowCount() == 0 || a.ColumnCount() == 0) { return output; }
            if (b.RowCount() != a.RowCount()) { return output; }

            const SvdResult<T> svd = NumericalAlgebra<T>::JacobiSvd(a);
            if (!svd.Success) { return output; }

            const SizeType rank = svd.SingularValues.Count();
            T largest = static_cast<T>(0);
            for (SizeType index = 0; index < rank; ++index)
            {
                const T value = std::fabs(svd.SingularValues[index]);
                if (value > largest) { largest = value; }
            }
            const T cutoff = largest * std::numeric_limits<T>::epsilon() *
                static_cast<T>(rank);

            output = Matrix<T>(a.ColumnCount(), b.ColumnCount());
            for (SizeType component = 0; component < rank; ++component)
            {
                const T singular = svd.SingularValues[component];
                if (!(singular > cutoff)) { continue; }
                const T scale = static_cast<T>(1) / singular;
                for (SizeType column = 0; column < b.ColumnCount(); ++column)
                {
                    T projected = static_cast<T>(0);
                    for (SizeType row = 0; row < a.RowCount(); ++row)
                    {
                        projected += svd.U.At(row, component) * b.At(row, column);
                    }
                    const T coefficient = projected * scale;
                    for (SizeType row = 0; row < a.ColumnCount(); ++row)
                    {
                        output.At(row, column) +=
                            svd.V.At(row, component) * coefficient;
                    }
                }
            }
            return output;
        }

        /// <summary>按能量阈值从奇异值确定保留秩。</summary>
        template <typename T>
        SizeType RankFromSingularValues(const Collections::List<T>& values, T tolerance)
        {
            if (values.IsEmpty()) { return 0; }
            T energy = static_cast<T>(0);
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                energy += values[index] * values[index];
            }
            if (!(energy > static_cast<T>(0))) { return 0; }

            T accumulated = static_cast<T>(0);
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                accumulated += values[index] * values[index];
                if ((energy - accumulated) <= energy * tolerance) { return index + 1; }
            }
            return values.Count();
        }

        /// <summary>取 SVD 左奇异向量的前 count 列。</summary>
        template <typename T>
        Matrix<T> TruncateU(const SvdResult<T>& svd, SizeType count)
        {
            Matrix<T> output(svd.U.RowCount(), count);
            for (SizeType row = 0; row < svd.U.RowCount(); ++row)
            {
                for (SizeType column = 0; column < count; ++column)
                {
                    output.At(row, column) = svd.U.At(row, column);
                }
            }
            return output;
        }

        /// <summary>算出所有模式的展开矩阵。</summary>
        template <typename T>
        Collections::List<Matrix<T>> UnfoldAll(const Tensor<T>& tensor)
        {
            Collections::List<Matrix<T>> output;
            output.Resize(tensor.Order(), Matrix<T>());
            for (SizeType mode = 0; mode < tensor.Order(); ++mode)
            {
                output[mode] = TensorDecomposition<T>::Unfold(tensor, mode);
            }
            return output;
        }

        /// <summary>统计退化分量个数。</summary>
        template <typename T>
        SizeType CountDegenerate(const Collections::List<Matrix<T>>& factors,
                                 const Collections::List<T>& weights,
                                 T normThreshold, T weightRatio)
        {
            if (weights.IsEmpty()) { return 0; }
            T largest = static_cast<T>(0);
            for (SizeType index = 0; index < weights.Count(); ++index)
            {
                const T value = std::fabs(weights[index]);
                if (value > largest) { largest = value; }
            }

            SizeType degenerate = 0;
            for (SizeType component = 0; component < weights.Count(); ++component)
            {
                bool flagged = std::fabs(weights[component]) <= largest * weightRatio;
                for (SizeType mode = 0; mode < factors.Count() && !flagged; ++mode)
                {
                    T norm = static_cast<T>(0);
                    for (SizeType row = 0; row < factors[mode].RowCount(); ++row)
                    {
                        const T value = factors[mode].At(row, component);
                        norm += value * value;
                    }
                    if (std::sqrt(norm) > normThreshold) { flagged = true; }
                }
                if (flagged) { ++degenerate; }
            }
            return degenerate;
        }
    } // namespace TensorDetail

    template <typename T>
    /// <summary>函数 <c>CpAls</c>：按参数完成对应操作。</summary>
    /// <param name="tensor">输入参数 <c>tensor</c>。</param>
    /// <param name="options">输入参数 <c>options</c>。</param>
    /// <returns>操作结果。</returns>
    CpDecompositionResult<T> TensorDecomposition<T>::CpAls(const Tensor<T>& tensor,
                                                        const CpOptions& options)
    {
        CpDecompositionResult<T> result;
        if (tensor.IsEmpty())
        {
            result.Error = String("CpAls: tensor is empty.");
            return result;
        }
        if (tensor.Order() < 2)
        {
            result.Error = String("CpAls: tensor order must be >= 2.");
            return result;
        }
        if (options.Rank == 0)
        {
            result.Error = String("CpAls: rank must be >= 1.");
            return result;
        }

        const SizeType order = tensor.Order();
        const SizeType rank = options.Rank;

        // 秩不能超过「除某模式外其余模式的元素数」，否则最小二乘欠定。
        for (SizeType mode = 0; mode < order; ++mode)
        {
            SizeType others = 1;
            for (SizeType index = 0; index < order; ++index)
            {
                if (index != mode) { others *= tensor.Shape[index]; }
            }
            if (rank > others)
            {
                result.Error = String("CpAls: rank exceeds the number of rank-one "
                                      "components the data can support.");
                return result;
            }
        }

        const Collections::List<Matrix<T>> unfolded = TensorDetail::UnfoldAll(tensor);
        const T tensorNorm = tensor.FrobeniusNorm();

        Collections::List<Matrix<T>> factors;
        factors.Resize(order, Matrix<T>());
        for (SizeType mode = 0; mode < order; ++mode)
        {
            factors[mode] = TensorDetail::RandomFactor<T>(
                tensor.Shape[mode], rank,
                options.Seed + static_cast<UInt64>(mode) * 0x9E3779B97F4A7C15ULL);
        }

        T previousError = std::numeric_limits<T>::infinity();
        T lastError = previousError;
        Collections::List<T> lastWeights;
        lastWeights.Resize(rank, static_cast<T>(0));

        for (SizeType iteration = 0; iteration < options.MaximumIterations; ++iteration)
        {
            for (SizeType mode = 0; mode < order; ++mode)
            {
                // V = 除 mode 外所有因子的 Khatri-Rao 链，然后解
                //   min ‖Unfold(X, mode)ᵀ − V · A_modeᵀ‖_F
                Matrix<T> khatriRao;
                bool first = true;
                for (SizeType other = 0; other < order; ++other)
                {
                    if (other == mode) { continue; }
                    if (first)
                    {
                        khatriRao = factors[other];
                        first = false;
                    }
                    else
                    {
                        khatriRao = TensorDetail::KhatriRao(khatriRao, factors[other]);
                    }
                }
                if (khatriRao.RowCount() == 0) { continue; }

                const Matrix<T> target = unfolded[mode].Transpose();
                const Matrix<T> solved =
                    TensorDetail::SolveLeastSquares(khatriRao, target);
                if (solved.RowCount() == 0) { continue; }
                factors[mode] = solved.Transpose();
            }

            // 把每轮的列范数提出来放进权重、因子归一化。这样 λ_r 就是
            // 第 r 个秩一分量的幅度，下一轮的数值尺度也稳定。
            Collections::List<T> columnNorms;
            columnNorms.Resize(rank, static_cast<T>(1));
            for (SizeType mode = 0; mode < order; ++mode)
            {
                const Collections::List<T> norms =
                    TensorDetail::NormalizeColumns(factors[mode]);
                for (SizeType component = 0; component < rank; ++component)
                {
                    columnNorms[component] *= norms[component];
                }
            }
            lastWeights = columnNorms;

            // 残差必须真的算出来，不能用 ‖X‖² − Σ_r λ_r²。
            //
            // 那个闭式只在**各秩一分量互相正交**时才成立。CP 的因子是单位范数，
            // 但彼此并不正交，于是真残差里还有每个交叉项
            //     λ_r λ_s ⟨a_r,a_s⟩⟨b_r,b_s⟩⟨c_r,c_s⟩
            // 被整体丢掉。丢掉正交叉项会让残差偏大（只是收敛慢），
            // 丢掉负交叉项会让残差**偏小甚至变成负数**，于是 build 出的
            // 「误差」在第 1~2 轮就跌到容差以下、被判成收敛，而真实
            // 重构误差还很大。实测：一个精确的秩 3 张量（权重 3/2/1）
            // 自报 error = 0，实测重构误差 0.63。
            //
            // 每轮 O(∏ shape · R) 直接累加重构残差，比重构整个张量还省：
            // 这里只需要 Σ(X − X̂)²，不必写出 X̂。
            T residualSquared = static_cast<T>(0);
            {
                const SizeType total = tensor.Data.Count();
                Collections::List<SizeType> strides;
                strides.Resize(order, 1);
                for (SizeType index = order; index > 1; --index)
                {
                    strides[index - 2] = strides[index - 1] * tensor.Shape[index - 1];
                }
                Collections::List<SizeType> indices;
                indices.Resize(order, 0);
                for (SizeType flat = 0; flat < total; ++flat)
                {
                    SizeType remainder = flat;
                    for (SizeType mode = 0; mode < order; ++mode)
                    {
                        indices[mode] = strides[mode] == 0
                            ? 0 : remainder / strides[mode];
                        remainder = strides[mode] == 0
                            ? 0 : remainder % strides[mode];
                    }

                    T rebuilt = static_cast<T>(0);
                    for (SizeType component = 0; component < rank; ++component)
                    {
                        T product = columnNorms[component];
                        for (SizeType mode = 0; mode < order; ++mode)
                        {
                            product *= factors[mode].At(indices[mode], component);
                        }
                        rebuilt += product;
                    }
                    const T delta = tensor.Data[flat] - rebuilt;
                    residualSquared += delta * delta;
                }
            }
            const T error = tensorNorm > static_cast<T>(0)
                ? std::sqrt(residualSquared) / tensorNorm
                : static_cast<T>(0);

            result.Iterations = iteration + 1;
            lastError = error;

            const T improvement = std::fabs(previousError - error);
            previousError = error;
            if (improvement <= static_cast<T>(options.Tolerance) && iteration + 1 >= 2)
            {
                break;
            }
        }

        // 按权重绝对值降序排列分量（选择排序；rank 通常很小）。
        Collections::List<SizeType> ranking;
        ranking.Resize(rank, 0);
        for (SizeType index = 0; index < rank; ++index) { ranking[index] = index; }
        for (SizeType i = 0; i < rank; ++i)
        {
            SizeType best = i;
            for (SizeType j = i + 1; j < rank; ++j)
            {
                if (std::fabs(lastWeights[ranking[j]]) >
                    std::fabs(lastWeights[ranking[best]]))
                {
                    best = j;
                }
            }
            if (best != i)
            {
                const SizeType swap = ranking[i];
                ranking[i] = ranking[best];
                ranking[best] = swap;
            }
        }

        Collections::List<T> sortedWeights;
        sortedWeights.Resize(rank, static_cast<T>(0));
        Collections::List<Matrix<T>> sortedFactors;
        sortedFactors.Resize(order, Matrix<T>());
        for (SizeType mode = 0; mode < order; ++mode)
        {
            sortedFactors[mode] = Matrix<T>(tensor.Shape[mode], rank);
        }
        for (SizeType component = 0; component < rank; ++component)
        {
            const SizeType source = ranking[component];
            sortedWeights[component] = lastWeights[source];
            for (SizeType mode = 0; mode < order; ++mode)
            {
                for (SizeType row = 0; row < tensor.Shape[mode]; ++row)
                {
                    sortedFactors[mode].At(row, component) =
                        factors[mode].At(row, source);
                }
            }
        }

        result.Factors = sortedFactors;
        result.Weights = sortedWeights;
        result.RelativeError = lastError;
        result.DegenerateRanks = TensorDetail::CountDegenerate(
            sortedFactors, sortedWeights,
            static_cast<T>(options.DegenerateNormThreshold),
            static_cast<T>(options.DegenerateWeightRatio));
        result.Success = std::isfinite(static_cast<Float64>(lastError));
        if (!result.Success)
        {
            result.Error = String("CpAls: the iteration produced a non-finite error.");
        }
        return result;
    }

    template <typename T>
    /// <summary>函数 <c>Hosvd</c>：按参数完成对应操作。</summary>
    /// <param name="tensor">输入参数 <c>tensor</c>。</param>
    /// <param name="options">输入参数 <c>options</c>。</param>
    /// <returns>操作结果。</returns>
    TuckerDecompositionResult<T> TensorDecomposition<T>::Hosvd(const Tensor<T>& tensor,
                                                            const TuckerOptions& options)
    {
        TuckerDecompositionResult<T> result;
        if (tensor.IsEmpty())
        {
            result.Error = String("Hosvd: tensor is empty.");
            return result;
        }
        if (tensor.Order() < 2)
        {
            result.Error = String("Hosvd: tensor order must be >= 2.");
            return result;
        }

        const SizeType order = tensor.Order();
        result.Factors.Resize(order, Matrix<T>());
        result.ExplainedEnergy.Resize(order, static_cast<T>(0));

        for (SizeType mode = 0; mode < order; ++mode)
        {
            const Matrix<T> unfolded = Unfold(tensor, mode);
            if (unfolded.RowCount() == 0)
            {
                result.Error = String("Hosvd: mode-n unfolding failed.");
                return result;
            }
            const SvdResult<T> svd = NumericalAlgebra<T>::JacobiSvd(unfolded);
            if (!svd.Success)
            {
                result.Error = String("Hosvd: SVD of the mode-n unfolding failed.");
                return result;
            }

            SizeType keep = 0;
            if (mode < options.Ranks.Count() && options.Ranks[mode] > 0)
            {
                keep = options.Ranks[mode];
            }
            else
            {
                keep = TensorDetail::RankFromSingularValues(
                    svd.SingularValues, static_cast<T>(options.Tolerance));
                if (keep == 0) { keep = 1; }
            }
            const SizeType limit = unfolded.RowCount() < unfolded.ColumnCount()
                ? unfolded.RowCount() : unfolded.ColumnCount();
            if (keep > limit) { keep = limit; }
            if (keep == 0)
            {
                result.Error = String("Hosvd: computed rank is zero.");
                return result;
            }

            result.Factors[mode] = TensorDetail::TruncateU(svd, keep);

            T total = static_cast<T>(0);
            T kept = static_cast<T>(0);
            for (SizeType index = 0; index < svd.SingularValues.Count(); ++index)
            {
                const T squared =
                    svd.SingularValues[index] * svd.SingularValues[index];
                total += squared;
                if (index < keep) { kept += squared; }
            }
            result.ExplainedEnergy[mode] = total > static_cast<T>(0)
                ? kept / total : static_cast<T>(0);
        }

        // 核心张量 G = X ×₁ A₁ᵀ ×₂ A₂ᵀ …
        Tensor<T> core = tensor;
        for (SizeType mode = 0; mode < order; ++mode)
        {
            core = ModeProduct(core, result.Factors[mode].Transpose(), mode);
            if (core.IsEmpty())
            {
                result.Error = String("Hosvd: core tensor computation failed.");
                return result;
            }
        }
        result.Core = core;

        // 因子正交、mode 乘积保 Frobenius 范数，所以 ‖X‖² − ‖G‖² 是精确残差。
        const T tensorNorm = tensor.FrobeniusNorm();
        const T coreNorm = core.FrobeniusNorm();
        const T residualSquared = tensorNorm * tensorNorm - coreNorm * coreNorm;
        result.RelativeError = tensorNorm > static_cast<T>(0)
            ? std::sqrt(residualSquared > static_cast<T>(0)
                            ? residualSquared : static_cast<T>(0)) / tensorNorm
            : static_cast<T>(0);
        result.Iterations = 0;
        result.Success = true;
        return result;
    }

    template <typename T>
    /// <summary>函数 <c>TuckerHooi</c>：按参数完成对应操作。</summary>
    /// <param name="tensor">输入参数 <c>tensor</c>。</param>
    /// <param name="options">输入参数 <c>options</c>。</param>
    /// <returns>操作结果。</returns>
    TuckerDecompositionResult<T> TensorDecomposition<T>::TuckerHooi(
        const Tensor<T>& tensor, const TuckerOptions& options)
    {
        TuckerDecompositionResult<T> rejected;
        if (tensor.IsEmpty())
        {
            rejected.Error = String("TuckerHooi: tensor is empty.");
            return rejected;
        }
        if (tensor.Order() < 2)
        {
            rejected.Error = String("TuckerHooi: tensor order must be >= 2.");
            return rejected;
        }

        const SizeType order = tensor.Order();

        // HOSVD 起步（保留同一组秩），再迭代改进。
        TuckerDecompositionResult<T> result = Hosvd(tensor, options);
        if (!result.Success) { return result; }

        T previousCoreNorm = result.Core.FrobeniusNorm();
        const T tensorNorm = tensor.FrobeniusNorm();
        result.Iterations = 0;

        for (SizeType iteration = 0; iteration < options.MaximumIterations; ++iteration)
        {
            for (SizeType mode = 0; mode < order; ++mode)
            {
                // HOOI 一步：投影到「除 mode 外所有因子」张成的子空间，
                // 再取投影展开矩阵的左奇异向量替换 Factors[mode]。
                Tensor<T> projected = tensor;
                for (SizeType other = 0; other < order; ++other)
                {
                    if (other == mode) { continue; }
                    projected = ModeProduct(projected,
                                            result.Factors[other].Transpose(), other);
                    if (projected.IsEmpty())
                    {
                        result.Error = String("TuckerHooi: projection failed.");
                        result.Success = false;
                        return result;
                    }
                }

                const Matrix<T> unfolded = Unfold(projected, mode);
                if (unfolded.RowCount() == 0)
                {
                    result.Error = String("TuckerHooi: mode-n unfolding failed.");
                    result.Success = false;
                    return result;
                }
                const SvdResult<T> svd = NumericalAlgebra<T>::JacobiSvd(unfolded);
                if (!svd.Success)
                {
                    result.Error = String("TuckerHooi: SVD inside HOOI failed.");
                    result.Success = false;
                    return result;
                }
                const SizeType keep = result.Factors[mode].ColumnCount();
                if (keep == 0 || keep > svd.U.ColumnCount())
                {
                    result.Error = String("TuckerHooi: rank out of range.");
                    result.Success = false;
                    return result;
                }
                result.Factors[mode] = TensorDetail::TruncateU(svd, keep);
            }

            // JacobiSvd 给出的是「列间内积已经足够小」而不是「严格正交」的因子：
            // 它的停机判据是 |<u_p,u_q>| <= 1e-15·‖u_p‖‖u_q‖，对接近亏秩的投影
            // 矩阵会在残差 1e-4 量级就停下（实测 HOOI 的 max|FᵀF − I| = 7.4e-4）。
            // Tucker 的定义要求因子列正交归一，否则核心张量的范数不再等于
            // 重构张量的范数，‖X‖² − ‖G‖² 这个误差公式也就不成立。
            // 这里对每个因子做一次修正 Gram-Schmidt 把它拉回正交。
            for (SizeType fixMode = 0; fixMode < order; ++fixMode)
            {
                TensorDetail::Orthonormalize(result.Factors[fixMode]);
            }

            Tensor<T> core = tensor;
            for (SizeType mode = 0; mode < order; ++mode)
            {
                core = ModeProduct(core, result.Factors[mode].Transpose(), mode);
                if (core.IsEmpty())
                {
                    result.Error = String("TuckerHooi: core tensor computation failed.");
                    result.Success = false;
                    return result;
                }
            }
            result.Core = core;
            result.Iterations = iteration + 1;

            const T coreNorm = core.FrobeniusNorm();
            const T change = std::fabs(coreNorm - previousCoreNorm);
            previousCoreNorm = coreNorm;
            const T scale = coreNorm > static_cast<T>(0) ? coreNorm
                                                        : static_cast<T>(1);
            if (change / scale <= static_cast<T>(options.ConvergenceTolerance) &&
                iteration + 1 >= 2)
            {
                break;
            }
        }

        const T coreNorm = result.Core.FrobeniusNorm();
        const T residualSquared = tensorNorm * tensorNorm - coreNorm * coreNorm;
        result.RelativeError = tensorNorm > static_cast<T>(0)
            ? std::sqrt(residualSquared > static_cast<T>(0)
                            ? residualSquared : static_cast<T>(0)) / tensorNorm
            : static_cast<T>(0);
        result.Success = std::isfinite(static_cast<Float64>(result.RelativeError));
        if (!result.Success)
        {
            result.Error = String("TuckerHooi: the iteration produced a non-finite error.");
        }
        return result;
    }

} // namespace ASL::Mathematics
