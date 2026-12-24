// ASL/IO/LineEndingKernels.h
// 换行风格检测与转换内核
#ifndef ASL_IO_LINEENDINGKERNELS_H
#define ASL_IO_LINEENDINGKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>换行风格检测与转换内核工具。</summary>
    class LineEndingKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineEndingKernels() = delete;
        /// <summary>检测文本换行风格。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>0 无换行、1 LF、2 CRLF、3 CR；多风格时 CRLF 优先。</returns>
        [[nodiscard]] static UInt8 Detect(StringView text) noexcept
        {
            bool lf = false, crlf = false, cr = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\r')
                {
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { crlf = true; ++i; }
                    else { cr = true; }
                }
                else if (text[i] == '\n') { lf = true; }
            }
            if (crlf) { return 2; }
            if (cr) { return 3; }
            if (lf) { return 1; }
            return 0;
        }
        /// <summary>把所有换行统一为 LF。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType ToLf(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '\r')
                {
                    output.PushBack('\n');
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                }
                else { output.PushBack(ch); }
            }
            return output.Length();
        }
        /// <summary>把所有换行统一为 CRLF。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType ToCrlf(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '\r')
                {
                    output.PushBack('\r');
                    output.PushBack('\n');
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                }
                else if (ch == '\n')
                {
                    output.PushBack('\r');
                    output.PushBack('\n');
                }
                else { output.PushBack(ch); }
            }
            return output.Length();
        }
        /// <summary>统计换行中断序列数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>换行数量。</returns>
        [[nodiscard]] static SizeType CountBreaks(StringView text) noexcept
        {
            SizeType breaks = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\r')
                {
                    ++breaks;
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                }
                else if (text[i] == '\n') { ++breaks; }
            }
            return breaks;
        }
        /// <summary>判断文本是否混用多种换行风格。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>混用返回 true。</returns>
        [[nodiscard]] static bool HasMixedEndings(StringView text) noexcept
        {
            bool lf = false, crlf = false, cr = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\r')
                {
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { crlf = true; ++i; }
                    else { cr = true; }
                }
                else if (text[i] == '\n') { lf = true; }
            }
            return (lf ? 1 : 0) + (crlf ? 1 : 0) + (cr ? 1 : 0) > 1;
        }
    };
}
#endif  // ASL_IO_LINEENDINGKERNELS_H
