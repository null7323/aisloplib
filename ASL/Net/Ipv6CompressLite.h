// ASL/Net/Ipv6CompressLite.h
// IPv6 字符串压缩与解析轻量工具
#ifndef ASL_NET_IPV6COMPRESSLITE_H
#define ASL_NET_IPV6COMPRESSLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>IPv6 字符串压缩与解析轻量工具内核。</summary>
    class Ipv6CompressLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ipv6CompressLite() = delete;
        /// <summary>解析 8 组十六进制 IPv6 地址。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="groups">输出 8 个 16 位组。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Parse(const char* text, UInt16* groups) noexcept
        {
            if (text == nullptr) { return false; }
            SizeType count = 0, i = 0;
            while (count < 8)
            {
                SizeType digits = 0;
                UInt32 value = 0;
                while (text[i] != '\0' && text[i] != ':')
                {
                    const char ch = text[i];
                    UInt32 nibble = 0;
                    if (ch >= '0' && ch <= '9') { nibble = static_cast<UInt32>(ch - '0'); }
                    else if (ch >= 'a' && ch <= 'f') { nibble = static_cast<UInt32>(ch - 'a' + 10); }
                    else if (ch >= 'A' && ch <= 'F') { nibble = static_cast<UInt32>(ch - 'A' + 10); }
                    else { return false; }
                    value = (value << 4) | nibble;
                    ++digits; ++i;
                    if (digits > 4) { return false; }
                }
                if (digits == 0) { return false; }
                groups[count++] = static_cast<UInt16>(value);
                if (text[i] == '\0') { break; }
                ++i;
                if (text[i] == '\0') { return false; }
            }
            return count == 8 && text[i] == '\0';
        }
        /// <summary>以小写十六进制与冒号格式化 IPv6 地址。</summary>
        /// <param name="groups">8 个 16 位组。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(const UInt16* groups, String& output)
        {
            static const char hex[] = "0123456789abcdef";
            output.Clear();
            for (SizeType i = 0; i < 8; ++i)
            {
                if (i > 0) { output.PushBack(':'); }
                const UInt16 v = groups[i];
                bool started = false;
                for (int shift = 12; shift >= 0; shift -= 4)
                {
                    const UInt32 nibble = (static_cast<UInt32>(v) >> shift) & 0xFu;
                    if (nibble != 0 || started || shift == 0)
                    {
                        output.PushBack(hex[nibble]);
                        started = true;
                    }
                }
            }
            return output.Length();
        }
        /// <summary>判断是否为 ::1 回环地址。</summary>
        /// <param name="groups">8 个 16 位组。</param>
        /// <returns>是回环返回 true。</returns>
        [[nodiscard]] static bool IsLoopback(const UInt16* groups) noexcept
        {
            for (SizeType i = 0; i < 7; ++i)
            {
                if (groups[i] != 0) { return false; }
            }
            return groups[7] == 1;
        }
    };
}
#endif  // ASL_NET_IPV6COMPRESSLITE_H
