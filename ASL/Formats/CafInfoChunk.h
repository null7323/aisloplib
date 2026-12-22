// ASL/Formats/CafInfoChunk.h
// CAF 容器的 desc 块
#ifndef ASL_FORMATS_CAFINFOCHUNK_H
#define ASL_FORMATS_CAFINFOCHUNK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CAF desc 块字段。</summary>
    struct CafInfoChunkInfo
    {
        /// <summary>采样率（每秒帧数，大端 Float64）。</summary>
        Float64 SampleRate = 0.0;
        /// <summary>格式标识四字符码（如 lpcm、aac）。</summary>
        String FormatId;
        /// <summary>每声道位数（0 表示非 PCM）。</summary>
        UInt32 BitsPerChannel = 0;
        /// <summary>每包帧数（0 表示可变）。</summary>
        UInt32 FramesPerPacket = 0;
        /// <summary>声道数。</summary>
        UInt32 Channels = 0;
    };

    /// <summary>CAF 文件头与 desc 块解析器。</summary>
    /// <remarks>
    /// 文件头 8 字节：'caff' 加 16 位版本、16 位标志。随后每个块是 4 字节类型加 8 字节
    /// 大端长度。desc 块负载 32 字节：采样率(Float64 大端)、格式标识、格式标志、
    /// 每包字节数、每包帧数、声道数、每声道位数。本类要求缓冲至少 52 字节且首个块
    /// 必须是 desc。
    /// </remarks>
    class CafInfoChunk final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CafInfoChunk() = delete;

        /// <summary>解析文件头与 desc 块。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>caff 头与 desc 块均匹配返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, CafInfoChunkInfo& info)
        {
            info = CafInfoChunkInfo();
            if (data == nullptr || length < 52) { return false; }
            if (data[0] != 'c' || data[1] != 'a' || data[2] != 'f' || data[3] != 'f') { return false; }
            if (data[8] != 'd' || data[9] != 'e' || data[10] != 's' || data[11] != 'c') { return false; }
            String format;
            for (SizeType index = 28; index < 32; ++index)
            {
                format.PushBack(static_cast<char>(data[index]));
            }
            info.SampleRate = ReadFloat64Big(data + 20);
            info.FormatId = std::move(format);
            info.FramesPerPacket = Read32Big(data + 40);
            info.Channels = Read32Big(data + 44);
            info.BitsPerChannel = Read32Big(data + 48);
            return true;
        }

        /// <summary>读取头部记录的格式版本号。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>版本号；缓冲不足返回 0。</returns>
        [[nodiscard]] static UInt16 FormatVersion(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 8) { return 0; }
            return static_cast<UInt16>((static_cast<UInt16>(data[4]) << 8) | data[5]);
        }

        /// <summary>判断是否为线性 PCM 格式。</summary>
        /// <param name="info">desc 字段。</param>
        /// <returns>格式标识为 lpcm 且位深非 0 返回 true。</returns>
        [[nodiscard]] static bool IsLinearPcm(const CafInfoChunkInfo& info) noexcept
        {
            return info.FormatId == String("lpcm") && info.BitsPerChannel != 0;
        }

    private:
        /// <summary>读取大端 32 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 Read32Big(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16)
                 | (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }

        /// <summary>读取大端 IEEE-754 双精度值。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static Float64 ReadFloat64Big(const Byte* data) noexcept
        {
            UInt64 bits = 0;
            for (SizeType index = 0; index < 8; ++index)
            {
                bits = (bits << 8) | data[index];
            }
            Float64 value = 0.0;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }
    };
}
#endif  // ASL_FORMATS_CAFINFOCHUNK_H
