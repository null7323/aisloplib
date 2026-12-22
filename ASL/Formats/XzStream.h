// ASL/Formats/XzStream.h
// XZ 流头
#ifndef ASL_FORMATS_XZSTREAM_H
#define ASL_FORMATS_XZSTREAM_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>XZ 流头信息。</summary>
    struct XzStreamInfo
    {
        /// <summary>魔数是否正确。</summary>
        bool HasMagic = false;
        /// <summary>流标志（校验类型等高 4 位）。</summary>
        UInt8 StreamFlags = 0;
        /// <summary>校验类型（0 无、1 CRC32、4 CRC64、10 SHA-256）。</summary>
        UInt8 CheckType = 0;
        /// <summary>流头 CRC32 是否校验通过。</summary>
        bool HeaderCrcValid = false;
        /// <summary>数据起始偏移（含头 CRC 后）。</summary>
        SizeType DataOffset = 0;
    };

    /// <summary>XZ 流头解析器。</summary>
    class XzStream final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XzStream() = delete;
        /// <summary>解析 XZ 流头（魔数 + 流标志 + CRC32）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>魔数正确返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, XzStreamInfo& info) noexcept
        {
            info = XzStreamInfo();
            if (data == nullptr || count < 12) { return false; }
            static const Byte kMagic[6] = {0xFD, 0x37, 0x7A, 0x58, 0x5A, 0x00};
            for (SizeType i = 0; i < 6; ++i)
            {
                if (data[i] != kMagic[i]) { return false; }
            }
            info.HasMagic = true;
            info.StreamFlags = data[6];
            info.CheckType = static_cast<UInt8>(info.StreamFlags & 0x0F);
            const UInt32 stored = static_cast<UInt32>(data[8]) | (static_cast<UInt32>(data[9]) << 8)
                | (static_cast<UInt32>(data[10]) << 16) | (static_cast<UInt32>(data[11]) << 24);
            info.HeaderCrcValid = stored == Crc32(data + 6, 2, 0);
            info.DataOffset = 12;
            return true;
        }
        /// <summary>判断缓冲是否以 XZ 魔数开头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>是 XZ 返回 true。</returns>
        [[nodiscard]] static bool IsXz(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 6) { return false; }
            return data[0] == 0xFD && data[1] == 0x37 && data[2] == 0x7A
                && data[3] == 0x58 && data[4] == 0x5A && data[5] == 0x00;
        }
    private:
        /// <summary>CRC-32（IEEE）增量计算。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="initial">初始值。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const Byte* data, SizeType count, UInt32 initial) noexcept
        {
            UInt32 crc = initial ^ 0xFFFFFFFFu;
            for (SizeType i = 0; i < count; ++i)
            {
                crc ^= data[i];
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }
    };
}
#endif  // ASL_FORMATS_XZSTREAM_H
