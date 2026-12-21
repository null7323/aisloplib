// ASL/Net/UrlPortNormalize.h
// URL 默认端口归一化
#ifndef ASL_NET_URLPORTNORMALIZE_H
#define ASL_NET_URLPORTNORMALIZE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>URL 默认端口归一化工具。</summary>
    class UrlPortNormalize final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlPortNormalize() = delete;
        /// <summary>按协议补全或保留端口号；未知协议保留原端口。</summary>
        /// <param name="scheme">协议名（大小写不敏感）。</param>
        /// <param name="port">输入端口，0 表示未指定。</param>
        /// <returns>归一化后的端口，无法确定时返回 0。</returns>
        [[nodiscard]] static UInt16 Normalize(StringView scheme, UInt16 port)
        {
            char lower[16] = {};
            const SizeType n = scheme.Length() < 16 ? scheme.Length() : 16;
            for (SizeType i = 0; i < n; ++i)
            {
                const char ch = scheme[i];
                lower[i] = ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch - 'A' + 'a') : ch;
            }
            if (n == 4 && lower[0] == 'h' && lower[1] == 't' && lower[2] == 't' && lower[3] == 'p')
            { return port == 0 ? 80 : port; }
            if (n == 5 && lower[0] == 'h' && lower[1] == 't' && lower[2] == 't' && lower[3] == 'p' && lower[4] == 's')
            { return port == 0 ? 443 : port; }
            if (n == 2 && lower[0] == 'w' && lower[1] == 's')
            { return port == 0 ? 80 : port; }
            if (n == 3 && lower[0] == 'w' && lower[1] == 's' && lower[2] == 's')
            { return port == 0 ? 443 : port; }
            if (n == 3 && lower[0] == 'f' && lower[1] == 't' && lower[2] == 'p')
            { return port == 0 ? 21 : port; }
            return port;
        }
    };
}
#endif  // ASL_NET_URLPORTNORMALIZE_H
