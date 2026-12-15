#pragma once

// ============================================================================
//  Extension/Algorithms/MonotonicStackClassics.h
//  单调栈与括号五件套：每日温度 / 下一个更大元素 / 最小栈 / 字符串解码 / 括号分数
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  单调栈把 O(n²) 的"找右边第一个更大"降到 O(n)，是滑动窗口最值、股票跨度、
//  直方图的基础。括号类问题则考验"栈上保存什么状态"（索引/计数/字符串）。
//  本文件集中实现，可用 Python 对拍。
//
//  实现要点
//  * DailyTemperatures：递减栈存下标，遇更高温弹出并记录距离；
//  * NextGreaterCircular：遍历 2n，用 i%n 取环；
//  * MinStack：辅助最小值栈与主栈同步 push/pop；
//  * DecodeString：双栈（前缀串 + 重复次数）；
//  * ScoreOfParentheses：栈保存"当前层分数"，遇 ')' 结算。
//
//  边界
//  --------------------------------------------------------------------------
//  所有栈操作先判空，避免下溢；空串/空数组返回 0 或空。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>最小栈。</summary>
    class MinStackLite final
    {
    private:
        /// <summary>主栈。</summary>
        std::vector<Int32> values_;
        /// <summary>辅助最小值栈（与主栈同高）。</summary>
        std::vector<Int32> minimums_;

    public:
        /// <summary>压栈。</summary>
        void Push(Int32 value)
        {
            values_.push_back(value);
            minimums_.push_back(minimums_.empty()
                ? value : ((value < minimums_.back()) ? value : minimums_.back()));
        }

        /// <summary>弹栈（空栈无操作）。</summary>
        void Pop()
        {
            if (values_.empty()) { return; }
            values_.pop_back();
            minimums_.pop_back();
        }

        /// <summary>栈顶；空栈返回 -1。</summary>
        [[nodiscard]] Int32 Top() const noexcept
        {
            return values_.empty() ? -1 : values_.back();
        }

        /// <summary>最小值；空栈返回 -1。</summary>
        [[nodiscard]] Int32 Minimum() const noexcept
        {
            return minimums_.empty() ? -1 : minimums_.back();
        }

        /// <summary>是否为空。</summary>
        [[nodiscard]] bool Empty() const noexcept { return values_.empty(); }
    };

    /// <summary>单调栈与括号算法。</summary>
    class MonotonicStackClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        MonotonicStackClassics() = delete;

        /// <summary>每日温度：到下一个更高温的天数（无则 0）。</summary>
        /// <param name="temperatures">温度数组。</param>
        /// <param name="count">天数。</param>
        /// <param name="output">输出数组（容量 >= count）。</param>
        static void DailyTemperatures(const Int32* temperatures, SizeType count,
                                      Int32* output) noexcept
        {
            if (temperatures == nullptr || output == nullptr) { return; }
            for (SizeType i = 0; i < count; ++i) { output[i] = 0; }
            std::vector<SizeType> stack;
            for (SizeType i = 0; i < count; ++i)
            {
                while (!stack.empty() && temperatures[stack.back()] < temperatures[i])
                {
                    const SizeType index = stack.back();
                    stack.pop_back();
                    output[index] = static_cast<Int32>(i - index);
                }
                stack.push_back(i);
            }
        }

        /// <summary>循环数组中的下一个更大元素（无则 -1）。</summary>
        static void NextGreaterCircular(const Int32* values, SizeType count,
                                        Int32* output) noexcept
        {
            if (values == nullptr || output == nullptr) { return; }
            for (SizeType i = 0; i < count; ++i) { output[i] = -1; }
            if (count == 0) { return; }
            std::vector<SizeType> stack;
            for (SizeType step = 0; step < count * 2; ++step)
            {
                const SizeType index = step % count;
                while (!stack.empty() && values[stack.back()] < values[index])
                {
                    const SizeType target = stack.back();
                    stack.pop_back();
                    if (output[target] == -1) { output[target] = values[index]; }
                }
                if (step < count) { stack.push_back(index); }
            }
        }

        /// <summary>字符串解码（k[encoded] 展开）。</summary>
        /// <param name="text">编码串。</param>
        /// <returns>解码结果。</returns>
        [[nodiscard]] static String DecodeString(StringView text)
        {
            std::vector<String> prefixes;
            std::vector<Int64> repeats;
            String current;
            Int64 number = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c >= '0' && c <= '9')
                {
                    number = number * 10 + (c - '0');
                }
                else if (c == '[')
                {
                    prefixes.push_back(current);
                    repeats.push_back(number);
                    current = String();
                    number = 0;
                }
                else if (c == ']')
                {
                    if (prefixes.empty() || repeats.empty()) { return current; }   // 非法，容错
                    String expanded = prefixes.back();
                    prefixes.pop_back();
                    const Int64 times = repeats.back();
                    repeats.pop_back();
                    for (Int64 k = 0; k < times; ++k) { expanded.Append(current); }
                    current = std::move(expanded);
                }
                else
                {
                    current.Append(c);
                }
            }
            return current;
        }

        /// <summary>括号分数：()=1，(A)=2A，AB=A+B。</summary>
        [[nodiscard]] static Int64 ScoreOfParentheses(StringView text) noexcept
        {
            std::vector<Int64> stack;
            stack.push_back(0);
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == '(')
                {
                    stack.push_back(0);
                }
                else
                {
                    if (stack.size() < 2) { return 0; }   // 非法输入容错
                    const Int64 inner = stack.back();
                    stack.pop_back();
                    stack.back() += (inner == 0) ? 1 : (2 * inner);
                }
            }
            return stack.empty() ? 0 : stack.back();
        }
    };
}  // namespace ASL::Algorithms
