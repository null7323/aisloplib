// ASL/Formats/Vp9Frame.h
// VP9 未压缩帧头
#ifndef ASL_FORMATS_VP9FRAME_H
#define ASL_FORMATS_VP9FRAME_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>VP9 帧标记与帧类型。</summary>
    struct Vp9FrameInfo
    {
        /// <summary>帧标记（0x2，2 位）。</summary>
        UInt8 FrameMarker = 0;
        /// <summary>profile（0-3）。</summary>
        UInt8 Profile = 0;
        /// <summary>是否关键帧。</summary>
        bool KeyFrame = false;
        /// <summary>是否显示帧。</summary>
        bool ShowFrame = false;
        /// <summary>是否错误隐藏帧。</summary>
        bool ErrorResilient = false;
        /// <summary>帧头长度（字节，至少 1）。</summary>
        SizeType HeaderSize = 1;
    };

    /// <summary>VP9 帧头解析器。</summary>
    class Vp9Frame final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Vp9Frame() = delete;
        /// <summary>解析帧头首字节（及 profile 位）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>帧标记正确返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, Vp9FrameInfo& info) noexcept
        {
            info = Vp9FrameInfo();
            if (data == nullptr || count < 1) { return false; }
            const Byte first = data[0];
            info.FrameMarker = static_cast<UInt8>((first >> 6) & 0x03u);
            if (info.FrameMarker != 0x02u) { return false; }
            info.Profile = static_cast<UInt8>(first & 0x03u);
            info.ShowFrame = (first & 0x10u) != 0;
            info.ErrorResilient = (first & 0x08u) != 0;
            info.KeyFrame = (first & 0x04u) == 0;
            SizeType headerSize = 1;
            if (info.Profile >= 2)
            {
                if (count < 2) { return false; }
                headerSize = 2;
            }
            if (info.KeyFrame)
            {
                // 关键帧含同步码 0x49 0x83 0x42
                if (headerSize + 3 > count) { return false; }
                if (data[headerSize] != 0x49 || data[headerSize + 1] != 0x83
                    || data[headerSize + 2] != 0x42)
                {
                    return false;
                }
                headerSize += 3;
            }
            info.HeaderSize = headerSize;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_VP9FRAME_H
