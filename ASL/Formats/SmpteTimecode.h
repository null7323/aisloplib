// ASL/Formats/SmpteTimecode.h
// SMPTE 时间码换算
#ifndef ASL_FORMATS_SMPTETIMECODE_H
#define ASL_FORMATS_SMPTETIMECODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SMPTE 时间码（HH:MM:SS:FF）。</summary>
    struct SmpteTimecode
    {
        /// <summary>小时。</summary>
        Int32 Hours = 0;
        /// <summary>分钟。</summary>
        Int32 Minutes = 0;
        /// <summary>秒。</summary>
        Int32 Seconds = 0;
        /// <summary>帧。</summary>
        Int32 Frames = 0;
        /// <summary>是否 drop-frame（';' 分隔）。</summary>
        bool DropFrame = false;

        /// <summary>解析时间码。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出时间码。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, SmpteTimecode& value)
        {
            value = SmpteTimecode();
            const StringView body = text.Trim();
            if (body.Length() < 11) { return false; }
            const char* data = body.Data();
            Int32* targets[4] = {&value.Hours, &value.Minutes, &value.Seconds, &value.Frames};
            const SizeType offsets[4] = {0, 3, 6, 9};
            for (SizeType index = 0; index < 4; ++index)
            {
                if (!ReadFixed(data + offsets[index], 2, *targets[index])) { return false; }
            }
            if (data[2] != ':' || data[5] != ':') { return false; }
            if (data[8] == ';')
            {
                value.DropFrame = true;
            }
            else if (data[8] != ':')
            {
                return false;
            }
            return value.Minutes < 60 && value.Seconds < 60;
        }
        /// <summary>换算为帧数。</summary>
        /// <param name="framesPerSecond">帧率（如 24/25/30）。</param>
        /// <returns>总帧数。</returns>
        [[nodiscard]] Int64 ToFrames(Int32 framesPerSecond) const noexcept
        {
            const Int64 totalSeconds = static_cast<Int64>(Hours) * 3600
                + static_cast<Int64>(Minutes) * 60 + Seconds;
            return totalSeconds * framesPerSecond + Frames;
        }
        /// <summary>由帧数构造时间码。</summary>
        /// <param name="frames">总帧数。</param>
        /// <param name="framesPerSecond">帧率。</param>
        /// <param name="value">输出时间码。</param>
        /// <returns>成功返回 true。</returns>
        static bool FromFrames(Int64 frames, Int32 framesPerSecond, SmpteTimecode& value)
        {
            value = SmpteTimecode();
            if (frames < 0 || framesPerSecond <= 0) { return false; }
            value.Frames = static_cast<Int32>(frames % framesPerSecond);
            const Int64 totalSeconds = frames / framesPerSecond;
            value.Seconds = static_cast<Int32>(totalSeconds % 60);
            value.Minutes = static_cast<Int32>((totalSeconds / 60) % 60);
            value.Hours = static_cast<Int32>(totalSeconds / 3600);
            return true;
        }
    private:
        /// <summary>定长数字读取。</summary>
        /// <param name="source">源指针。</param>
        /// <param name="width">位数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadFixed(const char* source, SizeType width, Int32& value) noexcept
        {
            Int32 result = 0;
            for (SizeType index = 0; index < width; ++index)
            {
                const char ch = source[index];
                if (ch < '0' || ch > '9') { return false; }
                result = result * 10 + (ch - '0');
            }
            value = result;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_SMPTETIMECODE_H
