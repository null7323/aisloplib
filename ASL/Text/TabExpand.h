// ASL/Text/TabExpand.h
// 制表符按停靠位展开工具
#ifndef ASL_TEXT_TABEXPAND_H
#define ASL_TEXT_TABEXPAND_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>制表符按停靠位展开工具内核。</summary>
    class TabExpand final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TabExpand() = delete;
        /// <summary>按固定制表宽度展开制表符。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="tabStop">制表宽度。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数，tabStop 为 0 返回 0。</returns>
        static SizeType Expand(StringView text, SizeType tabStop, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (tabStop == 0) { return 0; }
            SizeType column = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\t')
                {
                    const SizeType spaces = tabStop - (column % tabStop);
                    for (SizeType k = 0; k < spaces; ++k) { output.PushBack(' '); }
                    column += spaces;
                }
                else
                {
                    output.PushBack(text[i]);
                    column = (text[i] == '\n') ? 0 : column + 1;
                }
            }
            return output.Length();
        }
        /// <summary>计算展开后的末尾列号。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="tabStop">制表宽度。</param>
        /// <returns>末尾列号。</returns>
        static SizeType VisualColumn(StringView text, SizeType tabStop) noexcept
        {
            if (tabStop == 0) { return text.Length(); }
            SizeType column = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\t') { column += tabStop - (column % tabStop); }
                else if (text[i] == '\n') { column = 0; }
                else { ++column; }
            }
            return column;
        }
    };
}
#endif  // ASL_TEXT_TABEXPAND_H
