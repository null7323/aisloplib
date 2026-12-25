// ASL/Algorithms/RotateLeftLite.h
// 数组左旋
#ifndef ASL_ALGORITHMS_ROTATELEFTLITE_H
#define ASL_ALGORITHMS_ROTATELEFTLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>数组左旋。</summary>
    class RotateLeftLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RotateLeftLite() = delete;
        /// <summary>原地左旋数组（三次反转，O(1) 额外空间）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="shift">左移位数。</param>
        /// <returns>无返回值。</returns>
        static void Apply(Int32* data, SizeType length, SizeType shift) noexcept
        {
                if (data == nullptr || length < 2) { return; }
                shift %= length;
                if (shift == 0) { return; }
                auto reverse = [data](SizeType lo, SizeType hi)
                {
                    while (lo < hi) { const Int32 t = data[lo]; data[lo++] = data[hi]; data[hi--] = t; }
                };
                reverse(0, shift - 1);
                reverse(shift, length - 1);
                reverse(0, length - 1);
        }
        /// <summary>不修改数组地读取左旋后的第 index 个元素。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="shift">左移位数。</param>
        /// <param name="index">读取下标。</param>
        /// <returns>元素值；越界返回 0。</returns>
        [[nodiscard]] static Int32 At(const Int32* data, SizeType length, SizeType shift, SizeType index) noexcept
        {
            if (data == nullptr || length == 0 || index >= length) { return 0; } return data[(index + shift % length) % length];
        }
        /// <summary>判定 right 是否为 left 的某个旋转。</summary>
        /// <param name="left">原数组。</param>
        /// <param name="right">候选旋转。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>是旋转返回 true。</returns>
        [[nodiscard]] static bool IsRotation(const Int32* left, const Int32* right, SizeType length) noexcept
        {
                if (left == nullptr || right == nullptr || length == 0) { return true; }
                for (SizeType shift = 0; shift < length; ++shift)
                {
                    bool equal = true;
                    for (SizeType i = 0; i < length; ++i)
                    {
                        if (left[(i + shift) % length] != right[i]) { equal = false; break; }
                    }
                    if (equal) { return true; }
                }
                return false;
        }
        /// <summary>把任意移位量规约到 [0, length)。</summary>
        /// <param name="length">数组长度。</param>
        /// <param name="shift">原始移位量。</param>
        /// <returns>规约后的移位量。</returns>
        [[nodiscard]] static SizeType NormalizedShift(SizeType length, SizeType shift) noexcept
        {
            return length == 0 ? 0 : shift % length;
        }
    };
}
#endif  // ASL_ALGORITHMS_ROTATELEFTLITE_H
