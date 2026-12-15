#pragma once

// ============================================================================
//  ASL/Graphics/TriangleMesh.h
//  三角网格：构建校验 / 包围盒 / 面法线 / 顶点法线 / 射线最近命中
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  RayIntersection 负责单个三角形，Bvh 负责盒子层次，但二者之间还缺一层
//  “网格”数据：顶点/索引的所有权、退化三角形检查、法线生成与批量射线查询。
//  本文件把最常见的三角形汤（triangle soup）整理成一个只读网格对象。
//
//  约定
//  --------------------------------------------------------------------------
//  * 顶点位置为 3 个 Float32，索引每 3 个一组构成逆时针三角形；
//  * 构建时拷贝位置与索引，校验索引范围与索引数是否为 3 的倍数；
//  * 面法线：退化三角形写 (0,0,0)，返回值是退化三角形个数；
//  * 顶点法线：按未归一化面法线（面积加权）累加后归一化；孤立/退化顶点写
//    (0,0,0)，返回值是这类顶点个数；
//  * 射线查询为全量遍历，距离并列（1e-5 内）取三角形下标较小者。
// ============================================================================

#include "Bvh.h"
#include "RayIntersection.h"

#include <cmath>
#include <vector>

namespace ASL::Graphics
{
    /// <summary>只读三角网格。</summary>
    class TriangleMesh final
    {
    public:
        /// <summary>从顶点与索引构建（拷贝数据）。</summary>
        /// <returns>输入合法返回 true。</returns>
        [[nodiscard]] bool Build(const Float32* positions, SizeType vertexCount,
                                 const UInt32* indices, SizeType indexCount)
        {
            valid_ = false;
            positions_.clear();
            indices_.clear();
            bounds_ = BvhAabb{};
            if (positions == nullptr || indices == nullptr || vertexCount == 0
                || indexCount == 0 || indexCount % 3 != 0)
            {
                return false;
            }
            for (SizeType i = 0; i < indexCount; ++i)
            {
                if (indices[i] >= vertexCount)
                {
                    return false;
                }
            }
            positions_.assign(positions, positions + vertexCount * 3);
            indices_.assign(indices, indices + indexCount);
            bounds_.Min[0] = bounds_.Max[0] = positions_[0];
            bounds_.Min[1] = bounds_.Max[1] = positions_[1];
            bounds_.Min[2] = bounds_.Max[2] = positions_[2];
            for (SizeType i = 1; i < vertexCount; ++i)
            {
                for (int axis = 0; axis < 3; ++axis)
                {
                    const Float32 value = positions_[i * 3 + static_cast<SizeType>(axis)];
                    if (value < bounds_.Min[axis]) { bounds_.Min[axis] = value; }
                    if (value > bounds_.Max[axis]) { bounds_.Max[axis] = value; }
                }
            }
            valid_ = true;
            return true;
        }

        /// <summary>是否已成功构建。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return valid_; }

        /// <summary>顶点数。</summary>
        [[nodiscard]] SizeType VertexCount() const noexcept { return positions_.size() / 3; }

        /// <summary>三角形数。</summary>
        [[nodiscard]] SizeType TriangleCount() const noexcept { return indices_.size() / 3; }

        /// <summary>包围盒。</summary>
        [[nodiscard]] const BvhAabb& Bounds() const noexcept { return bounds_; }

        /// <summary>顶点位置（3 × VertexCount 个 Float32）。</summary>
        [[nodiscard]] const Float32* Positions() const noexcept
        {
            return positions_.empty() ? nullptr : positions_.data();
        }

        /// <summary>索引（3 × TriangleCount 个 UInt32）。</summary>
        [[nodiscard]] const UInt32* Indices() const noexcept
        {
            return indices_.empty() ? nullptr : indices_.data();
        }

        /// <summary>计算面法线（每个三角形一个单位向量）。</summary>
        /// <returns>退化三角形个数；参数非法返回 0 且不写输出。</returns>
        [[nodiscard]] SizeType ComputeFaceNormals(Float32* normals) const noexcept
        {
            const SizeType triangles = TriangleCount();
            if (!valid_ || normals == nullptr)
            {
                return 0;
            }
            SizeType degenerate = 0;
            for (SizeType triangle = 0; triangle < triangles; ++triangle)
            {
                const SizeType base = triangle * 3;
                const SizeType i0 = static_cast<SizeType>(indices_[base]);
                const SizeType i1 = static_cast<SizeType>(indices_[base + 1]);
                const SizeType i2 = static_cast<SizeType>(indices_[base + 2]);
                if (!RayIntersection::TriangleNormal(positions_.data() + i0 * 3,
                                                     positions_.data() + i1 * 3,
                                                     positions_.data() + i2 * 3,
                                                     normals + triangle * 3))
                {
                    normals[triangle * 3] = 0.0f;
                    normals[triangle * 3 + 1] = 0.0f;
                    normals[triangle * 3 + 2] = 0.0f;
                    ++degenerate;
                }
            }
            return degenerate;
        }

