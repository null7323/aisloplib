// ASL/Formats/VrrpHeader.h
// VRRP 通告报文头（8 字节）
#ifndef ASL_FORMATS_VRRPHEADER_H
#define ASL_FORMATS_VRRPHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>VRRP 通告报文头字段。</summary>
    struct VrrpHeaderInfo
    {
        /// <summary>协议版本，VRRPv2 为 2，VRRPv3 为 3。</summary>
        UInt8 Version = 0;
        /// <summary>报文类型，通告报文为 1。</summary>
        UInt8 Type = 0;
        /// <summary>虚拟路由器标识，取值 1 至 255。</summary>
        UInt8 Vrid = 0;
        /// <summary>本机优先级，取值 1 至 255，255 表示拥有虚拟 IP。</summary>
        UInt8 Priority = 0;
        /// <summary>通告中包含的虚拟 IP 地址个数。</summary>
        UInt8 CountIp = 0;
        /// <summary>认证类型（0 无、1 明文、2 IP 认证头）。</summary>
        UInt8 AuthType = 0;
        /// <summary>通告间隔，单位为秒（VRRPv2）。</summary>
        UInt8 AdverInt = 0;
        /// <summary>报文校验和。</summary>
        UInt16 Checksum = 0;
    };

    /// <summary>VRRP 报文头解析器。</summary>
    /// <remarks>
    /// VRRPv2 通告头固定 8 字节：首字节高 4 位为版本、低 4 位为类型，
    /// 之后依次是虚拟路由器标识、优先级、虚拟 IP 个数、认证类型、
    /// 通告间隔，最后 2 字节为校验和。虚拟 IP 地址紧随头部。
    /// </remarks>
    class VrrpHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VrrpHeader() = delete;
        /// <summary>解析通告报文头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>缓冲不小于 8 字节且版本与标识合法时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, VrrpHeaderInfo& info) noexcept
        {
            if (!Validate(data, length)) { return false; }
            VrrpHeaderInfo result;
            result.Version = static_cast<UInt8>(data[0] >> 4);
            result.Type = static_cast<UInt8>(data[0] & 0x0F);
            result.Vrid = data[1];
            result.Priority = data[2];
            result.CountIp = data[3];
            result.AuthType = data[4];
            result.AdverInt = data[5];
            result.Checksum = ReadBig16(data + 6);
            info = std::move(result);
            return true;
        }
        /// <summary>校验版本与虚拟路由器标识。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>版本为 2 或 3 且标识非零时返回 true。</returns>
        [[nodiscard]] static bool Validate(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 8) { return false; }
            const UInt8 version = static_cast<UInt8>(data[0] >> 4);
            if (version != 2 && version != 3) { return false; }
            return data[1] != 0;
        }
    private:
        /// <summary>按大端读取 16 位无符号整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>整数值。</returns>
        static UInt16 ReadBig16(const Byte* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | data[1]);
        }
    };
}
#endif  // ASL_FORMATS_VRRPHEADER_H
