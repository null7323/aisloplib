// ASL/Formats/StompFrame.h
// STOMP 帧（命令、头部、正文）
#ifndef ASL_FORMATS_STOMPFRAME_H
#define ASL_FORMATS_STOMPFRAME_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>STOMP 帧字段。</summary>
    struct StompFrameInfo
    {
        /// <summary>命令，如 CONNECT / SEND / MESSAGE。</summary>
        String Command;
        /// <summary>头部条数。</summary>
        SizeType HeaderCount = 0;
        /// <summary>正文，不含结尾 NUL。</summary>
        String Body;
    };

    /// <summary>STOMP 帧解析器。</summary>
    /// <remarks>
    /// 帧结构为 命令换行、若干 头部名:值 行、空行、正文、NUL。
    /// 解析时只识别首个空行作为正文分界，正文末尾的 NUL 一并去掉。
    /// </remarks>
    class StompFrame final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StompFrame() = delete;
        /// <summary>解析整帧。</summary>
        /// <param name="text">帧文本，可含结尾 NUL。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>命令非空且带换行时返回 true。</returns>
        static bool Parse(StringView text, StompFrameInfo& info)
        {
            if (text.IsEmpty()) { return false; }
            const SizeType firstBreak = text.IndexOf('\n');
            if (firstBreak == StringView::NPos) { return false; }
            StompFrameInfo result;
            result.Command = String(text.SubView(0, firstBreak).Trim());
            if (result.Command.IsEmpty()) { return false; }
            SizeType offset = firstBreak + 1;
            bool bodyStarted = false;
            const SizeType textLength = text.Length();
            while (offset < textLength)
            {
                const SizeType lineBreak = text.IndexOf('\n', offset);
                const SizeType lineEnd = lineBreak == StringView::NPos ? text.Length() : lineBreak;
                const StringView line = text.SubView(offset, lineEnd - offset);
                offset = lineEnd + 1;
                if (line.IsEmpty())
                {
                    bodyStarted = true;
                    break;
                }
                if (line.IndexOf(':') != StringView::NPos) { ++result.HeaderCount; }
            }
            if (bodyStarted)
            {
                const StringView rest = text.SubView(offset > text.Length() ? text.Length() : offset);
                const SizeType terminator = rest.IndexOf('\0');
                result.Body = String(terminator == StringView::NPos ? rest : rest.SubView(0, terminator));
            }
            info = std::move(result);
            return true;
        }
        /// <summary>取指定头部的值。</summary>
        /// <param name="text">帧文本。</param>
        /// <param name="name">头部名。</param>
        /// <returns>头部值；未找到返回空视图。</returns>
        static StringView HeaderValue(StringView text, StringView name)
        {
            const SizeType firstBreak = text.IndexOf('\n');
            if (firstBreak == StringView::NPos) { return StringView(); }
            SizeType offset = firstBreak + 1;
            const SizeType textLength = text.Length();
            while (offset < textLength)
            {
                const SizeType lineBreak = text.IndexOf('\n', offset);
                const SizeType lineEnd = lineBreak == StringView::NPos ? text.Length() : lineBreak;
                const StringView line = text.SubView(offset, lineEnd - offset);
                offset = lineEnd + 1;
                if (line.IsEmpty()) { break; }
                const SizeType colon = line.IndexOf(':');
                if (colon == StringView::NPos) { continue; }
                if (line.SubView(0, colon).Equals(name)) { return line.SubView(colon + 1); }
            }
            return StringView();
        }
    };
}
#endif  // ASL_FORMATS_STOMPFRAME_H
