// ASL/Net/StatusLineSplit.h
// 状态行拆分
#ifndef ASL_NET_STATUSLINESPLIT_H
#define ASL_NET_STATUSLINESPLIT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 状态行（"HTTP/1.1 200 OK"）拆分。</summary>
    /// <remarks>
    /// 固定三段结构，版本与状态码都做位置校验，原因短语允许为空；
    /// 输出全部是视图，不产生字符串分配。
    /// </remarks>
    struct HttpStatusLine
    {
        /// <summary>主版本号。</summary>
        Int32 MajorVersion = 0;
        /// <summary>次版本号。</summary>
        Int32 MinorVersion = 0;
        /// <summary>状态码。</summary>
        Int32 StatusCode = 0;
        /// <summary>原因短语视图。</summary>
        StringView Reason;
    };

    /// <summary>状态行解析器。</summary>
    class StatusLineSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StatusLineSplit() = delete;
        /// <summary>解析状态行。</summary>
        /// <param name="line">整行文本（不含 CRLF）。</param>
        /// <param name="value">输出拆分结果。</param>
        /// <returns>格式合法返回 true。</returns>
        static bool Parse(StringView line, HttpStatusLine& value) noexcept
        {
            value = HttpStatusLine();
            const StringView text = line.Trim();
            if (text.Length() < 12) { return false; }
            if (!(text.Data()[0] == 'H' && text.Data()[1] == 'T' && text.Data()[2] == 'T'
                  && text.Data()[3] == 'P' && text.Data()[4] == '/'))
            {
                return false;
            }
            if (text.Data()[5] < '0' || text.Data()[5] > '9') { return false; }
            if (text.Data()[6] != '.') { return false; }
            if (text.Data()[7] < '0' || text.Data()[7] > '9') { return false; }
            if (text.Data()[8] != ' ') { return false; }
            Int32 status = 0;
            for (SizeType i = 9; i < 12; ++i)
            {
                const char ch = text.Data()[i];
                if (ch < '0' || ch > '9') { return false; }
                status = status * 10 + (ch - '0');
            }
            if (text.Length() > 12 && text.Data()[12] != ' ') { return false; }
            value.MajorVersion = text.Data()[5] - '0';
            value.MinorVersion = text.Data()[7] - '0';
            value.StatusCode = status;
            value.Reason = text.Length() > 13 ? text.SubString(13) : StringView();
            return true;
        }
        /// <summary>状态码分类（1xx-5xx，其它返回 0）。</summary>
        /// <param name="statusCode">状态码。</param>
        /// <returns>分类号。</returns>
        [[nodiscard]] static Int32 StatusClass(Int32 statusCode) noexcept
        {
            if (statusCode < 100 || statusCode > 599) { return 0; }
            return statusCode / 100;
        }
    };
}
#endif  // ASL_NET_STATUSLINESPLIT_H
