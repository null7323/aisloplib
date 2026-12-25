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

        public:
        /// <summary>把浮点数转为 Q16.16 定点数（截断，损失小数精度）。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>定点表示。</returns>
        [[nodiscard]] static Int32 FixedFromDouble(double value) noexcept
        {
            return static_cast<Int32>(value * 65536.0);
        }

        /// <summary>把 Q16.16 定点数转为浮点数。</summary>
        /// <param name="value">定点表示。</param>
        /// <returns>浮点值。</returns>
        [[nodiscard]] static double FixedToDouble(Int32 value) noexcept
        {
            return static_cast<double>(value) / 65536.0;
        }

        /// <summary>Q16.16 定点乘法（64 位中间量，末端四舍五入）。</summary>
        /// <param name="left">左侧定点数。</param>
        /// <param name="right">右侧定点数。</param>
        /// <returns>乘积定点数。</returns>
        [[nodiscard]] static Int32 FixedMul(Int32 left, Int32 right) noexcept
        {
            return static_cast<Int32>((static_cast<Int64>(left) * static_cast<Int64>(right) + 32768) >> 16);
        }

        /// <summary>Q16.16 定点除法；除数为 0 返回 0。</summary>
        /// <param name="left">被除数。</param>
        /// <param name="right">除数。</param>
        /// <returns>商的定点数。</returns>
        [[nodiscard]] static Int32 FixedDiv(Int32 left, Int32 right) noexcept
        {
            return right == 0 ? 0 : static_cast<Int32>((static_cast<Int64>(left) << 16) / right);
        }

        /// <summary>Q16.16 定点平方根近似（整数牛顿迭代，损失低位精度）。</summary>
        /// <param name="value">非负定点数。</param>
        /// <returns>平方根定点数；负数返回 0。</returns>
        [[nodiscard]] static Int32 FixedSqrt(Int32 value) noexcept
        {
            if (value <= 0) { return 0; }
            Int64 x = static_cast<Int64>(value);
            Int64 guess = x < 65536 ? 65536 : x;
            for (int i = 0; i < 12; ++i)
            {
                guess = (guess + (static_cast<Int64>(value) << 16) / guess) >> 1;
            }
            return static_cast<Int32>(guess);
        }

    };
}
#endif  // ASL_NET_HOSTHEADERSCAN_H
