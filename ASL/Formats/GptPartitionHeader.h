// ASL/Formats/GptPartitionHeader.h
// GPT 分区表头解析
#ifndef ASL_FORMATS_GPTPARTITIONHEADER_H
#define ASL_FORMATS_GPTPARTITIONHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>GPT 分区表头解析工具。</summary>
    class GptPartitionHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GptPartitionHeader() = delete;
        /// <summary>GPT 头信息。</summary>
        struct Info
        {
            /// <summary>修订版本。</summary>
            UInt32 Revision = 0;
            /// <summary>头长度。</summary>
            UInt32 HeaderSize = 0;
            /// <summary>当前 LBA。</summary>
            UInt64 CurrentLba = 0;
            /// <summary>备份 LBA。</summary>
            UInt64 BackupLba = 0;
            /// <summary>首个可用 LBA。</summary>
            UInt64 FirstUsableLba = 0;
            /// <summary>最后可用 LBA。</summary>
            UInt64 LastUsableLba = 0;
            /// <summary>分区项数组 LBA。</summary>
            UInt64 PartitionEntryLba = 0;
            /// <summary>分区项数量。</summary>
            UInt32 PartitionEntryCount = 0;
            /// <summary>单项字节数。</summary>
            UInt32 PartitionEntrySize = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回签名视图。</summary>
        /// <returns>签名 "EFI PART"。</returns>
        [[nodiscard]] static StringView Signature() noexcept { return StringView("EFI PART"); }
        /// <summary>判断数据是否为 GPT 头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 92) { return false; }
            const StringView signature = Signature();
            for (SizeType i = 0; i < signature.Length(); ++i)
            {
                if (data[i] != static_cast<UInt8>(signature[i])) { return false; }
            }
            return true;
        }
        /// <summary>解析 GPT 头关键字段。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.Revision = Read32LE(data + 8);
            info.HeaderSize = Read32LE(data + 12);
            info.CurrentLba = Read64LE(data + 24);
            info.BackupLba = Read64LE(data + 32);
            info.FirstUsableLba = Read64LE(data + 40);
            info.LastUsableLba = Read64LE(data + 48);
            info.PartitionEntryLba = Read64LE(data + 72);
            info.PartitionEntryCount = Read32LE(data + 80);
            info.PartitionEntrySize = Read32LE(data + 84);
            info.Valid = true;
            return true;
        }
    private:
        /// <summary>读取小端 32 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 Read32LE(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }
        /// <summary>读取小端 64 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt64 Read64LE(const UInt8* data) noexcept
        {
            UInt64 value = 0;
            for (int i = 7; i >= 0; --i) { value = (value << 8) | data[i]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_GPTPARTITIONHEADER_H
