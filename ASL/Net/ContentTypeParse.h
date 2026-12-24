// ASL/Net/ContentTypeParse.h
// Content-Type 头解析
#ifndef ASL_NET_CONTENTTYPEPARSE_H
#define ASL_NET_CONTENTTYPEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>Content-Type 头解析工具。</summary>
    class ContentTypeParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ContentTypeParse() = delete;
        /// <summary>解析 Content-Type 头中的媒体类型与 charset 参数。</summary>
        /// <param name="value">头字段值。</param>
        /// <param name="mime">输出小写媒体类型（先清空）。</param>
        /// <param name="charset">输出 charset 值；不存在时清空。</param>
        /// <returns>存在非空媒体类型返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView value, String& mime, String& charset)
        {
            mime.Clear();
            mime.Reserve(value.Length());
            charset.Clear();
            charset.Reserve(value.Length());
            SizeType semi = value.Length();
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                if (value[i] == ';') { semi = i; break; }
            }
            SizeType b = 0, e = semi;
            while (b < e && (value[b] == ' ' || value[b] == '\t')) { ++b; }
            while (e > b && (value[e - 1] == ' ' || value[e - 1] == '\t')) { --e; }
            if (b == e) { return false; }
            for (SizeType i = b; i < e; ++i)
            {
                const char ch = value[i];
                mime.PushBack(ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch - 'A' + 'a') : ch);
            }
            for (SizeType i = semi + 1; i < value.Length(); )
            {
                SizeType keyStart = i;
                while (keyStart < value.Length() &&
                       (value[keyStart] == ' ' || value[keyStart] == '\t')) { ++keyStart; }
                SizeType keyEnd = keyStart;
                while (keyEnd < value.Length() && value[keyEnd] != '=' && value[keyEnd] != ';') { ++keyEnd; }
                while (keyEnd > keyStart && (value[keyEnd - 1] == ' ' || value[keyEnd - 1] == '\t')) { --keyEnd; }
                SizeType afterKey = keyEnd;
                while (afterKey < value.Length() &&
                       (value[afterKey] == ' ' || value[afterKey] == '\t')) { ++afterKey; }
                if (afterKey >= value.Length() || value[afterKey] != '=')
                {
                    i = afterKey < value.Length() ? afterKey + 1 : value.Length();
                    continue;
                }
                const SizeType valStartRaw = afterKey + 1;
                SizeType valEnd = valStartRaw;
                while (valEnd < value.Length() && value[valEnd] != ';') { ++valEnd; }
                SizeType valStart = valStartRaw;
                while (valStart < valEnd && (value[valStart] == ' ' || value[valStart] == '\t')) { ++valStart; }
                while (valEnd > valStart && (value[valEnd - 1] == ' ' || value[valEnd - 1] == '\t')) { --valEnd; }
                i = valEnd;
                if (keyEnd - keyStart == 7)
                {
                    bool match = true;
                    const char expected[7] = {'c','h','a','r','s','e','t'};
                    for (SizeType k = 0; k < 7; ++k)
                    {
                        const char ch = value[keyStart + k];
                        const char low = ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch - 'A' + 'a') : ch;
                        if (low != expected[k]) { match = false; break; }
                    }
                    if (match)
                    {
                        charset.Clear();
                        for (SizeType k = valStart; k < valEnd; ++k) { charset.PushBack(value[k]); }
                    }
                }
            }
            return true;
        }
    };
}
#endif  // ASL_NET_CONTENTTYPEPARSE_H
