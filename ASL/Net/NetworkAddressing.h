#pragma once

// ============================================================================
//  ASL/Net/NetworkAddressing.h
//  网络地址与掩码：MacAddressBits / CidrBlock
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  MAC 位操作与 CIDR 前缀运算都处理「定长位串的前缀/掩码」，共享位宽校验与文本解析。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    // ========================================================================
    //  //  ASL/Net/MacAddressBits.h
    //  //  MAC 地址的位级视图：多播位、本地管理位、48 位数值、两种分隔符格式
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Net/MacAddress.h 已提供解析、ToString/比较等完整功能，但没有暴露
    //  //  **位级语义**（多播位 bit0、本地管理位 bit1）与"48 位整数 / 连字符格式"
    //  //  的便捷接口。链路层筛选、OUI 分析、抓包过滤需要这些。本文件是从字节数组
    //  //  出发的只读位视图，与 MacAddress 并存（不替代）。
    //  //
    //  //  实现要点
    //  //  * 从 6 字节构造，或从 "12 个十六进制字符（可带分隔符）" 解析；
    //  //  * ToColonString / ToDashString / ToUInt64；
    //  //  * IsMulticast / IsLocallyAdministered 直接读首字节位。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  解析要求恰好 6 字节；非法返回 false。
    // ========================================================================


    /// <summary>MAC 地址位级视图。</summary>
    class MacAddressBits final
    {
    private:
        /// <summary>6 字节。</summary>
        UInt8 bytes_[6] = {0, 0, 0, 0, 0, 0};
        /// <summary>是否有效。</summary>
        bool valid_ = false;

        /// <summary>十六进制值。</summary>
        static Int32 HexValue(char c) noexcept
        {
            if (c >= '0' && c <= '9') { return c - '0'; }
            if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
            if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
            return -1;
        }

        /// <summary>按分隔符格式化。</summary>
        [[nodiscard]] String Format(char separator) const
        {
            static const char* alphabet = "0123456789abcdef";
            String output;
            for (SizeType i = 0; i < 6; ++i)
            {
                if (i > 0) { output.Append(separator); }
                output.Append(alphabet[(bytes_[i] >> 4) & 0xF]);
                output.Append(alphabet[bytes_[i] & 0xF]);
            }
            return output;
        }

    public:
        /// <summary>从 6 字节构造。</summary>
        /// <param name="bytes">字节数组。</param>
        explicit MacAddressBits(const UInt8* bytes)
        {
            if (bytes != nullptr)
            {
                for (SizeType i = 0; i < 6; ++i) { bytes_[i] = bytes[i]; }
                valid_ = true;
            }
        }

        /// <summary>默认构造（全零）。</summary>
        MacAddressBits() = default;

        /// <summary>解析字符串（忽略 : - . 分隔符）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>成功返回 true。</returns>
        bool Parse(StringView text)
        {
            valid_ = false;
            UInt8 values[6] = {0, 0, 0, 0, 0, 0};
            SizeType count = 0;
            Int32 high = -1;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char c = text[i];
                if (c == ':' || c == '-' || c == '.') { continue; }
                const Int32 value = HexValue(c);
                if (value < 0) { return false; }
                if (high < 0)
                {
                    high = value;
                }
                else
                {
                    if (count >= 6) { return false; }
                    values[count++] = static_cast<UInt8>((high << 4) | value);
                    high = -1;
                }
            }
            if (count != 6 || high >= 0) { return false; }
            for (SizeType i = 0; i < 6; ++i) { bytes_[i] = values[i]; }
            valid_ = true;
            return true;
        }

        /// <summary>冒号格式（小写）。</summary>
        [[nodiscard]] String ToColonString() const { return Format(':'); }
        /// <summary>连字符格式（小写）。</summary>
        [[nodiscard]] String ToDashString() const { return Format('-'); }

        /// <summary>48 位数值。</summary>
        [[nodiscard]] UInt64 ToUInt64() const noexcept
        {
            UInt64 value = 0;
            for (SizeType i = 0; i < 6; ++i) { value = (value << 8) | bytes_[i]; }
            return value;
        }

        /// <summary>是否多播（首字节 bit0）。</summary>
        [[nodiscard]] bool IsMulticast() const noexcept { return (bytes_[0] & 0x01u) != 0; }
        /// <summary>是否本地管理（首字节 bit1）。</summary>
        [[nodiscard]] bool IsLocallyAdministered() const noexcept { return (bytes_[0] & 0x02u) != 0; }
        /// <summary>是否有效。</summary>
        [[nodiscard]] bool Valid() const noexcept { return valid_; }
    };

    // ========================================================================
    //  //  ASL/Net/CidrBlock.h
    //  //  CIDR 网段：解析、网络/广播地址、可用主机数、包含判定
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Net/ 下有 IP 地址与套接字设施，但缺 CIDR 网段运算。ACL、路由表匹配、
    //  //  子网划分都需要它。手写易在 /31、/32 的主机数特例与掩码移位上出错。
    //  //  本文件提供解析与运算，可用 Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * "a.b.c.d/prefix" 解析为 32 位网络序整数与掩码；
    //  //  * 网络地址 = ip & mask；广播 = ip | ~mask；
    //  //  * 可用主机数：/32 -> 1、/31 -> 2、其他 -> 2^(32-prefix) - 2；
    //  //  * Contains(ip) 用 (ip & mask) == network 判定。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  非法文本返回 Valid=false；prefix 超 32 截断。
    // ========================================================================


    /// <summary>CIDR 网段。</summary>
    class CidrBlock final
    {
    private:
        /// <summary>网络地址（主机序整数）。</summary>
        UInt32 network_ = 0;
        /// <summary>前缀长度。</summary>
        UInt32 prefix_ = 0;
        /// <summary>掩码。</summary>
        UInt32 mask_ = 0;
        /// <summary>是否解析成功。</summary>
        bool valid_ = false;

    public:
        /// <summary>构造空网段。</summary>
        CidrBlock() = default;

        /// <summary>解析 CIDR 文本。</summary>
        /// <param name="text">如 "192.168.1.0/24"。</param>
        /// <returns>成功返回 true。</returns>
        bool Parse(StringView text)
        {
            valid_ = false;
            const SizeType slash = text.IndexOf('/');
            if (slash == StringView::NPos)
            {
                return false;
            }
            UInt32 ip = 0;
            Int32 parts = 0;
            UInt32 part = 0;
            bool hasDigit = false;
            for (SizeType i = 0; i < slash; ++i)
            {
                const char c = text[i];
                if (c == '.')
                {
                    if (!hasDigit || part > 255) { return false; }
                    ip = (ip << 8) | part;
                    part = 0;
                    hasDigit = false;
                    ++parts;
                }
                else if (c >= '0' && c <= '9')
                {
                    part = part * 10 + static_cast<UInt32>(c - '0');
                    hasDigit = true;
                }
                else
                {
                    return false;
                }
            }
            if (!hasDigit || part > 255 || parts != 3) { return false; }
            ip = (ip << 8) | part;

            UInt32 prefix = 0;
            for (SizeType i = slash + 1; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                prefix = prefix * 10 + static_cast<UInt32>(c - '0');
                if (prefix > 32) { prefix = 32; }
            }
            prefix_ = prefix;
            mask_ = (prefix == 0) ? 0 : (0xFFFFFFFFu << (32 - prefix));
            network_ = ip & mask_;
            valid_ = true;
            return true;
        }

        /// <summary>是否解析成功。</summary>
        [[nodiscard]] bool Valid() const noexcept { return valid_; }
        /// <summary>网络地址。</summary>
        [[nodiscard]] UInt32 Network() const noexcept { return network_; }
        /// <summary>前缀长度。</summary>
        [[nodiscard]] UInt32 Prefix() const noexcept { return prefix_; }
        /// <summary>掩码。</summary>
        [[nodiscard]] UInt32 Mask() const noexcept { return mask_; }

        /// <summary>广播地址。</summary>
        [[nodiscard]] UInt32 Broadcast() const noexcept { return network_ | ~mask_; }

        /// <summary>可用主机数。</summary>
        [[nodiscard]] Int64 HostCount() const noexcept
        {
            if (prefix_ == 32) { return 1; }
            if (prefix_ == 31) { return 2; }
            const UInt64 total = 1ull << (32 - prefix_);
            return static_cast<Int64>(total - 2);
        }

        /// <summary>判断 IP 是否属于本网段。</summary>
        /// <param name="ip">主机序 IP。</param>
        /// <returns>属于返回 true。</returns>
        [[nodiscard]] bool Contains(UInt32 ip) const noexcept
        {
            return valid_ && ((ip & mask_) == network_);
        }
    };

}  // namespace ASL::Net
