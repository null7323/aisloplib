// ASL/Net/HttpForwardedFor.h
// X-Forwarded-For 首客户端提取（裁剪端口与空白）
#ifndef ASL_NET_HTTPFORWARDEDFOR_H
#define ASL_NET_HTTPFORWARDEDFOR_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>X-Forwarded-For 解析工具。</summary>
    class HttpForwardedFor final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpForwardedFor() = delete;
        /// <summary>提取链中最左侧客户端地址（不含端口）。</summary>
        /// <param name="header">X-Forwarded-For 值。</param>
        /// <param name="address">输出地址。</param>
        /// <returns>存在有效条目返回 true。</returns>
        [[nodiscard]] static bool FirstClient(StringView header, String& address)
        {
            address.Clear();
            address.Reserve(header.Length());
            SizeType end = 0;
            while (end < header.Length() && header[end] != ',') { ++end; }
            StringView item = header.SubString(0, end);
            SizeType s = 0, e = item.Length();
            while (s < e && (item[s] == ' ' || item[s] == '\t')) { ++s; }
            while (e > s && (item[e - 1] == ' ' || item[e - 1] == '\t')) { --e; }
            item = item.SubString(s, e - s);
            if (item.IsEmpty()) { return false; }
            if (item[0] == '[')
            {
                SizeType close = 1;
                while (close < item.Length() && item[close] != ']') { ++close; }
                if (close >= item.Length()) { return false; }
                item = item.SubString(1, close - 1);
            }
            else
            {
                SizeType colons = 0;
                SizeType last = InvalidIndex;
                for (SizeType i = 0; i < item.Length(); ++i)
                {
                    if (item[i] == ':') { ++colons; last = i; }
                }
                if (colons == 1) { item = item.SubString(0, last); }
            }
            if (item.IsEmpty()) { return false; }
            for (SizeType i = 0; i < item.Length(); ++i)
            {
                const char ch = item[i];
                if (ch <= ' ' || ch >= 0x7F) { return false; }
                address.PushBack(ch);
            }
            return true;
        }
    };
}
#endif  // ASL_NET_HTTPFORWARDEDFOR_H
