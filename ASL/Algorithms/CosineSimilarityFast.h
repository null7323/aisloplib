// ASL/Algorithms/CosineSimilarityFast.h
// 余弦相似度与夹角距离
#ifndef ASL_ALGORITHMS_COSINESIMILARITYFAST_H
#define ASL_ALGORITHMS_COSINESIMILARITYFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>两个浮点向量的余弦相似度、夹角距离与就地单位化。</summary>
    /// <remarks>
    /// 分子分母都用 64 位浮点累加，避免单精度在长向量上把相似度算偏。
    /// 任一向量为零向量时没有方向可言，统一返回 0，而不是产生 NaN。
    /// 夹角距离由相似度取反余弦得到，入参先夹到 [-1, 1] 以避开定义域外。
    /// </remarks>
    class CosineSimilarityFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CosineSimilarityFast() = delete;
        /// <summary>求两个向量的余弦相似度。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>相似度，取值 [-1, 1]；零向量或参数非法时返回 0。</returns>
        [[nodiscard]] static Float32 Apply(const Float32* left, const Float32* right,
                                          SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr || count == 0) { return 0.0f; }
            Float64 dot = 0.0;
            Float64 leftSquare = 0.0;
            Float64 rightSquare = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 a = left[index];
                const Float64 b = right[index];
                dot += a * b;
                leftSquare += a * a;
                rightSquare += b * b;
            }
            const Float64 scale = std::sqrt(leftSquare) * std::sqrt(rightSquare);
            if (!(scale > 0.0)) { return 0.0f; }
            return static_cast<Float32>(dot / scale);
        }
        /// <summary>求两个向量的夹角距离（弧度）。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>夹角，取值 [0, pi]；零向量按相似度 0 处理，结果约为 pi/2。</returns>
        [[nodiscard]] static Float32 AngularDistance(const Float32* left, const Float32* right,
                                                    SizeType count) noexcept
        {
            Float64 similarity = Apply(left, right, count);
            if (similarity > 1.0) { similarity = 1.0; }
            if (similarity < -1.0) { similarity = -1.0; }
            return static_cast<Float32>(std::acos(similarity));
        }
        /// <summary>就地把向量单位化。</summary>
        /// <param name="values">向量，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数；零向量或参数非法时返回 0 且不改写。</returns>
        static SizeType Normalize(Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            Float64 squared = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float64 value = values[index];
                squared += value * value;
            }
            const Float64 norm = std::sqrt(squared);
            if (!(norm > 0.0)) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = static_cast<Float32>(static_cast<Float64>(values[index]) / norm);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_COSINESIMILARITYFAST_H
