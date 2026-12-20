// ============================================================================
//  ASL/Algorithms/CountingSortFast.h
//  小整数键计数排序快速路径：直方图前缀和 + 稳定回写
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  字节、端口号、等级分与有限状态编号等键值范围很小的序列若走比较排序，
//  O(n log n) 的比较与分支完全浪费。本文件用键值域直方图累计起点后稳定
//  回写：每个元素只做一次计数与一次写入，相等键保持原相对顺序，并支持
//  调用方提供计数数组以避免大键域栈占用。
// ============================================================================
#ifndef ASL_ALGORITHMS_COUNTINGSORTFAST_H
#define ASL_ALGORITHMS_COUNTINGSORTFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>小范围整数键的稳定计数排序工具。</summary>
    class CountingSortFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CountingSortFast() = delete;

        /// <summary>统计各键值出现次数（键值必须不大于 maxKey）。</summary>
        /// <typeparam name="T">无符号整数键类型。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="maxKey">最大键值。</param>
        /// <param name="counts">长度至少为 maxKey+1 的计数数组，调用前覆盖清零。</param>
        /// <returns>实际统计元素数；参数非法返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType Histogram(const T* data, SizeType length,
                                                  SizeType maxKey,
                                                  UInt32* counts) noexcept
        {
            if (data == nullptr || counts == nullptr) { return 0; }
            for (SizeType k = 0; k <= maxKey; ++k) { counts[k] = 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                const SizeType key = static_cast<SizeType>(data[i]);
                if (key > maxKey) { return 0; }
                ++counts[key];
            }
            return length;
        }

        /// <summary>按键值升序稳定排序到独立输出缓冲。</summary>
        /// <typeparam name="T">无符号整数键类型。</typeparam>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="maxKey">最大键值。</param>
        /// <param name="output">输出数组，不得与输入重叠。</param>
        /// <param name="counts">长度至少为 maxKey+1 的计数数组。</param>
        /// <returns>写出元素数；键值越界或参数非法返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType Sort(const T* data, SizeType length,
                                             SizeType maxKey, T* output,
                                             UInt32* counts) noexcept
        {
            if (length == 0) { return 0; }
            if (data == nullptr || output == nullptr || counts == nullptr)
            {
                return 0;
            }
            for (SizeType k = 0; k <= maxKey; ++k) { counts[k] = 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                const SizeType key = static_cast<SizeType>(data[i]);
                if (key > maxKey) { return 0; }
                ++counts[key];
            }
            UInt32 running = 0;
            for (SizeType k = 0; k <= maxKey; ++k)
            {
                const UInt32 frequency = counts[k];
                counts[k] = running;
                running += frequency;
            }
            for (SizeType i = 0; i < length; ++i)
            {
                const SizeType key = static_cast<SizeType>(data[i]);
                output[counts[key]++] = data[i];
            }
            return length;
        }

        /// <summary>字节数组计数排序便捷入口（内部使用 256 项计数）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出数组，不得与输入重叠。</param>
        /// <returns>写出字节数；空输入返回 0。</returns>
        [[nodiscard]] static SizeType SortBytes(const UInt8* data, SizeType length,
                                                 UInt8* output) noexcept
        {
            UInt32 counts[256];
            return Sort(data, length, 255, output, counts);
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_COUNTINGSORTFAST_H
