// ASL/Formats/RpmHeader.h
// RPM 包头部（lead + signature + header）
#ifndef ASL_FORMATS_RPMHEADER_H
#define ASL_FORMATS_RPMHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>RPM 包头部信息。</summary>
    struct RpmHeaderInfo
    {
        /// <summary>lead 魔数是否正确。</summary>
        bool HasLead = false;
        /// <summary>主版本（lead 第 4 字节）。</summary>
        UInt8 MajorVersion = 0;
        /// <summary>次版本（lead 第 5 字节）。</summary>
        UInt8 MinorVersion = 0;
        /// <summary>包类型（0 二进制、1 源码）。</summary>
        UInt16 PackageType = 0;
        /// <summary>签名头索引条目数。</summary>
        UInt32 SignatureIndexCount = 0;
        /// <summary>签名头数据区长度。</summary>
        UInt32 SignatureDataLength = 0;
        /// <summary>主头索引条目数。</summary>
        UInt32 HeaderIndexCount = 0;
        /// <summary>主头数据区长度。</summary>
        UInt32 HeaderDataLength = 0;
        /// <summary>主头之后的负载偏移。</summary>
        SizeType PayloadOffset = 0;
    };

    /// <summary>RPM 头部解析器。</summary>
    class RpmHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RpmHeader() = delete;
        /// <summary>解析 RPM 头部结构（不解析具体标签）。</summary>
        /// <param name="data">文件头部数据。</param>
        /// <param name="count">可用字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>结构完整返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, RpmHeaderInfo& info) noexcept
        {
            info = RpmHeaderInfo();
            if (data == nullptr || count < 96 + 16) { return false; }
            if (!(data[0] == 0xED && data[1] == 0xAB && data[2] == 0xEE && data[3] == 0xDB))
            {
                return false;
            }
            info.HasLead = true;
            info.MajorVersion = data[4];
            info.MinorVersion = data[5];
            info.PackageType = static_cast<UInt16>((data[6] << 8) | data[7]);
            SizeType offset = 96;
            if (!ReadHeader(data, count, offset, info.SignatureIndexCount, info.SignatureDataLength))
            {
                return false;
            }
            if (!ReadHeader(data, count, offset, info.HeaderIndexCount, info.HeaderDataLength))
            {
                return false;
            }
            info.PayloadOffset = offset;
            return true;
        }
        /// <summary>lead 的 66 字节名称。</summary>
        /// <param name="data">lead 数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>名称长度（遇到 NUL 截止）。</returns>
        [[nodiscard]] static SizeType LeadNameLength(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 10) { return 0; }
            SizeType length = 0;
            while (10 + length < count && length < 66 && data[10 + length] != 0) { ++length; }
            return length;
        }
    private:
        /// <summary>读取一个头部区（魔数 + 索引数 + 数据长度）并推进偏移。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">游标。</param>
        /// <param name="indexCount">输出索引条目数。</param>
        /// <param name="dataLength">输出数据区长度。</param>
        /// <returns>结构完整返回 true。</returns>
        static bool ReadHeader(const Byte* data, SizeType count, SizeType& offset,
                               UInt32& indexCount, UInt32& dataLength) noexcept
        {
            if (offset + 16 > count) { return false; }
            if (!(data[offset] == 0x8E && data[offset + 1] == 0xAD && data[offset + 2] == 0xE8))
            {
                return false;
            }
            indexCount = ReadBigEndian32(data + offset + 8);
            dataLength = ReadBigEndian32(data + offset + 12);
            const UInt64 total = static_cast<UInt64>(offset) + 16ull
                + static_cast<UInt64>(indexCount) * 16ull + static_cast<UInt64>(dataLength);
            if (total > count) { return false; }
            offset = static_cast<SizeType>(total);
            return true;
        }
        /// <summary>读 32 位大端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 ReadBigEndian32(const Byte* source) noexcept
        {
            return (static_cast<UInt32>(source[0]) << 24) | (static_cast<UInt32>(source[1]) << 16)
                | (static_cast<UInt32>(source[2]) << 8) | static_cast<UInt32>(source[3]);
        }
    };
}
#endif  // ASL_FORMATS_RPMHEADER_H
