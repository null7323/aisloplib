// ASL/Net/HttpRequestLine.h
// HTTP 请求行解析
#ifndef ASL_NET_HTTPREQUESTLINE_H
#define ASL_NET_HTTPREQUESTLINE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 请求行解析工具。</summary>
    class HttpRequestLine final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpRequestLine() = delete;
        /// <summary>按空格拆分 HTTP 请求行为方法、目标与版本三段。</summary>
        /// <param name="line">请求行文本。</param>
        /// <param name="method">输出请求方法。</param>
        /// <param name="target">输出请求目标。</param>
        /// <param name="version">输出协议版本。</param>
        /// <returns>恰好三段且均非空返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView line, String& method, String& target, String& version)
        {
            method.Clear(); target.Clear(); version.Clear();
            SizeType spaces[2] = {InvalidIndex, InvalidIndex}, count = 0;
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                if (line[i] == ' ')
                {
                    if (count == 2) { return false; }
                    spaces[count++] = i;
                }
            }
            if (count != 2) { return false; }
            for (SizeType k = 0; k < spaces[0]; ++k) { method.PushBack(line[k]); }
            for (SizeType k = spaces[0] + 1; k < spaces[1]; ++k) { target.PushBack(line[k]); }
            for (SizeType k = spaces[1] + 1; k < line.Length(); ++k) { version.PushBack(line[k]); }
            return !method.IsEmpty() && !target.IsEmpty() && !version.IsEmpty();
        }
    };
}
#endif  // ASL_NET_HTTPREQUESTLINE_H
