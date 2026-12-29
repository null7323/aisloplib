// ASL/Net/HttpHeaderBuild.h
// HTTP 头行拼装与多值管理工具
#ifndef ASL_NET_HTTPHEADERBUILD_H
#define ASL_NET_HTTPHEADERBUILD_H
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
    /// <summary>HTTP 头行拼装与多值管理工具。</summary>
    class HttpHeaderBuild final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpHeaderBuild() = delete;

        /// <summary>拼装单条 HTTP 头行（含尾部 CRLF）。</summary>
        /// <param name="name">头字段名。</param>
        /// <param name="value">头字段值。</param>
        /// <returns>形如 Name: value 的头行。</returns>
        [[nodiscard]] static String FieldLine(StringView name, StringView value) noexcept
        {
            return String(name) + String(": ") + String(value) + String("\r\n");
        }

        /// <summary>用逗号与空格连接多个同名字段值。</summary>
        /// <param name="values">字段值列表。</param>
        /// <returns>合并后的单个头值。</returns>
        [[nodiscard]] static String JoinValues(const Collections::List<StringView>& values) noexcept
        {
            StringBuilder out;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                if (i > 0) { out.Append(StringView(", ")); }
                out.Append(values[i]);
            }
            return out.ToStringMove();
        }

        /// <summary>按 RFC7230 校验 HTTP token 字符集合。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>非空且全为 token 字符返回 true。</returns>
        [[nodiscard]] static bool IsToken(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                const bool tchar = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                                   (ch >= '0' && ch <= '9') || ch == '!' || ch == '#' || ch == '$' ||
                                   ch == '%' || ch == '&' || ch == '\'' || ch == '*' || ch == '+' ||
                                   ch == '-' || ch == '.' || ch == '^' || ch == '_' || ch == '`' ||
                                   ch == '|' || ch == '~';
                if (!tchar) { return false; }
            }
            return true;
        }

        /// <summary>检测头值中是否存在 CR 或 LF 注入字符。</summary>
        /// <param name="text">头字段值。</param>
        /// <returns>含 CR 或 LF 返回 true。</returns>
        [[nodiscard]] static bool HasCRLFInjection(StringView text) noexcept
        {
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == '\r' || text[i] == '\n') { return true; }
            }
            return false;
        }

        /// <summary>统计头部块中的头行数量。</summary>
        /// <param name="block">以 CRLFCRLF 结尾的头部文本。</param>
        /// <returns>非空头行数量。</returns>
        [[nodiscard]] static SizeType CountFields(StringView block) noexcept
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

    };
}
#endif  // ASL_NET_HTTPHEADERBUILD_H
