// ASL/Formats/IniSectionParse.h
// INI 节头解析
#ifndef ASL_FORMATS_INISECTIONPARSE_H
#define ASL_FORMATS_INISECTIONPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>INI 节头解析工具。</summary>
    class IniSectionParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IniSectionParse() = delete;
        /// <summary>解析单行 INI 节头 [section]，忽略首尾空白。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="section">输出节名（先清空）。</param>
        /// <returns>合法节头返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView line, String& section)
        {
            section.Clear();
            section.Reserve(line.Length());
            SizeType b = 0, e = line.Length();
            while (b < e && (line[b] == ' ' || line[b] == '\t')) { ++b; }
            while (e > b && (line[e - 1] == ' ' || line[e - 1] == '\t')) { --e; }
            if (e - b < 2 || line[b] != '[' || line[e - 1] != ']') { return false; }
            ++b; --e;
            while (b < e && (line[b] == ' ' || line[b] == '\t')) { ++b; }
            while (e > b && (line[e - 1] == ' ' || line[e - 1] == '\t')) { --e; }
            if (b == e) { return false; }
            for (SizeType i = b; i < e; ++i) { section.PushBack(line[i]); }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_INISECTIONPARSE_H
