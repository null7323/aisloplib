// ASL/Formats/OspfHeader.h
// OSPFv2 报文头（24 字节）
#ifndef ASL_FORMATS_OSPFHEADER_H
#define ASL_FORMATS_OSPFHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>OSPFv2 报文头字段。</summary>
    struct OspfHeaderInfo
    {
        /// <summary>协议版本，OSPFv2 固定为 2。</summary>
        UInt8 Version = 2;
        /// <summary>报文类型（1 Hello、2 DBD、3 LSR、4 LSU、5 LSAck）。</summary>
        UInt8 Type = 0;
        /// <summary>报文总长度，含 24 字节报文头。</summary>
        UInt16 Length = 0;
        /// <summary>产生报文的路由器 ID。</summary>
        UInt32 RouterId = 0;
        /// <summary>报文所属区域 ID，骨干区域为 0。</summary>
        UInt32 AreaId = 0;
        /// <summary>报文头校验和。</summary>
        UInt16 Checksum = 0;
        /// <summary>认证类型（0 无认证、1 明文、2 MD5）。</summary>
        UInt16 AuthType = 0;
    };

    /// <summary>OSPFv2 报文头解析器。</summary>
    /// <remarks>
    /// OSPFv2 报文头固定 24 字节，全部字段按网络字节序：版本、类型、
    /// 报文长度、路由器 ID、区域 ID、校验和、认证类型以及 8 字节认证字段。
    /// 报文长度字段包含报文头自身，因此合法取值不小于 24。
    /// </remarks>
    class OspfHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OspfHeader() = delete;
        /// <summary>解析报文头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>缓冲不小于 24 字节且版本与长度自洽时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, OspfHeaderInfo& info) noexcept
        {
            if (!Validate(data, length)) { return false; }
            OspfHeaderInfo result;
            result.Version = data[0];
            result.Type = data[1];
            result.Length = ReadBig16(data + 2);
            result.RouterId = ReadBig32(data + 4);
            result.AreaId = ReadBig32(data + 8);
            result.Checksum = ReadBig16(data + 12);
            result.AuthType = ReadBig16(data + 14);
            info = std::move(result);
            return true;
        }
        /// <summary>校验版本与长度字段。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>版本为 2 且报文长度不小于 24 时返回 true。</returns>
        [[nodiscard]] static bool Validate(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 24) { return false; }
            if (data[0] != 2) { return false; }
            return ReadBig16(data + 2) >= 24;
        }
    private:
        /// <summary>按大端读取 16 位无符号整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>整数值。</returns>
        static UInt16 ReadBig16(const Byte* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | data[1]);
        }
        /// <summary>按大端读取 32 位无符号整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>整数值。</returns>
        static UInt32 ReadBig32(const Byte* data) noexcept
        {
            UInt32 value = 0;
            for (int index = 0; index < 4; ++index) { value = (value << 8) | data[index]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_OSPFHEADER_H
