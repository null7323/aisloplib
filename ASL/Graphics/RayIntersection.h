#pragma once

// ============================================================================
//  ASL/Graphics/RayIntersection.h
//  射线与三角形 / 球体 / 平面求交，以及反射、折射、菲涅尔
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Graphics/Bvh 负责“哪一堆盒子先被命中”，真正着色还需要几何体级别的精确
//  求交与方向计算。本文件提供无分配的纯函数实现：
//
//    * 三角形：Möller-Trumbore，一次行列式直接得到 t、u、v；
//    * 球体：二次方程取最小非负根；
//    * 平面：n·x = offset 的参数解；
//    * 反射 / 折射（含全反射失败）/ Schlick 菲涅尔近似。
//
//  约定
//  --------------------------------------------------------------------------
//  * 射线为 origin + t × direction，direction 不要求归一化，t 与 direction
//    同尺度；反射/折射要求传入单位向量（文档在各函数上注明）；
//  * 命中距离必须落在 [0, maxDistance]；maxDistance 为负直接未命中；
//  * 三角形重心坐标 u、v 对应 v1、v2（即 P = v0 + u(v1-v0) + v(v2-v0)）；
//  * cullBackfaces 为 true 时根据有向体积符号剔除背面（逆时针为正面）；
//  * 全零方向、退化三角形、负半径等非法输入返回 false，不写输出。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>

namespace ASL::Graphics
{
    /// <summary>射线求交与方向计算。</summary>
    class RayIntersection final
    {
    private:
        /// <summary>三维点积。</summary>
        [[nodiscard]] static Float32 Dot(const Float32 left[3], const Float32 right[3]) noexcept
        {
            return left[0] * right[0] + left[1] * right[1] + left[2] * right[2];
        }

        /// <summary>三维叉积。</summary>
        static void Cross(const Float32 left[3], const Float32 right[3],
                          Float32 result[3]) noexcept
        {
            result[0] = left[1] * right[2] - left[2] * right[1];
            result[1] = left[2] * right[0] - left[0] * right[2];
            result[2] = left[0] * right[1] - left[1] * right[0];
        }

        /// <summary>射线方向是否退化。</summary>
        [[nodiscard]] static bool Degenerate(const Float32 direction[3]) noexcept
        {
            return direction == nullptr
                || (direction[0] == 0.0f && direction[1] == 0.0f && direction[2] == 0.0f);
        }

    public:
        /// <summary>构造 <c>RayIntersection</c>：按参数初始化实例。</summary>
        RayIntersection() = delete;

        /// <summary>Möller-Trumbore 射线三角形求交。</summary>
        /// <param name="origin">射线起点。</param>
        /// <param name="direction">射线方向。</param>
        /// <param name="v0">三角形顶点 0。</param>
        /// <param name="v1">三角形顶点 1。</param>
        /// <param name="v2">三角形顶点 2。</param>
        /// <param name="maxDistance">最大命中距离。</param>
        /// <param name="cullBackfaces">是否剔除背面。</param>
        /// <param name="distance">输出命中距离 t。</param>
        /// <param name="u">输出重心坐标 u（对应 v1）。</param>
        /// <param name="v">输出重心坐标 v（对应 v2）。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool RayTriangle(const Float32 origin[3], const Float32 direction[3],
                                              const Float32 v0[3], const Float32 v1[3],
                                              const Float32 v2[3], Float32 maxDistance,
                                              bool cullBackfaces, Float32& distance,
                                              Float32& u, Float32& v) noexcept
        {
            if (origin == nullptr || Degenerate(direction) || v0 == nullptr || v1 == nullptr
                || v2 == nullptr || maxDistance < 0.0f)
            {
                return false;
            }
            const Float32 edge1[3] = {v1[0] - v0[0], v1[1] - v0[1], v1[2] - v0[2]};
            const Float32 edge2[3] = {v2[0] - v0[0], v2[1] - v0[1], v2[2] - v0[2]};
            const Float32 pvec[3] = {
                direction[1] * edge2[2] - direction[2] * edge2[1],
                direction[2] * edge2[0] - direction[0] * edge2[2],
                direction[0] * edge2[1] - direction[1] * edge2[0]};
            const Float32 determinant = Dot(edge1, pvec);
            constexpr Float32 Epsilon = 1.0e-7f;
            if (cullBackfaces)
            {
                if (determinant <= Epsilon)
                {
                    return false;
                }
            }
            else if (std::fabs(determinant) <= Epsilon)
            {
                return false;
            }
            const Float32 inverse = 1.0f / determinant;
            const Float32 tvec[3] = {origin[0] - v0[0], origin[1] - v0[1], origin[2] - v0[2]};
            const Float32 barycentricU = Dot(tvec, pvec) * inverse;
            if (barycentricU < 0.0f || barycentricU > 1.0f)
            {
                return false;
            }
            const Float32 qvec[3] = {
                tvec[1] * edge1[2] - tvec[2] * edge1[1],
                tvec[2] * edge1[0] - tvec[0] * edge1[2],
                tvec[0] * edge1[1] - tvec[1] * edge1[0]};
            const Float32 barycentricV = Dot(direction, qvec) * inverse;
            if (barycentricV < 0.0f || barycentricU + barycentricV > 1.0f)
            {
                return false;
            }
            const Float32 hitDistance = Dot(edge2, qvec) * inverse;
            if (hitDistance < 0.0f || hitDistance > maxDistance)
            {
                return false;
            }
            distance = hitDistance;
            u = barycentricU;
            v = barycentricV;
            return true;
        }

