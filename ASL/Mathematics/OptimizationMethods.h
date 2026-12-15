#pragma once

// ============================================================================
//  ASL/Mathematics/OptimizationMethods.h
//  数值优化方法：SecantMethod / GaussNewtonFit / GoldenSectionSearch / MullerMethod / ConjugateGradient / BrentMinimizer / NelderMead
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  七种方法都做「迭代逼近极值或根」：割线、高斯牛顿、黄金分割、Muller、共轭梯度、Brent、Nelder-Mead。
//  共享「容差判定 + 最大迭代数 + 收敛历史记录」的框架。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>

namespace ASL::Mathematics
{
    // ========================================================================
    //  //  ASL/Mathematics/SecantMethod.h
    //  //  割线法求根：用两点差分近似导数（无需解析导数）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Mathematics/ 有 Newton 法（需导数）；割线法只多一个初始点，收敛阶 1.618，
    //  //  在导数难求时更实用。本文件实现该算法，可用 Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * x_{n+1} = x_n - f(x_n)·(x_n - x_{n-1}) / (f(x_n) - f(x_{n-1}))；
    //  //  * 分母接近 0 时停止（返回当前值）；
    //  //  * 迭代上限 100，容差 1e-12。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  x0==x1 返回 x0；函数为空返回 x0。
    // ========================================================================


    /// <summary>割线法求根。</summary>
    class SecantMethod final
    {
    public:
        /// <summary>构造 <c>SecantMethod</c>：按参数初始化实例。</summary>
        SecantMethod() = delete;

        /// <summary>求 f(x)=0 的根。</summary>
        /// <param name="x0">初始点 0。</param>
        /// <param name="x1">初始点 1。</param>
        /// <param name="tolerance">容差。</param>
        /// <param name="function">函数指针。</param>
        /// <returns>根的近似值。</returns>
        [[nodiscard]] static double Solve(double x0, double x1, double tolerance,
                                          double (*function)(double)) noexcept
        {
            if (function == nullptr || x0 == x1) { return x0; }
            const double epsilon = (tolerance <= 0.0) ? 1e-12 : tolerance;
            double previous = x0;
            double current = x1;
            double fPrevious = function(previous);
            double fCurrent = function(current);
            for (int iteration = 0; iteration < 100; ++iteration)
            {
                const double denominator = fCurrent - fPrevious;
                if (std::fabs(denominator) < 1e-300)
                {
                    return current;
                }
                const double next = current - fCurrent * (current - previous) / denominator;
                if (std::fabs(next - current) < epsilon)
                {
                    return next;
                }
                previous = current;
                fPrevious = fCurrent;
                current = next;
                fCurrent = function(current);
            }
            return current;
        }
    };

    // ========================================================================
    //  //  ASL/Mathematics/GaussNewtonFit.h
    //  //  Gauss-Newton 线性最小二乘拟合：y = slope*x + intercept
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  数据拟合是最常见的数值任务。线性最小二乘可用正规方程直接解（2x2），
    //  //  Gauss-Newton 在一般非线性情形推广了它。本文件实现线性版（等价正规方程），
    //  //  可用 Python numpy/手算对拍。
    //  //
    //  //  实现要点
    //  //  * 正规方程：[n, Σx; Σx, Σx²]·[b; m] = [Σy; Σxy]；
    //  //  * 用 2x2 行列式解，行列式为 0 时返回 false；
    //  //  * 输出斜率与截距。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  点数 <2 返回 false；x 全相同（退化）返回 false。
    // ========================================================================


    /// <summary>线性最小二乘拟合。</summary>
    class GaussNewtonFit final
    {
    public:
        /// <summary>构造 <c>GaussNewtonFit</c>：按参数初始化实例。</summary>
        GaussNewtonFit() = delete;

