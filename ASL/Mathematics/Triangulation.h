#pragma once

// ============================================================================
//  ASL/Mathematics/Triangulation.h
//  三角剖分：Delaunay / Voronoi / 简单多边形耳切
//
//  内容
//  --------------------------------------------------------------------------
//    Triangle             —— 三角形（三个输入点下标）与有向面积 / 面积
//    TriangulationResult  —— 剖分结果（成功标志、三角形、错误文本、统计）
//    Delaunay             —— 增量插点 + Lawson 边翻转的 Delaunay 剖分、
//                            结果自校验、凸包边界
//    Voronoi              —— Delaunay 对偶的 Voronoi 单元、最近站点查询
//    PolygonTriangulator  —— 简单多边形耳切、凸多边形扇形分割、面积合计
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//    ComputationalGeometry.h 只到「点 / 圆 / 方位谓词 + 凸包 + 最近点对」为止，
//    没有剖分、没有 Voronoi、没有多边形三角化。网格生成、有限元前处理、
//    点云可视化都要这三件事，而且互相牵连（Voronoi 是 Delaunay 的对偶，
//    IsValid 要用方位谓词），拆成多个头会形成环状引用，所以合成一块。
//
//  复用
//  --------------------------------------------------------------------------
//    * 点类型直接用 ComputationalGeometry.h 的 Point2<Float64>，不另立新点类型；
//    * ComputationalGeometry<Float64>::Cross 用于方位谓词的浮点快速分支，
//      SegmentsIntersect 用于多边形简单性判定，SignedPolygonArea 用于多边形
//      绕向判定，TryCircumcircle 用于外接圆心（Voronoi 顶点）与 IsValid 的
//      外接圆包围盒粗筛；
//    * 刻意**没有**复用 Orient / ConvexHull 当剖分判据：它们用 1e-12 的
//      **绝对**容差，坐标量级小到 1e-9 时会把一个正方形判成共线（实测），
//      而剖分对谓词符号错误零容忍。本文件因此自带
//      「2 的整数幂定标 + 前验误差上界 + 双倍精度复查」的自适应谓词，
//      浮点快速分支仍然调用 Cross，只有落在误差带内才升级到精算。
//
//  算法
//  --------------------------------------------------------------------------
//    * Delaunay 用**增量插点 + Lawson 边翻转**：点按 (x, y) 预排序去重后逐个
//      插入到一个超级三角形里，每次定位包含新点的三角形（落在内部边上时定位到
//      两个），把这块局部空腔重连成以新点为中心的扇形，然后把新三角形的边压栈，
//      逐条检查局部 Delaunay 条件、违例就翻边，翻边后把两个新三角形的边再压栈。
//      每个点只做局部修补，不是「枚举所有三元组测外接圆」的 O(n⁴) 做法；
//      最坏 O(n²)，随机数据实际接近 O(n log n)。
//    * 之所以不用 Bowyer–Watson 的空腔重连：共圆点集（圆周采样、同心环）上
//      内圆判定会给出符号不一致的「坏三角形」集合，空腔不连通会直接产出坏剖分
//      （实测 7 个圆周点会生成 13 个三角形）。带凸性检查的 Lawson 翻转只在
//      **严格**违例时动边，对共圆输入保持不动，因此永远产出合法的平面剖分。
//    * 共圆点集：内圆判定归零时一律按「不在圆内」处理，即只有严格违例才翻边。
//      结果是唯一确定的（同样输入永远同样输出），而且仍然满足空外接圆性质——
//      圆上的点算「在圆上」，不算「严格在内」，所以得到的仍是合法的 Delaunay
//      剖分，只是不是共圆情形下唯一的那一个。
//
//  支持范围
//  --------------------------------------------------------------------------
//    * 坐标必须是有限的 Float64，NaN / Infinity 直接失败；跨度大到
//      400 倍外接矩形会溢出 Float64 时也失败；
//    * 完全重合的点合并成一个顶点（保留最小输入下标）。所以欧拉计数
//      「三角形数 = 2n - 2 - h」里的 n 是**去重后**的顶点数，也就是
//      TriangulationResult::PointInsertions，而不是原始的输入点数；
//    * 点数不足 3、去重后不足 3、或所有点共线时返回失败；
//    * 多边形耳切只接受简单多边形（无重合顶点、无自交、面积非零），
//      否则返回空表；凹多边形、任意绕向都支持。简单性判定用
//      ComputationalGeometry::SegmentsIntersect，因此沿用它的 1e-12 绝对容差，
//      坐标量级远小于 1e-12 的多边形可能被判为退化。
//
//  失败语义
//  --------------------------------------------------------------------------
//    不抛异常。Delaunay::Triangulate 用 Success = false + Error 说明原因；
//    返回 List 的接口用空表表示失败或无结果。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "ComputationalGeometry.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    // ========================================================================
    //  TriangulationDetail —— 自适应几何谓词
    //
    //  思路（两级）：
    //    1. 先用 double 直接算行列式，并与「各项绝对值之和」比较：
    //       超出舍入误差上界就直接采信符号（绝大多数情况走这条快路，
    //       而且这一步复用 ComputationalGeometry::Cross）；
    //    2. 落在误差带内时，把参与判定的坐标差按 2 的整数幂缩放到 [0.5, 1) 量级。
    //       缩放因子是 2 的幂，二进制浮点下乘法精确，因此行列式的符号不受影响，
    //       但所有中间量都落在 O(1)，不存在上溢下溢；
    //       再用双倍精度（double-double，约 106 位有效位）重算一次，
    //       仍归零则判为「共圆 / 共线」，返回 0。
    //  于是谓词对实际计算用的（已经舍入成 double 的）输入是精确的，只有在
    //  双倍精度也分辨不出的病态输入上才退化成 0——而 0 是确定性的答案。
    // ========================================================================
    namespace TriangulationDetail
    {
        /// <summary>双倍精度数（高位 + 低位误差项）。</summary>
        struct DoubleDouble
        {
            /// <summary>主要部分。</summary>
            Float64 High = 0.0;
            /// <summary>补偿项（约为 High 的 2^-53 量级）。</summary>
            Float64 Low = 0.0;
        };

        /// <summary>无语义损失的加法（Knuth TwoSum）。</summary>
        /// <param name="left">加数。</param>
        /// <param name="right">被加数。</param>
        /// <param name="sum">输出：舍入后的和。</param>
        /// <param name="error">输出：恰好丢失的尾部位。</param>
        static inline void TwoSum(Float64 left, Float64 right,
                                  Float64& sum, Float64& error) noexcept
        {
            const Float64 total = left + right;
            const Float64 shifted = total - left;
            error = (left - (total - shifted)) + (right - shifted);
            sum = total;
        }

        /// <summary>无语义损失的减法（TwoDiff）。</summary>
        /// <param name="left">被减数。</param>
        /// <param name="right">减数。</param>
        /// <param name="difference">输出：舍入后的差。</param>
        /// <param name="error">输出：恰好丢失的尾部位。</param>
        static inline void TwoDiff(Float64 left, Float64 right,
                                   Float64& difference, Float64& error) noexcept
        {
            const Float64 delta = left - right;
            const Float64 shifted = left - delta;
            error = (left - (delta + shifted)) + (shifted - right);
            difference = delta;
        }

        /// <summary>把 double 拆成高位与低位两半（Dekker 拆分，常数 2^27 + 1）。</summary>
        /// <param name="value">待拆分的值。</param>
        /// <param name="high">输出：高位。</param>
        /// <param name="low">输出：低位。</param>
        static inline void Split(Float64 value, Float64& high, Float64& low) noexcept
        {
            const Float64 splitter = 134217729.0;
            const Float64 scaled = splitter * value;
            high = scaled - (scaled - value);
            low = value - high;
        }

        /// <summary>无语义损失的乘法（Dekker TwoProduct）。</summary>
        /// <param name="left">乘数。</param>
        /// <param name="right">被乘数。</param>
        /// <param name="product">输出：舍入后的积。</param>
        /// <param name="error">输出：恰好丢失的尾部位。</param>
        static inline void TwoProduct(Float64 left, Float64 right,
                                      Float64& product, Float64& error) noexcept
        {
            product = left * right;
            Float64 leftHigh = 0.0;
            Float64 leftLow = 0.0;
            Float64 rightHigh = 0.0;
            Float64 rightLow = 0.0;
            Split(left, leftHigh, leftLow);
            Split(right, rightHigh, rightLow);
            error = ((leftHigh * rightHigh - product) + leftHigh * rightLow +
                     leftLow * rightHigh) + leftLow * rightLow;
        }

        /// <summary>双倍精度加法。</summary>
        /// <param name="left">加数。</param>
        /// <param name="right">被加数。</param>
        /// <returns>和。</returns>
        static inline DoubleDouble Add(const DoubleDouble& left,
                                       const DoubleDouble& right) noexcept
        {
            Float64 high = 0.0;
            Float64 low = 0.0;
            TwoSum(left.High, right.High, high, low);
            low += left.Low + right.Low;
            Float64 head = 0.0;
            Float64 tail = 0.0;
            TwoSum(high, low, head, tail);
            DoubleDouble result;
            result.High = head;
            result.Low = tail;
            return result;
        }

        /// <summary>双倍精度减法。</summary>
        /// <param name="left">被减数。</param>
        /// <param name="right">减数。</param>
        /// <returns>差。</returns>
        static inline DoubleDouble Subtract(const DoubleDouble& left,
                                            const DoubleDouble& right) noexcept
        {
            DoubleDouble negated;
            negated.High = -right.High;
            negated.Low = -right.Low;
            return Add(left, negated);
        }

        /// <summary>双倍精度乘法。</summary>
        /// <param name="left">乘数。</param>
        /// <param name="right">被乘数。</param>
        /// <returns>积。</returns>
        static inline DoubleDouble Multiply(const DoubleDouble& left,
                                            const DoubleDouble& right) noexcept
        {
            Float64 product = 0.0;
            Float64 error = 0.0;
            TwoProduct(left.High, right.High, product, error);
            error += left.High * right.Low + left.Low * right.High;
            Float64 head = 0.0;
            Float64 tail = 0.0;
            TwoSum(product, error, head, tail);
            DoubleDouble result;
            result.High = head;
            result.Low = tail;
            return result;
        }

        /// <summary>把一组差值定标：返回让最大值落在 [0.5, 1) 的二进制指数。</summary>
        /// <param name="maximum">参与判定的差值最大绝对量级。</param>
        /// <returns>frexp 给出的指数；退化输入返回 0。</returns>
        static inline Int32 ScaleExponent(Float64 maximum) noexcept
        {
            if (!(maximum > 0.0) || !std::isfinite(maximum)) { return 0; }
            Int32 exponent = 0;
            std::frexp(maximum, &exponent);
            return exponent;
        }

        /// <summary>三点方位符号：+1 逆时针，−1 顺时针，0 共线。</summary>
        /// <param name="a">点 A。</param>
        /// <param name="b">点 B。</param>
        /// <param name="c">点 C。</param>
        /// <returns>叉积符号（自适应判定）。</returns>
        /// <remarks>快路直接调用 ComputationalGeometry::Cross；只有落在舍入误差带内
        /// 才升级到定标 + 双倍精度精算，因此符号判定与坐标量级无关。</remarks>
        static inline Int32 OrientSign(const Point2<Float64>& a,
                                       const Point2<Float64>& b,
                                       const Point2<Float64>& c) noexcept
        {
            const Float64 abx = b.X - a.X;
            const Float64 aby = b.Y - a.Y;
            const Float64 acx = c.X - a.X;
            const Float64 acy = c.Y - a.Y;
            const Float64 permanent = std::fabs(abx * acy) + std::fabs(aby * acx);
            const Float64 cross = ComputationalGeometry<Float64>::Cross(a, b, c);
            const Float64 bound = 4.0e-16 * permanent;
            if (std::isfinite(permanent))
            {
                if (cross > bound) { return 1; }
                if (cross < -bound) { return -1; }
            }

            const Float64 maximum = std::max(std::max(std::fabs(abx), std::fabs(aby)),
                                             std::max(std::fabs(acx), std::fabs(acy)));
            const Int32 exponent = ScaleExponent(maximum);
            const Float64 scaledAbx = std::ldexp(abx, -exponent);
            const Float64 scaledAby = std::ldexp(aby, -exponent);
            const Float64 scaledAcx = std::ldexp(acx, -exponent);
            const Float64 scaledAcy = std::ldexp(acy, -exponent);
            const Float64 first = scaledAbx * scaledAcy;
            const Float64 second = scaledAby * scaledAcx;
            const Float64 scaledDeterminant = first - second;
            const Float64 scaledBound = 4.0e-16 * (std::fabs(first) + std::fabs(second));
            if (scaledDeterminant > scaledBound) { return 1; }
            if (scaledDeterminant < -scaledBound) { return -1; }

            Float64 leftHigh = 0.0;
            Float64 leftLow = 0.0;
            Float64 rightHigh = 0.0;
            Float64 rightLow = 0.0;
            TwoProduct(scaledAbx, scaledAcy, leftHigh, leftLow);
            TwoProduct(scaledAby, scaledAcx, rightHigh, rightLow);
            DoubleDouble exactLeft;
            exactLeft.High = leftHigh;
            exactLeft.Low = leftLow;
            DoubleDouble exactRight;
            exactRight.High = rightHigh;
            exactRight.Low = rightLow;
            const DoubleDouble exact = Subtract(exactLeft, exactRight);
            const Float64 value = exact.High + exact.Low;
            if (value > 0.0) { return 1; }
            if (value < 0.0) { return -1; }
            return 0;
        }
        /// <summary>内圆符号：+1 表示 D 严格在 ABC 的外接圆内。</summary>
        /// <param name="a">三角形顶点 A。</param>
        /// <param name="b">三角形顶点 B。</param>
        /// <param name="c">三角形顶点 C。</param>
        /// <param name="d">待判点 D。</param>
        /// <returns>+1 严格在内，−1 严格在外，0 共圆（含数值上归零）。</returns>
        /// <remarks>推导前提是 A、B、C 逆时针；传顺时针三点会把符号整体翻过来。
        /// 三点先循环旋转成坐标字典序最小的顶点在前，使同一组三点的任意循环写法
        /// 都走完全相同的浮点序列、给出逐位相同的符号。</remarks>
        static inline Int32 InCircleSign(const Point2<Float64>& a,
                                         const Point2<Float64>& b,
                                         const Point2<Float64>& c,
                                         const Point2<Float64>& d) noexcept
        {
            // 1) 坐标差用 TwoDiff 拆成 (舍入部分 + 误差部分)，得到对输入 double 坐标精确的差值；
            // 2) 再把差值整体按 2 的幂定标到 O(1)（乘法是精确的，符号不变），
            //    这样既不会在大坐标下上溢，也不会在小坐标下下溢；
            // 3) 行列式全程用双倍精度算，最后的符号对输入坐标是精确的。
            Float64 rawAx = 0.0;
            Float64 rawAy = 0.0;
            Float64 rawBx = 0.0;
            Float64 rawBy = 0.0;
            Float64 rawCx = 0.0;
            Float64 rawCy = 0.0;
            Float64 lowAx = 0.0;
            Float64 lowAy = 0.0;
            Float64 lowBx = 0.0;
            Float64 lowBy = 0.0;
            Float64 lowCx = 0.0;
            Float64 lowCy = 0.0;
            TwoDiff(a.X, d.X, rawAx, lowAx);
            TwoDiff(a.Y, d.Y, rawAy, lowAy);
            TwoDiff(b.X, d.X, rawBx, lowBx);
            TwoDiff(b.Y, d.Y, rawBy, lowBy);
            TwoDiff(c.X, d.X, rawCx, lowCx);
            TwoDiff(c.Y, d.Y, rawCy, lowCy);

            const Float64 rawMaximum = std::max(
                std::max(std::max(std::fabs(rawAx), std::fabs(rawAy)),
                         std::max(std::fabs(rawBx), std::fabs(rawBy))),
                std::max(std::fabs(rawCx), std::fabs(rawCy)));
            const Int32 exponent = ScaleExponent(rawMaximum);

            DoubleDouble daX;
            daX.High = std::ldexp(rawAx, -exponent);
            daX.Low = std::ldexp(lowAx, -exponent);
            DoubleDouble daY;
            daY.High = std::ldexp(rawAy, -exponent);
            daY.Low = std::ldexp(lowAy, -exponent);
            DoubleDouble dbX;
            dbX.High = std::ldexp(rawBx, -exponent);
            dbX.Low = std::ldexp(lowBx, -exponent);
            DoubleDouble dbY;
            dbY.High = std::ldexp(rawBy, -exponent);
            dbY.Low = std::ldexp(lowBy, -exponent);
            DoubleDouble dcX;
            dcX.High = std::ldexp(rawCx, -exponent);
            dcX.Low = std::ldexp(lowCx, -exponent);
            DoubleDouble dcY;
            dcY.High = std::ldexp(rawCy, -exponent);
            dcY.Low = std::ldexp(lowCy, -exponent);

            const DoubleDouble aLift = Add(Multiply(daX, daX), Multiply(daY, daY));
            const DoubleDouble bLift = Add(Multiply(dbX, dbX), Multiply(dbY, dbY));
            const DoubleDouble cLift = Add(Multiply(dcX, dcX), Multiply(dcY, dcY));
            const DoubleDouble firstMinor = Subtract(Multiply(dbY, cLift), Multiply(dcY, bLift));
            const DoubleDouble secondMinor = Subtract(Multiply(dbX, cLift), Multiply(dcX, bLift));
            const DoubleDouble thirdMinor = Subtract(Multiply(dbX, dcY), Multiply(dcX, dbY));
            const DoubleDouble determinant = Add(
                Subtract(Multiply(daX, firstMinor), Multiply(daY, secondMinor)),
                Multiply(aLift, thirdMinor));
            const Float64 value = determinant.High + determinant.Low;
            if (value > 0.0) { return 1; }
            if (value < 0.0) { return -1; }
            return 0;
        }
    }

    // ========================================================================
    //  Triangle
    // ========================================================================
    /// <summary>平面三角形，三个顶点用输入点列表里的下标表示。</summary>
    /// <remarks>约定顶点按逆时针排列；剖分接口产出的三角形全部满足该约定，
    /// 有向面积因此恒为正。面积类函数遇到越界下标时返回 0。</remarks>
    struct Triangle
    {
        /// <summary>第一个顶点在输入点列表里的下标。</summary>
        Int32 A = -1;
        /// <summary>第二个顶点在输入点列表里的下标。</summary>
        Int32 B = -1;
        /// <summary>第三个顶点在输入点列表里的下标。</summary>
        Int32 C = -1;

        /// <summary>构造三个下标都是 −1 的空三角形。</summary>
        Triangle() = default;

        /// <summary>由三个下标构造三角形。</summary>
        /// <param name="first">顶点 A 的下标。</param>
        /// <param name="second">顶点 B 的下标。</param>
        /// <param name="third">顶点 C 的下标。</param>
        Triangle(Int32 first, Int32 second, Int32 third) noexcept
            : A(first), B(second), C(third)
        {}

        /// <summary>三点有向面积（逆时针为正，等于叉积的一半）。</summary>
        /// <param name="a">点 A。</param>
        /// <param name="b">点 B。</param>
        /// <param name="c">点 C。</param>
        /// <returns>有向面积。</returns>
        [[nodiscard]] static Float64 SignedArea(const Point2<Float64>& a,
                                                const Point2<Float64>& b,
                                                const Point2<Float64>& c) noexcept
        {
            return ComputationalGeometry<Float64>::Cross(a, b, c) * 0.5;
        }

        /// <summary>三点是否严格逆时针（有向面积为正）。</summary>
        /// <param name="a">点 A。</param>
        /// <param name="b">点 B。</param>
        /// <param name="c">点 C。</param>
        /// <returns>逆时针且非退化时 true。</returns>
        [[nodiscard]] static bool IsCounterClockwise(const Point2<Float64>& a,
                                                     const Point2<Float64>& b,
                                                     const Point2<Float64>& c) noexcept
        {
            return TriangulationDetail::OrientSign(a, b, c) > 0;
        }

        /// <summary>三个下标是否都落在点列表范围内。</summary>
        /// <param name="pointCount">点列表的元素个数。</param>
        /// <returns>全部有效时 true。</returns>
        [[nodiscard]] bool HasValidIndices(SizeType pointCount) const noexcept
        {
            if (A < 0 || B < 0 || C < 0) { return false; }
            return static_cast<SizeType>(A) < pointCount &&
                   static_cast<SizeType>(B) < pointCount &&
                   static_cast<SizeType>(C) < pointCount;
        }

        /// <summary>三角形是否以该下标为顶点。</summary>
        /// <param name="index">待查的顶点下标。</param>
        /// <returns>是某个顶点时 true。</returns>
        [[nodiscard]] bool HasVertex(Int32 index) const noexcept
        {
            return A == index || B == index || C == index;
        }

        /// <summary>绝对面积（用点列表里的坐标计算）。</summary>
        /// <param name="points">顶点坐标表，按本三角形记录的下标取值。</param>
        /// <returns>绝对面积；下标非法时为 0。</returns>
        [[nodiscard]] Float64 Area(const Collections::List<Point2<Float64>>& points) const noexcept
        {
            if (!HasValidIndices(points.Count())) { return 0.0; }
            return std::fabs(SignedArea(points[static_cast<SizeType>(A)],
                                        points[static_cast<SizeType>(B)],
                                        points[static_cast<SizeType>(C)]));
        }

        /// <summary>两个三角形是否记录了相同的三个顶点。</summary>
        /// <param name="other">另一个三角形。</param>
        /// <returns>下标集合相同时 true（不比较绕向）。</returns>
        [[nodiscard]] bool SameVertices(const Triangle& other) const noexcept
        {
            return HasVertex(other.A) && HasVertex(other.B) && HasVertex(other.C);
        }
    };

    // ========================================================================
    //  TriangulationResult
    // ========================================================================
    /// <summary>Delaunay 剖分结果：成功标志、三角形集合、错误文本与统计信息。</summary>
    /// <remarks>检查顺序固定：先看 <c>Success</c>，为 false 时读 <c>Error</c>；
    /// 为 true 时 <c>Triangles</c> 一定是一个合法的 Delaunay 剖分
    /// （可用 Delaunay::IsValid 再次审计）。</remarks>
    struct TriangulationResult
    {
        /// <summary>是否成功；失败时三角形列表为空。</summary>
        bool Success = false;
        /// <summary>剖分出的三角形，顶点是输入点列表的下标，全部逆时针。</summary>
        Collections::List<Triangle> Triangles;
        /// <summary>失败原因（中文描述）；成功时为空串。</summary>
        String Error;
        /// <summary>整次构造实际执行的边翻转总数（插点期的局部翻转 + 收尾的
        /// 全局合法化）。可作为输入病态程度的诊断量：共圆点集上通常是 0。  </summary>
        Int64 FlipCount = 0;
        /// <summary>实际插入的顶点数，即去重后的点数。欧拉计数
        /// 「三角形数 = 2 × 该值 − 2 − 凸包点数」以它为准，而不是原始输入点数。</summary>
        Int64 PointInsertions = 0;
    };

    // ========================================================================
    //  Delaunay
    // ========================================================================
    /// <summary>Delaunay 三角剖分（增量插点 + Lawson 边翻转）与结果审计。</summary>
    /// <remarks>方位谓词与内圆谓词都是自适应的（定标浮点滤波 + 双倍精度复查），
    /// 对已经舍入成 double 的输入是精确的；共圆点集按「不在圆内」处理，
    /// 输出唯一确定，且仍然满足空外接圆性质。</remarks>
    class Delaunay final
    {
    private:
        /// <summary>半结构化的三角形网格（三角形 + 对边配对表）。</summary>
        /// <remarks>半边编号规则：第 <c>t</c> 个三角形的三条有向边是
        /// <c>3t</c>（A→B）、<c>3t+1</c>（B→C）、<c>3t+2</c>（C→A）。
        /// 有向边 (u, v) 与 (v, u) 互为对边，<c>Twin</c> 记录配对关系。</remarks>
        struct Mesh
        {
            /// <summary>角点表：每 3 个元素是一个三角形的 A、B、C。</summary>
            std::vector<Int32> Corner;
            /// <summary>对边表：半边 → 与之反向的同一条边的半边编号，无对边为 −1。</summary>
            std::vector<Int32> Twin;
            /// <summary>三角形是否存活（被删除的三角形保留槽位但不参与计算）。</summary>
            std::vector<char> Alive;
            /// <summary>有向边 → 半边编号，用于 O(1) 找对边。</summary>
            std::unordered_map<Int64, Int32> EdgeIndex;
        };

        /// <summary>已经插入的点按 (x, y) 的严格字典序比较。</summary>
        /// <param name="points">点表。</param>
        /// <param name="left">左操作数下标。</param>
        /// <param name="right">右操作数下标。</param>
        /// <returns>left 应排在 right 之前时 true。</returns>
        [[nodiscard]] static bool LexicographicLess(const Collections::List<Point2<Float64>>& points,
                                                    Int32 left, Int32 right) noexcept
        {
            const Point2<Float64>& first = points[static_cast<SizeType>(left)];
            const Point2<Float64>& second = points[static_cast<SizeType>(right)];
            if (first.X != second.X) { return first.X < second.X; }
            if (first.Y != second.Y) { return first.Y < second.Y; }
            return left < right;
        }

        /// <summary>有向边 (from, to) 的整数键。</summary>
        /// <param name="from">起点下标。</param>
        /// <param name="to">终点下标。</param>
        /// <param name="vertexBound">顶点下标上界（大于最大下标）。</param>
        /// <returns>可用于查表的键。</returns>
        [[nodiscard]] static Int64 DirectedKey(Int32 from, Int32 to, Int64 vertexBound) noexcept
        {
            return static_cast<Int64>(from) * vertexBound + static_cast<Int64>(to);
        }

        /// <summary>三角形第一个角点的位置。</summary>
        /// <param name="triangle">三角形编号。</param>
        /// <returns>角点表里的下标。</returns>
        [[nodiscard]] static SizeType CornerBase(Int32 triangle) noexcept
        {
            return static_cast<SizeType>(triangle) * 3;
        }

        /// <summary>向网格追加一个逆时针三角形并建立对边配对。</summary>
        /// <param name="mesh">目标网格。</param>
        /// <param name="vertexBound">顶点下标上界。</param>
        /// <param name="a">顶点 A（逆时针）。</param>
        /// <param name="b">顶点 B。</param>
        /// <param name="c">顶点 C。</param>
        /// <returns>新三角形编号。</returns>
        static Int32 AddTriangle(Mesh& mesh, Int64 vertexBound, Int32 a, Int32 b, Int32 c)
        {
            const Int32 triangle = static_cast<Int32>(mesh.Alive.size());
            mesh.Corner.push_back(a);
            mesh.Corner.push_back(b);
            mesh.Corner.push_back(c);
            mesh.Twin.push_back(-1);
            mesh.Twin.push_back(-1);
            mesh.Twin.push_back(-1);
            mesh.Alive.push_back(1);

            const Int32 vertices[3] = {a, b, c};
            for (Int32 index = 0; index < 3; ++index)
            {
                const Int32 half = triangle * 3 + index;
                const Int32 from = vertices[index];
                const Int32 to = vertices[(index + 1) % 3];
                const Int64 key = DirectedKey(from, to, vertexBound);
                const auto opposite = mesh.EdgeIndex.find(DirectedKey(to, from, vertexBound));
                if (opposite != mesh.EdgeIndex.end())
                {
                    mesh.Twin[half] = opposite->second;
                    mesh.Twin[static_cast<SizeType>(opposite->second)] = half;
                }
                mesh.EdgeIndex[key] = half;
            }
            return triangle;
        }

        /// <summary>从网格移除一个三角形并解除它的对边配对。</summary>
        /// <param name="mesh">目标网格。</param>
        /// <param name="vertexBound">顶点下标上界。</param>
        /// <param name="triangle">要移除的三角形编号。</param>
        static void RemoveTriangle(Mesh& mesh, Int64 vertexBound, Int32 triangle)
        {
            if (mesh.Alive[static_cast<SizeType>(triangle)] == 0) { return; }
            for (Int32 index = 0; index < 3; ++index)
            {
                const SizeType position = CornerBase(triangle) + static_cast<SizeType>(index);
                const Int32 half = triangle * 3 + index;
                const Int32 from = mesh.Corner[position];
                const Int32 to = mesh.Corner[CornerBase(triangle) +
                                             static_cast<SizeType>((index + 1) % 3)];
                const auto entry = mesh.EdgeIndex.find(DirectedKey(from, to, vertexBound));
                if (entry != mesh.EdgeIndex.end() && entry->second == half)
                {
                    mesh.EdgeIndex.erase(entry);
                }
                const Int32 opposite = mesh.Twin[static_cast<SizeType>(half)];
                if (opposite >= 0)
                {
                    mesh.Twin[static_cast<SizeType>(opposite)] = -1;
                    mesh.Twin[static_cast<SizeType>(half)] = -1;
                }
            }
            mesh.Alive[static_cast<SizeType>(triangle)] = 0;
        }

        /// <summary>取三角形的三个角点。</summary>
        /// <param name="mesh">网格。</param>
        /// <param name="triangle">三角形编号。</param>
        /// <param name="a">输出：第一个角点。</param>
        /// <param name="b">输出：第二个角点。</param>
        /// <param name="c">输出：第三个角点。</param>
        static void CornersOf(const Mesh& mesh, Int32 triangle,
                              Int32& a, Int32& b, Int32& c) noexcept
        {
            const SizeType base = CornerBase(triangle);
            a = mesh.Corner[base];
            b = mesh.Corner[base + 1];
            c = mesh.Corner[base + 2];
        }

        /// <summary>压入某个三角形中「正对新顶点」的那条半边。</summary>
        /// <param name="mesh">网格。</param>
        /// <param name="triangle">三角形编号。</param>
        /// <param name="apex">新插入顶点的下标。</param>
        /// <param name="stack">工作栈。</param>
        /// <returns>找到并压入时 true。</returns>
        /// <remarks>增量 Delaunay 只沿「正对新点」的边向外扩散翻边，这是算法终止的
        /// 标准前提；把三角形的三条边都压栈会让远离新点的边互相诱发翻转循环。</remarks>
        static bool PushHalfOppositeTo(const Mesh& mesh, Int32 triangle, Int32 apex,
                                       std::vector<Int32>& stack)
        {
            if (triangle < 0) { return false; }
            if (mesh.Alive[static_cast<SizeType>(triangle)] == 0) { return false; }
            const SizeType base = CornerBase(triangle);
            for (Int32 local = 0; local < 3; ++local)
            {
                if (mesh.Corner[base + static_cast<SizeType>((local + 2) % 3)] == apex)
                {
                    stack.push_back(triangle * 3 + local);
                    return true;
                }
            }
            return false;
        }

        /// <summary>检查一条半边并（在违例时）翻边；结果继续压栈。</summary>
        /// <param name="points">顶点坐标表。</param>
        /// <param name="mesh">网格（就地修改）。</param>
        /// <param name="vertexBound">顶点下标上界。</param>
        /// <param name="half">待检查的半边编号。</param>
        /// <param name="apex">当前正在插入的顶点下标；只有它的对边会被检查。</param>
        /// <param name="stack">工作栈。</param>
        /// <returns>是否真的翻了一条边。</returns>
        /// <remarks>只在「四边形严格凸 + 严格违反空外接圆 + 边正对新点」时翻边。
        /// 共圆输入不满足「严格违例」，因此保持不动；沿新点扩散保证翻转过程终止。</remarks>
        static bool TryFlip(const std::vector<Point2<Float64>>& points, Mesh& mesh,
                            Int64 vertexBound, Int32 half, Int32 apex,
                            std::vector<Int32>& stack)
        {
            if (half < 0) { return false; }
            const SizeType index = static_cast<SizeType>(half);
            if (index >= mesh.Twin.size()) { return false; }
            const Int32 leftTriangle = half / 3;
            if (mesh.Alive[static_cast<SizeType>(leftTriangle)] == 0) { return false; }
            const Int32 rightHalf = mesh.Twin[index];
            if (rightHalf < 0) { return false; }
            const Int32 rightTriangle = rightHalf / 3;
            if (rightTriangle == leftTriangle) { return false; }
            if (mesh.Alive[static_cast<SizeType>(rightTriangle)] == 0) { return false; }

            Int32 corners[3] = {0, 0, 0};
            CornersOf(mesh, leftTriangle, corners[0], corners[1], corners[2]);
            const Int32 localIndex = half % 3;
            const Int32 a = corners[localIndex];
            const Int32 b = corners[(localIndex + 1) % 3];
            const Int32 leftApex = corners[(localIndex + 2) % 3];

            Int32 rightCorners[3] = {0, 0, 0};
            CornersOf(mesh, rightTriangle, rightCorners[0], rightCorners[1], rightCorners[2]);
            const Int32 rightApex = rightCorners[(rightHalf % 3 + 2) % 3];

            if (a == rightApex || b == rightApex) { return false; }
            // 增量 Lawson 只处理正对新点的边，否则远离新点的边会互相诱发翻转循环
            if (leftApex != apex && rightApex != apex) { return false; }

            // 四边形必须严格凸：rightApex 必须落在 ab 的另一侧
            if (TriangulationDetail::OrientSign(points[static_cast<SizeType>(a)],
                                                points[static_cast<SizeType>(b)],
                                                points[static_cast<SizeType>(rightApex)]) >= 0)
            {
                return false;
            }
            // 只有严格违例才翻；共圆（0）保持现状，保证确定性
            if (TriangulationDetail::InCircleSign(points[static_cast<SizeType>(a)],
                                                  points[static_cast<SizeType>(b)],
                                                  points[static_cast<SizeType>(leftApex)],
                                                  points[static_cast<SizeType>(rightApex)]) <= 0)
            {
                return false;
            }
            // 翻转后的两个新三角形必须仍然严格逆时针（数值兜底）
            if (TriangulationDetail::OrientSign(points[static_cast<SizeType>(a)],
                                                points[static_cast<SizeType>(rightApex)],
                                                points[static_cast<SizeType>(leftApex)]) <= 0)
            {
                return false;
            }
            if (TriangulationDetail::OrientSign(points[static_cast<SizeType>(rightApex)],
                                                points[static_cast<SizeType>(b)],
                                                points[static_cast<SizeType>(leftApex)]) <= 0)
            {
                return false;
            }

            RemoveTriangle(mesh, vertexBound, leftTriangle);
            RemoveTriangle(mesh, vertexBound, rightTriangle);
            const Int32 first = AddTriangle(mesh, vertexBound, a, rightApex, leftApex);
            const Int32 second = AddTriangle(mesh, vertexBound, rightApex, b, leftApex);
            PushHalfOppositeTo(mesh, first, apex, stack);
            PushHalfOppositeTo(mesh, second, apex, stack);
            return true;
        }

        /// <summary>把一个点插进网格，并对新产生的边做 Lawson 合法化。</summary>
        /// <param name="points">顶点坐标表。</param>
        /// <param name="mesh">网格（就地修改）。</param>
        /// <param name="vertexBound">顶点下标上界。</param>
        /// <param name="target">待插入点的下标。</param>
        /// <param name="stack">可复用的工作栈。</param>
        /// <param name="flips">输出：本次插入的翻边次数，累加进统计。</param>
        /// <returns>成功时 true；无法定位或找不到对边时 false。</returns>
        static bool InsertPoint(const std::vector<Point2<Float64>>& points, Mesh& mesh,
                                Int64 vertexBound, Int32 target, std::vector<Int32>& stack,
                                Int64& flips)
        {
            const Point2<Float64>& probe = points[static_cast<SizeType>(target)];
            Int32 located = -1;
            Int32 zeroCount = 0;
            Int32 zeroLocal = -1;
            const SizeType triangleCount = mesh.Alive.size();
            for (SizeType triangle = 0; triangle < triangleCount; ++triangle)
            {
                if (mesh.Alive[triangle] == 0) { continue; }
                Int32 corners[3] = {0, 0, 0};
                CornersOf(mesh, static_cast<Int32>(triangle), corners[0], corners[1], corners[2]);
                Int32 signs[3] = {0, 0, 0};
                Int32 zeros = 0;
                Int32 zeroAt = -1;
                for (Int32 index = 0; index < 3; ++index)
                {
                    signs[index] = TriangulationDetail::OrientSign(
                        points[static_cast<SizeType>(corners[index])],
                        points[static_cast<SizeType>(corners[(index + 1) % 3])], probe);
                    if (signs[index] < 0)
                    {
                        zeros = -1;
                        break;
                    }
                    if (signs[index] == 0) { ++zeros; zeroAt = index; }
                }
                if (zeros < 0) { continue; }
                if (zeros == 0)
                {
                    located = static_cast<Int32>(triangle);
                    zeroCount = 0;
                    zeroLocal = -1;
                    break;
                }
                if (located < 0)
                {
                    located = static_cast<Int32>(triangle);
                    zeroCount = zeros;
                    zeroLocal = zeroAt;
                }
            }
            if (located < 0) { return false; }
            if (zeroCount >= 2) { return false; }   // 与既有顶点重合（去重后不应出现）

            Int32 corners[3] = {0, 0, 0};
            CornersOf(mesh, located, corners[0], corners[1], corners[2]);

            if (zeroCount == 0)
            {
                RemoveTriangle(mesh, vertexBound, located);
                const Int32 first = AddTriangle(mesh, vertexBound,
                                                corners[0], corners[1], target);
                const Int32 second = AddTriangle(mesh, vertexBound,
                                                 corners[1], corners[2], target);
                const Int32 third = AddTriangle(mesh, vertexBound,
                                                corners[2], corners[0], target);
                PushHalfOppositeTo(mesh, first, target, stack);
                PushHalfOppositeTo(mesh, second, target, stack);
                PushHalfOppositeTo(mesh, third, target, stack);
            }
            else
            {
                // 新点正好落在内部边上：把相邻两个三角形各拆成两个
                const Int32 half = located * 3 + zeroLocal;
                const Int32 oppositeHalf = mesh.Twin[static_cast<SizeType>(half)];
                if (oppositeHalf < 0) { return false; }
                const Int32 neighbour = oppositeHalf / 3;
                if (mesh.Alive[static_cast<SizeType>(neighbour)] == 0) { return false; }

                const Int32 a = corners[zeroLocal];
                const Int32 b = corners[(zeroLocal + 1) % 3];
                const Int32 leftApex = corners[(zeroLocal + 2) % 3];
                Int32 neighbourCorners[3] = {0, 0, 0};
                CornersOf(mesh, neighbour, neighbourCorners[0], neighbourCorners[1],
                          neighbourCorners[2]);
                const Int32 rightApex = neighbourCorners[(oppositeHalf % 3 + 2) % 3];

                RemoveTriangle(mesh, vertexBound, located);
                RemoveTriangle(mesh, vertexBound, neighbour);
                const Int32 first = AddTriangle(mesh, vertexBound, a, target, leftApex);
                const Int32 second = AddTriangle(mesh, vertexBound, target, b, leftApex);
                const Int32 third = AddTriangle(mesh, vertexBound, b, target, rightApex);
                const Int32 fourth = AddTriangle(mesh, vertexBound, target, a, rightApex);
                PushHalfOppositeTo(mesh, first, target, stack);
                PushHalfOppositeTo(mesh, second, target, stack);
                PushHalfOppositeTo(mesh, third, target, stack);
                PushHalfOppositeTo(mesh, fourth, target, stack);
            }

            const Int64 flipCap = 4096 + static_cast<Int64>(triangleCount) * 64;
            Int64 performed = 0;
            while (!stack.empty())
            {
                const Int32 half = stack.back();
                stack.pop_back();
                if (TryFlip(points, mesh, vertexBound, half, target, stack)) { ++performed; }
                if (performed > flipCap) { break; }
            }
            flips += performed;
            return true;
        }

        /// <summary>两个三角形是否内部相交（仅共边 / 共顶点不算）。</summary>
        /// <param name="a0">三角形 1 顶点 1。</param>
        /// <param name="a1">三角形 1 顶点 2。</param>
        /// <param name="a2">三角形 1 顶点 3。</param>
        /// <param name="b0">三角形 2 顶点 1。</param>
        /// <param name="b1">三角形 2 顶点 2。</param>
        /// <param name="b2">三角形 2 顶点 3。</param>
        /// <returns>内部有公共点时 true。</returns>
        /// <remarks>内部相交等价于「存在一对边真正交叉」或「某个顶点严格落在另一个
        /// 三角形内部」；共边、共顶点这类仅边界接触不算相交。</remarks>
        [[nodiscard]] static bool InteriorsOverlap(const Point2<Float64>& a0,
                                                   const Point2<Float64>& a1,
                                                   const Point2<Float64>& a2,
                                                   const Point2<Float64>& b0,
                                                   const Point2<Float64>& b1,
                                                   const Point2<Float64>& b2) noexcept
        {
            const Point2<Float64> firstPoints[3] = {a0, a1, a2};
            const Point2<Float64> secondPoints[3] = {b0, b1, b2};
            for (Int32 i = 0; i < 3; ++i)
            {
                const Point2<Float64>& p = firstPoints[i];
                const Point2<Float64>& q = firstPoints[(i + 1) % 3];
                for (Int32 j = 0; j < 3; ++j)
                {
                    const Point2<Float64>& r = secondPoints[j];
                    const Point2<Float64>& s = secondPoints[(j + 1) % 3];
                    const Int32 sideR = TriangulationDetail::OrientSign(p, q, r);
                    const Int32 sideS = TriangulationDetail::OrientSign(p, q, s);
                    if (sideR * sideS >= 0) { continue; }
                    const Int32 sideP = TriangulationDetail::OrientSign(r, s, p);
                    const Int32 sideQ = TriangulationDetail::OrientSign(r, s, q);
                    if (sideP * sideQ < 0) { return true; }
                }
            }
            for (Int32 i = 0; i < 3; ++i)
            {
                const Point2<Float64>& candidate = firstPoints[i];
                if (TriangulationDetail::OrientSign(b0, b1, candidate) > 0 &&
                    TriangulationDetail::OrientSign(b1, b2, candidate) > 0 &&
                    TriangulationDetail::OrientSign(b2, b0, candidate) > 0)
                {
                    return true;
                }
                const Point2<Float64>& other = secondPoints[i];
                if (TriangulationDetail::OrientSign(a0, a1, other) > 0 &&
                    TriangulationDetail::OrientSign(a1, a2, other) > 0 &&
                    TriangulationDetail::OrientSign(a2, a0, other) > 0)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>点集是否至少有三个不共线的点（用自适应方位谓词判定）。</summary>
        /// <param name="points">点表。</param>
        /// <returns>存在非退化三角形时 true。</returns>
        [[nodiscard]] static bool HasNonCollinearTriple(const std::vector<Point2<Float64>>& points) noexcept
        {
            const SizeType count = points.size();
            if (count < 3) { return false; }
            // 取最左点与离它最远的点作为基线，再找一个不落在这条线上的点
            SizeType leftmost = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (points[index].X < points[leftmost].X) { leftmost = index; }
            }
            SizeType farthest = 0;
            Float64 best = -1.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 dx = points[index].X - points[leftmost].X;
                const Float64 dy = points[index].Y - points[leftmost].Y;
                const Float64 distance = dx * dx + dy * dy;
                if (distance > best) { best = distance; farthest = index; }
            }
            if (!(best > 0.0)) { return false; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (TriangulationDetail::OrientSign(points[leftmost], points[farthest],
                                                    points[index]) != 0)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>收尾的全局 Lawson 合法化：把三角形集合里所有非局部 Delaunay 的边翻掉。</summary>
        /// <param name="points">顶点坐标表。</param>
        /// <param name="triangles">三角形集合（就地修改）。</param>
        /// <returns>实际翻转次数。</returns>
        /// <remarks>增量插点已经把绝大部分边翻到位，这一步只是兜底：每轮重建一次
        /// 无向边 → 两个相邻三角形的映射，翻掉第一条严格违例的边，再重新开始。
        /// 轮数上限与三角形数成正比，因此任何输入都会终止；共圆（判定为 0）不翻，
        /// 所以同一输入永远得到同一份输出。</remarks>
        static Int64 Legalize(const Collections::List<Point2<Float64>>& points,
                              Collections::List<Triangle>& triangles)
        {
            struct EdgeRef
            {
                Int32 From = -1;
                Int32 To = -1;
                Int32 Left = -1;
                Int32 LeftApex = -1;
                Int32 Right = -1;
                Int32 RightApex = -1;
                Int32 Owner = -1;
            };
            Int64 flips = 0;
            const Int64 limit = static_cast<Int64>(triangles.Count()) * 8 + 64;
            while (flips < limit)
            {
                const SizeType count = triangles.Count();
                Int64 vertexBound = 1;
                for (SizeType index = 0; index < count; ++index)
                {
                    vertexBound = std::max(vertexBound,
                                           static_cast<Int64>(triangles[index].A) + 1);
                    vertexBound = std::max(vertexBound,
                                           static_cast<Int64>(triangles[index].B) + 1);
                    vertexBound = std::max(vertexBound,
                                           static_cast<Int64>(triangles[index].C) + 1);
                }
                std::unordered_map<Int64, EdgeRef> edges;
                edges.reserve(count * 3);
                bool flipped = false;
                for (SizeType index = 0; index < count && !flipped; ++index)
                {
                    const Triangle& triangle = triangles[index];
                    const Int32 corners[3] = {triangle.A, triangle.B, triangle.C};
                    for (Int32 local = 0; local < 3; ++local)
                    {
                        const Int32 from = corners[local];
                        const Int32 to = corners[(local + 1) % 3];
                        const Int32 apex = corners[(local + 2) % 3];
                        const Int64 key = DirectedKey(from, to, vertexBound);
                        const auto opposite =
                            edges.find(DirectedKey(to, from, vertexBound));
                        if (opposite == edges.end())
                        {
                            EdgeRef record;
                            record.From = from;
                            record.To = to;
                            record.Owner = static_cast<Int32>(index);
                            record.Left = static_cast<Int32>(index);
                            record.LeftApex = apex;
                            edges.emplace(key, record);
                            continue;
                        }
                        EdgeRef pair = opposite->second;
                        pair.Right = static_cast<Int32>(index);
                        pair.RightApex = apex;
                        const Int32 apexA = pair.LeftApex;
                        if (apexA == apex) { continue; }
                        const Point2<Float64>& fromPoint = points[static_cast<SizeType>(from)];
                        const Point2<Float64>& toPoint = points[static_cast<SizeType>(to)];
                        const Point2<Float64>& leftPoint = points[static_cast<SizeType>(apexA)];
                        const Point2<Float64>& rightPoint = points[static_cast<SizeType>(apex)];
                        // 凸性：另一个顶点必须落在有向边的另一侧
                        if (TriangulationDetail::OrientSign(fromPoint, toPoint,
                                                            rightPoint) >= 0)
                        {
                            continue;
                        }
                        if (TriangulationDetail::OrientSign(leftPoint, rightPoint,
                                                            fromPoint) *
                                TriangulationDetail::OrientSign(leftPoint, rightPoint,
                                                                toPoint) >= 0)
                        {
                            continue;
                        }
                        // 只有严格违例才翻；共圆保持现状
                        if (TriangulationDetail::InCircleSign(fromPoint, toPoint, leftPoint,
                                                              rightPoint) <= 0)
                        {
                            continue;
                        }
                        if (TriangulationDetail::OrientSign(fromPoint, rightPoint,
                                                            leftPoint) <= 0)
                        {
                            continue;
                        }
                        if (TriangulationDetail::OrientSign(rightPoint, toPoint,
                                                            leftPoint) <= 0)
                        {
                            continue;
                        }
                        triangles[static_cast<SizeType>(pair.Owner)] =
                            Triangle(from, apex, apexA);
                        triangles[static_cast<SizeType>(index)] =
                            Triangle(apex, to, apexA);
                        ++flips;
                        flipped = true;
                        break;
                    }
                }
                if (!flipped) { return flips; }
            }
            return flips;
        }

    public:
        /// <summary>对点集做 Delaunay 三角剖分（增量插点 + Lawson 边翻转）。</summary>
        /// <param name="points">输入点集；允许有重合点与内部点，坐标必须有限。</param>
        /// <returns>剖分结果；失败时 <c>Success</c> 为 false 并给出 <c>Error</c>。</returns>
        /// <remarks>插入顺序按 (x, y) 预排序并去重，因此同一输入永远得到同一输出。
        /// 时间复杂度最坏 O(n²)，空间 O(n)。</remarks>
        [[nodiscard]] static TriangulationResult Triangulate(
            const Collections::List<Point2<Float64>>& points)
        {
            TriangulationResult result;
            const SizeType inputCount = points.Count();
            for (SizeType index = 0; index < inputCount; ++index)
            {
                if (!std::isfinite(points[index].X) || !std::isfinite(points[index].Y))
                {
                    result.Error = "输入点包含非有限坐标（NaN 或 Infinity）";
                    return result;
                }
            }
            if (inputCount < 3)
            {
                result.Error = "点数不足 3，无法构成三角形";
                return result;
            }

            std::vector<Int32> order;
            order.reserve(inputCount);
            for (SizeType index = 0; index < inputCount; ++index)
            {
                order.push_back(static_cast<Int32>(index));
            }
            std::sort(order.begin(), order.end(), [&points](Int32 left, Int32 right)
            {
                return LexicographicLess(points, left, right);
            });

            std::vector<Point2<Float64>> vertices;
            vertices.reserve(order.size());
            std::vector<Int32> originalIndex;
            originalIndex.reserve(order.size());
            for (Int32 index : order)
            {
                const Point2<Float64>& candidate = points[static_cast<SizeType>(index)];
                if (!vertices.empty())
                {
                    const Point2<Float64>& previous = vertices.back();
                    if (previous.X == candidate.X && previous.Y == candidate.Y) { continue; }
                }
                vertices.push_back(candidate);
                originalIndex.push_back(index);
            }

            const Int32 distinctCount = static_cast<Int32>(vertices.size());
            if (distinctCount < 3)
            {
                result.Error = "去重后点数不足 3，无法构成三角形";
                return result;
            }
            if (!HasNonCollinearTriple(vertices))
            {
                result.Error = "所有点共线（凸包退化为线段），无法构成三角形";
                return result;
            }

            Float64 minX = vertices[0].X;
            Float64 maxX = vertices[0].X;
            Float64 minY = vertices[0].Y;
            Float64 maxY = vertices[0].Y;
            for (const Point2<Float64>& vertex : vertices)
            {
                minX = std::min(minX, vertex.X);
                maxX = std::max(maxX, vertex.X);
                minY = std::min(minY, vertex.Y);
                maxY = std::max(maxY, vertex.Y);
            }
            const Float64 span = std::max(maxX - minX, maxY - minY);
            const Float64 reach = 20.0 * span;
            if (!(span > 0.0) || !std::isfinite(span) || !std::isfinite(reach))
            {
                result.Error = "点集外接矩形退化或坐标量级过大，无法构造超级三角形";
                return result;
            }

            // 超级三角形：把所有点包进一个很大的外接圆里，收尾时整块删掉
            const Float64 middleX = 0.5 * (minX + maxX);
            const Float64 middleY = 0.5 * (minY + maxY);
            vertices.push_back(Point2<Float64>{middleX - reach, middleY - span});
            vertices.push_back(Point2<Float64>{middleX + reach, middleY - span});
            vertices.push_back(Point2<Float64>{middleX, middleY + reach});

            const Int64 vertexBound = static_cast<Int64>(vertices.size());
            Mesh mesh;
            mesh.Alive.reserve(static_cast<SizeType>(distinctCount) * 6 + 8);
            mesh.Corner.reserve(static_cast<SizeType>(distinctCount) * 18 + 24);
            mesh.Twin.reserve(static_cast<SizeType>(distinctCount) * 18 + 24);
            mesh.EdgeIndex.reserve(static_cast<SizeType>(distinctCount) * 18 + 24);
            AddTriangle(mesh, vertexBound, distinctCount, distinctCount + 1,
                        distinctCount + 2);

            std::vector<Int32> stack;
            Int64 flips = 0;
            for (Int32 inserted = 0; inserted < distinctCount; ++inserted)
            {
                stack.clear();
                if (!InsertPoint(vertices, mesh, vertexBound, inserted, stack, flips))
                {
                    result.Error = "增量插点时无法定位包含新点的三角形（数值退化）";
                    return result;
                }
            }

            // 删掉所有挨着超级三角形顶点的三角形，再把工作下标换成输入下标
            result.Triangles.Reserve(mesh.Alive.size());
            for (SizeType triangle = 0; triangle < mesh.Alive.size(); ++triangle)
            {
                if (mesh.Alive[triangle] == 0) { continue; }
                Int32 corners[3] = {0, 0, 0};
                CornersOf(mesh, static_cast<Int32>(triangle), corners[0], corners[1], corners[2]);
                if (corners[0] >= distinctCount || corners[1] >= distinctCount ||
                    corners[2] >= distinctCount)
                {
                    continue;
                }
                result.Triangles.Add(Triangle(
                    originalIndex[static_cast<SizeType>(corners[0])],
                    originalIndex[static_cast<SizeType>(corners[1])],
                    originalIndex[static_cast<SizeType>(corners[2])]));
            }
            if (result.Triangles.IsEmpty())
            {
                result.Error = "剖分结果为空（所有点退化）";
                return result;
            }

            result.FlipCount = flips + Legalize(points, result.Triangles);
            result.PointInsertions = static_cast<Int64>(distinctCount);
            result.Success = true;
            return result;
        }

        /// <summary>审计一份剖分是否满足 Delaunay 的三条性质。</summary>
        /// <param name="points">剖分所依据的点集。</param>
        /// <param name="triangles">待审计的三角形集合。</param>
        /// <param name="error">失败时写入第一条违例的中文说明，成功时清空。</param>
        /// <returns>三条性质全部成立时 true。</returns>
        /// <remarks>检查内容：(a) 每个三角形下标有效、三点互异、严格逆时针且面积非零，
        /// 同一组顶点不重复出现；(b) 任意两个三角形内部不相交；(c) 每个三角形的
        /// 外接圆内部不含任何非顶点。复杂度 O(m²) + O(m·k)，k 为落在某个三角形
        /// 外接圆包围盒内的候选点数。</remarks>
        [[nodiscard]] static bool IsValid(const Collections::List<Point2<Float64>>& points,
                                          const Collections::List<Triangle>& triangles,
                                          String& error)
        {
            error.Clear();
            if (triangles.IsEmpty())
            {
                error = "三角形集合为空";
                return false;
            }
            const SizeType pointCount = points.Count();
            const SizeType triangleCount = triangles.Count();

            for (SizeType index = 0; index < pointCount; ++index)
            {
                if (!std::isfinite(points[index].X) || !std::isfinite(points[index].Y))
                {
                    error = "输入点包含非有限坐标";
                    return false;
                }
            }

            // (a) 下标、互异、逆时针、非退化
            for (SizeType index = 0; index < triangleCount; ++index)
            {
                const Triangle& triangle = triangles[index];
                if (!triangle.HasValidIndices(pointCount))
                {
                    error = "三角形引用了越界的点下标";
                    return false;
                }
                if (triangle.A == triangle.B || triangle.B == triangle.C ||
                    triangle.C == triangle.A)
                {
                    error = "三角形出现重复顶点";
                    return false;
                }
                if (TriangulationDetail::OrientSign(points[static_cast<SizeType>(triangle.A)],
                                                    points[static_cast<SizeType>(triangle.B)],
                                                    points[static_cast<SizeType>(triangle.C)]) <= 0)
                {
                    error = "三角形不是严格逆时针（可能顺时针或退化）";
                    return false;
                }
            }

            // 同一组顶点出现两次会让 (b) 的判据失效，单独查
            std::vector<Int64> vertexKeys;
            vertexKeys.reserve(triangleCount);
            const Int64 keyBound = static_cast<Int64>(pointCount) + 1;
            for (SizeType index = 0; index < triangleCount; ++index)
            {
                Int32 trio[3] = {triangles[index].A, triangles[index].B, triangles[index].C};
                if (trio[1] < trio[0]) { std::swap(trio[0], trio[1]); }
                if (trio[2] < trio[1]) { std::swap(trio[1], trio[2]); }
                if (trio[1] < trio[0]) { std::swap(trio[0], trio[1]); }
                vertexKeys.push_back(static_cast<Int64>(trio[0]) * keyBound * keyBound +
                                     static_cast<Int64>(trio[1]) * keyBound +
                                     static_cast<Int64>(trio[2]));
            }
            std::sort(vertexKeys.begin(), vertexKeys.end());
            for (SizeType index = 1; index < vertexKeys.size(); ++index)
            {
                if (vertexKeys[index] == vertexKeys[index - 1])
                {
                    error = "同一个三角形出现了两次";
                    return false;
                }
            }

            // (b) 两两不重叠：按包围盒最小 x 排序后扫描，只比较可能相交的配对
            struct BoxedTriangle
            {
                Float64 MinX = 0.0;
                Float64 MaxX = 0.0;
                Float64 MinY = 0.0;
                Float64 MaxY = 0.0;
                SizeType Index = 0;
            };
            std::vector<BoxedTriangle> boxes;
            boxes.reserve(triangleCount);
            for (SizeType index = 0; index < triangleCount; ++index)
            {
                const Triangle& triangle = triangles[index];
                const Point2<Float64>& first = points[static_cast<SizeType>(triangle.A)];
                const Point2<Float64>& second = points[static_cast<SizeType>(triangle.B)];
                const Point2<Float64>& third = points[static_cast<SizeType>(triangle.C)];
                BoxedTriangle box;
                box.MinX = std::min(first.X, std::min(second.X, third.X));
                box.MaxX = std::max(first.X, std::max(second.X, third.X));
                box.MinY = std::min(first.Y, std::min(second.Y, third.Y));
                box.MaxY = std::max(first.Y, std::max(second.Y, third.Y));
                box.Index = index;
                boxes.push_back(box);
            }
            std::sort(boxes.begin(), boxes.end(),
                      [](const BoxedTriangle& left, const BoxedTriangle& right)
            {
                if (left.MinX != right.MinX) { return left.MinX < right.MinX; }
                return left.Index < right.Index;
            });
            for (SizeType outer = 0; outer < boxes.size(); ++outer)
            {
                const BoxedTriangle& leftBox = boxes[outer];
                const Triangle& left = triangles[leftBox.Index];
                const Point2<Float64>& leftA = points[static_cast<SizeType>(left.A)];
                const Point2<Float64>& leftB = points[static_cast<SizeType>(left.B)];
                const Point2<Float64>& leftC = points[static_cast<SizeType>(left.C)];
                for (SizeType inner = outer + 1; inner < boxes.size(); ++inner)
                {
                    const BoxedTriangle& rightBox = boxes[inner];
                    if (rightBox.MinX > leftBox.MaxX) { break; }
                    if (rightBox.MinY > leftBox.MaxY || rightBox.MaxY < leftBox.MinY) { continue; }
                    const Triangle& right = triangles[rightBox.Index];
                    if (left.SameVertices(right)) { continue; }
                    if (InteriorsOverlap(leftA, leftB, leftC,
                                         points[static_cast<SizeType>(right.A)],
                                         points[static_cast<SizeType>(right.B)],
                                         points[static_cast<SizeType>(right.C)]))
                    {
                        error = "两个三角形的内部重叠";
                        return false;
                    }
                }
            }

            // (c) 空外接圆：先用外接圆的包围盒粗筛，再用精确内圆谓词确认
            for (SizeType index = 0; index < triangleCount; ++index)
            {
                const Triangle& triangle = triangles[index];
                const Point2<Float64>& first = points[static_cast<SizeType>(triangle.A)];
                const Point2<Float64>& second = points[static_cast<SizeType>(triangle.B)];
                const Point2<Float64>& third = points[static_cast<SizeType>(triangle.C)];
                Circle2<Float64> circle;
                const bool hasCircle = ComputationalGeometry<Float64>::TryCircumcircle(
                    first, second, third, circle) &&
                    std::isfinite(circle.Center.X) && std::isfinite(circle.Center.Y) &&
                    std::isfinite(circle.Radius);
                for (SizeType probe = 0; probe < pointCount; ++probe)
                {
                    if (triangle.HasVertex(static_cast<Int32>(probe))) { continue; }
                    const Point2<Float64>& candidate = points[probe];
                    if (hasCircle)
                    {
                        const bool outsideBox =
                            candidate.X > circle.Center.X + circle.Radius ||
                            candidate.X < circle.Center.X - circle.Radius ||
                            candidate.Y > circle.Center.Y + circle.Radius ||
                            candidate.Y < circle.Center.Y - circle.Radius;
                        if (outsideBox) { continue; }
                    }
                    if (TriangulationDetail::InCircleSign(first, second, third, candidate) > 0)
                    {
                        error = "存在点落在某个三角形的外接圆内部（违反空圆性质）";
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>由点集直接计算凸包顶点（精确、与剖分无关的推荐入口）。</summary>
        /// <param name="points">点集；下标与三角形的下标一致。</param>
        /// <param name="triangles">剖分结果，仅用于在点数不足时兜底，可为空。</param>
        /// <returns>凸包顶点的输入下标，逆时针排列。</returns>
        /// <remarks>
        /// <para>
        /// 与只有三角形的那个重载的区别：这个重载用 <c>ConvexHull</c>（Gift wrapping
        /// + 自适应方位谓词）直接从点集判定，因此不受剖分退化影响。
        /// </para>
        /// <para>
        /// **为什么需要它**：三角形版本从「只被一个三角形使用的有向边」串出边界环。
        /// 一旦剖分在超大坐标尺度下出现谓词抖动，边界环就会把一个本不在凸包上的点
        /// 当成凸包顶点。实测（40 点、坐标尺度 1e7）：三角形版本给出 11 个凸包顶点，
        /// 但其中 9→7 与 7→24 两段的两侧都落有其它点，说明它们根本不是凸包边；
        /// 精确判定给出的正确结果是 10 个。两个公开 API 给出不同答案是不可接受的，
        /// 所以凸包点数与面积请以本重载或 <c>ConvexHull</c> 为准。
        /// </para>
        /// </remarks>
        [[nodiscard]] static Collections::List<Int32> Boundary(
            const Collections::List<Point2<Float64>>& points,
            const Collections::List<Triangle>& triangles)
        {
            const Collections::List<Int32> exact = ConvexHull(points);
            if (!exact.IsEmpty()) { return exact; }
            return Boundary(triangles);
        }

        /// <summary>从剖分里取出凸包边界顶点（逆时针，不含闭合重复点）。</summary>
        /// <param name="triangles">剖分出的三角形集合（顶点须逆时针）。</param>
        /// <returns>边界环上的顶点下标；剖分为空时返回空表。</returns>
        /// <remarks>边界边是「只被一个三角形使用」的有向边；逆时针三角形的有向边
        /// 天然把内部留在左侧，所以顺着这些有向边走一圈就是逆时针凸包。
        /// 若结果里有多条互不相连的边界环（说明输入不是一个连通的剖分），
        /// 只返回含最小下标的那一个环。</remarks>
        [[nodiscard]] static Collections::List<Int32> Boundary(
            const Collections::List<Triangle>& triangles)
        {
            Collections::List<Int32> boundary;
            const SizeType triangleCount = triangles.Count();
            if (triangleCount == 0) { return boundary; }

            Int64 vertexBound = 1;
            for (SizeType index = 0; index < triangleCount; ++index)
            {
                const Triangle& triangle = triangles[index];
                if (triangle.A < 0 || triangle.B < 0 || triangle.C < 0) { return boundary; }
                vertexBound = std::max(vertexBound, static_cast<Int64>(triangle.A) + 1);
                vertexBound = std::max(vertexBound, static_cast<Int64>(triangle.B) + 1);
                vertexBound = std::max(vertexBound, static_cast<Int64>(triangle.C) + 1);
            }

            std::vector<Int64> keys;
            keys.reserve(triangleCount * 3);
            for (SizeType index = 0; index < triangleCount; ++index)
            {
                const Triangle& triangle = triangles[index];
                keys.push_back(DirectedKey(triangle.A, triangle.B, vertexBound));
                keys.push_back(DirectedKey(triangle.B, triangle.C, vertexBound));
                keys.push_back(DirectedKey(triangle.C, triangle.A, vertexBound));
            }
            std::sort(keys.begin(), keys.end());

            std::vector<std::pair<Int32, Int32>> border;
            for (Int64 key : keys)
            {
                const Int64 from = key / vertexBound;
                const Int64 to = key % vertexBound;
                if (!std::binary_search(keys.begin(), keys.end(), to * vertexBound + from))
                {
                    border.emplace_back(static_cast<Int32>(from), static_cast<Int32>(to));
                }
            }
            if (border.empty()) { return boundary; }
            std::sort(border.begin(), border.end());

            const Int32 start = border.front().first;
            Int32 current = start;
            const SizeType limit = border.size() + 1;
            for (SizeType step = 0; step < limit; ++step)
            {
                Int32 next = -1;
                for (SizeType index = 0; index < border.size(); ++index)
                {
                    if (border[index].first != current) { continue; }
                    next = border[index].second;
                    border.erase(border.begin() + static_cast<std::ptrdiff_t>(index));
                    break;
                }
                if (next < 0) { break; }
                boundary.Add(current);
                current = next;
                if (current == start) { break; }
            }
            return boundary;
        }

        /// <summary>直接从点集计算凸包顶点（逆时针，不含共线的中间点）。</summary>
        /// <param name="points">点集。</param>
        /// <returns>凸包顶点的输入下标，逆时针排列；点数不足 3 或全部共线时返回空表。</returns>
        /// <remarks>
        /// 为什么不复用 <c>Boundary(triangles)</c>：后者从剖分的有向边推导边界环，
        /// 一旦剖分本身有退化（大量共圆、超大坐标尺度下的谓词抖动），边界环就会
        /// 包含本不在凸包上的点，凸包点数随之偏大、总面积随之偏小。
        /// 本函数用 Gift wrapping（Jarvis 行进）+ 自适应方位谓词，直接从点集判定，
        /// 与剖分结果无关，因此可以作为「凸包到底有几个点」的独立判据。
        /// </remarks>
        [[nodiscard]] static Collections::List<Int32> ConvexHull(
            const Collections::List<Point2<Float64>>& points)
        {
            Collections::List<Int32> hull;
            const SizeType count = points.Count();
            if (count < 3) { return hull; }

            // 起点：字典序最小的点，它一定在凸包上。
            Int32 start = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (LexicographicLess(points, static_cast<Int32>(index), start)) { start = static_cast<Int32>(index); }
            }

            Int32 current = start;
            const SizeType guard = count + 1;
            for (SizeType step = 0; step < guard; ++step)
            {
                hull.Add(current);
                Int32 candidate = -1;
                for (SizeType index = 0; index < count; ++index)
                {
                    const Int32 probe = static_cast<Int32>(index);
                    if (probe == current) { continue; }
                    if (candidate < 0) { candidate = probe; continue; }
                    const Int32 sign = TriangulationDetail::OrientSign(
                        points[static_cast<SizeType>(current)],
                        points[static_cast<SizeType>(candidate)],
                        points[static_cast<SizeType>(probe)]);
                    if (sign < 0)
                    {
                        // probe 在 current→candidate 的右侧：更外，换掉
                        candidate = probe;
                    }
                    else if (sign == 0)
                    {
                        // 共线：取更远的那个，保证跳过中间的共线点
                        const Point2<Float64>& base = points[static_cast<SizeType>(current)];
                        const Point2<Float64>& near = points[static_cast<SizeType>(candidate)];
                        const Point2<Float64>& far = points[static_cast<SizeType>(probe)];
                        const Float64 nearDistance =
                            (near.X - base.X) * (near.X - base.X) +
                            (near.Y - base.Y) * (near.Y - base.Y);
                        const Float64 farDistance =
                            (far.X - base.X) * (far.X - base.X) +
                            (far.Y - base.Y) * (far.Y - base.Y);
                        if (farDistance > nearDistance) { candidate = probe; }
                    }
                }
                if (candidate < 0) { break; }
                current = candidate;
                if (current == start) { break; }
            }

            // 全部共线时 Gift wrapping 只会来回两点，判定并清空。
            if (hull.Count() < 3) { hull.Clear(); return hull; }
            return hull;
        }

        /// <summary>从点集计算凸包面积（逆时针鞋带公式的绝对值）。</summary>
        /// <param name="points">点集。</param>
        /// <returns>凸包面积；点数不足 3 或全部共线时为 0。</returns>
        /// <remarks>用 <c>ConvexHull</c> 的顶点序列，与剖分无关，可作为面积覆盖率的独立真值。</remarks>
        [[nodiscard]] static Float64 ConvexHullArea(const Collections::List<Point2<Float64>>& points)
        {
            const Collections::List<Int32> hull = ConvexHull(points);
            const SizeType hullCount = hull.Count();
            if (hullCount < 3) { return 0.0; }
            Float64 twiceArea = 0.0;
            for (SizeType index = 0; index < hullCount; ++index)
            {
                const Point2<Float64>& first = points[static_cast<SizeType>(hull[index])];
                const Point2<Float64>& second =
                    points[static_cast<SizeType>(hull[(index + 1) % hullCount])];
                twiceArea += first.X * second.Y - second.X * first.Y;
            }
            return std::fabs(twiceArea) * 0.5;
        }
    };

    // ========================================================================
    //  Voronoi
    // ========================================================================
    /// <summary>Voronoi 图（Delaunay 剖分的对偶）。</summary>
    /// <remarks>每个站点一个单元，单元顶点是相邻 Delaunay 三角形的外接圆心。
    /// 凸包上的站点对应无界单元：这里只记录有限的那部分顶点（按绕站点的极角
    /// 逆时针排列），并把 <c>Unbounded</c> 置 true——不会用巨大的包围盒伪造
    /// 无穷远的顶点。</remarks>
    class Voronoi final
    {
    public:
        /// <summary>一个站点的 Voronoi 单元。</summary>
        struct Cell
        {
            /// <summary>站点在输入点列表里的下标。</summary>
            Int32 SiteIndex = -1;
            /// <summary>单元顶点（外接圆心），按绕站点的极角逆时针排列。</summary>
            Collections::List<Point2<Float64>> Vertices;
            /// <summary>单元是否无界（站点落在凸包边界上）。无界单元的
            /// <c>Vertices</c> 只含有限顶点，首尾之间那两条射线伸向无穷远。</summary>
            bool Unbounded = false;
        };

        /// <summary>由 Delaunay 剖分构造所有站点的 Voronoi 单元。</summary>
        /// <param name="points">原始点集（下标必须与三角形的下标一致）。</param>
        /// <param name="triangles">Delaunay 剖分（顶点须逆时针）。</param>
        /// <returns>与 <c>points</c> 等长的单元列表；剖分下标非法时返回空表。</returns>
        /// <remarks>重合点被 Delaunay 合并后不会成为三角形顶点，它们的单元存在
        /// 但 <c>Vertices</c> 为空、<c>Unbounded</c> 为 false。</remarks>
        [[nodiscard]] static Collections::List<Cell> Build(
            const Collections::List<Point2<Float64>>& points,
            const Collections::List<Triangle>& triangles)
        {
            Collections::List<Cell> cells;
            const SizeType pointCount = points.Count();
            const SizeType triangleCount = triangles.Count();
            if (pointCount == 0) { return cells; }
            for (SizeType index = 0; index < triangleCount; ++index)
            {
                if (!triangles[index].HasValidIndices(pointCount)) { return cells; }
            }

            // 外接圆心：三角形 → 圆心位置，退化三角形标记为无效
            std::vector<Point2<Float64>> centers(triangleCount);
            std::vector<char> centerValid(triangleCount, 0);
            for (SizeType index = 0; index < triangleCount; ++index)
            {
                const Triangle& triangle = triangles[index];
                Circle2<Float64> circle;
                if (ComputationalGeometry<Float64>::TryCircumcircle(
                        points[static_cast<SizeType>(triangle.A)],
                        points[static_cast<SizeType>(triangle.B)],
                        points[static_cast<SizeType>(triangle.C)],
                        circle) &&
                    std::isfinite(circle.Center.X) && std::isfinite(circle.Center.Y))
                {
                    centers[index] = circle.Center;
                    centerValid[index] = 1;
                }
            }

            Int64 vertexBound = 1;
            for (SizeType index = 0; index < triangleCount; ++index)
            {
                const Triangle& triangle = triangles[index];
                vertexBound = std::max(vertexBound, static_cast<Int64>(triangle.A) + 1);
                vertexBound = std::max(vertexBound, static_cast<Int64>(triangle.B) + 1);
                vertexBound = std::max(vertexBound, static_cast<Int64>(triangle.C) + 1);
            }
            std::vector<Int64> keys;
            keys.reserve(triangleCount * 3);
            for (SizeType index = 0; index < triangleCount; ++index)
            {
                const Triangle& triangle = triangles[index];
                keys.push_back(static_cast<Int64>(triangle.A) * vertexBound + triangle.B);
                keys.push_back(static_cast<Int64>(triangle.B) * vertexBound + triangle.C);
                keys.push_back(static_cast<Int64>(triangle.C) * vertexBound + triangle.A);
            }
            std::sort(keys.begin(), keys.end());
            std::vector<char> onHull(pointCount, 0);
            for (Int64 key : keys)
            {
                const Int64 from = key / vertexBound;
                const Int64 to = key % vertexBound;
                if (!std::binary_search(keys.begin(), keys.end(), to * vertexBound + from))
                {
                    onHull[static_cast<SizeType>(from)] = 1;
                    onHull[static_cast<SizeType>(to)] = 1;
                }
            }

            // 站点 → 相邻三角形
            std::vector<std::vector<Int32>> incident(pointCount);
            for (SizeType index = 0; index < triangleCount; ++index)
            {
                const Triangle& triangle = triangles[index];
                incident[static_cast<SizeType>(triangle.A)].push_back(static_cast<Int32>(index));
                incident[static_cast<SizeType>(triangle.B)].push_back(static_cast<Int32>(index));
                incident[static_cast<SizeType>(triangle.C)].push_back(static_cast<Int32>(index));
            }

            struct SortedCenter
            {
                Float64 Angle = 0.0;
                Int32 TriangleIndex = -1;
            };

            cells.Reserve(pointCount);
            for (SizeType site = 0; site < pointCount; ++site)
            {
                Cell cell;
                cell.SiteIndex = static_cast<Int32>(site);
                cell.Unbounded = onHull[site] != 0;
                std::vector<SortedCenter> ordered;
                ordered.reserve(incident[site].size());
                for (Int32 index : incident[site])
                {
                    if (centerValid[static_cast<SizeType>(index)] == 0) { continue; }
                    const Point2<Float64>& center = centers[static_cast<SizeType>(index)];
                    SortedCenter entry;
                    entry.Angle = std::atan2(center.Y - points[site].Y,
                                             center.X - points[site].X);
                    entry.TriangleIndex = index;
                    ordered.push_back(entry);
                }
                std::sort(ordered.begin(), ordered.end(),
                          [](const SortedCenter& left, const SortedCenter& right)
                {
                    if (left.Angle != right.Angle) { return left.Angle < right.Angle; }
                    return left.TriangleIndex < right.TriangleIndex;
                });
                cell.Vertices.Reserve(ordered.size());
                for (const SortedCenter& entry : ordered)
                {
                    cell.Vertices.Add(centers[static_cast<SizeType>(entry.TriangleIndex)]);
                }
                cells.Add(cell);
            }
            return cells;
        }

        /// <summary>查询离给定坐标最近的站点（暴力扫描）。</summary>
        /// <param name="points">站点集合。</param>
        /// <param name="x">查询点的横坐标。</param>
        /// <param name="y">查询点的纵坐标。</param>
        /// <returns>最近站点的下标；点集为空或坐标非法时返回 −1。</returns>
        /// <remarks>存在的意义是给调用方一个独立于单元构造的判定标准，用来交叉
        /// 验证 <c>Build</c> 的结果；复杂度 O(n)，不做任何加速。等距时返回
        /// 下标最小者。</remarks>
        [[nodiscard]] static Int32 NearestSite(const Collections::List<Point2<Float64>>& points,
                                               Float64 x, Float64 y)
        {
            const SizeType pointCount = points.Count();
            if (pointCount == 0) { return -1; }
            if (!std::isfinite(x) || !std::isfinite(y)) { return -1; }
            Int32 best = -1;
            Float64 bestDistance = std::numeric_limits<Float64>::infinity();
            for (SizeType index = 0; index < pointCount; ++index)
            {
                const Float64 dx = points[index].X - x;
                const Float64 dy = points[index].Y - y;
                const Float64 distance = dx * dx + dy * dy;
                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    best = static_cast<Int32>(index);
                }
            }
            return best;
        }
    };

    // ========================================================================
    //  PolygonTriangulator
    // ========================================================================
    /// <summary>简单多边形的三角化（耳切 + 凸多边形扇形）。</summary>
    /// <remarks>输出三角形的顶点下标指向传入的多边形顶点表，绕向统一为逆时针；
    /// 输入非法（自交、重合顶点、面积为零）时返回空表，而不是拼出一个坏剖分。</remarks>
    class PolygonTriangulator final
    {
    private:
        /// <summary>点是否严格落在逆时针三角形内部（不含边界）。</summary>
        /// <param name="a">三角形顶点 A。</param>
        /// <param name="b">三角形顶点 B。</param>
        /// <param name="c">三角形顶点 C。</param>
        /// <param name="candidate">待判点。</param>
        /// <returns>严格在内部时 true。</returns>
        [[nodiscard]] static bool StrictlyInsideTriangle(const Point2<Float64>& a,
                                                         const Point2<Float64>& b,
                                                         const Point2<Float64>& c,
                                                         const Point2<Float64>& candidate) noexcept
        {
            return TriangulationDetail::OrientSign(a, b, candidate) > 0 &&
                   TriangulationDetail::OrientSign(b, c, candidate) > 0 &&
                   TriangulationDetail::OrientSign(c, a, candidate) > 0;
        }

        /// <summary>多边形是否简单：无重合顶点，且任意两条不相邻的边都不相交。</summary>
        /// <param name="polygon">按顺序给出的顶点。</param>
        /// <returns>简单时 true。</returns>
        [[nodiscard]] static bool IsSimple(const Collections::List<Point2<Float64>>& polygon) noexcept
        {
            const SizeType count = polygon.Count();
            if (count < 3) { return false; }
            for (SizeType first = 0; first < count; ++first)
            {
                for (SizeType second = first + 1; second < count; ++second)
                {
                    if (polygon[first].X == polygon[second].X &&
                        polygon[first].Y == polygon[second].Y)
                    {
                        return false;
                    }
                }
            }
            for (SizeType first = 0; first < count; ++first)
            {
                const SizeType firstNext = (first + 1) % count;
                for (SizeType second = first + 1; second < count; ++second)
                {
                    if (second == firstNext) { continue; }
                    if ((second + 1) % count == first) { continue; }
                    if (ComputationalGeometry<Float64>::SegmentsIntersect(
                            polygon[first], polygon[firstNext],
                            polygon[second], polygon[(second + 1) % count]))
                    {
                        return false;
                    }
                }
            }
            return true;
        }

    public:
        /// <summary>耳切法三角化一个简单多边形（凹多边形也可，绕向任意）。</summary>
        /// <param name="polygon">按边顺序给出的多边形顶点，首尾不要重复。</param>
        /// <returns>n − 2 个逆时针三角形；输入非法时返回空表。</returns>
        /// <remarks>共线顶点会产出零面积的退化三角形，这样三角形数仍严格是 n − 2，
        /// 且总面积与多边形的有向面积一致。支持范围仅限简单多边形：自交、重合顶点、
        /// 面积为零的输入一律返回空表。</remarks>
        [[nodiscard]] static Collections::List<Triangle> EarClip(
            const Collections::List<Point2<Float64>>& polygon)
        {
            Collections::List<Triangle> triangles;
            const SizeType count = polygon.Count();
            if (count < 3) { return triangles; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (!std::isfinite(polygon[index].X) || !std::isfinite(polygon[index].Y))
                {
                    return triangles;
                }
            }
            if (!IsSimple(polygon)) { return triangles; }
            const Float64 signedArea =
                ComputationalGeometry<Float64>::SignedPolygonArea(polygon);
            if (!(std::fabs(signedArea) > 0.0)) { return triangles; }

            // 统一成逆时针；索引表保留原始下标，输出三角形仍然索引原始顶点
            std::vector<Int32> remaining;
            remaining.reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                remaining.push_back(static_cast<Int32>(index));
            }
            if (signedArea < 0.0) { std::reverse(remaining.begin(), remaining.end()); }
            triangles.Reserve(count - 2);

            while (remaining.size() > 3)
            {
                const SizeType live = remaining.size();
                bool clipped = false;
                Float64 bestCross = -std::numeric_limits<Float64>::infinity();
                SizeType bestIndex = 0;
                for (SizeType index = 0; index < live; ++index)
                {
                    const SizeType previous = (index + live - 1) % live;
                    const SizeType next = (index + 1) % live;
                    const Point2<Float64>& before =
                        polygon[static_cast<SizeType>(remaining[previous])];
                    const Point2<Float64>& current =
                        polygon[static_cast<SizeType>(remaining[index])];
                    const Point2<Float64>& after =
                        polygon[static_cast<SizeType>(remaining[next])];
                    const Int32 turn = TriangulationDetail::OrientSign(before, current, after);
                    const Float64 cross =
                        ComputationalGeometry<Float64>::Cross(before, current, after);
                    if (cross > bestCross)
                    {
                        bestCross = cross;
                        bestIndex = index;
                    }
                    if (turn < 0) { continue; }   // 凹点不是耳朵
                    if (turn == 0)
                    {
                        // 共线顶点：直接剪掉，补一个零面积三角形以保持 n − 2 计数
                        triangles.Add(Triangle(remaining[previous], remaining[index],
                                               remaining[next]));
                        remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(index));
                        clipped = true;
                        break;
                    }
                    bool isEar = true;
                    for (SizeType probe = 0; probe < live; ++probe)
                    {
                        if (probe == previous || probe == index || probe == next) { continue; }
                        if (StrictlyInsideTriangle(before, current, after,
                                                   polygon[static_cast<SizeType>(remaining[probe])]))
                        {
                            isEar = false;
                            break;
                        }
                    }
                    if (!isEar) { continue; }
                    triangles.Add(Triangle(remaining[previous], remaining[index],
                                           remaining[next]));
                    remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(index));
                    clipped = true;
                    break;
                }
                if (clipped) { continue; }

                // 数值兜底：找不到耳朵时强剪凸性最强的顶点，保证一定终止
                const SizeType previous = (bestIndex + live - 1) % live;
                const SizeType next = (bestIndex + 1) % live;
                triangles.Add(Triangle(remaining[previous], remaining[bestIndex],
                                       remaining[next]));
                remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(bestIndex));
            }
            if (remaining.size() == 3)
            {
                triangles.Add(Triangle(remaining[0], remaining[1], remaining[2]));
            }
            return triangles;
        }

        /// <summary>凸多边形的扇形分割（从 0 号顶点向其它顶点做扇形）。</summary>
        /// <param name="convexPolygon">凸多边形的顶点，按边顺序给出，首尾不要重复。</param>
        /// <returns>n − 2 个逆时针三角形；点数不足 3 时返回空表。</returns>
        /// <remarks><b>要求输入是凸多边形</b>：凹多边形用扇形分割会得到互相重叠的
        /// 三角形，本函数不检查凸性（需要检查请先调用
        /// ComputationalGeometry::IsConvex）。顺时针输入会被自动翻转，以保证
        /// 输出三角形是逆时针。</remarks>
        [[nodiscard]] static Collections::List<Triangle> Fan(
            const Collections::List<Point2<Float64>>& convexPolygon)
        {
            Collections::List<Triangle> triangles;
            const SizeType count = convexPolygon.Count();
            if (count < 3) { return triangles; }

            std::vector<Int32> order;
            order.reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                order.push_back(static_cast<Int32>(index));
            }
            const Float64 signedArea =
                ComputationalGeometry<Float64>::SignedPolygonArea(convexPolygon);
            if (signedArea < 0.0) { std::reverse(order.begin(), order.end()); }

            triangles.Reserve(count - 2);
            for (SizeType index = 1; index + 1 < count; ++index)
            {
                triangles.Add(Triangle(order[0], order[index], order[index + 1]));
            }
            return triangles;
        }

        /// <summary>三角形集合的总面积（各三角形绝对面积之和）。</summary>
        /// <param name="points">顶点坐标表。</param>
        /// <param name="triangles">三角形集合，下标索引 <c>points</c>。</param>
        /// <returns>总面积；下标越界的三角形按 0 计入。</returns>
        /// <remarks>三角形只记录下标，没有坐标就算不出面积，所以必须同时给出顶点表。</remarks>
        [[nodiscard]] static Float64 TotalArea(
            const Collections::List<Point2<Float64>>& points,
            const Collections::List<Triangle>& triangles) noexcept
        {
            Float64 total = 0.0;
            for (SizeType index = 0; index < triangles.Count(); ++index)
            {
                total += triangles[index].Area(points);
            }
            return total;
        }
    };
}
