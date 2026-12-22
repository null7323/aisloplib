// ASL/Formats/FitFile.h
// FIT 文件头（12 字节）
#ifndef ASL_FORMATS_FITFILE_H
#define ASL_FORMATS_FITFILE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>FIT 文件头字段。</summary>
    struct FitFileInfo
    {
        /// <summary>头长度（12 或 14，14 时末尾多 2 字节 CRC）。</summary>
        UInt8 HeaderSize = 12;
        /// <summary>协议版本（高 4 位主版本，低 4 位次版本）。</summary>
        UInt8 ProtocolVersion = 0;
        /// <summary>Profile 版本（16 位小端，2130 表示 21.30）。</summary>
        UInt16 ProfileVersion = 0;
        /// <summary>数据区字节数（32 位小端）。</summary>
        UInt32 DataSize = 0;
        /// <summary>是否命中 ".FIT" 魔数。</summary>
        bool HasSignature = false;
    };

    /// <summary>FIT 文件头解析器。</summary>
    /// <remarks>
    /// 头 12 字节：1 字节头长度、1 字节协议版本、2 字节小端 Profile 版本、
    /// 4 字节小端数据区长度、4 字节 ".FIT" 魔数；头长度为 14 时尾部还有
    /// 2 字节小端头校验。数据区之后是文件 CRC。本类只解析头部。
    /// </remarks>
    class FitFile final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FitFile() = delete;
        /// <summary>头部固定字节数。</summary>
        static constexpr SizeType HeaderSize = 12;
        /// <summary>判断是否为 FIT 文件。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>魔数与头长度都合法返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < HeaderSize) { return false; }
            const char magic[] = ".FIT";
            for (SizeType index = 0; index < 4; ++index)
            {
                if (data[8 + index] != static_cast<Byte>(magic[index])) { return false; }
            }
            return data[0] == 12 || data[0] == 14;
        }
        /// <summary>解析 FIT 文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, FitFileInfo& info)
        {
            if (!IsValid(data, length)) { return false; }
            FitFileInfo result;
            result.HeaderSize = data[0];
            result.ProtocolVersion = data[1];
            result.ProfileVersion = ReadLittle16(data + 2);
            result.DataSize = ReadLittle32(data + 4);
            result.HasSignature = true;
            info = std::move(result);
            return true;
        }
        /// <summary>取 Profile 主版本。</summary>
        /// <param name="profileVersion">Profile 版本字段。</param>
        /// <returns>版本除以 100 的商。</returns>
        [[nodiscard]] static UInt16 ProfileMajor(UInt16 profileVersion) noexcept
        {
            return static_cast<UInt16>(profileVersion / 100u);
        }
        /// <summary>取 Profile 次版本。</summary>
        /// <param name="profileVersion">Profile 版本字段。</param>
        /// <returns>版本对 100 取余。</returns>
        [[nodiscard]] static UInt16 ProfileMinor(UInt16 profileVersion) noexcept
        {
            return static_cast<UInt16>(profileVersion % 100u);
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
        /// <summary>读取 32 位小端整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的值。</returns>
        static UInt32 ReadLittle32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) |
                   (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_FITFILE_H
