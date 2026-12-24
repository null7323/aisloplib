// ASL/Net/CookieParse.h
// Cookie 首对解析
#ifndef ASL_NET_COOKIEPARSE_H
#define ASL_NET_COOKIEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>Cookie 首对解析工具。</summary>
    class CookieParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CookieParse() = delete;
        /// <summary>解析 Cookie 请求头中的首个 name=value 对，忽略首尾空白。</summary>
        /// <param name="header">Cookie 头文本。</param>
        /// <param name="name">输出名称。</param>
        /// <param name="value">输出值。</param>
        /// <returns>存在合法键值对返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView header, String& name, String& value)
        {
            name.Clear(); value.Clear();
            SizeType eq = InvalidIndex;
            const SizeType headerLength = header.Length();
            for (SizeType i = 0; i < headerLength; ++i)
            {
                if (header[i] == ';') { break; }
                if (header[i] == '=' && eq == InvalidIndex) { eq = i; }
            }
            if (eq == InvalidIndex || eq == 0) { return false; }
            SizeType b = 0, e = eq;
            while (b < e && (header[b] == ' ' || header[b] == '\t')) { ++b; }
            while (e > b && (header[e - 1] == ' ' || header[e - 1] == '\t')) { --e; }
            if (b == e) { return false; }
            for (SizeType i = b; i < e; ++i) { name.PushBack(header[i]); }
            SizeType vb = eq + 1, ve = header.Length();
            for (SizeType i = eq + 1; i < header.Length(); ++i)
            {
                if (header[i] == ';') { ve = i; break; }
            }
            while (vb < ve && (header[vb] == ' ' || header[vb] == '\t')) { ++vb; }
            while (ve > vb && (header[ve - 1] == ' ' || header[ve - 1] == '\t')) { --ve; }
            for (SizeType i = vb; i < ve; ++i) { value.PushBack(header[i]); }
            return true;
        }
    };
}
#endif  // ASL_NET_COOKIEPARSE_H
