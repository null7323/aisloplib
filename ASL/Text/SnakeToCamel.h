// ASL/Text/SnakeToCamel.h
// 下划线命名转驼峰命名
#ifndef ASL_TEXT_SNAKETOCAMEL_H
#define ASL_TEXT_SNAKETOCAMEL_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>下划线命名转驼峰命名工具。</summary>
    class SnakeToCamel final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SnakeToCamel() = delete;
        /// <summary>将下划线分词标识符转换为小驼峰或大驼峰命名。</summary>
        /// <param name="text">输入标识符。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="upperFirst">为 true 时首字母大写。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, String& output, bool upperFirst = false)
        {
            output.Clear();
            output.Reserve(text.Length());
            bool nextUpper = upperFirst;
            bool emitted = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '_')
                {
                    if (emitted) { nextUpper = true; }
                    continue;
                }
                const bool capitalize = (nextUpper && emitted) || (upperFirst && !emitted);
                output.PushBack(capitalize && ch >= 'a' && ch <= 'z'
                                ? static_cast<char>(ch - 'a' + 'A') : ch);
                emitted = true;
                nextUpper = false;
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_SNAKETOCAMEL_H
