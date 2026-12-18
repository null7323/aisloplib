// ============================================================================
//  ASL/Net/SseWriter.h
//  Server-Sent Events（text/event-stream）写出器
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Net/ 下已有 WebSocket 帧、Chunked 编码、HTTP 编解码，但**服务端推送**的另一条
//  主流路线 SSE 一直是空白。SSE 的格式看似只有四行字段，实际有几个容易踩的坑：
//  多行 data 必须逐行加前缀、空行才是事件分隔符、id/event 里不能有换行、
//  注释行以 ':' 开头且不影响事件。本文件把这些规则固化，输出可逐字节对拍。
//
//  格式约定
//  --------------------------------------------------------------------------
//    * 字段顺序固定为 id → event → retry → data，便于测试与 diff；
//    * data 先按 \r\n / \r 归一为 \n，再逐行写 `data: `；
//    * 空 data 写一行 `data:`；事件以空行结束（即连续两个换行）；
//    * retry 仅接受非负值，负数表示不写；
//    * 注释写 `: 文本` + 空行。
// ============================================================================
#ifndef ASL_NET_SSEWRITER_H
#define ASL_NET_SSEWRITER_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>一个 SSE 事件。</summary>
    struct SseWriterEvent
    {
        /// <summary>事件 id（可空；不能含换行）。</summary>
        String Id;
        /// <summary>事件名（可空；不能含换行）。</summary>
        String Event;
        /// <summary>数据（可空；可含多行）。</summary>
        String Data;
        /// <summary>重连间隔毫秒；负数表示不写 retry 字段。</summary>
        Int32 RetryMilliseconds = -1;
    };

    /// <summary>SSE 事件流写出器。</summary>
    class SseWriter final
    {
    public:
        /// <summary>清空累积内容与统计。</summary>
        void Clear() noexcept
        {
            text.Clear();
            eventCount = 0;
            lastEventId.Clear();
        }

        /// <summary>累积的输出文本。</summary>
        /// <returns>输出文本。</returns>
        [[nodiscard]] const String& Text() const noexcept { return text; }

        /// <summary>已写入的事件数（注释不计）。</summary>
        /// <returns>事件数。</returns>
        [[nodiscard]] SizeType EventCount() const noexcept { return eventCount; }

        /// <summary>最近一次带 id 的事件 id。</summary>
        /// <returns>事件 id；从未设置时为空。</returns>
        [[nodiscard]] const String& LastEventId() const noexcept { return lastEventId; }

        /// <summary>把一个事件追加到流中。</summary>
        /// <param name="event">事件。</param>
        /// <param name="error">可选错误说明（id/event 含换行时）。</param>
        /// <returns>成功返回 true；失败时输出不变。</returns>
        bool Send(const SseWriterEvent& event, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (ContainsNewline(StringView(event.Id)))
            {
                SetError(error, "事件的 id 不能包含换行");
                return false;
            }
            if (ContainsNewline(StringView(event.Event)))
            {
                SetError(error, "事件的 event 不能包含换行");
                return false;
            }
            AppendEvent(text, event);
            ++eventCount;
            if (!event.Id.IsEmpty()) { lastEventId = event.Id; }
            return true;
        }

        /// <summary>写一行注释（心跳常用）。</summary>
        /// <param name="comment">注释文本（不能含换行）。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        bool Comment(StringView comment, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (ContainsNewline(comment))
            {
                SetError(error, "注释不能包含换行");
                return false;
            }
            text.PushBack(':');
            if (!comment.IsEmpty())
            {
                text.PushBack(' ');
                text.Append(comment);
            }
            text.PushBack('\n');
            text.PushBack('\n');
            return true;
        }

        /// <summary>把事件渲染成文本（不写进流）。</summary>
        /// <param name="event">事件。</param>
        /// <returns>渲染结果；id/event 含换行时返回空串。</returns>
        [[nodiscard]] static String Format(const SseWriterEvent& event)
        {
            if (ContainsNewline(StringView(event.Id)) ||
                ContainsNewline(StringView(event.Event)))
            {
                return String();
            }
            String rendered;
            AppendEvent(rendered, event);
            return rendered;
        }

        /// <summary>文本是否含 CR/LF。</summary>
        /// <param name="value">文本。</param>
        /// <returns>含换行返回 true。</returns>
        [[nodiscard]] static bool ContainsNewline(StringView value)
        {
            return value.IndexOf('\n') != InvalidIndex || value.IndexOf('\r') != InvalidIndex;
        }

    private:
        /// <summary>按固定字段顺序渲染事件。</summary>
        /// <param name="target">目标文本。</param>
        /// <param name="event">事件。</param>
        static void AppendEvent(String& target, const SseWriterEvent& event)
        {
            if (!event.Id.IsEmpty())
            {
                target.Append("id: ");
                target.Append(event.Id);
                target.PushBack('\n');
            }
            if (!event.Event.IsEmpty())
            {
                target.Append("event: ");
                target.Append(event.Event);
                target.PushBack('\n');
            }
            if (event.RetryMilliseconds >= 0)
            {
                target.Append("retry: ");
                AppendInt(target, event.RetryMilliseconds);
                target.PushBack('\n');
            }
            String normalized;
            for (SizeType index = 0; index < event.Data.Length(); ++index)
            {
                const char c = event.Data[index];
                if (c == '\r')
                {
                    if (index + 1 < event.Data.Length() && event.Data[index + 1] == '\n')
                    {
                        continue;   // \r\n 只保留 \n
                    }
                    normalized.PushBack('\n');
                    continue;
                }
                normalized.PushBack(c);
            }
            if (normalized.IsEmpty())
            {
                target.Append("data:\n");
            }
            else
            {
                SizeType start = 0;
                while (start <= normalized.Length())
                {
                    SizeType end = start;
                    while (end < normalized.Length() && normalized[end] != '\n') { ++end; }
                    target.Append("data: ");
                    target.Append(String(normalized.Data() + start, end - start));
                    target.PushBack('\n');
                    if (end >= normalized.Length()) { break; }
                    start = end + 1;
                }
            }
            target.PushBack('\n');
        }

        /// <summary>追加十进制整数。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendInt(String& text, Int32 value)
        {
            char buffer[16];
            SizeType length = 0;
            Int64 remaining = value < 0 ? -static_cast<Int64>(value) : value;
            if (value < 0) { text.PushBack('-'); }
            do
            {
                buffer[length++] = static_cast<char>('0' + remaining % 10);
                remaining /= 10;
            } while (remaining != 0 && length < 16);
            while (length > 0) { text.PushBack(buffer[--length]); }
        }

        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>累积输出。</summary>
        String text;
        /// <summary>事件计数。</summary>
        SizeType eventCount = 0;
        /// <summary>最近事件 id。</summary>
        String lastEventId;
    };
}  // namespace ASL::Net

#endif  // ASL_NET_SSEWRITER_H
