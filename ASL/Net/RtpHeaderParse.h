// ASL/Net/RtpHeaderParse.h
// RTP 固定头解析工具
#ifndef ASL_NET_RTPHEADERPARSE_H
#define ASL_NET_RTPHEADERPARSE_H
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
    /// <summary>RTP 固定头解析工具。</summary>
    class RtpHeaderParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        RtpHeaderParse() = delete;

        /// <summary>解析 12 字节 RTP 固定头（含 CSRC 计数）。</summary>
        /// <param name="data">RTP 包起始字节。</param>
        /// <param name="version">输出版本号。</param>
        /// <param name="payloadType">输出负载类型。</param>
        /// <param name="sequence">输出序列号。</param>
        /// <param name="timestamp">输出时间戳。</param>
        /// <param name="ssrc">输出同步源。</param>
        /// <param name="headerSize">输出总头长。</param>
        /// <returns>头完整返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView data, UInt8& version, UInt8& payloadType, UInt16& sequence, UInt32& timestamp, UInt32& ssrc, SizeType& headerSize) noexcept
        {
            version = 0; payloadType = 0; sequence = 0; timestamp = 0; ssrc = 0; headerSize = 0;
            if (data.Length() < 12) { return false; }
            const UInt8 b0 = static_cast<UInt8>(data[0]), b1 = static_cast<UInt8>(data[1]);
            version = b0 >> 6;
            const SizeType csrcCount = b0 & 0x0Fu;
            headerSize = 12 + csrcCount * 4;
            if (data.Length() < headerSize) { return false; }
            payloadType = b1 & 0x7Fu;
            sequence = static_cast<UInt16>((static_cast<UInt8>(data[2]) << 8) | static_cast<UInt8>(data[3]));
            timestamp = 0;
            for (SizeType i = 4; i < 8; ++i) { timestamp = (timestamp << 8) | static_cast<UInt8>(data[i]); }
            ssrc = 0;
            for (SizeType i = 8; i < 12; ++i) { ssrc = (ssrc << 8) | static_cast<UInt8>(data[i]); }
            return true;
        }

        /// <summary>判断 RTP 版本号是否为 2。</summary>
        /// <param name="version">版本号。</param>
        /// <returns>版本 2 返回 true。</returns>
        [[nodiscard]] static bool IsVersion2(UInt8 version) noexcept
        {
            return version == 2;
        }

        /// <summary>从 RTP 固定头第二字节读取标记位。</summary>
        /// <param name="b1">固定头偏移 1 处字节。</param>
        /// <returns>标记位置位返回 true。</returns>
        [[nodiscard]] static bool IsMarker(UInt8 b1) noexcept
        {
            return (b1 & 0x80u) != 0;
        }

        /// <summary>计算考虑 16 位回绕的序列号增量。</summary>
        /// <param name="next">后一个序列号。</param>
        /// <param name="prev">前一个序列号。</param>
        /// <returns>无符号增量。</returns>
        [[nodiscard]] static UInt16 SequenceDelta(UInt16 next, UInt16 prev) noexcept
        {
            return static_cast<UInt16>(next - prev);
        }

        /// <summary>判断负载类型是否属于 0-34 静态保留范围。</summary>
        /// <param name="payloadType">7 位负载类型。</param>
        /// <returns>静态负载类型返回 true。</returns>
        [[nodiscard]] static bool IsPayloadTypeFixed(UInt8 payloadType) noexcept
        {
            return payloadType <= 34;
        }

    };
}
#endif  // ASL_NET_RTPHEADERPARSE_H
