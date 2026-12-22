// ASL/Formats/ShapefileHeader.h
// ESRI Shapefile 主文件 100 字节文件头
#ifndef ASL_FORMATS_SHAPEFILEHEADER_H
#define ASL_FORMATS_SHAPEFILEHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Shapefile 文件头字段。</summary>
    struct ShapefileHeaderInfo
    {
        /// <summary>文件码，固定为 9994（大端）。</summary>
        UInt32 FileCode = 0;
        /// <summary>文件总长度，单位为 16 位字（大端）。</summary>
        UInt32 FileLength = 0;
        /// <summary>版本号，固定为 1000（小端）。</summary>
        UInt32 Version = 0;
        /// <summary>几何类型（小端，0 表示空、1 点、3 折线、5 多边形）。</summary>
        UInt32 ShapeType = 0;
        /// <summary>包围盒最小 X（小端双精度）。</summary>
        Float64 XMin = 0.0;
        /// <summary>包围盒最小 Y（小端双精度）。</summary>
        Float64 YMin = 0.0;
        /// <summary>包围盒最大 X（小端双精度）。</summary>
        Float64 XMax = 0.0;
        /// <summary>包围盒最大 Y（小端双精度）。</summary>
        Float64 YMax = 0.0;
    };

    /// <summary>Shapefile 文件头解析器。</summary>
    /// <remarks>
    /// .shp 文件的前 100 字节是文件头：文件码 9994 与文件长度按大端存放，
    /// 版本号、几何类型与包围盒按小端存放。头之后的记录同样先写大端的
    /// 记录号与内容长度，再写小端几何数据。
    /// </remarks>
    class ShapefileHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ShapefileHeader() = delete;
        /// <summary>解析 100 字节文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>缓冲足够且文件码与版本号正确时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, ShapefileHeaderInfo& info) noexcept
        {
            if (!Validate(data, length)) { return false; }
            ShapefileHeaderInfo result;
            result.FileCode = ReadBig32(data);
            result.FileLength = ReadBig32(data + 24);
            result.Version = ReadLittle32(data + 28);
            result.ShapeType = ReadLittle32(data + 32);
            result.XMin = ReadLittleDouble(data + 36);
            result.YMin = ReadLittleDouble(data + 44);
            result.XMax = ReadLittleDouble(data + 52);
            result.YMax = ReadLittleDouble(data + 60);
            info = std::move(result);
            return true;
        }
        /// <summary>校验文件头魔数与版本号。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>长度不小于 100、文件码为 9994 且版本为 1000 时返回 true。</returns>
        [[nodiscard]] static bool Validate(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 100) { return false; }
            if (ReadBig32(data) != 9994) { return false; }
            return ReadLittle32(data + 28) == 1000;
        }
    private:
        /// <summary>按大端读取 32 位无符号整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>整数值。</returns>
        static UInt32 ReadBig32(const Byte* data) noexcept
        {
            UInt32 value = 0;
            for (int index = 0; index < 4; ++index) { value = (value << 8) | data[index]; }
            return value;
        }
        /// <summary>按小端读取 32 位无符号整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>整数值。</returns>
        static UInt32 ReadLittle32(const Byte* data) noexcept
        {
            UInt32 value = 0;
            for (int index = 3; index >= 0; --index) { value = (value << 8) | data[index]; }
            return value;
        }
        /// <summary>按小端读取 64 位双精度浮点数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>浮点值。</returns>
        static Float64 ReadLittleDouble(const Byte* data) noexcept
        {
            UInt64 bits = 0;
            for (int index = 7; index >= 0; --index) { bits = (bits << 8) | data[index]; }
            Float64 value = 0.0;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }
    };
}
#endif  // ASL_FORMATS_SHAPEFILEHEADER_H
