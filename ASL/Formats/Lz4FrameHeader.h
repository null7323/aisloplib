// ASL/Formats/Lz4FrameHeader.h
// LZ4 帧头
#ifndef ASL_FORMATS_LZ4FRAMEHEADER_H
#define ASL_FORMATS_LZ4FRAMEHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>LZ4 帧头摘要。</summary>
    struct Lz4FrameHeader
    {
        /// <summary>是否命中 04 22 4D 18 魔数。</summary>
        bool HasMagic = false;
        /// <summary>格式版本（应为 1）。</summary>
        UInt8 Version = 0;
        /// <summary>块之间是否相互独立。</summary>
        bool BlockIndependent = false;
        /// <summary>是否带块校验和。</summary>
        bool HasBlockChecksum = false;
        /// <summary>是否声明内容大小。</summary>
        bool HasContentSize = false;
        /// <summary>是否带内容校验和。</summary>
        bool HasContentChecksum = false;
        /// <summary>内容大小（仅在声明时有效）。</summary>
        UInt64 ContentSize = 0;
        /// <summary>最大块大小（字节）。</summary>
        UInt32 MaxBlockSize = 0;
        /// <summary>字典 ID；0 表示未使用。</summary>
        UInt32 DictionaryId = 0;
        /// <summary>帧头总字节数。</summary>
        SizeType HeaderSize = 0;
    };

    /// <summary>LZ4 帧头解析器。</summary>
    /// <remarks>
    /// 4 字节魔数之后是 FLG 与 BD 两个字节：FLG 低两位是版本（必须为 01），
    /// 依次还有块独立、块校验、内容大小、内容校验、字典 ID 等标志；
    /// BD 的高 4 位查表得到最大块大小。可选字段按标志顺序出现，
    /// 最后是头校验字节。
    /// </remarks>
    class Lz4FrameHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Lz4FrameHeaderParser() = delete;
        /// <summary>解析帧头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, Lz4FrameHeader& header)
        {
            if (data == nullptr || length < 7) { return false; }
            if (data[0] != 0x04 || data[1] != 0x22 || data[2] != 0x4D || data[3] != 0x18)
            {
                return false;
            }
            Lz4FrameHeader result;
            result.HasMagic = true;
            const UInt8 flags = data[4];
            result.Version = static_cast<UInt8>((flags >> 6) & 0x03u);
            result.BlockIndependent = (flags & 0x20u) != 0;
            result.HasBlockChecksum = (flags & 0x10u) != 0;
            result.HasContentSize = (flags & 0x08u) != 0;
            result.HasContentChecksum = (flags & 0x04u) != 0;
            ScoreBlockSize(data[5], result.MaxBlockSize);
            SizeType cursor = 6;
            if (result.HasContentSize)
            {
                if (cursor + 8 > length) { return false; }
                UInt64 size = 0;
                for (SizeType index = 0; index < 8; ++index)
                {
                    size |= static_cast<UInt64>(data[cursor + index]) << (index * 8);
                }
                result.ContentSize = size;
                cursor += 8;
            }
            if ((flags & 0x01u) != 0)
            {
                if (cursor + 4 > length) { return false; }
                result.DictionaryId = static_cast<UInt32>(data[cursor]) |
                                      (static_cast<UInt32>(data[cursor + 1]) << 8) |
                                      (static_cast<UInt32>(data[cursor + 2]) << 16) |
                                      (static_cast<UInt32>(data[cursor + 3]) << 24);
                cursor += 4;
            }
            ++cursor;
            if (cursor > length) { return false; }
            result.HeaderSize = cursor;
            header = std::move(result);
            return true;
        }
    private:
        /// <summary>按 BD 字节计算最大块大小。</summary>
        /// <param name="value">BD 字节。</param>
        /// <param name="blockSize">输出块大小。</param>
        static void ScoreBlockSize(UInt8 value, UInt32& blockSize) noexcept
        {
            switch ((value >> 4) & 0x07u)
            {
                case 4: blockSize = 64u * 1024u; break;
                case 5: blockSize = 256u * 1024u; break;
                case 6: blockSize = 1024u * 1024u; break;
                case 7: blockSize = 4u * 1024u * 1024u; break;
                default: blockSize = 0; break;
            }
        }
    };
}
#endif  // ASL_FORMATS_LZ4FRAMEHEADER_H
