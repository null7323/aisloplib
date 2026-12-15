#pragma once

// ============================================================================
//  ASL/Graphics/FrustumBatch.h
//  批量视锥剔除：4 个 AABB 一次并行判定（SSE2）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  单个 AABB 对 6 个平面做 6 次正顶点判定，场景里几千个盒子就是几万次标量
//  分支。把四个盒子按轴打包成 SoA（BvhRayPacket 风格），一次 SSE2 指令就能
//  同时算四个盒子的正顶点和平面距离，最后统一收集可见掩码。
//
//  规则
//  * 平面方程为 A·x + B·y + C·z + D >= 0 表示内侧；
//  * 判定顶点：法线分量为非负时取 Min，否则取 Max（该点距离最小，最可能在外）；
//  * 任一平面的正顶点距离 < 0 即判为 Outside。
//
//  边界
//  --------------------------------------------------------------------------
//  平面数固定 6，输入按 SoA 布局 Min[axis][lane]、Max[axis][lane]；
//  指针为空时不写输出；SSE2 不可用时自动走标量实现。
// ============================================================================

#include "../Core/Types.h"
#include "Frustum.h"

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define ASL_FRUSTUMBATCH_SSE2 1
#else
#define ASL_FRUSTUMBATCH_SSE2 0
#endif

namespace ASL::Graphics
{
    /// <summary>四个 AABB 的 SoA 包。</summary>
    struct BoxPacket4 final
    {
        /// <summary>最小角，Min[axis][lane]。</summary>
        Float32 Min[3][4]{};
        /// <summary>最大角，Max[axis][lane]。</summary>
        Float32 Max[3][4]{};
    };

    /// <summary>批量视锥剔除内核。</summary>
    class FrustumBatch final
    {
    public:
        /// <summary>平面数。</summary>
        static constexpr UInt32 PlaneCount = 6;
        /// <summary>一次处理的盒子数。</summary>
        static constexpr UInt32 LaneCount = 4;
        /// <summary>当前编译单元是否启用 SSE2。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#if ASL_FRUSTUMBATCH_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>构造 <c>FrustumBatch</c>：按参数初始化实例。</summary>
        FrustumBatch() = delete;

        /// <summary>判定四个盒子，可见性写入 visible[4]。</summary>
        static void Cull4(const FrustumPlane* planes, const BoxPacket4& boxes,
                           bool* visible) noexcept
        {
            if (planes == nullptr || visible == nullptr) { return; }
            bool result[LaneCount] = {true, true, true, true};

#if ASL_FRUSTUMBATCH_SSE2
            const __m128 zero = _mm_setzero_ps();
            __m128 outside = zero;
            for (UInt32 plane = 0; plane < PlaneCount; ++plane)
            {
                const FrustumPlane& item = planes[plane];
                const __m128 va = _mm_set1_ps(item.A);
                const __m128 vb = _mm_set1_ps(item.B);
                const __m128 vc = _mm_set1_ps(item.C);
                __m128 distance = _mm_set1_ps(item.D);
                const bool axesPositive[3] = {item.A >= 0.0f, item.B >= 0.0f,
                                              item.C >= 0.0f};
                const __m128* factors[3] = {&va, &vb, &vc};
                for (UInt32 axis = 0; axis < 3; ++axis)
                {
                    const __m128 lower = _mm_loadu_ps(boxes.Min[axis]);
                    const __m128 upper = _mm_loadu_ps(boxes.Max[axis]);
                    // 取"最可能被判在外面"的顶点：法线为非负时用 Min，
                    // 否则用 Max。写反会把明显在视锥外的盒子判成可见。
                    const __m128 outsideVertex = axesPositive[axis] ? lower : upper;
                    distance = _mm_add_ps(distance,
                        _mm_mul_ps(*factors[axis], outsideVertex));
                }
                outside = _mm_or_ps(outside, _mm_cmplt_ps(distance, zero));
            }
            alignas(16) Float32 mask[LaneCount]{};
            _mm_store_ps(mask, outside);
            for (UInt32 lane = 0; lane < LaneCount; ++lane)
            {
                result[lane] = (mask[lane] == 0.0f);
            }
#else
            for (UInt32 lane = 0; lane < LaneCount; ++lane)
            {
                for (UInt32 plane = 0; plane < PlaneCount; ++plane)
                {
                    const FrustumPlane& item = planes[plane];
                    const Float32 x = (item.A >= 0.0f)
                        ? boxes.Min[0][lane] : boxes.Max[0][lane];
                    const Float32 y = (item.B >= 0.0f)
                        ? boxes.Min[1][lane] : boxes.Max[1][lane];
                    const Float32 z = (item.C >= 0.0f)
                        ? boxes.Min[2][lane] : boxes.Max[2][lane];
                    if (item.A * x + item.B * y + item.C * z + item.D < 0.0f)
                    {
                        result[lane] = false;
                        break;
                    }
                }
            }
#endif
            for (UInt32 lane = 0; lane < LaneCount; ++lane)
            {
                visible[lane] = result[lane];
            }
        }

        /// <summary>返回可见盒子数。</summary>
        [[nodiscard]] static UInt32 CountVisible(const FrustumPlane* planes,
                                                  const BoxPacket4& boxes) noexcept
        {
            bool visible[LaneCount]{};
            Cull4(planes, boxes, visible);
            UInt32 total = 0;
            for (UInt32 lane = 0; lane < LaneCount; ++lane)
            {
                if (visible[lane]) { ++total; }
            }
            return total;
        }
    };
}  // namespace ASL::Graphics
