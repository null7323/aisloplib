// ASL/Text/QuoteAwareSplit.h
// 引号感知首次分割
#ifndef ASL_TEXT_QUOTEAWARESPLIT_H
#define ASL_TEXT_QUOTEAWARESPLIT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>引号感知首次分割工具。</summary>
    class QuoteAwareSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuoteAwareSplit() = delete;
        /// <summary>在双引号之外查找首个分隔符并将文本拆成两段。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="delimiter">分隔字符。</param>
        /// <param name="left">输出左段（先清空）。</param>
        /// <param name="right">输出右段（先清空）。</param>
        /// <returns>找到分隔符返回 true，引号内或不存在时返回 false。</returns>
        [[nodiscard]] static bool Split(StringView text, char delimiter,
                                        String& left, String& right)
        {
            left.Clear();
            left.Reserve(text.Length());
            right.Clear();
            right.Reserve(text.Length());
            bool inQuotes = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '"') { inQuotes = !inQuotes; continue; }
                if (ch == delimiter && !inQuotes)
                {
                    for (SizeType k = 0; k < i; ++k) { left.PushBack(text[k]); }
                    for (SizeType k = i + 1; k < text.Length(); ++k) { right.PushBack(text[k]); }
                    return true;
                }
            }
            return false;
        }
    };
}
#endif  // ASL_TEXT_QUOTEAWARESPLIT_H
