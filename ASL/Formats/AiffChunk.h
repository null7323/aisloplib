// ASL/Formats/AiffChunk.h
// AIFF 表单与块
#ifndef ASL_FORMATS_AIFFCHUNK_H
#define ASL_FORMATS_AIFFCHUNK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>AIFF 表单头。</summary>
    struct AiffFormHeader
    {
        /// <summary>是否命中 FORM 标识。</summary>
        bool HasForm = false;
        /// <summary>表单长度（大端）。</summary>
        UInt32 FormSize = 0;
        /// <summary>表单类型（AIFF / AIFC）。</summary>
        String FormType;
    };

    /// <summary>AIFF 子块。</summary>
    struct AiffChunk
    {
        /// <summary>块标识（COMM / SSND ...）。</summary>
        String Id;
        /// <summary>块体长度（大端）。</summary>
        UInt32 Size = 0;
        /// <summary>块体起始偏移。</summary>
        SizeType DataOffset = 0;
        /// <summary>下一个块的偏移（已按偶数字节对齐）。</summary>
        SizeType NextOffset = 0;
    };

    /// <summary>AIFF 块解析器。</summary>
    /// <remarks>
    /// 与 RIFF 结构相似但全部为大端：FORM + 长度 + 类型，之后是
    /// "块标识 + 长度 + 块体"，长度为奇数时补一个填充字节。
    /// 大端读取让同一个切分逻辑可以直接复用到 AIFC。
    /// </remarks>
    class AiffChunkParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AiffChunkParser() = delete;
        /// <summary>解析 FORM 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseHeader(const Byte* data, SizeType length, AiffFormHeader& header)
        {
            if (data == nullptr || length < 12) { return false; }
            if (data[0] != 'F' || data[1] != 'O' || data[2] != 'R' || data[3] != 'M')
            {
                return false;
            }
            AiffFormHeader result;
            result.HasForm = true;
            result.FormSize = ReadUInt32(data + 4);
            for (SizeType index = 8; index < 12; ++index)
            {
                result.FormType.PushBack(static_cast<char>(data[index]));
            }
            header = std::move(result);
            return true;
        }
        /// <summary>在给定偏移处解析子块。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">子块起点。</param>
        /// <param name="chunk">输出子块。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseChunk(const Byte* data, SizeType length, SizeType offset,
                               AiffChunk& chunk)
        {
            if (data == nullptr || offset + 8 > length) { return false; }
            AiffChunk result;
            for (SizeType index = 0; index < 4; ++index)
            {
                const Byte value = data[offset + index];
                if (value < 0x20 || value > 0x7E) { return false; }
                result.Id.PushBack(static_cast<char>(value));
            }
            result.Size = ReadUInt32(data + offset + 4);
            result.DataOffset = offset + 8;
            const SizeType padded = result.Size + (result.Size & 1u);
            result.NextOffset = result.DataOffset + padded;
            chunk = std::move(result);
            return true;
        }
    private:
        /// <summary>读取大端 32 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadUInt32(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }
    };
}
#endif  // ASL_FORMATS_AIFFCHUNK_H
