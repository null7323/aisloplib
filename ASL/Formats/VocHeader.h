// ASL/Formats/VocHeader.h
// Creative VOC 文件头
#ifndef ASL_FORMATS_VOCHEADER_H
#define ASL_FORMATS_VOCHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>VOC 文件头字段。</summary>
    struct VocHeaderFields
    {
        /// <summary>头长度（偏移 20，16 位小端，通常为 26）。</summary>
        UInt16 HeaderSize = 0;
        /// <summary>版本号（偏移 22，高字节为主版本，低字节为次版本）。</summary>
        UInt16 Version = 0;
        /// <summary>校验值（偏移 24，满足 ~version + 0x1234）。</summary>
        UInt16 Checksum = 0;
        /// <summary>第一个数据块的起点（等于头长度）。</summary>
        SizeType DataOffset = 0;
    };

    /// <summary>VOC 文件头解析器。</summary>
    /// <remarks>
    /// 文件头以 20 字节魔数 "Creative Voice File" + 0x1A 开头，紧跟 16 位小端的
    /// 头长度、版本号与校验值。数据块从头长度处开始，每块由 1 字节类型、
    /// 3 字节小端长度与块体组成；0 号块可能是静音块，8 号块表示扩展块。
    /// </remarks>
    class VocHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VocHeader() = delete;
        /// <summary>魔数长度（含 0x1A 结束符）。</summary>
        static constexpr SizeType MagicSize = 20;
        /// <summary>判断是否为 VOC 文件。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>魔数匹配返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 26) { return false; }
            if (data[19] != 0x1A) { return false; }
            const char magic[] = "Creative Voice File";
            for (SizeType index = 0; index < 19; ++index)
            {
                if (data[index] != static_cast<Byte>(magic[index])) { return false; }
            }
            return true;
        }
        /// <summary>解析 VOC 文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, VocHeaderFields& fields)
        {
            if (!IsValid(data, length)) { return false; }
            VocHeaderFields result;
            result.HeaderSize = ReadLittle16(data + 20);
            result.Version = ReadLittle16(data + 22);
            result.Checksum = ReadLittle16(data + 24);
            result.DataOffset = result.HeaderSize;
            fields = std::move(result);
            return true;
        }
        /// <summary>取主版本号。</summary>
        /// <param name="version">版本字段。</param>
        /// <returns>高字节。</returns>
        [[nodiscard]] static UInt8 VersionMajor(UInt16 version) noexcept
        {
            return static_cast<UInt8>(version >> 8);
        }
        /// <summary>取次版本号。</summary>
        /// <param name="version">版本字段。</param>
        /// <returns>低字节。</returns>
        [[nodiscard]] static UInt8 VersionMinor(UInt16 version) noexcept
        {
            return static_cast<UInt8>(version & 0xFF);
        }
    private:
        /// <summary>读取 16 位小端整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的值。</returns>
        static UInt16 ReadLittle16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(data[0]) |
                                       static_cast<UInt16>(static_cast<UInt16>(data[1]) << 8));
        }
    };
}
#endif  // ASL_FORMATS_VOCHEADER_H
