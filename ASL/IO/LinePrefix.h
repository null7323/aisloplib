// ASL/IO/LinePrefix.h
// 为文本每一行添加前缀（保留末尾换行但不产生空行前缀）
#ifndef ASL_IO_LINEPREFIX_H
#define ASL_IO_LINEPREFIX_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>行前缀添加工具。</summary>
    class LinePrefix final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LinePrefix() = delete;
        /// <summary>给每行文本加前缀。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="prefix">前缀。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, StringView prefix, String& output)
        {
            output.Clear();
            output.Reserve(prefix.Length());
            if (text.IsEmpty()) { return 0; }
            bool lineStart = true;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (lineStart)
                {
                    const SizeType prefixLength = prefix.Length();
                    for (SizeType p = 0; p < prefixLength; ++p) { output.PushBack(prefix[p]); }
                    lineStart = false;
                }
                const char ch = text[i];
                output.PushBack(ch);
                if (ch == '\n') { lineStart = true; }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_IO_LINEPREFIX_H
