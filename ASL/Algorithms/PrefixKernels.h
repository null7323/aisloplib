// ASL/Algorithms/PrefixKernels.h
// 前缀和/差分/极值内核
#ifndef ASL_ALGORITHMS_PREFIXKERNELS_H
#define ASL_ALGORITHMS_PREFIXKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>前缀和/差分/极值内核工具。</summary>
    class PrefixKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixKernels() = delete;
        /// <summary>构建和的前缀数组（长度 count + 1）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲区，长度至少 count + 1。</param>
        /// <returns>输出长度；参数非法返回 0。</returns>
        static SizeType SumPrefix(const Int32* data, SizeType count, Int64* output) noexcept
        {
            if (output == nullptr || (data == nullptr && count != 0)) { return 0; }
            output[0] = 0;
            for (SizeType i = 0; i < count; ++i) { output[i + 1] = output[i] + data[i]; }
            return count + 1;
        }
        /// <summary>计算前缀最大值序列。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <returns>输出元素个数；空数组返回 0。</returns>
        static SizeType MaxPrefix(const Int32* data, SizeType count, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || count == 0) { return 0; }
            Int32 best = data[0];
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] > best) { best = data[i]; }
                output[i] = best;
            }
            return count;
        }
        /// <summary>计算前缀最小值序列。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <returns>输出元素个数；空数组返回 0。</returns>
        static SizeType MinPrefix(const Int32* data, SizeType count, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || count == 0) { return 0; }
            Int32 best = data[0];
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] < best) { best = data[i]; }
                output[i] = best;
            }
            return count;
        }
        /// <summary>计算一阶差分序列（结果用 64 位防止溢出）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <returns>输出元素个数。</returns>
        static SizeType Difference(const Int32* data, SizeType count, Int64* output) noexcept
        {
            if (data == nullptr || output == nullptr || count == 0) { return 0; }
            output[0] = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                output[i] = static_cast<Int64>(data[i]) - data[i - 1];
            }
            return count;
        }
        /// <summary>计算模意义下的前缀乘积。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="modulus">模数，需大于 0。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <returns>模数合法返回 true。</returns>
        [[nodiscard]] static bool ProductMod(const UInt32* data, SizeType count, UInt32 modulus,
                                             UInt32* output) noexcept
        {
            if (modulus == 0 || output == nullptr || (data == nullptr && count != 0)) { return false; }
            UInt64 product = 1u % modulus;
            for (SizeType i = 0; i < count; ++i)
            {
                product = (product * data[i]) % modulus;
                output[i] = static_cast<UInt32>(product);
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_PREFIXKERNELS_H
