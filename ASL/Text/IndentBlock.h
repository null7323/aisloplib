// ASL/Text/IndentBlock.h
// 多行文本块缩进
#ifndef ASL_TEXT_INDENTBLOCK_H
#define ASL_TEXT_INDENTBLOCK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>多行文本块缩进工具。</summary>
    class IndentBlock final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IndentBlock() = delete;
        /// <summary>为文本中每个非空行添加固定缩进前缀。</summary>
        /// <param name="text">输入多行文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="indent">缩进前缀，默认四个空格。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, String& output, StringView indent = StringView("    "))
        {
            output.Clear();
            output.Reserve(indent.Length());
            bool lineStart = true;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (lineStart && ch != '\n')
                {
                    const SizeType indentLength = indent.Length();
                    for (SizeType k = 0; k < indentLength; ++k) { output.PushBack(indent[k]); }
                }
                output.PushBack(ch);
                lineStart = (ch == '\n');
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_INDENTBLOCK_H
