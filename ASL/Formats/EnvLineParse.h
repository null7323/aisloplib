// ASL/Formats/EnvLineParse.h
// .env 键值行解析
#ifndef ASL_FORMATS_ENVLINEPARSE_H
#define ASL_FORMATS_ENVLINEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>.env 键值行解析工具。</summary>
    class EnvLineParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EnvLineParse() = delete;
        /// <summary>解析 .env 文件中的 KEY=VALUE 行，支持注释、空白与值引号剥离。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="key">输出键名（先清空）。</param>
        /// <param name="value">输出值（先清空）。</param>
        /// <returns>合法键值行返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView line, String& key, String& value)
        {
            key.Clear();
            key.Reserve(line.Length());
            value.Clear();
            value.Reserve(line.Length());
            SizeType b = 0, e = line.Length();
            while (b < e && (line[b] == ' ' || line[b] == '\t')) { ++b; }
            if (b >= e || line[b] == '#') { return false; }
            SizeType eq = InvalidIndex;
            for (SizeType i = b; i < e; ++i)
            {
                if (line[i] == '=') { eq = i; break; }
            }
            if (eq == InvalidIndex) { return false; }
            SizeType ke = eq;
            while (ke > b && (line[ke - 1] == ' ' || line[ke - 1] == '\t')) { --ke; }
            if (ke == b) { return false; }
            for (SizeType i = b; i < ke; ++i) { key.PushBack(line[i]); }
            SizeType vb = eq + 1;
            while (vb < e && (line[vb] == ' ' || line[vb] == '\t')) { ++vb; }
            SizeType ve = e;
            while (ve > vb && (line[ve - 1] == ' ' || line[ve - 1] == '\t')) { --ve; }
            if (ve - vb >= 2 && ((line[vb] == '"' && line[ve - 1] == '"') ||
                                 (line[vb] == '\'' && line[ve - 1] == '\'')))
            {
                ++vb;
                --ve;
            }
            for (SizeType i = vb; i < ve; ++i) { value.PushBack(line[i]); }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_ENVLINEPARSE_H
