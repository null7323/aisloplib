#pragma once

// ============================================================================
//  Extension/Algorithms/StackListClassics.h
//  栈与链表三件套：逆波兰式求值 / 两数相加（逆序链表）/ 合并 K 个有序链表
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  栈最经典的表达式求值（编译器/计算器用），链表最经典的两数相加与归并。
//  合并 K 路用最小堆达到 O(N log K)，比逐个合并的 O(N·K) 更适合大数据。
//  本文件用扁平数组建模链表节点值，专注算法逻辑，可用 Python 对拍。
//
//  实现要点
//  * EvaluateRpn：栈 + 四则运算，除法向零截断；
//  * AddTwoNumbers：逐位相加 + 进位；
//  * MergeKSortedLists：按 lengths 切片，用最小堆归并。
//
//  边界
//  --------------------------------------------------------------------------
//  链表用低位在前的数组表示；空链表面数为 0。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <queue>
#include <tuple>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>栈与链表经典算法。</summary>
    class StackListClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        StackListClassics() = delete;

        /// <summary>逆波兰式求值。</summary>
        /// <param name="tokens">token 数组（数字或 +-*/）。</param>
        /// <param name="count">token 数。</param>
        /// <returns>结果；非法返回 0。</returns>
        [[nodiscard]] static Int64 EvaluateRpn(const char* const* tokens, SizeType count) noexcept
        {
            if (tokens == nullptr || count == 0) { return 0; }
            std::vector<Int64> stack;
            for (SizeType i = 0; i < count; ++i)
            {
                const StringView token(tokens[i]);
                if (token == StringView("+") || token == StringView("-")
                    || token == StringView("*") || token == StringView("/"))
                {
                    if (stack.size() < 2) { return 0; }
                    const Int64 right = stack.back();
                    stack.pop_back();
                    const Int64 left = stack.back();
                    stack.pop_back();
                    if (token == StringView("+")) { stack.push_back(left + right); }
                    else if (token == StringView("-")) { stack.push_back(left - right); }
                    else if (token == StringView("*")) { stack.push_back(left * right); }
                    else
                    {
                        if (right == 0) { return 0; }
                        stack.push_back(left / right);   // 向零截断
                    }
                }
                else
                {
                    Int64 value = 0;
                    bool negative = false;
                    SizeType position = 0;
                    if (token.Length() > 0 && token[0] == '-')
                    {
                        negative = true;
                        position = 1;
                    }
                    if (position >= token.Length()) { return 0; }
                    for (; position < token.Length(); ++position)
                    {
                        if (token[position] < '0' || token[position] > '9') { return 0; }
                        value = value * 10 + (token[position] - '0');
                    }
                    stack.push_back(negative ? -value : value);
                }
            }
            return stack.empty() ? 0 : stack.back();
        }

        /// <summary>两数相加（低位在前的数组）。</summary>
        /// <param name="left">数 a。</param>
        /// <param name="leftCount">a 位数。</param>
        /// <param name="right">数 b。</param>
        /// <param name="rightCount">b 位数。</param>
        /// <param name="output">结果数组（容量 >= max+1）。</param>
        /// <returns>结果位数。</returns>
        [[nodiscard]] static SizeType AddTwoNumbers(const Int32* left, SizeType leftCount,
                                                    const Int32* right, SizeType rightCount,
                                                    Int32* output) noexcept
        {
            if (output == nullptr) { return 0; }
            SizeType index = 0;
            Int32 carry = 0;
            const SizeType maximum = (leftCount > rightCount) ? leftCount : rightCount;
            while (index < maximum || carry != 0)
            {
                const Int32 a = (index < leftCount && left != nullptr) ? left[index] : 0;
                const Int32 b = (index < rightCount && right != nullptr) ? right[index] : 0;
                const Int32 sum = a + b + carry;
                output[index] = sum % 10;
                carry = sum / 10;
                ++index;
            }
            return index;
        }

        /// <summary>合并 K 个有序链表。</summary>
        /// <param name="lengths">每条链长度。</param>
        /// <param name="listCount">链数。</param>
        /// <param name="values">所有链的值（按链顺序拼接）。</param>
        /// <param name="output">输出（容量 >= 总值数）。</param>
        /// <returns>合并后元素数。</returns>
        [[nodiscard]] static SizeType MergeKSortedLists(const SizeType* lengths, SizeType listCount,
                                                        const Int32* values, Int32* output) noexcept
        {
            if (lengths == nullptr || values == nullptr || output == nullptr) { return 0; }
            // 最小堆：(值, 链下标, 链内下标)
            using Entry = std::tuple<Int32, SizeType, SizeType>;
            std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap;
            SizeType base = 0;
            for (SizeType list = 0; list < listCount; ++list)
            {
                if (lengths[list] > 0)
                {
                    heap.push(Entry(values[base], list, 0));
                }
                base += lengths[list];
            }
            SizeType produced = 0;
            while (!heap.empty())
            {
                const Entry current = heap.top();
                heap.pop();
                output[produced++] = std::get<0>(current);
                const SizeType list = std::get<1>(current);
                const SizeType index = std::get<2>(current) + 1;
                if (index < lengths[list])
                {
                    // 重新计算该链的起始偏移
                    SizeType offset = 0;
                    for (SizeType l = 0; l < list; ++l) { offset += lengths[l]; }
                    heap.push(Entry(values[offset + index], list, index));
                }
            }
            return produced;
        }
    };
}  // namespace ASL::Algorithms
