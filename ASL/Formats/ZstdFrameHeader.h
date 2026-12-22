// ASL/Formats/ZstdFrameHeader.h
// Zstandard 帧头
#ifndef ASL_FORMATS_ZSTDFRAMEHEADER_H
#define ASL_FORMATS_ZSTDFRAMEHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>Zstandard 帧头摘要。</summary>
    struct ZstdFrameHeader
    {
        /// <summary>是否命中 28 B5 2F FD 魔数。</summary>
        bool HasMagic = false;
        /// <summary>是否为可跳过帧（skippable magic）。</summary>
        bool Skippable = false;
        /// <summary>单段模式（无窗口描述符）。</summary>
        bool SingleSegment = false;
        /// <summary>是否带内容校验和。</summary>
        bool HasChecksum = false;
        /// <summary>内容大小；0 表示未声明。</summary>
        UInt64 ContentSize = 0;
        /// <summary>字典 ID；0 表示未使用字典。</summary>
        UInt32 DictionaryId = 0;
        /// <summary>帧头总字节数。</summary>
        SizeType HeaderSize = 0;
    };

    /// <summary>Zstandard 帧头解析器。</summary>
    /// <remarks>
    /// 帧头描述符的两个高位给出"内容大小字段宽度"（0、1、2、4、8 字节），
    /// 单段标志置位时窗口描述符被省略。字典 ID 宽度由另一组位决定，
    /// 因此必须按位依次消费，不能假设固定布局。
    /// </remarks>
    class ZstdFrameHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZstdFrameHeaderParser() = delete;
        /// <summary>解析帧头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, ZstdFrameHeader& header)
        {
            if (data == nullptr || length < 5) { return false; }
            const UInt32 magic = static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                                 (static_cast<UInt32>(data[2]) << 16) |
                                 (static_cast<UInt32>(data[3]) << 24);
            ZstdFrameHeader result;
            if ((magic & 0xFFFFFFF0u) == 0x184D2A50u)
            {
                result.Skippable = true;
                result.HeaderSize = 8;
                header = result;
                return true;
            }
            if (magic != 0xFD2FB528u) { return false; }
            result.HasMagic = true;
            const UInt8 descriptor = data[4];
            const UInt8 sizeFlag = static_cast<UInt8>(descriptor >> 6);
            result.SingleSegment = (descriptor & 0x20u) != 0;
            result.HasChecksum = (descriptor & 0x04u) != 0;
            const UInt8 dictionaryFlag = static_cast<UInt8>(descriptor & 0x03u);
            SizeType cursor = 5;
            if (!result.SingleSegment)
            {
                if (cursor >= length) { return false; }
                ++cursor;
            }
            UInt64 size = 0;
            SizeType sizeBytes = 0;
            if (sizeFlag == 0) { sizeBytes = result.SingleSegment ? 1 : 0; }
            else if (sizeFlag == 1) { sizeBytes = 2; }
            else if (sizeFlag == 2) { sizeBytes = 4; }
            else { sizeBytes = 8; }
            if (cursor + sizeBytes > length) { return false; }
            for (SizeType index = 0; index < sizeBytes; ++index)
            {
                size |= static_cast<UInt64>(data[cursor + index]) << (index * 8);
            }
            result.ContentSize = sizeBytes == 0 ? 0 : size + (sizeBytes == 1 ? 256u : 0u);
            cursor += sizeBytes;
            const SizeType dictionaryBytes = dictionaryFlag == 3 ? 4 : dictionaryFlag;
            if (cursor + dictionaryBytes > length) { return false; }
            UInt32 dictionary = 0;
            for (SizeType index = 0; index < dictionaryBytes; ++index)
            {
                dictionary |= static_cast<UInt32>(data[cursor + index]) << (index * 8);
            }
            result.DictionaryId = dictionary;
            cursor += dictionaryBytes;
            result.HeaderSize = cursor;
            header = std::move(result);
            return true;
        }
    };
}
#endif  // ASL_FORMATS_ZSTDFRAMEHEADER_H
