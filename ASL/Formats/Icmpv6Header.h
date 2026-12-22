// ASL/Formats/Icmpv6Header.h
// ICMPv6 报文头与类型分类
#ifndef ASL_FORMATS_ICMPV6HEADER_H
#define ASL_FORMATS_ICMPV6HEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ICMPv6 报文头字段。</summary>
    struct Icmpv6HeaderInfo
    {
        /// <summary>报文类型（1 目标不可达、128 Echo 请求、135 邻居请求等）。</summary>
        UInt8 Type = 0;
        /// <summary>类型对应的代码。</summary>
        UInt8 Code = 0;
        /// <summary>报文校验和（含 IPv6 伪首部）。</summary>
        UInt16 Checksum = 0;
        /// <summary>类型的中文可读名称。</summary>
        String Kind;
        /// <summary>是否属于 Echo 请求或应答（128、129）。</summary>
        bool IsEcho = false;
        /// <summary>是否属于邻居发现报文（133 至 136）。</summary>
        bool IsNdp = false;
    };

    /// <summary>ICMPv6 报文头解析器。</summary>
    /// <remarks>
    /// ICMPv6 头 4 字节：类型、代码、校验和。类型决定后续字段的含义：
    /// 128 与 129 是 Echo 请求与应答，携带标识符与序号；133 至 136 属于
    /// 邻居发现，分别是路由器请求、路由器通告、邻居请求与邻居通告。
    /// 校验和覆盖 IPv6 伪首部，单看报文本身无法验证。
    /// </remarks>
    class Icmpv6Header final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Icmpv6Header() = delete;
        /// <summary>解析报文头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>缓冲不小于 4 字节时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, Icmpv6HeaderInfo& info) noexcept
        {
            if (!IsWellFormed(data, length)) { return false; }
            Icmpv6HeaderInfo result;
            result.Type = data[0];
            result.Code = data[1];
            result.Checksum = static_cast<UInt16>((static_cast<UInt16>(data[2]) << 8) | data[3]);
            result.Kind = String(TypeName(data[0]));
            result.IsEcho = data[0] == 128 || data[0] == 129;
            result.IsNdp = data[0] >= 133 && data[0] <= 136;
            info = std::move(result);
            return true;
        }
        /// <summary>把类型编号翻译成名称。</summary>
        /// <param name="type">类型编号。</param>
        /// <returns>名称视图；未知类型返回 Unknown。</returns>
        [[nodiscard]] static StringView TypeName(UInt8 type) noexcept
        {
            switch (type)
            {
                case 1: return StringView("Destination Unreachable");
                case 2: return StringView("Packet Too Big");
                case 3: return StringView("Time Exceeded");
                case 4: return StringView("Parameter Problem");
                case 128: return StringView("Echo Request");
                case 129: return StringView("Echo Reply");
                case 133: return StringView("Router Solicitation");
                case 134: return StringView("Router Advertisement");
                case 135: return StringView("Neighbor Solicitation");
                case 136: return StringView("Neighbor Advertisement");
                default: return StringView("Unknown");
            }
        }
        /// <summary>校验头部长度。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>缓冲不小于 4 字节时返回 true。</returns>
        [[nodiscard]] static bool IsWellFormed(const Byte* data, SizeType length) noexcept
        {
            return data != nullptr && length >= 4;
        }
    };
}
#endif  // ASL_FORMATS_ICMPV6HEADER_H
