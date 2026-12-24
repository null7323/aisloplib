// ASL/Net/Ipv6BracketStrip.h
// IPv6 方括号剥离
#ifndef ASL_NET_IPV6BRACKETSTRIP_H
#define ASL_NET_IPV6BRACKETSTRIP_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>IPv6 方括号剥离工具。</summary>
    class Ipv6BracketStrip final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ipv6BracketStrip() = delete;
        /// <summary>剥离 IPv6 字面量两侧的方括号，非方括号形式原样复制。</summary>
        /// <param name="host">主机文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输入为合法方括号形式返回 true。</returns>
        [[nodiscard]] static bool Extract(StringView host, String& output)
        {
            output.Clear();
            output.Reserve(host.Length());
            if (host.Length() >= 2 && host[0] == '[' && host[host.Length() - 1] == ']')
            {
                for (SizeType i = 1; i + 1 < host.Length(); ++i) { output.PushBack(host[i]); }
                return true;
            }
            const SizeType hostLength = host.Length();
            for (SizeType i = 0; i < hostLength; ++i) { output.PushBack(host[i]); }
            return false;
        }
    };
}
#endif  // ASL_NET_IPV6BRACKETSTRIP_H
