// ASL/Algorithms/CopyOverlapFast.h
// 允许重叠的块拷贝
#ifndef ASL_ALGORITHMS_COPYOVERLAPFAST_H
#define ASL_ALGORITHMS_COPYOVERLAPFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>允许源与目标重叠的顺序块拷贝。</summary>
    /// <remarks>
    /// 重叠只有两种形态：目标在源之前（正序拷贝安全）与目标在源之后（须逆序）。
    /// 先按地址判定方向再整块搬运，省去逐元素的方向判断，
    /// 也让编译器看到单一方向的纯循环。
    /// </remarks>
    class CopyOverlapFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CopyOverlapFast() = delete;
        /// <summary>拷贝 32 位整数数组，允许区间重叠。</summary>
        /// <param name="destination">目标起始位置。</param>
        /// <param name="source">源起始位置。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>实际拷贝的元素个数。</returns>
        static SizeType MoveInt32(Int32* destination, const Int32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || count == 0) { return 0; }
            if (destination == source) { return count; }
            if (destination < source)
            {
                for (SizeType index = 0; index < count; ++index)
                {
                    destination[index] = source[index];
                }
                return count;
            }
            for (SizeType index = count; index > 0; --index)
            {
                destination[index - 1] = source[index - 1];
            }
            return count;
        }
        /// <summary>拷贝字节块，允许区间重叠。</summary>
        /// <param name="destination">目标起始位置。</param>
        /// <param name="source">源起始位置。</param>
        /// <param name="count">字节数。</param>
        /// <returns>实际拷贝的字节数。</returns>
        static SizeType MoveBytes(Byte* destination, const Byte* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || count == 0) { return 0; }
            if (destination == source) { return count; }
            if (destination < source)
            {
                for (SizeType index = 0; index < count; ++index)
                {
                    destination[index] = source[index];
                }
                return count;
            }
            for (SizeType index = count; index > 0; --index)
            {
                destination[index - 1] = source[index - 1];
            }
            return count;
        }
        /// <summary>判定两段区间是否重叠。</summary>
        /// <param name="leftBegin">区间一起点。</param>
        /// <param name="leftEnd">区间一终点（不含）。</param>
        /// <param name="rightBegin">区间二起点。</param>
        /// <param name="rightEnd">区间二终点（不含）。</param>
        /// <returns>存在公共元素返回 true。</returns>
        [[nodiscard]] static bool Overlaps(SizeType leftBegin, SizeType leftEnd,
                                           SizeType rightBegin, SizeType rightEnd) noexcept
        {
            return leftBegin < rightEnd && rightBegin < leftEnd;
        }
        /// <summary>把数组整体后移一个位置（腾出首元素槽位）。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="capacity">数组可容纳的元素个数。</param>
        /// <returns>移动成功返回 true。</returns>
        static bool ShiftBackwardOne(Int32* values, SizeType count, SizeType capacity) noexcept
        {
            if (values == nullptr || count >= capacity) { return false; }
            for (SizeType index = count; index > 0; --index)
            {
                values[index] = values[index - 1];
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_COPYOVERLAPFAST_H
