// ASL/Net/HttpBearer.h
// Bearer 认证头解析与生成（RFC 6750）
#ifndef ASL_NET_HTTPBEARER_H
#define ASL_NET_HTTPBEARER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>Bearer 令牌子工具。</summary>
    class HttpBearer final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpBearer() = delete;
        /// <summary>解析 Authorization 中的 Bearer 令牌子。</summary>
        /// <param name="header">头部值。</param>
        /// <param name="token">输出令牌。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView header, String& token)
        {
            token.Clear();
            token.Reserve(header.Length());
            const StringView t = Trim(header);
            if (t.Length() <= 6 || !EqualsIgnoreCase(t.SubString(0, 6), StringView("Bearer"))) { return false; }
            if (t[6] != ' ' && t[6] != '\t') { return false; }
            SizeType start = 7;
            while (start < t.Length() && (t[start] == ' ' || t[start] == '\t')) { ++start; }
            if (start >= t.Length()) { return false; }
            for (SizeType i = start; i < t.Length(); ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(t[i]);
                if (ch <= 0x20 || ch >= 0x7F) { return false; }
                token.PushBack(t[i]);
            }
            return true;
        }
        /// <summary>生成 Authorization 的 Bearer 头部值。</summary>
        /// <param name="token">令牌（非空、无空白与控制字符）。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>合法返回输出长度，否则 0。</returns>
        [[nodiscard]] static SizeType Format(StringView token, String& output)
        {
            output.Clear();
            output.Reserve(token.Length());
            if (token.IsEmpty()) { return 0; }
            const SizeType tokenLength = token.Length();
            for (SizeType i = 0; i < tokenLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(token[i]);
                if (ch <= 0x20 || ch >= 0x7F) { return 0; }
            }
            output.Append(StringView("Bearer "));
            for (SizeType i = 0; i < token.Length(); ++i) { output.PushBack(token[i]); }
            return output.Length();
        }
    private:
        /// <summary>去除首尾空白。</summary>
        /// <param name="text">文本。</param>
        /// <returns>裁剪视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType s = 0, e = text.Length();
            while (s < e && (text[s] == ' ' || text[s] == '\t')) { ++s; }
            while (e > s && (text[e - 1] == ' ' || text[e - 1] == '\t')) { --e; }
            return text.SubString(s, e - s);
        }
        /// <summary>ASCII 大小写不敏感比较。</summary>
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
#endif  // ASL_NET_HTTPBEARER_H
