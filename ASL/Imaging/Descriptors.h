#pragma once

// ============================================================================
//  ASL/Imaging/Descriptors.h
//  局部特征描述子与匹配 —— 对标 cv2.ORB / BRIEF / BFMatcher(NORM_HAMMING)
//
//  能力边界
//  --------------------------------------------------------------------------
//    * ComputeAngle   —— 灰度质心法（ICOG）求主方向，实现旋转不变；
//    * ComputeBrief   —— 256 bit BRIEF，采样点先做 5×5 盒式平滑抗噪；
//    * DescribeOrb    —— 角点列表 → 旋转不变 ORB 描述子；
//    * Match          —— 暴力汉明匹配 + Lowe 次近邻比值检验。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 点对表由固定种子 LCG 生成，同一库版本内完全确定，便于跨图像比对；
//  2. 采样用 Processing::Integral 的 5×5 盒均值，复杂度与关键点数无关；
//  3. 旋转时先旋转整型偏移再取样，边界用复制钳制，不产生越界读；
//  4. 描述子用 4 个 UInt64 内联存储（32 字节），避免堆分配。
// ============================================================================

#include "Features.h"
#include "Processing.h"

#include <algorithm>
#include <bit>
#include <cmath>

#if ASL_ENABLE_DRAWING

namespace ASL::Imaging
{
    /// <summary>256 位二进制描述子。</summary>
    struct BriefDescriptor final
    {
        /// <summary>描述子位数。</summary>
        static constexpr SizeType BitCount = 256;
        /// <summary>64 位字个数。</summary>
        static constexpr SizeType WordCount = 4;

        /// <summary>位数据（低位在前）。</summary>
        UInt64 Words[WordCount] = { 0u, 0u, 0u, 0u };

        /// <summary>读取一位。</summary>
        /// <param name="index">位下标，取值 0..255。</param>
        /// <returns>该位的值。</returns>
        [[nodiscard]] bool GetBit(SizeType index) const noexcept
        {
            if (index >= BitCount)
            {
                return false;
            }
            return ((Words[index / 64] >> (index % 64)) & 1ull) != 0ull;
        }

        /// <summary>设置一位。</summary>
        /// <param name="index">位下标，取值 0..255。</param>
        /// <param name="value">位值。</param>
        void SetBit(SizeType index, bool value) noexcept
        {
            if (index >= BitCount)
            {
                return;
            }
            const UInt64 mask = 1ull << (index % 64);
            if (value)
            {
                Words[index / 64] |= mask;
            }
            else
            {
                Words[index / 64] &= ~mask;
            }
        }

        /// <summary>汉明距离。</summary>
        /// <param name="other">另一个描述子。</param>
        /// <returns>不同位的个数。</returns>
        [[nodiscard]] UInt32 HammingDistance(const BriefDescriptor& other) const noexcept
        {
            UInt32 result = 0;
            for (SizeType index = 0; index < WordCount; ++index)
            {
                result += static_cast<UInt32>(std::popcount(Words[index] ^ other.Words[index]));
            }
            return result;
        }
    };

    /// <summary>一条描述子匹配。</summary>
    struct DescriptorMatch final
    {
        /// <summary>查询集合中的下标。</summary>
        SizeType QueryIndex = 0;
        /// <summary>训练集合中的下标。</summary>
        SizeType TrainIndex = 0;
        /// <summary>汉明距离。</summary>
        UInt32 Distance = 0;
        /// <summary>最近 / 次近距离之比。</summary>
        Float64 Ratio = 1.0;
    };

    /// <summary>ORB / BRIEF 描述子与匹配。</summary>
    class Descriptors final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        Descriptors() = delete;

        /// <summary>灰度质心法计算关键点主方向。</summary>
        /// <param name="source">灰度图。</param>
        /// <param name="x">关键点列下标。</param>
        /// <param name="y">关键点行下标。</param>
        /// <param name="radius">矩窗口半径。</param>
        /// <returns>弧度方向；图像为空或全黑窗口返回 0。</returns>
        [[nodiscard]] static Float64 ComputeAngle(const GrayImage& source, SizeType x,
                                                  SizeType y, SizeType radius = 15)
        {
            if (source.IsEmpty() || x >= source.Width() || y >= source.Height())
            {
                return 0.0;
            }
            const Int64 cx = static_cast<Int64>(x);
            const Int64 cy = static_cast<Int64>(y);
            const Int64 r = static_cast<Int64>(radius);
            Float64 m10 = 0.0;
            Float64 m01 = 0.0;
            for (Int64 dy = -r; dy <= r; ++dy)
            {
                for (Int64 dx = -r; dx <= r; ++dx)
                {
                    const Int64 sx = cx + dx;
                    const Int64 sy = cy + dy;
                    if (sx < 0 || sy < 0 || sx >= static_cast<Int64>(source.Width()) ||
                        sy >= static_cast<Int64>(source.Height()))
                    {
                        continue;
                    }
                    const Float64 intensity = static_cast<Float64>(
                        source.At(static_cast<SizeType>(sx), static_cast<SizeType>(sy)));
                    m10 += static_cast<Float64>(dx) * intensity;
                    m01 += static_cast<Float64>(dy) * intensity;
                }
            }
            if (m10 == 0.0 && m01 == 0.0)
            {
                return 0.0;
            }
            return std::atan2(m01, m10);
        }

