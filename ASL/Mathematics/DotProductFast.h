// ASL/Mathematics/DotProductFast.h
// 4 路展开点积
#ifndef ASL_MATHEMATICS_DOTPRODUCTFAST_H
#define ASL_MATHEMATICS_DOTPRODUCTFAST_H
#include "../Core/Types.h"
namespace ASL::Mathematics
{
    /// <summary>向量的点积与相关度量（4 路展开）。</summary>
    /// <remarks>
    /// 用 4 个独立累加器打断浮点加法的依赖链，剩下的尾部单独处理；
    /// 同时给出余弦相似度与 L2 距离，避免调用方重复扫描。
    /// </remarks>
    class DotProductFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DotProductFast() = delete;
        /// <summary>计算点积。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">维数。</param>
        /// <returns>点积。</returns>
        [[nodiscard]] static double Dot(const double* left, const double* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0.0; }
            double sum0 = 0.0;
            double sum1 = 0.0;
            double sum2 = 0.0;
            double sum3 = 0.0;
            SizeType i = 0;
            for (; i + 4 <= count; i += 4)
            {
                sum0 += left[i] * right[i];
                sum1 += left[i + 1] * right[i + 1];
                sum2 += left[i + 2] * right[i + 2];
                sum3 += left[i + 3] * right[i + 3];
            }
            for (; i < count; ++i) { sum0 += left[i] * right[i]; }
            return (sum0 + sum1) + (sum2 + sum3);
        }
        /// <summary>计算平方欧氏距离。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">维数。</param>
        /// <returns>平方距离。</returns>
        [[nodiscard]] static double SquaredDistance(const double* left, const double* right,
                                                    SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0.0; }
            double sum = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double delta = left[i] - right[i];
                sum += delta * delta;
            }
            return sum;
        }
        /// <summary>计算余弦相似度。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">维数。</param>
        /// <returns>相似度；任一向量为零向量返回 0。</returns>
        [[nodiscard]] static double Cosine(const double* left, const double* right,
                                           SizeType count) noexcept
        {
            const double dot = Dot(left, right, count);
            const double leftNorm = Dot(left, left, count);
            const double rightNorm = Dot(right, right, count);
            const double denominator = leftNorm * rightNorm;
            if (denominator <= 0.0) { return 0.0; }
            return dot / Sqrt(denominator);
        }
    private:
        /// <summary>牛顿迭代开方（避免依赖 cmath）。</summary>
        /// <param name="value">非负数。</param>
        /// <returns>平方根。</returns>
        [[nodiscard]] static double Sqrt(double value) noexcept
        {
            if (value <= 0.0) { return 0.0; }
            double guess = value > 1.0 ? value : 1.0;
            for (int i = 0; i < 40; ++i)
            {
                const double next = 0.5 * (guess + value / guess);
                if (next == guess) { break; }
                guess = next;
            }
            return guess;
        }
    };
}
#endif  // ASL_MATHEMATICS_DOTPRODUCTFAST_H
