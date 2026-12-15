#pragma once

// ============================================================================
//  Extension/Algorithms/TaskScheduling.h
//  任务调度：同种任务必须间隔至少 cooldown 个空位时的最短总长度 / 最少空位
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  这是「频次决定下界、空位可被其他任务填满」的闭式贪心：出现最多的任务
//  决定骨架长度，剩余任务优先填进骨架之间的空位。库里的
//  `Algorithms/JobSequencing.h` 处理截止期与收益，不涉及同种任务的冷却间隔；
//  本文件只回答「排满这些任务所需的最短时间片数」，不输出具体排程。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * `tasks[i]` 是任务编号，相同的整数表示同一种任务，具体数值无意义；
//  * `cooldown` 表示两个相同任务之间至少要隔开的时间片数：
//    `cooldown == 0` 时相同任务可以相邻；
//  * 返回值为最短总长度（含必须的空闲时间片）；空输入返回 0；
//    指针为空但 `count > 0` 视为非法输入，返回 0；
//  * `MinimumIdle` 返回 `MinimumLength - count`，即必须插入的空位数。
//
//  溢出约定
//  --------------------------------------------------------------------------
//  `(最大频次 - 1) * (cooldown + 1) + 最大频次的任务种数` 若超出 `SizeType`
//  上限，直接返回 `SizeType` 的最大值，不做静默回绕。
//
//  复杂度
//  --------------------------------------------------------------------------
//  时间 O(n log n)（排序求频次），额外空间 O(n)。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>带冷却间隔的任务调度求解器。</summary>
    class TaskScheduling final
    {
    public:
        /// <summary>排完全部任务所需的最短总长度。</summary>
        /// <param name="tasks">任务编号数组。</param>
        /// <param name="count">任务个数。</param>
        /// <param name="cooldown">相同任务之间至少间隔的时间片数。</param>
        /// <returns>最短总长度；空输入或非法输入返回 0。</returns>
        [[nodiscard]] static SizeType MinimumLength(const Int32* tasks, SizeType count,
                                                    SizeType cooldown) noexcept
        {
            if (tasks == nullptr || count == 0)
            {
                return 0;
            }

            std::vector<Int32> sorted(tasks, tasks + count);
            std::sort(sorted.begin(), sorted.end());

            SizeType maxFrequency = 0;
            SizeType maxKinds = 0;
            SizeType index = 0;
            while (index < count)
            {
                SizeType next = index + 1;
                while (next < count && sorted[next] == sorted[index])
                {
                    ++next;
                }
                const SizeType frequency = next - index;
                if (frequency > maxFrequency)
                {
                    maxFrequency = frequency;
                    maxKinds = 1;
                }
                else if (frequency == maxFrequency)
                {
                    ++maxKinds;
                }
                index = next;
            }

            // (maxFrequency - 1) * (cooldown + 1) + maxKinds，带溢出保护。
            const SizeType maximum = ~static_cast<SizeType>(0);
            const SizeType slots = (cooldown == maximum) ? maximum : cooldown + 1;
            const SizeType rows = maxFrequency - 1;
            SizeType skeleton = maximum;
            if (rows == 0)
            {
                skeleton = maxKinds;
            }
            else if (slots == 0 || rows <= (maximum - maxKinds) / slots)
            {
                skeleton = rows * slots + maxKinds;
            }
            const SizeType result = (skeleton > count) ? skeleton : count;
            return result;
        }

        /// <summary>排完全部任务所需插入的最少空闲时间片数。</summary>
        /// <param name="tasks">任务编号数组。</param>
        /// <param name="count">任务个数。</param>
        /// <param name="cooldown">相同任务之间至少间隔的时间片数。</param>
        /// <returns>最少空位数；空输入或非法输入返回 0。</returns>
        [[nodiscard]] static SizeType MinimumIdle(const Int32* tasks, SizeType count,
                                                  SizeType cooldown) noexcept
        {
            const SizeType length = MinimumLength(tasks, count, cooldown);
            if (length <= count)
            {
                return 0;
            }
            return length - count;
        }
    };
}  // namespace ASL::Algorithms
