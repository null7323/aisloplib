// ASL/Formats/ZstdFrame.h
// Zstandard 帧头
#ifndef ASL_FORMATS_ZSTDFRAME_H
#define ASL_FORMATS_ZSTDFRAME_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>Zstandard 帧信息。</summary>
    struct ZstdFrameInfo
    {
        /// <summary>是否为可跳过帧（skippable）。</summary>
        bool Skippable = false;
        /// <summary>是否为单段帧。</summary>
        bool SingleSegment = false;
        /// <summary>是否带校验和。</summary>
        bool HasChecksum = false;
        /// <summary>帧头长度（不含魔数）。</summary>
        SizeType HeaderSize = 0;
        /// <summary>窗口大小（字节）。</summary>
        UInt64 WindowSize = 0;
        /// <summary>解压后内容大小（0 表示未知）。</summary>
        UInt64 ContentSize = 0;
        /// <summary>字典 ID（0 表示无）。</summary>
        UInt32 DictionaryId = 0;
    };

    /// <summary>Zstandard 帧头解析器。</summary>
    class ZstdFrame final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZstdFrame() = delete;
        /// <summary>帧魔数。</summary>
        static constexpr UInt32 Magic = 0xFD2FB528u;
        /// <summary>解析帧头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>合法返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, ZstdFrameInfo& info) noexcept
        {
            info = ZstdFrameInfo();
            if (data == nullptr || count < 5) { return false; }
            const UInt32 magic = static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8)
                | (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
            if ((magic & 0xFFFFFFF0u) == 0x184D2A50u)
            {
                if (count < 8) { return false; }
                info.Skippable = true;
                info.ContentSize = static_cast<UInt32>(data[4]) | (static_cast<UInt32>(data[5]) << 8)
                    | (static_cast<UInt32>(data[6]) << 16) | (static_cast<UInt32>(data[7]) << 24);
                return true;
            }
            if (magic != Magic) { return false; }
            const Byte descriptor = data[4];
            const UInt8 frameContentSizeFlag = static_cast<UInt8>(descriptor >> 6);
            info.SingleSegment = ((descriptor >> 5) & 0x01) != 0;
            info.HasChecksum = ((descriptor >> 2) & 0x01) != 0;
            const UInt8 dictionaryIdFlag = static_cast<UInt8>(descriptor & 0x03);
            SizeType offset = 5;
            if (!info.SingleSegment)
            {
                if (offset >= count) { return false; }
                const Byte windowDescriptor = data[offset++];
                const UInt8 exponent = static_cast<UInt8>(windowDescriptor >> 3);
                const UInt8 mantissa = static_cast<UInt8>(windowDescriptor & 0x07);
                info.WindowSize = (static_cast<UInt64>(1) << (10 + exponent))
                    + (static_cast<UInt64>(mantissa) << (7 + exponent));
            }
            SizeType dictionaryBytes = 0;
            if (dictionaryIdFlag == 1) { dictionaryBytes = 1; }
            else if (dictionaryIdFlag == 2) { dictionaryBytes = 2; }
            else if (dictionaryIdFlag == 3) { dictionaryBytes = 4; }
            if (offset + dictionaryBytes > count) { return false; }
            for (SizeType i = 0; i < dictionaryBytes; ++i)
            {
                info.DictionaryId |= static_cast<UInt32>(data[offset + i]) << (i * 8);
            }
            offset += dictionaryBytes;
            const SizeType contentBytes = frameContentSizeFlag == 0 ? (info.SingleSegment ? 1 : 0)
                : (frameContentSizeFlag == 1 ? 2 : (frameContentSizeFlag == 2 ? 4 : 8));
            if (offset + contentBytes > count) { return false; }
            for (SizeType i = 0; i < contentBytes; ++i)
            {
                info.ContentSize |= static_cast<UInt64>(data[offset + i]) << (i * 8);
            }
            if (contentBytes == 2) { info.ContentSize += 256; }
            offset += contentBytes;
            if (info.SingleSegment) { info.WindowSize = info.ContentSize; }
            info.HeaderSize = offset;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_ZSTDFRAME_H
