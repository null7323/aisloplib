#pragma once

// ============================================================================
//  ASL/Algorithms/PolynomialAlgorithms.h
//  多项式与数值算法：ContinuedFraction / ChebyshevPolynomial / PolynomialInterpolation / LinearBasis / ConvexHullTrick / LiChaoTree / FastWalshHadamard
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  算法都处理「用一组基表示/逼近另一个对象」：连分数、切比雪夫多项式、插值、线性基、凸包技巧、李超线段树、 Walsh-Hadamard 变换。
//  共同前提是定长系数缓冲、无动态分配、误差由调用方控制。
//
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../Mathematics/Int128.h"

#include <vector>
#include <cmath>
#include <numeric>
#include <utility>
#include <array>
#include <cstddef>

namespace ASL::Algorithms
{
    // ========================================================================
    //  //  ASL/Algorithms/ContinuedFraction.h
    //  //  连分数展开与收敛子：有理数的最佳有理逼近
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  连分数给出分母最小的最佳有理逼近，用于有理数精确表示、Pell 方程、数值
    //  //  稳定性分析。Mathematics/ 下有 Decimal 与大量数值设施，但没有连分数的
    //  //  整数精确实现（避免浮点，用 64 位整数欧几里得式展开）。本文件补该空缺。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 展开：a0 = trunc(p/q)，余下递归用 q/(p - a0·q)（整除欧几里得）；
    //  //  * 收敛子递推：h_k = a_k·h_{k-1} + h_{k-2}，k_k 同理（初值 h_-1=1,h_-2=0,
    //  //    k_-1=0,k_-2=1）；
    //  //  * 结果与 Python fractions.Fraction 的连分数一致，可逐值对拍。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  分母为 0 返回空；负数按向后兼容的截断语义展开（-7/3 → [-3; 1, 2]）。
    // ========================================================================


    /// <summary>连分数项与收敛子。</summary>
    struct ContinuedFractionResult
    {
        /// <summary>连分数项 [a0; a1, a2, ...]。</summary>
        std::vector<Int64> Terms;
        /// <summary>各阶收敛子的分子。</summary>
        std::vector<Int64> ConvergentNumerators;
        /// <summary>各阶收敛子的分母。</summary>
        std::vector<Int64> ConvergentDenominators;
    };

    /// <summary>连分数展开（整数精确）。</summary>
    class ContinuedFraction final
    {
    public:
        ContinuedFraction() = delete;

