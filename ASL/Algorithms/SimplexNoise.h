#pragma once

// ============================================================================
//  ASL/Algorithms/SimplexNoise.h
//  Simplex 噪声（2D/3D）与分形叠加
//
//  背景
//  --------------------------------------------------------------------------
//  Simplex 噪声把空间划分为单纯形，在每个顶点用梯度与距离核做插值，
//  相比经典 Perlin 噪声在二维/三维下计算量更低、方向性伪影更少。
//  本模块使用 256 项置换表（种子化 Fisher-Yates 洗牌并复制一倍以避免取模），
//  二维取 8 个梯度、三维取 12 个梯度；输出约在 -1..1。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 相同种子结果完全确定；不同种子在非格点处通常不同；
//  * 整数格点上的噪声为 0；输出不保证严格落在 -1..1，但偏差很小；
//  * 分形叠加按增益/频率逐层累加并除以振幅总和，octaves 限 1..16；
//  * 本模块无状态、可并发调用；构造后置换表只读。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>Simplex 噪声生成器。</summary>
    class SimplexNoise final
    {
    public:
        /// <summary>用种子构造。</summary>
        /// <param name="seed">洗牌种子；相同种子结果相同。</param>
        explicit SimplexNoise(UInt64 seed = 0) noexcept
        {
            for (SizeType index = 0; index < 256; ++index)
            {
                perm_[index] = static_cast<UInt8>(index);
            }
            UInt64 state = seed + 0x9E3779B97F4A7C15ull;
            for (SizeType index = 255; index > 0; --index)
            {
                state += 0x9E3779B97F4A7C15ull;
                UInt64 value = state;
                value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
                value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
                value ^= value >> 31;
                const SizeType target = static_cast<SizeType>(value)
                                        % (index + 1);
                const UInt8 temporary = perm_[index];
                perm_[index] = perm_[target];
                perm_[target] = temporary;
            }
            for (SizeType index = 0; index < 256; ++index)
            {
                perm_[256 + index] = perm_[index];
            }
        }

        /// <summary>二维噪声。</summary>
        /// <param name="x">X 坐标。</param>
        /// <param name="y">Y 坐标。</param>
        /// <returns>约 -1..1 的值。</returns>
        [[nodiscard]] float Noise2(float x, float y) const noexcept
        {
            constexpr float F2 = 0.3660254037844386f;
            constexpr float G2 = 0.21132486540518713f;
            const float skew = (x + y) * F2;
            const int i = FastFloor(x + skew);
            const int j = FastFloor(y + skew);
            const float unskew = static_cast<float>(i + j) * G2;
            const float x0 = x - (static_cast<float>(i) - unskew);
            const float y0 = y - (static_cast<float>(j) - unskew);
            int i1 = 0;
            int j1 = 1;
            if (x0 > y0)
            {
                i1 = 1;
                j1 = 0;
            }
            const float x1 = x0 - static_cast<float>(i1) + G2;
            const float y1 = y0 - static_cast<float>(j1) + G2;
            const float x2 = x0 - 1.0f + 2.0f * G2;
            const float y2 = y0 - 1.0f + 2.0f * G2;
            const int ii = i & 255;
            const int jj = j & 255;
            const float n0 = Corner2(perm_[ii + perm_[jj]], x0, y0);
            const float n1 =
                Corner2(perm_[ii + i1 + perm_[jj + j1]], x1, y1);
            const float n2 = Corner2(perm_[ii + 1 + perm_[jj + 1]], x2, y2);
            return 70.0f * (n0 + n1 + n2);
        }

        /// <summary>三维噪声。</summary>
        /// <param name="x">X 坐标。</param>
        /// <param name="y">Y 坐标。</param>
        /// <param name="z">Z 坐标。</param>
        /// <returns>约 -1..1 的值。</returns>
        [[nodiscard]] float Noise3(float x, float y, float z) const noexcept
        {
            constexpr float F3 = 1.0f / 3.0f;
            constexpr float G3 = 1.0f / 6.0f;
            const float skew = (x + y + z) * F3;
            const int i = FastFloor(x + skew);
            const int j = FastFloor(y + skew);
            const int k = FastFloor(z + skew);
            const float unskew =
                static_cast<float>(i + j + k) * G3;
            const float x0 = x - (static_cast<float>(i) - unskew);
            const float y0 = y - (static_cast<float>(j) - unskew);
            const float z0 = z - (static_cast<float>(k) - unskew);
            int i1 = 0;
            int j1 = 0;
            int k1 = 0;
            int i2 = 0;
            int j2 = 0;
            int k2 = 0;
            if (x0 >= y0)
            {
                if (y0 >= z0)
                {
                    i1 = 1;
                    i2 = 1;
                    j2 = 1;
                }
                else if (x0 >= z0)
                {
                    i1 = 1;
                    i2 = 1;
                    k2 = 1;
                }
                else
                {
                    k1 = 1;
                    i2 = 1;
                    k2 = 1;
                }
            }
            else
            {
                if (y0 < z0)
                {
                    k1 = 1;
                    j2 = 1;
                    k2 = 1;
                }
                else if (x0 < z0)
                {
                    j1 = 1;
                    j2 = 1;
                    k2 = 1;
                }
                else
                {
                    j1 = 1;
                    i2 = 1;
                    j2 = 1;
                }
            }
            const float x1 = x0 - static_cast<float>(i1) + G3;
            const float y1 = y0 - static_cast<float>(j1) + G3;
            const float z1 = z0 - static_cast<float>(k1) + G3;
            const float x2 = x0 - static_cast<float>(i2) + 2.0f * G3;
            const float y2 = y0 - static_cast<float>(j2) + 2.0f * G3;
            const float z2 = z0 - static_cast<float>(k2) + 2.0f * G3;
            const float x3 = x0 - 1.0f + 3.0f * G3;
            const float y3 = y0 - 1.0f + 3.0f * G3;
            const float z3 = z0 - 1.0f + 3.0f * G3;
            const int ii = i & 255;
            const int jj = j & 255;
            const int kk = k & 255;
            const float n0 =
                Corner3(perm_[ii + perm_[jj + perm_[kk]]], x0, y0, z0);
            const float n1 = Corner3(
                perm_[ii + i1 + perm_[jj + j1 + perm_[kk + k1]]], x1, y1, z1);
            const float n2 = Corner3(
                perm_[ii + i2 + perm_[jj + j2 + perm_[kk + k2]]], x2, y2, z2);
            const float n3 = Corner3(
                perm_[ii + 1 + perm_[jj + 1 + perm_[kk + 1]]], x3, y3, z3);
            return 32.0f * (n0 + n1 + n2 + n3);
        }

        /// <summary>二维分形叠加。</summary>
        /// <param name="x">X 坐标。</param>
        /// <param name="y">Y 坐标。</param>
        /// <param name="octaves">层数（1..16，超出按边界截断）。</param>
        /// <param name="lacunarity">每层频率倍数。</param>
        /// <param name="gain">每层振幅倍数。</param>
        /// <returns>约 -1..1 的值。</returns>
        [[nodiscard]] float Fractal2(float x, float y, Int32 octaves,
                                     float lacunarity = 2.0f,
                                     float gain = 0.5f) const noexcept
        {
            const Int32 layers = ClampOctaves(octaves);
            float sum = 0.0f;
            float amplitude = 1.0f;
            float frequency = 1.0f;
            float total = 0.0f;
            for (Int32 layer = 0; layer < layers; ++layer)
            {
                sum += amplitude * Noise2(x * frequency, y * frequency);
                total += amplitude;
                amplitude *= gain;
                frequency *= lacunarity;
            }
            return total > 0.0f ? sum / total : 0.0f;
        }

        /// <summary>三维分形叠加。</summary>
        /// <param name="x">X 坐标。</param>
        /// <param name="y">Y 坐标。</param>
        /// <param name="z">Z 坐标。</param>
        /// <param name="octaves">层数（1..16，超出按边界截断）。</param>
        /// <param name="lacunarity">每层频率倍数。</param>
        /// <param name="gain">每层振幅倍数。</param>
        /// <returns>约 -1..1 的值。</returns>
        [[nodiscard]] float Fractal3(float x, float y, float z,
                                     Int32 octaves,
                                     float lacunarity = 2.0f,
                                     float gain = 0.5f) const noexcept
        {
            const Int32 layers = ClampOctaves(octaves);
            float sum = 0.0f;
            float amplitude = 1.0f;
            float frequency = 1.0f;
            float total = 0.0f;
            for (Int32 layer = 0; layer < layers; ++layer)
            {
                sum += amplitude
                       * Noise3(x * frequency, y * frequency, z * frequency);
                total += amplitude;
                amplitude *= gain;
                frequency *= lacunarity;
            }
            return total > 0.0f ? sum / total : 0.0f;
        }

    private:
        /// <summary>向下取整。</summary>
        [[nodiscard]] static int FastFloor(float value) noexcept
        {
            const int truncated = static_cast<int>(value);
            return value < static_cast<float>(truncated) ? truncated - 1
                                                         : truncated;
        }

        /// <summary>层数截断到 1..16。</summary>
        [[nodiscard]] static Int32 ClampOctaves(Int32 octaves) noexcept
        {
            if (octaves < 1)
            {
                return 1;
            }
            return octaves > 16 ? 16 : octaves;
        }

        /// <summary>二维距离核。</summary>
        [[nodiscard]] static float Corner2(UInt8 hash, float x,
                                           float y) noexcept
        {
            float t = 0.5f - x * x - y * y;
            if (t <= 0.0f)
            {
                return 0.0f;
            }
            t *= t;
            return t * t * Grad2(hash, x, y);
        }

        /// <summary>三维距离核。</summary>
        [[nodiscard]] static float Corner3(UInt8 hash, float x, float y,
                                           float z) noexcept
        {
            float t = 0.6f - x * x - y * y - z * z;
            if (t <= 0.0f)
            {
                return 0.0f;
            }
            t *= t;
            return t * t * Grad3(hash, x, y, z);
        }

        /// <summary>八个二维梯度。</summary>
        [[nodiscard]] static float Grad2(UInt8 hash, float x,
                                         float y) noexcept
        {
            switch (hash & 7u)
            {
                case 0:
                    return x + y;
                case 1:
                    return -x + y;
                case 2:
                    return x - y;
                case 3:
                    return -x - y;
                case 4:
                    return x;
                case 5:
                    return -x;
                case 6:
                    return y;
                default:
                    return -y;
            }
        }

        /// <summary>十二个三维梯度。</summary>
        [[nodiscard]] static float Grad3(UInt8 hash, float x, float y,
                                         float z) noexcept
        {
            switch (hash % 12u)
            {
                case 0:
                    return x + y;
                case 1:
                    return -x + y;
                case 2:
                    return x - y;
                case 3:
                    return -x - y;
                case 4:
                    return x + z;
                case 5:
                    return -x + z;
                case 6:
                    return x - z;
                case 7:
                    return -x - z;
                case 8:
                    return y + z;
                case 9:
                    return -y + z;
                case 10:
                    return y - z;
                default:
                    return -y - z;
            }
        }

        /// <summary>置换表（复制一倍）。</summary>
        UInt8 perm_[512];
    };
}  // namespace ASL::Algorithms
