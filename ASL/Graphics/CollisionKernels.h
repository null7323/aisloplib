#pragma once

// ============================================================================
//  ASL/Graphics/CollisionKernels.h
//  4 路批量碰撞检测：球-球 / 盒-盒 / 球-盒（SSE2）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  CPU 侧物理与剔除每帧要判成千上万对包围体。单对标量判定有分支且难向量化；
//  把 4 对按 lane 打包后，距离平方、半径和、区间相交都能用一条 SSE2 指令算完，
//  最后统一收集布尔掩码。
//
//  规则
//  * 球-球：中心距平方 <= (rA + rB)² 即相交（相切算相交）；
//  * 盒-盒：三轴区间都相交才相交（相切算相交）；
//  * 球-盒：把球心夹到盒内得到最近点，距离平方 <= r² 即相交。
//
//  边界
//  --------------------------------------------------------------------------
//  输入为 SoA 布局（[axis][lane]），一次固定 4 对；指针为空时不写输出。
// ============================================================================

#include "../Core/Types.h"
#include "FrustumBatch.h"

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define ASL_COLLISION_SSE2 1
#else
#define ASL_COLLISION_SSE2 0
#endif

namespace ASL::Graphics
{
    /// <summary>4 个球体的 SoA 包。</summary>
    struct SpherePacket4 final
    {
        /// <summary>球心，Center[axis][lane]。</summary>
        Float32 Center[3][4]{};
        /// <summary>半径。</summary>
        Float32 Radius[4]{};
    };

    /// <summary>批量碰撞检测内核。</summary>
    class CollisionKernels final
    {
    public:
        /// <summary>一次处理的对数。</summary>
        static constexpr UInt32 LaneCount = 4;

        /// <summary>构造 <c>CollisionKernels</c>：按参数初始化实例。</summary>
        CollisionKernels() = delete;

        /// <summary>当前编译单元是否启用 SSE2。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#if ASL_COLLISION_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>球-球批量判定。</summary>
        static void SphereSphere(const SpherePacket4& left, const SpherePacket4& right,
                                  bool* hit) noexcept
        {
            if (hit == nullptr) { return; }
#if ASL_COLLISION_SSE2
            __m128 distance = _mm_setzero_ps();
            for (UInt32 axis = 0; axis < 3; ++axis)
            {
                const __m128 delta = _mm_sub_ps(_mm_loadu_ps(left.Center[axis]),
                                                 _mm_loadu_ps(right.Center[axis]));
                distance = _mm_add_ps(distance, _mm_mul_ps(delta, delta));
            }
            const __m128 reach = _mm_add_ps(_mm_loadu_ps(left.Radius),
                                            _mm_loadu_ps(right.Radius));
            const __m128 mask = _mm_cmple_ps(distance, _mm_mul_ps(reach, reach));
            alignas(16) Float32 lanes[LaneCount]{};
            _mm_store_ps(lanes, mask);
            for (UInt32 lane = 0; lane < LaneCount; ++lane)
            {
                hit[lane] = (lanes[lane] != 0.0f);
            }
#else
            for (UInt32 lane = 0; lane < LaneCount; ++lane)
            {
                Float32 distance = 0.0f;
                for (UInt32 axis = 0; axis < 3; ++axis)
                {
                    const Float32 delta = left.Center[axis][lane] - right.Center[axis][lane];
                    distance += delta * delta;
                }
                const Float32 reach = left.Radius[lane] + right.Radius[lane];
                hit[lane] = (distance <= reach * reach);
            }
#endif
        }

        /// <summary>盒-盒批量判定（三轴区间相交）。</summary>
        static void AabbAabb(const BoxPacket4& left, const BoxPacket4& right,
                              bool* hit) noexcept
        {
            if (hit == nullptr) { return; }
            for (UInt32 lane = 0; lane < LaneCount; ++lane)
            {
                bool overlap = true;
                for (UInt32 axis = 0; axis < 3; ++axis)
                {
                    if (left.Min[axis][lane] > right.Max[axis][lane]
                        || right.Min[axis][lane] > left.Max[axis][lane])
                    {
                        overlap = false;
                        break;
                    }
                }
                hit[lane] = overlap;
            }
        }

        /// <summary>球-盒批量判定（球心夹到盒内求最近点）。</summary>
        static void SphereAabb(const SpherePacket4& sphere, const BoxPacket4& box,
                                bool* hit) noexcept
        {
            if (hit == nullptr) { return; }
            for (UInt32 lane = 0; lane < LaneCount; ++lane)
            {
                Float32 distance = 0.0f;
                for (UInt32 axis = 0; axis < 3; ++axis)
                {
                    Float32 clamped = sphere.Center[axis][lane];
                    if (clamped < box.Min[axis][lane]) { clamped = box.Min[axis][lane]; }
                    if (clamped > box.Max[axis][lane]) { clamped = box.Max[axis][lane]; }
                    const Float32 delta = sphere.Center[axis][lane] - clamped;
                    distance += delta * delta;
                }
                const Float32 radius = sphere.Radius[lane];
                hit[lane] = (distance <= radius * radius);
            }
        }
    };
}  // namespace ASL::Graphics