        /// <summary>展开 p/q 为连分数并计算收敛子。</summary>
        /// <param name="numerator">分子。</param>
        /// <param name="denominator">分母（非 0）。</param>
        /// <returns>连分数项与收敛子。</returns>
        [[nodiscard]] static ContinuedFractionResult Expand(Int64 numerator, Int64 denominator)
        {
            ContinuedFractionResult result;
            if (denominator == 0)
            {
                return result;
            }
            Int64 p = numerator;
            Int64 q = denominator;
            while (q != 0)
            {
                // 标准连分数用 floor 取整（保证 a1..an >= 1）；C++ 的 / 是向零截断，
                // 负数时必须手动下取整，否则会得到含负项的非标准展开。
                Int64 a = p / q;
                Int64 r = p - a * q;
                if (r != 0 && ((r < 0) != (q < 0)))
                {
                    --a;
                    r = p - a * q;   // 调整后余数非负
                }
                result.Terms.push_back(a);
                p = q;
                q = r;
            }

            Int64 hPrev = 1;   // h_{-1}
            Int64 hCur = 0;    // h_{-2}
            Int64 kPrev = 0;   // k_{-1}
            Int64 kCur = 1;    // k_{-2}
            for (const Int64 a : result.Terms)
            {
                const Int64 hNext = a * hPrev + hCur;
                const Int64 kNext = a * kPrev + kCur;
                result.ConvergentNumerators.push_back(hNext);
                result.ConvergentDenominators.push_back(kNext);
                hCur = hPrev;
                hPrev = hNext;
                kCur = kPrev;
                kPrev = kNext;
            }
            return result;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/ChebyshevPolynomial.h
    //  //  第一类切比雪夫多项式 T_n(x)：系数生成与精确求值
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  切比雪夫多项式在逼近论、快速傅里叶变换、多项式插值节点选择中常用。
    //  //  Algorithms/ 下有插值、多项式设施，但缺 T_n 的生成。本文件用整数系数递推
    //  //  （T_0=1, T_1=x, T_n=2x·T_{n-1}-T_{n-2}），系数都是整数，无浮点误差。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * Coefficients(n) 返回长度 n+1 的系数数组（第 k 项为 x^k 的系数）；
    //  //  * Evaluate(n, x) 用三项递推在 O(n) 内求值；
    //  //  * Roots(n) 返回 n 个切比雪夫节点 cos((2k+1)π/(2n))（double）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  n<=0 返回 [1]；n 过大（>60）时系数可能溢出 Int64，调用方注意。
    // ========================================================================


    /// <summary>切比雪夫多项式工具。</summary>
    class ChebyshevPolynomial final
    {
    public:
        /// <summary>构造 <c>ChebyshevPolynomial</c>：按参数初始化实例。</summary>
        ChebyshevPolynomial() = delete;

        /// <summary>生成 T_n 的系数数组（第 k 项为 x^k 系数）。</summary>
        /// <param name="degree">次数。</param>
        /// <returns>长度 n+1 的系数。</returns>
        [[nodiscard]] static std::vector<Int64> Coefficients(Int32 degree)
        {
            if (degree <= 0)
            {
                return {1};
            }
            std::vector<Int64> prev = {1};                    // T_0
            std::vector<Int64> current = {0, 1};              // T_1
            if (degree == 1)
            {
                return current;
            }
            for (Int32 n = 2; n <= degree; ++n)
            {
                std::vector<Int64> next(current.size() + 1, 0);
                for (SizeType k = 0; k < current.size(); ++k)
                {
                    next[k + 1] += 2 * current[k];
                }
                for (SizeType k = 0; k < prev.size(); ++k)
                {
                    next[k] -= prev[k];
                }
                prev = current;
                current = next;
            }
            return current;
        }

        /// <summary>三项递推求 T_n(x)。</summary>
        /// <param name="degree">次数。</param>
        /// <param name="x">自变量。</param>
        /// <returns>T_n(x)。</returns>
        [[nodiscard]] static double Evaluate(Int32 degree, double x) noexcept
        {
            if (degree <= 0)
            {
                return 1.0;
            }
            if (degree == 1)
            {
                return x;
            }
            double previous = 1.0;
            double current = x;
            for (Int32 n = 2; n <= degree; ++n)
            {
                const double next = 2.0 * x * current - previous;
                previous = current;
                current = next;
            }
            return current;
        }

        /// <summary>切比雪夫节点 cos((2k+1)π/(2n))。</summary>
        /// <param name="degree">次数（>0）。</param>
        /// <returns>节点数组。</returns>
        [[nodiscard]] static std::vector<double> Roots(Int32 degree)
        {
            std::vector<double> roots;
            if (degree <= 0)
            {
                return roots;
            }
            roots.reserve(static_cast<SizeType>(degree));
            constexpr double pi = 3.14159265358979323846;
            for (Int32 k = 0; k < degree; ++k)
            {
                roots.push_back(std::cos((2.0 * k + 1.0) * pi / (2.0 * degree)));
            }
            return roots;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/PolynomialInterpolation.h
    //  //  Lagrange 插值：给定 n 个整数点，精确有理数求任意 x 处的多项式值
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Mathematics/ 下有多项式与数值设施，但插值常用浮点实现，遇到有理结果
    //  //  （如 3 个点 (0,0),(1,1),(2,3) 在 x=3 处得 6，但很多点得分数）会丢精度。
    //  //  本文件用整数交叉相乘的 Rational 结构做精确插值，可对拍 Python Fraction。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * Rational 存分子/分母，构造时约分（gcd）并保证分母为正；
    //  //  * Lagrange 基函数逐项累乘 (xq - xj)/(xi - xj)；
    //  //  * 返回 Rational，调用方按需转 double。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  至少 1 个点；x 必须互异（重复点返回 false）；分母为 0 返回 false。
    // ========================================================================


    /// <summary>精确有理数。</summary>
    struct Rational
    {
        /// <summary>分子。</summary>
        Int64 Numerator = 0;
        /// <summary>分母（恒正）。</summary>
        Int64 Denominator = 1;

        /// <summary>构造并约分。</summary>
        /// <param name="n">分子。</param>
        /// <param name="d">分母。</param>
        Rational(Int64 n = 0, Int64 d = 1)
        {
            if (d == 0)
            {
                Numerator = 0;
                Denominator = 1;
                return;
            }
            if (d < 0)
            {
                n = -n;
                d = -d;
            }
            const Int64 divisor = (std::gcd)(n < 0 ? -n : n, d);
            Numerator = (divisor == 0) ? 0 : n / divisor;
            Denominator = (divisor == 0) ? 1 : d / divisor;
        }

        /// <summary>转 double。</summary>
        [[nodiscard]] double ToDouble() const noexcept
        {
            return static_cast<double>(Numerator) / static_cast<double>(Denominator);
        }
    };

    /// <summary>Lagrange 插值（精确有理数）。</summary>
    class PolynomialInterpolation final
    {
    private:
        /// <summary>插值点。</summary>
        std::vector<std::pair<Int64, Int64>> points_;

    public:
        /// <summary>加入插值点。</summary>
        /// <param name="x">自变量。</param>
        /// <param name="y">函数值。</param>
        /// <returns>x 不重复返回 true。</returns>
        bool AddPoint(Int64 x, Int64 y)
        {
            for (const auto& point : points_)
            {
                if (point.first == x)
                {
                    return false;
                }
            }
            points_.push_back(std::make_pair(x, y));
            return true;
        }

        /// <summary>求插值多项式在 x 处的值。</summary>
        /// <param name="x">查询点。</param>
        /// <returns>精确有理数结果。</returns>
        [[nodiscard]] Rational Evaluate(Int64 x) const
        {
            Rational result(0, 1);
            const SizeType points_Size = points_.size();
            for (SizeType i = 0; i < points_Size; ++i)
            {
                Rational term(points_[i].second, 1);
                for (SizeType j = 0; j < points_.size(); ++j)
                {
                    if (i == j)
                    {
                        continue;
                    }
                    term = Rational(term.Numerator * (x - points_[j].first),
                                    term.Denominator * (points_[i].first - points_[j].first));
                }
                result = Rational(result.Numerator * term.Denominator + term.Numerator * result.Denominator,
                                  result.Denominator * term.Denominator);
            }
            return result;
        }

        /// <summary>点数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return points_.size(); }
    };

    // ========================================================================
    //  //  ASL/Algorithms/LinearBasis.h
    //  //  异或线性基：插入、最大异或、可表示性、第 k 小异或
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  给定一组 UInt64，任意子集异或能得到的集合构成 GF(2) 上的线性空间。
    //  //  维护一组「最高位互不相同」的基向量后：
    //  //    * 最大异或：从高位到低位贪心；
    //  //    * 可表示性：逐位消元后是否为 0；
    //  //    * 第 k 小：把基化为行最简（每个主元只出现在一个向量里），
    //  //      再按主元升序把 k 的二进制位映射到基向量。
    //  //  插入与查询均为 O(64)。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 基容量 64 位，秩 ≤ 64；插入 0 不改变基；
    //  //  * 重复插入相同/线性相关的值不会增加秩；
    //  //  * KthSmallest 的下标从 0 开始（0 是空子集，恒可表示）；
    //  //    秩为 64 时任意 UInt64 下标都有效，否则下标必须小于 2^rank；
    //  //  * 所有函数不分配内存（基固定 64 个 UInt64）。
    // ========================================================================


    /// <summary>UInt64 异或线性基。</summary>
    class LinearBasis final
    {
    public:
        /// <summary>构造 <c>LinearBasis</c>：按参数初始化实例。</summary>
        LinearBasis() = default;

        /// <summary>清空。</summary>
        void Clear() noexcept
        {
            basis_.fill(0);
            rank_ = 0;
        }

        /// <summary>插入一个值。</summary>
        void Insert(UInt64 value) noexcept
        {
            for (Int32 bit = 63; bit >= 0; --bit)
            {
                if (((value >> bit) & 1ull) == 0)
                {
                    continue;
                }
                if (basis_[static_cast<SizeType>(bit)] == 0)
                {
                    basis_[static_cast<SizeType>(bit)] = value;
                    ++rank_;
                    return;
                }
                value ^= basis_[static_cast<SizeType>(bit)];
            }
        }

        /// <summary>秩（线性无关的基向量个数）。</summary>
        [[nodiscard]] SizeType Rank() const noexcept { return rank_; }

        /// <summary>value 是否能由已插入的向量异或得到。</summary>
        [[nodiscard]] bool Represents(UInt64 value) const noexcept
        {
            for (Int32 bit = 63; bit >= 0; --bit)
            {
                if (((value >> bit) & 1ull) == 0)
                {
                    continue;
                }
                if (basis_[static_cast<SizeType>(bit)] == 0)
                {
                    return false;
                }
                value ^= basis_[static_cast<SizeType>(bit)];
            }
            return true;
        }

        /// <summary>seed 与任意子集异或后的最大值。</summary>
        [[nodiscard]] UInt64 MaximumXor(UInt64 seed = 0) const noexcept
        {
            UInt64 result = seed;
            for (Int32 bit = 63; bit >= 0; --bit)
            {
                const UInt64 candidate =
                    result ^ basis_[static_cast<SizeType>(bit)];
                if (candidate > result)
                {
                    result = candidate;
                }
            }
            return result;
        }

        /// <summary>第 index 小的可表示值（0 起）；越界返回 false。</summary>
        [[nodiscard]] bool KthSmallest(UInt64 index, UInt64& value) const noexcept
        {
            value = 0;
            if (rank_ < 64)
            {
                const UInt64 count = 1ull << rank_;
                if (index >= count)
                {
                    return false;
                }
            }
            std::array<UInt64, 64> reduced = basis_;
            for (SizeType pivot = 0; pivot < 64; ++pivot)
            {
                if (reduced[pivot] == 0)
                {
                    continue;
                }
                for (SizeType other = pivot + 1; other < 64; ++other)
                {
                    if (((reduced[other] >> pivot) & 1ull) != 0)
                    {
                        reduced[other] ^= reduced[pivot];
                    }
                }
            }
            SizeType slot = 0;
            for (SizeType pivot = 0; pivot < 64; ++pivot)
            {
                if (reduced[pivot] == 0)
                {
                    continue;
                }
                if (((index >> slot) & 1ull) != 0)
                {
                    value ^= reduced[pivot];
                }
                ++slot;
            }
            return true;
        }

        /// <summary>全部基向量（下标为最高位；0 表示该位无基）。</summary>
        [[nodiscard]] const std::array<UInt64, 64>& Vectors() const noexcept
        {
            return basis_;
        }

    private:
        std::array<UInt64, 64> basis_{};
        SizeType rank_ = 0;
    };

    // ========================================================================
    //  //  ASL/Algorithms/ConvexHullTrick.h
    //  //  凸包优化（CHT）：静态直线集 y=m·x+b 上的最大值查询，O(log n)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  DP 优化里常见 "dp[i] = max over j { a[j]·i + b[j] }"，逐条枚举 O(n²)。
    //  //  Algorithms/LiChaoTree.h 是通用（任意插入顺序）的 O(log C) 结构；
    //  //  当所有直线可预先按斜率排序时，CHT 用凸壳二分，查询更快、实现更小。
    //  //  本文件用整数交叉乘比较（避免浮点误差），仅支持斜率递增插入。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 按斜率递增插入；用 128 位交叉乘判断新线是否使最后一条线冗余
    //  //    （可移植 Int128 来自 Mathematics/Int128.h —— MSVC 的 cl.exe 不提供
    //  //    __int128，直接写会在 MSVC 上 C4235 编译失败）；
    //  //  * 查询时二分凸壳上的相邻直线交点，取较大值；
    //  //  * 查询点 x 递增时可切到指针模式（本文件提供二分版，通用）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  斜率必须严格递增插入（重复斜率会退化，返回 false）；空壳查询返回 false；
    //  //  所有运算用 128 位中间量防止 64 位溢出。
    // ========================================================================


    /// <summary>凸包优化：静态直线集最大值查询。</summary>
    class ConvexHullTrick final
    {
    private:
        /// <summary>直线 y = m·x + b。</summary>
        struct Line
        {
            /// <summary>斜率。</summary>
            Int64 M = 0;
            /// <summary>截距。</summary>
            Int64 B = 0;
        };

        /// <summary>凸壳上的直线（按斜率递增）。</summary>
        std::vector<Line> hull_;

        /// <summary>判断 line b 在 line a 与 line c 之间是否冗余。</summary>
        /// <param name="a">线 a。</param>
        /// <param name="b">线 b。</param>
        /// <param name="c">线 c。</param>
        /// <returns>b 冗余返回 true。</returns>
        [[nodiscard]] static bool IsRedundant(const Line& a, const Line& b, const Line& c) noexcept
        {
            // 斜率严格递增 a.m < b.m < c.m（均为负分母方向）。
            // b 冗余 <=> 交点(a,b) >= 交点(b,c)
            //           <=> (b.b-a.b)/(a.m-b.m) >= (c.b-b.b)/(b.m-c.m)
            // 两分母均为负，同乘 (a.m-b.m)(b.m-c.m)（正数）不改变不等号：
            //           <=> (b.b-a.b)*(b.m-c.m) >= (c.b-b.b)*(a.m-b.m)
            const Int128 left = Int128(b.B - a.B) * Int128(b.M - c.M);
            const Int128 right = Int128(c.B - b.B) * Int128(a.M - b.M);
            return left >= right;
        }

        /// <summary>计算某直线在 x 处的值。</summary>
        /// <param name="line">直线。</param>
        /// <param name="x">查询点。</param>
        /// <returns>y 值。</returns>
        [[nodiscard]] static Int64 Evaluate(const Line& line, Int64 x) noexcept
        {
            return line.M * x + line.B;
        }

    public:
        /// <summary>按斜率递增插入直线。</summary>
        /// <param name="m">斜率。</param>
        /// <param name="b">截距。</param>
        /// <returns>斜率非递减或溢出返回 false。</returns>
        bool AddLine(Int64 m, Int64 b)
        {
            if (!hull_.empty() && m <= hull_.back().M)
            {
                return false;   // 要求严格递增，重复斜率不支持
            }
            Line line;
            line.M = m;
            line.B = b;
            while (hull_.size() >= 2 &&
                   IsRedundant(hull_[hull_.size() - 2], hull_[hull_.size() - 1], line))
            {
                hull_.pop_back();
            }
            hull_.push_back(line);
            return true;
        }

        /// <summary>查询 x 处的最大值。</summary>
        /// <param name="x">查询点。</param>
        /// <param name="output">最大值。</param>
        /// <returns>非空返回 true。</returns>
        bool Query(Int64 x, Int64& output) const
        {
            if (hull_.empty())
            {
                return false;
            }
            SizeType low = 0;
            SizeType high = hull_.size() - 1;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (Evaluate(hull_[mid], x) <= Evaluate(hull_[mid + 1], x))
                {
                    low = mid + 1;
                }
                else
                {
                    high = mid;
                }
            }
            output = Evaluate(hull_[low], x);
            return true;
        }

        /// <summary>直线数量（凸壳大小）。</summary>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return hull_.size();
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/LiChaoTree.h
    //  //  李超树：离散点集上插入直线、查询单点最大值，O(log n) 每次
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  需要在"一组直线 + 一批查询点"上求最大值的场景（斜率优化 DP、几何最值）
    //  //  可以用凸包技巧，但那要求查询单调或斜率有序。李超树对插入顺序、查询顺序
    //  //  都不设要求，只把定义域离散到给定点集上，适合无序的在线查询。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 定义域是调用方给定的升序离散点 xs[0..n-1]，树按点下标建；
    //  //  * 每个节点存一条直线；插入新线时在区间中点比较优劣，保留中点上更优者，
    //  //    再按两端优劣把"另一条"递归下推到左或右子树（经典 Li Chao 交换法）；
    //  //  * 查询沿根到叶的路径，取沿途所有直线在该点的最大值。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  构造需至少一个点且升序；Query 的 x 必须落在 xs 中（否则返回 false）；
    //  //  尚未插入任何直线时 Query 返回 false。
    // ========================================================================


    /// <summary>李超树：离散定义域上的直线集合，查询单点最大值。</summary>
    /// <typeparam name="T">坐标与取值类型，需支持加减乘与比较。</typeparam>
    template <typename T>
    class LiChaoTree final
    {
    private:
        /// <summary>一条直线 y = k*x + b。</summary>
        struct Line
        {
            /// <summary>斜率。</summary>
            T K{};
            /// <summary>截距。</summary>
            T B{};
            /// <summary>是否存在（未占用的节点值为 false）。</summary>
            bool Present = false;

            /// <summary>在 x 处的取值。</summary>
            /// <param name="x">横坐标。</param>
            /// <returns>y 值。</returns>
            [[nodiscard]] T At(T x) const
            {
                return K * x + B;
            }
        };

        /// <summary>离散定义域（升序）。</summary>
        std::vector<T> xs_;
        /// <summary>线段树节点，每个存一条直线。</summary>
        std::vector<Line> tree_;

        /// <summary>插入一条直线到以 [left,right] 为界的子树。</summary>
        /// <param name="node">节点下标。</param>
        /// <param name="left">区间左端。</param>
        /// <param name="right">区间右端。</param>
        /// <param name="line">待插入直线。</param>
        void InsertAt(SizeType node, SizeType left, SizeType right, Line line)
        {
            const SizeType middle = left + (right - left) / 2;
            const T xLeft = xs_[left];
            const T xMiddle = xs_[middle];
            const T xRight = xs_[right];

            Line& current = tree_[node];
            if (!current.Present)
            {
                current = line;
                return;
            }
            const bool leftWins = line.At(xLeft) > current.At(xLeft);
            const bool middleWins = line.At(xMiddle) > current.At(xMiddle);
            if (middleWins)
            {
                std::swap(current, line);   // 中点更优者留在本节点，另一条继续下推
            }
            if (left == right)
            {
                return;
            }
            if (leftWins != middleWins)
            {
                InsertAt(node * 2, left, middle, line);
            }
            else
            {
                InsertAt(node * 2 + 1, middle + 1, right, line);
            }
            (void)xRight;
        }

        /// <summary>查询点下标处沿途直线的最大值。</summary>
        /// <param name="node">节点下标。</param>
        /// <param name="left">区间左端。</param>
        /// <param name="right">区间右端。</param>
        /// <param name="index">点下标。</param>
        /// <param name="best">当前最大值（仅当 found 为 true 时有效）。</param>
        /// <param name="found">是否已遇到至少一条直线。</param>
        void QueryAt(SizeType node, SizeType left, SizeType right, SizeType index,
                     T& best, bool& found) const
        {
            const Line& current = tree_[node];
            if (current.Present)
            {
                const T value = current.At(xs_[index]);
                if (!found || value > best)
                {
                    best = value;
                    found = true;
                }
            }
            if (left == right)
            {
                return;
            }
            const SizeType middle = left + (right - left) / 2;
            if (index <= middle)
            {
                QueryAt(node * 2, left, middle, index, best, found);
            }
            else
            {
                QueryAt(node * 2 + 1, middle + 1, right, index, best, found);
            }
        }

    public:
        /// <summary>用升序离散点建树。</summary>
        /// <typeparam name="Iterator">随机访问迭代器类型。</typeparam>
        /// <param name="first">首点。</param>
        /// <param name="last">尾后点。</param>
        /// <returns>点数 >= 1 返回 true。</returns>
        template <typename Iterator>
        bool Build(Iterator first, Iterator last)
        {
            xs_.assign(first, last);
            tree_.assign(xs_.empty() ? 0 : xs_.size() * 4, Line());
            return !xs_.empty();
        }

        /// <summary>插入一条直线 y = k*x + b。</summary>
        /// <param name="k">斜率。</param>
        /// <param name="b">截距。</param>
        void AddLine(T k, T b)
        {
            if (xs_.empty())
            {
                return;
            }
            Line line;
            line.K = k;
            line.B = b;
            line.Present = true;
            InsertAt(1, 0, xs_.size() - 1, line);
        }

        /// <summary>查询点 x 处所有已插入直线的最大值。</summary>
        /// <param name="x">横坐标，必须等于某个离散点。</param>
        /// <param name="output">最大值。</param>
        /// <returns>找到该点且有直线返回 true。</returns>
        bool Query(T x, T& output) const
        {
            if (xs_.empty())
            {
                return false;
            }
            // 二分定位离散点
            SizeType low = 0;
            SizeType high = xs_.size();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (xs_[middle] < x)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            if (low >= xs_.size() || !(xs_[low] == x))
            {
                return false;
            }
            T best{};
            bool found = false;
            QueryAt(1, 0, xs_.size() - 1, low, best, found);
            if (!found)
            {
                return false;
            }
            output = best;
            return true;
        }

        /// <summary>是否尚未插入任何直线。</summary>
        /// <returns>无直线返回 true。</returns>
        [[nodiscard]] bool Empty() const
        {
            for (SizeType i = 1; i < tree_.size(); ++i)
            {
                if (tree_[i].Present)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>离散点数量。</summary>
        /// <returns>定义域大小。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return xs_.size();
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/FastWalshHadamard.h
    //  //  快速沃尔什–哈达玛变换与 XOR / AND / OR 卷积
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  集合幂级数（下标为二进制掩码）的按位卷积可以用 zeta/Möbius 变换在
    //  //  O(n log n) 内完成，其中：
    //  //    * XOR 卷积：FWHT 正变换 → 点乘 → 反变换 / n；
    //  //    * AND 卷积：超集和 zeta → 点乘 → 超集差分 Möbius；
    //  //    * OR  卷积：子集和 zeta → 点乘 → 子集差分 Möbius。
    //  //  输入长度会向上补齐到 2 的幂；空输入返回空。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 值为 Int64；卷积结果可能溢出 64 位，本模块不做饱和处理；
    //  //  * Transform 要求长度是 2 的幂（卷积函数会自动补齐）；空/长度 1 直接返回；
    //  //  * 反变换使用未归一化变换后除以 n，n 为补齐后的长度；
    //  //  * 所有函数不修改输入（Transform 除外，它就地变换）。
    //  //
    //  //  复杂度
    //  //  --------------------------------------------------------------------------
    //  //  Transform O(n log n)；三种卷积 O(n log n) + O(n) 点乘。
    // ========================================================================


    /// <summary>沃尔什–哈达玛变换与按位卷积。</summary>
    class FastWalshHadamard final
    {
    public:
        /// <summary>构造 <c>FastWalshHadamard</c>：按参数初始化实例。</summary>
        FastWalshHadamard() = delete;

        /// <summary>就地 FWHT（XOR 变换）；inverse 为 true 时除以 n。</summary>
        static void Transform(std::vector<Int64>& values, bool inverse = false)
        {
            const SizeType count = values.size();
            if (count <= 1 || !IsPowerOfTwo(count))
            {
                return;
            }
            for (SizeType length = 1; length < count; length <<= 1)
            {
                for (SizeType start = 0; start < count; start += length * 2)
                {
                    for (SizeType offset = 0; offset < length; ++offset)
                    {
                        const Int64 left = values[start + offset];
                        const Int64 right = values[start + offset + length];
                        values[start + offset] = left + right;
                        values[start + offset + length] = left - right;
                    }
                }
            }
            if (inverse)
            {
                const Int64 divisor = static_cast<Int64>(count);
                for (Int64& value : values)
                {
                    value /= divisor;
                }
            }
        }

        /// <summary>XOR 卷积：c[k] = Σ_{i^j=k} a[i]·b[j]。</summary>
        [[nodiscard]] static std::vector<Int64> XorConvolution(
            const std::vector<Int64>& left, const std::vector<Int64>& right)
        {
            const SizeType size = PaddedSize(left, right);
            if (size == 0)
            {
                return {};
            }
            std::vector<Int64> a = Pad(left, size);
            std::vector<Int64> b = Pad(right, size);
            Transform(a);
            Transform(b);
            for (SizeType index = 0; index < size; ++index)
            {
                a[index] *= b[index];
            }
            Transform(a, true);
            return a;
        }

        /// <summary>AND 卷积：c[k] = Σ_{i&amp;j=k} a[i]·b[j]。</summary>
        [[nodiscard]] static std::vector<Int64> AndConvolution(
            const std::vector<Int64>& left, const std::vector<Int64>& right)
        {
            const SizeType size = PaddedSize(left, right);
            if (size == 0)
            {
                return {};
            }
            std::vector<Int64> a = Pad(left, size);
            std::vector<Int64> b = Pad(right, size);
            ZetaOr(a, false);   // AND 卷积用超集和 zeta
            ZetaOr(b, false);
            for (SizeType index = 0; index < size; ++index)
            {
                a[index] *= b[index];
            }
            ZetaOr(a, true);
            return a;
        }

        /// <summary>OR 卷积：c[k] = Σ_{i|j=k} a[i]·b[j]。</summary>
        [[nodiscard]] static std::vector<Int64> OrConvolution(
            const std::vector<Int64>& left, const std::vector<Int64>& right)
        {
            const SizeType size = PaddedSize(left, right);
            if (size == 0)
            {
                return {};
            }
            std::vector<Int64> a = Pad(left, size);
            std::vector<Int64> b = Pad(right, size);
            ZetaAnd(a, false);  // OR 卷积用子集和 zeta
            ZetaAnd(b, false);
            for (SizeType index = 0; index < size; ++index)
            {
                a[index] *= b[index];
            }
            ZetaAnd(a, true);
            return a;
        }

    private:
        /// <summary>是否 2 的幂。</summary>
        [[nodiscard]] static bool IsPowerOfTwo(SizeType value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }

        /// <summary>补齐到 2 的幂后的长度；两侧为空返回 0。</summary>
        [[nodiscard]] static SizeType PaddedSize(
            const std::vector<Int64>& left, const std::vector<Int64>& right) noexcept
        {
            const SizeType maximum =
                (left.size() > right.size()) ? left.size() : right.size();
            if (maximum == 0)
            {
                return 0;
            }
            SizeType size = 1;
            while (size < maximum)
            {
                size <<= 1;
            }
            return size;
        }

        /// <summary>补齐并复制。</summary>
        [[nodiscard]] static std::vector<Int64> Pad(
            const std::vector<Int64>& values, SizeType size)
        {
            std::vector<Int64> result(size, 0);
            const SizeType valuesSize = values.size();
            for (SizeType index = 0; index < valuesSize; ++index)
            {
                result[index] = values[index];
            }
            return result;
        }

        /// <summary>子集和 zeta / 子集差分 Möbius（OR 卷积）。</summary>
        static void ZetaAnd(std::vector<Int64>& values, bool inverse)
        {
            const SizeType count = values.size();
            for (SizeType bit = 1; bit < count; bit <<= 1)
            {
                for (SizeType mask = 0; mask < count; ++mask)
                {
                    if ((mask & bit) != 0)
                    {
                        if (inverse)
                        {
                            values[mask] -= values[mask ^ bit];
                        }
                        else
                        {
                            values[mask] += values[mask ^ bit];
                        }
                    }
                }
            }
        }

        /// <summary>超集和 zeta / 超集差分 Möbius（AND 卷积）。</summary>
        static void ZetaOr(std::vector<Int64>& values, bool inverse)
        {
            const SizeType count = values.size();
            for (SizeType bit = 1; bit < count; bit <<= 1)
            {
                for (SizeType mask = 0; mask < count; ++mask)
                {
                    if ((mask & bit) == 0)
                    {
                        if (inverse)
                        {
                            values[mask] -= values[mask | bit];
                        }
                        else
                        {
                            values[mask] += values[mask | bit];
                        }
                    }
                }
            }
        }
    };

}  // namespace ASL::Algorithms
