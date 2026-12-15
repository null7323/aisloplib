#pragma once

/// <summary>
/// ASL/Net/Http/Http2Framing.h —— HTTP/2 帧层（framing layer）编解码静态门面。
/// </summary>
/// <remarks>
/// <para>
/// 为什么单独做"帧层"：RFC 9113 把协议分成两层——第四节定义 9 字节固定头 + 不透明
/// 载荷的帧层，第六节及以后定义流、流量控制与头部压缩语义。把帧层抽成无状态静态门面，
/// 让连接层（Socket / Channel）只负责字节流成帧，把流状态机留给上层组合；这也与本库
/// MqttCodec / Chunked 等"只做字节层"的既有模块风格一致。
/// </para>
/// <para>
/// 明确边界（留白）：本模块**不实现 HPACK**。HEADERS / PUSH_PROMISE / CONTINUATION
/// 的载荷里装的是 HPACK 压缩后的头部块（RFC 9113 §4.3，算法见 RFC 7541），其动态表
/// 与 Huffman 状态与帧层无关、复杂度也远超本模块职责，故此处只保证这些帧的"头 + 载荷
/// 字节"被正确成帧 / 拆解，载荷内容的压缩与解压留给上层。
/// </para>
/// <para>
/// 字节序：RFC 9113 §4.1 规定所有整数字段都是网络字节序（大端）。本文件全部用显式
/// 移位拼装 / 拆解，既不依赖主机字节序，也不会产生未对齐访问。
/// </para>
/// <para>
/// 命名：文件名 Http2Framing.h 描述"模块主题"，类名 Http2 是主题下的主门面，沿用本库
/// "文件名=模块"而类名更具体的惯例（如 Codec.h / MqttCodec.h 的关系）。
/// </para>
/// </remarks>

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"

#include <utility>
#include <vector>

namespace ASL::Net::Http
{
    /// <summary>HTTP/2 帧类型（9 字节头中的第 4 字节，RFC 9113 §4.1）。</summary>
    /// <remarks>
    /// Unknown=0xFF 不是 RFC 定义的值，是解码端的哨兵；RFC 9113 §4.1 要求忽略未知类型
    /// 的帧而非报错，提供该值便于上层据此分支处理。
    /// </remarks>
    enum class FrameType : UInt8
    {
        /// <summary>DATA（0x0），承载应用数据。</summary>
        Data = 0x0,
        /// <summary>HEADERS（0x1），承载 HPACK 压缩头部块（压缩/解压不在本模块）。</summary>
        Headers = 0x1,
        /// <summary>PRIORITY（0x2），表达流优先级。</summary>
        Priority = 0x2,
        /// <summary>RST_STREAM（0x3），立即终止一个流。</summary>
        RstStream = 0x3,
        /// <summary>SETTINGS（0x4），连接级配置参数。</summary>
        Settings = 0x4,
        /// <summary>PUSH_PROMISE（0x5），服务端推送承诺。</summary>
        PushPromise = 0x5,
        /// <summary>PING（0x6），连接存活探测与 RTT 测量。</summary>
        Ping = 0x6,
        /// <summary>GOAWAY（0x7），通知对端本端不再处理新流。</summary>
        GoAway = 0x7,
        /// <summary>WINDOW_UPDATE（0x8），基于窗口的流量控制。</summary>
        WindowUpdate = 0x8,
        /// <summary>CONTINUATION（0x9），延续一个未结束的头部块分片。</summary>
        Continuation = 0x9,
        /// <summary>未识别类型的哨兵值（0xFF，非 RFC 定义）。</summary>
        Unknown = 0xFF
    };

    /// <summary>帧标志位（9 字节头中的第 5 字节）。</summary>
    /// <remarks>
    /// EndStream 与 Ack 同为 0x1 是刻意的：RFC 9113 §4.1 规定 0x1 的语义随帧类型而变
    /// （DATA/HEADERS 表示 END_STREAM；SETTINGS/PING/WINDOW_UPDATE 表示 ACK）。
    /// 因此保留两个同值别名，让调用方按场景选用语义更清晰的名字。
    /// </remarks>
    enum class Flag : UInt8
    {
        /// <summary>0x1：DATA/HEADERS 的 END_STREAM，表明这是流上的最后一帧。</summary>
        EndStream = 0x1,
        /// <summary>0x1：SETTINGS/PING 的 ACK，表明确认对端配置/探测。</summary>
        Ack = 0x1,
        /// <summary>0x4：HEADERS/PUSH_PROMISE/CONTINUATION 的 END_HEADERS。</summary>
        EndHeaders = 0x4,
        /// <summary>0x8：帧带填充，载荷第一个字节是填充长度（RFC 9113 §4.2）。</summary>
        Padded = 0x8,
        /// <summary>0x20：HEADERS 帧优先，载荷开头带 5 字节优先级字段。</summary>
        Priority = 0x20
    };

