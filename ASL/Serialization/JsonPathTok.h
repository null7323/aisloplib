// ASL/Serialization/JsonPathTok.h
// JSONPath 简化路径分段工具
#ifndef ASL_SERIALIZATION_JSONPATHTOK_H
#define ASL_SERIALIZATION_JSONPATHTOK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>JSONPath 简化路径分段工具。</summary>
    class JsonPathTok final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonPathTok() = delete;
        /// <summary>拆分以 $ 开头的简化 JSONPath 为段。</summary>
        /// <param name="path">输入路径。</param>
        /// <param name="output">输出段数组。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>段数，非法或容量不足返回 0。</returns>
        static SizeType Split(StringView path, StringView* output, SizeType capacity)
        {
            if (path.IsEmpty() || path[0] != '$') { return 0; }
            SizeType count = 0, i = 1;
            while (i < path.Length())
            {
                if (path[i] == '.')
                {
                    ++i;
                    SizeType start = i;
                    while (i < path.Length() && path[i] != '.' && path[i] != '[') { ++i; }
                    if (i == start || count >= capacity) { return 0; }
                    output[count++] = path.SubView(start, i - start);
                }
                else if (path[i] == '[')
                {
                    ++i;
                    SizeType start = i;
                    while (i < path.Length() && path[i] != ']') { ++i; }
                    if (i >= path.Length() || i == start || count >= capacity) { return 0; }
                    output[count++] = path.SubView(start, i - start);
                    ++i;
                }
                else { return 0; }
            }
            return count;
        }
        /// <summary>把键名加单引号（简化首选点表示）。</summary>
        /// <param name="key">键名。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType QuoteKey(StringView key, String& output)
        {
            output.Clear();
            output.PushBack('[');
            output.PushBack('\'');
            for (SizeType i = 0; i < key.Length(); ++i)
            {
                if (key[i] == '\'' || key[i] == '\\') { output.PushBack('\\'); }
                output.PushBack(key[i]);
            }
            output.PushBack('\'');
            output.PushBack(']');
            return output.Length();
        }
        /// <summary>键是否只含字母数字下划线。</summary>
        /// <param name="key">键名。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsSimpleKey(StringView key) noexcept
        {
            if (key.IsEmpty()) { return false; }
            for (SizeType i = 0; i < key.Length(); ++i)
            {
                const char ch = key[i];
                if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_')) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_SERIALIZATION_JSONPATHTOK_H