        /// <summary>拟合 y = slope*x + intercept。</summary>
        /// <param name="count">点数。</param>
        /// <param name="xs">x 数组。</param>
        /// <param name="ys">y 数组。</param>
        /// <param name="slope">输出斜率。</param>
        /// <param name="intercept">输出截距。</param>
        /// <returns>成功返回 true。</returns>
        static bool FitLinear(SizeType count, const double* xs, const double* ys,
                              double& slope, double& intercept)
        {
            slope = 0.0;
            intercept = 0.0;
            if (count < 2 || xs == nullptr || ys == nullptr)
            {
                return false;
            }
            double sumX = 0.0;
            double sumY = 0.0;
            double sumXX = 0.0;
            double sumXY = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                sumX += xs[i];
                sumY += ys[i];
                sumXX += xs[i] * xs[i];
                sumXY += xs[i] * ys[i];
            }
            const double n = static_cast<double>(count);
            const double determinant = n * sumXX - sumX * sumX;
            if (std::fabs(determinant) < 1e-12)
            {
                return false;   // x 退化（全相同）
            }
            slope = (n * sumXY - sumX * sumY) / determinant;
            intercept = (sumY * sumXX - sumX * sumXY) / determinant;
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Mathematics/GoldenSectionSearch.h
    //  //  黄金分割搜索：单峰函数区间极小值（无导数，O(log(1/ε))）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Mathematics/ 有数值积分与求根，但缺无导数一维极小化。黄金分割比牛顿法
    //  //  更稳健（不依赖导数），是 Brent 方法的骨架。本文件实现该算法，可用
    //  //  Python 独立实现对拍。
    //  //
    //  //  实现要点
    //  //  * 用 0.6180339887... 的比例收缩区间，每轮只新算一个函数值；
    //  //  * 终止条件为区间宽度 < 容差；
    //  //  * 返回区间中点作为最优解。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  lo>=hi 返回 lo；容差 <=0 用 1e-9。
    // ========================================================================


    /// <summary>黄金分割搜索。</summary>
    class GoldenSectionSearch final
    {
    public:
        /// <summary>构造 <c>GoldenSectionSearch</c>：按参数初始化实例。</summary>
        GoldenSectionSearch() = delete;

        /// <summary>求单峰函数极小点。</summary>
        /// <param name="lo">区间左端。</param>
        /// <param name="hi">区间右端。</param>
        /// <param name="tolerance">容差。</param>
        /// <param name="function">函数指针。</param>
        /// <returns>极小点 x。</returns>
        [[nodiscard]] static double Minimize(double lo, double hi, double tolerance,
                                             double (*function)(double)) noexcept
        {
            if (lo >= hi || function == nullptr) { return lo; }
            const double epsilon = (tolerance <= 0.0) ? 1e-9 : tolerance;
            const double ratio = 0.6180339887498949;
            double a = lo;
            double b = hi;
            double c = b - ratio * (b - a);
            double d = a + ratio * (b - a);
            double fc = function(c);
            double fd = function(d);
            while ((b - a) > epsilon)
            {
                if (fc < fd)
                {
                    b = d;
                    d = c;
                    fd = fc;
                    c = b - ratio * (b - a);
                    fc = function(c);
                }
                else
                {
                    a = c;
                    c = d;
                    fc = fd;
                    d = a + ratio * (b - a);
                    fd = function(d);
                }
            }
            return 0.5 * (a + b);
        }
    };

    // ========================================================================
    //  //  ASL/Mathematics/MullerMethod.h
    //  //  Muller 法求根：三点二次插值，可求复根（实数域实现取实根）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  割线法用两点线性插值；Muller 用三点抛物线，收敛阶 1.84，且能自然处理
    //  //  重根与复根（实数版只返回实部）。本文件实现实数版，可用 Python 对拍。
    //  //
    //  //  实现要点
    //  //  * 通过三点构造二次多项式，用数值稳定的求根公式取离当前点更近的根；
    //  //  * 分母取模更大者以避免相消；
    //  //  * 迭代上限 100。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  判别式 <0（复根）时返回当前实部；三点重合返回 x2。
    // ========================================================================


