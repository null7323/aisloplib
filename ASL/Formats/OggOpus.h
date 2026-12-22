// ASL/Formats/OggOpus.h
// Ogg Opus 头（OpusHead / OpusTags）
#ifndef ASL_FORMATS_OGGOPUS_H
#define ASL_FORMATS_OGGOPUS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>OpusHead 信息。</summary>
    struct OpusHead
    {
        /// <summary>版本号。</summary>
        UInt8 Version = 0;
        /// <summary>声道数。</summary>
        UInt8 Channels = 0;
        /// <summary>预跳过样本数。</summary>
        UInt16 PreSkip = 0;
        /// <summary>原始采样率。</summary>
        UInt32 InputSampleRate = 0;
        /// <summary>输出增益（Q7.8 定点，需除以 256）。</summary>
        Int16 OutputGain = 0;
        /// <summary>声道映射族。</summary>
        UInt8 MappingFamily = 0;
    };

    /// <summary>Ogg Opus 解析器。</summary>
    class OggOpus final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OggOpus() = delete;
        /// <summary>解析 Ogg 页并读取 Opus 头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="head">输出 OpusHead。</param>
        /// <param name="tagsOffset">输出 OpusTags 负载偏移。</param>
        /// <param name="tagsSize">输出 OpusTags 负载长度。</param>
        /// <returns>找到 OpusHead 返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, OpusHead& head, SizeType& tagsOffset,
                          SizeType& tagsSize) noexcept
        {
            head = OpusHead();
            tagsOffset = 0;
            tagsSize = 0;
            if (data == nullptr || count < 28) { return false; }
            if (!(data[0] == 'O' && data[1] == 'g' && data[2] == 'g' && data[3] == 'S')) { return false; }
            const UInt8 pageSegments = data[26];
            if (28 + static_cast<SizeType>(pageSegments) > count) { return false; }
            SizeType payloadSize = 0;
            for (SizeType i = 0; i < pageSegments; ++i) { payloadSize += data[27 + i]; }
            const SizeType payloadOffset = 27 + pageSegments;
            if (payloadOffset + payloadSize > count || payloadSize < 19) { return false; }
            const Byte* payload = data + payloadOffset;
            if (!(payload[0] == 'O' && payload[1] == 'p' && payload[2] == 'u' && payload[3] == 's'
                  && payload[4] == 'H' && payload[5] == 'e' && payload[6] == 'a' && payload[7] == 'd'))
            {
                return false;
            }
            head.Version = payload[8];
            head.Channels = payload[9];
            head.PreSkip = static_cast<UInt16>(payload[10] | (payload[11] << 8));
            head.InputSampleRate = static_cast<UInt32>(payload[12]) | (static_cast<UInt32>(payload[13]) << 8)
                | (static_cast<UInt32>(payload[14]) << 16) | (static_cast<UInt32>(payload[15]) << 24);
            head.OutputGain = static_cast<Int16>(payload[16] | (payload[17] << 8));
            head.MappingFamily = payload[18];
            SizeType next = payloadOffset + payloadSize;
            if (next + 8 <= count && data[next] == 'O' && data[next + 1] == 'p'
                && data[next + 2] == 'u' && data[next + 3] == 's'
                && data[next + 4] == 'T' && data[next + 5] == 'a'
                && data[next + 6] == 'g' && data[next + 7] == 's')
            {
                tagsOffset = next;
                tagsSize = payloadSize;
            }
            return true;
        }
        /// <summary>输出增益（线性倍数）。</summary>
        /// <param name="head">OpusHead。</param>
        /// <returns>增益倍数。</returns>
        [[nodiscard]] static double GainFactor(const OpusHead& head) noexcept
        {
            double factor = 1.0;
            const double base = 10.0;
            double exponent = static_cast<double>(head.OutputGain) / (20.0 * 256.0);
            // 用平方反复折半实现 10^exponent。
            bool inverse = exponent < 0.0;
            if (inverse) { exponent = -exponent; }
            double step = base;
            double power = exponent;
            int guard = 0;
            while (power > 0.0 && guard < 32)
            {
                if (power >= 1.0)
                {
                    factor *= step;
                    power -= 1.0;
                }
                else
                {
                    step *= step;
                    power *= 2.0;
                }
                ++guard;
            }
            return inverse ? 1.0 / factor : factor;
        }
    };
}
#endif  // ASL_FORMATS_OGGOPUS_H
