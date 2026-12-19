// ============================================================================
//  ASL/Net/Ipv4ParseFast.h
//  IPv4 点分十进制严格解析与快速格式化：单遍三段计数 + 主机序 UInt32
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  路由表、日志与配置热路径里每秒要解析/输出大量 IPv4 地址。先用
//  String::Split 再逐个解析会为每个地址分配多次；本文件单遍扫描最多
//  3 位数字一段，直接累加为 32 位主机序整数，非法字符/超范围/非法前导零
//  立即失败且不改输出；格式化逆过程同样不经 snprintf，按 4 段直接写缓冲。
// ============================================================================
#ifndef ASL_NET_IPV4PARSEFAST_H
#define ASL_NET_IPV4PARSEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>IPv4 文本地址解析与格式化工具。</summary>
    class Ipv4ParseFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ipv4ParseFast() = delete;

        /// <summary>解析严格点分十进制 IPv4 地址。</summary>
        /// <param name="text">形如 "192.168.0.1" 的文本。</param>
        /// <param name="address">成功时写入主机序 UInt32（高字节为第一段），失败保持不变。</param>
        /// <returns>恰好 4 段且每段 0..255、无前导零（单个 0 除外）、无空白返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt32& address) noexcept
        {
            UInt32 result = 0;
            SizeType pos = 0;
            const SizeType length = text.Length();
            for (int part = 0; part < 4; ++part)
            {
                if (pos >= length) { return false; }
                const SizeType start = pos;
                UInt32 value = 0;
                SizeType digits = 0;
                while (pos < length && text[pos] >= '0' && text[pos] <= '9')
                {
                    if (digits == 3) { return false; }
                    value = value * 10u + static_cast<UInt32>(text[pos] - '0');
                    ++pos;
                    ++digits;
                }
                if (digits == 0 || value > 255u) { return false; }
                if (digits > 1 && text[start] == '0') { return false; }
                result = (result << 8) | value;
                if (part < 3)
                {
                    if (pos >= length || text[pos] != '.') { return false; }
                    ++pos;
                }
            }
            if (pos != length) { return false; }
            address = result;
            return true;
        }

        /// <summary>检查文本是否为合法严格 IPv4 地址。</summary>
        /// <param name="text">待检查文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            UInt32 ignored = 0;
            return Parse(text, ignored);
        }

        /// <summary>把主机序 UInt32 地址格式化为点分十进制。</summary>
        /// <param name="address">高字节为第 1 段的 32 位地址。</param>
        /// <returns>点分十进制文本，无多余前导零。</returns>
        [[nodiscard]] static String Format(UInt32 address)
        {
            String output;
            output.Reserve(15);
            for (int part = 3; part >= 0; --part)
            {
                const UInt32 value = (address >> (part * 8)) & 0xFFu;
                if (value == 0)
                {
                    output.PushBack('0');
                }
                else if (value < 10)
                {
                    output.PushBack(static_cast<char>('0' + value));
                }
                else if (value < 100)
                {
                    output.PushBack(static_cast<char>('0' + value / 10));
                    output.PushBack(static_cast<char>('0' + value % 10));
                }
                else
                {
                    output.PushBack(static_cast<char>('0' + value / 100));
                    output.PushBack(static_cast<char>('0' + (value / 10) % 10));
                    output.PushBack(static_cast<char>('0' + value % 10));
                }
                if (part != 0) { output.PushBack('.'); }
            }
            return output;
        }

        /// <summary>把点分十进制文本追加到目标字符串（先校验，失败不改目标）。</summary>
        /// <param name="text">IPv4 文本。</param>
        /// <param name="output">追加目标。</param>
        /// <returns>合法并追加成功返回 true。</returns>
        static bool AppendNormalized(StringView text, String& output)
        {
            UInt32 address = 0;
            if (!Parse(text, address)) { return false; }
            output.Append(StringView(Format(address)));
            return true;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_IPV4PARSEFAST_H
