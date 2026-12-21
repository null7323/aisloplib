// ============================================================================
//  ASL/Algorithms/NextGreaterFast.h
//  单调栈模板：下一个更大/不小于元素与下一个更小元素下标
// ============================================================================
#ifndef ASL_ALGORITHMS_NEXTGREATERFAST_H
#define ASL_ALGORITHMS_NEXTGREATERFAST_H

#include "../Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>基于单调栈的相邻更大/更小元素定位。</summary>
    class NextGreaterFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NextGreaterFast() = delete;

        /// <summary>对每个位置求右侧第一个严格更大的元素下标。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组（长度至少 count）；无解写 InvalidIndex。</param>
        template <typename T>
        static void NextGreater(const T* data, SizeType count,
                                SizeType* output)
        {
            Compute(data, count, output, [](const T& left, const T& right)
            {
                return left < right;
            });
        }

        /// <summary>对每个位置求右侧第一个大于等于的元素下标。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组；无解写 InvalidIndex。</param>
        template <typename T>
        static void NextGreaterOrEqual(const T* data, SizeType count,
                                       SizeType* output)
        {
            Compute(data, count, output, [](const T& left, const T& right)
            {
                return left <= right;
            });
        }

        /// <summary>对每个位置求右侧第一个严格更小的元素下标。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组；无解写 InvalidIndex。</param>
        template <typename T>
        static void NextSmaller(const T* data, SizeType count,
                                SizeType* output)
        {
            Compute(data, count, output, [](const T& left, const T& right)
            {
                return left > right;
            });
        }

        /// <summary>对每个位置求右侧第一个小于等于的元素下标。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组；无解写 InvalidIndex。</param>
        template <typename T>
        static void NextSmallerOrEqual(const T* data, SizeType count,
                                       SizeType* output)
        {
            Compute(data, count, output, [](const T& left, const T& right)
            {
                return left >= right;
            });
        }

    private:
        /// <summary>通用单调栈计算：当栈顶与新元素满足 pop 条件时回填下标。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="shouldPop">判断栈顶是否被当前元素"解决"。</param>
        template <typename T, typename Predicate>
        static void Compute(const T* data, SizeType count, SizeType* output,
                            Predicate shouldPop)
        {
            if (output == nullptr || count == 0 || data == nullptr) { return; }
            std::vector<SizeType> stack;
            stack.reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                while (!stack.empty() && shouldPop(data[stack.back()], data[index]))
                {
                    output[stack.back()] = index;
                    stack.pop_back();
                }
                output[index] = InvalidIndex;
                stack.push_back(index);
            }
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_NEXTGREATERFAST_H