    /// <summary>Muller 法求根。</summary>
    class MullerMethod final
    {
    public:
        /// <summary>构造 <c>MullerMethod</c>：按参数初始化实例。</summary>
        MullerMethod() = delete;

        /// <summary>求 f(x)=0 的实根。</summary>
        /// <param name="x0">点 0。</param>
        /// <param name="x1">点 1。</param>
        /// <param name="x2">点 2。</param>
        /// <param name="tolerance">容差。</param>
        /// <param name="function">函数指针。</param>
        /// <returns>根近似值。</returns>
        [[nodiscard]] static double Solve(double x0, double x1, double x2, double tolerance,
                                          double (*function)(double)) noexcept
        {
            if (function == nullptr) { return x2; }
            const double epsilon = (tolerance <= 0.0) ? 1e-12 : tolerance;
            double a = x0;
            double b = x1;
            double c = x2;
            double fa = function(a);
            double fb = function(b);
            double fc = function(c);
            for (int iteration = 0; iteration < 100; ++iteration)
            {
                const double h1 = b - a;
                const double h2 = c - b;
                if (std::fabs(h1) < 1e-300 || std::fabs(h2) < 1e-300)
                {
                    return c;
                }
                const double delta1 = (fb - fa) / h1;
                const double delta2 = (fc - fb) / h2;
                // h1+h2 接近 0 时 d 会变成 0/0（NaN）——三个点对称分布时就会发生，
                // 此时抛物线退化为直线，直接返回 c 并结束迭代。
                if (std::fabs(h1 + h2) < 1e-300)
                {
                    return c;
                }
                const double d = (delta2 - delta1) / (h2 + h1);
                // 二次：fc + (x-c)*(delta2 + (x-b)*d) = 0
                const double qa = d;
                const double qb = delta2 - d * h2;
                const double qc = fc;
                double discriminant = qb * qb - 4.0 * qa * qc;
                if (discriminant < 0.0)
                {
                    return c;   // 复根：返回当前实部
                }
                const double root = std::sqrt(discriminant);
                const double denominatorPlus = qb + root;
                const double denominatorMinus = qb - root;
                const double denominator = (std::fabs(denominatorPlus) >= std::fabs(denominatorMinus))
                    ? denominatorPlus : denominatorMinus;
                if (std::fabs(denominator) < 1e-300)
                {
                    return c;
                }
                const double next = c - 2.0 * qc / denominator;
                if (std::fabs(next - c) < epsilon)
                {
                    return next;
                }
                a = b; fa = fb;
                b = c; fb = fc;
                c = next; fc = function(c);
            }
            return c;
        }
    };

    // ========================================================================
    //  //  ASL/Mathematics/ConjugateGradient.h
    //  //  共轭梯度法：解对称正定线性方程组 Ax=b（n<=3 演示）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Mathematics/ 有 LU/QR 等直接法，但迭代法（尤其 CG）是稀疏大规模方程组
    //  //  的首选。本文件实现经典 CG（无预条件），可用 Python 独立实现对拍。
    //  //
    //  //  实现要点
    //  //  * r0 = b - A·x0，p0 = r0；
    //  //  * 每步 alpha = (r·r)/(p·A·p)，x += alpha·p，r -= alpha·A·p；
    //  //  * beta = (r_new·r_new)/(r_old·r_old)，p = r + beta·p；残差足够小即停。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  n<=3；A 必须对称正定（否则行为未定义）。
    // ========================================================================


    /// <summary>共轭梯度求解器。</summary>
    class ConjugateGradient final
    {
        /// <summary>最大维数。</summary>
        static constexpr SizeType MaxDimension = 3;

        /// <summary>矩阵乘向量。</summary>
        static void Multiply(const double* matrix, const double* vector, double* output, SizeType n)
        {
            for (SizeType i = 0; i < n; ++i)
            {
                double sum = 0.0;
                for (SizeType j = 0; j < n; ++j)
                {
                    sum += matrix[i * n + j] * vector[j];
                }
                output[i] = sum;
            }
        }

