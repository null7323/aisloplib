// ASL/Data/ZScoreNorm.h
// 均值标准差标准化工具
#ifndef ASL_DATA_ZSCORENORM_H
#define ASL_DATA_ZSCORENORM_H
#include "../Core/Types.h"
#include "../String.h"
#include <cmath>
namespace ASL::Data
{
    /// <summary>均值标准差标准化工具内核。</summary>
    class ZScoreNorm final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZScoreNorm() = delete;
        /// <summary>计算总体均值与标准差。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="mean">输出均值。</param>
        /// <param name="stddev">输出标准差。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool MeanStd(const double* data, SizeType length, double& mean, double& stddev) noexcept
        {
            if (data == nullptr || length == 0) { return false; }
            double sum = 0.0;
            for (SizeType i = 0; i < length; ++i) { sum += data[i]; }
            mean = sum / static_cast<double>(length);
            double variance = 0.0;
            for (SizeType i = 0; i < length; ++i)
            {
                const double diff = data[i] - mean;
                variance += diff * diff;
            }
            stddev = variance / static_cast<double>(length);
            stddev = std::sqrt(stddev);
            return true;
        }
        /// <summary>按总体标准差标准化到零均值单位方差。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>标准差非零返回 true。</returns>
        static bool Normalize(const double* data, SizeType length, double* output)
        {
            double mean = 0.0, stddev = 0.0;
            if (!MeanStd(data, length, mean, stddev) || stddev == 0.0) { return false; }
            for (SizeType i = 0; i < length; ++i) { output[i] = (data[i] - mean) / stddev; }
            return true;
        }
    };
}
#endif  // ASL_DATA_ZSCORENORM_H
