// ============================================================================
//  ASL/Net/HttpRouter.h
//  HTTP 路由表：方法 + 路径模式匹配（字面段 / :参数 / *通配）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Net/Http/ 已有请求编解码、H2 帧、CORS、内容协商、范围请求等"零件"，
//  但把请求分派到处理函数的**路由表**一直缺位：手写 if-else 链既难维护，
//  也容易在参数提取上出错。本文件给出确定性的路由匹配：注册顺序无关，
//  按"字面段更多 > 段数更多 > 无通配 > 先注册"选择最优路由。
//
//  模式语法
//  --------------------------------------------------------------------------
//    * 必须以 '/' 开头；连续斜杠会被折叠，匹配前会剥掉 '?' 之后的查询串；
//    * 普通段是字面量，必须完全相等（大小写敏感）；
//    * ':name' 匹配**恰好一个**非空段，并作为参数输出；
//    * '*name' 只能出现在末尾，匹配剩余全部段（可为空串），值用 '/' 连接；
//    * 方法用大写字符串表示，'*' 表示任意方法（比较时大小写不敏感）。
//
//  边界
//  --------------------------------------------------------------------------
//  不做百分号解码（调用方拿到原始段自行解码）；不解析查询串参数；
//  注册非法模式返回 false 并给出中文错误，且不修改已有路由表。
// ============================================================================
#ifndef ASL_NET_HTTPROUTER_H
#define ASL_NET_HTTPROUTER_H

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <utility>

namespace ASL::Net
{
    /// <summary>一个路径参数。</summary>
    struct HttpRouteParameter
    {
        /// <summary>参数名（模式里 ':' 或 '*' 之后的部分）。</summary>
        String Name;
        /// <summary>参数值。</summary>
        String Value;
    };

    /// <summary>路由匹配结果。</summary>
    struct HttpRouteMatchResult
    {
        /// <summary>是否命中。</summary>
        bool Matched = false;
        /// <summary>命中的路由下标；未命中为 -1。</summary>
        Int32 RouteIndex = -1;
        /// <summary>注册时附带的标签（通常用作处理函数编号）。</summary>
        Int32 Tag = 0;
        /// <summary>提取到的路径参数（按模式中出现顺序）。</summary>
        Collections::List<HttpRouteParameter> Parameters;
    };

    /// <summary>HTTP 路由表。</summary>
    class HttpRouter final
    {
    public:
        /// <summary>清空所有路由。</summary>
        void Clear() noexcept
        {
            routes.Clear();
        }

        /// <summary>已注册路由数。</summary>
        /// <returns>路由数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return routes.Count(); }

        /// <summary>注册一条路由。</summary>
        /// <param name="method">方法（大写；'*' 表示任意）。</param>
        /// <param name="pattern">路径模式。</param>
        /// <param name="tag">调用方标签。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        bool Add(StringView method, StringView pattern, Int32 tag = 0,
                 String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const StringView trimmedPattern = pattern.Trim();
            if (trimmedPattern.IsEmpty())
            {
                SetError(error, "路由模式为空");
                return false;
            }
            if (trimmedPattern.Data()[0] != '/')
            {
                SetNamedError(error, "路由必须以 / 开头：", String(trimmedPattern));
                return false;
            }
            HttpRoute route;
            route.Method = String(method.Trim()).ToUpper();
            if (route.Method.IsEmpty())
            {
                SetError(error, "路由方法为空");
                return false;
            }
            route.Pattern = String(trimmedPattern);
            route.Tag = tag;
            SplitPath(trimmedPattern, route.Segments);
            for (SizeType index = 0; index < route.Segments.Count(); ++index)
            {
                const String& segment = route.Segments[index];
                if (segment.IsEmpty()) { continue; }
                const char first = segment[0];
                if (first == ':')
                {
                    if (segment.Length() == 1)
                    {
                        SetNamedError(error, "参数名不能为空：", route.Pattern);
                        return false;
                    }
                    const StringView name = StringView(segment.Data() + 1,
                                                       segment.Length() - 1);
                    if (!IsValidParamName(name))
                    {
                        SetNamedError(error, "参数段格式非法：", route.Pattern);
                        return false;
                    }
                    route.Names.PushBack(String(name));
                    continue;
                }
                if (first == '*')
                {
                    if (index + 1 != route.Segments.Count())
                    {
                        SetNamedError(error, "通配符必须位于末尾：", route.Pattern);
                        return false;
                    }
                    if (segment.Length() == 1)
                    {
                        SetNamedError(error, "参数名不能为空：", route.Pattern);
                        return false;
                    }
                    const StringView name = StringView(segment.Data() + 1,
                                                       segment.Length() - 1);
                    if (!IsValidParamName(name))
                    {
                        SetNamedError(error, "参数段格式非法：", route.Pattern);
                        return false;
                    }
                    route.Names.PushBack(String(name));
                    route.HasWildcard = true;
                    continue;
                }
                if (segment.Contains(String(":")) || segment.Contains(String("*")))
                {
                    SetNamedError(error, "参数段格式非法：", route.Pattern);
                    return false;
                }
                ++route.LiteralCount;
            }
            routes.PushBack(std::move(route));
            return true;
        }

