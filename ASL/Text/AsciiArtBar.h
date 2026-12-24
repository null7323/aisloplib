// ASL/Text/AsciiArtBar.h
// ASCII 进度条与填充条渲染工具
#ifndef ASL_TEXT_ASCIIARTBAR_H
#define ASL_TEXT_ASCIIARTBAR_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 进度条与填充条渲染工具内核。</summary>
    class AsciiArtBar final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AsciiArtBar() = delete;
        /// <summary>按比例渲染进度条（不含括号）。</summary>
        /// <param name="ratio">比例 0..1。</param>
        /// <param name="width">条宽度。</param>
        /// <param name="filled">已填充字符。</param>
        /// <param name="empty">未填充字符。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Render(double ratio, SizeType width, char filled, char empty, String& output)
        {
            output.Clear();
            if (width == 0) { return 0; }
            const double clamped = (ratio < 0.0) ? 0.0 : ((ratio > 1.0) ? 1.0 : ratio);
            const SizeType done = static_cast<SizeType>(clamped * static_cast<double>(width));
            for (SizeType i = 0; i < width; ++i) { output.PushBack(i < done ? filled : empty); }
            return output.Length();
        }
        /// <summary>渲染带中括号的进度条。</summary>
        /// <param name="ratio">比例 0..1。</param>
        /// <param name="width">条宽度。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType RenderBracketed(double ratio, SizeType width, String& output)
        {
            output.Clear();
            String bar;
            Render(ratio, width, '#', '-', bar);
            output.PushBack('[');
            for (SizeType i = 0; i < bar.Length(); ++i) { output.PushBack(bar[i]); }
            output.PushBack(']');
            return output.Length();
        }
        /// <summary>计算百分号标签（0%..100%）字符数。</summary>
        /// <param name="percent">百分比（截断到 100）。</param>
        /// <returns>字符数。</returns>
        [[nodiscard]] static SizeType PercentLength(UInt32 percent) noexcept
        {
            if (percent <= 9) { return 2; }
            if (percent <= 99) { return 3; }
            return 4;
        }
    };
}
#endif  // ASL_TEXT_ASCIIARTBAR_H
