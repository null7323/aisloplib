// ============================================================================
//  ASL/Net/HostPortFast.h
//  host:port 文本解析与格式化：支持 [IPv6]:port、裸主机与可选端口
// ============================================================================
#ifndef ASL_NET_HOSTPORTFAST_H
#define ASL_NET_HOSTPORTFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>主机与端口文本工具（不做 DNS 解析与地址合法性校验）。</summary>
    class HostPortFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HostPortFast() = delete;

        /// <summary>解析 host[:port] 或 [IPv6][:port]。</summary>
        /// <param name="text">输入文本；不允许空白字符。</param>
        /// <param name="host">输出主机（IPv6 不含方括号）；失败时为空。</param>
        /// <param name="port">输出端口；缺省为 0，失败为 0。</param>
        /// <param name="requirePort">是否要求必须显式给出端口。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, String& host, UInt16& port,
                                        bool requirePort = false)
        {
            host.Clear();
            port = 0;
            if (text.IsEmpty()) { return false; }
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const unsigned char ch = static_cast<unsigned char>(text[index]);
                if (ch <= 0x20 || ch >= 0x7F) { return false; }
            }
            SizeType hostStart = 0;
            SizeType hostEnd = 0;
            SizeType portStart = InvalidIndex;
            if (text[0] == '[')
            {
                SizeType close = 1;
                while (close < text.Length() && text[close] != ']') { ++close; }
                if (close >= text.Length() || close == 1) { return false; }
                hostStart = 1;
                hostEnd = close;
                if (close + 1 < text.Length())
                {
                    if (text[close + 1] != ':') { return false; }
                    portStart = close + 2;
                    if (portStart >= text.Length()) { return false; }
                }
                else if (requirePort)
                {
                    return false;
                }
            }
            else
            {
                SizeType colon = InvalidIndex;
                for (SizeType index = 0; index < text.Length(); ++index)
                {
                    if (text[index] != ':') { continue; }
                    if (colon != InvalidIndex) { return false; }
                    colon = index;
                }
                if (colon == InvalidIndex)
                {
                    if (requirePort) { return false; }
                    hostStart = 0;
                    hostEnd = text.Length();
                }
                else
                {
                    if (colon == 0 || colon + 1 >= text.Length()) { return false; }
                    hostStart = 0;
                    hostEnd = colon;
                    portStart = colon + 1;
                }
            }
            UInt16 parsedPort = 0;
            if (portStart != InvalidIndex)
            {
                if (!ParsePort(text, portStart, parsedPort)) { return false; }
            }
            for (SizeType index = hostStart; index < hostEnd; ++index)
            {
                host.PushBack(text[index]);
            }
            port = parsedPort;
            return true;
        }

        /// <summary>格式化主机与端口为文本。</summary>
        /// <param name="host">主机名或 IPv6 地址。</param>
        /// <param name="port">端口（0..65535）。</param>
        /// <param name="includePort">是否写出端口；为 false 时仅输出主机。</param>
        /// <returns>格式化文本；空主机返回空串。</returns>
        [[nodiscard]] static String Format(StringView host, UInt16 port,
                                           bool includePort = true)
        {
            if (host.IsEmpty()) { return String(); }
            bool needsBrackets = false;
            SizeType colonCount = 0;
            for (SizeType index = 0; index < host.Length(); ++index)
            {
                if (host[index] == ':') { ++colonCount; }
            }
            needsBrackets = colonCount != 0;
            String output;
            output.Reserve(host.Length() + 8);
            if (needsBrackets) { output.PushBack('['); }
            for (SizeType index = 0; index < host.Length(); ++index)
            {
                output.PushBack(host[index]);
            }
            if (needsBrackets) { output.PushBack(']'); }
            if (!includePort) { return output; }
            output.PushBack(':');
            AppendPort(port, output);
            return output;
        }

        /// <summary>把端口追加到输出末尾（十进制）。</summary>
        /// <param name="port">端口值。</param>
        /// <param name="output">目标字符串。</param>
        static void AppendPort(UInt16 port, String& output)
        {
            char buffer[8];
            SizeType count = 0;
            UInt32 value = port;
            do
            {
                buffer[count++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            } while (value != 0);
            while (count > 0)
            {
                output.PushBack(buffer[--count]);
            }
        }

    private:
        /// <summary>解析十进制端口片段。</summary>
        /// <param name="text">完整文本。</param>
        /// <param name="start">数字起始下标。</param>
        /// <param name="port">输出端口。</param>
        /// <returns>纯数字且不超过 65535 返回 true。</returns>
        [[nodiscard]] static bool ParsePort(StringView text, SizeType start,
                                            UInt16& port) noexcept
        {
            UInt32 value = 0;
            if (start >= text.Length()) { return false; }
            for (SizeType index = start; index < text.Length(); ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { return false; }
                value = value * 10u + static_cast<UInt32>(ch - '0');
                if (value > 65535u) { return false; }
            }
            port = static_cast<UInt16>(value);
            return true;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_HOSTPORTFAST_H
