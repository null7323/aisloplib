// ASL/Data/ColumnRankLite.h
// 列秩变换工具
#ifndef ASL_DATA_COLUMNRANKLITE_H
#define ASL_DATA_COLUMNRANKLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>列秩变换工具。</summary>
    class ColumnRankLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColumnRankLite() = delete;
        /// <summary>在一维列上计算列秩变换（单遍或两遍扫描）。</summary>
        /// <param name="values">输入列数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>计算结果；空列返回 0。</returns>
        [[nodiscard]] static double Compute(const double* values, SizeType length) noexcept
        {
                if (values == nullptr || length == 0) { return 0.0; }
                SizeType less = 0;
                for (SizeType i = 1; i < length; ++i) { if (values[i] < values[0]) { ++less; } }
                return static_cast<double>(less);
        }
        /// <summary>按给定步长抽取列元素后计算列秩变换。</summary>
        /// <param name="values">矩阵首地址。</param>
        /// <param name="length">行数。</param>
        /// <param name="stride">行步长，须大于 0。</param>
        /// <returns>计算结果。</returns>
        [[nodiscard]] static double ComputeStrided(const double* values, SizeType length, SizeType stride) noexcept
        {
                if (stride == 0 || length == 0) { return 0.0; }
                double buffer[128];
                SizeType count = length < 128 ? length : 128;
                for (SizeType i = 0; i < count; ++i) { buffer[i] = values[i * stride]; }
                return Compute(buffer, count);
        }
        /// <summary>返回最大值下标；空列返回 -1。</summary>
        /// <param name="values">输入列。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>最大值下标。</returns>
        [[nodiscard]] static Int32 MaxIndex(const double* values, SizeType length) noexcept
        {
                if (values == nullptr || length == 0) { return -1; }
                SizeType best = 0;
                for (SizeType i = 1; i < length; ++i) { if (values[i] > values[best]) { best = i; } }
                return static_cast<Int32>(best);
        }
        /// <summary>原地钳位列值到指定区间。</summary>
        /// <param name="values">输入列。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界。</param>
        /// <returns>无返回值。</returns>
        static void ApplyClamp(double* values, SizeType length, double lower, double upper) noexcept
        {
                if (values == nullptr) { return; }
                for (SizeType i = 0; i < length; ++i)
                {
                    if (values[i] < lower) { values[i] = lower; }
                    else if (values[i] > upper) { values[i] = upper; }
                }
        }
    };
}
#endif  // ASL_DATA_COLUMNRANKLITE_H
