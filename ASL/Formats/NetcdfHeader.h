// ASL/Formats/NetcdfHeader.h
// NetCDF classic 头（CDF 魔数 + 记录数 + 维度表偏移）
#ifndef ASL_FORMATS_NETCDFHEADER_H
#define ASL_FORMATS_NETCDFHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>NetCDF classic 头字段。</summary>
    struct NetcdfHeaderInfo
    {
        /// <summary>格式版本，1 为 classic，2 为 64 位偏移。</summary>
        UInt8 Version = 0;
        /// <summary>无限维记录数。</summary>
        UInt64 NumRecords = 0;
        /// <summary>维度表起始偏移。</summary>
        UInt64 DimListOffset = 0;
        /// <summary>是否使用 64 位偏移。</summary>
        bool IsOffset64 = false;
    };

    /// <summary>NetCDF classic 头解析器。</summary>
    /// <remarks>
    /// 魔数为 CDF 加版本字节：版本 1 后续计数与偏移都是 4 字节，
    /// 版本 2 则都是 8 字节，且全部按大端存放。
    /// </remarks>
    class NetcdfHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NetcdfHeader() = delete;
        /// <summary>解析头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>魔数匹配且长度足够时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, NetcdfHeaderInfo& info)
        {
            if (!HasMagic(data, length)) { return false; }
            const UInt8 version = data[3];
            const SizeType width = version == 2 ? 8 : 4;
            if (length < 4 + width * 2) { return false; }
            NetcdfHeaderInfo result;
            result.Version = version;
            result.IsOffset64 = version == 2;
            result.NumRecords = ReadBigN(data + 4, width);
            result.DimListOffset = ReadBigN(data + 4 + width, width);
            info = result;
            return true;
        }
        /// <summary>判断是否为 NetCDF classic 魔数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CDF 加版本 1 或 2 时返回 true。</returns>
        [[nodiscard]] static bool HasMagic(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 4) { return false; }
            return data[0] == 'C' && data[1] == 'D' && data[2] == 'F'
                && (data[3] == 1 || data[3] == 2);
        }
    private:
        /// <summary>按大端读取变宽整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="width">字节数。</param>
        /// <returns>主机序数值。</returns>
        static UInt64 ReadBigN(const Byte* data, SizeType width) noexcept
        {
            UInt64 value = 0;
            for (SizeType index = 0; index < width; ++index)
            {
                value = (value << 8) | static_cast<UInt64>(data[index]);
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_NETCDFHEADER_H
