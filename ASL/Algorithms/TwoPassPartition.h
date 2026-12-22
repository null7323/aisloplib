// ASL/Algorithms/TwoPassPartition.h
// 稳定二分区（两遍写缓冲）
#ifndef ASL_ALGORITHMS_TWOPASSPARTITION_H
#define ASL_ALGORITHMS_TWOPASSPARTITION_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>稳定二分区：按阈值把元素分到两侧。</summary>
    /// <remarks>
    /// 稳定分区无法用单遍交换完成；这里用调用方缓冲做两遍写：
    /// 先写左侧，再写右侧，最后整体拷回，保持两侧内部次序不变。
    /// </remarks>
    class TwoPassPartition final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TwoPassPartition() = delete;
        /// <summary>把小于 threshold 的元素稳定放到前面。</summary>
        /// <param name="data">数组（就地修改）。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <param name="buffer">临时缓冲，长度不小于 count。</param>
        /// <returns>小于阈值的元素个数（分区点）。</returns>
        static SizeType PartitionLess(Int32* data, SizeType count, Int32 threshold,
                                      Int32* buffer) noexcept
        {
            if (data == nullptr || buffer == nullptr || count == 0) { return 0; }
            SizeType lessCount = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] < threshold) { ++lessCount; }
            }
            SizeType low = 0;
            SizeType high = lessCount;
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] < threshold) { buffer[low++] = data[i]; }
                else { buffer[high++] = data[i]; }
            }
            for (SizeType i = 0; i < count; ++i) { data[i] = buffer[i]; }
            return lessCount;
        }
        /// <summary>把满足奇偶性的元素稳定放到前面（偶前奇后）。</summary>
        /// <param name="data">数组（就地修改）。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="buffer">临时缓冲，长度不小于 count。</param>
        /// <returns>偶数元素个数。</returns>
        static SizeType PartitionEven(Int32* data, SizeType count, Int32* buffer) noexcept
        {
            if (data == nullptr || buffer == nullptr || count == 0) { return 0; }
            SizeType evenCount = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if ((data[i] & 1) == 0) { ++evenCount; }
            }
            SizeType low = 0;
            SizeType high = evenCount;
            for (SizeType i = 0; i < count; ++i)
            {
                if ((data[i] & 1) == 0) { buffer[low++] = data[i]; }
                else { buffer[high++] = data[i]; }
            }
            for (SizeType i = 0; i < count; ++i) { data[i] = buffer[i]; }
            return evenCount;
        }
        /// <summary>校验分区结果（小于阈值全部在左侧）。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="split">分区点。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>分区正确返回 true。</returns>
        [[nodiscard]] static bool IsPartitioned(const Int32* data, SizeType count, SizeType split,
                                                Int32 threshold) noexcept
        {
            if (data == nullptr || split > count) { return false; }
            for (SizeType i = 0; i < split; ++i)
            {
                if (data[i] >= threshold) { return false; }
            }
            for (SizeType i = split; i < count; ++i)
            {
                if (data[i] < threshold) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_TWOPASSPARTITION_H