    /// <summary>9 字节帧头的解码结果（RFC 9113 §4.1）。</summary>
    /// <remarks>
    /// Length 是 24 位无符号值（0..0xFFFFFF），用 UInt32 承载，合法性由 EncodeFrame /
    /// TryDecodeHeader 保证；StreamId 的最高 1 位是保留位，RFC 9113 §4.1 要求写入为 0、
    /// 读取时忽略，故 TryDecodeHeader 掩码 &amp; 0x7FFFFFFF 后再写入本字段。
    /// </remarks>
    struct FrameHeader final
    {
        /// <summary>31 位流标识符（保留位已屏蔽）。</summary>
        UInt32 StreamId = 0;
        /// <summary>帧类型；无法识别时保留原始字节值。</summary>
        FrameType Type = FrameType::Unknown;
        /// <summary>原始标志字节，按帧类型解释（见 Flag）。</summary>
        UInt8 Flags = 0;
        /// <summary>载荷长度，24 位（0..0xFFFFFF）。</summary>
        UInt32 Length = 0;
    };

    /// <summary>
    /// HTTP/2 帧层无状态静态门面：连接前言、通用成帧、SETTINGS / PING / WINDOW_UPDATE，
    /// 以及帧类型可读性输出。
    /// </summary>
    /// <remarks>全部方法静态、无成员，可在任意连接 / 线程上安全复用。</remarks>
    class Http2 final
    {
    public:
        /// <summary>默认最大帧尺寸 16384 字节（2^14，RFC 9113 §4.2 / §6.5.2）。</summary>
        static constexpr UInt32 DefaultMaxFrameSize = 16384;

        /// <summary>RFC 9113 §3.4 规定的客户端连接前言文本（固定 24 字节）。</summary>
        /// <returns>指向静态字面量的只读视图，生命周期为 static，不会悬垂。</returns>
        /// <remarks>
        /// 字节序列 50 52 49 20 2a 20 48 54 54 50 2f 32 2e 30 0d 0a 0d 0a 53 4d 0d 0a 0d 0a，
        /// 即 "PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n"。客户端必须先发完这 24 字节，再发任何帧。
        /// 这里用"指针 + 长度"重载而非 const char* 重载：后者要运行期计算长度，不是 constexpr；
        /// 显式传 24 才能在 constexpr 函数中构造视图并指向字面量本身。
        /// </remarks>
        [[nodiscard]] static constexpr StringView ClientConnectionPreface() noexcept
        {
            return StringView("PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n", 24);
        }

        /// <summary>按 RFC 9113 §4.1 组装一整帧：9 字节头 + 不透明载荷。</summary>
        /// <param name="type">帧类型。</param>
        /// <param name="flags">原始标志字节，由调用方按帧类型组合 Flag。</param>
        /// <param name="streamId">流 ID；最高保留位会被强制清零。</param>
        /// <param name="payload">载荷指针；length 为 0 时允许为 nullptr。</param>
        /// <param name="length">载荷字节数，必须不超过 0xFFFFFF（24 位上限）。</param>
        /// <returns>完整帧字节；length 越界时返回**空** List，绝不静默截断。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeFrame(
            FrameType type, UInt8 flags, UInt32 streamId,
            const Byte* payload, SizeType length)
        {
            Collections::List<Byte> frame;
            // 为什么先判越界：头部只有 24 位表示长度，截断会造出一个"声称长度更小"的
            // 语义错误帧；返回空让调用方立刻发现，而不是把错误推迟到对端解析（RFC 9113 §4.1）。
            if (length > 0xFFFFFFu)
            {
                return frame;
            }

            const UInt32 safeLength = static_cast<UInt32>(length);
            // 写时保留位必须为 0（RFC 9113 §4.1），顺手屏蔽以免调用方误传高位。
            const UInt32 safeStreamId = streamId & 0x7FFFFFFFu;

            frame.Reserve(9 + length);
            // 3 字节长度：大端，高字节在前。
            frame.Add(static_cast<Byte>((safeLength >> 16) & 0xFFu));
            frame.Add(static_cast<Byte>((safeLength >> 8) & 0xFFu));
            frame.Add(static_cast<Byte>(safeLength & 0xFFu));
            // 1 字节类型 + 1 字节标志。
            frame.Add(static_cast<Byte>(type));
            frame.Add(flags);
            // 4 字节流 ID：大端，保留位已清零。
            frame.Add(static_cast<Byte>((safeStreamId >> 24) & 0xFFu));
            frame.Add(static_cast<Byte>((safeStreamId >> 16) & 0xFFu));
            frame.Add(static_cast<Byte>((safeStreamId >> 8) & 0xFFu));
            frame.Add(static_cast<Byte>(safeStreamId & 0xFFu));

            if (length != 0 && payload != nullptr)
            {
                frame.AddRange(payload, length);
            }
            return frame;
        }

