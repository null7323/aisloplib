// ASL/CodeDom/DocCommentWrap.h
// 文档注释自动折行：按词边界输出 /// 前缀行
#ifndef ASL_CODEDOM_DOCCOMMENTWRAP_H
#define ASL_CODEDOM_DOCCOMMENTWRAP_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>文档注释折行工具。</summary>
    class DocCommentWrap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DocCommentWrap() = delete;

        /// <summary>把文本折行为 "/// " 前缀的多行注释。</summary>
        /// <param name="text">输入文本（空白分隔单词）。</param>
        /// <param name="width">每行最大字符数（含前缀）。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Wrap(StringView text, SizeType width, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (width < 5) { width = 5; }
            const StringView prefix("/// ");
            String line;
            bool hasWord = false;
            SizeType position = 0;
            auto flush = [&]()
            {
                if (hasWord)
                {
                    if (!output.IsEmpty()) { output.PushBack('\n'); }
                    output.Append(prefix);
                    output.Append(line);
                    line.Clear();
                    hasWord = false;
                }
            };
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                while (position < text.Length() &&
                       (text[position] == ' ' || text[position] == '\t' ||
                        text[position] == '\r' || text[position] == '\n'))
                {
                    ++position;
                }
                if (position >= text.Length()) { break; }
                SizeType end = position;
                while (end < text.Length() && text[end] != ' ' && text[end] != '\t' &&
                       text[end] != '\r' && text[end] != '\n')
                {
                    ++end;
                }
                const StringView word = text.SubString(position, end - position);
                position = end;
                const SizeType extra = prefix.Length() + line.Length() +
                                       (hasWord ? 1u : 0u) + word.Length();
                if (hasWord && extra > width) { flush(); }
                if (hasWord) { line.PushBack(' '); }
                for (SizeType i = 0; i < word.Length(); ++i) { line.PushBack(word[i]); }
                hasWord = true;
            }
            flush();
            return output.Length();
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_DOCCOMMENTWRAP_H
