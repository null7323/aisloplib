// ASL/Data/MostFrequent.h
// 众数统计
#ifndef ASL_DATA_MOSTFREQUENT_H
#define ASL_DATA_MOSTFREQUENT_H
#include "../Core/Types.h"
#include "../String.h"
#include <algorithm>
#include <vector>
namespace ASL::Data
{
    /// <summary>众数统计工具。</summary>
    class MostFrequent final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MostFrequent() = delete;
        /// <summary>通过排序归并计数求数组中出现次数最多的元素。</summary>
        /// <param name="data">输入整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="key">输出众数。</param>
        /// <param name="frequency">输出出现次数。</param>
        /// <returns>非空数组返回 true；并列时返回较小的值。</returns>
        [[nodiscard]] static bool Find(const Int32* data, SizeType count,
                                       Int32& key, SizeType& frequency)
        {
            if (count == 0) { return false; }
            std::vector<Int32> values(data, data + count);
            std::sort(values.begin(), values.end());
            SizeType bestFreq = 1;
            Int32 bestKey = values[0];
            SizeType run = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (values[i] == values[i - 1])
                {
                    ++run;
                    if (run > bestFreq)
                    {
                        bestFreq = run;
                        bestKey = values[i];
                    }
                }
                else { run = 1; }
            }
            key = bestKey;
            frequency = bestFreq;
            return true;
        }
    };
}
#endif  // ASL_DATA_MOSTFREQUENT_H
