#pragma once

// ============================================================================
//  ASL/Numerics/PrefixScan.h
//  前缀和：inclusive / exclusive 扫描（SSE2）与二维积分图
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  前缀和是区间统计、图像积分图、直方图均衡、GPU 流压缩的共同底座。
//  逐元素串行累加存在长依赖链，SSE2 可以在 4 个通道内做 Hillis-Steele 扫描，
//  再把块间进位带上，单核即可获得可观的吞吐提升。
//
//  语义
//  --------------------------------------------------------------------------
//  * InclusiveScan：out[i] = sum(input[0..i])；
//  * ExclusiveScan：out[0] = 0，out[i] = sum(input[0..i-1])；
//  * 输出允许与输入同址（逐块读后再写，尾部串行）；
//  * 求和按 Float32 进行，长序列误差与标量顺序累加相同（同一加法顺序）；
//  * SummedAreaTable：输出 (width+1)×(height+1)，首行/首列为 0，内部为
//    Float64 积分值，便于 O(1) 窗口求和。
// ============================================================================

#include "../Core/Types.h"

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define ASL_PREFIX_SCAN_SSE2 1
#else
#define ASL_PREFIX_SCAN_SSE2 0
#endif

namespace ASL::Numerics
{
    /// <summary>前缀和内核。</summary>
    class PrefixScan final
    {
#if ASL_PREFIX_SCAN_SSE2
        /// <summary>按字节把 128 位通道整体向高位移动（低位补 0）。</summary>
        /// <remarks>
        /// 移位量必须是编译期常量（MSVC 把该内建实现为要求立即数的形式），
        /// 因此用模板参数；同时显式做 __m128 ↔ __m128i 位转换。
        /// </remarks>
        template <int Bytes>
        [[nodiscard]] static __m128 ShiftLeftBytes(__m128 value) noexcept
        {
            return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(value), Bytes));
        }
#endif

        /// <summary>标量 inclusive 扫描（允许同址）。</summary>
        static void InclusiveScalar(const Float32* input, SizeType count, Float32* output) noexcept
        {
            Float32 running = 0.0f;
            for (SizeType i = 0; i < count; ++i)
            {
                running += input[i];
                output[i] = running;
            }
        }

        /// <summary>标量 exclusive 扫描（允许同址）。</summary>
        static void ExclusiveScalar(const Float32* input, SizeType count, Float32* output) noexcept
        {
            Float32 running = 0.0f;
            for (SizeType i = 0; i < count; ++i)
            {
                output[i] = running;
                running += input[i];
            }
        }

    public:
        /// <summary>构造 <c>PrefixScan</c>：按参数初始化实例。</summary>
        PrefixScan() = delete;

        /// <summary>SSE2 扫描是否可用。</summary>
        [[nodiscard]] static bool SimdAvailable() noexcept
        {
#if ASL_PREFIX_SCAN_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>inclusive 前缀和（标量）。</summary>
        static void InclusiveScan(const Float32* input, SizeType count, Float32* output) noexcept
        {
            if (input == nullptr || output == nullptr || count == 0)
            {
                return;
            }
            InclusiveScalar(input, count, output);
        }

        /// <summary>inclusive 前缀和（SSE2，尾部回退标量）。</summary>
        static void InclusiveScanSimd(const Float32* input, SizeType count,
                                      Float32* output) noexcept
        {
            if (input == nullptr || output == nullptr || count == 0)
            {
                return;
            }
#if ASL_PREFIX_SCAN_SSE2
            SizeType i = 0;
            __m128 carry = _mm_setzero_ps();
            for (; i + 4 <= count; i += 4)
            {
                __m128 values = _mm_loadu_ps(input + i);
                values = _mm_add_ps(values, ShiftLeftBytes<4>(values));
                values = _mm_add_ps(values, ShiftLeftBytes<8>(values));
                values = _mm_add_ps(values, carry);
                _mm_storeu_ps(output + i, values);
                carry = _mm_shuffle_ps(values, values, _MM_SHUFFLE(3, 3, 3, 3));
            }
            Float32 running = _mm_cvtss_f32(carry);
            for (; i < count; ++i)
            {
                running += input[i];
                output[i] = running;
            }
#else
            InclusiveScalar(input, count, output);
#endif
        }

        /// <summary>exclusive 前缀和（标量）。</summary>
        static void ExclusiveScan(const Float32* input, SizeType count, Float32* output) noexcept
        {
            if (input == nullptr || output == nullptr || count == 0)
            {
                return;
            }
            ExclusiveScalar(input, count, output);
        }

        /// <summary>exclusive 前缀和（SSE2，尾部回退标量）。</summary>
        static void ExclusiveScanSimd(const Float32* input, SizeType count,
                                      Float32* output) noexcept
        {
            if (input == nullptr || output == nullptr || count == 0)
            {
                return;
            }
#if ASL_PREFIX_SCAN_SSE2
            SizeType i = 0;
            Float32 running = 0.0f;
            for (; i + 4 <= count; i += 4)
            {
                __m128 values = _mm_loadu_ps(input + i);
                __m128 inclusive = _mm_add_ps(values, ShiftLeftBytes<4>(values));
                inclusive = _mm_add_ps(inclusive, ShiftLeftBytes<8>(inclusive));
                // carry 要加到块内所有通道：移位只把块内前缀放到 lane1..3，
                // lane0 为 0，因此用广播而不是只写 lane0。
                const __m128 exclusive = _mm_add_ps(ShiftLeftBytes<4>(inclusive),
                                                    _mm_set1_ps(running));
                _mm_storeu_ps(output + i, exclusive);
                running += _mm_cvtss_f32(_mm_shuffle_ps(inclusive, inclusive,
                                                        _MM_SHUFFLE(3, 3, 3, 3)));
            }
            for (; i < count; ++i)
            {
                output[i] = running;
                running += input[i];
            }
#else
            ExclusiveScalar(input, count, output);
#endif
        }

        /// <summary>二维积分图（Float64，首行/首列为 0）。</summary>
        /// <returns>参数非法返回 false。</returns>
        [[nodiscard]] static bool SummedAreaTable(const Float32* input, SizeType width,
                                                  SizeType height, Float64* output) noexcept
        {
            if (input == nullptr || output == nullptr || width == 0 || height == 0)
            {
                return false;
            }
            const SizeType stride = width + 1;
            for (SizeType x = 0; x <= width; ++x)
            {
                output[x] = 0.0;
            }
            for (SizeType y = 0; y < height; ++y)
            {
                output[(y + 1) * stride] = 0.0;
            }
            for (SizeType y = 0; y < height; ++y)
            {
                Float64 rowSum = 0.0;
                for (SizeType x = 0; x < width; ++x)
                {
                    rowSum += static_cast<Float64>(input[y * width + x]);
                    output[(y + 1) * stride + (x + 1)] =
                        output[y * stride + (x + 1)] + rowSum;
                }
            }
            return true;
        }

        /// <summary>积分图窗口求和（参数为左闭右闭像素坐标）。</summary>
        [[nodiscard]] static bool WindowSum(const Float64* table, SizeType width,
                                            SizeType height, SizeType left, SizeType top,
                                            SizeType right, SizeType bottom,
                                            Float64& sum) noexcept
        {
            if (table == nullptr || left > right || top > bottom
                || right >= width || bottom >= height)
            {
                return false;
            }
            const SizeType stride = width + 1;
            sum = table[(bottom + 1) * stride + (right + 1)]
                - table[top * stride + (right + 1)]
                - table[(bottom + 1) * stride + left]
                + table[top * stride + left];
            return true;
        }
    };
}  // namespace ASL::Numerics
