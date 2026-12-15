#pragma once

// ============================================================================
//  ASL/Numerics/NumericalMethods.h
//  数值基础方法：Polynomial / RootFinding / FeatureScaler
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  多项式求值、求根、特征缩放都处理「一段数值数组 → 另一段数值数组」，共享误差容差与边界钳制约定。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>
#include <emmintrin.h>

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define ASL_POLYNOMIAL_SSE2 1
#else
#define ASL_POLYNOMIAL_SSE2 0
#endif

namespace ASL::Numerics
{
    // ========================================================================
    //  //  ASL/Numerics/Polynomial.h
    //  //  多项式求值：Horner / Estrin / 4 点 SSE2 / 导数 / 积分 / Chebyshev
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  曲线拟合、滤波器系数、颜色校正、物理近似都会落成“在一大批点上求多项式”。
    //  //  系数按**低次到高次**存放（coeff[0] + coeff[1] x + ...），一次求值就是一条
    //  //  串行依赖链；Horner 每步一次乘加，Estrin 把相邻项两两合并，SSE2 版本则
    //  //  同时推进 4 个点，把依赖链隐藏到吞吐量里。
    //  //
    //  //  语义
    //  //  --------------------------------------------------------------------------
    //  //  * EvaluateHorner / EvaluateEstrin / Evaluate4Simd 结果一致（浮点结合顺序
    //  //    不同，允许极小误差）；
    //  //  * Evaluate4Simd 一次处理 4 个 x，SSE2 不可用时自动退回逐点 Horner；
    //  //  * Derivative 输出 count-1 项（常数项导数为 0），返回输出项数；
    //  //  * Integral 输出 count+1 项且常数项为 0，返回输出项数；
    //  //  * EvaluateChebyshev 用 Clenshaw 递推计算 sum c_k T_k(x)。
    // ========================================================================


    /// <summary>多项式内核。</summary>
    class Polynomial final
    {
    public:
        /// <summary>构造 <c>Polynomial</c>：按参数初始化实例。</summary>
        Polynomial() = delete;

        /// <summary>Horner 求值（低次到高次系数）。</summary>
        [[nodiscard]] static Float64 EvaluateHorner(const Float64* coefficients, SizeType count,
                                                    Float64 x) noexcept
        {
            if (coefficients == nullptr || count == 0)
            {
                return 0.0;
            }
            Float64 result = coefficients[count - 1];
            for (SizeType i = count - 1; i > 0; --i)
            {
                result = result * x + coefficients[i - 1];
            }
            return result;
        }

        /// <summary>Estrin 求值（两两合并，缩短依赖链）。</summary>
        [[nodiscard]] static Float64 EvaluateEstrin(const Float64* coefficients, SizeType count,
                                                    Float64 x) noexcept
        {
            if (coefficients == nullptr || count == 0)
            {
                return 0.0;
            }
            if (count <= 4)
            {
                return EvaluateHorner(coefficients, count, x);
            }
            const Float64 xx = x * x;
            SizeType i = 0;
            Float64 block = coefficients[i] + coefficients[i + 1] * x;
            i += 2;
            Float64 scale = xx;
            while (i + 1 < count)
            {
                block += (coefficients[i] + coefficients[i + 1] * x) * scale;
                scale *= xx;
                i += 2;
            }
            if (i < count)
            {
                block += coefficients[i] * scale;
            }
            return block;
        }

        /// <summary>一次对 4 个点求值（SSE2，两对双精度并行）。</summary>
        static void Evaluate4Simd(const Float64* coefficients, SizeType count,
                                  const Float64 x[4], Float64 output[4]) noexcept
        {
            if (coefficients == nullptr || count == 0 || x == nullptr || output == nullptr)
            {
                return;
            }
#if ASL_POLYNOMIAL_SSE2
            __m128d x0 = _mm_loadu_pd(x);
            __m128d x1 = _mm_loadu_pd(x + 2);
            __m128d a0 = _mm_set1_pd(coefficients[count - 1]);
            __m128d a1 = a0;
            for (SizeType i = count - 1; i > 0; --i)
            {
                const __m128d coefficient = _mm_set1_pd(coefficients[i - 1]);
                a0 = _mm_add_pd(_mm_mul_pd(a0, x0), coefficient);
                a1 = _mm_add_pd(_mm_mul_pd(a1, x1), coefficient);
            }
            _mm_storeu_pd(output, a0);
            _mm_storeu_pd(output + 2, a1);
#else
            for (int lane = 0; lane < 4; ++lane)
            {
                output[lane] = EvaluateHorner(coefficients, count, x[lane]);
            }
#endif
        }

