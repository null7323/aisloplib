// ASL/Algorithms/RunLengthKernels.h
// 游程编码与解码内核
#ifndef ASL_ALGORITHMS_RUNLENGTHKERNELS_H
#define ASL_ALGORITHMS_RUNLENGTHKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>游程编码与解码内核内核。</summary>
    class RunLengthKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RunLengthKernels() = delete;
        /// <summary>统计连续相等段数量。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>游程数。</returns>
        [[nodiscard]] static SizeType CountRuns(const Int32* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType runs = 1;
            for (SizeType i = 1; i < length; ++i)
            {
                if (data[i] != data[i - 1]) { ++runs; }
            }
            return runs;
        }
        /// <summary>编码为（值，次数）游程对。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="values">输出值数组。</param>
        /// <param name="counts">输出次数数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>游程数，容量不足返回 0。</returns>
        static SizeType Encode(const Int32* data, SizeType length, Int32* values, SizeType* counts, SizeType capacity) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType runs = 0;
            SizeType i = 0;
            while (i < length)
            {
                if (runs >= capacity) { return 0; }
                const SizeType begin = i;
                while (i < length && data[i] == data[begin]) { ++i; }
                values[runs] = data[begin];
                counts[runs] = i - begin;
                ++runs;
            }
            return runs;
        }
        /// <summary>解码游程对到输出数组。</summary>
        /// <param name="values">值数组。</param>
        /// <param name="counts">次数数组。</param>
        /// <param name="runs">游程数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入元素数，容量不足返回 0。</returns>
        static SizeType Decode(const Int32* values, const SizeType* counts, SizeType runs, Int32* output, SizeType capacity) noexcept
        {
            SizeType written = 0;
            for (SizeType r = 0; r < runs; ++r)
            {
                if (counts[r] > capacity - written) { return 0; }
                for (SizeType k = 0; k < counts[r]; ++k) { output[written++] = values[r]; }
            }
            return written;
        }
    };
}
#endif  // ASL_ALGORITHMS_RUNLENGTHKERNELS_H
