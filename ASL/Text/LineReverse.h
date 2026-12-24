// ASL/Text/LineReverse.h
// 行顺序反转
#ifndef ASL_TEXT_LINEREVERSE_H
#define ASL_TEXT_LINEREVERSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>行顺序反转工具。</summary>
    class LineReverse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineReverse() = delete;
        /// <summary>反转文本中各行的顺序，保留末尾换行状态，行数不设上限。</summary>
        /// <param name="text">输入多行文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (text.IsEmpty()) { return 0; }
            const bool trailingNewline = text[text.Length() - 1] == '\n';
            const SizeType bodyLength = trailingNewline ? text.Length() - 1 : text.Length();
            SizeType end = bodyLength;
            bool firstLine = true;
            while (true)
            {
                SizeType start = end;
                while (start > 0 && text[start - 1] != '\n') { --start; }
                if (!firstLine) { output.PushBack('\n'); }
                firstLine = false;
                for (SizeType i = start; i < end; ++i) { output.PushBack(text[i]); }
                if (start == 0) { break; }
                end = start - 1;
            }
            if (trailingNewline) { output.PushBack('\n'); }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_LINEREVERSE_H
