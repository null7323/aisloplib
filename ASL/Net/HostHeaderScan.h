// ASL/Net/HostHeaderScan.h
// Host 头拆分
#ifndef ASL_NET_HOSTHEADERSCAN_H
#define ASL_NET_HOSTHEADERSCAN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>Host 头 / authority 的主机与端口拆分。</summary>
    /// <remarks>
    /// 同时处理 IPv6 方括号形式（[::1]:8080）与普通主机名，
    /// 端口缺省时返回 0，由调用方决定默认值（http 80 / https 443）。
    /// </remarks>
    class HostHeaderScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HostHeaderScan() = delete;
        /// <summary>拆分主机与端口。</summary>
        /// <param name="value">Host 头文本。</param>
        /// <param name="host">输出主机（IPv6 不含方括号）。</param>
        /// <param name="port">输出端口；缺省为 0。</param>
        /// <returns>格式合法返回 true。</returns>
        static bool Split(StringView value, StringView& host, UInt16& port) noexcept
        {
            host = StringView();
            port = 0;
            const StringView trimmed = value.Trim();
            if (trimmed.Length() == 0) { return false; }
            if (trimmed.Data()[0] == '[')
            {
                SizeType close = 1;
                while (close < trimmed.Length() && trimmed.Data()[close] != ']') { ++close; }
                if (close >= trimmed.Length()) { return false; }
                host = trimmed.SubString(1, close - 1);
                if (close + 1 < trimmed.Length())
                {
                    if (trimmed.Data()[close + 1] != ':') { return false; }
                    return ParsePort(trimmed.SubString(close + 2), port);
                }
                return true;
            }
            SizeType colon = trimmed.Length();
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed.Data()[i] == ':')
                {
                    colon = i;
                    break;
                }
            }
            if (colon >= trimmed.Length())
            {
                host = trimmed;
                return true;
            }
            host = trimmed.SubString(0, colon);
            return ParsePort(trimmed.SubString(colon + 1), port);
        }
        /// <summary>判断主机名是否为回环地址文本。</summary>
        /// <param name="host">主机名。</param>
        /// <returns>是回环返回 true。</returns>
        [[nodiscard]] static bool IsLoopback(StringView host) noexcept
        {
            return host == StringView("localhost") || host == StringView("127.0.0.1")
                || host == StringView("::1");
        }
    private:
        /// <summary>解析端口文本。</summary>
        /// <param name="text">端口文本。</param>
        /// <param name="port">输出端口。</param>
        /// <returns>合法（1-65535）返回 true。</returns>
        static bool ParsePort(StringView text, UInt16& port) noexcept
        {
            port = 0;
            if (text.Length() == 0 || text.Length() > 5) { return false; }
            UInt32 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text.Data()[i];
                if (ch < '0' || ch > '9') { return false; }
                value = value * 10 + static_cast<UInt32>(ch - '0');
            }
            if (value == 0 || value > 65535) { return false; }
            port = static_cast<UInt16>(value);
            return true;
        }
    };
}
#endif  // ASL_NET_HOSTHEADERSCAN_H