        /// <summary>从缓冲起始处解析 9 字节帧头（不做载荷完整性检查）。</summary>
        /// <param name="data">缓冲起始指针，可为 nullptr（此时失败）。</param>
        /// <param name="length">缓冲可读字节数；小于 9 即失败。</param>
        /// <param name="header">成功时写入解析出的帧头。</param>
        /// <param name="payloadOffset">成功时置为 9，指向载荷起点。</param>
        /// <returns>是否有足够的 9 字节并成功解析。</returns>
        /// <remarks>
        /// 只检查"头是否存在"，不检查 length 与剩余字节是否匹配——流式解析中载荷可能
        /// 分批到达，是否等待更多数据应交给上层。StreamId 读时忽略保留位（&amp; 0x7FFFFFFF）。
        /// </remarks>
        [[nodiscard]] static bool TryDecodeHeader(
            const Byte* data, SizeType length, FrameHeader& header,
            SizeType& payloadOffset) noexcept
        {
            if (data == nullptr || length < 9)
            {
                return false;
            }

            header.Length = (static_cast<UInt32>(data[0]) << 16) |
                            (static_cast<UInt32>(data[1]) << 8) |
                            static_cast<UInt32>(data[2]);
            header.Type = static_cast<FrameType>(data[3]);
            header.Flags = data[4];

            const UInt32 rawStreamId = (static_cast<UInt32>(data[5]) << 24) |
                                       (static_cast<UInt32>(data[6]) << 16) |
                                       (static_cast<UInt32>(data[7]) << 8) |
                                       static_cast<UInt32>(data[8]);
            header.StreamId = rawStreamId & 0x7FFFFFFFu;

            payloadOffset = 9;
            return true;
        }

        /// <summary>把 SETTINGS 参数表编码为帧载荷（每项 6 字节，RFC 9113 §6.5）。</summary>
        /// <param name="params">若干 (参数 ID, 值) 对。</param>
        /// <returns>可直接交给 EncodeFrame(FrameType::Settings, ...) 的载荷字节。</returns>
        /// <remarks>
        /// 每项：2 字节 ID（大端）+ 4 字节值（大端）。常见 ID：ENABLE_PUSH=2、
        /// MAX_CONCURRENT_STREAMS=3、INITIAL_WINDOW_SIZE=4、MAX_FRAME_SIZE=5。
        /// 本函数只管字节布局，不校验 ID 是否合法或值是否在其允许范围内（那是协商逻辑的事）。
        /// </remarks>
        [[nodiscard]] static Collections::List<Byte> EncodeSettings(
            const std::vector<std::pair<UInt16, UInt32>>& params)
        {
            Collections::List<Byte> payload;
            payload.Reserve(params.size() * 6);
            for (const auto& param : params)
            {
                const UInt16 id = param.first;
                const UInt32 value = param.second;
                payload.Add(static_cast<Byte>((id >> 8) & 0xFFu));
                payload.Add(static_cast<Byte>(id & 0xFFu));
                payload.Add(static_cast<Byte>((value >> 24) & 0xFFu));
                payload.Add(static_cast<Byte>((value >> 16) & 0xFFu));
                payload.Add(static_cast<Byte>((value >> 8) & 0xFFu));
                payload.Add(static_cast<Byte>(value & 0xFFu));
            }
            return payload;
        }

        /// <summary>全量解码 SETTINGS 帧载荷（RFC 9113 §6.5）。</summary>
        /// <param name="data">载荷起始指针。</param>
        /// <param name="length">载荷字节数，必须是 6 的倍数。</param>
        /// <param name="params">成功时清空并写入全部 (ID, 值) 对。</param>
        /// <returns>长度合法且解析完成为 true；否则 false 且不修改 params。</returns>
        [[nodiscard]] static bool TryDecodeSettings(
            const Byte* data, SizeType length,
            std::vector<std::pair<UInt16, UInt32>>& params)
        {
            if (data == nullptr || (length % 6) != 0)
            {
                return false;
            }

            std::vector<std::pair<UInt16, UInt32>> decoded;
            decoded.reserve(length / 6);
            for (SizeType offset = 0; offset < length; offset += 6)
            {
                const UInt16 id = static_cast<UInt16>(
                    (static_cast<UInt16>(data[offset]) << 8) |
                    static_cast<UInt16>(data[offset + 1]));
                const UInt32 value = (static_cast<UInt32>(data[offset + 2]) << 24) |
                                     (static_cast<UInt32>(data[offset + 3]) << 16) |
                                     (static_cast<UInt32>(data[offset + 4]) << 8) |
                                     static_cast<UInt32>(data[offset + 5]);
                decoded.emplace_back(id, value);
            }
            params.swap(decoded);
            return true;
        }

