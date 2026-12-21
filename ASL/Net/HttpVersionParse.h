// ASL/Net/HttpVersionParse.h
// HTTP 版本解析
#ifndef ASL_NET_HTTPVERSIONPARSE_H
#define ASL_NET_HTTPVERSIONPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 版本解析工具。</summary>
    class HttpVersionParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpVersionParse() = delete;
        /// <summary>解析形如 HTTP/1.1 的协议版本串。</summary>
        /// <param name="version">版本文本。</param>
        /// <param name="major">输出主版本号。</param>
        /// <param name="minor">输出次版本号。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView version, UInt8& major, UInt8& minor)
        {
            if (version.Length() < 8) { return false; }
            if (version[0] != 'H' || version[1] != 'T' || version[2] != 'T' ||
                version[3] != 'P' || version[4] != '/') { return false; }
            SizeType i = 5;
            UInt32 m = 0, n = 0;
            bool hasMajor = false;
            while (i < version.Length() && version[i] >= '0' && version[i] <= '9')
            {
                m = m * 10 + static_cast<UInt32>(version[i] - '0');
                hasMajor = true;
                ++i;
            }
            if (!hasMajor || i >= version.Length() || version[i] != '.') { return false; }
            ++i;
            bool hasMinor = false;
            while (i < version.Length() && version[i] >= '0' && version[i] <= '9')
            {
                n = n * 10 + static_cast<UInt32>(version[i] - '0');
                hasMinor = true;
                ++i;
            }
            if (!hasMinor || i != version.Length() || m > 255 || n > 255) { return false; }
            major = static_cast<UInt8>(m);
            minor = static_cast<UInt8>(n);
            return true;
        }
    };
}
#endif  // ASL_NET_HTTPVERSIONPARSE_H
