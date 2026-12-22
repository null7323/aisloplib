// ASL/Formats/GptHeader.h
// GPT 头与分区项
#ifndef ASL_FORMATS_GPTHEADER_H
#define ASL_FORMATS_GPTHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>GUID（混合端序）。</summary>
    struct GptGuid
    {
        /// <summary>前三个字段按小端存放的 8 字节原始值。</summary>
        Byte Bytes[16] = {};

        /// <summary>格式化为 8-4-4-4-12 文本。</summary>
        /// <returns>GUID 文本。</returns>
        [[nodiscard]] String ToText() const
        {
            static const char* kHex = "0123456789ABCDEF";
            String text;
            for (SizeType i = 0; i < 16; ++i)
            {
                if (i == 4 || i == 6 || i == 8 || i == 10) { text.PushBack('-'); }
                text.PushBack(kHex[Bytes[i] >> 4]);
                text.PushBack(kHex[Bytes[i] & 0x0F]);
            }
            return text;
        }

        /// <summary>是否为空 GUID。</summary>
        /// <returns>全零返回 true。</returns>
        [[nodiscard]] bool IsZero() const noexcept
        {
            for (SizeType i = 0; i < 16; ++i)
            {
                if (Bytes[i] != 0) { return false; }
            }
            return true;
        }
    };

    /// <summary>GPT 头摘要。</summary>
    struct GptHeader
    {
        /// <summary>签名是否为 "EFI PART"。</summary>
        bool HasSignature = false;
        /// <summary>修订版本。</summary>
        UInt32 Revision = 0;
        /// <summary>头大小。</summary>
        UInt32 HeaderSize = 0;
        /// <summary>分区项起始 LBA。</summary>
        UInt64 PartitionEntryLba = 0;
        /// <summary>分区项个数。</summary>
        UInt32 PartitionEntryCount = 0;
        /// <summary>单个分区项大小。</summary>
        UInt32 PartitionEntrySize = 0;
        /// <summary>磁盘 GUID。</summary>
        GptGuid DiskGuid;

        /// <summary>分区项表总字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] UInt64 EntryTableBytes() const noexcept
        {
            return static_cast<UInt64>(PartitionEntryCount) * PartitionEntrySize;
        }
    };

    /// <summary>GPT 头解析器。</summary>
    class GptHeaderCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GptHeaderCodec() = delete;
        /// <summary>解析 offset 处的 GPT 头（通常为 512 或 4096）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">头偏移。</param>
        /// <param name="header">输出摘要。</param>
        /// <returns>签名匹配返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, SizeType offset, GptHeader& header) noexcept
        {
            header = GptHeader();
            if (data == nullptr || offset + 92 > count) { return false; }
            const Byte* p = data + offset;
            static const Byte kSignature[8] = {'E', 'F', 'I', ' ', 'P', 'A', 'R', 'T'};
            for (SizeType i = 0; i < 8; ++i)
            {
                if (p[i] != kSignature[i]) { return false; }
            }
            header.HasSignature = true;
            header.Revision = Read32(p + 8);
            header.HeaderSize = Read32(p + 12);
            header.PartitionEntryLba = Read64(p + 72);
            header.PartitionEntryCount = Read32(p + 80);
            header.PartitionEntrySize = Read32(p + 84);
            for (SizeType i = 0; i < 16; ++i) { header.DiskGuid.Bytes[i] = p[56 + i]; }
            return true;
        }
        /// <summary>在 GPT 头之后按固定步长查找偏移（如备份头）。</summary>
        /// <param name="offset">主头偏移。</param>
        /// <param name="sectorSize">扇区大小。</param>
        /// <param name="fromEnd">是否从头向尾部移动。</param>
        /// <returns>建议的搜索偏移。</returns>
        [[nodiscard]] static SizeType NextProbe(SizeType offset, SizeType sectorSize,
                                                bool fromEnd) noexcept
        {
            if (sectorSize == 0) { return offset; }
            if (fromEnd) { return offset + sectorSize; }
            return offset > sectorSize ? offset - sectorSize : 0;
        }
    private:
        /// <summary>读 32 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
        }
        /// <summary>读 64 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt64 Read64(const Byte* source) noexcept
        {
            UInt64 value = 0;
            for (int i = 7; i >= 0; --i) { value = (value << 8) | source[i]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_GPTHEADER_H
