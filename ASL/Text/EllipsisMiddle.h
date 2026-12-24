// ASL/Text/EllipsisMiddle.h
// 中间省略截断
#ifndef ASL_TEXT_ELLIPSISMIDDLE_H
#define ASL_TEXT_ELLIPSISMIDDLE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>中间省略截断工具。</summary>
    class EllipsisMiddle final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EllipsisMiddle() = delete;
        /// <summary>在中间放置省略号，把文本压缩到指定最大长度。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="maxLength">最大输出长度。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="ellipsis">省略标记，默认三个点。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Fit(StringView text, SizeType maxLength, String& output,
                            StringView ellipsis = StringView("..."))
        {
            output.Clear();
            output.Reserve(ellipsis.Length());
            if (text.Length() <= maxLength)
            {
                const SizeType textLength = text.Length();
                for (SizeType i = 0; i < textLength; ++i) { output.PushBack(text[i]); }
                return output.Length();
            }
            if (maxLength <= ellipsis.Length())
            {
                for (SizeType i = 0; i < maxLength && i < ellipsis.Length(); ++i)
                {
                    output.PushBack(ellipsis[i]);
                }
                return output.Length();
            }
            const SizeType keep = maxLength - ellipsis.Length();
            const SizeType head = keep / 2;
            const SizeType tail = keep - head;
            for (SizeType i = 0; i < head; ++i) { output.PushBack(text[i]); }
            const SizeType ellipsisLength = ellipsis.Length();
            for (SizeType i = 0; i < ellipsisLength; ++i) { output.PushBack(ellipsis[i]); }
            for (SizeType i = text.Length() - tail; i < text.Length(); ++i) { output.PushBack(text[i]); }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_ELLIPSISMIDDLE_H
