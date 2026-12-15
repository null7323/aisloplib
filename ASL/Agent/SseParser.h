#pragma once

// ============================================================================
//  ASL/Agent/SseParser.h
//  Server-Sent Events 流式解析器（RFC 不存在正式规范，行为对齐
//  WHATWG HTML 的 text/event-stream 定义 + OpenAI/Anthropic/Gemini 的实践）
//
//  解析规则
//  --------------------------------------------------------------------------
//    * 事件按**空行**（\n\n / \r\n\r\n）分帧；一行一个 "字段: 值"；
//    * 字段名：data / event / id / retry（retry 数值被忽略但合法）；
//    * "data:" 后的一个可选空格会被剥掉；多行 data 按 **\n** 连接；
//    * 以 ':' 开头的行是注释（心跳 keep-alive），整行忽略；
//    * 不完整（未收到空行）的事件保留在缓冲里，直到 Feed 喂进空行。
//
//  用法（配合 HttpClient / Socket 流式读取）
//  --------------------------------------------------------------------------
//      SseEventStream stream;
//      while (有新字节) { stream.Feed(chunk, length); 
//          while (stream.TryNext(event)) { 处理 event.Data; } }
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Serialization/Json.h"
#include "../String.h"

#include <vector>

namespace ASL::Agent
{
    /// <summary>单个 SSE 事件（空行分帧后的字段集合）。</summary>
    struct SseEvent final
    {
        /// <summary>event 字段（缺省为 "message"；本文直接存原文，空 = 未提供）。</summary>
        String Event;
        /// <summary>data 字段（多行按 \n 连接）。</summary>
        String Data;
        /// <summary>id 字段（缺省为空）。</summary>
        String Id;
    };

    /// <summary>SSE 流式解析器：字节流进，完整事件出。</summary>
    class SseEventStream final
    {
    private:
        /// <summary>把缓冲里的完整事件切出来（按空行分帧）。</summary>
        void ProcessBuffer()
        {
            // 反复寻找空行分隔符（兼容 \n\n 与 \r\n\r\n）
            while (true)
            {
                SizeType frameEnd = pending_.IndexOf("\n\n");
                SizeType separatorLength = 2;
                const SizeType crlfFrame = pending_.IndexOf("\r\n\r\n");
                if (frameEnd == InvalidIndex ||
                    (crlfFrame != InvalidIndex && crlfFrame < frameEnd))
                {
                    frameEnd = crlfFrame;
                    separatorLength = 4;
                }
                if (frameEnd == InvalidIndex)
                {
                    return;
                }
                const String frame = pending_.SubString(0, frameEnd);
                pending_ = pending_.SubString(frameEnd + separatorLength);
                DispatchFrame(frame);
            }
        }

        /// <summary>解析一帧（多行字段）并入队事件。</summary>
        /// <param name="frame">帧文本（不含分隔空行）。</param>
        void DispatchFrame(const String& frame)
        {
            SseEvent event;
            String data;
            bool hasData = false;
            SizeType lineStart = 0;
            while (lineStart <= frame.Length())
            {
                SizeType lineEnd = frame.IndexOf("\n", lineStart);
                SizeType crlfAdjust = 0;
                if (lineEnd == InvalidIndex)
                {
                    lineEnd = frame.Length();
                }
                else if (lineEnd > lineStart &&
                         frame[lineEnd - 1] == '\r')
                {
                    crlfAdjust = 1;   // CRLF 行尾：剥掉 \r
                }
                const String line =
                    frame.SubString(lineStart, lineEnd - lineStart - crlfAdjust);
                lineStart = lineEnd + 1;
                if (line.IsEmpty())
                {
                    continue;
                }
                if (line[0] == ':')
                {
                    continue;   // 注释 / 心跳
                }
                const SizeType colon = line.IndexOf(':');
                if (colon == InvalidIndex)
                {
                    continue;
                }
                const String fieldName = line.SubString(0, colon);
                String value = line.SubString(colon + 1);
                // 字段值前的单个可选空格剥掉
                if (value.Length() > 0 && value[0] == ' ')
                {
                    value = value.SubString(1);
                }
                if (fieldName == String("data"))
                {
                    if (hasData)
                    {
                        data.Append(String("\n"));
                    }
                    data.Append(value);
                    hasData = true;
                }
                else if (fieldName == String("event"))
                {
                    event.Event = value;
                }
                else if (fieldName == String("id"))
                {
                    event.Id = value;
                }
                // retry：数值重连间隔，本层不使用
            }
            if (hasData == false)
            {
                return;   // 无 data 的帧（注释 / retry / 仅 event）不入队
            }
            event.Data = data;
            ready_.push_back(event);
        }

