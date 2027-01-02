#pragma once

// ============================================================================
//  ASL/Mathematics/Optimization.h
//  无约束数值优化（一维搜索 / 梯度下降 / Nelder-Mead 单纯形）
//
//  内容
//  --------------------------------------------------------------------------
//    MinimizationResult        —— 一维极小值与迭代诊断
//    VectorMinimizationResult  —— 多维极小点与迭代诊断
//    Optimization             —— GoldenSectionMinimum（黄金分割，单峰函数）、
//                                GradientDescent（固定学习率批量梯度）、
//                                NelderMead（无导数单纯形，反射/扩张/收缩/缩边）
//
//  约定
//  --------------------------------------------------------------------------
//    * 目标函数 / 梯度都接收 const Collections::List&lt;T&gt;&amp;，
//      返回 T / List&lt;T&gt;，不要求继承任何基类；
//    * 「收敛」只表示达到容差或迭代上限，不保证全局最优：
//      黄金分割要求区间内单峰，梯度下降可能落入局部极小，Nelder-Mead
//      是启发式方法；结果里带 Iterations / Converged 便于调用方判断；
//    * 全部确定性，无随机数，同输入同输出。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "ScalarTraits.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>一维极小化结果。</summary>
    template <typename T = Float64>
    struct MinimizationResult
    {
        /// <summary>极小点。</summary>
        T Position = ScalarTraits<T>::Zero();
        /// <summary>极小值。</summary>
        T Value = ScalarTraits<T>::Zero();
        /// <summary>实际迭代次数。</summary>
        SizeType Iterations = 0;
        /// <summary>是否按区间容差收敛。</summary>
        bool Converged = false;
    };

    /// <summary>多维极小化结果。</summary>
    template <typename T = Float64>
    struct VectorMinimizationResult
    {
        /// <summary>极小点。</summary>
        Collections::List<T> Point;
        /// <summary>极小值。</summary>
        T Value = ScalarTraits<T>::Zero();
        /// <summary>实际迭代次数。</summary>
        SizeType Iterations = 0;
        /// <summary>是否按收敛判据停止。</summary>
        bool Converged = false;
    };

    namespace OptimizationDetail
    {
        /// <summary>把 std::vector 转成 List 作为函数对象入参。</summary>
        /// <param name="values">输入向量。</param>
        /// <returns>List 副本。</returns>
        template <typename T>
        [[nodiscard]] inline Collections::List<T> MakeList(
            const std::vector<T>& values)
        {
            Collections::List<T> result;
            for (T value : values) { result.Add(value); }
            return result;
        }
    }

    /// <summary>数值优化静态门面。</summary>
    template <typename T = Float64>
    class Optimization final
    {
    public:
        template <typename Function>
        /// <summary>黄金分割法求单峰函数在区间内的极小值。</summary>
        /// <typeparam name="Function">目标函数类型。</typeparam>
        /// <param name="objective">目标函数。</param>
        /// <param name="left">区间左端。</param>
        /// <param name="right">区间右端。</param>
        /// <param name="tolerance">区间长度容差。</param>
        /// <param name="maxIterations">最大迭代次数。</param>
        /// <returns>极小化结果。</returns>
        [[nodiscard]] static MinimizationResult<T> GoldenSectionMinimum(
            Function objective, T left, T right,
            T tolerance = ScalarTraits<T>::FromDouble(1e-8), SizeType maxIterations = 200)
        {
            if (!(left < right) || !(tolerance > ScalarTraits<T>::Zero()) || maxIterations == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("left/right/tolerance");
            }
            const T ratio = ScalarTraits<T>::FromDouble(0.6180339887498949);   // (√5 − 1) / 2
            T a = left;
            T b = right;
            T c = b - ratio * (b - a);
            T d = a + ratio * (b - a);
            T fc = objective(c);
            T fd = objective(d);
            SizeType iterations = 0;
            while (b - a > tolerance && iterations < maxIterations)
            {
                ++iterations;
                if (fc < fd)
                {
                    b = d;
                    d = c;
                    fd = fc;
                    c = b - ratio * (b - a);
                    fc = objective(c);
                }
                else
                {
                    a = c;
                    c = d;
                    fc = fd;
                    d = a + ratio * (b - a);
                    fd = objective(d);
                }
            }
            MinimizationResult<T> result;
            result.Position = (a + b) * ScalarTraits<T>::FromDouble(0.5);
            result.Value = objective(result.Position);
            result.Iterations = iterations;
            result.Converged = b - a <= tolerance;
            return result;
        }

        template <typename Function, typename Gradient>
        /// <summary>固定学习率的批量梯度下降。</summary>
        /// <typeparam name="Function">目标函数类型。</typeparam>
        /// <typeparam name="Gradient">梯度函数类型。</typeparam>
        /// <param name="objective">目标函数。</param>
        /// <param name="gradient">梯度函数。</param>
        /// <param name="initial">初始点。</param>
        /// <param name="learningRate">学习率。</param>
        /// <param name="maxIterations">最大迭代次数。</param>
        /// <param name="tolerance">梯度范数容差。</param>
        /// <returns>极小化结果。</returns>
        [[nodiscard]] static VectorMinimizationResult<T> GradientDescent(
            Function objective, Gradient gradient,
            const Collections::List<T>& initial,
            T learningRate = ScalarTraits<T>::FromDouble(0.01), SizeType maxIterations = 1000,
            T tolerance = ScalarTraits<T>::FromDouble(1e-10))
        {
            if (initial.IsEmpty() || !(learningRate > ScalarTraits<T>::Zero()) || maxIterations == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("initial/learningRate");
            }
            const SizeType dimension = initial.Count();
            std::vector<T> point(dimension);
            for (SizeType i = 0; i < dimension; ++i) { point[i] = initial[i]; }
            SizeType iterations = 0;
            bool converged = false;
            for (SizeType epoch = 0; epoch < maxIterations; ++epoch)
            {
                iterations = epoch + 1;
                const Collections::List<T> current = OptimizationDetail::MakeList(point);
                const Collections::List<T> direction = gradient(current);
                if (direction.Count() != dimension)
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation("gradient dimension mismatch");
                }
                T squareNorm = ScalarTraits<T>::Zero();
                for (SizeType i = 0; i < dimension; ++i)
                {
                    squareNorm += direction[i] * direction[i];
                }
                if (ScalarTraits<T>::Sqrt(squareNorm) < tolerance) { converged = true; break; }
                for (SizeType i = 0; i < dimension; ++i)
                {
                    point[i] -= learningRate * direction[i];
                }
            }
            VectorMinimizationResult<T> result;
            for (SizeType i = 0; i < dimension; ++i) { result.Point.Add(point[i]); }
            result.Value = objective(result.Point);
            result.Iterations = iterations;
            result.Converged = converged;
            return result;
        }

        template <typename Function>
        /// <summary>Nelder-Mead 单纯形法（无导数多维极小化）。</summary>
        /// <typeparam name="Function">目标函数类型。</typeparam>
        /// <param name="objective">目标函数。</param>
        /// <param name="initial">初始点。</param>
        /// <param name="step">初始单纯形边长。</param>
        /// <param name="tolerance">单纯形直径容差。</param>
        /// <param name="maxIterations">最大迭代次数。</param>
        /// <returns>极小化结果。</returns>
        [[nodiscard]] static VectorMinimizationResult<T> NelderMead(
            Function objective, const Collections::List<T>& initial,
            T step = ScalarTraits<T>::One(), T tolerance = ScalarTraits<T>::FromDouble(1e-10),
            SizeType maxIterations = 2000)
        {
            if (initial.IsEmpty() || !(step > ScalarTraits<T>::Zero()) || maxIterations == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("initial/step");
            }
            const SizeType n = initial.Count();
            using Vertex = std::vector<T>;
            std::vector<Vertex> simplex(n + 1, Vertex(n, ScalarTraits<T>::Zero()));
            for (SizeType i = 0; i < n; ++i) { simplex[0][i] = initial[i]; }
            for (SizeType i = 1; i <= n; ++i)
            {
                simplex[i] = simplex[0];
                simplex[i][i - 1] += step;
            }
            std::vector<T> values(n + 1, ScalarTraits<T>::Zero());
            for (SizeType i = 0; i <= n; ++i)
            {
                values[i] = objective(OptimizationDetail::MakeList(simplex[i]));
            }
            constexpr T reflect = ScalarTraits<T>::One();
            const T expand = ScalarTraits<T>::FromDouble(2.0);
            const T contract = ScalarTraits<T>::FromDouble(0.5);
            const T shrink = ScalarTraits<T>::FromDouble(0.5);
            SizeType iterations = 0;
            bool converged = false;
            for (SizeType epoch = 0; epoch < maxIterations; ++epoch)
            {
                iterations = epoch + 1;
                // 按目标值升序排列顶点（n 很小，插入排序足够）
                for (SizeType i = 1; i <= n; ++i)
                {
                    for (SizeType j = i; j > 0 && values[j] < values[j - 1]; --j)
                    {
                        std::swap(values[j], values[j - 1]);
                        std::swap(simplex[j], simplex[j - 1]);
                    }
                }
                T diameter = ScalarTraits<T>::Zero();
                for (SizeType i = 1; i <= n; ++i)
                {
                    T distance = ScalarTraits<T>::Zero();
                    for (SizeType c = 0; c < n; ++c)
                    {
                        const T delta = simplex[i][c] - simplex[0][c];
                        distance += delta * delta;
                    }
                    diameter = std::max(diameter, ScalarTraits<T>::Sqrt(distance));
                }
                if (diameter < tolerance) { converged = true; break; }

                Vertex centroid(n, ScalarTraits<T>::Zero());
                for (SizeType i = 0; i < n; ++i)
                {
                    for (SizeType c = 0; c < n; ++c)
                    {
                        centroid[c] += simplex[i][c] / ScalarTraits<T>::FromSize(n);
                    }
                }
                Vertex reflected(n, ScalarTraits<T>::Zero());
                for (SizeType c = 0; c < n; ++c)
                {
                    reflected[c] = centroid[c] + reflect * (centroid[c] - simplex[n][c]);
                }
                const T reflectedValue = objective(
                    OptimizationDetail::MakeList(reflected));
                if (reflectedValue < values[0])
                {
                    Vertex expanded(n, ScalarTraits<T>::Zero());
                    for (SizeType c = 0; c < n; ++c)
                    {
                        expanded[c] = centroid[c] + expand * (reflected[c] - centroid[c]);
                    }
                    const T expandedValue = objective(
                        OptimizationDetail::MakeList(expanded));
                    if (expandedValue < reflectedValue)
                    {
                        simplex[n] = expanded;
                        values[n] = expandedValue;
                    }
                    else
                    {
                        simplex[n] = reflected;
                        values[n] = reflectedValue;
                    }
                }
                else if (reflectedValue < values[n - 1])
                {
                    simplex[n] = reflected;
                    values[n] = reflectedValue;
                }
                else
                {
                    Vertex contracted(n, ScalarTraits<T>::Zero());
                    if (reflectedValue < values[n])
                    {
                        for (SizeType c = 0; c < n; ++c)
                        {
                            contracted[c] = centroid[c] +
                                contract * (reflected[c] - centroid[c]);
                        }
                    }
                    else
                    {
                        for (SizeType c = 0; c < n; ++c)
                        {
                            contracted[c] = centroid[c] -
                                contract * (centroid[c] - simplex[n][c]);
                        }
                    }
                    const T contractedValue = objective(
                        OptimizationDetail::MakeList(contracted));
                    if (contractedValue < (reflectedValue < values[n] ?
                                           reflectedValue : values[n]))
                    {
                        simplex[n] = contracted;
                        values[n] = contractedValue;
                    }
                    else
                    {
                        for (SizeType i = 1; i <= n; ++i)
                        {
                            for (SizeType c = 0; c < n; ++c)
                            {
                                simplex[i][c] = simplex[0][c] +
                                    shrink * (simplex[i][c] - simplex[0][c]);
                            }
                            values[i] = objective(
                                OptimizationDetail::MakeList(simplex[i]));
                        }
                    }
                }
            }
            SizeType best = 0;
            for (SizeType i = 1; i <= n; ++i)
            {
                if (values[i] < values[best]) { best = i; }
            }
            VectorMinimizationResult<T> result;
            for (SizeType c = 0; c < n; ++c) { result.Point.Add(simplex[best][c]); }
            result.Value = values[best];
            result.Iterations = iterations;
            result.Converged = converged;
            return result;
        }
    };
}
