// ASL/Text/WhitespaceKernels.h
// ASCII 空白裁剪与折叠内核
#ifndef ASL_TEXT_WHITESPACEKERNELS_H
#define ASL_TEXT_WHITESPACEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 空白裁剪与折叠内核工具。</summary>
    class WhitespaceKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WhitespaceKernels() = delete;
        /// <summary>去除首尾 ASCII 空白并返回视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType begin = 0, end = text.Length();
            while (begin < end && IsWhite(text[begin])) { ++begin; }
            while (end > begin && IsWhite(text[end - 1])) { --end; }
            return text.SubView(begin, end - begin);
        }
        /// <summary>去除开头 ASCII 空白。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView TrimLeft(StringView text) noexcept
        {
            SizeType begin = 0;
            while (begin < text.Length() && IsWhite(text[begin])) { ++begin; }
            return text.SubView(begin);
        }
        /// <summary>去除结尾 ASCII 空白。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView TrimRight(StringView text) noexcept
        {
            SizeType end = text.Length();
            while (end > 0 && IsWhite(text[end - 1])) { --end; }
            return text.SubView(0, end);
        }
        /// <summary>把连续 ASCII 空白折叠为单个空格并裁剪首尾。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Collapse(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            bool pending = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (IsWhite(ch)) { if (!output.IsEmpty()) { pending = true; } continue; }
                if (pending) { output.PushBack(' '); pending = false; }
                output.PushBack(ch);
            }
            return output.Length();
        }
        /// <summary>统计 ASCII 空白字符数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>空白字节数。</returns>
        [[nodiscard]] static SizeType Count(StringView text) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (IsWhite(text[i])) { ++total; }
            }
            return total;
        }
    private:
        /// <summary>判断是否为 ASCII 空白。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>空白返回 true。</returns>
        [[nodiscard]] static bool IsWhite(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\f' || ch == '\v';
        }
    };
}
#endif  // ASL_TEXT_WHITESPACEKERNELS_H
