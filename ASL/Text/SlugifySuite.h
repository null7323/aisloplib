// ASL/Text/SlugifySuite.h
// URL 短横线标识与反转工具
#ifndef ASL_TEXT_SLUGIFYSUITE_H
#define ASL_TEXT_SLUGIFYSUITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>URL 短横线标识与反转工具。</summary>
    class SlugifySuite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SlugifySuite() = delete;
        /// <summary>生成小写字母数字短横线 slug。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Slugify(StringView text, String& output)
        {
            output.Clear();
            bool pendingDash = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char ch = text[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))
                {
                    if (pendingDash && !output.IsEmpty()) { output.PushBack('-'); }
                    pendingDash = false;
                    output.PushBack(ch);
                }
                else if (!output.IsEmpty()) { pendingDash = true; }
            }
            return output.Length();
        }
        /// <summary>判断是否为合法 slug。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsSlug(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-')) { return false; }
            }
            return text[0] != '-' && text[text.Length() - 1] != '-';
        }
        /// <summary>把 slug 转为首字母大写标题。</summary>
        /// <param name="slug">输入 slug。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType TitleFromSlug(StringView slug, String& output)
        {
            output.Clear();
            bool startWord = true;
            for (SizeType i = 0; i < slug.Length(); ++i)
            {
                char ch = slug[i];
                if (ch == '-') { output.PushBack(' '); startWord = true; continue; }
                if (startWord && ch >= 'a' && ch <= 'z') { ch = static_cast<char>(ch - 'a' + 'A'); }
                output.PushBack(ch);
                startWord = false;
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_SLUGIFYSUITE_H
