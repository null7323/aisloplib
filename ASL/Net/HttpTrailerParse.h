// ASL/Net/HttpTrailerParse.h
// HTTP chunked 尾块与 Trailer 解析工具
#ifndef ASL_NET_HTTPTRAILERPARSE_H
#define ASL_NET_HTTPTRAILERPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "HttpHeaderBuild.h"
#include "UrlSchemeValidate.h"
namespace ASL::Net
{
    /// <summary>HTTP chunked 尾块与 Trailer 解析工具。</summary>
    class HttpTrailerParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpTrailerParse() = delete;

        /// <summary>解析单条 Trailer 头行。</summary>
        /// <param name="line">头行文本（不含 CRLF）。</param>
        /// <param name="name">输出字段名。</param>
        /// <param name="value">输出字段值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseLine(StringView line, String& name, String& value) noexcept
        {
            const SizeType colon = line.IndexOf(':');
            if (colon == InvalidIndex || colon == 0) { return false; }
            name = String(line.SubView(0, colon).Trim());
            value = String(line.SubView(colon + 1).Trim());
            return HttpHeaderBuild::IsToken(StringView(name.Data(), name.Length()));
        }

        /// <summary>统计尾块中的头字段数量。</summary>
        /// <param name="block">尾块文本（以空行结束）。</param>
        /// <returns>字段数量。</returns>
        [[nodiscard]] static SizeType CountTrailers(StringView block) noexcept
        {
            SizeType count = 0;
            SizeType start = 0;
            for (SizeType i = 0; i + 1 <= block.Length(); ++i)
            {
                if (block[i] != '\r' || i + 2 > block.Length() || block[i + 1] != '\n') { continue; }
                if (i > start) { ++count; }
                start = i + 2;
                ++i;
            }
            return count;
        }

        /// <summary>判断字段是否禁止出现在 Trailer 中。</summary>
        /// <param name="name">头字段名。</param>
        /// <returns>禁止字段返回 true。</returns>
        [[nodiscard]] static bool IsForbidden(StringView name) noexcept
        {
            return UrlSchemeValidate::EqualsAscii(name, StringView("Transfer-Encoding")) ||
                   UrlSchemeValidate::EqualsAscii(name, StringView("Content-Length")) ||
                   UrlSchemeValidate::EqualsAscii(name, StringView("Host")) ||
                   UrlSchemeValidate::EqualsAscii(name, StringView("Trailer"));
        }

        /// <summary>在尾块中按字段名查找字段值。</summary>
        /// <param name="block">尾块文本。</param>
        /// <param name="name">字段名。</param>
        /// <returns>首个匹配值；未找到返回空视图。</returns>
        [[nodiscard]] static StringView Find(StringView block, StringView name) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i + 1 <= block.Length(); ++i)
            {
                if (block[i] != '\r' || i + 2 > block.Length() || block[i + 1] != '\n') { continue; }
                const StringView line = block.SubView(start, i - start);
                const SizeType colon = line.IndexOf(':');
                if (colon != InvalidIndex && UrlSchemeValidate::EqualsAscii(line.SubView(0, colon).Trim(), name))
                {
                    return line.SubView(colon + 1).Trim();
                }
                start = i + 2;
                ++i;
            }
            return StringView();
        }

        /// <summary>判断尾块是否以空行（CRLFCRLF 或 CRLF）正确终止。</summary>
        /// <param name="block">尾块文本。</param>
        /// <returns>以空行终止返回 true。</returns>
        [[nodiscard]] static bool EndsWithEmptyLine(StringView block) noexcept
        {
            return block.Length() >= 2 && block.SubView(block.Length() - 2) == StringView("\r\n") &&
                   (block.Length() < 4 || block.SubView(block.Length() - 4) == StringView("\r\n\r\n"));
        }

    };
}
#endif  // ASL_NET_HTTPTRAILERPARSE_H
