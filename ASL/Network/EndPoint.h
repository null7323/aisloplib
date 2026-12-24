#pragma once

// ============================================================================
//  ASL/Network/EndPoint.h
//  EndPoint 抽象标记与 DnsEndPoint（对应 System.Net.EndPoint / DnsEndPoint）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. EndPoint 是**空基类**：没有虚函数和成员，通过空基类优化不增大
//     IPEndPoint，也不破坏它的平凡可拷贝性（Socket 大量按值传递端点，
//     保持零开销很重要）。它只用于把 IPEndPoint / DnsEndPoint 归到同一个
//     概念下，便于泛型代码约束；不做 .NET 的 Serialize/Create 虚分派，
//     因为那会引入虚表和运行时开销，且本库没有对应场景。
//  2. DnsEndPoint 语义以真实 .NET 10 为准：
//       - 默认地址族 AddressFamily::Unspecified（0）；
//       - ToString() 形如 "Unspecified/example.com:80"；
//       - Equals / GetHashCode 对主机名大小写不敏感，且比较地址族；
//       - host 必须非空、port 必须在 [0, 65535]。
//  3. DNS 解析放在 Dns.h（Dns::TryResolve / GetEndPoints 的 DnsEndPoint
//     重载），避免 Socket.h -> IPAddress.h -> EndPoint.h 与 Dns.h 形成环。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "SocketPlatform.h"

namespace ASL::Network
{
    // ------------------------------------------------------------------------
    //  EndPoint —— 零开销抽象标记
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>EndPoint</c>：职责与用法见下列公开成员。</summary>
    class EndPoint
    {
    protected:
        /// <summary>提供 <c>EndPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr EndPoint() noexcept = default;

    public:
        /// <summary>地址族名称，与 .NET 的枚举名一致（用于 DnsEndPoint::ToString）</summary>
        /// <param name="family">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const char* AddressFamilyName(AddressFamily family) noexcept
        {
            switch (family)
            {
                case AddressFamily::Unspecified:    return "Unspecified";
                case AddressFamily::InterNetwork:   return "InterNetwork";
                case AddressFamily::InterNetworkV6: return "InterNetworkV6";
                default:                            return "Unknown";
            }
        }
    };

    // ------------------------------------------------------------------------
    //  DnsEndPoint —— 主机名 + 端口 + 地址族
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>DnsEndPoint</c>：职责与用法见下列公开成员。</summary>
    class DnsEndPoint : public EndPoint
    {
    private:
        /// <summary>保存 <c>hostValue</c> 的状态；类型与取值范围见声明。</summary>
        String hostValue;
        /// <summary>保存 <c>portValue</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 portValue = 0;
        /// <summary>保存 <c>familyValue</c> 的状态；类型与取值范围见声明。</summary>
        AddressFamily familyValue = AddressFamily::Unspecified;

        /// <summary>提供 <c>LowerAscii</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        /// <summary>
        /// 转小写用于主机名比较。全小写时直接返回原串（引用计数拷贝，零分配）；
        /// 只有含大写字母才走 <see cref="String::ToLower"/>（AVX2 单遍）。
        /// 原实现是「发现一个大写就把整串 Replace 一遍」，最坏 O(n²) 且反复分配。
        /// </summary>
        /// <param name="text">主机名。</param>
        /// <returns>小写形式。</returns>
        [[nodiscard]] static String LowerAscii(const String& text)
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char character = text[i];
                if (character >= 'A' && character <= 'Z')
                {
                    return text.ToLower();
                }
            }
            return text;
        }
        /// <summary>校验输入是否满足 <c>ValidateHost</c> 描述的约束。</summary>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ValidateHost(const String& host) const
        {
            if (host.IsEmpty())
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("DnsEndPoint: host must not be empty."));
            }
        }

    public:
        /// <summary>默认构造得到一个空端点（仅便于放进容器）；显式构造会严格校验</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DnsEndPoint() = default;

        /// <summary>构造 <c>DnsEndPoint</c>：按参数初始化实例。</summary>
        /// <param name="host">输入参数 <c>host</c>。</param>
        /// <param name="port">输入参数 <c>port</c>。</param>
        /// <param name="family">输入参数 <c>family</c>。</param>
        DnsEndPoint(const String& host, int port,
                    AddressFamily family = AddressFamily::Unspecified)
        {
            ValidateHost(host);
            if (port < 0 || port > 65535)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("DnsEndPoint: port must be in [0, 65535]."));
            }
            hostValue = host;
            portValue = static_cast<UInt16>(port);
            familyValue = family;
        }

        /// <summary>构造 <c>DnsEndPoint</c>：按参数初始化实例。</summary>
        /// <param name="host">输入参数 <c>host</c>。</param>
        /// <param name="port">输入参数 <c>port</c>。</param>
        /// <param name="family">输入参数 <c>family</c>。</param>
        DnsEndPoint(const char* host, int port,
                    AddressFamily family = AddressFamily::Unspecified)
            : DnsEndPoint(String(host), port, family) {}

        /// <summary>提供 <c>Host</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Host() const noexcept { return hostValue; }

        /// <summary>设置 <c>SetHost</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetHost(const String& host)
        {
            ValidateHost(host);
            hostValue = host;
        }

        /// <summary>提供 <c>Port</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt16 Port() const noexcept { return portValue; }

        /// <summary>设置 <c>SetPort</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="port">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPort(int port)
        {
            if (port < 0 || port > 65535)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("DnsEndPoint: port must be in [0, 65535]."));
            }
            portValue = static_cast<UInt16>(port);
        }

        /// <summary>C++ 里方法名不能与 AddressFamily 类型同名，因此用 Family()</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] AddressFamily Family() const noexcept { return familyValue; }
        /// <summary>获取 <c>GetAddressFamily</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] AddressFamily GetAddressFamily() const noexcept { return familyValue; }

        /// <summary>设置 <c>SetAddressFamily</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="family">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAddressFamily(AddressFamily family) noexcept { familyValue = family; }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append(AddressFamilyName(familyValue));
            builder.Append('/');
            builder.Append(hostValue);
            builder.Append(':');
            builder.Append(static_cast<Int64>(portValue));
            return builder.ToStringMove();
        }

        /// <summary>主机名大小写不敏感（.NET 行为），端口与地址族也必须相同</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] bool Equals(const DnsEndPoint& other) const
        {
            return portValue == other.portValue
                && familyValue == other.familyValue
                && LowerAscii(hostValue) == LowerAscii(other.hostValue);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const DnsEndPoint& other) const { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const DnsEndPoint& other) const { return !Equals(other); }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            const String lowered = LowerAscii(hostValue);
            UInt64 hash = 1469598103934665603ull;
            for (SizeType i = 0; i < lowered.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(lowered[i]);
                hash *= 1099511628211ull;
            }
            hash ^= static_cast<UInt64>(portValue) * 0x9E3779B97F4A7C15ull;
            hash ^= static_cast<UInt64>(static_cast<Int32>(familyValue)) * 0xC2B2AE3D27D4EB4Full;
            return static_cast<SizeType>(hash ^ (hash >> 32));
        }
    };
}  // namespace ASL::Network
