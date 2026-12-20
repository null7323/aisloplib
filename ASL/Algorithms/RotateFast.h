// ============================================================================
//  ASL/Algorithms/RotateFast.h
//  数组原地旋转快速路径：三次反转算法，O(n) 时间 O(1) 额外空间
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  环形缓冲重排、图像行循环位移与牌堆切分需要把序列原地左/右循环移动。
//  逐元素搬移需要额外缓冲；本文件使用反转三段法：左旋 k 位等价于反转
//  前 k 个、反转剩余部分、整体反转，右旋对称处理，长度取模并处理空输入。
// ============================================================================
#ifndef ASL_ALGORITHMS_ROTATEFAST_H
#define ASL_ALGORITHMS_ROTATEFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>数组原地旋转与反转工具。</summary>
    class RotateFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RotateFast() = delete;

        /// <summary>原地反转数组。</summary>
        /// <typeparam name="T">可交换元素类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        template <typename T>
        static void Reverse(T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return; }
            SizeType left = 0;
            SizeType right = count - 1;
            while (left < right)
            {
                T temp = data[left];
                data[left] = data[right];
                data[right] = temp;
                ++left;
                --right;
            }
        }

        /// <summary>原地把数组左循环移动 shift 个位置。</summary>
        /// <typeparam name="T">可交换元素类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="shift">左移位数，超出时按 count 取模。</param>
        template <typename T>
        static void RotateLeft(T* data, SizeType count, SizeType shift) noexcept
        {
            if (data == nullptr || count < 2) { return; }
            shift %= count;
            if (shift == 0) { return; }
            Reverse(data, shift);
            Reverse(data + shift, count - shift);
            Reverse(data, count);
        }

        /// <summary>原地把数组右循环移动 shift 个位置。</summary>
        /// <typeparam name="T">可交换元素类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="shift">右移位数，超出时按 count 取模。</param>
        template <typename T>
        static void RotateRight(T* data, SizeType count, SizeType shift) noexcept
        {
            if (data == nullptr || count < 2) { return; }
            shift %= count;
            if (shift == 0) { return; }
            RotateLeft(data, count, count - shift);
        }

        /// <summary>原地把数组循环移动若干位（正数右移，负数左移）。</summary>
        /// <typeparam name="T">可交换元素类型。</typeparam>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="offset">有符号位移量。</param>
        template <typename T>
        static void Rotate(T* data, SizeType count, long long offset) noexcept
        {
            if (data == nullptr || count < 2) { return; }
            const long long normalized =
                ((offset % static_cast<long long>(count)) +
                 static_cast<long long>(count)) % static_cast<long long>(count);
            if (normalized == 0) { return; }
            RotateRight(data, count, static_cast<SizeType>(normalized));
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_ROTATEFAST_H
