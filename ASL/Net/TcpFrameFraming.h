// ASL/Net/TcpFrameFraming.h
// 长度前缀 TCP 帧编解码工具
#ifndef ASL_NET_TCPFRAMEFRAMING_H
#define ASL_NET_TCPFRAMEFRAMING_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>长度前缀 TCP 帧编解码工具。</summary>
    class TcpFrameFraming final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        TcpFrameFraming() = delete;

        /// <summary>将负载编码为 4 字节大端长度前缀加负载的帧。</summary>
        /// <param name="payload">帧负载。</param>
        /// <returns>完整帧字节串。</returns>
        [[nodiscard]] static String Encode(StringView payload) noexcept
        {
            String frame;
            const UInt32 len = static_cast<UInt32>(payload.Length());
            frame.PushBack(static_cast<char>((len >> 24) & 0xFFu));
            frame.PushBack(static_cast<char>((len >> 16) & 0xFFu));
            frame.PushBack(static_cast<char>((len >> 8) & 0xFFu));
            frame.PushBack(static_cast<char>(len & 0xFFu));
            frame.Append(payload);
            return frame;
        }

        /// <summary>从接收缓冲尝试解析一帧。</summary>
        /// <param name="buffer">累计接收字节。</param>
        /// <param name="payload">输出负载视图。</param>
        /// <param name="consumed">输出已消费字节数。</param>
        /// <returns>完整帧可用返回 true；数据不足返回 false。</returns>
        [[nodiscard]] static bool TryDecode(StringView buffer, StringView& payload, SizeType& consumed) noexcept
        {
            payload = StringView(); consumed = 0;
            if (buffer.Length() < 4) { return false; }
            UInt32 len = 0;
            for (SizeType i = 0; i < 4; ++i) { len = (len << 8) | static_cast<UInt32>(static_cast<unsigned char>(buffer[i])); }
            if (buffer.Length() < 4 + static_cast<SizeType>(len)) { return false; }
            payload = buffer.SubView(4, len);
            consumed = 4 + static_cast<SizeType>(len);
            return true;
        }

        /// <summary>读取帧头中声明的负载长度。</summary>
        /// <param name="buffer">至少含 4 字节帧头的缓冲。</param>
        /// <returns>负载长度；不足 4 字节返回 0。</returns>
        [[nodiscard]] static UInt32 ReadLength(StringView buffer) noexcept
        {
            if (buffer.Length() < 4) { return 0; }
            UInt32 len = 0;
            for (SizeType i = 0; i < 4; ++i) { len = (len << 8) | static_cast<UInt32>(static_cast<unsigned char>(buffer[i])); }
            return len;
        }

        /// <summary>判断帧长度是否低于最大帧限制。</summary>
        /// <param name="length">声明的帧负载长度。</param>
        /// <param name="maxFrameBytes">允许的最大字节数。</param>
        /// <returns>未超限返回 true。</returns>
        [[nodiscard]] static bool IsWithinLimit(UInt32 length, UInt32 maxFrameBytes) noexcept
        {
            return length <= maxFrameBytes;
        }

        /// <summary>统计缓冲中可立即解析的完整帧数（不越界）。</summary>
        /// <param name="buffer">接收缓冲。</param>
        /// <returns>完整帧数量。</returns>
        [[nodiscard]] static SizeType CountCompleteFrames(StringView buffer) noexcept
        {
            SizeType offset = 0, count = 0;
            while (offset + 4 <= buffer.Length())
            {
                const UInt32 len = ReadLength(buffer.SubView(offset));
                const SizeType need = 4 + static_cast<SizeType>(len);
                if (need < 4 || offset + need > buffer.Length()) { break; }
                offset += need;
                ++count;
            }
            return count;
        }

    };
}
#endif  // ASL_NET_TCPFRAMEFRAMING_H
