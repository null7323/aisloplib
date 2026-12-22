// ASL/Formats/Av1Sequence.h
// AV1 OBU 头
#ifndef ASL_FORMATS_AV1SEQUENCE_H
#define ASL_FORMATS_AV1SEQUENCE_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>AV1 OBU 头。</summary>
    struct Av1ObuHeader
    {
        /// <summary>OBU 类型（1 序列头、2 TD、3 帧头、4 tile group 等）。</summary>
        UInt8 Type = 0;
        /// <summary>是否有扩展头。</summary>
        bool HasExtension = false;
        /// <summary>是否有长度字段。</summary>
        bool HasSize = false;
        /// <summary>头长度（1 或 2 字节）。</summary>
        SizeType HeaderSize = 1;
    };

    /// <summary>AV1 OBU 头解析器。</summary>
    class Av1Sequence final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Av1Sequence() = delete;
        /// <summary>解析一个 OBU 头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="header">输出头。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseObu(const Byte* data, SizeType count, Av1ObuHeader& header) noexcept
        {
            header = Av1ObuHeader();
            if (data == nullptr || count < 1) { return false; }
            const Byte first = data[0];
            if ((first & 0x80u) != 0)
            {
                // forbidden bit 置位视为非法
                return false;
            }
            header.Type = static_cast<UInt8>((first >> 3) & 0x0Fu);
            header.HasExtension = (first & 0x04u) != 0;
            header.HasSize = (first & 0x02u) != 0;
            header.HeaderSize = header.HasExtension ? 2 : 1;
            if (header.HeaderSize > count) { return false; }
            return true;
        }
        /// <summary>是否为序列头 OBU。</summary>
        /// <param name="header">OBU 头。</param>
        /// <returns>是序列头返回 true。</returns>
        [[nodiscard]] static bool IsSequenceHeader(const Av1ObuHeader& header) noexcept
        {
            return header.Type == 1;
        }
        /// <summary>是否为帧 OBU。</summary>
        /// <param name="header">OBU 头。</param>
        /// <returns>是帧 OBU 返回 true。</returns>
        [[nodiscard]] static bool IsFrameObu(const Av1ObuHeader& header) noexcept
        {
            return header.Type == 3 || header.Type == 6;
        }
    };
}
#endif  // ASL_FORMATS_AV1SEQUENCE_H
