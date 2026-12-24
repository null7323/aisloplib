// ASL/Net/ContentDisposition.h
// Content-Disposition 头解析
#ifndef ASL_NET_CONTENTDISPOSITION_H
#define ASL_NET_CONTENTDISPOSITION_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>Content-Disposition 头解析工具。</summary>
    class ContentDisposition final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ContentDisposition() = delete;
        /// <summary>提取处置类型（第一个分号前的词）。</summary>
        /// <param name="header">头字段值。</param>
        /// <returns>类型视图。</returns>
        [[nodiscard]] static StringView Type(StringView header) noexcept
        {
            SizeType end = 0;
            while (end < header.Length() && header[end] != ';') { ++end; }
            return Trim(header.SubView(0, end));
        }
        /// <summary>判断处置类型是否为 attachment。</summary>
        /// <param name="header">头字段值。</param>
        /// <returns>是 attachment 返回 true。</returns>
        [[nodiscard]] static bool IsAttachment(StringView header) noexcept
        {
            const StringView type = Type(header);
            const StringView target("attachment");
            if (type.Length() != target.Length()) { return false; }
            for (SizeType i = 0; i < type.Length(); ++i)
            {
                char a = type[i], b = target[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
        /// <summary>按参数名提取参数值（支持引号与反斜杠转义）。</summary>
        /// <param name="header">头字段值。</param>
        /// <param name="key">参数名（忽略大小写）。</param>
        /// <param name="value">输出参数值（先清空）。</param>
        /// <param name="quoted">输出是否带引号。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Parameter(StringView header, StringView key,
                                              String& value, bool& quoted)
        {
            value.Clear();
            value.Reserve(header.Length());
            quoted = false;
            SizeType index = 0;
            while (index < header.Length() && header[index] != ';') { ++index; }
            const SizeType headerLength = header.Length();
            while (index < headerLength)
            {
                ++index;
                while (index < header.Length() && (header[index] == ' ' || header[index] == '\t')) { ++index; }
                const SizeType nameStart = index;
                while (index < header.Length() && header[index] != '=' &&
                       header[index] != ';' && header[index] != ' ' && header[index] != '\t') { ++index; }
                const StringView name = header.SubView(nameStart, index - nameStart);
                while (index < header.Length() && (header[index] == ' ' || header[index] == '\t')) { ++index; }
                if (index >= header.Length() || header[index] != '=') { continue; }
                ++index;
                while (index < header.Length() && (header[index] == ' ' || header[index] == '\t')) { ++index; }
                String parsed;
                bool isQuoted = false;
                if (index < header.Length() && header[index] == '"')
                {
                    isQuoted = true;
                    ++index;
                    while (index < header.Length() && header[index] != '"')
                    {
                        if (header[index] == '\\' && index + 1 < header.Length()) { ++index; }
                        parsed.PushBack(header[index++]);
                    }
                    if (index < header.Length()) { ++index; }
                }
                else
                {
                    while (index < header.Length() && header[index] != ';') { parsed.PushBack(header[index++]); }
                }
                if (EqualsIgnoreCase(name, key))
                {
                    value = parsed;
                    quoted = isQuoted;
                    return true;
                }
                while (index < header.Length() && header[index] != ';') { ++index; }
            }
            return false;
        }
        /// <summary>提取文件名参数（优先 filename，其次 filename*）。</summary>
        /// <param name="header">头字段值。</param>
        /// <param name="filename">输出文件名（先清空）。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool FileName(StringView header, String& filename)
        {
            bool quoted = false;
            if (Parameter(header, StringView("filename"), filename, quoted)) { return true; }
            return Parameter(header, StringView("filename*"), filename, quoted);
        }
    private:
        /// <summary>去除首尾空白。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪结果。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType begin = 0, end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubView(begin, end - begin);
        }
        /// <summary>忽略 ASCII 大小写比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i], b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_NET_CONTENTDISPOSITION_H
