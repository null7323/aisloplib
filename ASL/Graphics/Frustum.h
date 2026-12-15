#pragma once

// ============================================================================
//  ASL/Graphics/Frustum.h
//  视锥剔除：从视图投影矩阵提取 6 个平面，判定 AABB / 球体可见性
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  光栅化与 GPU 管线之外，CPU 侧每帧都要先剔除不可见物体，避免把整场景送进
//  绘制或 BVH 查询。本文件用 Gribb-Hartmann 方法从组合矩阵直接提取平面：
//
//      left   = row3 + row0      right = row3 - row0
//      bottom = row3 + row1      top   = row3 - row1
//      near   = row3 + row2      far   = row3 - row2
//
//  约定
//  --------------------------------------------------------------------------
//  * 矩阵为**行优先**存储 16 个 Float32，按列向量约定变换：clip = M × v；
//  * 裁剪空间采用 OpenGL 约定：x、y、z 均落在 [-w, w]（近平面 z = -w）；
//  * 平面法线在构建时归一化，因此 TestSphere 的距离是世界单位；
//  * 盒子与平面的分类用“正顶点 / 负顶点”：正顶点在平面外 → Outside，
//    负顶点在平面外 → Intersecting，全部在内 → Inside；
//  * 构建失败（退化矩阵、零长度法线）时 IsValid 为 false，所有测试返回
//    Outside / false，不会访问未初始化平面。
// ============================================================================

#include "Bvh.h"

#include <cmath>
#include <vector>

namespace ASL::Graphics
{
    /// <summary>视锥平面（A·x + B·y + C·z + D >= 0 为内侧）。</summary>
    struct FrustumPlane final
    {
        /// <summary>法线 X。</summary>
        Float32 A = 0.0f;
        /// <summary>法线 Y。</summary>
        Float32 B = 0.0f;
        /// <summary>法线 Z。</summary>
        Float32 C = 0.0f;
        /// <summary>常数项。</summary>
        Float32 D = 0.0f;
    };

    /// <summary>包围体与视锥的关系。</summary>
    enum class FrustumContainment : UInt8
    {
        /// <summary>完全不可见。</summary>
        Outside = 0,
        /// <summary>与至少一个平面相交。</summary>
        Intersecting = 1,
        /// <summary>完全可见。</summary>
        Inside = 2
    };

    /// <summary>视锥（6 个归一化平面）。</summary>
    class Frustum final
    {
    private:
        /// <summary>左、右、下、上、近、远。</summary>
        FrustumPlane planes_[6] = {};
        /// <summary>是否已成功构建。</summary>
        bool valid_ = false;

        /// <summary>归一化一个平面；退化返回 false。</summary>
        [[nodiscard]] static bool Normalize(FrustumPlane& plane) noexcept
        {
            const Float32 length = std::sqrt(plane.A * plane.A + plane.B * plane.B
                                             + plane.C * plane.C);
            if (!(length > 0.0f))
            {
                return false;
            }
            const Float32 inverse = 1.0f / length;
            plane.A *= inverse;
            plane.B *= inverse;
            plane.C *= inverse;
            plane.D *= inverse;
            return true;
        }

    public:
        /// <summary>从行优先视图投影矩阵构建视锥。</summary>
        /// <param name="matrix">16 个 Float32，行优先，列向量约定。</param>
        /// <returns>成功返回 true；退化矩阵返回 false。</returns>
        [[nodiscard]] bool BuildFromViewProjection(const Float32* matrix) noexcept
        {
            valid_ = false;
            if (matrix == nullptr)
            {
                return false;
            }
            // row3 ± rowN。
            const auto setPlane = [matrix](FrustumPlane& plane, SizeType row, bool add) noexcept
            {
                const Float32 sign = add ? 1.0f : -1.0f;
                plane.A = matrix[12] + sign * matrix[row * 4 + 0];
                plane.B = matrix[13] + sign * matrix[row * 4 + 1];
                plane.C = matrix[14] + sign * matrix[row * 4 + 2];
                plane.D = matrix[15] + sign * matrix[row * 4 + 3];
            };
            setPlane(planes_[0], 0, true);    // left
            setPlane(planes_[1], 0, false);   // right
            setPlane(planes_[2], 1, true);    // bottom
            setPlane(planes_[3], 1, false);   // top
            setPlane(planes_[4], 2, true);    // near
            setPlane(planes_[5], 2, false);   // far
            for (FrustumPlane& plane : planes_)
            {
                if (!Normalize(plane))
                {
                    return false;
                }
            }
            valid_ = true;
            return true;
        }

        /// <summary>是否已成功构建。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return valid_; }

