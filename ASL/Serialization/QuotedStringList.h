// ASL/Serialization/QuotedStringList.h
// 带引号与反斜杠转义的字符串列表拼接/切分
#ifndef ASL_SERIALIZATION_QUOTEDSTRINGLIST_H
#define ASL_SERIALIZATION_QUOTEDSTRINGLIST_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>引号字符串列表编解码工具。</summary>
    class QuotedStringList final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuotedStringList() = delete;
        /// <summary>拼接为逗号分隔的带引号列表。</summary>
        /// <param name="items">字符串数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="delimiter">分隔符。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Join(const StringView* items, SizeType count, String& output,
                             char delimiter = ',')
        {
            output.Clear();
            output.Reserve(count);
            if (items == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0) { output.PushBack(delimiter); }
                output.PushBack('"');
                for (SizeType k = 0; k < items[i].Length(); ++k)
                {
                    const char ch = items[i][k];
                    if (ch == '"' || ch == '\\') { output.PushBack('\\'); }
                    output.PushBack(ch);
                }
                output.PushBack('"');
            }
            return output.Length();
        }
        /// <summary>解析带引号列表。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出列表（先清空；失败为空）。</param>
        /// <param name="delimiter">分隔符。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Split(StringView text, Collections::List<String>& output,
                                         char delimiter = ',')
        {
            output.Clear();
            output.Reserve(text.Length());
            if (text.IsEmpty()) { return true; }
            SizeType pos = 0;
            while (pos <= text.Length())
            {
                if (pos >= text.Length() || text[pos] != '"') { output.Clear(); return false; }
                ++pos;
                String item;
                bool closed = false;
                const SizeType textLength = text.Length();
                while (pos < textLength)
                {
                    const char ch = text[pos++];
                    if (ch == '\\')
                    {
                        if (pos >= text.Length()) { output.Clear(); return false; }
                        item.PushBack(text[pos++]);
                    }
                    else if (ch == '"')
                    {
                        closed = true;
                        break;
                    }
                    else { item.PushBack(ch); }
                }
                if (!closed) { output.Clear(); return false; }
                output.PushBack(item);
                if (pos >= text.Length()) { break; }
                if (text[pos] != delimiter) { output.Clear(); return false; }
                ++pos;
                if (pos >= text.Length()) { output.Clear(); return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_SERIALIZATION_QUOTEDSTRINGLIST_H
