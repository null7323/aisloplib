// ASL/Data/OutlierFilter.h
// 区间离群值过滤工具
#ifndef ASL_DATA_OUTLIERFILTER_H
#define ASL_DATA_OUTLIERFILTER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>区间离群值过滤工具工具。</summary>
    class OutlierFilter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OutlierFilter() = delete;
        /// <summary>判断值是否落在闭区间之外。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>越界返回 true。</returns>
        [[nodiscard]] static bool IsOutlier(Int32 value, Int32 low, Int32 high) noexcept
        {
            return value < low || value > high;
        }
        /// <summary>统计落在区间内的元素个数。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>区间内元素数。</returns>
        [[nodiscard]] static SizeType CountInRange(const Int32* data, SizeType count,
                                                     Int32 low, Int32 high) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (!IsOutlier(data[i], low, high)) { ++total; }
            }
            return total;
        }
        /// <summary>筛掉区间外元素，保留顺序。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>输出元素个数。</returns>
        static SizeType FilterInRange(const Int32* data, SizeType count, Int32 low, Int32 high,
                                      Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            SizeType used = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (!IsOutlier(data[i], low, high)) { output[used++] = data[i]; }
            }
            return used;
        }
        /// <summary>把区间外元素钳制到边界。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>输出元素个数。</returns>
        static SizeType ClampOutliers(const Int32* data, SizeType count, Int32 low, Int32 high,
                                      Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                Int32 value = data[i];
                if (value < low) { value = low; }
                if (value > high) { value = high; }
                output[i] = value;
            }
            return count;
        }
    };
}
#endif  // ASL_DATA_OUTLIERFILTER_H
