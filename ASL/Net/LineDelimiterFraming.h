// ASL/Net/LineDelimiterFraming.h
// 行分隔协议帧提取工具
#ifndef ASL_NET_LINEDELIMITERFRAMING_H
#define ASL_NET_LINEDELIMITERFRAMING_H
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
    /// <summary>行分隔协议帧提取工具。</summary>
    class LineDelimiterFraming final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        LineDelimiterFraming() = delete;

        /// <summary>查找以 CRLF 或 LF 终止的第一行。</summary>
        /// <param name="buffer">接收缓冲。</param>
        /// <param name="lineEnd">输出行内容结束下标。</param>
        /// <param name="next">输出下一行起始下标。</param>
        /// <returns>存在完整行返回 true。</returns>
        [[nodiscard]] static bool FindLine(StringView buffer, SizeType& lineEnd, SizeType& next) noexcept
        {
            for (SizeType i = 0; i < buffer.Length(); ++i)
            {
                if (buffer[i] == '\n')
                {
                    lineEnd = i;
                    if (lineEnd > 0 && buffer[lineEnd - 1] == '\r') { --lineEnd; }
                    next = i + 1;
                    return true;
                }
            }
            lineEnd = 0; next = 0;
            return false;
        }

        /// <summary>返回第一行内容视图（剔除 CRLF）。</summary>
        /// <param name="buffer">接收缓冲。</param>
        /// <param name="next">输出下一行起始下标。</param>
        /// <returns>第一行视图；无完整行返回空视图。</returns>
        [[nodiscard]] static StringView FirstLine(StringView buffer, SizeType& next) noexcept
        {
            SizeType end = 0;
            if (!FindLine(buffer, end, next)) { return StringView(); }
            return buffer.SubView(0, end);
        }

        /// <summary>统计完整行数。</summary>
        /// <param name="buffer">接收缓冲。</param>
        /// <returns>完整行数。</returns>
        [[nodiscard]] static SizeType CountLines(StringView buffer) noexcept
        {
            SizeType count = 0, offset = 0;
            for (;;)
            {
                SizeType end = 0, next = 0;
                if (!FindLine(buffer.SubView(offset), end, next)) { break; }
                offset += next;
                ++count;
            }
            return count;
        }

        /// <summary>查找行分隔协议中的空行终止符。</summary>
        /// <param name="buffer">接收缓冲。</param>
        /// <param name="consumed">输出含空行在内的消费字节数。</param>
        /// <returns>存在空行终止返回 true。</returns>
        [[nodiscard]] static bool HasEmptyTerminator(StringView buffer, SizeType& consumed) noexcept
        {
            SizeType offset = 0;
            for (;;)
            {
                SizeType end = 0, localNext = 0;
                if (!FindLine(buffer.SubView(offset), end, localNext)) { return false; }
                offset += localNext;
                if (end == 0) { consumed = offset; return true; }
            }
        }

        /// <summary>判断一行是否为空白行（仅含可选空白字符）。</summary>
        /// <param name="line">行文本。</param>
        /// <returns>空白行返回 true。</returns>
        [[nodiscard]] static bool IsBlankLine(StringView line) noexcept
        {
            for (SizeType i = 0; i < line.Length(); ++i)
            {
                const char ch = line[i];
                if (ch != ' ' && ch != '\t') { return false; }
            }
            return true;
        }

    };
}
#endif  // ASL_NET_LINEDELIMITERFRAMING_H