        /// <summary>第 index 个平面（0 左、1 右、2 下、3 上、4 近、5 远）。</summary>
        [[nodiscard]] const FrustumPlane& Plane(SizeType index) const noexcept
        {
            static const FrustumPlane empty;
            return (valid_ && index < 6) ? planes_[index] : empty;
        }

        /// <summary>判定 AABB 与视锥的关系。</summary>
        [[nodiscard]] FrustumContainment TestAabb(const BvhAabb& box) const noexcept
        {
            if (!valid_)
            {
                return FrustumContainment::Outside;
            }
            bool allInside = true;
            for (const FrustumPlane& plane : planes_)
            {
                // 正顶点：沿法线方向最远的角点。
                const Float32 positive =
                    plane.A * (plane.A >= 0.0f ? box.Max[0] : box.Min[0])
                    + plane.B * (plane.B >= 0.0f ? box.Max[1] : box.Min[1])
                    + plane.C * (plane.C >= 0.0f ? box.Max[2] : box.Min[2])
                    + plane.D;
                if (positive < 0.0f)
                {
                    return FrustumContainment::Outside;
                }
                const Float32 negative =
                    plane.A * (plane.A >= 0.0f ? box.Min[0] : box.Max[0])
                    + plane.B * (plane.B >= 0.0f ? box.Min[1] : box.Max[1])
                    + plane.C * (plane.C >= 0.0f ? box.Min[2] : box.Max[2])
                    + plane.D;
                if (negative < 0.0f)
                {
                    allInside = false;
                }
            }
            return allInside ? FrustumContainment::Inside : FrustumContainment::Intersecting;
        }

        /// <summary>AABB 是否至少部分可见。</summary>
        [[nodiscard]] bool IntersectsAabb(const BvhAabb& box) const noexcept
        {
            return TestAabb(box) != FrustumContainment::Outside;
        }

        /// <summary>判定球体与视锥的关系。</summary>
        [[nodiscard]] FrustumContainment TestSphere(const Float32 center[3],
                                                    Float32 radius) const noexcept
        {
            if (!valid_ || center == nullptr || radius < 0.0f)
            {
                return FrustumContainment::Outside;
            }
            bool allInside = true;
            for (const FrustumPlane& plane : planes_)
            {
                const Float32 distance = plane.A * center[0] + plane.B * center[1]
                    + plane.C * center[2] + plane.D;
                if (distance < -radius)
                {
                    return FrustumContainment::Outside;
                }
                if (distance < radius)
                {
                    allInside = false;
                }
            }
            return allInside ? FrustumContainment::Inside : FrustumContainment::Intersecting;
        }

        /// <summary>批量剔除 AABB，把可见下标写入 visible。</summary>
        /// <param name="boxes">包围盒数组。</param>
        /// <param name="count">数量。</param>
        /// <param name="visible">输出下标数组；可为空。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>实际写入的下标数（容量不足时截断）。</returns>
        [[nodiscard]] SizeType CullAabbs(const BvhAabb* boxes, SizeType count,
                                         UInt32* visible, SizeType capacity) const noexcept
        {
            if (!valid_ || boxes == nullptr || visible == nullptr || capacity == 0)
            {
                return 0;
            }
            SizeType written = 0;
            for (SizeType i = 0; i < count && written < capacity; ++i)
            {
                if (IntersectsAabb(boxes[i]))
                {
                    visible[written] = static_cast<UInt32>(i);
                    ++written;
                }
            }
            return written;
        }
    };

    /// <summary>视锥 + BVH 的层次剔除：先整节点判可见，再逐叶盒子确认。</summary>
    inline SizeType CullBvh(const Bvh& bvh, const Frustum& frustum,
                            UInt32* visible, SizeType capacity)
    {
        if (!frustum.IsValid() || visible == nullptr || capacity == 0
            || bvh.nodes_.empty())
        {
            return 0;
        }
        std::vector<UInt32> stack;
        stack.push_back(0);
        SizeType written = 0;
        while (!stack.empty() && written < capacity)
        {
            const UInt32 index = stack.back();
            stack.pop_back();
            const auto& node = bvh.nodes_[index];
            if (frustum.TestAabb(node.Bounds) == FrustumContainment::Outside)
            {
                continue;
            }
            if (node.Count != 0)
            {
                for (UInt32 i = 0; i < node.Count; ++i)
                {
                    const UInt32 primitive = bvh.indices_[node.Start + i];
                    if (frustum.IntersectsAabb(bvh.boxes_[primitive]))
                    {
                        visible[written] = primitive;
                        ++written;
                    }
                }
            }
            else
            {
                stack.push_back(node.Left);
                stack.push_back(node.Right);
            }
        }
        return written;
    }
}  // namespace ASL::Graphics
