// ASL/CodeDom/DocTagExtract.h
// XML 文档标签值提取工具
#ifndef ASL_CODEDOM_DOCTAGEXTRACT_H
#define ASL_CODEDOM_DOCTAGEXTRACT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>XML 文档标签值提取工具内核。</summary>
    class DocTagExtract final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DocTagExtract() = delete;
        /// <summary>提取单行 <tag>content</tag> 内容。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="tag">标签名。</param>
        /// <param name="value">输出内容视图。</param>
        /// <returns>找到完整标签返回 true。</returns>
        [[nodiscard]] static bool ExtractTag(StringView line, StringView tag, StringView& value)
        {
            String openTag;
            openTag.PushBack('<');
            const SizeType tagLength = tag.Length();
            for (SizeType i = 0; i < tagLength; ++i) { openTag.PushBack(tag[i]); }
            openTag.PushBack('>');
            SizeType begin = 0;
            while (begin + openTag.Length() <= line.Length())
            {
                if (line.SubView(begin, openTag.Length()) == StringView(openTag.Data(), openTag.Length()))
                {
                    begin += openTag.Length();
                    break;
                }
                ++begin;
            }
            if (begin + openTag.Length() + 1 > line.Length()) { return false; }
            SizeType end = begin;
            while (end + tag.Length() + 2 <= line.Length())
            {
                if (line[end] == '<' && line[end + 1] == '/' &&
                    line.SubView(end + 2, tag.Length()) == tag && line[end + 2 + tag.Length()] == '>')
                {
                    value = line.SubView(begin, end - begin);
                    return true;
                }
                ++end;
            }
            return false;
        }
        /// <summary>剥离文本中的 XML 标签并保留正文。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType StripXmlTags(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength;)
            {
                if (text[i] == '<')
                {
                    SizeType end = i + 1;
                    while (end < text.Length() && text[end] != '>') { ++end; }
                    if (end < text.Length()) { i = end + 1; continue; }
                }
                output.PushBack(text[i++]);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_CODEDOM_DOCTAGEXTRACT_H
