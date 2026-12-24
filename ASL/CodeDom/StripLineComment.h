// ASL/CodeDom/StripLineComment.h
// 剥离行尾注释
#ifndef ASL_CODEDOM_STRIPLINECOMMENT_H
#define ASL_CODEDOM_STRIPLINECOMMENT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>剥离行尾注释工具。</summary>
    class StripLineComment final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StripLineComment() = delete;
        /// <summary>剥离行内 // 注释，保留字符串与字符字面量中的内容。</summary>
        /// <param name="line">输入行文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Strip(StringView line, String& output)
        {
            output.Clear();
            output.Reserve(line.Length());
            char quote = 0;
            SizeType end = line.Length();
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                const char ch = line[i];
                if (quote != 0)
                {
                    if (ch == '\\' && quote == '"' && i + 1 < line.Length())
                    {
                        ++i;
                        continue;
                    }
                    if (ch == quote) { quote = 0; }
                    continue;
                }
                if (ch == '"' || ch == '\'') { quote = ch; continue; }
                if (ch == '/' && i + 1 < line.Length() && line[i + 1] == '/')
                {
                    end = i;
                    break;
                }
            }
            for (SizeType i = 0; i < end; ++i) { output.PushBack(line[i]); }
            return output.Length();
        }
    };
}
#endif  // ASL_CODEDOM_STRIPLINECOMMENT_H
