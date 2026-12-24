// ASL/IO/LineFeedKernels.h
// 换行风格统一与统计内核
#ifndef ASL_IO_LINEFEEDKERNELS_H
#define ASL_IO_LINEFEEDKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>换行风格统一与统计内核内核。</summary>
    class LineFeedKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineFeedKernels() = delete;
        /// <summary>将 CRLF 与 CR 统一转换为 LF。</summary>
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
                if (text[i] == '\r')
                {
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                    output.PushBack('\n');
                }
                else { output.PushBack(text[i]); }
            }
            return output.Length();
        }
        /// <summary>将孤立 LF 或 CR 统一转换为 CRLF。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType ToCrLf(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\r')
                {
                    output.PushBack('\r'); output.PushBack('\n');
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                }
                else if (text[i] == '\n') { output.PushBack('\r'); output.PushBack('\n'); }
                else { output.PushBack(text[i]); }
            }
            return output.Length();
        }
        /// <summary>分别统计 CRLF、LF 与 CR 换行数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="crlf">输出 CRLF 数。</param>
        /// <param name="lf">输出孤立 LF 数。</param>
        /// <param name="cr">输出孤立 CR 数。</param>
        /// <returns>无返回值。</returns>
        static void CountStyles(StringView text, SizeType& crlf, SizeType& lf, SizeType& cr)
        {
            crlf = 0; lf = 0; cr = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\r')
                {
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { ++crlf; ++i; }
                    else { ++cr; }
                }
                else if (text[i] == '\n') { ++lf; }
            }
        }
    };
}
#endif  // ASL_IO_LINEFEEDKERNELS_H