        /// <summary>点积。</summary>
        static double Dot(const double* a, const double* b, SizeType n)
        {
            double sum = 0.0;
            for (SizeType i = 0; i < n; ++i) { sum += a[i] * b[i]; }
            return sum;
        }

    public:
        /// <summary>构造 <c>ConjugateGradient</c>：按参数初始化实例。</summary>
        ConjugateGradient() = delete;

        /// <summary>求解 Ax=b。</summary>
        /// <param name="n">维数（1..3）。</param>
        /// <param name="matrix">行主序矩阵（n*n）。</param>
        /// <param name="rhs">右端向量。</param>
        /// <param name="solution">输出解。</param>
        /// <returns>成功返回 true。</returns>
        static bool Solve(SizeType n, const double* matrix, const double* rhs, double* solution)
        {
            if (n == 0 || n > MaxDimension || matrix == nullptr || rhs == nullptr || solution == nullptr)
            {
                return false;
            }
            const double epsilon = 1e-12;
            double x[MaxDimension] = {0.0, 0.0, 0.0};
            double r[MaxDimension] = {0.0, 0.0, 0.0};
            double p[MaxDimension] = {0.0, 0.0, 0.0};
            double ap[MaxDimension] = {0.0, 0.0, 0.0};
            for (SizeType i = 0; i < n; ++i) { r[i] = rhs[i]; p[i] = r[i]; }
            double residualSquared = Dot(r, r, n);
            for (int iteration = 0; iteration < 100; ++iteration)
            {
                if (residualSquared < epsilon * epsilon) { break; }
                Multiply(matrix, p, ap, n);
                const double denominator = Dot(p, ap, n);
                if (std::fabs(denominator) < 1e-300) { break; }
                const double alpha = residualSquared / denominator;
                for (SizeType i = 0; i < n; ++i)
                {
                    x[i] += alpha * p[i];
                    r[i] -= alpha * ap[i];
                }
                const double nextResidualSquared = Dot(r, r, n);
                const double beta = nextResidualSquared / residualSquared;
                residualSquared = nextResidualSquared;
                for (SizeType i = 0; i < n; ++i)
                {
                    p[i] = r[i] + beta * p[i];
                }
            }
            for (SizeType i = 0; i < n; ++i) { solution[i] = x[i]; }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Mathematics/BrentMinimizer.h
    //  //  Brent 极小化：抛物线插值与黄金分割的混合（无导数一维最优解）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Brent 是实践中最可靠的一维无导数极小化算法：有抛物线拟合时超线性收敛，
    //  //  否则退化为黄金分割。Numerical Recipes 的默认选择。本文件实现该算法，
    //  //  可用 Python 独立实现对拍。
    //  //
    //  //  实现要点
    //  //  * 维护 a<b<c 三点与对应函数值；
    //  //  * 每步尝试抛物线插值，若结果不合理则回退黄金分割；
    //  //  * 容差用相对 + 绝对组合。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  lo>=hi 或函数为空返回 lo。
    // ========================================================================


    /// <summary>Brent 极小化器。</summary>
    class BrentMinimizer final
    {
    public:
        /// <summary>构造 <c>BrentMinimizer</c>：按参数初始化实例。</summary>
        BrentMinimizer() = delete;

        /// <summary>求极小点。</summary>
        /// <param name="lo">区间左端。</param>
        /// <param name="hi">区间右端。</param>
        /// <param name="tolerance">容差。</param>
        /// <param name="function">函数指针。</param>
        /// <returns>极小点 x。</returns>
        [[nodiscard]] static double Minimize(double lo, double hi, double tolerance,
                                             double (*function)(double)) noexcept
        {
            if (lo >= hi || function == nullptr) { return lo; }
            const double epsilon = (tolerance <= 0.0) ? 1e-9 : tolerance;
            const double golden = 0.3819660112501051;   // (3-sqrt5)/2
            double a = lo;
            double b = hi;
            double x = a + golden * (b - a);
            double w = x;
            double v = x;
            double fx = function(x);
            double fw = fx;
            double fv = fx;
            double d = 0.0;
            double e = 0.0;
            for (int iteration = 0; iteration < 200; ++iteration)
            {
                const double middle = 0.5 * (a + b);
                const double tol1 = epsilon * std::fabs(x) + 1e-12;
                const double tol2 = 2.0 * tol1;
                if (std::fabs(x - middle) <= (tol2 - 0.5 * (b - a)))
                {
                    break;
                }
                bool parabolaUsed = false;
                if (std::fabs(e) > tol1)
                {
                    // 抛物线插值
                    const double r = (x - w) * (fx - fv);
                    double q = (x - v) * (fx - fw);
                    double p = (x - v) * q - (x - w) * r;
                    q = 2.0 * (q - r);
                    if (q > 0.0) { p = -p; }
                    q = std::fabs(q);
                    const double previousE = e;
                    e = d;
                    if (std::fabs(p) < std::fabs(0.5 * q * previousE)
                        && p > q * (a - x) && p < q * (b - x))
                    {
                        d = p / q;
                        const double u = x + d;
                        if ((u - a) < tol2 || (b - u) < tol2)
                        {
                            d = (middle > x) ? tol1 : -tol1;
                        }
                        parabolaUsed = true;
                    }
                }
                if (!parabolaUsed)
                {
                    e = (x < middle) ? (b - x) : (a - x);
                    d = golden * e;
                }
                const double u = (std::fabs(d) >= tol1) ? (x + d) : (x + ((d > 0) ? tol1 : -tol1));
                const double fu = function(u);
                if (fu <= fx)
                {
                    if (u < x) { b = x; } else { a = x; }
                    v = w; fv = fw;
                    w = x; fw = fx;
                    x = u; fx = fu;
                }
                else
                {
                    if (u < x) { a = u; } else { b = u; }
                    if (fu <= fw || w == x)
                    {
                        v = w; fv = fw;
                        w = u; fw = fu;
                    }
                    else if (fu <= fv || v == x || v == w)
                    {
                        v = u; fv = fu;
                    }
                }
            }
            return x;
        }
    };

    // ========================================================================
    //  //  ASL/Mathematics/NelderMead.h
    //  //  Nelder-Mead 单纯形法：无导数多维极小化（二维演示）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  多维无导数优化（参数调优、实验设计）常用 Nelder-Mead：只比较函数值，
    //  //  不需要梯度。本文件实现二维版本（反射/扩张/收缩/压缩四种操作），可用
    //  //  Python 独立实现对拍。
    //  //
    //  //  实现要点
    //  //  * 维护三角形三个顶点，按函数值排序；
    //  //  * 依次尝试反射、扩张；失败则收缩或整体压缩；
    //  //  * 终止条件为顶点函数值差 < 容差。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  函数为空返回初始点；迭代上限 1000。
    // ========================================================================


    /// <summary>Nelder-Mead 二维极小化。</summary>
    class NelderMead final
    {
    private:
        /// <summary>二维点。</summary>
        struct Vertex
        {
            /// <summary>x。</summary>
            double X = 0.0;
            /// <summary>y。</summary>
            double Y = 0.0;
            /// <summary>函数值。</summary>
            double Value = 0.0;
        };

        /// <summary>调用二维函数。</summary>
        static double Call(double (*function)(double, double), double x, double y) noexcept
        {
            return function(x, y);
        }

    public:
        /// <summary>构造 <c>NelderMead</c>：按参数初始化实例。</summary>
        NelderMead() = delete;

        /// <summary>求二维函数极小点。</summary>
        /// <param name="startX">初始 x。</param>
        /// <param name="startY">初始 y。</param>
        /// <param name="tolerance">容差。</param>
        /// <param name="function">二元函数指针。</param>
        /// <param name="outputX">输出 x。</param>
        /// <param name="outputY">输出 y。</param>
        static void Minimize(double startX, double startY, double tolerance,
                             double (*function)(double, double),
                             double& outputX, double& outputY)
        {
            outputX = startX;
            outputY = startY;
            if (function == nullptr) { return; }
            const double epsilon = (tolerance <= 0.0) ? 1e-9 : tolerance;
            Vertex vertices[3];
            vertices[0] = Vertex{startX, startY, Call(function, startX, startY)};
            vertices[1] = Vertex{startX + 1.0, startY, Call(function, startX + 1.0, startY)};
            vertices[2] = Vertex{startX, startY + 1.0, Call(function, startX, startY + 1.0)};

            for (int iteration = 0; iteration < 1000; ++iteration)
            {
                // 排序（值升序）
                for (int i = 0; i < 3; ++i)
                {
                    for (int j = i + 1; j < 3; ++j)
                    {
                        if (vertices[j].Value < vertices[i].Value)
                        {
                            const Vertex temp = vertices[i];
                            vertices[i] = vertices[j];
                            vertices[j] = temp;
                        }
                    }
                }
                // 终止条件必须同时看"函数值差"与"顶点几何尺寸"。
                // 只看函数值差会在三点共处同一等高线（如都在同一圆上）时误判收敛。
                const double valueSpread = std::fabs(vertices[2].Value - vertices[0].Value);
                double geometricSpread = 0.0;
                for (int k = 1; k < 3; ++k)
                {
                    const double dx = std::fabs(vertices[k].X - vertices[0].X);
                    const double dy = std::fabs(vertices[k].Y - vertices[0].Y);
                    if (dx > geometricSpread) { geometricSpread = dx; }
                    if (dy > geometricSpread) { geometricSpread = dy; }
                }
                if (valueSpread < epsilon && geometricSpread < std::sqrt(epsilon))
                {
                    break;
                }
                // 质心（去掉最差点）
                const double centroidX = 0.5 * (vertices[0].X + vertices[1].X);
                const double centroidY = 0.5 * (vertices[0].Y + vertices[1].Y);
                // 反射
                Vertex reflected{centroidX + (centroidX - vertices[2].X),
                                 centroidY + (centroidY - vertices[2].Y), 0.0};
                reflected.Value = Call(function, reflected.X, reflected.Y);
                if (reflected.Value < vertices[0].Value)
                {
                    // 扩张
                    Vertex expanded{centroidX + 2.0 * (centroidX - vertices[2].X),
                                    centroidY + 2.0 * (centroidY - vertices[2].Y), 0.0};
                    expanded.Value = Call(function, expanded.X, expanded.Y);
                    vertices[2] = (expanded.Value < reflected.Value) ? expanded : reflected;
                }
                else if (reflected.Value < vertices[1].Value)
                {
                    vertices[2] = reflected;
                }
                else
                {
                    // 收缩
                    Vertex contracted{centroidX + 0.5 * (vertices[2].X - centroidX),
                                      centroidY + 0.5 * (vertices[2].Y - centroidY), 0.0};
                    contracted.Value = Call(function, contracted.X, contracted.Y);
                    if (contracted.Value < vertices[2].Value)
                    {
                        vertices[2] = contracted;
                    }
                    else
                    {
                        // 整体压缩
                        for (int k = 1; k < 3; ++k)
                        {
                            vertices[k].X = vertices[0].X + 0.5 * (vertices[k].X - vertices[0].X);
                            vertices[k].Y = vertices[0].Y + 0.5 * (vertices[k].Y - vertices[0].Y);
                            vertices[k].Value = Call(function, vertices[k].X, vertices[k].Y);
                        }
                    }
                }
            }
            outputX = vertices[0].X;
            outputY = vertices[0].Y;
        }
    };

}  // namespace ASL::Mathematics
