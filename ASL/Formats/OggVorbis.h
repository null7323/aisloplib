// ASL/Formats/OggVorbis.h
// Ogg Vorbis 标识头
#ifndef ASL_FORMATS_OGGVORBIS_H
#define ASL_FORMATS_OGGVORBIS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Vorbis 标识头信息。</summary>
    struct VorbisIdentification
    {
        /// <summary>是否找到标识头。</summary>
        bool Found = false;
        /// <summary>Vorbis 版本。</summary>
        UInt32 Version = 0;
        /// <summary>声道数。</summary>
        UInt8 Channels = 0;
        /// <summary>采样率。</summary>
        UInt32 SampleRate = 0;
        /// <summary>标称码率（bit/s）。</summary>
        Int32 NominalBitrate = 0;
    };

    /// <summary>Ogg Vorbis 解析器。</summary>
    class OggVorbis final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OggVorbis() = delete;
        /// <summary>从 Ogg 页中解析 Vorbis 标识头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>找到标识头返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, VorbisIdentification& info) noexcept
        {
            info = VorbisIdentification();
            if (data == nullptr || count < 28) { return false; }
            if (!(data[0] == 'O' && data[1] == 'g' && data[2] == 'g' && data[3] == 'S')) { return false; }
            const UInt8 segments = data[26];
            if (28 + static_cast<SizeType>(segments) > count) { return false; }
            SizeType payloadSize = 0;
            for (SizeType index = 0; index < segments; ++index) { payloadSize += data[27 + index]; }
            const SizeType payloadOffset = 27 + segments;
            if (payloadOffset + payloadSize > count || payloadSize < 30) { return false; }
            const Byte* payload = data + payloadOffset;
            if (payload[0] != 1) { return false; }
            if (!(payload[1] == 'v' && payload[2] == 'o' && payload[3] == 'r'
                  && payload[4] == 'b' && payload[5] == 'i' && payload[6] == 's'))
            {
                return false;
            }
            info.Found = true;
            info.Version = ReadLittleEndian32(payload + 7);
            info.Channels = payload[11];
            info.SampleRate = ReadLittleEndian32(payload + 12);
            info.NominalBitrate = static_cast<Int32>(ReadLittleEndian32(payload + 20));
            return true;
        }
        /// <summary>是否为 Vorbis 标识包。</summary>
        /// <param name="payload">包负载。</param>
        /// <param name="count">字节数。</param>
        /// <returns>是标识包返回 true。</returns>
        [[nodiscard]] static bool IsIdentification(const Byte* payload, SizeType count) noexcept
        {
            if (payload == nullptr || count < 7 || payload[0] != 1) { return false; }
            return payload[1] == 'v' && payload[2] == 'o' && payload[3] == 'r'
                && payload[4] == 'b' && payload[5] == 'i' && payload[6] == 's';
        }
    private:
        /// <summary>读 32 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 ReadLittleEndian32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_OGGVORBIS_H
