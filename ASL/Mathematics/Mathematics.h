#pragma once

// ============================================================================
//  ASL/Mathematics/Mathematics.h
//  Mathematics 门类汇总头 —— 数值、统计、图论与几何
//
//  为什么单独提供
//  --------------------------------------------------------------------------
//  ASL/ASL.h 一次包含全部模块（编译期开销较大）。生产代码若只用某个门类，
//  直接包含本头即可，预处理规模与前端解析时间都显著下降。实测（clang -O2）：
//      两个全量汇总头   556078 行 / 约 12.3 秒前端
//      按需 7 个具体头  139717 行 / 约 1.9 秒前端   （约 6.6x）
//  本头只覆盖下列模块，不包含平台绑定、Drawing / Media 等可选模块。
//
//  内容
//  --------------------------------------------------------------------------
//  BigInt / BigFloat / Fourier / Matrix / Numerical / Statistics / 图算法 /
//  计算几何 / 多项式 / 时间序列等。约 38 个头。
//
//  自包含：本头先引入所需的最小基础头，可单独包含，不依赖 ASL/ASL.h。
// ============================================================================

#include "../String.h"
#include "../Core/Types.h"
#include "../Collections/List.h"

#include "BigFloat.h"
#include "BigInt.h"
#include "BigIntCore.h"
#include "BoundaryValue.h"
#include "Combinatorics.h"
#include "ComputationalGeometry.h"
#include "ConsistentHash.h"
#include "Distributions.h"
#include "Dual.h"
#include "Float.h"
#include "Fourier.h"
#include "GeoSpatial.h"
#include "GraphAdvanced.h"
#include "GraphAlgorithms.h"
#include "GraphShortestPaths.h"
#include "Int128.h"
#include "Integer.h"
#include "Interpolation.h"
#include "Interval.h"
#include "IntervalSet.h"
#include "MarkovChain.h"
#include "Matrix.h"
#include "MatrixDecomposition.h"
#include "MinHash.h"
#include "MonteCarlo.h"
#include "NumberTheory.h"
#include "IntegerExpansion.h"
#include "Numerical.h"
#include "Optimization.h"
#include "Polynomial.h"
#include "Rational.h"
#include "Sampling.h"
#include "ScalarTraits.h"
#include "Series.h"
#include "Sketches.h"
#include "SparseLinearSystems.h"
#include "SpecialFunctions.h"
#include "SpecialMatrices.h"
#include "StatisticalInference.h"
#include "Statistics.h"
#include "StreamingStatistics.h"
#include "SturmLiouville.h"
#include "DdSketch.h"
#include "TimeSeries.h"
#include "RationalApproximation.h"
#include "HiddenMarkovModel.h"
#include "DistributionFitting.h"
#include "HyperLogLogSketch.h"
#include "TDigest.h"
#include "ReservoirSampler.h"
#include "SimHash.h"
#include "CountMinSketch.h"
#include "BerlekampMassey.h"
#include "IntegerLattice.h"
#include "ModularArithmetic.h"
#include "CountSketch.h"
#include "ImpartialGames.h"
#include "MatrixProfile.h"

// ---- 合并自 Mathematics/ClampArrayFast.h（已移除 Fast 后缀）----
namespace ASL::Mathematics
{
    /// <summary>把数组元素夹紧到 [low, high]。</summary>
    /// <remarks>
    /// 单遍读写，改变与否用返回值报告，便于调用方决定是否重算依赖量
    /// （例如图像处理中判断是否需要重新归一化）。
    /// </remarks>
    class ClampArray final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ClampArray() = delete;
        /// <summary>就地夹紧 32 位整数数组。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType Clamp(Int32* data, SizeType count, Int32 low, Int32 high) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 value = data[i];
                if (value < low)
                {
                    data[i] = low;
                    ++changed;
                }
                else if (value > high)
                {
                    data[i] = high;
                    ++changed;
                }
            }
            return changed;
        }
        /// <summary>就地夹紧双精度数组。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType ClampDouble(double* data, SizeType count, double low, double high) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double value = data[i];
                if (value < low)
                {
                    data[i] = low;
                    ++changed;
                }
                else if (value > high)
                {
                    data[i] = high;
                    ++changed;
                }
            }
            return changed;
        }
        /// <summary>判断数组是否全部落在区间内。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>全部在区间内返回 true。</returns>
        [[nodiscard]] static bool InRange(const Int32* data, SizeType count, Int32 low,
                                          Int32 high) noexcept
        {
            if (data == nullptr) { return true; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] < low || data[i] > high) { return false; }
            }
            return true;
        }
    };
}

