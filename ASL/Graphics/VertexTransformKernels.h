#pragma once

// ============================================================================
//  ASL/Graphics/VertexTransformKernels.h
//  顶点批量变换：4 顶点 SoA × 4x4 矩阵、法线 3x3 变换与归一化（SSE2）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  CPU 侧蒙皮、粒子更新、包围盒重建都要把一批顶点乘同一个矩阵。AoS 布局下
//  每个顶点三次点积；把 4 个顶点按轴拆成 SoA 后，SSE2 一次就能算出 4 个顶点
//  的同一个分量，三次乘加得到 x/y/z。法线只用线性部分（不含平移），最后按需
//  归一化。
//
//  规则
//  * 矩阵行主序 16 个 Float32，按列向量约定：p' = M × (p, 1)；
//  * 位置用 3 列 + 平移列；法线用 3x3 线性部分，不加平移；
//  * 归一化时长度为 0 的法线输出 0，避免产生 NaN。
//
//  边界
//  --------------------------------------------------------------------------
//  指针为空时不做写；顶点数固定 4（SoA 布局），不足 4 个由调用方补零。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define ASL_VERTEX_SSE2 1
#else
#define ASL_VERTEX_SSE2 0
#endif

namespace ASL::Graphics
{
    /// <summary>4 个顶点的 SoA 包（Position[axis][lane]）。</summary>
    struct VertexPacket4 final
    {
        /// <summary>位置分量。</summary>
        Float32 Position[3][4]{};
        /// <summary>法线分量。</summary>
        Float32 Normal[3][4]{};
    };

    /// <summary>顶点变换内核。</summary>
    class VertexTransformKernels final
    {
    public:
        /// <summary>当前编译单元是否启用 SSE2。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#if ASL_VERTEX_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>构造 <c>VertexTransformKernels</c>：按参数初始化实例。</summary>
        VertexTransformKernels() = delete;

        /// <summary>变换 4 个位置（含平移列）。</summary>
        static void TransformPositions(const Float32* matrix, const VertexPacket4& input,
                                        VertexPacket4& output) noexcept
        {
            if (matrix == nullptr) { return; }
            for (UInt32 axis = 0; axis < 3; ++axis)
            {
                const Float32* row = matrix + axis * 4;
                for (UInt32 lane = 0; lane < 4; ++lane)
                {
                    output.Position[axis][lane] =
                        row[0] * input.Position[0][lane]
                        + row[1] * input.Position[1][lane]
                        + row[2] * input.Position[2][lane]
                        + row[3];
                }
            }
#if ASL_VERTEX_SSE2
            // 上面是标量口径；SSE2 版本按 4 lane 并行重算，结果一致
            const __m128 x = _mm_loadu_ps(input.Position[0]);
            const __m128 y = _mm_loadu_ps(input.Position[1]);
            const __m128 z = _mm_loadu_ps(input.Position[2]);
            for (UInt32 axis = 0; axis < 3; ++axis)
            {
                const Float32* row = matrix + axis * 4;
                __m128 value = _mm_set1_ps(row[3]);
                value = _mm_add_ps(value, _mm_mul_ps(x, _mm_set1_ps(row[0])));
                value = _mm_add_ps(value, _mm_mul_ps(y, _mm_set1_ps(row[1])));
                value = _mm_add_ps(value, _mm_mul_ps(z, _mm_set1_ps(row[2])));
                _mm_storeu_ps(output.Position[axis], value);
            }
#endif
        }

        /// <summary>变换 4 个法线（3x3 线性部分，不归一化）。</summary>
        static void TransformNormals(const Float32* normalMatrix,
                                      const VertexPacket4& input,
                                      VertexPacket4& output) noexcept
        {
            if (normalMatrix == nullptr) { return; }
#if ASL_VERTEX_SSE2
            const __m128 x = _mm_loadu_ps(input.Normal[0]);
            const __m128 y = _mm_loadu_ps(input.Normal[1]);
            const __m128 z = _mm_loadu_ps(input.Normal[2]);
            for (UInt32 axis = 0; axis < 3; ++axis)
            {
                const Float32* row = normalMatrix + axis * 3;
                __m128 value = _mm_mul_ps(x, _mm_set1_ps(row[0]));
                value = _mm_add_ps(value, _mm_mul_ps(y, _mm_set1_ps(row[1])));
                value = _mm_add_ps(value, _mm_mul_ps(z, _mm_set1_ps(row[2])));
                _mm_storeu_ps(output.Normal[axis], value);
            }
#else
            for (UInt32 axis = 0; axis < 3; ++axis)
            {
                const Float32* row = normalMatrix + axis * 3;
                for (UInt32 lane = 0; lane < 4; ++lane)
                {
                    output.Normal[axis][lane] =
                        row[0] * input.Normal[0][lane]
                        + row[1] * input.Normal[1][lane]
                        + row[2] * input.Normal[2][lane];
                }
            }
#endif
        }

        /// <summary>逐 lane 归一化法线；长度为 0 时输出 0。</summary>
        static void NormalizeNormals(VertexPacket4& packet) noexcept
        {
            for (UInt32 lane = 0; lane < 4; ++lane)
            {
                const Float32 x = packet.Normal[0][lane];
                const Float32 y = packet.Normal[1][lane];
                const Float32 z = packet.Normal[2][lane];
                const Float32 length = std::sqrt(x * x + y * y + z * z);
                const Float32 inverse = (length > 0.0f) ? (1.0f / length) : 0.0f;
                packet.Normal[0][lane] = x * inverse;
                packet.Normal[1][lane] = y * inverse;
                packet.Normal[2][lane] = z * inverse;
            }
        }
    };
}  // namespace ASL::Graphics
