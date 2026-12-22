// ASL/Algorithms/RotateArrayFast.h
// 三次反转实现区间旋转
#ifndef ASL_ALGORITHMS_ROTATEARRAYFAST_H
#define ASL_ALGORITHMS_ROTATEARRAYFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>数组旋转（三次反转，零额外空间）。</summary>
    /// <remarks>
    /// 左旋 k 等价于"前 k 个反转 + 剩余反转 + 整体反转"，
    /// 总移动次数为 n+k 量级，且只有顺序访问，缓存友好。
    /// </remarks>
    class RotateArrayFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RotateArrayFast() = delete;
        /// <summary>左旋数组。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">左移步数（自动对 count 取模）。</param>
        /// <returns>实际移动的步数。</returns>
        static SizeType RotateLeft(Int32* data, SizeType count, SizeType k) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            const SizeType steps = k % count;
            if (steps == 0) { return 0; }
            Reverse(data, 0, steps);
            Reverse(data, steps, count);
            Reverse(data, 0, count);
            return steps;
        }
        /// <summary>右旋数组。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">右移步数（自动对 count 取模）。</param>
        /// <returns>实际移动的步数。</returns>
        static SizeType RotateRight(Int32* data, SizeType count, SizeType k) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            const SizeType steps = k % count;
            if (steps == 0) { return 0; }
            return RotateLeft(data, count, count - steps);
        }
        /// <summary>区间反转 [begin, end)。</summary>
        /// <param name="data">数组。</param>
        /// <param name="begin">起始下标。</param>
        /// <param name="end">结束下标（不含）。</param>
        /// <returns>交换次数。</returns>
        static SizeType Reverse(Int32* data, SizeType begin, SizeType end) noexcept
        {
            if (data == nullptr || begin >= end) { return 0; }
            SizeType swaps = 0;
            SizeType left = begin;
            SizeType right = end - 1;
            while (left < right)
            {
                const Int32 temporary = data[left];
                data[left] = data[right];
                data[right] = temporary;
                ++left;
                --right;
                ++swaps;
            }
            return swaps;
        }
        /// <summary>判断数组是否为另一个数组的旋转。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">左移步数。</param>
        /// <returns>旋转后是否回到原序（用于自检）。</returns>
        [[nodiscard]] static bool IsIdentity(const Int32* data, SizeType count, SizeType k) noexcept
        {
            if (data == nullptr || count == 0) { return true; }
            const SizeType steps = k % count;
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] != data[(i + steps) % count]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_ROTATEARRAYFAST_H
