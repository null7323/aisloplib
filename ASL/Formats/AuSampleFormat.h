// ASL/Formats/AuSampleFormat.h
// AU / SND 音频文件头
#ifndef ASL_FORMATS_AUSAMPLEFORMAT_H
#define ASL_FORMATS_AUSAMPLEFORMAT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>AU 文件头字段。</summary>
    struct AuSampleFormatInfo
    {
        /// <summary>音频数据起始偏移（字节）。</summary>
        UInt32 DataOffset = 0;
        /// <summary>音频数据字节数（0xFFFFFFFF 表示未知）。</summary>
        UInt32 DataLength = 0;
        /// <summary>编码编号（1=μ-law，2=8 位线性，3=16 位线性…）。</summary>
        UInt32 Encoding = 0;
        /// <summary>采样率（Hz）。</summary>
        UInt32 SampleRate = 0;
        /// <summary>声道数（AU 头未显式声明，按 1 处理）。</summary>
        UInt32 Channels = 1;
    };

    /// <summary>AU 文件头解析器。</summary>
    /// <remarks>
    /// 头部为 6 个大端 32 位字段：魔数 ".snd"（0x2E736E64）、数据偏移、数据长度、
    /// 编码、采样率、声道数，共 24 字节。编码 1~7 为标准定义，27 为 A-law。
    /// </remarks>
    class AuSampleFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AuSampleFormat() = delete;

        /// <summary>解析 AU 文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>魔数匹配且长度不小于 24 返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, AuSampleFormatInfo& info) noexcept
        {
            info = AuSampleFormatInfo();
            if (data == nullptr || length < 24) { return false; }
            if (data[0] != '.' || data[1] != 's' || data[2] != 'n' || data[3] != 'd') { return false; }
            info.DataOffset = Read32Big(data + 4);
            info.DataLength = Read32Big(data + 8);
            info.Encoding = Read32Big(data + 12);
            info.SampleRate = Read32Big(data + 16);
            info.Channels = 1;
            return IsValidEncoding(info.Encoding) && info.SampleRate != 0;
        }

        /// <summary>判断编码编号是否在标准范围内。</summary>
        /// <param name="encoding">编码编号。</param>
        /// <returns>取值在 1~27 之间返回 true。</returns>
        [[nodiscard]] static bool IsValidEncoding(UInt32 encoding) noexcept
        {
            return encoding >= 1 && encoding <= 27;
        }

        /// <summary>按编码编号推断每样本位数。</summary>
        /// <param name="encoding">编码编号。</param>
        /// <returns>位深；未知编码返回 0。</returns>
        [[nodiscard]] static UInt32 BitsPerSample(UInt32 encoding) noexcept
        {
            switch (encoding)
            {
            case 1: case 2: case 27: return 8;
            case 3: return 16;
            case 4: case 5: return 24;
            case 6: case 7: return 32;
            default: return 0;
            }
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
    };
}
#endif  // ASL_FORMATS_AUSAMPLEFORMAT_H