    public:
        /// <summary>构造空解析器。</summary>
        SseEventStream() = default;

        /// <summary>喂进一段流式字节（任意分片大小，含半行 / 半 CRLF）。</summary>
        /// <param name="data">字节。</param>
        /// <param name="length">字节数。</param>
        void Feed(const char* data, SizeType length)
        {
            if (data == nullptr || length == 0)
            {
                return;
            }
            pending_.Append(String(data, length));
            ProcessBuffer();
        }

        /// <summary>喂进一段流式字节（传输层回调直接给 Byte*，免去调用方转型）。</summary>
        /// <param name="data">字节。</param>
        /// <param name="length">字节数。</param>
        void Feed(const Byte* data, SizeType length)
        {
            Feed(reinterpret_cast<const char*>(data), length);
        }

        /// <summary>喂进一段文本。</summary>
        /// <param name="text">文本。</param>
        void Feed(const String& text)
        {
            if (text.IsEmpty())
            {
                return;
            }
            pending_.Append(text);
            ProcessBuffer();
        }

        /// <summary>弹出下一个完整事件。</summary>
        /// <param name="out">输出事件。</param>
        /// <returns>有完整事件返回 true。</returns>
        bool TryNext(SseEvent& out)
        {
            if (ready_.empty())
            {
                return false;
            }
            out = std::move(ready_.front());
            ready_.erase(ready_.begin());
            return true;
        }

        /// <summary>是否还有未取走的完整事件。</summary>
        /// <returns>有返回 true。</returns>
        [[nodiscard]] bool HasEvents() const noexcept { return ready_.empty() == false; }

        /// <summary>清空缓冲（断线重连时调用）。</summary>
        void Reset()
        {
            pending_ = String();
            ready_.clear();
        }

        /// <summary>解析 OpenAI 风格 SSE data 载荷里的增量文本
        /// （choices[0].delta.content；无则返回空串）。</summary>
        /// <param name="dataPayload">data 行的 JSON 文本。</param>
        /// <returns>增量文本。</returns>
        [[nodiscard]] static String ParseOpenAiStreamDelta(const String& dataPayload)
        {
            Serialization::JsonValue document;
            String error;
            if (Serialization::JsonValue::TryParse(dataPayload, document, &error) == false)
            {
                return String();
            }
            if (document.IsObject() == false)
            {
                return String();
            }
            // OpenAI 流式载荷：{"choices":[{"delta":{"content":"..."}}]}
            // 某些实现直接给 {"delta":{...}}——两种都兼容
            Serialization::JsonValue delta;
            if (document.Get("choices").IsArray() &&
                document.Get("choices").Count() != 0)
            {
                delta = document.Get("choices").Items()[0].Get("delta");
            }
            else
            {
                delta = document.Get("delta");
            }
            if (delta.IsObject() == false)
            {
                return String();
            }
            return delta.Get("content").AsString();
        }

    private:
        /// <summary>字段 <c>pending_</c>（未分帧的字节）。</summary>
        String pending_;
        /// <summary>字段 <c>ready_</c>（完整事件队列）。</summary>
        std::vector<SseEvent> ready_;
    };
}  // namespace ASL::Agent