        /// <summary>计算顶点法线（面积加权平均后归一化）。</summary>
        /// <returns>法线为零的顶点个数；参数非法返回 0 且不写输出。</returns>
        [[nodiscard]] SizeType ComputeVertexNormals(Float32* normals) const noexcept
        {
            if (!valid_ || normals == nullptr)
            {
                return 0;
            }
            const SizeType vertices = VertexCount();
            std::vector<Float64> accumulated(vertices * 3, 0.0);
            const SizeType triangles = TriangleCount();
            for (SizeType triangle = 0; triangle < triangles; ++triangle)
            {
                const SizeType base = triangle * 3;
                const SizeType indicesOfTriangle[3] = {
                    static_cast<SizeType>(indices_[base]),
                    static_cast<SizeType>(indices_[base + 1]),
                    static_cast<SizeType>(indices_[base + 2])};
                const Float32* p0 = positions_.data() + indicesOfTriangle[0] * 3;
                const Float32* p1 = positions_.data() + indicesOfTriangle[1] * 3;
                const Float32* p2 = positions_.data() + indicesOfTriangle[2] * 3;
                Float32 face[3] = {};
                const Float32 e1[3] = {p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]};
                const Float32 e2[3] = {p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2]};
                face[0] = e1[1] * e2[2] - e1[2] * e2[1];
                face[1] = e1[2] * e2[0] - e1[0] * e2[2];
                face[2] = e1[0] * e2[1] - e1[1] * e2[0];
                for (SizeType k = 0; k < 3; ++k)
                {
                    const SizeType vertex = indicesOfTriangle[k] * 3;
                    accumulated[vertex] += face[0];
                    accumulated[vertex + 1] += face[1];
                    accumulated[vertex + 2] += face[2];
                }
            }
            SizeType degenerate = 0;
            for (SizeType i = 0; i < vertices; ++i)
            {
                const Float64 x = accumulated[i * 3];
                const Float64 y = accumulated[i * 3 + 1];
                const Float64 z = accumulated[i * 3 + 2];
                const Float64 length = std::sqrt(x * x + y * y + z * z);
                if (!(length > 0.0))
                {
                    normals[i * 3] = 0.0f;
                    normals[i * 3 + 1] = 0.0f;
                    normals[i * 3 + 2] = 0.0f;
                    ++degenerate;
                    continue;
                }
                const Float64 inverse = 1.0 / length;
                normals[i * 3] = static_cast<Float32>(x * inverse);
                normals[i * 3 + 1] = static_cast<Float32>(y * inverse);
                normals[i * 3 + 2] = static_cast<Float32>(z * inverse);
            }
            return degenerate;
        }

        /// <summary>为每个三角形构建包围盒并生成 BVH（顺序与索引一致）。</summary>
        /// <returns>网格有效且构建成功返回 true。</returns>
        [[nodiscard]] bool BuildBvh(Bvh& bvh) const
        {
            if (!valid_)
            {
                return false;
            }
            const SizeType triangles = TriangleCount();
            std::vector<BvhAabb> boxes(triangles);
            for (SizeType triangle = 0; triangle < triangles; ++triangle)
            {
                const SizeType base = triangle * 3;
                const SizeType i0 = static_cast<SizeType>(indices_[base]);
                const SizeType i1 = static_cast<SizeType>(indices_[base + 1]);
                const SizeType i2 = static_cast<SizeType>(indices_[base + 2]);
                BvhAabb& box = boxes[triangle];
                for (int axis = 0; axis < 3; ++axis)
                {
                    const Float32 a = positions_[i0 * 3 + static_cast<SizeType>(axis)];
                    const Float32 b = positions_[i1 * 3 + static_cast<SizeType>(axis)];
                    const Float32 c = positions_[i2 * 3 + static_cast<SizeType>(axis)];
                    box.Min[axis] = (a < b) ? ((a < c) ? a : c) : ((b < c) ? b : c);
                    box.Max[axis] = (a > b) ? ((a > c) ? a : c) : ((b > c) ? b : c);
                }
            }
            return bvh.Build(boxes.data(), boxes.size());
        }

        /// <summary>射线与网格的最近命中（BVH 候选筛选）。</summary>
        /// <param name="bvh">由本网格 BuildBvh 生成的层次（顺序必须一致）。</param>
        [[nodiscard]] bool IntersectRayAccelerated(const Bvh& bvh, const Float32 origin[3],
                                                   const Float32 direction[3],
                                                   Float32 maxDistance, UInt32& triangle,
                                                   Float32& distance, Float32& u,
                                                   Float32& v) const noexcept
        {
            if (!valid_ || origin == nullptr || direction == nullptr || maxDistance < 0.0f
                || bvh.PrimitiveCount() != TriangleCount())
            {
                return false;
            }
            bool found = false;
            Float32 bestDistance = maxDistance;
            UInt32 bestTriangle = 0xFFFFFFFFu;
            Float32 bestU = 0.0f;
            Float32 bestV = 0.0f;
            const bool completed = bvh.ForEachCandidate(
                origin, direction, maxDistance,
                [&](UInt32 index) -> bool
                {
                    const SizeType base = static_cast<SizeType>(index) * 3;
                    const SizeType i0 = static_cast<SizeType>(indices_[base]);
                    const SizeType i1 = static_cast<SizeType>(indices_[base + 1]);
                    const SizeType i2 = static_cast<SizeType>(indices_[base + 2]);
                    Float32 hitDistance = 0.0f;
                    Float32 hitU = 0.0f;
                    Float32 hitV = 0.0f;
                    if (!RayIntersection::RayTriangle(origin, direction,
                                                      positions_.data() + i0 * 3,
                                                      positions_.data() + i1 * 3,
                                                      positions_.data() + i2 * 3,
                                                      bestDistance, false,
                                                      hitDistance, hitU, hitV))
                    {
                        return true;
                    }
                    if (!found || hitDistance < bestDistance - 1.0e-5f
                        || (hitDistance <= bestDistance + 1.0e-5f && index < bestTriangle))
                    {
                        found = true;
                        bestDistance = hitDistance;
                        bestTriangle = index;
                        bestU = hitU;
                        bestV = hitV;
                    }
                    return true;
                });
            (void)completed;
            if (!found)
            {
                return false;
            }
            triangle = bestTriangle;
            distance = bestDistance;
            u = bestU;
            v = bestV;
            return true;
        }

        /// <summary>射线与网格的最近命中（全量遍历）。</summary>
        [[nodiscard]] bool IntersectRay(const Float32 origin[3], const Float32 direction[3],
                                        Float32 maxDistance, UInt32& triangle,
                                        Float32& distance, Float32& u, Float32& v) const noexcept
        {
            if (!valid_ || origin == nullptr || direction == nullptr || maxDistance < 0.0f)
            {
                return false;
            }
            bool found = false;
            Float32 bestDistance = maxDistance;
            UInt32 bestTriangle = 0xFFFFFFFFu;
            Float32 bestU = 0.0f;
            Float32 bestV = 0.0f;
            const SizeType triangles = TriangleCount();
            for (SizeType index = 0; index < triangles; ++index)
            {
                const SizeType base = index * 3;
                const SizeType i0 = static_cast<SizeType>(indices_[base]);
                const SizeType i1 = static_cast<SizeType>(indices_[base + 1]);
                const SizeType i2 = static_cast<SizeType>(indices_[base + 2]);
                Float32 hitDistance = 0.0f;
                Float32 hitU = 0.0f;
                Float32 hitV = 0.0f;
                if (!RayIntersection::RayTriangle(origin, direction,
                                                  positions_.data() + i0 * 3,
                                                  positions_.data() + i1 * 3,
                                                  positions_.data() + i2 * 3,
                                                  bestDistance, false,
                                                  hitDistance, hitU, hitV))
                {
                    continue;
                }
                if (!found || hitDistance < bestDistance - 1.0e-5f
                    || (hitDistance <= bestDistance + 1.0e-5f && index < bestTriangle))
                {
                    found = true;
                    bestDistance = hitDistance;
                    bestTriangle = static_cast<UInt32>(index);
                    bestU = hitU;
                    bestV = hitV;
                }
            }
            if (!found)
            {
                return false;
            }
            triangle = bestTriangle;
            distance = bestDistance;
            u = bestU;
            v = bestV;
            return true;
        }

    private:
        std::vector<Float32> positions_;
        std::vector<UInt32> indices_;
        BvhAabb bounds_;
        bool valid_ = false;
    };
}  // namespace ASL::Graphics
