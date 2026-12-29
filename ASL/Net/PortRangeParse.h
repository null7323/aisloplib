// ASL/Net/PortRangeParse.h
// 端口与端口范围解析工具
#ifndef ASL_NET_PORTRANGEPARSE_H
#define ASL_NET_PORTRANGEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>端口与端口范围解析工具。</summary>
    class PortRangeParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        PortRangeParse() = delete;

        /// <summary>解析单个十进制端口号。</summary>
        /// <param name="text">端口文本。</param>
        /// <param name="port">输出端口号。</param>
        /// <returns>合法（0-65535）返回 true。</returns>
        [[nodiscard]] static bool ParsePort(StringView text, UInt16& port) noexcept
        {
            if (text.IsEmpty() || text.Length() > 5) { return false; }
            UInt32 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                value = value * 10 + static_cast<UInt32>(text[i] - '0');
            }
            if (value > 65535u) { return false; }
            port = static_cast<UInt16>(value);
            return true;
        }

        /// <summary>解析单端口或闭区间端口范围。</summary>
        /// <param name="text">形如 80 或 8000-8080 的文本。</param>
        /// <param name="low">输出下界。</param>
        /// <param name="high">输出上界。</param>
        /// <returns>解析且下界不超过上界返回 true。</returns>
        [[nodiscard]] static bool ParseRange(StringView text, UInt16& low, UInt16& high) noexcept
        {
            const SizeType dash = text.IndexOf('-');
            if (dash == InvalidIndex)
            {
                if (!ParsePort(text, low)) { return false; }
                high = low;
                return true;
            }
            if (!ParsePort(text.SubView(0, dash), low) || !ParsePort(text.SubView(dash + 1), high)) { return false; }
            return low <= high;
        }

        /// <summary>判断端口是否落在闭区间内。</summary>
        /// <param name="port">待判定端口。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>落在区间内返回 true。</returns>
        [[nodiscard]] static bool InRange(UInt16 port, UInt16 low, UInt16 high) noexcept
        {
            return low <= high && port >= low && port <= high;
        }

        /// <summary>判断两个端口范围是否重叠。</summary>
        /// <param name="aLow">范围 A 下界。</param>
        /// <param name="aHigh">范围 A 上界。</param>
        /// <param name="bLow">范围 B 下界。</param>
        /// <param name="bHigh">范围 B 上界。</param>
        /// <returns>存在公共端口返回 true。</returns>
        [[nodiscard]] static bool Overlaps(UInt16 aLow, UInt16 aHigh, UInt16 bLow, UInt16 bHigh) noexcept
        {
            return aLow <= aHigh && bLow <= bHigh && aLow <= bHigh && bLow <= aHigh;
        }

        /// <summary>判断是否为 0-1023 范围内的知名端口。</summary>
        /// <param name="port">端口号。</param>
        /// <returns>知名端口返回 true。</returns>
        [[nodiscard]] static bool IsWellKnown(UInt16 port) noexcept
        {
            return port < 1024u;
        }

    };
}
#endif  // ASL_NET_PORTRANGEPARSE_H
