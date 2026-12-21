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
        /// <summary>反转文本中各行的顺序，保留末尾换行状态。</summary>
        /// <param name="text">输入多行文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, String& output)
        {
            output.Clear();
            if (text.IsEmpty()) { return 0; }
            const bool trailingNewline = text[text.Length() - 1] == '\n';
            const SizeType bodyLength = trailingNewline ? text.Length() - 1 : text.Length();
            SizeType starts[256] = {}, ends[256] = {}, count = 0;
            SizeType lineStart = 0;
            for (SizeType i = 0; i <= bodyLength && count < 256; ++i)
            {
                if (i == bodyLength || text[i] == '\n')
                {
                    starts[count] = lineStart;
                    ends[count] = i;
                    ++count;
                    lineStart = i + 1;
                }
            }
            for (SizeType k = count; k > 0; --k)
            {
                for (SizeType i = starts[k - 1]; i < ends[k - 1]; ++i) { output.PushBack(text[i]); }
                if (k > 1) { output.PushBack('\n'); }
            }
            if (trailingNewline) { output.PushBack('\n'); }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_LINEREVERSE_H
