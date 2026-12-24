// ASL/Text/LineSliceKernels.h
// 行边界扫描与切片内核
#ifndef ASL_TEXT_LINESLICEKERNELS_H
#define ASL_TEXT_LINESLICEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>行边界扫描与切片内核内核。</summary>
    class LineSliceKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineSliceKernels() = delete;
        /// <summary>统计文本行数，末尾换行不额外计行。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>行数，空文本返回 0。</returns>
        [[nodiscard]] static SizeType CountLines(StringView text) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            SizeType lines = 1;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\n' && i + 1 < text.Length()) { ++lines; }
            }
            return lines;
        }
        /// <summary>查询指定行的起始偏移与长度（不含换行符）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="index">零基行号。</param>
        /// <param name="start">输出起始偏移。</param>
        /// <param name="length">输出行长度。</param>
        /// <returns>行号有效返回 true。</returns>
        [[nodiscard]] static bool LineBounds(StringView text, SizeType index, SizeType& start, SizeType& length) noexcept
        {
            start = 0; length = 0;
            SizeType current = 0;
            SizeType cursor = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                SizeType end = cursor;
                while (end < text.Length() && text[end] != '\n') { ++end; }
                if (current == index)
                {
                    start = cursor;
                    length = (end > cursor && text[end - 1] == '\r') ? end - cursor - 1 : end - cursor;
                    return true;
                }
                ++current;
                cursor = (end < text.Length()) ? end + 1 : end;
            }
            return false;
        }
        /// <summary>提取指定行内容到输出字符串。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="index">零基行号。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>行号有效返回 true。</returns>
        [[nodiscard]] static bool LineAt(StringView text, SizeType index, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            SizeType start = 0, length = 0;
            if (!LineBounds(text, index, start, length)) { return false; }
            for (SizeType i = 0; i < length; ++i) { output.PushBack(text[start + i]); }
            return true;
        }
        /// <summary>求最长行长度（不含换行符）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长行字节数。</returns>
        [[nodiscard]] static SizeType MaxLineLength(StringView text) noexcept
        {
            SizeType best = 0, cursor = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                SizeType end = cursor;
                while (end < text.Length() && text[end] != '\n') { ++end; }
                const SizeType len = (end > cursor && text[end - 1] == '\r') ? end - cursor - 1 : end - cursor;
                if (len > best) { best = len; }
                cursor = (end < text.Length()) ? end + 1 : end;
            }
            return best;
        }
    };
}
#endif  // ASL_TEXT_LINESLICEKERNELS_H
