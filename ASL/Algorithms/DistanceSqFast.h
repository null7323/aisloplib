// ASL/Algorithms/DistanceSqFast.h
// 向量距离度量
#ifndef ASL_ALGORITHMS_DISTANCESQFAST_H
#define ASL_ALGORITHMS_DISTANCESQFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>平方欧氏距离、曼哈顿距离与切比雪夫距离。</summary>
    /// <remarks>
    /// 平方欧氏距离省掉开方，用于比较远近时结果单调一致，是最近邻搜索的首选；
    /// 曼哈顿与切比雪夫各自只需一次绝对值比较，都不引入额外的函数调用。
    /// </remarks>
    class DistanceSqFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DistanceSqFast() = delete;
        /// <summary>求平方欧氏距离。</summary>
        /// <param name="left">向量一。</param>
        /// <param name="right">向量二。</param>
        /// <param name="dimensions">维数。</param>
        /// <returns>各维差平方之和；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 Compute(const Float32* left, const Float32* right,
                                             SizeType dimensions) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < dimensions; ++index)
            {
                const Float64 difference = static_cast<Float64>(left[index]) - right[index];
                total += difference * difference;
            }
            return static_cast<Float32>(total);
        }
        /// <summary>求曼哈顿距离（各维差绝对值之和）。</summary>
        /// <param name="left">向量一。</param>
        /// <param name="right">向量二。</param>
        /// <param name="dimensions">维数。</param>
        /// <returns>距离值；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 Manhattan(const Float32* left, const Float32* right,
                                               SizeType dimensions) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < dimensions; ++index)
            {
                const Float32 difference = left[index] - right[index];
                total += difference < 0.0f ? -static_cast<Float64>(difference) : difference;
            }
            return static_cast<Float32>(total);
        }
        /// <summary>求切比雪夫距离（各维差绝对值的最大值）。</summary>
        /// <param name="left">向量一。</param>
        /// <param name="right">向量二。</param>
        /// <param name="dimensions">维数。</param>
        /// <returns>距离值；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 Chebyshev(const Float32* left, const Float32* right,
                                               SizeType dimensions) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0.0f; }
            Float32 best = 0.0f;
            for (SizeType index = 0; index < dimensions; ++index)
            {
                const Float32 difference = left[index] - right[index];
                const Float32 magnitude = difference < 0.0f ? -difference : difference;
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_DISTANCESQFAST_H
