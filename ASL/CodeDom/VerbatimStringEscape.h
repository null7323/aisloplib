// ASL/CodeDom/VerbatimStringEscape.h
// C# 逐字字符串转义
#ifndef ASL_CODEDOM_VERBATIMSTRINGESCAPE_H
#define ASL_CODEDOM_VERBATIMSTRINGESCAPE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>C# 逐字字符串转义工具。</summary>
    class VerbatimStringEscape final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VerbatimStringEscape() = delete;
        /// <summary>将文本包装为 C# 逐字字符串字面量，内部双引号翻倍。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">输出字面量（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            output.PushBack('@');
            output.PushBack('"');
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '"') { output.PushBack('"'); }
                output.PushBack(text[i]);
            }
            output.PushBack('"');
            return output.Length();
        }
    };
}
#endif  // ASL_CODEDOM_VERBATIMSTRINGESCAPE_H
