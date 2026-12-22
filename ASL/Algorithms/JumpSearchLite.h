// ASL/Algorithms/JumpSearchLite.h
// 跳跃查找
#ifndef ASL_ALGORITHMS_JUMPSEARCHLITE_H
#define ASL_ALGORITHMS_JUMPSEARCHLITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按 √n 步长跳跃的查找。</summary>
    /// <remarks>
    /// 先按固定步长跳过整块、再在块内线性扫描，总共约 2√n 次比较。
    /// 它比二分慢，但只需要"顺序前进"这种访问模式，
    /// 对只能顺序读的存储（磁带、流）或分支代价很高的平台更友好。
    /// </remarks>
    class JumpSearchLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JumpSearchLite() = delete;
        /// <summary>在升序数组中查找目标值。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>命中下标，否则 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Find(const Int32* values, SizeType count,
                                           Int32 target) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            const SizeType step = BlockSize(count);
            SizeType previous = 0;
            SizeType current = step;
            while (current < count && values[current] < target)
            {
                previous = current;
                current += step;
            }
            const SizeType end = current < count ? current : count - 1;
            for (SizeType index = previous; index <= end; ++index)
            {
                if (values[index] == target) { return index; }
                if (values[index] > target) { break; }
            }
            return InvalidIndex;
        }
        /// <summary>求跳跃步长（floor(√count)）。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>步长，至少为 1。</returns>
        [[nodiscard]] static SizeType BlockSize(SizeType count) noexcept
        {
            if (count < 2) { return 1; }
            SizeType step = 1;
            while ((step + 1) * (step + 1) <= count) { ++step; }
            return step;
        }
        /// <summary>判断升序数组是否含有目标值。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>含有返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* values, SizeType count,
                                           Int32 target) noexcept
        {
            return Find(values, count, target) != InvalidIndex;
        }
    };
}
#endif  // ASL_ALGORITHMS_JUMPSEARCHLITE_H