// ---- 合并自 Mathematics/DotProductFast.h（已移除 Fast 后缀）----
namespace ASL::Mathematics
{
    /// <summary>向量的点积与相关度量（4 路展开）。</summary>
    /// <remarks>
    /// 用 4 个独立累加器打断浮点加法的依赖链，剩下的尾部单独处理；
    /// 同时给出余弦相似度与 L2 距离，避免调用方重复扫描。
    /// </remarks>
    class DotProduct final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DotProduct() = delete;
        /// <summary>计算点积。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">维数。</param>
        /// <returns>点积。</returns>
        [[nodiscard]] static double Dot(const double* left, const double* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0.0; }
            double sum0 = 0.0;
            double sum1 = 0.0;
            double sum2 = 0.0;
            double sum3 = 0.0;
            SizeType i = 0;
            for (; i + 4 <= count; i += 4)
            {
                sum0 += left[i] * right[i];
                sum1 += left[i + 1] * right[i + 1];
                sum2 += left[i + 2] * right[i + 2];
                sum3 += left[i + 3] * right[i + 3];
            }
            for (; i < count; ++i) { sum0 += left[i] * right[i]; }
            return (sum0 + sum1) + (sum2 + sum3);
        }
        /// <summary>计算平方欧氏距离。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">维数。</param>
        /// <returns>平方距离。</returns>
        [[nodiscard]] static double SquaredDistance(const double* left, const double* right,
                                                    SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0.0; }
            double sum = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double delta = left[i] - right[i];
                sum += delta * delta;
            }
            return sum;
        }
        /// <summary>计算余弦相似度。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">维数。</param>
        /// <returns>相似度；任一向量为零向量返回 0。</returns>
        [[nodiscard]] static double Cosine(const double* left, const double* right,
                                           SizeType count) noexcept
        {
            const double dot = Dot(left, right, count);
            const double leftNorm = Dot(left, left, count);
            const double rightNorm = Dot(right, right, count);
            const double denominator = leftNorm * rightNorm;
            if (denominator <= 0.0) { return 0.0; }
            return dot / Sqrt(denominator);
        }
    private:
        /// <summary>牛顿迭代开方（避免依赖 cmath）。</summary>
        /// <param name="value">非负数。</param>
        /// <returns>平方根。</returns>
        [[nodiscard]] static double Sqrt(double value) noexcept
        {
            if (value <= 0.0) { return 0.0; }
            double guess = value > 1.0 ? value : 1.0;
            for (int i = 0; i < 40; ++i)
            {
                const double next = 0.5 * (guess + value / guess);
                if (next == guess) { break; }
                guess = next;
            }
            return guess;
        }
    };
}

