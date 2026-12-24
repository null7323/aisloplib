#pragma once

// ============================================================================
//  ASL/Net/Http3Frame.h
//  HTTP/3 帧层（RFC 9114）：DATA / HEADERS / SETTINGS / GOAWAY 等
//
//  背景
//  --------------------------------------------------------------------------
//  HTTP/3 把请求映射到 QUIC 流上，流内由「类型 varint + 长度 varint + 载荷」
//  的帧组成；SETTINGS 的载荷又是一串 (标识 varint, 值 varint)。本模块只做
//  帧层编解码（不含 QPACK 头压缩与 QUIC 传输），可与 Net/QuicPacket.h 组合
//  成最小的 HTTP/3 报文分析工具。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 帧类型与长度均为 QUIC 变长整数；长度是载荷字节数，不含两个前缀；
//  * DecodeFrame 只消费一帧，允许输入中还有后续帧；DecodeFrames 要求全部
//    字节都能切成完整帧；
//  * SETTINGS 载荷中标识必须唯一（RFC 9114 将重复标识视为连接错误）；
//  * 未知帧类型/未知设置项按原始值保留，不拒绝（转发场景需要）；
//  * 长度超过剩余字节、varint 截断、设置载荷尾随半个标识都返回 false。
//
//  复杂度
//  --------------------------------------------------------------------------
//  编解码 O(载荷长度)，不复制超过一份载荷。
// ============================================================================

#include "../Core/Types.h"
#include "QuicPacket.h"

