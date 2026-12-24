// ASL/Serialization/JsonTokenKernels.h
// JSON 词法快速跳过与计数内核
#ifndef ASL_SERIALIZATION_JSONTOKENKERNELS_H
#define ASL_SERIALIZATION_JSONTOKENKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>JSON 词法快速跳过与计数内核内核。</summary>
    class JsonTokenKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonTokenKernels() = delete;
        /// <summary>跳过一个带引号 JSON 字符串。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="pos">输入输出位置。</param>
        /// <returns>格式合法返回 true。</returns>
        static bool SkipString(StringView text, SizeType& pos) noexcept
        {
            if (pos >= text.Length() || text[pos] != '"') { return false; }
            ++pos;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                const char ch = text[pos++];
                if (ch == '\\')
                {
                    if (pos >= text.Length()) { return false; }
                    ++pos;
                }
                else if (ch == '"') { return true; }
            }
            return false;
        }
        /// <summary>跳过一个完整 JSON 值（含嵌套数组/对象）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="pos">输入输出位置。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        /// <returns>成功返回 true。</returns>
        static bool SkipValue(StringView text, SizeType& pos, SizeType maxDepth = 64) noexcept
        {
            if (pos >= text.Length() || maxDepth == 0) { return false; }
            const char ch = text[pos];
            if (ch == '"') { return SkipString(text, pos); }
            if (ch == '[' || ch == '{')
            {
                const char closing = (ch == '[') ? ']' : '}';
                ++pos;
                SizeType depth = 1;
                while (pos < text.Length() && depth > 0)
                {
                    const char c = text[pos];
                    if (c == '"')
                    {
                        if (!SkipString(text, pos)) { return false; }
                        continue;
                    }
                    if (c == ch) { ++depth; }
                    else if (c == closing) { --depth; }
                    ++pos;
                }
                return depth == 0;
            }
            SizeType start = pos;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                const char c = text[pos];
                if (c == ',' || c == '}' || c == ']' || c == ' ' || c == '\n' || c == '\r' || c == '\t') { break; }
                ++pos;
            }
            return pos > start;
        }
        /// <summary>统计顶层 JSON 值数量（数组元素或对象成员值）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>值数量，语法错误返回 0。</returns>
        [[nodiscard]] static SizeType CountTopValues(StringView text) noexcept
        {
            SizeType pos = 0;
            while (pos < text.Length() && (text[pos] == ' ' || text[pos] == '\n' || text[pos] == '\r' || text[pos] == '\t')) { ++pos; }
            if (pos >= text.Length()) { return 0; }
            if (text[pos] != '[' && text[pos] != '{') { return SkipValue(text, pos) ? 1 : 0; }
            const char closing = (text[pos] == '[') ? ']' : '}';
            const bool isObject = (text[pos] == '{');
            ++pos;
            SizeType count = 0;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                while (pos < text.Length() && (text[pos] == ' ' || text[pos] == '\n' || text[pos] == '\r' || text[pos] == '\t')) { ++pos; }
                if (pos >= text.Length()) { return 0; }
                if (text[pos] == closing) { return count; }
                if (isObject)
                {
                    if (!SkipString(text, pos)) { return 0; }
                    while (pos < text.Length() && (text[pos] == ' ' || text[pos] == '\t')) { ++pos; }
                    if (pos >= text.Length() || text[pos] != ':') { return 0; }
                    ++pos;
                    while (pos < text.Length() && (text[pos] == ' ' || text[pos] == '\n' || text[pos] == '\r' || text[pos] == '\t')) { ++pos; }
                }
                if (!SkipValue(text, pos)) { return 0; }
                ++count;
                while (pos < text.Length() && (text[pos] == ' ' || text[pos] == '\n' || text[pos] == '\r' || text[pos] == '\t')) { ++pos; }
                if (pos < text.Length() && text[pos] == ',') { ++pos; }
                else if (pos < text.Length() && text[pos] == closing) { return count; }
                else { return 0; }
            }
            return 0;
        }
    };
}
#endif  // ASL_SERIALIZATION_JSONTOKENKERNELS_H
