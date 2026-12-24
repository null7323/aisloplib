// ASL/Formats/MesonBuildFile.h
// meson.build 调用提取
#ifndef ASL_FORMATS_MESONBUILDFILE_H
#define ASL_FORMATS_MESONBUILDFILE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>meson.build 函数调用。</summary>
    struct MesonCall
    {
        /// <summary>函数名。</summary>
        String Function;
        /// <summary>第一个字符串参数（若为字符串字面量）。</summary>
        String FirstArgument;
        /// <summary>参数原文。</summary>
        String Arguments;
    };

    /// <summary>meson.build 调用提取器。</summary>
    class MesonBuildFile final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MesonBuildFile() = delete;
        /// <summary>提取主要调用（project/executable/library/dependency 等）。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="calls">输出调用（先清空）。</param>
        /// <returns>调用个数。</returns>
        static SizeType Parse(StringView text, Collections::List<MesonCall>& calls)
        {
            calls.Clear();
            calls.Reserve(text.Length());
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text.Data()[index];
                if (ch == '#')
                {
                    while (index < text.Length() && text.Data()[index] != '\n') { ++index; }
                    continue;
                }
                if (!((ch >= 'a' && ch <= 'z') || ch == '_'))
                {
                    ++index;
                    continue;
                }
                const SizeType nameBegin = index;
                while (index < text.Length() && (IsNameChar(text.Data()[index]))) { ++index; }
                const StringView name = text.SubString(nameBegin, index - nameBegin);
                SizeType cursor = index;
                while (cursor < text.Length() && (text.Data()[cursor] == ' ' || text.Data()[cursor] == '\t'))
                {
                    ++cursor;
                }
                if (cursor >= text.Length() || text.Data()[cursor] != '(') { continue; }
                SizeType depth = 0;
                bool inString = false;
                const SizeType bodyBegin = cursor + 1;
                SizeType bodyEnd = bodyBegin;
                while (cursor < text.Length())
                {
                    const char current = text.Data()[cursor];
                    if (current == '\'' || current == '"') { inString = !inString; }
                    else if (!inString && current == '(') { ++depth; }
                    else if (!inString && current == ')')
                    {
                        --depth;
                        if (depth == 0) { break; }
                    }
                    ++cursor;
                }
                if (cursor < text.Length()) { bodyEnd = cursor; }
                MesonCall call;
                call.Function = name.ToString();
                call.Arguments = text.SubString(bodyBegin, bodyEnd - bodyBegin).Trim().ToString();
                call.FirstArgument = FirstString(call.Arguments);
                calls.PushBack(std::move(call));
                index = cursor < text.Length() ? cursor + 1 : text.Length();
            }
            return calls.Count();
        }
        /// <summary>按函数名查找第一个调用。</summary>
        /// <param name="calls">调用列表。</param>
        /// <param name="function">函数名。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const MesonCall* Find(const Collections::List<MesonCall>& calls,
                                                   StringView function)
        {
            for (SizeType index = 0; index < calls.Count(); ++index)
            {
                if (calls[index].Function == String(function)) { return &calls[index]; }
            }
            return nullptr;
        }
    private:
        /// <summary>函数名字符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsNameChar(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_';
        }
        /// <summary>取第一个引号字符串。</summary>
        /// <param name="text">参数原文。</param>
        /// <returns>字符串内容；不存在返回空串。</returns>
        static String FirstString(const String& text)
        {
            const StringView view(text);
            SizeType start = InvalidIndex;
            char quote = 0;
            for (SizeType i = 0; i < view.Length(); ++i)
            {
                if (view.Data()[i] == '\'' || view.Data()[i] == '"')
                {
                    start = i;
                    quote = view.Data()[i];
                    break;
                }
            }
            if (start == InvalidIndex) { return String(); }
            for (SizeType i = start + 1; i < view.Length(); ++i)
            {
                if (view.Data()[i] == quote)
                {
                    return view.SubString(start + 1, i - start - 1).ToString();
                }
            }
            return String();
        }
    };
}
#endif  // ASL_FORMATS_MESONBUILDFILE_H
