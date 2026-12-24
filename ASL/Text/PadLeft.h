// ASL/Text/PadLeft.h
// 左侧填充到指定宽度
#ifndef ASL_TEXT_PADLEFT_H
#define ASL_TEXT_PADLEFT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>左侧填充到指定宽度工具。</summary>
    class PadLeft final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PadLeft() = delete;
        /// <summary>当文本长度不足时在左侧填充指定字符至目标长度。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="width">目标最小长度。</param>
        /// <param name="fill">填充字符。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, SizeType width, char fill, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (width > text.Length())
            {
                for (SizeType i = text.Length(); i < width; ++i) { output.PushBack(fill); }
            }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i) { output.PushBack(text[i]); }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_PADLEFT_H
