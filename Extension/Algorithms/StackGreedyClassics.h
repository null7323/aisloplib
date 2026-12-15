#pragma once

// ============================================================================
//  Extension/Algorithms/StackGreedyClassics.h
//  栈贪心经典题：小行星碰撞 / 移除 k 位数字
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  两题都是"用栈维护单调性"的具体题面求解，不是通用容器设施；按项目约定
//  物理分组到 Extension，命名空间仍为 ASL::*。实现只用调用方缓冲，不分配
//  中间容器，避免为一次求解引入额外堆开销。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * `AsteroidCollision`：正数向右、负数向左，绝对值是大小；相向时小者爆炸，
//    相等同归于尽，同向不碰撞。结果按原顺序写入 output，返回剩余个数；
//  * `RemoveKDigits`：删除 k 个数字使剩余数字最小，返回写入长度；结果去除
//    前导零，全删或空输入写 "0"（长度 1）；要求输出容量 >= 输入长度。
//  * 所有函数在指针为空、容量不足时返回 0 且不写输出。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

namespace ASL::Algorithms
{
    /// <summary>栈贪心经典问题求解器。</summary>
    class StackGreedyClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        StackGreedyClassics() = delete;

        /// <summary>小行星碰撞后的剩余序列。</summary>
        /// <param name="asteroids">小行星数组。</param>
        /// <param name="count">个数。</param>
        /// <param name="output">输出数组，容量至少 count。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>剩余个数；参数非法返回 0。</returns>
        static SizeType AsteroidCollision(const Int32* asteroids, SizeType count,
                                          Int32* output, SizeType capacity)
        {
            if (count == 0)
            {
                return 0;
            }
            if (asteroids == nullptr || output == nullptr || capacity < count)
            {
                return 0;
            }
            SizeType produced = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 current = asteroids[i];
                bool alive = true;
                while (alive && produced > 0 && current < 0 && output[produced - 1] > 0)
                {
                    const Int32 top = output[produced - 1];
                    if (top < -current)
                    {
                        --produced;   // 栈顶较小，爆炸
                    }
                    else if (top == -current)
                    {
                        --produced;   // 同归于尽
                        alive = false;
                    }
                    else
                    {
                        alive = false;   // 当前较小，爆炸
                    }
                }
                if (alive)
                {
                    output[produced++] = current;
                }
            }
            return produced;
        }

        /// <summary>删除 k 位数字后能得到的最小数字。</summary>
        /// <param name="number">十进制数字串。</param>
        /// <param name="k">要删除的位数。</param>
        /// <param name="output">输出缓冲，容量至少输入长度。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入长度；参数非法返回 0。</returns>
        static SizeType RemoveKDigits(StringView number, SizeType k,
                                      char* output, SizeType capacity)
        {
            if (output == nullptr || capacity == 0)
            {
                return 0;
            }
            const SizeType length = number.Length();
            if (length == 0 || k >= length)
            {
                output[0] = '0';
                return 1;
            }
            if (capacity < length)
            {
                return 0;
            }
            SizeType produced = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const char digit = number[i];
                while (k > 0 && produced > 0 && output[produced - 1] > digit)
                {
                    --produced;
                    --k;
                }
                output[produced++] = digit;
            }
            if (k > 0)
            {
                produced = (k >= produced) ? 0 : produced - k;
            }
            SizeType start = 0;
            while (start < produced && output[start] == '0')
            {
                ++start;
            }
            if (start == produced)
            {
                output[0] = '0';
                return 1;
            }
            const SizeType resultLength = produced - start;
            for (SizeType i = 0; i < resultLength; ++i)
            {
                output[i] = output[start + i];
            }
            return resultLength;
        }
    };
}  // namespace ASL::Algorithms