// ---- 合并自 Mathematics/ExpApproxFast.h（已移除 Fast 后缀）----
namespace ASL::Mathematics
{
    /// <summary>以 e 为底的指数近似。</summary>
    /// <remarks>
    /// 把 x 拆成 k*ln2 + r（|r| ≤ ln2/2），2^k 用指数位直接构造，
    /// e^r 用 6 阶泰勒多项式，相对误差约 1e-8；适合批量衰减/权重计算。
    /// </remarks>
    class ExpApprox final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ExpApprox() = delete;
        /// <summary>自然常数 e。</summary>
        static constexpr double E = 2.71828182845904523536;
        /// <summary>e^x 近似。</summary>
        /// <param name="x">指数。</param>
        /// <returns>e^x；下溢返回 0，上溢返回极大值。</returns>
        [[nodiscard]] static double Exp(double x) noexcept
        {
            if (x > 709.0) { return 1.0e308; }
            if (x < -745.0) { return 0.0; }
            const double scaled = x * InvLn2;
            double k = scaled >= 0.0 ? static_cast<double>(static_cast<long long>(scaled))
                                     : static_cast<double>(static_cast<long long>(scaled) - 1);
            const double remainder = x - k * Ln2;
            double term = 1.0;
            double sum = 1.0;
            for (int n = 1; n <= 12; ++n)
            {
                term *= remainder / static_cast<double>(n);
                sum += term;
            }
            return ScaleByPowerOfTwo(sum, static_cast<int>(k));
        }
        /// <summary>e^(-x) 近似（用于衰减因子）。</summary>
        /// <param name="x">正数。</param>
        /// <returns>e^(-x)。</returns>
        [[nodiscard]] static double ExpNeg(double x) noexcept
        {
            return Exp(-x);
        }
        /// <summary>双曲正切近似。</summary>
        /// <param name="x">输入。</param>
        /// <returns>tanh(x)。</returns>
        [[nodiscard]] static double Tanh(double x) noexcept
        {
            if (x > 20.0) { return 1.0; }
            if (x < -20.0) { return -1.0; }
            const double positive = Exp(x);
            const double negative = 1.0 / positive;
            return (positive - negative) / (positive + negative);
        }
    private:
        /// <summary>ln2。</summary>
        static constexpr double Ln2 = 0.69314718055994530942;
        /// <summary>1/ln2。</summary>
        static constexpr double InvLn2 = 1.44269504088896340736;
        /// <summary>乘 2 的整数次幂。</summary>
        /// <param name="value">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <returns>value * 2^exponent。</returns>
        [[nodiscard]] static double ScaleByPowerOfTwo(double value, int exponent) noexcept
        {
            if (exponent > 1023) { return 1.0e308; }
            if (exponent < -1074) { return 0.0; }
            union
            {
                double asDouble;
                UInt64 asBits;
            } power;
            power.asBits = static_cast<UInt64>(exponent + 1023) << 52;
            return value * power.asDouble;
        }
    };
}

// ---- 合并自 Mathematics/MatrixRowMaxFast.h（已移除 Fast 后缀）----
namespace ASL::Mathematics
{
    /// <summary>行主序矩阵的行/列极值与索引。</summary>
    /// <remarks>
    /// 行方向连续访问，一次扫描同时记录最大值与首次出现位置；
    /// 列方向按跨行跳跃访问，适合需要列统计的小矩阵。
    /// </remarks>
    class MatrixRowMax final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixRowMax() = delete;
        /// <summary>计算每行最大值与列下标。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="rowMax">输出每行最大值，长度 rows。</param>
        /// <param name="rowIndex">输出每行最大值所在列，长度 rows。</param>
        /// <returns>写入的行数。</returns>
        static SizeType RowMax(const Int32* matrix, SizeType rows, SizeType cols, Int32* rowMax,
                               SizeType* rowIndex) noexcept
        {
            if (matrix == nullptr || rowMax == nullptr || cols == 0) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                const Int32* row = matrix + r * cols;
                Int32 best = row[0];
                SizeType bestIndex = 0;
                for (SizeType c = 1; c < cols; ++c)
                {
                    if (row[c] > best)
                    {
                        best = row[c];
                        bestIndex = c;
                    }
                }
                rowMax[r] = best;
                if (rowIndex != nullptr) { rowIndex[r] = bestIndex; }
            }
            return rows;
        }
        /// <summary>计算每列最大值。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="columnMax">输出每列最大值，长度 cols。</param>
        /// <returns>写入的列数。</returns>
        static SizeType ColumnMax(const Int32* matrix, SizeType rows, SizeType cols,
                                  Int32* columnMax) noexcept
        {
            if (matrix == nullptr || columnMax == nullptr || rows == 0) { return 0; }
            for (SizeType c = 0; c < cols; ++c) { columnMax[c] = matrix[c]; }
            for (SizeType r = 1; r < rows; ++r)
            {
                const Int32* row = matrix + r * cols;
                for (SizeType c = 0; c < cols; ++c)
                {
                    if (row[c] > columnMax[c]) { columnMax[c] = row[c]; }
                }
            }
            return cols;
        }
        /// <summary>全矩阵最大值。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>最大值；空矩阵返回 0。</returns>
        [[nodiscard]] static Int32 GlobalMax(const Int32* matrix, SizeType rows,
                                             SizeType cols) noexcept
        {
            if (matrix == nullptr || rows == 0 || cols == 0) { return 0; }
            Int32 best = matrix[0];
            const SizeType total = rows * cols;
            for (SizeType i = 1; i < total; ++i)
            {
                if (matrix[i] > best) { best = matrix[i]; }
            }
            return best;
        }
    };
}