        /// <summary>是否启用 SSE2 四点求值。</summary>
        [[nodiscard]] static bool SimdAvailable() noexcept
        {
#if ASL_POLYNOMIAL_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>导数（低次到高次），返回输出项数。</summary>
        [[nodiscard]] static SizeType Derivative(const Float64* coefficients, SizeType count,
                                                 Float64* output) noexcept
        {
            if (coefficients == nullptr || output == nullptr || count < 2)
            {
                return 0;
            }
            for (SizeType i = 1; i < count; ++i)
            {
                output[i - 1] = coefficients[i] * static_cast<Float64>(i);
            }
            return count - 1;
        }

        /// <summary>不定积分（常数项为 0），返回输出项数。</summary>
        [[nodiscard]] static SizeType Integral(const Float64* coefficients, SizeType count,
                                               Float64* output) noexcept
        {
            if (coefficients == nullptr || output == nullptr || count == 0)
            {
                return 0;
            }
            output[0] = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                output[i + 1] = coefficients[i] / static_cast<Float64>(i + 1);
            }
            return count + 1;
        }

        /// <summary>Chebyshev 级数求值（Clenshaw）。</summary>
        [[nodiscard]] static Float64 EvaluateChebyshev(const Float64* coefficients,
                                                       SizeType count, Float64 x) noexcept
        {
            if (coefficients == nullptr || count == 0)
            {
                return 0.0;
            }
            Float64 b1 = 0.0;
            Float64 b2 = 0.0;
            const Float64 twice = 2.0 * x;
            for (SizeType i = count; i > 1; --i)
            {
                const Float64 current = twice * b1 - b2 + coefficients[i - 1];
                b2 = b1;
                b1 = current;
            }
            return x * b1 - b2 + coefficients[0];
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/RootFinding.h
    //  //  单变量求根：二分 / 割线 / 牛顿（模板回调，零分配）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  反函数求解、隐含方程、阈值标定都要找 f(x)=0 的根。三种方法的适用条件不同：
    //  //  二分要求端点异号但最稳；割线不需要导数；牛顿收敛快但要导数且初值要近。
    //  //  本模块把三者的停止条件统一为「函数值小于容差或区间/步长小于容差」，
    //  //  并用同一组函数与独立 oracle 对拍。
    //  //
    //  //  规则
    //  //  * Bisection：端点同号直接失败；每轮取中点，保留异号半区；
    //  //  * Secant：x[n+1] = x[n] − f(x[n])(x[n]−x[n−1])/(f(x[n])−f(x[n−1]))；
    //  //  * Newton：x[n+1] = x[n] − f(x[n])/f'(x[n])。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  tolerance <= 0 按 1e-10；maxIterations 为 0 时直接失败。
    // ========================================================================


    /// <summary>求根方法。</summary>
    enum class RootMethod : UInt8
    {
        /// <summary>二分法。</summary>
        Bisection = 0,
        /// <summary>割线法。</summary>
        Secant = 1,
        /// <summary>牛顿法。</summary>
        Newton = 2
    };

    /// <summary>求根结果。</summary>
    struct RootResult final
    {
        /// <summary>根的近似值。</summary>
        Float64 Value = 0.0;
        /// <summary>实际迭代次数。</summary>
        SizeType Iterations = 0;
    };

    /// <summary>求根内核。</summary>
    class RootFinding final
    {
    public:
        /// <summary>构造 <c>RootFinding</c>：按参数初始化实例。</summary>
        RootFinding() = delete;

        /// <summary>二分法。</summary>
        template <typename Function>
        [[nodiscard]] static bool Bisection(Function&& function, Float64 low,
                                             Float64 high, Float64 tolerance,
                                             SizeType maximumIterations,
                                             RootResult& result) noexcept
        {
            if (maximumIterations == 0) { return false; }
            const Float64 toleranceValue = (tolerance > 0.0) ? tolerance : 1e-10;
            Float64 fLow = function(low);
            Float64 fHigh = function(high);
            if (fLow * fHigh > 0.0) { return false; }
            for (SizeType iteration = 0; iteration < maximumIterations; ++iteration)
            {
                const Float64 middle = 0.5 * (low + high);
                const Float64 value = function(middle);
                if (std::fabs(value) < toleranceValue
                    || 0.5 * (high - low) < toleranceValue)
                {
                    result = RootResult{middle, iteration + 1};
                    return true;
                }
                if (fLow * value <= 0.0)
                {
                    high = middle;
                    fHigh = value;
                }
                else
                {
                    low = middle;
                    fLow = value;
                }
            }
            result = RootResult{0.5 * (low + high), maximumIterations};
            return true;
        }

        /// <summary>割线法。</summary>
        template <typename Function>
        [[nodiscard]] static bool Secant(Function&& function, Float64 first,
                                          Float64 second, Float64 tolerance,
                                          SizeType maximumIterations,
                                          RootResult& result) noexcept
        {
            if (maximumIterations == 0) { return false; }
            const Float64 toleranceValue = (tolerance > 0.0) ? tolerance : 1e-10;
            Float64 x0 = first;
            Float64 x1 = second;
            Float64 f0 = function(x0);
            Float64 f1 = function(x1);
            for (SizeType iteration = 0; iteration < maximumIterations; ++iteration)
            {
                const Float64 denominator = f1 - f0;
                if (std::fabs(denominator) < 1e-18)
                {
                    result = RootResult{x1, iteration};
                    return true;
                }
                const Float64 next = x1 - f1 * (x1 - x0) / denominator;
                if (std::fabs(next - x1) < toleranceValue
                    || std::fabs(function(next)) < toleranceValue)
                {
                    result = RootResult{next, iteration + 1};
                    return true;
                }
                x0 = x1;
                f0 = f1;
                x1 = next;
                f1 = function(x1);
            }
            result = RootResult{x1, maximumIterations};
            return true;
        }

        /// <summary>牛顿法。</summary>
        template <typename Function, typename Derivative>
        [[nodiscard]] static bool Newton(Function&& function,
                                          Derivative&& derivative, Float64 initial,
                                          Float64 tolerance,
                                          SizeType maximumIterations,
                                          RootResult& result) noexcept
        {
            if (maximumIterations == 0) { return false; }
            const Float64 toleranceValue = (tolerance > 0.0) ? tolerance : 1e-10;
            Float64 value = initial;
            for (SizeType iteration = 0; iteration < maximumIterations; ++iteration)
            {
                const Float64 slope = derivative(value);
                if (std::fabs(slope) < 1e-15)
                {
                    result = RootResult{value, iteration};
                    return true;
                }
                const Float64 next = value - function(value) / slope;
                if (std::fabs(next - value) < toleranceValue
                    || std::fabs(function(next)) < toleranceValue)
                {
                    result = RootResult{next, iteration + 1};
                    return true;
                }
                value = next;
            }
            result = RootResult{value, maximumIterations};
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/FeatureScaler.h
    //  //  特征缩放：按维标准化（z-score）与最小-最大归一化
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  分类器/回归器几乎都要求各维同量纲。标准化用均值与总体标准差，最小-最大
    //  //  用极差；两者都要"先在训练集上 Fit，再对训练/推理数据 Transform"，并且
    //  //  要能 InverseTransform 回去看真实量纲。手写时最容易错的是按行而不是按维
    //  //  统计，以及全零方差/零极差时除零。
    //  //
    //  //  规则
    //  //  * 数据按行主序（rows × dims），每一维独立统计；
    //  //  * 标准化：(x−mean)/std，std 为总体标准差；std 为 0 时输出 0；
    //  //  * 最小-最大：(x−min)/(max−min)；极差为 0 时输出 0；
    //  //  * InverseTransform 用同样的统计量反算，便于核对。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  dims 上限 16；rows 或 dims 为 0、指针为空时不写输出，Fit 返回 false。
    // ========================================================================


    /// <summary>缩放方式。</summary>
    enum class ScalingMode : UInt8
    {
        /// <summary>z-score 标准化。</summary>
        Standard = 0,
        /// <summary>最小-最大归一化。</summary>
        MinMax = 1
    };

    /// <summary>特征缩放器（按维统计）。</summary>
    class FeatureScaler final
    {
    public:
        /// <summary>最多维度。</summary>
        static constexpr SizeType MaximumDims = 16;

    private:
        /// <summary>每维中心（均值或最小值）。</summary>
        Float64 center_[MaximumDims]{};
        /// <summary>每维尺度（标准差或极差）。</summary>
        Float64 scale_[MaximumDims]{};
        /// <summary>维度数。</summary>
        SizeType dims_ = 0;
        /// <summary>缩放方式。</summary>
        ScalingMode mode_ = ScalingMode::Standard;

    public:
        /// <summary>构造 <c>FeatureScaler</c>：按参数初始化实例。</summary>
        FeatureScaler() = default;

        /// <summary>在数据上拟合统计量。</summary>
        [[nodiscard]] bool Fit(ScalingMode mode, const Float32* data, SizeType rows,
                                SizeType dims) noexcept
        {
            if (data == nullptr || rows == 0 || dims == 0 || dims > MaximumDims)
            {
                return false;
            }
            mode_ = mode;
            dims_ = dims;
            for (SizeType column = 0; column < dims; ++column)
            {
                if (mode == ScalingMode::Standard)
                {
                    Float64 total = 0.0;
                    for (SizeType row = 0; row < rows; ++row)
                    {
                        total += static_cast<Float64>(data[row * dims + column]);
                    }
                    const Float64 mean = total / static_cast<Float64>(rows);
                    Float64 variance = 0.0;
                    for (SizeType row = 0; row < rows; ++row)
                    {
                        const Float64 delta =
                            static_cast<Float64>(data[row * dims + column]) - mean;
                        variance += delta * delta;
                    }
                    center_[column] = mean;
                    scale_[column] = std::sqrt(variance / static_cast<Float64>(rows));
                }
                else
                {
                    Float64 low = data[column];
                    Float64 high = data[column];
                    for (SizeType row = 1; row < rows; ++row)
                    {
                        const Float64 value = data[row * dims + column];
                        if (value < low) { low = value; }
                        if (value > high) { high = value; }
                    }
                    center_[column] = low;
                    scale_[column] = high - low;
                }
            }
            return true;
        }

        /// <summary>变换（行主序）。</summary>
        void Transform(const Float32* input, SizeType rows, Float32* output) const noexcept
        {
            if (input == nullptr || output == nullptr || dims_ == 0) { return; }
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < dims_; ++column)
                {
                    const Float64 value = static_cast<Float64>(input[row * dims_ + column]);
                    const SizeType index = row * dims_ + column;
                    output[index] = (scale_[column] > 0.0)
                        ? static_cast<Float32>((value - center_[column]) / scale_[column])
                        : 0.0f;
                }
            }
        }

        /// <summary>逆变换。</summary>
        void InverseTransform(const Float32* input, SizeType rows,
                               Float32* output) const noexcept
        {
            if (input == nullptr || output == nullptr || dims_ == 0) { return; }
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < dims_; ++column)
                {
                    const SizeType index = row * dims_ + column;
                    output[index] = static_cast<Float32>(
                        static_cast<Float64>(input[index]) * scale_[column]
                        + center_[column]);
                }
            }
        }

        /// <summary>维度数。</summary>
        [[nodiscard]] SizeType Dims() const noexcept { return dims_; }
        /// <summary>缩放方式。</summary>
        [[nodiscard]] ScalingMode Mode() const noexcept { return mode_; }
        /// <summary>第 index 维中心。</summary>
        [[nodiscard]] Float64 Center(SizeType index) const noexcept
        {
            return (index < dims_) ? center_[index] : 0.0;
        }
        /// <summary>第 index 维尺度。</summary>
        [[nodiscard]] Float64 Scale(SizeType index) const noexcept
        {
            return (index < dims_) ? scale_[index] : 0.0;
        }
    };

}  // namespace ASL::Numerics