#include <cstddef>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>HTTP/3 帧类型。</summary>
    enum class Http3FrameType : UInt64
    {
        /// <summary>枚举值 <c>Data</c>。</summary>
        Data = 0x00,
        /// <summary>枚举值 <c>Headers</c>。</summary>
        Headers = 0x01,
        /// <summary>枚举值 <c>CancelPush</c>。</summary>
        CancelPush = 0x03,
        /// <summary>枚举值 <c>Settings</c>。</summary>
        Settings = 0x04,
        /// <summary>枚举值 <c>PushPromise</c>。</summary>
        PushPromise = 0x05,
        /// <summary>枚举值 <c>GoAway</c>。</summary>
        GoAway = 0x07,
        /// <summary>枚举值 <c>MaxPushId</c>。</summary>
        MaxPushId = 0x0D
    };

    /// <summary>一帧。</summary>
    struct Http3Frame final
    {
        /// <summary>帧类型（使用 UInt64 以保留未知类型）。</summary>
        UInt64 Type = 0;
        /// <summary>载荷。</summary>
        std::vector<UInt8> Payload;
    };

    /// <summary>一个设置项。</summary>
    struct Http3Setting final
    {
        /// <summary>设置标识。</summary>
        UInt64 Identifier = 0;
        /// <summary>设置值。</summary>
        UInt64 Value = 0;
    };

    /// <summary>HTTP/3 帧编解码器。</summary>
    class Http3Codec final
    {
    public:
        /// <summary>构造 <c>Http3Codec</c>：按参数初始化实例。</summary>
        Http3Codec() = delete;

        /// <summary>追加一帧（类型 + 长度 + 载荷）。</summary>
        [[nodiscard]] static bool EncodeFrame(const Http3Frame& frame,
                                              std::vector<UInt8>& output)
        {
            if (!QuicVarint::Encode(frame.Type, output)
                || !QuicVarint::Encode(frame.Payload.size(), output))
            {
                return false;
            }
            output.insert(output.end(), frame.Payload.begin(),
                          frame.Payload.end());
            return true;
        }

        /// <summary>解析一帧；成功时 consumed 为本帧总字节数。</summary>
        [[nodiscard]] static bool DecodeFrame(const UInt8* data, SizeType size,
                                              Http3Frame& frame,
                                              SizeType& consumed) noexcept
        {
            frame = Http3Frame{};
            consumed = 0;
            UInt64 type = 0;
            SizeType part = 0;
            if (!QuicVarint::Decode(data, size, type, part))
            {
                return false;
            }
            UInt64 length = 0;
            if (!QuicVarint::Decode(data + part, size - part, length, consumed))
            {
                return false;
            }
            const SizeType prefix = part + consumed;
            if (length > size - prefix)
            {
                return false;
            }
            frame.Type = type;
            frame.Payload.assign(data + prefix,
                                 data + prefix + static_cast<SizeType>(length));
            consumed = prefix + static_cast<SizeType>(length);
            return true;
        }

        /// <summary>解析连续的若干帧（要求全部字节都构成帧）。</summary>
        [[nodiscard]] static bool DecodeFrames(const UInt8* data, SizeType size,
                                               std::vector<Http3Frame>& frames)
        {
            frames.clear();
            SizeType offset = 0;
            while (offset < size)
            {
                Http3Frame frame;
                SizeType consumed = 0;
                if (!DecodeFrame(data + offset, size - offset, frame, consumed)
                    || consumed == 0)
                {
                    frames.clear();
                    return false;
                }
                frames.push_back(std::move(frame));
                offset += consumed;
            }
            return true;
        }

        /// <summary>编码 SETTINGS 载荷（重复标识返回 false）。</summary>
        [[nodiscard]] static bool EncodeSettings(
            const std::vector<Http3Setting>& settings,
            std::vector<UInt8>& payload)
        {
            payload.clear();
            const SizeType settingsSize = settings.size();
            for (SizeType left = 0; left < settingsSize; ++left)
            {
                for (SizeType right = left + 1; right < settings.size(); ++right)
                {
                    if (settings[left].Identifier == settings[right].Identifier)
                    {
                        return false;
                    }
                }
            }
            for (const Http3Setting& setting : settings)
            {
                if (!QuicVarint::Encode(setting.Identifier, payload)
                    || !QuicVarint::Encode(setting.Value, payload))
                {
                    payload.clear();
                    return false;
                }
            }
            return true;
        }

        /// <summary>解析 SETTINGS 载荷（重复标识返回 false）。</summary>
        [[nodiscard]] static bool DecodeSettings(
            const std::vector<UInt8>& payload,
            std::vector<Http3Setting>& settings) noexcept
        {
            settings.clear();
            SizeType offset = 0;
            const SizeType payloadSize = payload.size();
            while (offset < payloadSize)
            {
                Http3Setting setting;
                SizeType part = 0;
                if (!QuicVarint::Decode(payload.data() + offset,
                                        payload.size() - offset,
                                        setting.Identifier, part))
                {
                    settings.clear();
                    return false;
                }
                offset += part;
                if (!QuicVarint::Decode(payload.data() + offset,
                                        payload.size() - offset,
                                        setting.Value, part))
                {
                    settings.clear();
                    return false;
                }
                offset += part;
                for (const Http3Setting& existing : settings)
                {
                    if (existing.Identifier == setting.Identifier)
                    {
                        settings.clear();
                        return false;
                    }
                }
                settings.push_back(setting);
            }
            return true;
        }

        /// <summary>构造 SETTINGS 帧。</summary>
        [[nodiscard]] static bool BuildSettingsFrame(
            const std::vector<Http3Setting>& settings, Http3Frame& frame)
        {
            frame = Http3Frame{};
            frame.Type = static_cast<UInt64>(Http3FrameType::Settings);
            return EncodeSettings(settings, frame.Payload);
        }

        /// <summary>GOAWAY 载荷：流 ID。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildGoAway(UInt64 streamId)
        {
            std::vector<UInt8> payload;
            if (!QuicVarint::Encode(streamId, payload))
            {
                payload.clear();
            }
            return payload;
        }

        /// <summary>解析 GOAWAY 载荷。</summary>
        [[nodiscard]] static bool ParseGoAway(const std::vector<UInt8>& payload,
                                              UInt64& streamId) noexcept
        {
            SizeType consumed = 0;
            return QuicVarint::Decode(payload, streamId, consumed)
                   && consumed == payload.size();
        }

        /// <summary>MAX_PUSH_ID 载荷。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildMaxPushId(UInt64 pushId)
        {
            std::vector<UInt8> payload;
            if (!QuicVarint::Encode(pushId, payload))
            {
                payload.clear();
            }
            return payload;
        }
    };
}  // namespace ASL::Net
