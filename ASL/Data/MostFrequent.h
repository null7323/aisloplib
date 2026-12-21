// ASL/Data/MostFrequent.h
// 众数统计
#ifndef ASL_DATA_MOSTFREQUENT_H
#define ASL_DATA_MOSTFREQUENT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>众数统计工具。</summary>
    class MostFrequent final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MostFrequent() = delete;
        /// <summary>用哈希计数求数组中出现次数最多的元素。</summary>
        /// <param name="data">输入整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="key">输出众数。</param>
        /// <param name="frequency">输出出现次数。</param>
        /// <returns>非空数组返回 true。</returns>
        [[nodiscard]] static bool Find(const Int32* data, SizeType count,
                                       Int32& key, SizeType& frequency)
        {
            if (count == 0) { return false; }
            SizeType bestFreq = 0;
            Int32 bestKey = data[0];
            for (SizeType i = 0; i < count; ++i)
            {
                SizeType freq = 1;
                for (SizeType j = i + 1; j < count; ++j)
                {
                    if (data[j] == data[i]) { ++freq; }
                }
                if (freq > bestFreq) { bestFreq = freq; bestKey = data[i]; }
            }
            key = bestKey;
            frequency = bestFreq;
            return true;
        }
    };
}
#endif  // ASL_DATA_MOSTFREQUENT_H