        /// <summary>在指定角度下计算 256 位 BRIEF 描述子。</summary>
        /// <param name="source">灰度图。</param>
        /// <param name="x">关键点列下标。</param>
        /// <param name="y">关键点行下标。</param>
        /// <param name="angle">主方向（弧度）。</param>
        /// <returns>描述子；图像为空时全零。</returns>
        [[nodiscard]] static BriefDescriptor ComputeBrief(const GrayImage& source,
                                                         SizeType x, SizeType y,
                                                         Float64 angle = 0.0)
        {
            BriefDescriptor descriptor;
            if (source.IsEmpty() || x >= source.Width() || y >= source.Height())
            {
                return descriptor;
            }
            const Image<UInt64> integral = Integral(source);
            const Float64 cosine = std::cos(angle);
            const Float64 sine = std::sin(angle);
            const auto points = Pattern();
            for (SizeType bit = 0; bit < BriefDescriptor::BitCount; ++bit)
            {
                const Int32 ax = points[bit * 4];
                const Int32 ay = points[bit * 4 + 1];
                const Int32 bx = points[bit * 4 + 2];
                const Int32 by = points[bit * 4 + 3];
                const Float64 first = BoxMean(integral, source,
                    static_cast<Int64>(x) + RotateX(ax, ay, cosine, sine),
                    static_cast<Int64>(y) + RotateY(ax, ay, cosine, sine));
                const Float64 second = BoxMean(integral, source,
                    static_cast<Int64>(x) + RotateX(bx, by, cosine, sine),
                    static_cast<Int64>(y) + RotateY(bx, by, cosine, sine));
                descriptor.SetBit(bit, first < second);
            }
            return descriptor;
        }

        /// <summary>旋转不变 ORB 描述子（自动求主方向）。</summary>
        /// <param name="source">灰度图。</param>
        /// <param name="x">关键点列下标。</param>
        /// <param name="y">关键点行下标。</param>
        /// <returns>描述子。</returns>
        [[nodiscard]] static BriefDescriptor ComputeOrb(const GrayImage& source,
                                                       SizeType x, SizeType y)
        {
            return ComputeBrief(source, x, y, ComputeAngle(source, x, y));
        }

        /// <summary>为角点列表批量生成 ORB 描述子。</summary>
        /// <param name="source">灰度图。</param>
        /// <param name="corners">角点列表。</param>
        /// <param name="rotationInvariant">false 时使用固定 0 角度（纯 BRIEF）。</param>
        /// <returns>与角点等长的描述子列表。</returns>
        [[nodiscard]] static Collections::List<BriefDescriptor> DescribeOrb(
            const GrayImage& source, const Collections::List<Corner>& corners,
            bool rotationInvariant = true)
        {
            Collections::List<BriefDescriptor> result;
            for (SizeType index = 0; index < corners.Count(); ++index)
            {
                const Corner& corner = corners[index];
                result.PushBack(rotationInvariant
                                    ? ComputeOrb(source, corner.X, corner.Y)
                                    : ComputeBrief(source, corner.X, corner.Y, 0.0));
            }
            return result;
        }

        /// <summary>暴力汉明匹配 + Lowe 比值检验。</summary>
        /// <param name="query">查询描述子集合。</param>
        /// <param name="train">训练描述子集合。</param>
        /// <param name="ratioThreshold">最近/次近距离的接受阈值，0 表示不做比值检验。</param>
        /// <param name="maxDistance">允许的最大汉明距离。</param>
        /// <returns>按查询下标升序的匹配列表。</returns>
        [[nodiscard]] static Collections::List<DescriptorMatch> Match(
            const Collections::List<BriefDescriptor>& query,
            const Collections::List<BriefDescriptor>& train,
            Float64 ratioThreshold = 0.75, UInt32 maxDistance = 256)
        {
            Collections::List<DescriptorMatch> result;
            if (query.IsEmpty() || train.IsEmpty())
            {
                return result;
            }
            for (SizeType q = 0; q < query.Count(); ++q)
            {
                UInt32 best = 0xFFFFFFFFu;
                UInt32 second = 0xFFFFFFFFu;
                SizeType bestIndex = 0;
                for (SizeType t = 0; t < train.Count(); ++t)
                {
                    const UInt32 distance = query[q].HammingDistance(train[t]);
                    if (distance < best)
                    {
                        second = best;
                        best = distance;
                        bestIndex = t;
                    }
                    else if (distance < second)
                    {
                        second = distance;
                    }
                }
                const bool uniqueEnough = second == 0xFFFFFFFFu ||
                                          ratioThreshold <= 0.0 ||
                                          static_cast<Float64>(best) <
                                              ratioThreshold * static_cast<Float64>(second);
                if (best <= maxDistance && uniqueEnough)
                {
                    DescriptorMatch match;
                    match.QueryIndex = q;
                    match.TrainIndex = bestIndex;
                    match.Distance = best;
                    match.Ratio = second == 0xFFFFFFFFu
                                      ? 0.0
                                      : static_cast<Float64>(best) /
                                            static_cast<Float64>(second);
                    result.PushBack(match);
                }
            }
            return result;
        }

