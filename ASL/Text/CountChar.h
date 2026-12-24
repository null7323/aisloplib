// ASL/Text/CountChar.h
// 指定字符出现次数统计
#ifndef ASL_TEXT_COUNTCHAR_H
#define ASL_TEXT_COUNTCHAR_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>指定字符出现次数统计工具。</summary>
    class CountChar final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CountChar() = delete;
        /// <summary>统计文本中目标字节出现的次数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType Count(StringView text, char target)
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == target) { ++total; }
            }
            return total;
        }
    };
}
#endif  // ASL_TEXT_COUNTCHAR_H
