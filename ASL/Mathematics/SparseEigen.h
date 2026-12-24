#pragma once

// ============================================================================
//  ASL/Mathematics/SparseEigen.h
//  大规模稀疏矩阵的迭代特征值求解（Lanczos / Arnoldi / 位移反演 Rayleigh–Ritz）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Mathematics 下已有的特征值能力都要求「先稠密化再分解」：
//    * MatrixDecomposition::JacobiEigen 要求整矩阵驻留为 n×n 稠密 Matrix，
//      空间 O(n²)、时间 O(n³)；n = 20000 时光矩阵本身就要 3.2 GB；
//    * NumericalAlgebra::PowerIteration 只给主特征值（一个），且相邻特征值
//      比值接近 1 时收敛极慢，拿不到「最小的 5 个」这类需求；
//    * SparseLinearSystems 只有 CSR 存储与 CG / Jacobi / Gauss-Seidel 线性
//      求解，没有任何 Krylov 子空间谱投影的机械。
//  于是「矩阵太大、不能稠密化」这个场景在本库里完全无解。本文件补的正是
//  这一块：直接在 SparseMatrix 上做 Krylov 子空间约化，用 Rayleigh–Ritz
//  从小投影矩阵里抽取特征对，全程不构造 n×n 稠密矩阵。
//
//  内容
//  --------------------------------------------------------------------------
//    SparseEigenOptions                 迭代上限 / Krylov 维数 / 容差 / 重正交开关
//    SparseEigenResult                  特征值 + 特征向量 + 残差 + 诊断信息
//    SparseEigen::LanczosSmallest       最小代数特征值（升序）
//    SparseEigen::LanczosLargest        最大代数特征值（降序）
//    SparseEigen::LanczosLargestMagnitude  模最大特征值（按 |λ| 降序）
//    SparseEigen::Arnoldi               非对称矩阵（复特征值只返回实部，见下）
//    SparseEigen::ShiftInvert           距 shift 最近的特征值
//    SparseEigen::VerifyEigenpair       审计任意 (λ, v) 的残差与规范性
//    SparseEigen::LanczosTridiagonal    直接暴露 α/β，便于审计三对角约化
//
//  算法
//  --------------------------------------------------------------------------
//    * 对称情形：厚重启 Lanczos（Wu & Simon thick restart）。每轮把 m 维
//      Krylov 基做 Rayleigh–Ritz 投影 H = VᵀAV，用 MatrixDecomposition::
//      JacobiEigen 解这个 m×m 小问题（m = KrylovDimension，默认 30 量级），
//      再把想要的 Ritz 向量作为下一轮基底重入。投影矩阵每轮用真实 matvec
//      重算 PᵀAP，因此重启后 H 与 A 严格自洽——不做「保持三对角」的箭头
//      补丁，代价是每轮多 k 次乘法，换来不会出现「H 与 A 失配、Ritz 值
//      假收敛」这种隐蔽错误。
//    * 非对称情形：Arnoldi 建基 + 稠密小矩阵的 Householder Hessenberg 约化
//      + Francis 双位移 QR 取特征值，再用反迭代从小 Hessenberg 上取实 Ritz
//      向量做厚重启。
//    * 收敛判据：对每个目标 Ritz 对检查残差估计 |β_m · y_m|（β_m 为最后一步
//      耦合系数、y_m 为 Ritz 向量最后一个分量）是否不大于
//      max(Tolerance·|θ|, 8·ε·‖A‖∞)。前半是相对判据，后半是舍入下限——
//      数量级压到机器精度后不再空转。停机后再用真实 matvec 复核一遍，
//      所以 Result.ResidualNorm 是实测值而非估计值。
//    * 全量 / 选择性重正交（UseFullReorthogonalization）：
//        - true（默认）：每步做两遍 Gram–Schmidt，正交性维持到 O(ε)。
//          代价是每步 2·m 次内积。
//        - false：只做一遍，成本减半。但特征值高度聚集（单位阵、重根、
//          零矩阵）时 Ritz 值会冒出「幽灵」重复、基向量迅速失去正交性，
//          这是 Lanczos 的经典失效模式而不是实现缺陷。默认 true。
//    * 崩溃检测：重正交后的残差 ≤ 8·ε·‖A‖∞ 即判定不变子空间已封闭，
//      此时注入新的随机正交方向继续（而不是除以一个近零的数把舍入噪声放大）。
//
//  移位策略（LanczosSmallest 与 ShiftInvert 的区别）
//  --------------------------------------------------------------------------
//    * LanczosSmallest 直接对 A 跑 Lanczos 并取代数最小的 Ritz 值，不默认走
//      位移反演。理由：反演需要内层迭代解 (A−σI)x=b，内层不精确会把误差
//      直接注入谱投影，对「1e-8 相对精度」反而更危险。实测 1-D Laplacian
//      （n = 100 / 1000）上直接 Lanczos 已达 1e-14 相对精度。
//    * ShiftInvert 用调用方给的 σ 做位移，内层解 (A−σI)x=b：
//        - (A−σI) 正定时走 Jacobi 预条件 CG；
//        - CG 报告 pᵀAp ≤ 0（σ 落在谱内部、矩阵不定）时自动退化为对
//          正规方程 (A−σI)²x = (A−σI)b 的 CGLS 迭代，仍然不抛异常。
//      随后对 (A−σI)⁻¹ 跑 Lanczos，取模最大的 θ，映射回 λ = σ + 1/θ。
//      停机后回到原算子 A 上复核残差，Converged 依据的是 ‖Av−λv‖。
//
//  支持范围 / 明确不支持
//  --------------------------------------------------------------------------
//    * 只支持 Float64 实矩阵。复数矩阵、广义特征值问题 A x = λ B x 不支持。
//    * 只支持方阵；非方阵、count ≤ 0、count > 阶数 一律返回 Converged=false
//      并在 Message 里写原因，不抛异常。
//    * Lanczos* 三个接口要求 A 对称。本文件**不检测**对称性（检测需要
//      O(nnz) 次 At() 随机访问，性价比太低）：传进非对称矩阵会静默给出
//      无意义的 Ritz 值。请用 VerifyEigenpair 复核，或改用 Arnoldi。
//    * Arnoldi 只返回特征值实部。复共轭对拆成两项并都填 Re(λ)，
//      同时把 Result.HasComplexEigenvalues 置 true。这样特征值个数守恒、
//      排序稳定；对应特征向量是该对的实部向量。需要完整相位请改用
//      ASL::Numerics::Complex 自行提取。
//    * 特征值重数**大于** Krylov 维数时（单位阵、零矩阵、完全重根），单向量
//      Lanczos 在数学上无法分辨重数，只会返回「重数被压缩」的结果：例如
//      50×50 单位阵求 3 个特征值会返回三次 1（正确），但 2-D Laplacian
//      那种成对重根请把 KrylovDimension 提到重数以上，否则两个重根只报
//      一个。本文件不实现块 Krylov。
//    * 内存严格 O(n·m + m²)（m = KrylovDimension），绝不构造 n×n 稠密矩阵。
//    * 非正规（non-normal）矩阵上特征值可以很准、而特征向量残差下不去。典型
//      例子是「强对角 + 弱非对称耦合」：谱互异且靠得很近，特征向量条件数极大，
//      即使精确特征对的 ‖Av − λv‖ 也在 1e-1 量级（用 numpy.linalg.eig 求出的
//      精确向量同样如此）。此时本文件返回 Converged=false（残差确实没达标）
//      但特征值已经正确；判读请同时看 VerifyEigenpair 的实测值。
//    * Arnoldi 只保证「按 |λ| 排序取前 count 个」。若谱中有若干个模几乎相等的
//      特征值，返回哪几个依赖随机初始向量（可用 RandomSeed 固定）。
//  失败语义
//  --------------------------------------------------------------------------
//    * 所有 public 接口不抛异常。入参非法、迭代耗尽、内层求解失败都返回
//      Converged=false 的 SparseEigenResult，Message 写清原因。
//    * 迭代耗尽时特征值字段仍填最后一次的 Ritz 值，但 Converged=false；
//      调用方必须自己检查这个标志，不能把它当收敛结果用。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Matrix.h"
#include "MatrixDecomposition.h"
#include "ScalarTraits.h"
#include "SparseLinearSystems.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>稀疏迭代特征值求解的配置项。</summary>
    struct SparseEigenOptions
    {
        /// <summary>外层重启轮数上限（不是 matvec 上限）；耗尽即返回 Converged 为 false。</summary>
        Int32 MaxIterations = 300;
        /// <summary>Krylov 子空间的最大维数（Lanczos 的 m）；会被夹到 [count + 2, 阶数] 区间。</summary>
        Int32 KrylovDimension = 30;
        /// <summary>相对残差容差；判据为 ‖Ax−λx‖ ≤ max(Tolerance·|λ|, 8·ε·‖A‖ 的无穷范数)。</summary>
        Float64 Tolerance = 1e-10;
        /// <summary>是否计算并返回特征向量；置 false 时 Eigenvectors 为空矩阵，只算特征值。</summary>
        bool ComputeEigenvectors = true;
        /// <summary>随机初始向量的种子；同一种子给出确定的迭代轨迹，便于复现。</summary>
        UInt64 RandomSeed = 20250808;
        /// <summary>是否做两遍重正交；true 稳定优先，false 省一半内积但聚集谱会丢正交性。</summary>
        bool UseFullReorthogonalization = true;
    };

    /// <summary>稀疏迭代特征值求解的结果与诊断信息。</summary>
    struct SparseEigenResult
    {
        /// <summary>是否所有目标特征对都满足残差容差；false 时其余字段只作诊断参考。</summary>
        bool Converged = false;
        /// <summary>实际执行的外层重启轮数。</summary>
        Int32 Iterations = 0;
        /// <summary>累计的矩阵–向量乘法次数（含内层位移求解与最终残差复核）。</summary>
        Int32 MatVecCount = 0;
        /// <summary>所有目标特征对中最大的实测残差 ‖Ax−λx‖₂（特征向量已归一，故即绝对残差）。</summary>
        Float64 ResidualNorm = 0.0;
        /// <summary>计算出的特征值；排序方式见各接口说明（升序 / 降序 / 按模降序）。</summary>
        Collections::List<Float64> Eigenvalues;
        /// <summary>特征向量矩阵，第 k 列对应 Eigenvalues 的第 k 项；未请求时为空矩阵。</summary>
        Matrix<Float64> Eigenvectors;
        /// <summary>是否出现复共轭特征值（只有 Arnoldi 会置位；此时特征值只给实部）。</summary>
        bool HasComplexEigenvalues = false;
        /// <summary>状态说明：成功时写收敛依据，失败时写失败原因。</summary>
        String Message;
    };

    namespace SparseEigenDetail
    {
        /// <summary>要抽取谱的哪一端。</summary>
        enum class SpectralTarget : UInt8
        {
            /// <summary>代数最小的特征值。</summary>
            SmallestAlgebraic,
            /// <summary>代数最大的特征值。</summary>
            LargestAlgebraic,
            /// <summary>绝对值最大的特征值。</summary>
            LargestMagnitude
        };

        /// <summary>一个实数矩阵特征值（虚部为零即实特征值）。</summary>
        struct RealEigenvalue
        {
            /// <summary>实部。</summary>
            Float64 Real = 0.0;
            /// <summary>虚部。</summary>
            Float64 Imaginary = 0.0;
        };

        /// <summary>线性同余随机源：只为生成可复现的初始向量，不做统计用途。</summary>
        class RandomSource final
        {
        private:
            /// <summary>随机源当前状态。</summary>
            UInt64 state_ = 0;

        public:
            /// <summary>按种子初始化；算出的状态为 0 时换成固定非零常量，避免退化。</summary>
            /// <param name="seed">外部种子。</param>
            explicit RandomSource(UInt64 seed) noexcept
            {
                state_ = seed * 2862933555777941757ULL + 3037000493ULL;
                if (state_ == 0ULL) { state_ = 0x9E3779B97F4A7C15ULL; }
            }

            /// <summary>推进一次状态并返回新的 64 位字。</summary>
            /// <returns>新的内部状态。</returns>
            [[nodiscard]] UInt64 NextBits() noexcept
            {
                state_ = state_ * 6364136223846793005ULL + 1442695040888963407ULL;
                return state_;
            }

            /// <summary>产生闭区间 [−1, 1] 上的伪随机实数。</summary>
            /// <returns>区间内的伪随机数。</returns>
            [[nodiscard]] Float64 NextUniform() noexcept
            {
                const UInt64 bits = NextBits() >> 11;
                const Float64 unit = static_cast<Float64>(bits) * (1.0 / 9007199254740992.0);
                return unit * 2.0 - 1.0;
            }
        };

        /// <summary>两个等长实向量的内积。</summary>
        /// <param name="left">第一个向量。</param>
        /// <param name="right">第二个向量。</param>
        /// <returns>逐分量乘积之和。</returns>
        [[nodiscard]] inline Float64 Dot(const std::vector<Float64>& left,
                                        const std::vector<Float64>& right) noexcept
        {
            Float64 sum = 0.0;
            const SizeType count = left.size();
            for (SizeType i = 0; i < count; ++i) { sum += left[i] * right[i]; }
            return sum;
        }

        /// <summary>实向量的 2 范数。</summary>
        /// <param name="values">待求范数的向量。</param>
        /// <returns>该向量的欧几里得范数。</returns>
        [[nodiscard]] inline Float64 EuclideanNorm(const std::vector<Float64>& values) noexcept
        {
            return std::sqrt(Dot(values, values));
        }

        /// <summary>就地执行 target ← target + alpha·source。</summary>
        /// <param name="alpha">标量系数。</param>
        /// <param name="source">被加向量。</param>
        /// <param name="target">目标向量，长度须与 source 相同。</param>
        inline void AddScaled(Float64 alpha, const std::vector<Float64>& source,
                             std::vector<Float64>& target) noexcept
        {
            const SizeType count = target.size();
            for (SizeType i = 0; i < count; ++i) { target[i] += alpha * source[i]; }
        }

        /// <summary>就地执行 target ← target − alpha·source。</summary>
        /// <param name="alpha">标量系数。</param>
        /// <param name="source">被减向量。</param>
        /// <param name="target">目标向量，长度须与 source 相同。</param>
        inline void SubtractScaled(Float64 alpha, const std::vector<Float64>& source,
                                  std::vector<Float64>& target) noexcept
        {
            const SizeType count = target.size();
            for (SizeType i = 0; i < count; ++i) { target[i] -= alpha * source[i]; }
        }

        /// <summary>把 List 逐项拷贝成 std::vector。</summary>
        /// <param name="values">源列表。</param>
        /// <returns>等长的标准向量。</returns>
        [[nodiscard]] inline std::vector<Float64> ToVector(
            const Collections::List<Float64>& values)
        {
            std::vector<Float64> result(values.Count(), 0.0);
            for (SizeType i = 0; i < values.Count(); ++i) { result[i] = values[i]; }
            return result;
        }

        /// <summary>把 std::vector 逐项拷贝成 List。</summary>
        /// <param name="values">源向量。</param>
        /// <returns>等长的列表。</returns>
        [[nodiscard]] inline Collections::List<Float64> ToList(
            const std::vector<Float64>& values)
        {
            Collections::List<Float64> result;
            result.Reserve(values.size());
            for (Float64 value : values) { result.Add(value); }
            return result;
        }

        /// <summary>把整数按十进制追加到字符串尾部（避免依赖格式化头）。</summary>
        /// <param name="text">目标字符串。</param>
        /// <param name="value">要追加的整数。</param>
        inline void AppendInteger(String& text, Int64 value)
        {
            if (value < 0)
            {
                text.PushBack('-');
                value = -value;
            }
            if (value == 0)
            {
                text.PushBack('0');
                return;
            }
            char digits[24];
            Int32 count = 0;
            while (value > 0 && count < 24)
            {
                digits[count] = static_cast<char>('0' + static_cast<Int32>(value % 10));
                value /= 10;
                ++count;
            }
            for (Int32 i = count - 1; i >= 0; --i) { text.PushBack(digits[i]); }
        }

        /// <summary>把浮点数按 6 位有效数字的科学计数法追加到字符串尾部。</summary>
        /// <param name="text">目标字符串。</param>
        /// <param name="value">要追加的浮点数；非有限值时写 "non-finite"。</param>
        inline void AppendReal(String& text, Float64 value)
        {
            if (!std::isfinite(value))
            {
                text.Append("non-finite");
                return;
            }
            if (value < 0.0)
            {
                text.PushBack('-');
                value = -value;
            }
            Int32 exponent = 0;
            if (value > 0.0)
            {
                while (value >= 10.0) { value /= 10.0; ++exponent; }
                while (value < 1.0) { value *= 10.0; --exponent; }
            }
            text.PushBack(static_cast<char>('0' + static_cast<Int32>(value)));
            text.PushBack('.');
            value -= std::floor(value);
            for (Int32 digit = 0; digit < 5; ++digit)
            {
                value *= 10.0;
                const Int32 symbol = static_cast<Int32>(value);
                const Int32 clamped = symbol < 0 ? 0 : (symbol > 9 ? 9 : symbol);
                text.PushBack(static_cast<char>('0' + clamped));
                value -= static_cast<Float64>(symbol);
            }
            text.Append("e");
            AppendInteger(text, exponent);
        }

        /// <summary>
        /// 稀疏矩阵上的谱算子：默认语义 y = A·v；Inverted 为 true 时改为解
        /// (A − Shift·I)y = v。所有 matvec 次数在此累计，供结果诊断使用。
        /// </summary>
        struct SpectralOperator
        {
            /// <summary>底层稀疏矩阵；生命周期由调用方保证。</summary>
            const SparseMatrix<Float64>* Matrix = nullptr;
            /// <summary>位移 σ（仅在 Inverted 为 true 时参与运算）。</summary>
            Float64 Shift = 0.0;
            /// <summary>为 true 时算子语义是 (A − σI) 的逆。</summary>
            bool Inverted = false;
            /// <summary>累计的 matvec 次数（含内层求解）。</summary>
            Int32 MatVecCount = 0;
            /// <summary>内层迭代累计次数，仅用于诊断。</summary>
            Int32 InnerIterations = 0;
            /// <summary>内层求解的单次迭代上限。</summary>
            Int32 InnerMaxIterations = 4000;
            /// <summary>内层求解的相对残差容差。</summary>
            Float64 InnerTolerance = 1e-13;
            /// <summary>内层求解是否退化过（走过 CGLS 兜底）。</summary>
            bool UsedNormalEquations = false;

            /// <summary>直接乘 y = A·v，并累加一次 matvec 计数。</summary>
            /// <param name="v">输入向量。</param>
            /// <returns>乘积结果 A·v。</returns>
            [[nodiscard]] std::vector<Float64> Multiply(const std::vector<Float64>& v)
            {
                ++MatVecCount;
                return ToVector(Matrix->Multiply(ToList(v)));
            }

            /// <summary>按 Inverted 分派做一次算子作用。</summary>
            /// <param name="v">输入向量。</param>
            /// <returns>算子作用结果。</returns>
            [[nodiscard]] std::vector<Float64> Apply(const std::vector<Float64>& v);

            /// <summary>对 (A − σI) 做一次 Jacobi 预条件共轭梯度迭代。</summary>
            /// <param name="right">右端向量。</param>
            /// <param name="solution">解向量输出。</param>
            /// <returns>达到内层容差时 true；pᵀAp ≤ 0 或迭代耗尽时 false。</returns>
            [[nodiscard]] bool ConjugateGradientShifted(const std::vector<Float64>& right,
                                                       std::vector<Float64>& solution);

            /// <summary>对正规方程 (A−σI)²x = (A−σI)b 做 CGLS，用于不定位移的兜底。</summary>
            /// <param name="right">右端向量。</param>
            /// <param name="solution">解向量输出。</param>
            /// <returns>总是返回 true（正规方程半正定，不会失败）。</returns>
            bool NormalEquationSolve(const std::vector<Float64>& right,
                                    std::vector<Float64>& solution);

            /// <summary>(A − σI) 的对角元，长度等于矩阵阶数。</summary>
            /// <returns>各对角元组成的向量。</returns>
            [[nodiscard]] std::vector<Float64> ShiftedDiagonal() const
            {
                const SizeType count = Matrix->RowCount();
                std::vector<Float64> diagonal(count, 0.0);
                for (SizeType i = 0; i < count; ++i)
                {
                    diagonal[i] = Matrix->Diagonal(i) - Shift;
                }
                return diagonal;
            }
        };

        /// <summary>解 (A − σI)x = b：先试 CG，失败再走 CGLS。</summary>
        /// <param name="v">右端向量。</param>
        /// <returns>解向量（兜底时只是最小二乘意义下的近似）。</returns>
        [[nodiscard]] inline std::vector<Float64> SpectralOperator::Apply(
            const std::vector<Float64>& v)
        {
            if (!Inverted) { return Multiply(v); }
            std::vector<Float64> solution(v.size(), 0.0);
            if (ConjugateGradientShifted(v, solution)) { return solution; }
            UsedNormalEquations = true;
            NormalEquationSolve(v, solution);
            return solution;
        }

        /// <summary>CG 实现：要求 (A − σI) 正定，遇到不定方向立刻退出转到 CGLS。</summary>
        /// <param name="right">右端向量。</param>
        /// <param name="solution">解向量输出。</param>
        /// <returns>达到内层容差时 true。</returns>
        [[nodiscard]] inline bool SpectralOperator::ConjugateGradientShifted(
            const std::vector<Float64>& right, std::vector<Float64>& solution)
        {
            const SizeType count = right.size();
            const std::vector<Float64> diagonal = ShiftedDiagonal();
            solution.assign(count, 0.0);
            const Float64 reference = EuclideanNorm(right);
            if (!(reference > 0.0))
            {
                ++InnerIterations;
                return true;
            }
            std::vector<Float64> residual = right;
            std::vector<Float64> preconditioned(count, 0.0);
            std::vector<Float64> direction(count, 0.0);
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 scale = std::fabs(diagonal[i]) > 1e-300 ? diagonal[i] : 1e-300;
                preconditioned[i] = residual[i] / scale;
                direction[i] = preconditioned[i];
            }
            Float64 rz = Dot(residual, preconditioned);
            for (Int32 iteration = 0; iteration < InnerMaxIterations; ++iteration)
            {
                ++InnerIterations;
                std::vector<Float64> product = Multiply(direction);
                for (SizeType i = 0; i < count; ++i) { product[i] -= Shift * direction[i]; }
                const Float64 curvature = Dot(direction, product);
                if (!(curvature > 0.0)) { return false; }
                const Float64 alpha = rz / curvature;
                for (SizeType i = 0; i < count; ++i)
                {
                    solution[i] += alpha * direction[i];
                    residual[i] -= alpha * product[i];
                }
                if (EuclideanNorm(residual) <= InnerTolerance * reference) { return true; }
                for (SizeType i = 0; i < count; ++i)
                {
                    const Float64 scale = std::fabs(diagonal[i]) > 1e-300 ? diagonal[i] : 1e-300;
                    preconditioned[i] = residual[i] / scale;
                }
                const Float64 nextRz = Dot(residual, preconditioned);
                if (!(std::fabs(rz) > 0.0)) { return false; }
                const Float64 beta = nextRz / rz;
                for (SizeType i = 0; i < count; ++i)
                {
                    direction[i] = preconditioned[i] + beta * direction[i];
                }
                rz = nextRz;
            }
            return false;
        }

        /// <summary>CGLS：最小化 ‖(A − σI)x − b‖，等价于对正规方程做 CG。</summary>
        /// <param name="right">右端向量。</param>
        /// <param name="solution">解向量输出。</param>
        /// <returns>总是 true。</returns>
        inline bool SpectralOperator::NormalEquationSolve(const std::vector<Float64>& right,
                                                         std::vector<Float64>& solution)
        {
            const SizeType count = right.size();
            solution.assign(count, 0.0);
            const Float64 reference = EuclideanNorm(right);
            if (!(reference > 0.0))
            {
                ++InnerIterations;
                return true;
            }
            std::vector<Float64> residual = right;
            std::vector<Float64> normal = Multiply(residual);
            for (SizeType i = 0; i < count; ++i) { normal[i] -= Shift * residual[i]; }
            std::vector<Float64> direction = normal;
            Float64 square = Dot(normal, normal);
            if (!(square > 0.0))
            {
                ++InnerIterations;
                return true;
            }
            for (Int32 iteration = 0; iteration < InnerMaxIterations; ++iteration)
            {
                ++InnerIterations;
                std::vector<Float64> product = Multiply(direction);
                for (SizeType i = 0; i < count; ++i) { product[i] -= Shift * direction[i]; }
                const Float64 curvature = Dot(product, product);
                if (!(curvature > 0.0)) { return true; }
                const Float64 alpha = square / curvature;
                for (SizeType i = 0; i < count; ++i)
                {
                    solution[i] += alpha * direction[i];
                    residual[i] -= alpha * product[i];
                }
                if (EuclideanNorm(residual) <= InnerTolerance * reference) { return true; }
                std::vector<Float64> nextNormal = Multiply(residual);
                for (SizeType i = 0; i < count; ++i) { nextNormal[i] -= Shift * residual[i]; }
                const Float64 nextSquare = Dot(nextNormal, nextNormal);
                const Float64 beta = nextSquare / square;
                for (SizeType i = 0; i < count; ++i)
                {
                    direction[i] = nextNormal[i] + beta * direction[i];
                }
                square = nextSquare;
            }
            return true;
        }

        /// <summary>Krylov 过程的内部输出（Lanczos 与 Arnoldi 共用）。</summary>
        struct KrylovOutcome
        {
            /// <summary>按目标顺序排好的特征值。</summary>
            std::vector<Float64> Values;
            /// <summary>与值一一对应的 Ritz 向量（每项长度 n、已归一）。</summary>
            std::vector<std::vector<Float64>> Vectors;
            /// <summary>每个目标特征对的残差估计。</summary>
            std::vector<Float64> Estimates;
            /// <summary>实测的最大残差。</summary>
            Float64 ResidualNorm = 0.0;
            /// <summary>外层重启轮数。</summary>
            Int32 Cycles = 0;
            /// <summary>最后一轮使用的基底维数。</summary>
            Int32 BasisSize = 0;
            /// <summary>是否满足容差。</summary>
            bool Converged = false;
            /// <summary>是否出现了复特征值。</summary>
            bool HasComplex = false;
            /// <summary>失败说明；空串表示无异常。</summary>
            String Message;
        };

        /// <summary>把按行主序存的三对角 α/β 装配成稠密对称三对角矩阵。</summary>
        /// <param name="alpha">对角元。</param>
        /// <param name="beta">次对角元（长度可为 alpha.size() 或 alpha.size()−1）。</param>
        /// <returns>alpha.size() 阶的稠密矩阵。</returns>
        [[nodiscard]] inline Matrix<Float64> TridiagonalMatrix(const std::vector<Float64>& alpha,
                                                              const std::vector<Float64>& beta)
        {
            const SizeType size = alpha.size();
            Matrix<Float64> result(size, size);
            for (SizeType i = 0; i < size; ++i)
            {
                result(i, i) = alpha[i];
                if (i + 1 < size && i < beta.size())
                {
                    result(i, i + 1) = beta[i];
                    result(i + 1, i) = beta[i];
                }
            }
            return result;
        }

        /// <summary>对稠密对称矩阵做 Jacobi 特征分解（转调 MatrixDecomposition）。</summary>
        /// <param name="dense">对称方阵。</param>
        /// <returns>降序特征值与按列排列的特征向量。</returns>
        [[nodiscard]] inline EigenResult<Float64> SymmetricEigen(const Matrix<Float64>& dense)
        {
            return MatrixDecomposition<Float64>::JacobiEigen(dense);
        }

        /// <summary>
        /// 稠密方阵的实特征值：Householder 化上 Hessenberg + Francis 双位移 QR。
        /// 只返回特征值；复共轭对按 (Re, ±Im) 成对输出。
        /// </summary>
        /// <param name="input">输入矩阵，按值传入，内部被就地改写。</param>
        /// <returns>特征值列表，顺序由 QR 迭代决定（不保证有序）。</returns>
        [[nodiscard]] inline std::vector<RealEigenvalue> DenseRealEigenvalues(
            Matrix<Float64> input)
        {
            std::vector<RealEigenvalue> values;
            const SizeType n = input.RowCount();
            if (n == 0) { return values; }
            // ---- Householder 化上 Hessenberg ----
            for (SizeType k = 0; k + 2 < n; ++k)
            {
                Float64 squareNorm = 0.0;
                for (SizeType i = k + 1; i < n; ++i) { squareNorm += input(i, k) * input(i, k); }
                const Float64 norm = std::sqrt(squareNorm);
                if (!(norm > 0.0)) { continue; }
                std::vector<Float64> reflector(n - k - 1, 0.0);
                for (SizeType i = k + 1; i < n; ++i) { reflector[i - k - 1] = input(i, k); }
                const Float64 alpha = reflector[0] >= 0.0 ? -norm : norm;
                reflector[0] -= alpha;
                Float64 reflectorNorm = 0.0;
                for (Float64 value : reflector) { reflectorNorm += value * value; }
                if (!(reflectorNorm > 0.0)) { continue; }
                for (SizeType column = k; column < n; ++column)
                {
                    Float64 dot = 0.0;
                    for (SizeType i = k + 1; i < n; ++i)
                    {
                        dot += reflector[i - k - 1] * input(i, column);
                    }
                    const Float64 factor = 2.0 * dot / reflectorNorm;
                    for (SizeType i = k + 1; i < n; ++i)
                    {
                        input(i, column) -= factor * reflector[i - k - 1];
                    }
                }
                for (SizeType row = 0; row < n; ++row)
                {
                    Float64 dot = 0.0;
                    for (SizeType i = k + 1; i < n; ++i)
                    {
                        dot += input(row, i) * reflector[i - k - 1];
                    }
                    const Float64 factor = 2.0 * dot / reflectorNorm;
                    for (SizeType i = k + 1; i < n; ++i)
                    {
                        input(row, i) -= factor * reflector[i - k - 1];
                    }
                }
                for (SizeType i = k + 2; i < n; ++i) { input(i, k) = 0.0; }
            }
            // ---- Francis 双位移 QR ----
            Float64 scale = 0.0;
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < n; ++c)
                {
                    scale = std::max(scale, std::fabs(input(r, c)));
                }
            }
            if (!(scale > 0.0)) { scale = 1.0; }
            const Float64 epsilon = ScalarTraits<Float64>::Epsilon();
            const Float64 floorValue = epsilon * scale;
            SizeType high = n - 1;
            Int32 iterations = 0;
            while (high >= 1)
            {
                SizeType low = high;
                while (low > 0)
                {
                    const Float64 threshold = epsilon
                        * (std::fabs(input(low - 1, low - 1)) + std::fabs(input(low, low)) + floorValue);
                    if (std::fabs(input(low, low - 1)) <= threshold)
                    {
                        input(low, low - 1) = 0.0;
                        break;
                    }
                    --low;
                }
                if (low == high)
                {
                    --high;
                    iterations = 0;
                    continue;
                }
                ++iterations;
                if (iterations > 80)
                {
                    // 停滞：接受当前值并缩小活动块，绝不空转。
                    --high;
                    iterations = 0;
                    continue;
                }
                const Float64 a = input(high - 1, high - 1);
                const Float64 b = input(high - 1, high);
                const Float64 c = input(high, high - 1);
                const Float64 d = input(high, high);
                const Float64 trace = a + d;
                const Float64 determinant = a * d - b * c;
                const Float64 discriminant = trace * trace * 0.25 - determinant;
                Float64 shiftSum = 0.0;
                Float64 shiftProduct = 0.0;
                if (iterations % 20 == 0)
                {
                    const Float64 exceptional = d + std::fabs(c);
                    shiftSum = exceptional + exceptional;
                    shiftProduct = exceptional * exceptional;
                }
                else if (discriminant >= 0.0)
                {
                    const Float64 root = std::sqrt(discriminant);
                    const Float64 first = trace * 0.5 + root;
                    const Float64 second = trace * 0.5 - root;
                    const Float64 chosen = std::fabs(first - d) <= std::fabs(second - d)
                                               ? first : second;
                    shiftSum = chosen + chosen;
                    shiftProduct = chosen * chosen;
                }
                else
                {
                    shiftSum = trace;
                    shiftProduct = determinant;
                }
                Float64 x = input(low, low) * input(low, low)
                            + input(low, low + 1) * input(low + 1, low)
                            - shiftSum * input(low, low) + shiftProduct;
                Float64 y = input(low + 1, low)
                            * (input(low, low) + input(low + 1, low + 1) - shiftSum);
                Float64 z = low + 2 <= high
                                ? input(low + 1, low) * input(low + 2, low + 1) : 0.0;
                for (SizeType k = low; k < high; ++k)
                {
                    const SizeType length = std::min<SizeType>(3, high - k + 1);
                    std::vector<Float64> bulb(length, 0.0);
                    if (length > 0) { bulb[0] = x; }
                    if (length > 1) { bulb[1] = y; }
                    if (length > 2) { bulb[2] = z; }
                    Float64 bulbNorm = 0.0;
                    for (Float64 value : bulb) { bulbNorm += value * value; }
                    bulbNorm = std::sqrt(bulbNorm);
                    if (bulbNorm > floorValue)
                    {
                        for (Float64& value : bulb) { value /= bulbNorm; }
                        bulb[0] += bulb[0] >= 0.0 ? 1.0 : -1.0;
                        Float64 unitNorm = 0.0;
                        for (Float64 value : bulb) { unitNorm += value * value; }
                        unitNorm = std::sqrt(unitNorm);
                        if (unitNorm > 0.0)
                        {
                            for (Float64& value : bulb) { value /= unitNorm; }
                            const SizeType columnStart = k > low ? k - 1 : k;
                            for (SizeType column = columnStart; column <= high; ++column)
                            {
                                Float64 dot = 0.0;
                                for (SizeType i = 0; i < length; ++i)
                                {
                                    dot += bulb[i] * input(k + i, column);
                                }
                                const Float64 factor = 2.0 * dot;
                                for (SizeType i = 0; i < length; ++i)
                                {
                                    input(k + i, column) -= factor * bulb[i];
                                }
                            }
                            const SizeType rowEnd = std::min(k + length, high);
                            for (SizeType row = 0; row <= rowEnd; ++row)
                            {
                                Float64 dot = 0.0;
                                for (SizeType i = 0; i < length; ++i)
                                {
                                    dot += input(row, k + i) * bulb[i];
                                }
                                const Float64 factor = 2.0 * dot;
                                for (SizeType i = 0; i < length; ++i)
                                {
                                    input(row, k + i) -= factor * bulb[i];
                                }
                            }
                        }
                    }
                    x = k + 1 <= high ? input(k + 1, k) : 0.0;
                    y = k + 2 <= high ? input(k + 2, k) : 0.0;
                    z = k + 3 <= high ? input(k + 3, k) : 0.0;
                }
                if (low > 0) { input(low, low - 1) = 0.0; }
            }
            // ---- 从准上三角读出特征值 ----
            SizeType index = 0;
            while (index < n)
            {
                const bool last = index + 1 >= n;
                const Float64 subdiagonal = last ? 0.0 : input(index + 1, index);
                const Float64 guard = 1e-10 * (std::fabs(input(index, index))
                    + (last ? 0.0 : std::fabs(input(index + 1, index + 1))) + floorValue);
                if (last || std::fabs(subdiagonal) <= guard)
                {
                    RealEigenvalue value;
                    value.Real = input(index, index);
                    value.Imaginary = 0.0;
                    values.push_back(value);
                    ++index;
                    continue;
                }
                const Float64 a = input(index, index);
                const Float64 b = input(index, index + 1);
                const Float64 c = subdiagonal;
                const Float64 d = input(index + 1, index + 1);
                const Float64 trace = a + d;
                const Float64 determinant = a * d - b * c;
                const Float64 discriminant = trace * trace * 0.25 - determinant;
                RealEigenvalue first;
                RealEigenvalue second;
                if (discriminant >= 0.0)
                {
                    const Float64 root = std::sqrt(discriminant);
                    first.Real = trace * 0.5 + root;
                    second.Real = trace * 0.5 - root;
                }
                else
                {
                    const Float64 root = std::sqrt(-discriminant);
                    first.Real = trace * 0.5;
                    first.Imaginary = root;
                    second.Real = trace * 0.5;
                    second.Imaginary = -root;
                }
                values.push_back(first);
                values.push_back(second);
                index += 2;
            }
            return values;
        }

        /// <summary>用部分主元高斯消元解稠密线性方程组（就地改写，失败返回 false）。</summary>
        /// <param name="matrix">n×n 系数矩阵，行主序，会被改写。</param>
        /// <param name="size">阶数。</param>
        /// <param name="right">右端向量，返回时存放解。</param>
        /// <returns>主元未退化时 true。</returns>
        [[nodiscard]] inline bool SolveDenseSystem(std::vector<Float64>& matrix, SizeType size,
                                                  std::vector<Float64>& right)
        {
            Float64 scale = 0.0;
            for (Float64 value : matrix) { scale = std::max(scale, std::fabs(value)); }
            if (!(scale > 0.0)) { return false; }
            const Float64 threshold = scale * ScalarTraits<Float64>::Epsilon() * 16.0;
            for (SizeType k = 0; k < size; ++k)
            {
                SizeType pivot = k;
                Float64 best = std::fabs(matrix[k * size + k]);
                for (SizeType r = k + 1; r < size; ++r)
                {
                    const Float64 candidate = std::fabs(matrix[r * size + k]);
                    if (candidate > best)
                    {
                        best = candidate;
                        pivot = r;
                    }
                }
                if (best <= threshold) { return false; }
                if (pivot != k)
                {
                    for (SizeType c = 0; c < size; ++c)
                    {
                        std::swap(matrix[k * size + c], matrix[pivot * size + c]);
                    }
                    std::swap(right[k], right[pivot]);
                }
                const Float64 diagonal = matrix[k * size + k];
                for (SizeType r = k + 1; r < size; ++r)
                {
                    const Float64 factor = matrix[r * size + k] / diagonal;
                    if (factor == 0.0) { continue; }
                    for (SizeType c = k; c < size; ++c)
                    {
                        matrix[r * size + c] -= factor * matrix[k * size + c];
                    }
                    right[r] -= factor * right[k];
                }
            }
            for (SizeType k = size; k > 0; --k)
            {
                const SizeType row = k - 1;
                Float64 value = right[row];
                for (SizeType c = row + 1; c < size; ++c)
                {
                    value -= matrix[row * size + c] * right[c];
                }
                right[row] = value / matrix[row * size + row];
            }
            return true;
        }

        /// <summary>
        /// 求稠密 Hessenberg 矩阵某个特征值对应的实 Ritz 向量（反迭代）：
        /// 实特征值解 (H − λI + δI)y = e<sub>first</sub>；复共轭对解
        /// ((H − aI)² + b²I)z = e<sub>first</sub>，再取 u = (H − aI)z 作为实部向量。
        /// </summary>
        /// <param name="hessenberg">n×n 稠密投影矩阵（行主序，不修改入参）。</param>
        /// <param name="size">阶数。</param>
        /// <param name="lambdaReal">特征值实部。</param>
        /// <param name="lambdaImaginary">特征值虚部。</param>
        /// <param name="vector">实 Ritz 向量输出（长度 size、已归一）；复共轭对时为其实部。</param>
        /// <param name="imaginaryVector">复共轭对的虚部向量输出；实特征值时保持为空。</param>
        /// <returns>反迭代成功时 true。</returns>
        [[nodiscard]] inline bool RitzVectorForEigenvalue(const std::vector<Float64>& hessenberg,
                                                         SizeType size,
                                                         Float64 lambdaReal,
                                                         Float64 lambdaImaginary,
                                                         std::vector<Float64>& vector,
                                                         std::vector<Float64>& imaginaryVector)
        {
            Float64 scale = 0.0;
            for (Float64 value : hessenberg) { scale = std::max(scale, std::fabs(value)); }
            if (!(scale > 0.0)) { scale = 1.0; }
            const bool complexPair =
                std::fabs(lambdaImaginary) > 1e-9 * (std::fabs(lambdaReal) + scale);
            vector.assign(size, 0.0);
            imaginaryVector.clear();
            if (!complexPair)
            {
                const Float64 perturbation = scale * 1e-10;
                std::vector<Float64> solution(size, 1.0);
                bool solved = false;
                // 反迭代：SolveDenseSystem 会就地销毁系数矩阵，所以每次都必须
                // 从未被改写的 hessenberg 重新构造——复用已分解的矩阵会得到垃圾。
                for (Int32 attempt = 0; attempt < 5; ++attempt)
                {
                    std::vector<Float64> matrix = hessenberg;
                    for (SizeType i = 0; i < size; ++i)
                    {
                        matrix[i * size + i] += perturbation - lambdaReal;
                    }
                    std::vector<Float64> right = solution;
                    if (!SolveDenseSystem(matrix, size, right)) { break; }
                    const Float64 norm = EuclideanNorm(right);
                    if (!(norm > 0.0)) { break; }
                    for (Float64& value : right) { value /= norm; }
                    solution = right;
                    solved = true;
                }
                if (!solved) { return false; }
                vector = solution;
                return true;
            }
            // 复共轭对：解 ((H−aI)² + b²I)z = e_first，再取 u = (H−aI)z
            std::vector<Float64> shifted(size * size, 0.0);
            for (SizeType r = 0; r < size; ++r)
            {
                for (SizeType c = 0; c < size; ++c)
                {
                    shifted[r * size + c] = hessenberg[r * size + c]
                        - (r == c ? lambdaReal : 0.0);
                }
            }
            std::vector<Float64> normal(size * size, 0.0);
            for (SizeType r = 0; r < size; ++r)
            {
                for (SizeType c = 0; c < size; ++c)
                {
                    Float64 sum = 0.0;
                    for (SizeType k = 0; k < size; ++k)
                    {
                        sum += shifted[r * size + k] * shifted[k * size + c];
                    }
                    normal[r * size + c] = sum
                        + (r == c ? lambdaImaginary * lambdaImaginary : 0.0);
                }
            }
            std::vector<Float64> solution(size, 1.0);
            bool solved = false;
            // 同上：每次迭代都从原始 normal 重新构造，避免复用被销毁的矩阵。
            for (Int32 attempt = 0; attempt < 5; ++attempt)
            {
                std::vector<Float64> matrix = normal;
                std::vector<Float64> right = solution;
                if (!SolveDenseSystem(matrix, size, right)) { break; }
                const Float64 norm = EuclideanNorm(right);
                if (!(norm > 0.0)) { break; }
                for (Float64& value : right) { value /= norm; }
                solution = right;
                solved = true;
            }
            if (!solved) { return false; }
            // 由 (P − bi)(x + iy) = 0（P = H − aI）展开：
            //   实部 Px + b·y = 0  →  Px = −b·y
            //   虚部 Py − b·x = 0  →  Py = +b·x
            // 正规方程 N z = e（N = P² + b²I）给出的 z 就是 x。于是
            //   x = z,  y = P z / b
            // （这里的关键：虚部向量是 P·z 而不是 b·z，写反会让 2 维残差恒不收敛。）
            std::vector<Float64> real(size, 0.0);
            std::vector<Float64> imaginary(size, 0.0);
            for (SizeType r = 0; r < size; ++r)
            {
                Float64 sum = 0.0;
                for (SizeType c = 0; c < size; ++c)
                {
                    sum += shifted[r * size + c] * solution[c];
                }
                real[r] = solution[r];
                imaginary[r] = sum / lambdaImaginary;
            }
            // 两段都要归一：残差判据要求实部/虚部同尺度，否则耦合项的量级
            // 和 b·v 不一致，残差永远收不下去。
            Float64 realNorm = EuclideanNorm(real);
            Float64 imaginaryNorm = EuclideanNorm(imaginary);
            if (!(realNorm > 0.0) || !(imaginaryNorm > 0.0)) { return false; }
            for (SizeType r = 0; r < size; ++r)
            {
                real[r] /= realNorm;
                imaginary[r] /= imaginaryNorm;
            }
            // 归一破坏了 x、y 之间「等比例」的要求，但 2 维不变子空间的
            // 残差判据只要求两向量正交且张成同一平面，所以补一次 Gram–Schmidt。
            const Float64 overlap = Dot(real, imaginary);
            SubtractScaled(overlap, real, imaginary);
            imaginaryNorm = EuclideanNorm(imaginary);
            if (!(imaginaryNorm > 0.0)) { return false; }
            for (SizeType r = 0; r < size; ++r) { imaginary[r] /= imaginaryNorm; }
            vector = real;
            imaginaryVector = imaginary;
            return true;
        }

        /// <summary>估计 ‖A‖<sub>∞</sub> 的量级（用 |A·1| 的最大分量做下界）。</summary>
        /// <param name="matrix">稀疏矩阵。</param>
        /// <returns>不小于 0 的尺度量；全零矩阵返回 1，避免后续判据退化。</returns>
        [[nodiscard]] inline Float64 EstimateOperatorScale(const SparseMatrix<Float64>& matrix)
        {
            const SizeType count = matrix.RowCount();
            if (count == 0) { return 1.0; }
            std::vector<Float64> ones(count, 1.0);
            const std::vector<Float64> product = ToVector(matrix.Multiply(ToList(ones)));
            Float64 scale = 0.0;
            for (Float64 value : product) { scale = std::max(scale, std::fabs(value)); }
            return scale > 0.0 ? scale : 1.0;
        }

        /// <summary>生成与已有基正交归一的随机方向；空间已满时返回 false。</summary>
        /// <param name="basis">已有正交基。</param>
        /// <param name="count">已有基向量个数。</param>
        /// <param name="length">向量长度。</param>
        /// <param name="source">随机源。</param>
        /// <param name="target">结果输出（长度 length）。</param>
        /// <returns>找到独立方向时 true。</returns>
        [[nodiscard]] inline bool FreshDirection(const std::vector<std::vector<Float64>>& basis,
                                                 SizeType count, SizeType length,
                                                 RandomSource& source,
                                                 std::vector<Float64>& target)
        {
            for (Int32 attempt = 0; attempt < 40; ++attempt)
            {
                target.assign(length, 0.0);
                for (SizeType i = 0; i < length; ++i) { target[i] = source.NextUniform(); }
                for (Int32 pass = 0; pass < 2; ++pass)
                {
                    for (SizeType i = 0; i < count; ++i)
                    {
                        const Float64 projection = Dot(basis[i], target);
                        if (projection != 0.0) { SubtractScaled(projection, basis[i], target); }
                    }
                }
                const Float64 norm = EuclideanNorm(target);
                if (norm > 1e-10)
                {
                    for (Float64& value : target) { value /= norm; }
                    return true;
                }
            }
            return false;
        }

        /// <summary>按抽取目标对一组（可能复的）特征值下标排序。</summary>
        /// <param name="realParts">特征值实部。</param>
        /// <param name="imaginaryParts">特征值虚部（Lanczos 全为 0）。</param>
        /// <param name="target">抽取目标。</param>
        /// <returns>排好序的下标序列（稳定排序）。</returns>
        [[nodiscard]] inline std::vector<SizeType> OrderIndices(
            const std::vector<Float64>& realParts,
            const std::vector<Float64>& imaginaryParts,
            SpectralTarget target)
        {
            std::vector<SizeType> order(realParts.size());
            const SizeType realPartsSize = realParts.size();
            for (SizeType i = 0; i < realPartsSize; ++i) { order[i] = i; }
            std::stable_sort(order.begin(), order.end(),
                             [&realParts, &imaginaryParts, target](SizeType left, SizeType right)
                             {
                                 if (target == SpectralTarget::SmallestAlgebraic)
                                 {
                                     return realParts[left] < realParts[right];
                                 }
                                 if (target == SpectralTarget::LargestMagnitude)
                                 {
                                     const Float64 leftSize = std::sqrt(
                                         realParts[left] * realParts[left]
                                         + imaginaryParts[left] * imaginaryParts[left]);
                                     const Float64 rightSize = std::sqrt(
                                         realParts[right] * realParts[right]
                                         + imaginaryParts[right] * imaginaryParts[right]);
                                     return leftSize > rightSize;
                                 }
                                 return realParts[left] > realParts[right];
                             });
            return order;
        }

        /// <summary>把若干列向量装成 n 行的特征向量矩阵。</summary>
        /// <param name="rows">行数 n。</param>
        /// <param name="vectors">每项一列。</param>
        /// <returns>n × 列数的矩阵。</returns>
        [[nodiscard]] inline Matrix<Float64> BuildVectorMatrix(
            SizeType rows, const std::vector<std::vector<Float64>>& vectors)
        {
            Matrix<Float64> result(rows, vectors.size());
            for (SizeType column = 0; column < vectors.size(); ++column)
            {
                for (SizeType row = 0; row < rows; ++row)
                {
                    result(row, column) = vectors[column][row];
                }
            }
            return result;
        }

        /// <summary>
        /// 厚重启 Lanczos 主循环（对称矩阵）。每轮用真实 matvec 重算投影
        /// PᵀAP，因此重启后投影矩阵与 A 严格自洽。
        /// </summary>
        /// <param name="operatorNode">谱算子（必须未反演，即 y = A·v）。</param>
        /// <param name="count">要抽取的特征对个数。</param>
        /// <param name="options">配置项。</param>
        /// <param name="target">抽取目标。</param>
        /// <returns>Krylov 过程的结果。</returns>
        [[nodiscard]] inline KrylovOutcome RunLanczos(SpectralOperator& operatorNode,
                                                     Int32 count,
                                                     const SparseEigenOptions& options,
                                                     SpectralTarget target)
        {
            KrylovOutcome outcome;
            const SizeType n = operatorNode.Matrix->RowCount();
            const Int32 wanted = std::min<Int32>(count, static_cast<Int32>(n));
            const Int32 krylov = std::min<Int32>(
                std::max<Int32>(options.KrylovDimension, wanted + 2), static_cast<Int32>(n));
            const SizeType basisLimit = static_cast<SizeType>(krylov);
            std::vector<std::vector<Float64>> basis(basisLimit);
            RandomSource source(options.RandomSeed);
            std::vector<Float64> start;
            if (!FreshDirection(basis, 0, n, source, start))
            {
                outcome.Message = "cannot build an initial Krylov vector";
                return outcome;
            }
            basis[0] = start;
            SizeType size = 1;
            std::vector<Float64> pending;
            Float64 pendingLength = 0.0;
            std::vector<Float64> projection;
            const Float64 operatorScale = EstimateOperatorScale(*operatorNode.Matrix);
            const Float64 floorValue = 8.0 * ScalarTraits<Float64>::Epsilon() * operatorScale;
            const Float64 relative = options.Tolerance > 0.0 ? options.Tolerance : 1e-10;
            const Int32 passes = options.UseFullReorthogonalization ? 2 : 1;
            const Int32 maxCycles = std::max<Int32>(1, options.MaxIterations);
            Int32 cycles = 0;
            while (cycles < maxCycles)
            {
                ++cycles;
                // ---------------- 扩展 Krylov 子空间 ----------------
                pending.clear();
                pendingLength = 0.0;
                while (size <= basisLimit)
                {
                    std::vector<Float64> product = operatorNode.Apply(basis[size - 1]);
                    for (Int32 pass = 0; pass < passes; ++pass)
                    {
                        for (SizeType i = 0; i < size; ++i)
                        {
                            const Float64 coefficient = Dot(basis[i], product);
                            if (coefficient != 0.0)
                            {
                                SubtractScaled(coefficient, basis[i], product);
                            }
                        }
                    }
                    const Float64 beta = EuclideanNorm(product);
                    // 崩溃判据：重正交后的残差 ≤ 8·ε·‖A‖ 判定不变子空间已封闭。
                    // 阈值不能再小——单位阵这类完全退化谱的正交化残差恰好落在
                    // 5ε·‖A‖ 量级，阈值更严就会把「已封闭」误判成「还能扩张」，
                    // 于是把舍入噪声当成新方向，最终得到 2.0 这种荒谬的 Ritz 值。
                    if (beta <= floorValue || beta == 0.0)
                    {
                        if (size >= basisLimit) { break; }
                        std::vector<Float64> fresh;
                        if (!FreshDirection(basis, size, n, source, fresh)) { break; }
                        basis[size] = fresh;
                        ++size;
                        continue;
                    }
                    if (size >= basisLimit)
                    {
                        pendingLength = beta;
                        for (Float64& value : product) { value /= beta; }
                        pending = product;
                        break;
                    }
                    for (Float64& value : product) { value /= beta; }
                    basis[size] = product;
                    ++size;
                }
                // ---------------- 重算投影矩阵 H = VᵀAV ----------------
                projection.assign(size * size, 0.0);
                for (SizeType column = 0; column < size; ++column)
                {
                    const std::vector<Float64> product = operatorNode.Apply(basis[column]);
                    for (SizeType row = 0; row <= column; ++row)
                    {
                        const Float64 value = Dot(basis[row], product);
                        projection[row * size + column] = value;
                        projection[column * size + row] = value;
                    }
                }
                Matrix<Float64> small(size, size);
                for (SizeType r = 0; r < size; ++r)
                {
                    for (SizeType c = 0; c < size; ++c)
                    {
                        small(r, c) = projection[r * size + c];
                    }
                }
                // ---------------- Rayleigh–Ritz ----------------
                const EigenResult<Float64> eigen = SymmetricEigen(small);
                std::vector<Float64> ritz(size, 0.0);
                for (SizeType k = 0; k < size; ++k) { ritz[k] = eigen.Values[k]; }
                const std::vector<Float64> noImaginary(size, 0.0);
                const std::vector<SizeType> order = OrderIndices(ritz, noImaginary, target);
                outcome.Values.clear();
                outcome.Vectors.clear();
                outcome.Estimates.clear();
                for (Int32 k = 0; k < wanted; ++k)
                {
                    const SizeType selected = order[static_cast<SizeType>(k)];
                    outcome.Values.push_back(ritz[selected]);
                    std::vector<Float64> combined(n, 0.0);
                    for (SizeType r = 0; r < size; ++r)
                    {
                        AddScaled(eigen.Vectors(r, selected), basis[r], combined);
                    }
                    const Float64 norm = EuclideanNorm(combined);
                    if (norm > 0.0)
                    {
                        for (Float64& value : combined) { value /= norm; }
                    }
                    outcome.Vectors.push_back(combined);
                    // 残差估计 |β_m|·|y_m|；没有待定向量说明子空间已封闭，估计取 0。
                    Float64 estimate = 0.0;
                    if (pendingLength > 0.0)
                    {
                        estimate = std::fabs(eigen.Vectors(size - 1, selected)) * pendingLength;
                    }
                    outcome.Estimates.push_back(estimate);
                }
                outcome.BasisSize = static_cast<Int32>(size);
                outcome.Cycles = cycles;
                // ---------------- 实测残差复核 ----------------
                Float64 worstResidual = 0.0;
                for (Int32 k = 0; k < wanted; ++k)
                {
                    const SizeType index = static_cast<SizeType>(k);
                    std::vector<Float64> product = operatorNode.Apply(outcome.Vectors[index]);
                    SubtractScaled(outcome.Values[index], outcome.Vectors[index], product);
                    worstResidual = std::max(worstResidual, EuclideanNorm(product));
                }
                outcome.ResidualNorm = worstResidual;
                bool estimatesSatisfied = true;
                for (Int32 k = 0; k < wanted; ++k)
                {
                    const SizeType index = static_cast<SizeType>(k);
                    const Float64 tolerance = std::max(
                        relative * std::fabs(outcome.Values[index]), floorValue);
                    if (outcome.Estimates[index] > tolerance) { estimatesSatisfied = false; }
                }
                const Float64 residualLimit = std::max(relative * operatorScale, floorValue);
                if (estimatesSatisfied && worstResidual <= residualLimit)
                {
                    outcome.Converged = true;
                    return outcome;
                }
                // ---------------- 厚重启：保留 count+4 个 Ritz 向量 ----------------
                const Int32 keep = static_cast<Int32>(std::min<SizeType>(
                    static_cast<SizeType>(wanted) + 4, size > 1 ? size - 1 : 1));
                std::vector<std::vector<Float64>> retained;
                retained.reserve(static_cast<SizeType>(keep));
                for (Int32 k = 0; k < keep; ++k)
                {
                    const SizeType selected = order[static_cast<SizeType>(k)];
                    std::vector<Float64> combined(n, 0.0);
                    for (SizeType r = 0; r < size; ++r)
                    {
                        AddScaled(eigen.Vectors(r, selected), basis[r], combined);
                    }
                    for (Int32 pass = 0; pass < 2; ++pass)
                    {
                        for (SizeType previous = 0; previous < retained.size(); ++previous)
                        {
                            const Float64 coefficient = Dot(retained[previous], combined);
                            if (coefficient != 0.0)
                            {
                                SubtractScaled(coefficient, retained[previous], combined);
                            }
                        }
                    }
                    const Float64 norm = EuclideanNorm(combined);
                    if (norm <= 1e-12) { continue; }
                    for (Float64& value : combined) { value /= norm; }
                    retained.push_back(combined);
                }
                if (retained.empty())
                {
                    outcome.Message = "thick restart collapsed to an empty basis";
                    return outcome;
                }
                for (std::vector<Float64>& slot : basis) { slot.assign(n, 0.0); }
                for (SizeType r = 0; r < retained.size(); ++r) { basis[r] = retained[r]; }
                size = retained.size();
            }
            outcome.Cycles = cycles;
            outcome.Message = "iteration limit reached before the residual tolerance was met";
            return outcome;
        }

        /// <summary>
        /// 厚重启 Arnoldi 主循环（非对称矩阵）。每轮建 Krylov 基、算投影
        /// H = VᵀAV，用 DenseRealEigenvalues 求 H 的特征值，再以目标方向的
        /// 实 Ritz 向量做厚重启。
        /// </summary>
        /// <param name="operatorNode">谱算子（必须未反演）。</param>
        /// <param name="count">要抽取的特征值个数。</param>
        /// <param name="options">配置项。</param>
        /// <returns>Krylov 过程的结果；复特征值只给实部。</returns>
        [[nodiscard]] inline KrylovOutcome RunArnoldi(SpectralOperator& operatorNode,
                                                     Int32 count,
                                                     const SparseEigenOptions& options)
        {
            KrylovOutcome outcome;
            const SizeType n = operatorNode.Matrix->RowCount();
            const Int32 wanted = std::min<Int32>(count, static_cast<Int32>(n));
            const Int32 krylov = std::min<Int32>(
                std::max<Int32>(options.KrylovDimension, wanted + 2), static_cast<Int32>(n));
            const SizeType basisLimit = static_cast<SizeType>(krylov);
            std::vector<std::vector<Float64>> basis(basisLimit);
            RandomSource source(options.RandomSeed);
            std::vector<Float64> start;
            if (!FreshDirection(basis, 0, n, source, start))
            {
                outcome.Message = "cannot build an initial Krylov vector";
                return outcome;
            }
            basis[0] = start;
            SizeType size = 1;
            std::vector<Float64> projection;
            const Float64 operatorScale = EstimateOperatorScale(*operatorNode.Matrix);
            const Float64 floorValue = 8.0 * ScalarTraits<Float64>::Epsilon() * operatorScale;
            const Float64 relative = options.Tolerance > 0.0 ? options.Tolerance : 1e-10;
            const Int32 passes = options.UseFullReorthogonalization ? 2 : 1;
            const Int32 maxCycles = std::max<Int32>(1, options.MaxIterations);
            const Float64 residualLimit = std::max(relative * operatorScale, floorValue);
            Int32 cycles = 0;
            while (cycles < maxCycles)
            {
                ++cycles;

                while (size <= basisLimit)
                {
                    std::vector<Float64> product = operatorNode.Apply(basis[size - 1]);
                    for (Int32 pass = 0; pass < passes; ++pass)
                    {
                        for (SizeType i = 0; i < size; ++i)
                        {
                            const Float64 coefficient = Dot(basis[i], product);
                            if (coefficient != 0.0)
                            {
                                SubtractScaled(coefficient, basis[i], product);
                            }
                        }
                    }
                    const Float64 beta = EuclideanNorm(product);
                    if (beta <= floorValue || beta == 0.0)
                    {
                        // 不变子空间已封闭：能注入新方向就继续，否则停止增长
                        // （不是失败——现有基照样能给出本轮 Ritz 值）。
                        std::vector<Float64> fresh;
                        if (size + 1 >= basisLimit
                            || !FreshDirection(basis, size, n, source, fresh))
                        {
                            break;
                        }
                        basis[size] = fresh;
                        ++size;
                        continue;
                    }
                    if (size >= basisLimit) { break; }
                    for (Float64& value : product) { value /= beta; }
                    basis[size] = product;
                    ++size;
                }
                // ---------------- 投影 H = VᵀAV ----------------
                projection.assign(size * size, 0.0);
                for (SizeType column = 0; column < size; ++column)
                {
                    const std::vector<Float64> product = operatorNode.Apply(basis[column]);
                    for (SizeType row = 0; row < size; ++row)
                    {
                        projection[row * size + column] = Dot(basis[row], product);
                    }
                }
                Matrix<Float64> small(size, size);
                for (SizeType r = 0; r < size; ++r)
                {
                    for (SizeType c = 0; c < size; ++c)
                    {
                        small(r, c) = projection[r * size + c];
                    }
                }
                const std::vector<RealEigenvalue> spectrum = DenseRealEigenvalues(small);
                std::vector<Float64> realParts(spectrum.size(), 0.0);
                std::vector<Float64> imaginaryParts(spectrum.size(), 0.0);
                bool containsComplex = false;
                for (SizeType i = 0; i < spectrum.size(); ++i)
                {
                    realParts[i] = spectrum[i].Real;
                    imaginaryParts[i] = spectrum[i].Imaginary;
                    if (std::fabs(spectrum[i].Imaginary)
                        > 1e-9 * (std::fabs(spectrum[i].Real) + operatorScale))
                    {
                        containsComplex = true;
                    }
                }
                outcome.HasComplex = containsComplex;
                const std::vector<SizeType> order =
                    OrderIndices(realParts, imaginaryParts, SpectralTarget::LargestMagnitude);
                outcome.Values.clear();
                outcome.Vectors.clear();
                outcome.Estimates.clear();
                std::vector<std::vector<Float64>> imaginaryVectors;
                for (Int32 k = 0; k < wanted; ++k)
                {
                    const SizeType selected = order[static_cast<SizeType>(k)];
                    outcome.Values.push_back(realParts[selected]);
                    std::vector<Float64> coefficients;
                    std::vector<Float64> imaginaryCoefficients;
                    if (!RitzVectorForEigenvalue(projection, size, realParts[selected],
                                                 imaginaryParts[selected], coefficients,
                                                 imaginaryCoefficients))
                    {
                        coefficients.assign(size, 0.0);
                        coefficients[selected] = 1.0;
                        imaginaryCoefficients.clear();
                    }
                    std::vector<Float64> combined(n, 0.0);
                    std::vector<Float64> combinedImaginary(n, 0.0);
                    for (SizeType r = 0; r < size; ++r)
                    {
                        AddScaled(coefficients[r], basis[r], combined);
                        if (r < imaginaryCoefficients.size())
                        {
                            AddScaled(imaginaryCoefficients[r], basis[r], combinedImaginary);
                        }
                    }
                    const Float64 norm = EuclideanNorm(combined);
                    if (norm > 0.0)
                    {
                        for (Float64& value : combined) { value /= norm; }
                    }
                    outcome.Vectors.push_back(combined);
                    imaginaryVectors.push_back(combinedImaginary);
                    outcome.Estimates.push_back(std::fabs(coefficients[size - 1]));
                }
                outcome.BasisSize = static_cast<Int32>(size);
                outcome.Cycles = cycles;
                Float64 worstResidual = 0.0;
                for (Int32 k = 0; k < wanted; ++k)
                {
                    const SizeType index = static_cast<SizeType>(k);
                    // λ 为实数时判据是 ‖Av − λv‖；λ 为复数时实向量不可能有小的
                    // 实残差，正确的量是 2 维不变子空间残差
                    // ‖Av − a·v + b·w‖ 与 ‖Aw − b·v − a·w‖ 的最大值，
                    // 其中 (a, b) = λ 的实部与虚部、v/w 为其实部/虚部向量。
                    const Float64 realPart = outcome.Values[index];
                    const SizeType selected = order[static_cast<SizeType>(k)];
                    const Float64 imaginaryPart = imaginaryParts[selected];
                    const std::vector<Float64>& imaginaryVector = imaginaryVectors[index];
                    std::vector<Float64> product = operatorNode.Apply(outcome.Vectors[index]);
                    SubtractScaled(realPart, outcome.Vectors[index], product);
                    if (!imaginaryVector.empty())
                    {
                        AddScaled(imaginaryPart, imaginaryVector, product);
                    }
                    Float64 local = EuclideanNorm(product);
                    if (!imaginaryVector.empty())
                    {
                        std::vector<Float64> second = operatorNode.Apply(imaginaryVector);
                        SubtractScaled(realPart, imaginaryVector, second);
                        SubtractScaled(imaginaryPart, outcome.Vectors[index], second);
                        local = std::max(local, EuclideanNorm(second));
                    }
                    worstResidual = std::max(worstResidual, local);
                }
                outcome.ResidualNorm = worstResidual;
                if (worstResidual <= residualLimit)
                {
                    outcome.Converged = true;
                    return outcome;
                }
                // ---------------- 厚重启 ----------------
                const Int32 keep = static_cast<Int32>(std::min<SizeType>(
                    static_cast<SizeType>(wanted) + 4, size > 1 ? size - 1 : 1));
                std::vector<std::vector<Float64>> retained;
                retained.reserve(static_cast<SizeType>(keep));
                for (Int32 k = 0; k < keep; ++k)
                {
                    const SizeType selected = order[static_cast<SizeType>(k)];
                    std::vector<Float64> coefficients;
                    std::vector<Float64> imaginaryCoefficients;
                    if (!RitzVectorForEigenvalue(projection, size, realParts[selected],
                                                 imaginaryParts[selected], coefficients,
                                                 imaginaryCoefficients))
                    {
                        continue;
                    }
                    std::vector<Float64> combined(n, 0.0);
                    std::vector<Float64> combinedImaginary(n, 0.0);
                    for (SizeType r = 0; r < size; ++r)
                    {
                        AddScaled(coefficients[r], basis[r], combined);
                        if (r < imaginaryCoefficients.size())
                        {
                            AddScaled(imaginaryCoefficients[r], basis[r], combinedImaginary);
                        }
                    }
                    for (Int32 pass = 0; pass < 2; ++pass)
                    {
                        for (SizeType previous = 0; previous < retained.size(); ++previous)
                        {
                            Float64 coefficient = Dot(retained[previous], combined);
                            if (coefficient != 0.0)
                            {
                                SubtractScaled(coefficient, retained[previous], combined);
                            }
                            coefficient = Dot(retained[previous], combinedImaginary);
                            if (coefficient != 0.0)
                            {
                                SubtractScaled(coefficient, retained[previous], combinedImaginary);
                            }
                        }
                        const Float64 realNorm = EuclideanNorm(combined);
                        if (realNorm > 0.0)
                        {
                            const Float64 projection = Dot(combined, combinedImaginary) / realNorm;
                            if (projection != 0.0)
                            {
                                SubtractScaled(projection / realNorm, combined, combinedImaginary);
                            }
                        }
                    }
                    // 实部与虚部都要进重启基：只留实部会丢掉整个虚方向，
                    // 复共轭对在下一轮就再也收敛不回来。
                    const Float64 norm = EuclideanNorm(combined);
                    if (norm > 1e-12)
                    {
                        for (Float64& value : combined) { value /= norm; }
                        retained.push_back(combined);
                    }
                    const Float64 imaginaryNorm = EuclideanNorm(combinedImaginary);
                    if (imaginaryNorm > 1e-12
                        && static_cast<Int32>(retained.size()) < keep)
                    {
                        for (Float64& value : combinedImaginary) { value /= imaginaryNorm; }
                        retained.push_back(combinedImaginary);
                    }
                }
                if (retained.empty())
                {
                    outcome.Message = "Arnoldi restart collapsed to an empty basis";
                    return outcome;
                }
                for (std::vector<Float64>& slot : basis) { slot.assign(n, 0.0); }
                for (SizeType r = 0; r < retained.size(); ++r) { basis[r] = retained[r]; }
                size = retained.size();
            }
            outcome.Cycles = cycles;
            outcome.Message = "iteration limit reached before the residual tolerance was met";
            return outcome;
        }

        /// <summary>把 Krylov 结果打包成公开结果结构。</summary>
        /// <param name="outcome">Krylov 过程输出。</param>
        /// <param name="operatorNode">谱算子（取 matvec 计数）。</param>
        /// <param name="options">配置项（决定是否保留特征向量）。</param>
        /// <param name="rows">矩阵阶数。</param>
        /// <returns>公开结果。</returns>
        [[nodiscard]] inline SparseEigenResult PackOutcome(const KrylovOutcome& outcome,
                                                          const SpectralOperator& operatorNode,
                                                          const SparseEigenOptions& options,
                                                          SizeType rows)
        {
            SparseEigenResult result;
            result.Converged = outcome.Converged;
            result.Iterations = outcome.Cycles;
            result.MatVecCount = operatorNode.MatVecCount;
            result.ResidualNorm = outcome.ResidualNorm;
            result.HasComplexEigenvalues = outcome.HasComplex;
            for (Float64 value : outcome.Values) { result.Eigenvalues.Add(value); }
            if (options.ComputeEigenvectors && !outcome.Vectors.empty())
            {
                result.Eigenvectors = BuildVectorMatrix(rows, outcome.Vectors);
            }
            if (!outcome.Message.IsEmpty())
            {
                result.Message = outcome.Message;
            }
            else if (outcome.Converged)
            {
                result.Message = "converged in ";
                AppendInteger(result.Message, outcome.Cycles);
                result.Message.Append(" cycles, Krylov dimension ");
                AppendInteger(result.Message, outcome.BasisSize);
                result.Message.Append(", max residual ");
                AppendReal(result.Message, outcome.ResidualNorm);
            }
            else
            {
                result.Message = "not converged";
            }
            return result;
        }

        /// <summary>校验入参；不合法时把原因写进 result 并返回 false。</summary>
        /// <param name="matrix">输入矩阵。</param>
        /// <param name="count">请求的特征值个数。</param>
        /// <param name="result">失败时写入 Message。</param>
        /// <returns>可以继续计算时 true。</returns>
        [[nodiscard]] inline bool ValidateRequest(const SparseMatrix<Float64>& matrix,
                                                  Int32 count,
                                                  SparseEigenResult& result)
        {
            const SizeType rows = matrix.RowCount();
            if (rows == 0)
            {
                result.Message = "matrix must not be empty";
                return false;
            }
            if (rows != matrix.ColumnCount())
            {
                result.Message = "matrix must be square";
                return false;
            }
            if (count <= 0)
            {
                result.Message = "count must be positive";
                return false;
            }
            if (static_cast<SizeType>(count) > rows)
            {
                result.Message = "count exceeds the matrix order";
                return false;
            }
            return true;
        }
    }

    /// <summary>稀疏矩阵迭代特征值求解的静态门面（全部接口不抛异常）。</summary>
    class SparseEigen final
    {
    private:
        /// <summary>对称矩阵的公共实现：跑 Lanczos 并打包结果。</summary>
        /// <param name="matrix">对称稀疏矩阵。</param>
        /// <param name="count">特征对个数。</param>
        /// <param name="options">配置项。</param>
        /// <param name="target">抽取目标。</param>
        /// <returns>结果结构。</returns>
        [[nodiscard]] static SparseEigenResult RunSymmetric(
            const SparseMatrix<Float64>& matrix, Int32 count,
            const SparseEigenOptions& options, SparseEigenDetail::SpectralTarget target)
        {
            SparseEigenResult result;
            if (!SparseEigenDetail::ValidateRequest(matrix, count, result)) { return result; }
            SparseEigenDetail::SpectralOperator operatorNode;
            operatorNode.Matrix = &matrix;
            operatorNode.Inverted = false;
            const SparseEigenDetail::KrylovOutcome outcome =
                SparseEigenDetail::RunLanczos(operatorNode, count, options, target);
            return SparseEigenDetail::PackOutcome(outcome, operatorNode, options,
                                                 matrix.RowCount());
        }

    public:
        /// <summary>
        /// 最小代数特征值（升序）。对 A 直接做厚重启 Lanczos，默认不走位移反演：
        /// 内层迭代解会向谱投影注入误差，对高相对精度反而更不利。
        /// 要求 A 对称（本文件不检测，请用 VerifyEigenpair 复核）。
        /// </summary>
        /// <param name="matrix">对称稀疏方阵。</param>
        /// <param name="count">要返回的特征对个数，须在 1 到矩阵阶数之间。</param>
        /// <param name="options">迭代上限、Krylov 维数、容差等配置。</param>
        /// <returns>升序特征值及对应特征向量；失败时 Converged 为 false。</returns>
        [[nodiscard]] static SparseEigenResult LanczosSmallest(const SparseMatrix<Float64>& matrix,
                                                              Int32 count,
                                                              const SparseEigenOptions& options)
        {
            return RunSymmetric(matrix, count, options,
                                SparseEigenDetail::SpectralTarget::SmallestAlgebraic);
        }

        /// <summary>
        /// 最大代数特征值（降序）。同样直接对 A 做厚重启 Lanczos。
        /// 要求 A 对称（本文件不检测）。
        /// </summary>
        /// <param name="matrix">对称稀疏方阵。</param>
        /// <param name="count">要返回的特征对个数，须在 1 到矩阵阶数之间。</param>
        /// <param name="options">迭代上限、Krylov 维数、容差等配置。</param>
        /// <returns>降序特征值及对应特征向量；失败时 Converged 为 false。</returns>
        [[nodiscard]] static SparseEigenResult LanczosLargest(const SparseMatrix<Float64>& matrix,
                                                             Int32 count,
                                                             const SparseEigenOptions& options)
        {
            return RunSymmetric(matrix, count, options,
                                SparseEigenDetail::SpectralTarget::LargestAlgebraic);
        }

        /// <summary>
        /// 模最大的特征值（按 |λ| 降序）。谱分布偏向负半轴时（例如平移过的
        /// Laplacian）这才是「主特征值」，LanczosLargest 会取错端。
        /// 要求 A 对称（本文件不检测）。
        /// </summary>
        /// <param name="matrix">对称稀疏方阵。</param>
        /// <param name="count">要返回的特征对个数，须在 1 到矩阵阶数之间。</param>
        /// <param name="options">迭代上限、Krylov 维数、容差等配置。</param>
        /// <returns>按 |λ| 降序的特征值及对应特征向量；失败时 Converged 为 false。</returns>
        [[nodiscard]] static SparseEigenResult LanczosLargestMagnitude(
            const SparseMatrix<Float64>& matrix, Int32 count, const SparseEigenOptions& options)
        {
            return RunSymmetric(matrix, count, options,
                                SparseEigenDetail::SpectralTarget::LargestMagnitude);
        }

        /// <summary>
        /// 非对称矩阵的 Arnoldi 迭代（厚重启 + Rayleigh–Ritz）。
        /// 特征值按 |λ| 降序；复共轭对只返回实部（两项都填 Re(λ)），并把
        /// HasComplexEigenvalues 置 true。特征向量是该对对应的实部向量。
        /// </summary>
        /// <param name="matrix">任意稀疏方阵，不要求对称。</param>
        /// <param name="count">要返回的特征值个数，须在 1 到矩阵阶数之间。</param>
        /// <param name="options">迭代上限、Krylov 维数、容差等配置。</param>
        /// <returns>按 |λ| 降序的实部特征值；失败时 Converged 为 false。</returns>
        [[nodiscard]] static SparseEigenResult Arnoldi(const SparseMatrix<Float64>& matrix,
                                                      Int32 count,
                                                      const SparseEigenOptions& options)
        {
            SparseEigenResult result;
            if (!SparseEigenDetail::ValidateRequest(matrix, count, result)) { return result; }
            SparseEigenDetail::SpectralOperator operatorNode;
            operatorNode.Matrix = &matrix;
            operatorNode.Inverted = false;
            const SparseEigenDetail::KrylovOutcome outcome =
                SparseEigenDetail::RunArnoldi(operatorNode, count, options);
            return SparseEigenDetail::PackOutcome(outcome, operatorNode, options,
                                                 matrix.RowCount());
        }

        /// <summary>
        /// 距 shift 最近的特征值。内部对 (A − σI) 做位移反演：先用 Jacobi
        /// 预条件 CG 解 (A − σI)x = b；CG 遇到 pᵀAp ≤ 0（σ 落在谱内部、矩阵
        /// 不定）时自动退化为正规方程的 CGLS。随后对 (A − σI) 的逆跑 Lanczos，
        /// 取模最大的 θ，再映射回 λ = σ + 1/θ。要求 A 对称（本文件不检测）。
        /// </summary>
        /// <param name="matrix">对称稀疏方阵。</param>
        /// <param name="shift">位移 σ；在谱外收敛最快，落在谱内也能跑（走 CGLS）。</param>
        /// <param name="count">要返回的特征对个数，须在 1 到矩阵阶数之间。</param>
        /// <param name="options">迭代上限、Krylov 维数、容差等配置。</param>
        /// <returns>按 |λ − σ| 升序的特征值；失败时 Converged 为 false。</returns>
        [[nodiscard]] static SparseEigenResult ShiftInvert(const SparseMatrix<Float64>& matrix,
                                                           Float64 shift, Int32 count,
                                                           const SparseEigenOptions& options)
        {
            SparseEigenResult result;
            if (!SparseEigenDetail::ValidateRequest(matrix, count, result)) { return result; }
            SparseEigenDetail::SpectralOperator inverted;
            inverted.Matrix = &matrix;
            inverted.Shift = shift;
            inverted.Inverted = true;
            inverted.InnerTolerance = std::min<Float64>(1e-13, options.Tolerance * 1e-2);
            SparseEigenDetail::KrylovOutcome outcome = SparseEigenDetail::RunLanczos(
                inverted, count, options,
                SparseEigenDetail::SpectralTarget::LargestMagnitude);
            for (Float64& value : outcome.Values)
            {
                value = std::fabs(value) > 1e-300 ? shift + 1.0 / value : shift;
            }
            // 反演算子的 Ritz 值不是 A 的特征值，残差必须回到 A 上复核。
            SparseEigenDetail::SpectralOperator direct;
            direct.Matrix = &matrix;
            direct.MatVecCount = inverted.MatVecCount;
            Float64 worst = 0.0;
            for (SizeType k = 0; k < outcome.Values.size() && k < outcome.Vectors.size(); ++k)
            {
                std::vector<Float64> product = direct.Apply(outcome.Vectors[k]);
                SparseEigenDetail::SubtractScaled(outcome.Values[k], outcome.Vectors[k], product);
                worst = std::max(worst, SparseEigenDetail::EuclideanNorm(product));
            }
            outcome.ResidualNorm = worst;
            const Float64 scale = SparseEigenDetail::EstimateOperatorScale(matrix);
            const Float64 limit = std::max(options.Tolerance * scale,
                                           8.0 * ScalarTraits<Float64>::Epsilon() * scale);
            outcome.Converged = worst <= limit;
            if (!outcome.Converged && outcome.Message.IsEmpty())
            {
                outcome.Message = "shift-invert residual exceeded the tolerance";
            }
            return SparseEigenDetail::PackOutcome(outcome, direct, options, matrix.RowCount());
        }

        /// <summary>
        /// 审计任意 (λ, v)：计算残差 ‖Av − λv‖ 与规范性误差 |vᵀv − 1|。
        /// 这是让调用方独立复核任何来源（本文件、外部求解器、手写向量）的入口。
        /// </summary>
        /// <param name="matrix">矩阵，不要求对称。</param>
        /// <param name="eigenvalue">待检验的特征值。</param>
        /// <param name="eigenvector">待检验的特征向量，长度必须等于矩阵阶数。</param>
        /// <param name="residualNorm">输出：‖Av − λv‖ 的 2 范数除以 ‖v‖ 的 2 范数。</param>
        /// <param name="orthogonalityError">输出：|vᵀv − 1|。</param>
        /// <returns>维度合法且结果有限时 true；入参非法时 false（两个输出清零）。</returns>
        [[nodiscard]] static bool VerifyEigenpair(const SparseMatrix<Float64>& matrix,
                                                 Float64 eigenvalue,
                                                 const Collections::List<Float64>& eigenvector,
                                                 Float64& residualNorm,
                                                 Float64& orthogonalityError)
        {
            residualNorm = 0.0;
            orthogonalityError = 0.0;
            const SizeType n = matrix.RowCount();
            if (n == 0 || n != matrix.ColumnCount() || eigenvector.Count() != n) { return false; }
            if (!std::isfinite(eigenvalue)) { return false; }
            const std::vector<Float64> vector = SparseEigenDetail::ToVector(eigenvector);
            for (Float64 value : vector)
            {
                if (!std::isfinite(value)) { return false; }
            }
            const Float64 norm = SparseEigenDetail::EuclideanNorm(vector);
            if (!(norm > 0.0))
            {
                // 零向量：残差按定义无法归一，规范性误差记为 1。
                orthogonalityError = 1.0;
                return true;
            }
            std::vector<Float64> product =
                SparseEigenDetail::ToVector(matrix.Multiply(eigenvector));
            SparseEigenDetail::SubtractScaled(eigenvalue, vector, product);
            residualNorm = SparseEigenDetail::EuclideanNorm(product) / norm;
            orthogonalityError = std::fabs(norm * norm - 1.0);
            return std::isfinite(residualNorm) && std::isfinite(orthogonalityError);
        }

        /// <summary>
        /// 直接暴露 Lanczos 三对角化的 α/β：前 steps 步得到的对称三对角 T 满足
        /// T(i,i) = α(i)、T(i+1,i) = T(i,i+1) = β(i)。返回长度为
        /// 2·(有效步数)−1 的列表，布局为 α(0), β(0), α(1), β(1), …, α(末)；
        /// 提前崩溃时列表更短。只做一轮（不重启），保证 T 严格三对角，
        /// 可直接与解析谱对比来审计 Lanczos 约化本身。
        /// </summary>
        /// <param name="matrix">对称稀疏方阵。</param>
        /// <param name="steps">Lanczos 步数，须至少为 1。</param>
        /// <param name="seed">初始向量的随机种子。</param>
        /// <returns>α/β 交错序列；入参非法时返回空列表。</returns>
        [[nodiscard]] static Collections::List<Float64> LanczosTridiagonal(
            const SparseMatrix<Float64>& matrix, Int32 steps, UInt64 seed)
        {
            Collections::List<Float64> result;
            const SizeType n = matrix.RowCount();
            if (n == 0 || n != matrix.ColumnCount() || steps <= 0) { return result; }
            const SizeType limit = std::min<SizeType>(static_cast<SizeType>(steps), n);
            std::vector<std::vector<Float64>> basis(limit + 1);
            SparseEigenDetail::RandomSource source(seed);
            std::vector<Float64> start;
            if (!SparseEigenDetail::FreshDirection(basis, 0, n, source, start)) { return result; }
            basis[0] = start;
            const Float64 scale = SparseEigenDetail::EstimateOperatorScale(matrix);
            const Float64 floorValue = 8.0 * ScalarTraits<Float64>::Epsilon() * scale;
            std::vector<Float64> alpha;
            std::vector<Float64> beta;
            for (SizeType step = 0; step < limit; ++step)
            {
                std::vector<Float64> product = SparseEigenDetail::ToVector(
                    matrix.Multiply(SparseEigenDetail::ToList(basis[step])));
                alpha.push_back(SparseEigenDetail::Dot(basis[step], product));
                SparseEigenDetail::SubtractScaled(alpha.back(), basis[step], product);
                if (step > 0 && !beta.empty())
                {
                    SparseEigenDetail::SubtractScaled(beta.back(), basis[step - 1], product);
                }
                for (Int32 pass = 0; pass < 2; ++pass)
                {
                    for (SizeType i = 0; i <= step; ++i)
                    {
                        const Float64 coefficient = SparseEigenDetail::Dot(basis[i], product);
                        if (coefficient != 0.0)
                        {
                            SparseEigenDetail::SubtractScaled(coefficient, basis[i], product);
                        }
                    }
                }
                const Float64 length = SparseEigenDetail::EuclideanNorm(product);
                if (step + 1 >= limit || length <= floorValue) { break; }
                beta.push_back(length);
                for (Float64& value : product) { value /= length; }
                basis[step + 1] = product;
            }
            for (SizeType i = 0; i < alpha.size(); ++i)
            {
                result.Add(alpha[i]);
                if (i < beta.size()) { result.Add(beta[i]); }
            }
            return result;
        }
    };
}
