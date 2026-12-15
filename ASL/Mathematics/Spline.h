#pragma once

// ============================================================================
//  ASL/Mathematics/Spline.h
//  Spline —— 参数曲线（Bezier / Catmull-Rom）
//
//    * BezierCurve       —— 任意阶 Bernstein-Bezier（de Casteljau 求值）
//    * CatmullRomSpline  —— 过控制点的 Catmull-Rom（均匀参数化，端点重复）
//
//  测试：端点插值、t=0.5 中点性质、贝塞尔线性/二次与解析一致。
// ============================================================================

#include "../Collections/List.h"
#include "../Numerics/Geometry.h"

#include <cmath>

namespace ASL::Mathematics
{
    /// <summary>任意阶 Bezier 曲线（二维点，de Casteljau 求值）。</summary>
    class BezierCurve final
    {
    public:
        /// <summary>控制点列表（至少 2 个）。</summary>
        Collections::List<Numerics::Vector2> ControlPoints;

        /// <summary>提供 <c>BezierCurve</c> 相关的功能；具体语义见实现。</summary>
        BezierCurve() = default;

        /// <summary>由控制点列表构造。</summary>
        /// <param name="points">控制点。</param>
        explicit BezierCurve(const Collections::List<Numerics::Vector2>& points)
            : ControlPoints(points)
        {}

        /// <summary>控制点数量（阶数 = 数量 - 1）。</summary>
        /// <returns>控制点数。</returns>
        [[nodiscard]] SizeType PointCount() const noexcept { return ControlPoints.Count(); }

        /// <summary>在参数 t 处求值（de Casteljau）。</summary>
        /// <param name="t">参数 0..1。</param>
        /// <returns>曲线点。</returns>
        [[nodiscard]] Numerics::Vector2 Evaluate(float t) const
        {
            const float clamped = (t < 0.0f) ? 0.0f : ((t > 1.0f) ? 1.0f : t);
            Collections::List<Numerics::Vector2> work = ControlPoints;
            SizeType level = work.Count();
            while (level > 1)
            {
                for (SizeType index = 0; index + 1 < level; ++index)
                {
                    work[index] = work[index] * (1.0f - clamped) + work[index + 1] * clamped;
                }
                --level;
            }
            return work[0];
        }

        /// <summary>一阶导数（导曲线在 t 处的值 × n）。</summary>
        /// <param name="t">参数 0..1。</param>
        /// <returns>切向量。</returns>
        [[nodiscard]] Numerics::Vector2 Tangent(float t) const
        {
            const SizeType n = ControlPoints.Count();
            if (n < 2)
            {
                return Numerics::Vector2(0.0f, 0.0f);
            }
            // 导曲线控制点：P[i+1] - P[i]，共 n-1 个
            Collections::List<Numerics::Vector2> derivative;
            for (SizeType index = 0; index + 1 < n; ++index)
            {
                derivative.PushBack((ControlPoints[index + 1] - ControlPoints[index]) *
                                    static_cast<float>(n - 1));
            }
            BezierCurve reduced(derivative);
            const float clamped = (t < 0.0f) ? 0.0f : ((t > 1.0f) ? 1.0f : t);
            return reduced.Evaluate(clamped);
        }
    };

    /// <summary>均匀参数化 Catmull-Rom 样条（过控制点，端点重复首尾）。</summary>
    class CatmullRomSpline final
    {
    public:
        /// <summary>控制点列表（至少 2 个）。</summary>
        Collections::List<Numerics::Vector2> ControlPoints;
        /// <summary>张力系数（0 = 标准 Catmull-Rom）。</summary>
        float Tension = 0.0f;

        /// <summary>提供 <c>CatmullRomSpline</c> 相关的功能；具体语义见实现。</summary>
        CatmullRomSpline() = default;

        /// <summary>由控制点构造。</summary>
        /// <param name="points">控制点（≥2）。</param>
        explicit CatmullRomSpline(const Collections::List<Numerics::Vector2>& points)
            : ControlPoints(points)
        {}

        /// <summary>段数（= 控制点数 - 1；端点重复）。</summary>
        /// <returns>段数。</returns>
        [[nodiscard]] SizeType SegmentCount() const
        {
            return ControlPoints.Count() >= 2 ? ControlPoints.Count() - 1 : 0;
        }

        /// <summary>在整体参数 t ∈ [0, 段数] 处求值。</summary>
        /// <param name="t">整体参数（整数部分 = 段下标）。</param>
        /// <returns>曲线点。</returns>
        [[nodiscard]] Numerics::Vector2 Evaluate(float t) const
        {
            const SizeType segments = SegmentCount();
            if (segments == 0 || ControlPoints.Count() < 2)
            {
                return ControlPoints.IsEmpty()
                           ? Numerics::Vector2(0.0f, 0.0f)
                           : ControlPoints[0];
            }
            float clamped = t;
            if (clamped < 0.0f)
            {
                clamped = 0.0f;
            }
            if (clamped > static_cast<float>(segments))
            {
                clamped = static_cast<float>(segments);
            }
            SizeType segment = static_cast<SizeType>(clamped);
            if (segment >= segments)
            {
                segment = segments - 1;
                clamped = static_cast<float>(segments);
            }
            const float local = clamped - static_cast<float>(segment);
            // 端点重复：P0 = P(段首前一点)，P3 = P(段尾后一点)
            const Numerics::Vector2 p0 =
                (segment == 0) ? ControlPoints[0] : ControlPoints[segment - 1];
            const Numerics::Vector2 p1 = ControlPoints[segment];
            const Numerics::Vector2 p2 = ControlPoints[segment + 1];
            const Numerics::Vector2 p3 = (segment + 2 < ControlPoints.Count())
                                             ? ControlPoints[segment + 2]
                                             : ControlPoints[ControlPoints.Count() - 1];
            return EvalSegment(p0, p1, p2, p3, local);
        }

    private:
        /// <summary>单段 Catmull-Rom 求值（标准 0.5 系数；Tension 通过 (1-t) 缩放切线）。</summary>
        /// <param name="p0">段前控制点。</param>
        /// <param name="p1">段起点。</param>
        /// <param name="p2">段终点。</param>
        /// <param name="p3">段后控制点。</param>
        /// <param name="t">段内参数 0..1。</param>
        /// <returns>曲线点。</returns>
        [[nodiscard]] Numerics::Vector2 EvalSegment(const Numerics::Vector2& p0,
                                                    const Numerics::Vector2& p1,
                                                    const Numerics::Vector2& p2,
                                                    const Numerics::Vector2& p3,
                                                    float t) const
        {
            const float t2 = t * t;
            const float t3 = t2 * t;
            const float tangentScale = (1.0f - Tension) * 0.5f;
            const Numerics::Vector2 m1 = (p2 - p0) * tangentScale;
            const Numerics::Vector2 m2 = (p3 - p1) * tangentScale;
            // Hermite 基
            const float h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
            const float h10 = t3 - 2.0f * t2 + t;
            const float h01 = -2.0f * t3 + 3.0f * t2;
            const float h11 = t3 - t2;
            return p1 * h00 + m1 * h10 + p2 * h01 + m2 * h11;
        }
    };
}  // namespace ASL::Mathematics
