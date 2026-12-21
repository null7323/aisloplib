// ============================================================================
//  ASL/Net/StatusLineFast.h
//  HTTP 状态行解析与生成：HTTP/版本、三位状态码与原因短语视图
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP 客户端在读取响应头之前只需从首行拆出版本、状态码与原因短语。
//  用流提取器会构造多个临时字符串；本文件返回指向原行的零拷贝视图，
//  严格校验 HTTP/ 前缀与三位数字，另提供一次 Reserve 的状态行生成。
// ============================================================================
#ifndef ASL_NET_STATUSLINEFAST_H
#define ASL_NET_STATUSLINEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>HTTP 状态行解析与生成工具。</summary>
    class StatusLineFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StatusLineFast() = delete;

        /// <summary>判断文本是否符合 HTTP/主.次 版本格式。</summary>
        /// <param name="version">版本视图。</param>
        /// <returns>符合返回 true。</returns>
        [[nodiscard]] static bool IsHttpVersion(StringView version) noexcept
        {
            if (version.Length() < 8) { return false; }
            if (version[0] != 'H' || version[1] != 'T' || version[2] != 'T' ||
                version[3] != 'P' || version[4] != '/')
            {
                return false;
            }
            if (version[5] < '0' || version[5] > '9' || version[6] != '.' ||
                version[7] < '0' || version[7] > '9')
            {
                return false;
            }
            return version.Length() == 8;
        }

        /// <summary>解析 HTTP 状态行。</summary>
        /// <param name="line">状态行文本（不含末尾 CRLF）。</param>
        /// <param name="version">成功时写入版本视图。</param>
        /// <param name="status">成功时写入三位状态码。</param>
        /// <param name="reason">成功时写入原因短语视图，可为空。</param>
        /// <returns>格式合法返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool Parse(StringView line, StringView& version,
                                          UInt16& status,
                                          StringView& reason) noexcept
        {
            SizeType space = 0;
            while (space < line.Length() && line[space] != ' ') { ++space; }
            if (space >= line.Length()) { return false; }
            const StringView parsedVersion = line.SubView(0, space);
            if (!IsHttpVersion(parsedVersion)) { return false; }
            SizeType pos = space;
            while (pos < line.Length() && line[pos] == ' ') { ++pos; }
            if (pos + 3 > line.Length()) { return false; }
            for (SizeType i = 0; i < 3; ++i)
            {
                if (line[pos + i] < '0' || line[pos + i] > '9') { return false; }
            }
            const UInt16 parsedStatus = static_cast<UInt16>(
                (line[pos] - '0') * 100 + (line[pos + 1] - '0') * 10 +
                (line[pos + 2] - '0'));
            pos += 3;
            StringView parsedReason;
            if (pos < line.Length())
            {
                if (line[pos] != ' ') { return false; }
                while (pos < line.Length() && line[pos] == ' ') { ++pos; }
                parsedReason = line.SubView(pos);
            }
            version = parsedVersion;
            status = parsedStatus;
            reason = parsedReason;
            return true;
        }

        /// <summary>生成 HTTP 状态行。</summary>
        /// <param name="version">版本文本，如 "HTTP/1.1"。</param>
        /// <param name="status">三位状态码。</param>
        /// <param name="reason">原因短语，可为空。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Build(StringView version, UInt16 status,
                                              StringView reason, String& output)
        {
            output.Clear();
            output.Reserve(version.Length() + 5 + reason.Length());
            for (SizeType i = 0; i < version.Length(); ++i)
            {
                output.PushBack(version[i]);
            }
            output.PushBack(' ');
            output.PushBack(static_cast<char>('0' + (status / 100) % 10));
            output.PushBack(static_cast<char>('0' + (status / 10) % 10));
            output.PushBack(static_cast<char>('0' + status % 10));
            if (!reason.IsEmpty())
            {
                output.PushBack(' ');
                for (SizeType i = 0; i < reason.Length(); ++i)
                {
                    output.PushBack(reason[i]);
                }
            }
            return output.Length();
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_STATUSLINEFAST_H
