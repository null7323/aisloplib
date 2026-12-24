// ASL/Net/HostPortSplit.h
// 主机端口拆分
#ifndef ASL_NET_HOSTPORTSPLIT_H
#define ASL_NET_HOSTPORTSPLIT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>主机端口拆分工具。</summary>
    class HostPortSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HostPortSplit() = delete;
        /// <summary>拆分主机与端口，支持方括号 IPv6 形式。</summary>
        /// <param name="hostPort">主机端口文本。</param>
        /// <param name="host">输出主机（先清空）。</param>
        /// <param name="port">输出端口，未指定时为 0。</param>
        /// <returns>成功解析端口返回 true。</returns>
        [[nodiscard]] static bool Split(StringView hostPort, String& host, UInt16& port)
        {
            host.Clear();
            host.Reserve(hostPort.Length());
            port = 0;
            SizeType colon = InvalidIndex;
            SizeType start = 0;
            if (!hostPort.IsEmpty() && hostPort[0] == '[')
            {
                SizeType close = InvalidIndex;
                for (SizeType i = 1; i < hostPort.Length(); ++i)
                {
                    if (hostPort[i] == ']') { close = i; break; }
                }
                if (close == InvalidIndex) { return false; }
                for (SizeType i = 1; i < close; ++i) { host.PushBack(hostPort[i]); }
                if (close + 1 >= hostPort.Length() || hostPort[close + 1] != ':') { return false; }
                start = close + 2;
                if (start >= hostPort.Length()) { return false; }
            }
            else
            {
                const SizeType hostPortLength = hostPort.Length();
                for (SizeType i = 0; i < hostPortLength; ++i)
                {
                    if (hostPort[i] == ':') { colon = i; break; }
                }
                if (colon == InvalidIndex)
                {
                    for (SizeType i = 0; i < hostPort.Length(); ++i) { host.PushBack(hostPort[i]); }
                    return false;
                }
                for (SizeType i = 0; i < colon; ++i) { host.PushBack(hostPort[i]); }
                start = colon + 1;
            }
            if (start >= hostPort.Length()) { return false; }
            UInt32 value = 0;
            for (SizeType i = start; i < hostPort.Length(); ++i)
            {
                if (hostPort[i] < '0' || hostPort[i] > '9') { return false; }
                value = value * 10 + static_cast<UInt32>(hostPort[i] - '0');
                if (value > 65535) { return false; }
            }
            port = static_cast<UInt16>(value);
            return true;
        }
    };
}
#endif  // ASL_NET_HOSTPORTSPLIT_H
