// ASL/Algorithms/RotateKernels.h
// 三次反转原地旋转内核
#ifndef ASL_ALGORITHMS_ROTATEKERNELS_H
#define ASL_ALGORITHMS_ROTATEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>三次反转原地旋转内核内核。</summary>
    class RotateKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RotateKernels() = delete;
        /// <summary>原地反转闭开区间。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="begin">起始下标。</param>
        /// <param name="end">结束下标（不含）。</param>
        /// <returns>无返回值。</returns>
        static void ReverseRange(Int32* data, SizeType begin, SizeType end) noexcept
        {
            while (begin < end)
            {
                --end;
                const Int32 tmp = data[begin];
                data[begin] = data[end];
                data[end] = tmp;
                ++begin;
            }
        }
        /// <summary>原地循环左移。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="shift">左移位数。</param>
        /// <returns>无返回值。</returns>
        static void RotateLeft(Int32* data, SizeType length, SizeType shift) noexcept
        {
            if (data == nullptr || length == 0) { return; }
            const SizeType k = shift % length;
            if (k == 0) { return; }
            ReverseRange(data, 0, k);
            ReverseRange(data, k, length);
            ReverseRange(data, 0, length);
        }
        /// <summary>原地循环右移。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="shift">右移位数。</param>
        /// <returns>无返回值。</returns>
        static void RotateRight(Int32* data, SizeType length, SizeType shift) noexcept
        {
            if (data == nullptr || length == 0) { return; }
            RotateLeft(data, length, (length - (shift % length)) % length);
        }
        /// <summary>原地循环左移字节数组。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="shift">左移字节数。</param>
        /// <returns>无返回值。</returns>
        static void RotateBytesLeft(UInt8* data, SizeType length, SizeType shift) noexcept
        {
            if (data == nullptr || length == 0) { return; }
            const SizeType k = shift % length;
            if (k == 0) { return; }
            UInt8* tmp = new UInt8[k];
            for (SizeType i = 0; i < k; ++i) { tmp[i] = data[i]; }
            for (SizeType i = k; i < length; ++i) { data[i - k] = data[i]; }
            for (SizeType i = 0; i < k; ++i) { data[length - k + i] = tmp[i]; }
            delete[] tmp;
        }
    };
}
#endif  // ASL_ALGORITHMS_ROTATEKERNELS_H