    private:
        /// <summary>旋转后的横坐标偏移。</summary>
        /// <param name="dx">原始横向偏移。</param>
        /// <param name="dy">原始纵向偏移。</param>
        /// <param name="cosine">方向余弦。</param>
        /// <param name="sine">方向正弦。</param>
        /// <returns>取整后的横向偏移。</returns>
        [[nodiscard]] static Int64 RotateX(Int32 dx, Int32 dy, Float64 cosine,
                                           Float64 sine) noexcept
        {
            return static_cast<Int64>(std::lround(static_cast<Float64>(dx) * cosine -
                                                  static_cast<Float64>(dy) * sine));
        }

        /// <summary>旋转后的纵坐标偏移。</summary>
        /// <param name="dx">原始横向偏移。</param>
        /// <param name="dy">原始纵向偏移。</param>
        /// <param name="cosine">方向余弦。</param>
        /// <param name="sine">方向正弦。</param>
        /// <returns>取整后的纵向偏移。</returns>
        [[nodiscard]] static Int64 RotateY(Int32 dx, Int32 dy, Float64 cosine,
                                           Float64 sine) noexcept
        {
            return static_cast<Int64>(std::lround(static_cast<Float64>(dx) * sine +
                                                  static_cast<Float64>(dy) * cosine));
        }

        /// <summary>5×5 盒均值（边界复制钳制）。</summary>
        /// <param name="integral">积分图。</param>
        /// <param name="source">原图（仅用尺寸）。</param>
        /// <param name="x">采样列（可为负或越界）。</param>
        /// <param name="y">采样行（可为负或越界）。</param>
        /// <returns>局部平均灰度。</returns>
        [[nodiscard]] static Float64 BoxMean(const Image<UInt64>& integral,
                                             const GrayImage& source,
                                             Int64 x, Int64 y)
        {
            const Int64 width = static_cast<Int64>(source.Width());
            const Int64 height = static_cast<Int64>(source.Height());
            // 先把采样点钳到图像内，再取 5×5 窗口；否则整块落在界外会退化成 0，
            // 使边界关键点的描述子失去区分度。
            const Int64 cx = x < 0 ? 0 : (x > width - 1 ? width - 1 : x);
            const Int64 cy = y < 0 ? 0 : (y > height - 1 ? height - 1 : y);
            const Int64 left = cx - 2 < 0 ? 0 : cx - 2;
            const Int64 right = cx + 3 > width ? width : cx + 3;
            const Int64 top = cy - 2 < 0 ? 0 : cy - 2;
            const Int64 bottom = cy + 3 > height ? height : cy + 3;
            const SizeType area = static_cast<SizeType>((right - left) * (bottom - top));
            if (area == 0)
            {
                return 0.0;
            }
            const UInt64 sum = IntegralSum(integral, static_cast<SizeType>(left),
                                           static_cast<SizeType>(top),
                                           static_cast<SizeType>(right),
                                           static_cast<SizeType>(bottom));
            return static_cast<Float64>(sum) / static_cast<Float64>(area);
        }

        /// <summary>确定性的 256 组点对（LCG 生成，范围 [-16,16]）。</summary>
        /// <returns>长度 1024 的扁平数组，每 4 个元素为一对点。</returns>
        [[nodiscard]] static std::vector<Int32> Pattern()
        {
            std::vector<Int32> points;
            points.reserve(BriefDescriptor::BitCount * 4);
            UInt64 state = 0x9E3779B97F4A7C15ull;
            for (SizeType index = 0; index < BriefDescriptor::BitCount * 4; ++index)
            {
                state = state * 6364136223846793005ull + 1442695040888963407ull;
                const UInt32 bits = static_cast<UInt32>(state >> 33);
                points.push_back(static_cast<Int32>(bits % 33u) - 16);
            }
            return points;
        }
    };
}  // namespace ASL::Imaging

#endif  // ASL_ENABLE_DRAWING