// ---- 合并自 Mathematics/MatVecRowFast.h（已移除 Fast 后缀）----
namespace ASL::Mathematics
{
    /// <summary>行主序矩阵与向量相乘。</summary>
    /// <remarks>
    /// 外层遍历行、内层遍历列，连续访问矩阵内存；点积用 4 路累加，
    /// 避免每行一次的依赖链停顿，适合逐行扫描的稀疏/分块场景。
    /// </remarks>
    class MatVecRow final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatVecRow() = delete;
        /// <summary>计算 y = A * x。</summary>
        /// <param name="matrix">行主序矩阵，长度 rows*cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="vector">向量，长度 cols。</param>
        /// <param name="output">输出，长度 rows。</param>
        /// <returns>写入的行数。</returns>
        static SizeType Multiply(const double* matrix, SizeType rows, SizeType cols,
                                 const double* vector, double* output) noexcept
        {
            if (matrix == nullptr || vector == nullptr || output == nullptr) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                const double* row = matrix + r * cols;
                double sum0 = 0.0;
                double sum1 = 0.0;
                SizeType c = 0;
                for (; c + 2 <= cols; c += 2)
                {
                    sum0 += row[c] * vector[c];
                    sum1 += row[c + 1] * vector[c + 1];
                }
                for (; c < cols; ++c) { sum0 += row[c] * vector[c]; }
                output[r] = sum0 + sum1;
            }
            return rows;
        }
        /// <summary>计算行和。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="output">输出行和，长度 rows。</param>
        /// <returns>写入的行数。</returns>
        static SizeType RowSums(const double* matrix, SizeType rows, SizeType cols,
                                double* output) noexcept
        {
            if (matrix == nullptr || output == nullptr) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                const double* row = matrix + r * cols;
                double sum = 0.0;
                for (SizeType c = 0; c < cols; ++c) { sum += row[c]; }
                output[r] = sum;
            }
            return rows;
        }
        /// <summary>计算矩阵-向量乘并带回代：y = A*x + beta*y。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="vector">输入向量。</param>
        /// <param name="beta">现有 y 的系数。</param>
        /// <param name="output">输入输出向量，长度 rows。</param>
        /// <returns>写入的行数。</returns>
        static SizeType MultiplyAdd(const double* matrix, SizeType rows, SizeType cols,
                                    const double* vector, double beta, double* output) noexcept
        {
            if (matrix == nullptr || vector == nullptr || output == nullptr) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                const double* row = matrix + r * cols;
                double sum = 0.0;
                for (SizeType c = 0; c < cols; ++c) { sum += row[c] * vector[c]; }
                output[r] = sum + beta * output[r];
            }
            return rows;
        }
    };
}

