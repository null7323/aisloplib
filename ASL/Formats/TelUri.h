// ASL/Formats/TelUri.h
// tel: URI
#ifndef ASL_FORMATS_TELURI_H
#define ASL_FORMATS_TELURI_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>tel URI 摘要。</summary>
    struct TelUri
    {
        /// <summary>电话号码（保留 '+' 前缀）。</summary>
        String Number;
        /// <summary>参数名值对（如 ext=123）。</summary>
        Collections::List<String> Parameters;

        /// <summary>解析 tel URI。</summary>
        /// <param name="text">URI 文本。</param>
        /// <returns>解析结果。</returns>
        static TelUri Parse(StringView text)
        {
            TelUri uri;
            const StringView body = text.Trim();
            if (!body.StartsWith(StringView("tel:"))) { return uri; }
            SizeType index = 4;
            const SizeType begin = index;
            while (index < body.Length() && body.Data()[index] != ';') { ++index; }
            StringView number = body.SubString(begin, index - begin);
            // 去掉视觉分隔符 ( ) - . 与空格
            for (SizeType i = 0; i < number.Length(); ++i)
            {
                const char ch = number.Data()[i];
                if (ch == '(' || ch == ')' || ch == '-' || ch == '.' || ch == ' ') { continue; }
                uri.Number.PushBack(ch);
            }
            while (index < body.Length())
            {
                if (body.Data()[index] == ';') { ++index; }
                const SizeType paramBegin = index;
                while (index < body.Length() && body.Data()[index] != ';') { ++index; }
                if (index > paramBegin)
                {
                    uri.Parameters.PushBack(body.SubString(paramBegin, index - paramBegin).ToString());
                }
            }
            return uri;
        }
        /// <summary>取参数值。</summary>
        /// <param name="name">参数名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool GetParameter(StringView name, String& value) const
        {
            const SizeType ParametersCount = Parameters.Count();
            for (SizeType index = 0; index < ParametersCount; ++index)
            {
                const StringView parameter(Parameters[index]);
                const SizeType equals = parameter.IndexOf(StringView("="));
                const StringView key = equals == InvalidIndex ? parameter
                                                              : parameter.SubString(0, equals);
                if (key == name)
                {
                    value = equals == InvalidIndex ? String()
                                                   : parameter.SubString(equals + 1).ToString();
                    return true;
                }
            }
            return false;
        }
    };
}
#endif  // ASL_FORMATS_TELURI_H
