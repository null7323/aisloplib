// ASL/Text/BracketDepthScan.h
// 括号深度与配对检查
#ifndef ASL_TEXT_BRACKETDEPTHSCAN_H
#define ASL_TEXT_BRACKETDEPTHSCAN_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>括号深度统计与配对校验。</summary>
    /// <remarks>
    /// 只维护一个深度计数器即可判断三种括号是否配对：遇到开括号加一、
    /// 闭括号减一，减到负数立刻判定不配对；扫描结束深度非零也会泄漏括号。
    /// 同时记录最大深度，可用于给嵌套结构预留栈空间。
    /// </remarks>
    class BracketDepthScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BracketDepthScan() = delete;
        /// <summary>统计最大嵌套深度。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>最大深度；不配对时返回 -1。</returns>
        [[nodiscard]] static Int32 MaxDepth(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            Int32 depth = 0;
            Int32 best = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                const char value = text[index];
                if (IsOpen(value)) { ++depth; }
                else if (IsClose(value))
                {
                    --depth;
                    if (depth < 0) { return -1; }
                    continue;
                }
                else { continue; }
                if (depth > best) { best = depth; }
            }
            return depth == 0 ? best : -1;
        }
        /// <summary>判断三种括号是否配对。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>配对返回 true。</returns>
        [[nodiscard]] static bool IsBalanced(const char* text, SizeType length) noexcept
        {
            return MaxDepth(text, length) >= 0;
        }
        /// <summary>定位第一个导致不配对的字符偏移。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>偏移；配对完整返回 length。</returns>
        [[nodiscard]] static SizeType FirstUnbalanced(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return InvalidIndex; }
            Int32 depth = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                if (IsOpen(text[index])) { ++depth; }
                else if (IsClose(text[index]))
                {
                    --depth;
                    if (depth < 0) { return index; }
                }
            }
            return length;
        }
        /// <summary>统计开括号与闭括号个数。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="openCount">输出开括号个数。</param>
        /// <param name="closeCount">输出闭括号个数。</param>
        static void Count(const char* text, SizeType length, SizeType& openCount,
                          SizeType& closeCount) noexcept
        {
            openCount = 0;
            closeCount = 0;
            if (text == nullptr) { return; }
            for (SizeType index = 0; index < length; ++index)
            {
                if (IsOpen(text[index])) { ++openCount; }
                else if (IsClose(text[index])) { ++closeCount; }
            }
        }
    private:
        /// <summary>判断是否为开括号。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是开括号返回 true。</returns>
        static bool IsOpen(char value) noexcept
        {
            return value == '(' || value == '[' || value == '{';
        }
        /// <summary>判断是否为闭括号。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是闭括号返回 true。</returns>
        static bool IsClose(char value) noexcept
        {
            return value == ')' || value == ']' || value == '}';
        }
    };
}
#endif  // ASL_TEXT_BRACKETDEPTHSCAN_H
