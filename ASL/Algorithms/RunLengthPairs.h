// ASL/Algorithms/RunLengthPairs.h
// 游程编码
#ifndef ASL_ALGORITHMS_RUNLENGTHPAIRS_H
#define ASL_ALGORITHMS_RUNLENGTHPAIRS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>游程编码。</summary>
    class RunLengthPairs final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RunLengthPairs() = delete;
        /// <summary>把整数数组编码成 (值, 次数) 游程对。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="values">输出值数组。</param>
        /// <param name="counts">输出次数数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>游程数；容量不足返回 0。</returns>
        [[nodiscard]] static SizeType Encode(const Int32* data, SizeType length, Int32* values, SizeType* counts, SizeType capacity) noexcept
        {
                if (data == nullptr || values == nullptr || counts == nullptr || length == 0) { return 0; }
                SizeType runs = 0;
                for (SizeType i = 0; i < length;)
                {
                    if (runs >= capacity) { return 0; }
                    SizeType j = i + 1;
                    while (j < length && data[j] == data[i]) { ++j; }
                    values[runs] = data[i];
                    counts[runs] = j - i;
                    ++runs;
                    i = j;
                }
                return runs;
        }
        /// <summary>统计连续相同元素的游程数。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>游程数。</returns>
        [[nodiscard]] static SizeType CountRuns(const Int32* data, SizeType length) noexcept
        {
                if (data == nullptr || length == 0) { return 0; }
                SizeType runs = 1;
                for (SizeType i = 1; i < length; ++i) { if (data[i] != data[i - 1]) { ++runs; } }
                return runs;
        }
        /// <summary>由游程对还原整数数组。</summary>
        /// <param name="values">值数组。</param>
        /// <param name="counts">次数数组。</param>
        /// <param name="runs">游程数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void Decode(const Int32* values, const SizeType* counts, SizeType runs, Int32* output) noexcept
        {
                if (values == nullptr || counts == nullptr || output == nullptr) { return; }
                SizeType pos = 0;
                for (SizeType r = 0; r < runs; ++r)
                {
                    for (SizeType k = 0; k < counts[r]; ++k) { output[pos++] = values[r]; }
                }
        }
        /// <summary>最长连续相同元素长度。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>最长游程长度。</returns>
        [[nodiscard]] static SizeType MaxRun(const Int32* data, SizeType length) noexcept
        {
                if (data == nullptr || length == 0) { return 0; }
                SizeType best = 1, current = 1;
                for (SizeType i = 1; i < length; ++i)
                {
                    current = data[i] == data[i - 1] ? current + 1 : 1;
                    if (current > best) { best = current; }
                }
                return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_RUNLENGTHPAIRS_H
