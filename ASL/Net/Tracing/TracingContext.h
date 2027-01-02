#pragma once

// ============================================================================
//  ASL/Net/Tracing/TracingContext.h
//  W3C Trace Context 传播（traceparent / tracestate）
//
//  格式（W3C Trace Context Level 1）
//  --------------------------------------------------------------------------
//      traceparent: 00-<traceId 32hex>-<spanId 16hex>-<flags 2hex>
//                    版本   跟踪 ID        区间 ID        采样标志
//  * traceId 与 spanId 均不可全零；flags 位 0 为 sampled；
//  * tracestate 为逗号分隔的 vendor 键值，本实现按原样透传并做长度守卫。
//
//  用途
//  --------------------------------------------------------------------------
//  HTTP 客户端/服务端在请求头中传播调用链上下文；CreateChild 生成子区间，
//  保证同一 traceId 延续、spanId 更新。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"

namespace ASL::Net::Tracing
{
    /// <summary>W3C traceparent 上下文：traceId + spanId + 采样标志。</summary>
    class TracingContext final
    {
    public:
        /// <summary>构造无效（空）上下文。</summary>
        TracingContext() noexcept = default;

        /// <summary>从各分量构造上下文。</summary>
        /// <param name="traceId">32 位十六进制跟踪 ID。</param>
        /// <param name="spanId">16 位十六进制区间 ID。</param>
        /// <param name="sampled">是否采样（flags 位 0）。</param>
        TracingContext(String traceId, String spanId, bool sampled) noexcept
            : traceId_(std::move(traceId))
            , spanId_(std::move(spanId))
            , sampled_(sampled)
        {}

        /// <summary>解析 traceparent 头文本。</summary>
        /// <param name="header">形如 "00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01"。</param>
        /// <returns>解析成功返回 true 并填充字段；版本非 00、长度或十六进制非法返回 false。</returns>
        [[nodiscard]] static bool TryParse(const StringView& header, TracingContext& output)
        {
            output = TracingContext();
            if (header.Length() != 55u)
            {
                return false;
            }
            if (header[0] != '0' || header[1] != '0' ||
                header[2] != '-' || header[35] != '-' || header[52] != '-')
            {
                return false;
            }
            const StringView trace = header.SubView(3u, 32u);
            const StringView span = header.SubView(36u, 16u);
            const StringView flags = header.SubView(53u, 2u);
            if (!IsHex(trace) || !IsHex(span) || !IsHex(flags))
            {
                return false;
            }
            if (IsAllZero(trace) || IsAllZero(span))
            {
                return false;
            }
            output.traceId_ = String(trace);
            output.spanId_ = String(span);
            output.sampled_ = flags[1] == '1';
            return true;
        }

        /// <summary>生成 traceparent 头文本。</summary>
        /// <returns>55 字符的标准格式文本；上下文无效返回空串。</returns>
        [[nodiscard]] String ToTraceParent() const
        {
            if (!IsValid())
            {
                return String();
            }
            StringBuilder builder;
            builder.Append("00-");
            builder.Append(traceId_);
            builder.Append('-');
            builder.Append(spanId_);
            builder.Append('-');
            builder.Append(sampled_ ? StringView("01") : StringView("00"));
            return builder.ToStringMove();
        }

        /// <summary>生成子区间上下文：延续 traceId，更新 spanId 与采样标志。</summary>
        /// <param name="childSpanId">新的 16 位十六进制区间 ID（由调用方的 ID 生成器提供）。</param>
        /// <param name="childSampled">子区间是否采样。</param>
        /// <returns>子上下文；本上下文无效返回空上下文。</returns>
        [[nodiscard]] TracingContext CreateChild(const String& childSpanId, bool childSampled) const
        {
            if (!IsValid() || !IsHexSpanId(childSpanId))
            {
                return TracingContext();
            }
            return TracingContext(traceId_, childSpanId, childSampled);
        }

        /// <summary>生成新的根上下文（新 traceId + 新 spanId）。</summary>
        /// <param name="traceId">32 位十六进制跟踪 ID。</param>
        /// <param name="spanId">16 位十六进制区间 ID。</param>
        /// <param name="sampled">是否采样。</param>
        /// <returns>根上下文；ID 非法返回空上下文。</returns>
        [[nodiscard]] static TracingContext NewRoot(const String& traceId, const String& spanId,
                                                    bool sampled)
        {
            if (!IsHexSpanId(traceId, 32u) || !IsHexSpanId(spanId, 16u) ||
                IsAllZero(traceId.View()) || IsAllZero(spanId.View()))
            {
                return TracingContext();
            }
            return TracingContext(traceId, spanId, sampled);
        }

        /// <summary>判断上下文是否有效（traceId/spanId 非空）。</summary>
        /// <returns>有效返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return traceId_.Length() == 32u && spanId_.Length() == 16u;
        }

        /// <summary>取得跟踪 ID。</summary>
        /// <returns>32 位十六进制字符串。</returns>
        [[nodiscard]] const String& TraceId() const noexcept { return traceId_; }

        /// <summary>取得区间 ID。</summary>
        /// <returns>16 位十六进制字符串。</returns>
        [[nodiscard]] const String& SpanId() const noexcept { return spanId_; }

        /// <summary>判断是否采样。</summary>
        /// <returns>sampled 标志值。</returns>
        [[nodiscard]] bool Sampled() const noexcept { return sampled_; }

        /// <summary>设置采样标志。</summary>
        /// <param name="sampled">新的采样标志。</param>
        void SetSampled(bool sampled) noexcept { sampled_ = sampled; }

        /// <summary>取得透传的 tracestate 文本。</summary>
        /// <returns>vendor 键值文本（原样传递）。</returns>
        [[nodiscard]] const String& TraceState() const noexcept { return traceState_; }

        /// <summary>设置透传的 tracestate 文本（长度守卫 512 字符）。</summary>
        /// <param name="state">tracestate 文本；超长被截断到 512 字符。</param>
        void SetTraceState(const String& state)
        {
            traceState_ = state.Length() > 512u ? state.SubString(0u, 512u) : state;
        }

    private:
        /// <summary>判断视图是否全为合法十六进制。</summary>
        /// <param name="text">待检视图。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsHex(const StringView& text) noexcept
        {
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
                                 (c >= 'A' && c <= 'F');
                if (!hex)
                {
                    return false;
                }
            }
            return !text.IsEmpty();
        }

        /// <summary>判断字符串为指定长度的十六进制。</summary>
        /// <param name="text">待检字符串。</param>
        /// <param name="length">期望长度。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsHexSpanId(const String& text, SizeType length) noexcept
        {
            return text.Length() == length && IsHex(text.View());
        }

        /// <summary>判断视图是否全为 '0'。</summary>
        /// <param name="text">待检视图。</param>
        /// <returns>全零返回 true。</returns>
        [[nodiscard]] static bool IsAllZero(const StringView& text) noexcept
        {
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] != '0')
                {
                    return false;
                }
            }
            return !text.IsEmpty();
        }

        /// <summary>判断字符串为 16 位十六进制（子区间 ID 校验）。</summary>
        /// <param name="text">待检字符串。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsHexSpanId(const String& text) noexcept
        {
            return IsHexSpanId(text, 16u);
        }

        /// <summary>32 位十六进制跟踪 ID。</summary>
        String traceId_;
        /// <summary>16 位十六进制区间 ID。</summary>
        String spanId_;
        /// <summary>采样标志（flags 位 0）。</summary>
        bool sampled_ = false;
        /// <summary>透传的 tracestate 文本。</summary>
        String traceState_;
    };
}  // namespace ASL::Net::Tracing