        /// <summary>射线球体求交（取最小非负根）。</summary>
        [[nodiscard]] static bool RaySphere(const Float32 origin[3], const Float32 direction[3],
                                            const Float32 center[3], Float32 radius,
                                            Float32 maxDistance, Float32& distance) noexcept
        {
            if (origin == nullptr || Degenerate(direction) || center == nullptr
                || radius < 0.0f || maxDistance < 0.0f)
            {
                return false;
            }
            const Float32 offset[3] = {
                origin[0] - center[0], origin[1] - center[1], origin[2] - center[2]};
            const Float32 a = Dot(direction, direction);
            const Float32 b = 2.0f * Dot(offset, direction);
            const Float32 c = Dot(offset, offset) - radius * radius;
            const Float32 discriminant = b * b - 4.0f * a * c;
            if (discriminant < 0.0f)
            {
                return false;
            }
            const Float32 root = std::sqrt(discriminant);
            Float32 first = (-b - root) / (2.0f * a);
            Float32 second = (-b + root) / (2.0f * a);
            if (first > second)
            {
                const Float32 temporary = first;
                first = second;
                second = temporary;
            }
            Float32 hitDistance = first;
            if (hitDistance < 0.0f)
            {
                hitDistance = second;
            }
            if (hitDistance < 0.0f || hitDistance > maxDistance)
            {
                return false;
            }
            distance = hitDistance;
            return true;
        }

        /// <summary>射线平面求交（平面方程 n·x = offset）。</summary>
        [[nodiscard]] static bool RayPlane(const Float32 origin[3], const Float32 direction[3],
                                           const Float32 normal[3], Float32 offset,
                                           Float32 maxDistance, Float32& distance) noexcept
        {
            if (origin == nullptr || Degenerate(direction) || normal == nullptr
                || maxDistance < 0.0f)
            {
                return false;
            }
            const Float32 denominator = Dot(normal, direction);
            if (denominator == 0.0f)
            {
                return false;
            }
            if (std::fabs(denominator) <= 1.0e-8f)
            {
                return false;
            }
            const Float32 hitDistance = (offset - Dot(normal, origin)) / denominator;
            if (hitDistance < 0.0f || hitDistance > maxDistance)
            {
                return false;
            }
            distance = hitDistance;
            return true;
        }

        /// <summary>反射方向（direction、normal 单位向量）。</summary>
        static void Reflect(const Float32 direction[3], const Float32 normal[3],
                            Float32 result[3]) noexcept
        {
            if (direction == nullptr || normal == nullptr || result == nullptr)
            {
                return;
            }
            const Float32 scale = 2.0f * Dot(direction, normal);
            result[0] = direction[0] - scale * normal[0];
            result[1] = direction[1] - scale * normal[1];
            result[2] = direction[2] - scale * normal[2];
        }

        /// <summary>折射方向（direction、normal 单位向量，n 朝向入射侧）。</summary>
        /// <param name="eta">入射折射率 / 出射折射率。</param>
        /// <param name="result">输出方向。</param>
        /// <returns>发生全反射返回 false（result 不写）。</returns>
        [[nodiscard]] static bool Refract(const Float32 direction[3], const Float32 normal[3],
                                          Float32 eta, Float32 result[3]) noexcept
        {
            if (direction == nullptr || normal == nullptr || result == nullptr || eta <= 0.0f)
            {
                return false;
            }
            const Float32 cosTheta = -Dot(direction, normal);
            const Float32 k = 1.0f - eta * eta * (1.0f - cosTheta * cosTheta);
            if (k < 0.0f)
            {
                return false;
            }
            const Float32 scale = eta * cosTheta - std::sqrt(k);
            result[0] = eta * direction[0] + scale * normal[0];
            result[1] = eta * direction[1] + scale * normal[1];
            result[2] = eta * direction[2] + scale * normal[2];
            return true;
        }

        /// <summary>Schlick 菲涅尔近似。</summary>
        [[nodiscard]] static Float32 SchlickFresnel(Float32 cosTheta, Float32 f0) noexcept
        {
            Float32 cosine = cosTheta;
            if (cosine < 0.0f) { cosine = 0.0f; }
            if (cosine > 1.0f) { cosine = 1.0f; }
            const Float32 factor = 1.0f - cosine;
            const Float32 squared = factor * factor;
            return f0 + (1.0f - f0) * squared * squared * factor;
        }

        /// <summary>三角形单位法线（逆时针为正面）。</summary>
        /// <returns>三角形退化返回 false。</returns>
        [[nodiscard]] static bool TriangleNormal(const Float32 v0[3], const Float32 v1[3],
                                                 const Float32 v2[3], Float32 normal[3]) noexcept
        {
            if (v0 == nullptr || v1 == nullptr || v2 == nullptr || normal == nullptr)
            {
                return false;
            }
            const Float32 edge1[3] = {v1[0] - v0[0], v1[1] - v0[1], v1[2] - v0[2]};
            const Float32 edge2[3] = {v2[0] - v0[0], v2[1] - v0[1], v2[2] - v0[2]};
            Cross(edge1, edge2, normal);
            const Float32 length = std::sqrt(Dot(normal, normal));
            if (!(length > 0.0f))
            {
                return false;
            }
            const Float32 inverse = 1.0f / length;
            normal[0] *= inverse;
            normal[1] *= inverse;
            normal[2] *= inverse;
            return true;
        }
    };
}  // namespace ASL::Graphics