// ---- 合并自 Mathematics/NormalizeVectorFast.h（已移除 Fast 后缀）----
namespace ASL::Mathematics
{
    /// <summary>向量归一化与缩放。</summary>
    /// <remarks>
    /// 先求平方和再开方（牛顿迭代，不依赖 cmath）；零向量直接返回 false，
    /// 避免产生 NaN 传播到后续几何计算。
    /// </remarks>
    class NormalizeVector final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NormalizeVector() = delete;
        /// <summary>求向量长度。</summary>
        /// <param name="values">分量数组。</param>
        /// <param name="count">维数。</param>
        /// <returns>欧氏长度。</returns>
        [[nodiscard]] static double Length(const double* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0; }
            double sum = 0.0;
            for (SizeType i = 0; i < count; ++i) { sum += values[i] * values[i]; }
            return Sqrt(sum);
        }
        /// <summary>就地归一化。</summary>
        /// <param name="values">分量数组（就地修改）。</param>
        /// <param name="count">维数。</param>
        /// <returns>归一化成功返回 true；零向量返回 false 且不修改。</returns>
        static bool Normalize(double* values, SizeType count) noexcept
        {
            const double length = Length(values, count);
            if (!(length > 0.0)) { return false; }
            const double inverse = 1.0 / length;
            for (SizeType i = 0; i < count; ++i) { values[i] *= inverse; }
            return true;
        }
        /// <summary>按比例缩放。</summary>
        /// <param name="values">分量数组。</param>
        /// <param name="count">维数。</param>
        /// <param name="factor">缩放因子。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType Scale(double* values, SizeType count, double factor) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { values[i] *= factor; }
            return count;
        }
        /// <summary>两点间单位方向向量。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="count">维数。</param>
        /// <param name="output">输出单位向量。</param>
        /// <returns>两点重合返回 false（输出置零）。</returns>
        static bool Direction(const double* from, const double* to, SizeType count,
                              double* output) noexcept
        {
            if (from == nullptr || to == nullptr || output == nullptr) { return false; }
            for (SizeType i = 0; i < count; ++i) { output[i] = to[i] - from[i]; }
            if (!Normalize(output, count))
            {
                for (SizeType i = 0; i < count; ++i) { output[i] = 0.0; }
                return false;
            }
            return true;
        }
    private:
        /// <summary>牛顿迭代开方。</summary>
        /// <param name="value">非负数。</param>
        /// <returns>平方根。</returns>
        [[nodiscard]] static double Sqrt(double value) noexcept
        {
            if (value <= 0.0) { return 0.0; }
            double guess = value > 1.0 ? value : 1.0;
            for (int i = 0; i < 40; ++i)
            {
                const double next = 0.5 * (guess + value / guess);
                if (next == guess) { break; }
                guess = next;
            }
            return guess;
        }
    };
}

// ---- 合并自 Mathematics/PolyEvalFast.h（已移除 Fast 后缀）----
namespace ASL::Mathematics
{
    /// <summary>多项式求值与导数（Horner 法）。</summary>
    /// <remarks>
    /// 系数按升幂给出（coeffs[0] 为常数项）；Horner 法只需 n 次乘加，
    /// 且每一步的中间值都可复用求出导数（同步 Horner）。
    /// </remarks>
    class PolyEval final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PolyEval() = delete;
        /// <summary>求多项式在 x 处的值。</summary>
        /// <param name="coefficients">系数（升幂）。</param>
        /// <param name="count">系数个数（次数 = count-1）。</param>
        /// <param name="x">自变量。</param>
        /// <returns>函数值；空系数返回 0。</returns>
        [[nodiscard]] static double Evaluate(const double* coefficients, SizeType count,
                                             double x) noexcept
        {
            if (coefficients == nullptr || count == 0) { return 0.0; }
            double result = coefficients[count - 1];
            for (SizeType i = count - 1; i > 0; --i)
            {
                result = result * x + coefficients[i - 1];
            }
            return result;
        }
        /// <summary>同时求值与导数。</summary>
        /// <param name="coefficients">系数（升幂）。</param>
        /// <param name="count">系数个数。</param>
        /// <param name="x">自变量。</param>
        /// <param name="derivative">输出导数值。</param>
        /// <returns>函数值。</returns>
        static double EvaluateWithDerivative(const double* coefficients, SizeType count, double x,
                                             double& derivative) noexcept
        {
            derivative = 0.0;
            if (coefficients == nullptr || count == 0) { return 0.0; }
            double result = coefficients[count - 1];
            for (SizeType i = count - 1; i > 0; --i)
            {
                derivative = derivative * x + result;
                result = result * x + coefficients[i - 1];
            }
            return result;
        }
        /// <summary>整数系数多项式求值（Int64 溢出按回绕处理）。</summary>
        /// <param name="coefficients">系数（升幂）。</param>
        /// <param name="count">系数个数。</param>
        /// <param name="x">自变量。</param>
        /// <returns>函数值。</returns>
        [[nodiscard]] static Int64 EvaluateInteger(const Int64* coefficients, SizeType count,
                                                   Int64 x) noexcept
        {
            if (coefficients == nullptr || count == 0) { return 0; }
            Int64 result = coefficients[count - 1];
            for (SizeType i = count - 1; i > 0; --i)
            {
                result = result * x + coefficients[i - 1];
            }
            return result;
        }
        /// <summary>求多项式的次数（末尾非零系数的最高次）。</summary>
        /// <param name="coefficients">系数（升幂）。</param>
        /// <param name="count">系数个数。</param>
        /// <returns>次数；全零返回 0。</returns>
        [[nodiscard]] static SizeType Degree(const double* coefficients, SizeType count) noexcept
        {
            if (coefficients == nullptr) { return 0; }
            SizeType degree = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (coefficients[i] != 0.0) { degree = i; }
            }
            return degree;
        }
    };
}

