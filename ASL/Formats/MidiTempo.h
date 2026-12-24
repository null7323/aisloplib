// ASL/Formats/MidiTempo.h
// MIDI 速度事件
#ifndef ASL_FORMATS_MIDITEMPO_H
#define ASL_FORMATS_MIDITEMPO_H
#include "../Core/Types.h"
#include "../Collections/List.h"
namespace ASL::Formats
{
    /// <summary>MIDI 速度事件（FF 51 03 tttttt）。</summary>
    struct MidiTempoEvent
    {
        /// <summary>事件在数据中的偏移。</summary>
        SizeType Offset = 0;
        /// <summary>每四分音符微秒数。</summary>
        UInt32 MicrosecondsPerQuarter = 0;

        /// <summary>每分钟拍数（BPM）。</summary>
        /// <returns>BPM；非法值返回 0。</returns>
        [[nodiscard]] double BeatsPerMinute() const noexcept
        {
            if (MicrosecondsPerQuarter == 0) { return 0.0; }
            return 60000000.0 / static_cast<double>(MicrosecondsPerQuarter);
        }
    };

    /// <summary>MIDI 速度事件扫描器。</summary>
    class MidiTempo final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MidiTempo() = delete;
        /// <summary>扫描所有速度元事件。</summary>
        /// <param name="data">MIDI 数据（可含任意段）。</param>
        /// <param name="count">字节数。</param>
        /// <param name="events">输出事件（先清空）。</param>
        /// <returns>事件个数。</returns>
        static SizeType Scan(const Byte* data, SizeType count, Collections::List<MidiTempoEvent>& events)
        {
            events.Clear();
            events.Reserve(count);
            if (data == nullptr || count < 6) { return 0; }
            for (SizeType index = 0; index + 6 <= count; ++index)
            {
                if (data[index] != 0xFF || data[index + 1] != 0x51 || data[index + 2] != 0x03)
                {
                    continue;
                }
                MidiTempoEvent event;
                event.Offset = index;
                event.MicrosecondsPerQuarter = (static_cast<UInt32>(data[index + 3]) << 16)
                    | (static_cast<UInt32>(data[index + 4]) << 8)
                    | static_cast<UInt32>(data[index + 5]);
                events.PushBack(event);
                index += 5;
            }
            return events.Count();
        }
        /// <summary>由 BPM 求每四分音符微秒数。</summary>
        /// <param name="beatsPerMinute">BPM。</param>
        /// <returns>微秒数；非法返回 0。</returns>
        [[nodiscard]] static UInt32 MicrosecondsFromBpm(double beatsPerMinute) noexcept
        {
            if (!(beatsPerMinute > 0.0)) { return 0; }
            const double value = 60000000.0 / beatsPerMinute;
            if (value > 16777215.0) { return 16777215u; }
            return static_cast<UInt32>(value);
        }
        /// <summary>编码一个速度事件到缓冲。</summary>
        /// <param name="microseconds">每四分音符微秒数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>写入字节数（6）；容量不足返回 0。</returns>
        static SizeType Write(UInt32 microseconds, Byte* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity < 6) { return 0; }
            output[0] = 0xFF;
            output[1] = 0x51;
            output[2] = 0x03;
            output[3] = static_cast<Byte>((microseconds >> 16) & 0xFF);
            output[4] = static_cast<Byte>((microseconds >> 8) & 0xFF);
            output[5] = static_cast<Byte>(microseconds & 0xFF);
            return 6;
        }
    };
}
#endif  // ASL_FORMATS_MIDITEMPO_H