        /// <summary>匹配一个请求。</summary>
        /// <param name="method">请求方法（大小写不敏感）。</param>
        /// <param name="path">请求路径（可带查询串）。</param>
        /// <param name="result">输出匹配结果。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool Match(StringView method, StringView path,
                                 HttpRouteMatchResult& result) const
        {
            result.Matched = false;
            result.RouteIndex = -1;
            result.Tag = 0;
            result.Parameters.Clear();
            StringView purePath = path;
            const SizeType question = purePath.IndexOf('?');
            if (question != InvalidIndex) { purePath = purePath.SubString(0, question); }
            Collections::List<String> segments;
            SplitPath(purePath, segments);
            const String upperMethod = String(method.Trim()).ToUpper();
            Int64 bestScore = -1;
            const SizeType routesCount = routes.Count();
            for (SizeType index = 0; index < routesCount; ++index)
            {
                const HttpRoute& route = routes[index];
                if (route.Method != String("*") && route.Method != upperMethod) { continue; }
                HttpRouteMatchResult candidate;
                if (!MatchSegments(route, segments, candidate)) { continue; }
                const Int64 score = static_cast<Int64>(route.LiteralCount) * 1000 +
                                    static_cast<Int64>(route.Segments.Count()) * 10 +
                                    (route.HasWildcard ? 0 : 1);
                if (score <= bestScore) { continue; }
                bestScore = score;
                result.Matched = true;
                result.RouteIndex = static_cast<Int32>(index);
                result.Tag = route.Tag;
                result.Parameters = std::move(candidate.Parameters);
            }
            return result.Matched;
        }

        /// <summary>只关心标签时的简化匹配。</summary>
        /// <param name="method">请求方法。</param>
        /// <param name="path">请求路径。</param>
        /// <param name="tag">输出标签。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool Match(StringView method, StringView path, Int32& tag) const
        {
            HttpRouteMatchResult result;
            if (!Match(method, path, result)) { return false; }
            tag = result.Tag;
            return true;
        }

        /// <summary>把路由表打印成文本（每行一条，便于日志排查）。</summary>
        /// <returns>路由表文本。</returns>
        [[nodiscard]] String ToText() const
        {
            String text;
            const SizeType routesCount = routes.Count();
            for (SizeType index = 0; index < routesCount; ++index)
            {
                text.Append(routes[index].Method);
                text.PushBack(' ');
                text.Append(routes[index].Pattern);
                text.Append(" -> tag=");
                AppendInt(text, routes[index].Tag);
                text.PushBack('\n');
            }
            return text;
        }

    private:
        /// <summary>一条已注册路由。</summary>
        struct HttpRoute
        {
            /// <summary>方法（大写或 '*'）。</summary>
            String Method;
            /// <summary>原始模式（用于报错与打印）。</summary>
            String Pattern;
            /// <summary>按 '/' 切分的段。</summary>
            Collections::List<String> Segments;
            /// <summary>参数名（按出现顺序）。</summary>
            Collections::List<String> Names;
            /// <summary>调用方标签。</summary>
            Int32 Tag = 0;
            /// <summary>字面段个数（用于匹配优先级）。</summary>
            Int32 LiteralCount = 0;
            /// <summary>是否以通配符结尾。</summary>
            bool HasWildcard = false;
        };

        /// <summary>参数名是否合法（字母/数字/下划线，且首字符非数字）。</summary>
        /// <param name="name">参数名。</param>
        /// <returns>合法返回 true。</returns>
        static bool IsValidParamName(StringView name)
        {
            if (name.IsEmpty()) { return false; }
            const SizeType nameLength = name.Length();
            for (SizeType index = 0; index < nameLength; ++index)
            {
                const char c = name.Data()[index];
                const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
                const bool digit = c >= '0' && c <= '9';
                if (index == 0)
                {
                    if (!letter && c != '_') { return false; }
                    continue;
                }
                if (!letter && !digit && c != '_') { return false; }
            }
            return true;
        }

        /// <summary>把路径切成非空段。</summary>
        /// <param name="path">路径。</param>
        /// <param name="segments">输出段。</param>
        static void SplitPath(StringView path, Collections::List<String>& segments)
        {
            SizeType start = 0;
            while (start <= path.Length())
            {
                SizeType end = start;
                while (end < path.Length() && path.Data()[end] != '/') { ++end; }
                if (end > start)
                {
                    segments.PushBack(String(path.Data() + start, end - start));
                }
                if (end >= path.Length()) { break; }
                start = end + 1;
            }
        }

        /// <summary>按模式段匹配请求段。</summary>
        /// <param name="route">路由。</param>
        /// <param name="segments">请求段。</param>
        /// <param name="candidate">输出参数。</param>
        /// <returns>命中返回 true。</returns>
        static bool MatchSegments(const HttpRoute& route,
                                  const Collections::List<String>& segments,
                                  HttpRouteMatchResult& candidate)
        {
            SizeType requestIndex = 0;
            for (SizeType index = 0; index < route.Segments.Count(); ++index)
            {
                const String& segment = route.Segments[index];
                if (!segment.IsEmpty() && segment[0] == '*')
                {
                    HttpRouteParameter parameter;
                    parameter.Name = String(segment.Data() + 1, segment.Length() - 1);
                    for (SizeType rest = requestIndex; rest < segments.Count(); ++rest)
                    {
                        if (rest > requestIndex) { parameter.Value.PushBack('/'); }
                        parameter.Value.Append(segments[rest]);
                    }
                    candidate.Parameters.PushBack(std::move(parameter));
                    return true;
                }
                if (requestIndex >= segments.Count()) { return false; }
                if (!segment.IsEmpty() && segment[0] == ':')
                {
                    HttpRouteParameter parameter;
                    parameter.Name = String(segment.Data() + 1, segment.Length() - 1);
                    parameter.Value = segments[requestIndex];
                    candidate.Parameters.PushBack(std::move(parameter));
                    ++requestIndex;
                    continue;
                }
                if (!(segment == segments[requestIndex])) { return false; }
                ++requestIndex;
            }
            return requestIndex == segments.Count();
        }

        /// <summary>追加十进制整数。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendInt(String& text, Int64 value)
        {
            if (value < 0)
            {
                text.PushBack('-');
                value = -value;
            }
            char buffer[24];
            SizeType length = 0;
            do
            {
                buffer[length++] = static_cast<char>('0' + value % 10);
                value /= 10;
            } while (value != 0 && length < 24);
            while (length > 0) { text.PushBack(buffer[--length]); }
        }

        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>设置带名字的错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="prefix">前缀。</param>
        /// <param name="name">名字。</param>
        static void SetNamedError(String* error, const char* prefix, const String& name)
        {
            if (error == nullptr) { return; }
            String text(prefix);
            text.Append(name);
            *error = std::move(text);
        }

        /// <summary>已注册路由。</summary>
        Collections::List<HttpRoute> routes;
    };
}  // namespace ASL::Net

#endif  // ASL_NET_HTTPROUTER_H