// ---- 合并自 Mathematics/SqrtApproxFast.h（已移除 Fast 后缀）----
namespace ASL::Mathematics
{
    /// <summary>浮点平方根近似（位技巧初值 + 牛顿迭代）。</summary>
    /// <remarks>
    /// 用 0x5FE6EB50C7B537A9 这类魔数给出倒数平方根的初值，
    /// 两次牛顿迭代即可到近 1e-6 相对误差；适合图形/物理的快速路径。
    /// </remarks>
    class SqrtApprox final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SqrtApprox() = delete;
        /// <summary>快速倒数平方根。</summary>
        /// <param name="value">正数。</param>
        /// <param name="iterations">牛顿迭代次数（建议 1-3）。</param>
        /// <returns>1/sqrt(value)；非正数返回 0。</returns>
        [[nodiscard]] static double InverseSqrt(double value, int iterations = 2) noexcept
        {
            if (!(value > 0.0)) { return 0.0; }
            union
            {
                double asDouble;
                UInt64 asBits;
            } magic;
            magic.asDouble = value;
            magic.asBits = 0x5FE6EB50C7B537A9ull - (magic.asBits >> 1);
            double guess = magic.asDouble;
            if (iterations < 0) { iterations = 0; }
            for (int i = 0; i < iterations; ++i)
            {
                guess = guess * (1.5 - 0.5 * value * guess * guess);
            }
            return guess;
        }
        /// <summary>快速平方根。</summary>
        /// <param name="value">非负数。</param>
        /// <param name="iterations">牛顿迭代次数。</param>
        /// <returns>sqrt(value)；负数返回 0。</returns>
        [[nodiscard]] static double Sqrt(double value, int iterations = 2) noexcept
        {
            if (!(value > 0.0)) { return 0.0; }
            return value * InverseSqrt(value, iterations);
        }
        /// <summary>向量长度（3 维）。</summary>
        /// <param name="x">x 分量。</param>
        /// <param name="y">y 分量。</param>
        /// <param name="z">z 分量。</param>
        /// <returns>向量长度。</returns>
        [[nodiscard]] static double Length3(double x, double y, double z) noexcept
        {
            return Sqrt(x * x + y * y + z * z);
        }
        /// <summary>两点距离（2 维）。</summary>
        /// <param name="x0">起点 x。</param>
        /// <param name="y0">起点 y。</param>
        /// <param name="x1">终点 x。</param>
        /// <param name="y1">终点 y。</param>
        /// <returns>欧氏距离。</returns>
        [[nodiscard]] static double Distance2(double x0, double y0, double x1, double y1) noexcept
        {
            const double dx = x1 - x0;
            const double dy = y1 - y0;
            return Sqrt(dx * dx + dy * dy);
        }
    };
}
