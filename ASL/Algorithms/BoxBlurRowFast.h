// ASL/Algorithms/BoxBlurRowFast.h
// 行 / 列方向的一维盒式模糊
#ifndef ASL_ALGORITHMS_BOXBLURROWFAST_H
#define ASL_ALGORITHMS_BOXBLURROWFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>一维盒式（均值）模糊。</summary>
    /// <remarks>
    /// 边界采用钳位复制，窗口宽度为 2 * radius + 1；滑动窗口每次只做一减一加，
    /// 因此耗时与半径无关。半径不小于可用长度时退化为整行 / 整列平均。
    /// </remarks>
    class BoxBlurRowFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BoxBlurRowFast() = delete;
        /// <summary>按等效标准差推荐盒式半径。</summary>
        /// <param name="sigma">等效标准差，非正数视为 0。</param>
        /// <returns>推荐半径，约为三倍标准差。</returns>
        [[nodiscard]] static SizeType RadiusFor(Float32 sigma) noexcept
        {
            if (!(sigma > 0.0f)) { return 0; }
            return static_cast<SizeType>(static_cast<Float64>(sigma) * 3.0 + 0.5);
        }
        /// <summary>沿行方向模糊。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="radius">半径（单侧样本数）。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Horizontal(Float32* destination, const Float32* source, SizeType count,
                                   SizeType radius) noexcept
        {
            if (destination == nullptr || source == nullptr || count == 0) { return 0; }
            const SizeType reach = radius >= count ? count - 1 : radius;
            const Float64 window = static_cast<Float64>(2 * reach + 1);
            Float64 sum = 0.0;
            for (SizeType step = 0; step <= 2 * reach; ++step)
            {
                sum += source[ClampOffset(static_cast<Int64>(step) - static_cast<Int64>(reach),
                                          count)];
            }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = static_cast<Float32>(sum / window);
                if (index + 1 < count)
                {
                    sum -= source[ClampOffset(static_cast<Int64>(index) -
                                              static_cast<Int64>(reach), count)];
                    sum += source[ClampOffset(static_cast<Int64>(index) +
                                              static_cast<Int64>(reach) + 1, count)];
                }
            }
            return count;
        }
        /// <summary>沿列方向模糊（按步长跨行取样）。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组起始元素。</param>
        /// <param name="count">参与模糊的行数。</param>
        /// <param name="stride">相邻两行起始元素之间的距离。</param>
        /// <param name="radius">半径（单侧样本数）。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Vertical(Float32* destination, const Float32* source, SizeType count,
                                 SizeType stride, SizeType radius) noexcept
        {
            if (destination == nullptr || source == nullptr || count == 0) { return 0; }
            const SizeType reach = radius >= count ? count - 1 : radius;
            for (SizeType index = 0; index < count; ++index)
            {
                Float64 sum = 0.0;
                for (Int64 step = -static_cast<Int64>(reach); step <= static_cast<Int64>(reach);
                     ++step)
                {
                    const SizeType row = ClampOffset(static_cast<Int64>(index) + step, count);
                    sum += source[row * stride];
                }
                destination[index] = static_cast<Float32>(sum /
                                                          static_cast<Float64>(2 * reach + 1));
            }
            return count;
        }
    private:
        /// <summary>把偏移钳位到合法下标。</summary>
        static SizeType ClampOffset(Int64 offset, SizeType count) noexcept
        {
            if (offset < 0) { return 0; }
            const Int64 limit = static_cast<Int64>(count) - 1;
            return static_cast<SizeType>(offset > limit ? limit : offset);
        }
    };
}
#endif  // ASL_ALGORITHMS_BOXBLURROWFAST_H