        /// <summary>把 8 字节 PING 载荷编码为大端（RFC 9113 §6.7）。</summary>
        /// <param name="payload"> opaque 的 64 位探测值。</param>
        /// <returns>恰好 8 字节的载荷，供 EncodeFrame(FrameType::Ping, ...) 使用。</returns>
        /// <remarks>ACK 帧由调用方对 EncodeFrame 传 flags=Flag::Ack 生成，本函数只编码载荷。</remarks>
        [[nodiscard]] static Collections::List<Byte> EncodePing(UInt64 payload)
        {
            Collections::List<Byte> bytes;
            bytes.Reserve(8);
            for (int shift = 56; shift >= 0; shift -= 8)
            {
                bytes.Add(static_cast<Byte>((payload >> shift) & 0xFFull));
            }
            return bytes;
        }

        /// <summary>解码 8 字节 PING 载荷（大端，RFC 9113 §6.7）。</summary>
        /// <param name="data">载荷起始指针。</param>
        /// <param name="length">必须恰好为 8；PING 载荷长度在 RFC 中是固定的。</param>
        /// <param name="payload">成功时写入解码出的 64 位值。</param>
        /// <returns>length 合法且解析完成为 true。</returns>
        [[nodiscard]] static bool TryDecodePing(
            const Byte* data, SizeType length, UInt64& payload) noexcept
        {
            if (data == nullptr || length != 8)
            {
                return false;
            }

            UInt64 value = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                value = (value << 8) | static_cast<UInt64>(data[i]);
            }
            payload = value;
            return true;
        }

        /// <summary>编码 WINDOW_UPDATE 载荷：4 字节大端增量（RFC 9113 §6.9）。</summary>
        /// <param name="streamId">
        /// 目标流 ID；本函数只产载荷，流 ID 属于帧头，需由调用方传给 EncodeFrame。
        /// 保留此参数以贴合完整操作的调用语义，但 4 字节载荷本身不含它。
        /// </param>
        /// <param name="increment">窗口增量，合法范围 1..2^31-1。</param>
        /// <returns>4 字节大端载荷；increment 最高位为 1 时返回空（RFC 规定该位保留）。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeWindowUpdate(
            UInt32 streamId, UInt32 increment)
        {
            (void)streamId;  // 流 ID 在帧头，见 <param> 说明；此处仅编码载荷。
            Collections::List<Byte> payload;
            // RFC 9113 §6.9：增量最高位保留，必须为 0；越界返回空而不是截断成错误值。
            if ((increment & 0x80000000u) != 0u)
            {
                return payload;
            }
            payload.Reserve(4);
            payload.Add(static_cast<Byte>((increment >> 24) & 0xFFu));
            payload.Add(static_cast<Byte>((increment >> 16) & 0xFFu));
            payload.Add(static_cast<Byte>((increment >> 8) & 0xFFu));
            payload.Add(static_cast<Byte>(increment & 0xFFu));
            return payload;
        }

        /// <summary>返回帧类型的可读性名字（RFC 9113 §4.1 中的规范拼写）。</summary>
        /// <param name="type">帧类型。</param>
        /// <returns>如 "DATA" / "HEADERS" / "WINDOW_UPDATE"；未知值为 "UNKNOWN"。</returns>
        [[nodiscard]] static String ToString(FrameType type)
        {
            switch (type)
            {
                case FrameType::Data:          return "DATA";
                case FrameType::Headers:       return "HEADERS";
                case FrameType::Priority:      return "PRIORITY";
                case FrameType::RstStream:     return "RST_STREAM";
                case FrameType::Settings:      return "SETTINGS";
                case FrameType::PushPromise:   return "PUSH_PROMISE";
                case FrameType::Ping:          return "PING";
                case FrameType::GoAway:        return "GOAWAY";
                case FrameType::WindowUpdate:  return "WINDOW_UPDATE";
                case FrameType::Continuation:  return "CONTINUATION";
                case FrameType::Unknown:       return "UNKNOWN";
                default:                       return "UNKNOWN";
            }
        }
    };
}
