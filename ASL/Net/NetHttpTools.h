// ASL/Net/NetHttpTools.h
// HTTP 头、状态、协商、缓存、范围与 Cookie 工具（由 26 个单类小头合并）
#ifndef ASL_NET_NETHTTPTOOLS_H
#define ASL_NET_NETHTTPTOOLS_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "NetUrlTools.h"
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

    /// <summary>HTTP 状态码分类与原因短语工具。</summary>
    class HttpStatusReason final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpStatusReason() = delete;

        /// <summary>返回常见状态码的标准原因短语。</summary>
        /// <param name="code">三位状态码。</param>
        /// <returns>原因短语；未知返回空视图。</returns>
        [[nodiscard]] static StringView Reason(Int32 code) noexcept
        {
            switch (code)
            {
            case 100: return StringView("Continue");
            case 101: return StringView("Switching Protocols");
            case 200: return StringView("OK");
            case 201: return StringView("Created");
            case 202: return StringView("Accepted");
            case 204: return StringView("No Content");
            case 206: return StringView("Partial Content");
            case 301: return StringView("Moved Permanently");
            case 302: return StringView("Found");
            case 304: return StringView("Not Modified");
            case 307: return StringView("Temporary Redirect");
            case 308: return StringView("Permanent Redirect");
            case 400: return StringView("Bad Request");
            case 401: return StringView("Unauthorized");
            case 403: return StringView("Forbidden");
            case 404: return StringView("Not Found");
            case 405: return StringView("Method Not Allowed");
            case 408: return StringView("Request Timeout");
            case 409: return StringView("Conflict");
            case 413: return StringView("Payload Too Large");
            case 415: return StringView("Unsupported Media Type");
            case 426: return StringView("Upgrade Required");
            case 429: return StringView("Too Many Requests");
            case 500: return StringView("Internal Server Error");
            case 502: return StringView("Bad Gateway");
            case 503: return StringView("Service Unavailable");
            case 504: return StringView("Gateway Timeout");
            default: return StringView();
            }
        }

        /// <summary>返回状态码所属类别（1-5）。</summary>
        /// <param name="code">状态码。</param>
        /// <returns>类别编号；非法返回 0。</returns>
        [[nodiscard]] static Int32 ClassOf(Int32 code) noexcept
        {
            return code >= 100 && code <= 599 ? code / 100 : 0;
        }

        /// <summary>判断响应状态码是否默认可缓存。</summary>
        /// <param name="code">状态码。</param>
        /// <returns>可缓存返回 true。</returns>
        [[nodiscard]] static bool IsCacheable(Int32 code) noexcept
        {
            return code == 200 || code == 203 || code == 204 || code == 206 ||
                   code == 300 || code == 301 || code == 404 || code == 405 ||
                   code == 410 || code == 414 || code == 501;
        }

        /// <summary>判断状态码是否适合客户端重试。</summary>
        /// <param name="code">状态码。</param>
        /// <returns>可重试返回 true。</returns>
        [[nodiscard]] static bool IsRetryable(Int32 code) noexcept
        {
            return code == 408 || code == 429 || code == 500 || code == 502 ||
                   code == 503 || code == 504;
        }

        /// <summary>判断是否为 3xx 重定向状态码。</summary>
        /// <param name="code">状态码。</param>
        /// <returns>3xx 返回 true。</returns>
        [[nodiscard]] static bool IsRedirect(Int32 code) noexcept
        {
            return code >= 300 && code <= 399;
        }

    };

    /// <summary>Accept 与质量值协商工具。</summary>
    class HttpAcceptParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpAcceptParse() = delete;

        /// <summary>解析单个带 q 参数的 Accept 媒体范围。</summary>
        /// <param name="range">形如 text/html;q=0.8 的范围。</param>
        /// <param name="type">输出主类型。</param>
        /// <param name="subtype">输出子类型。</param>
        /// <param name="quality">输出质量值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseMediaRange(StringView range, String& type, String& subtype, double& quality) noexcept
        {
            type.Clear(); subtype.Clear(); quality = 1.0;
            const SizeType semi = range.IndexOf(';');
            const StringView main = semi == InvalidIndex ? range : range.SubView(0, semi);
            const SizeType slash = main.IndexOf('/');
            if (slash == InvalidIndex || slash == 0 || slash + 1 >= main.Length()) { return false; }
            type = String(main.SubView(0, slash));
            subtype = String(main.SubView(slash + 1));
            if (semi != InvalidIndex)
            {
                const StringView param = range.SubView(semi + 1).Trim();
                if (param.Length() < 2 || (param[0] != 'q' && param[0] != 'Q') || param[1] != '=') { return false; }
                const StringView q = param.SubView(2);
                if (q.IsEmpty()) { return false; }
                // RFC7231：qvalue 形如 0[.ddd] 或 1[.000]，小数最多 3 位；q=0 表示明确拒绝。
                double whole = 0.0, frac = 0.0, scale = 10.0;
                bool dot = false;
                SizeType intDigits = 0, fracDigits = 0;
                for (SizeType i = 0; i < q.Length(); ++i)
                {
                    if (q[i] >= '0' && q[i] <= '9')
                    {
                        const double digit = static_cast<double>(q[i] - '0');
                        if (dot)
                        {
                            if (++fracDigits > 3) { return false; }
                            frac += digit / scale; scale *= 10.0;
                        }
                        else
                        {
                            if (++intDigits > 1) { return false; }
                            whole = whole * 10.0 + digit;
                        }
                    }
                    else if (q[i] == '.' && !dot) { dot = true; }
                    else { return false; }
                }
                quality = whole + frac;
                if (quality < 0.0 || quality > 1.0) { return false; }
            }
            return true;
        }

        /// <summary>判断媒体范围是否匹配具体媒体类型（支持通配符）。</summary>
        /// <param name="range">媒体范围（可含 q 参数）。</param>
        /// <param name="mediaType">形如 text/html 的媒体类型。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Matches(StringView range, StringView mediaType) noexcept
        {
            const SizeType semi = range.IndexOf(';');
            const StringView main = semi == InvalidIndex ? range : range.SubView(0, semi);
            const SizeType slash = main.IndexOf('/');
            const SizeType targetSlash = mediaType.IndexOf('/');
            if (slash == InvalidIndex || targetSlash == InvalidIndex) { return false; }
            const StringView rt = main.SubView(0, slash), rs = main.SubView(slash + 1);
            const StringView mt = mediaType.SubView(0, targetSlash), ms = mediaType.SubView(targetSlash + 1);
            if (rt != StringView("*") && rt != mt) { return false; }
            return rs == StringView("*") || rs == ms;
        }

        /// <summary>计算 Accept 头对指定媒体类型的最佳质量值。</summary>
        /// <param name="header">Accept 头值。</param>
        /// <param name="mediaType">目标媒体类型。</param>
        /// <returns>最高质量值；无匹配返回 0。</returns>
        [[nodiscard]] static double QualityOf(StringView header, StringView mediaType) noexcept
        {
            double best = 0.0;
            SizeType start = 0;
            for (SizeType i = 0; i <= header.Length(); ++i)
            {
                if (i != header.Length() && header[i] != ',') { continue; }
                const StringView item = header.SubView(start, i - start).Trim();
                String type, subtype; double q = 0.0;
                if (ParseMediaRange(item, type, subtype, q) && Matches(item, mediaType) && q > best) { best = q; }
                start = i + 1;
            }
            return best;
        }

        /// <summary>在候选媒体类型中按质量值选出最优项。</summary>
        /// <param name="candidates">候选媒体类型列表。</param>
        /// <param name="header">Accept 头值。</param>
        /// <returns>质量最高的候选；全不匹配返回空视图。</returns>
        [[nodiscard]] static StringView BestOf(const Collections::List<StringView>& candidates, StringView header) noexcept
        {
            double best = 0.0;
            StringView winner;
            for (SizeType i = 0; i < candidates.Count(); ++i)
            {
                const double q = QualityOf(header, candidates[i]);
                if (q > best) { best = q; winner = candidates[i]; }
            }
            return winner;
        }

        /// <summary>解析单个 q 参数质量值。</summary>
        /// <param name="text">形如 q=0.75 或 0.75 的文本。</param>
        /// <returns>质量值 0-1；非法返回 -1。</returns>
        [[nodiscard]] static double ParseQ(StringView text) noexcept
        {
            if (text.Length() >= 2 && text[0] == 'q' && text[1] == '=') { text = text.SubView(2); }
            if (text.IsEmpty() || text.Length() > 5) { return -1.0; }
            double value = 0.0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] >= '0' && text[i] <= '9') { value = value * 10 + (text[i] - '0'); }
                else if (text[i] == '.') { continue; }
                else { return -1.0; }
            }
            return value <= 100.0 ? value / 100.0 : -1.0;
        }

    };

    /// <summary>HTTP 缓存键构造与归一化工具。</summary>
    class HttpCacheKey final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpCacheKey() = delete;

        /// <summary>由方法、URI 与 Vary 头构造规范缓存键。</summary>
        /// <param name="method">请求方法。</param>
        /// <param name="uri">规范请求 URI。</param>
        /// <param name="varyHeader">Vary 头值（可空）。</param>
        /// <returns>缓存键文本。</returns>
        [[nodiscard]] static String Build(StringView method, StringView uri, StringView varyHeader) noexcept
        {
            StringBuilder out;
            out.Append(method); out.Append('|'); out.Append(uri);
            if (!varyHeader.IsEmpty()) { out.Append('|'); out.Append(varyHeader); }
            return out.ToStringMove();
        }

        /// <summary>将 Vary 头字段名去重并转为小写逗号分隔。</summary>
        /// <param name="vary">Vary 头值。</param>
        /// <returns>规范化后的 Vary 文本。</returns>
        [[nodiscard]] static String NormalizeVary(StringView vary) noexcept
        {
            Collections::List<String> seen;
            SizeType start = 0;
            for (SizeType i = 0; i <= vary.Length(); ++i)
            {
                if (i != vary.Length() && vary[i] != ',') { continue; }
                const StringView token = vary.SubView(start, i - start).Trim();
                if (!token.IsEmpty())
                {
                    String lower;
                    for (SizeType k = 0; k < token.Length(); ++k)
                    {
                        char c = token[k];
                        if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c + 32); }
                        lower.PushBack(c);
                    }
                    bool found = false;
                    for (SizeType k = 0; k < seen.Count(); ++k) { if (seen[k] == lower) { found = true; break; } }
                    if (!found) { seen.Add(lower); }
                }
                start = i + 1;
            }
            StringBuilder out;
            for (SizeType i = 0; i < seen.Count(); ++i)
            {
                if (i > 0) { out.Append(StringView(", ")); }
                out.Append(seen[i]);
            }
            return out.ToStringMove();
        }

        /// <summary>对缓存键计算稳定 64 位哈希。</summary>
        /// <param name="key">缓存键文本。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 Hash(StringView key) noexcept
        {
            UInt64 h = 0xCBF29CE484222325ull;
            for (SizeType i = 0; i < key.Length(); ++i)
            {
                h ^= static_cast<UInt64>(static_cast<unsigned char>(key[i]));
                h *= 0x100000001B3ull;
            }
            return h;
        }

        /// <summary>判断 Vary 头是否包含通配符星号。</summary>
        /// <param name="vary">Vary 头值。</param>
        /// <returns>含星号返回 true。</returns>
        [[nodiscard]] static bool IsVaryStar(StringView vary) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i <= vary.Length(); ++i)
            {
                if (i != vary.Length() && vary[i] != ',') { continue; }
                if (vary.SubView(start, i - start).Trim() == StringView("*")) { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>判断请求方法是否允许响应缓存。</summary>
        /// <param name="method">请求方法。</param>
        /// <returns>GET 或 HEAD 返回 true。</returns>
        [[nodiscard]] static bool IsCacheableMethod(StringView method) noexcept
        {
            return method == StringView("GET") || method == StringView("HEAD");
        }

    };

    /// <summary>HTTP 指数退避与重试策略工具。</summary>
    class HttpRetryPolicy final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpRetryPolicy() = delete;

        /// <summary>计算指数退避毫秒数（含饱和上限）。</summary>
        /// <param name="attempt">零基重试序号。</param>
        /// <param name="baseMs">基础等待毫秒。</param>
        /// <param name="maxMs">最大等待毫秒。</param>
        /// <returns>等待毫秒数。</returns>
        [[nodiscard]] static Int64 BackoffMs(Int32 attempt, Int64 baseMs, Int64 maxMs) noexcept
        {
            if (attempt <= 0 || baseMs <= 0) { return 0; }
            Int64 result = baseMs;
            for (Int32 i = 1; i < attempt; ++i)
            {
                if (result >= maxMs / 2) { return maxMs; }
                result *= 2;
            }
            return result > maxMs ? maxMs : result;
        }

        /// <summary>计算带确定性抖动的退避毫秒数（半开区间减小重试同步）。</summary>
        /// <param name="attempt">零基重试序号。</param>
        /// <param name="baseMs">基础等待毫秒。</param>
        /// <param name="maxMs">最大等待毫秒。</param>
        /// <param name="token">抖动种子。</param>
        /// <returns>等待毫秒数。</returns>
        [[nodiscard]] static Int64 BackoffWithJitterMs(Int32 attempt, Int64 baseMs, Int64 maxMs, UInt32 token) noexcept
        {
            const Int64 full = BackoffMs(attempt, baseMs, maxMs);
            if (full <= 0) { return 0; }
            UInt32 x = token ^ 0x9E3779B9u;
            x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16;
            const Int64 half = full / 2;
            return half + static_cast<Int64>(x % static_cast<UInt32>(full - half));
        }

        /// <summary>按状态码与剩余次数判断是否重试。</summary>
        /// <param name="statusCode">响应状态码。</param>
        /// <param name="attempt">已尝试次数。</param>
        /// <param name="maxAttempts">最大尝试总数。</param>
        /// <returns>应重试返回 true。</returns>
        [[nodiscard]] static bool ShouldRetry(Int32 statusCode, Int32 attempt, Int32 maxAttempts) noexcept
        {
            if (attempt >= maxAttempts) { return false; }
            return HttpStatusReason::IsRetryable(statusCode);
        }

        /// <summary>解析 Retry-After 头中的整数秒数。</summary>
        /// <param name="text">Retry-After 头值。</param>
        /// <returns>秒数；非整数或非法返回 -1。</returns>
        [[nodiscard]] static Int64 ParseRetryAfterSeconds(StringView text) noexcept
        {
            if (text.IsEmpty() || text.Length() > 10) { return -1; }
            Int64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return -1; }
                value = value * 10 + (text[i] - '0');
                if (value > 86400000) { return -1; }
            }
            return value;
        }

        /// <summary>判断请求方法是否可安全重试。</summary>
        /// <param name="method">请求方法。</param>
        /// <returns>幂等方法返回 true。</returns>
        [[nodiscard]] static bool IsIdempotentMethod(StringView method) noexcept
        {
            return method == StringView("GET") || method == StringView("HEAD") ||
                   method == StringView("PUT") || method == StringView("DELETE") ||
                   method == StringView("OPTIONS") || method == StringView("TRACE");
        }

    };

    /// <summary>HTTP Range 区间合并与校验工具。</summary>
    class HttpRangeMerge final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpRangeMerge() = delete;

        /// <summary>解析 bytes=start-end 形式单区间。</summary>
        /// <param name="text">Range 头值。</param>
        /// <param name="start">输出起始偏移。</param>
        /// <param name="end">输出闭区间结束偏移。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseRange(StringView text, UInt64& start, UInt64& end) noexcept
        {
            if (text.Length() < 6 || !UrlSchemeValidate::EqualsAscii(text.SubView(0, 6), StringView("bytes="))) { return false; }
            StringView body = text.SubView(6);
            const SizeType dash = body.IndexOf('-');
            if (dash == InvalidIndex || dash == 0 || dash + 1 >= body.Length()) { return false; }
            const SizeType firstLen = dash;
            const SizeType secondLen = body.Length() - dash - 1;
            // 溢出防护：限制十进制位数，并在乘加前检查 UInt64 溢出。
            if (firstLen > 19 || secondLen > 19) { return false; }
            UInt64 s = 0, e = 0;
            for (SizeType i = 0; i < dash; ++i)
            {
                if (body[i] < '0' || body[i] > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(body[i] - '0');
                if (s > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull) { return false; }
                s = s * 10ull + digit;
            }
            for (SizeType i = dash + 1; i < body.Length(); ++i)
            {
                if (body[i] < '0' || body[i] > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(body[i] - '0');
                if (e > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull) { return false; }
                e = e * 10ull + digit;
            }
            if (s > e) { return false; }
            start = s; end = e;
            return true;
        }

        /// <summary>把范围结束偏移钳制到资源长度内。</summary>
        /// <param name="start">起始偏移。</param>
        /// <param name="end">请求的结束偏移。</param>
        /// <param name="totalLength">资源总长度。</param>
        /// <returns>钳制后的闭区间结束偏移；起点越界返回 start-1。</returns>
        [[nodiscard]] static UInt64 ClampEnd(UInt64 start, UInt64 end, UInt64 totalLength) noexcept
        {
            if (totalLength == 0 || start >= totalLength) { return start == 0 ? 0 : start - 1; }
            return end >= totalLength ? totalLength - 1 : end;
        }

        /// <summary>就地合并重叠或相邻的闭区间并按起点排序。</summary>
        /// <param name="ranges">待合并区间列表。</param>
        /// <returns>发生合并返回 true。</returns>
        [[nodiscard]] static bool Merge(Collections::List<std::pair<UInt64, UInt64>>& ranges) noexcept
        {
            if (ranges.Count() < 2) { return false; }
            for (SizeType i = 1; i < ranges.Count(); ++i)
            {
                for (SizeType j = i; j > 0 && ranges[j].first < ranges[j - 1].first; --j)
                {
                    const auto tmp = ranges[j]; ranges[j] = ranges[j - 1]; ranges[j - 1] = tmp;
                }
            }
            Collections::List<std::pair<UInt64, UInt64>> merged;
            merged.Add(ranges[0]);
            bool changed = false;
            for (SizeType i = 1; i < ranges.Count(); ++i)
            {
                auto& last = merged[merged.Count() - 1];
                if (ranges[i].first <= (last.second == UINT64_MAX ? UINT64_MAX : last.second + 1))
                {
                    if (ranges[i].second > last.second) { last.second = ranges[i].second; }
                    changed = true;
                }
                else { merged.Add(ranges[i]); }
            }
            if (changed) { ranges = merged; }
            return changed;
        }

        /// <summary>计算非重叠闭区间列表覆盖的总字节数。</summary>
        /// <param name="ranges">区间列表。</param>
        /// <returns>字节总数。</returns>
        [[nodiscard]] static UInt64 TotalBytes(const Collections::List<std::pair<UInt64, UInt64>>& ranges) noexcept
        {
            UInt64 total = 0;
            for (SizeType i = 0; i < ranges.Count(); ++i)
            {
                if (ranges[i].second >= ranges[i].first) { total += ranges[i].second - ranges[i].first + 1; }
            }
            return total;
        }

        /// <summary>判断请求范围对给定资源长度是否可满足。</summary>
        /// <param name="start">起始偏移。</param>
        /// <param name="end">请求的结束偏移。</param>
        /// <param name="totalLength">资源总长度。</param>
        /// <returns>首字节落在资源内返回 true。</returns>
        [[nodiscard]] static bool IsSatisfiable(UInt64 start, UInt64 end, UInt64 totalLength) noexcept
        {
            return totalLength > 0 && start < totalLength && end >= start;
        }

    };

    /// <summary>multipart/form-data 报文构建工具。</summary>
    class HttpMultipartBuild final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpMultipartBuild() = delete;

        /// <summary>由种子生成确定性 multipart 边界字符串。</summary>
        /// <param name="seed">种子值。</param>
        /// <returns>边界文本（不含前导双横线）。</returns>
        [[nodiscard]] static String Boundary(UInt32 seed) noexcept
        {
            UInt32 x = seed ^ 0xA5A5A5A5u;
            static const char kHex[] = "0123456789abcdef";
            char buf[24];
            for (SizeType i = 0; i < 24; ++i)
            {
                x ^= x << 13; x ^= x >> 17; x ^= x << 5;
                buf[i] = kHex[x & 0xFu];
            }
            return String("----ASLBoundary") + String(buf, 24);
        }

        /// <summary>构造单个 multipart 文本部件。</summary>
        /// <param name="name">表单字段名。</param>
        /// <param name="body">部件内容。</param>
        /// <param name="boundary">边界文本。</param>
        /// <returns>部件文本（含首尾 CRLF）。</returns>
        [[nodiscard]] static String Part(StringView name, StringView body, StringView boundary) noexcept
        {
            return String("--") + String(boundary) + String("\r\nContent-Disposition: form-data; name=\"") +
                   String(name) + String("\"\r\n\r\n") + String(body) + String("\r\n");
        }

        /// <summary>构造带文件名与内容类型的 multipart 文件部件。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="filename">文件名。</param>
        /// <param name="contentType">MIME 类型。</param>
        /// <param name="body">文件内容。</param>
        /// <param name="boundary">边界文本。</param>
        /// <returns>文件部件文本。</returns>
        [[nodiscard]] static String FilePart(StringView name, StringView filename, StringView contentType, StringView body, StringView boundary) noexcept
        {
            return String("--") + String(boundary) + String("\r\nContent-Disposition: form-data; name=\"") +
                   String(name) + String("\"; filename=\"") + String(filename) + String("\"\r\nContent-Type: ") +
                   String(contentType) + String("\r\n\r\n") + String(body) + String("\r\n");
        }

        /// <summary>构造 multipart 结束边界行。</summary>
        /// <param name="boundary">边界文本。</param>
        /// <returns>结束行文本。</returns>
        [[nodiscard]] static String Close(StringView boundary) noexcept
        {
            return String("--") + String(boundary) + String("--\r\n");
        }

        /// <summary>构造 multipart/form-data 的 Content-Type 头值。</summary>
        /// <param name="boundary">边界文本。</param>
        /// <returns>Content-Type 头值。</returns>
        [[nodiscard]] static String ContentType(StringView boundary) noexcept
        {
            return String("multipart/form-data; boundary=") + String(boundary);
        }

    };

    /// <summary>Set-Cookie 响应头构造与解析工具。</summary>
    class HttpCookieBuild final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpCookieBuild() = delete;

        /// <summary>构造 Set-Cookie 头值。</summary>
        /// <param name="name">Cookie 名。</param>
        /// <param name="value">Cookie 值。</param>
        /// <param name="httpOnly">是否 HttpOnly。</param>
        /// <param name="secure">是否 Secure。</param>
        /// <param name="sameSite">SameSite 属性值，可空。</param>
        /// <returns>Set-Cookie 头值文本。</returns>
        [[nodiscard]] static String Build(StringView name, StringView value, bool httpOnly, bool secure, StringView sameSite) noexcept
        {
            StringBuilder out;
            out.Append(name); out.Append('='); out.Append(value);
            if (secure) { out.Append(StringView("; Secure")); }
            if (httpOnly) { out.Append(StringView("; HttpOnly")); }
            if (!sameSite.IsEmpty()) { out.Append(StringView("; SameSite=")); out.Append(sameSite); }
            return out.ToStringMove();
        }

        /// <summary>提取 Set-Cookie 中的 Cookie 名。</summary>
        /// <param name="setCookie">Set-Cookie 头值。</param>
        /// <returns>Cookie 名视图；格式非法返回空视图。</returns>
        [[nodiscard]] static StringView NameOf(StringView setCookie) noexcept
        {
            const SizeType eq = setCookie.IndexOf('=');
            if (eq == InvalidIndex || eq == 0) { return StringView(); }
            return setCookie.SubView(0, eq).Trim();
        }

        /// <summary>提取 Set-Cookie 中的 Cookie 值。</summary>
        /// <param name="setCookie">Set-Cookie 头值。</param>
        /// <returns>Cookie 值视图；格式非法返回空视图。</returns>
        [[nodiscard]] static StringView ValueOf(StringView setCookie) noexcept
        {
            const SizeType eq = setCookie.IndexOf('=');
            if (eq == InvalidIndex || eq + 1 >= setCookie.Length()) { return StringView(); }
            const StringView rest = setCookie.SubView(eq + 1);
            const SizeType semi = rest.IndexOf(';');
            return (semi == InvalidIndex ? rest : rest.SubView(0, semi)).Trim();
        }

        /// <summary>判断 Set-Cookie 是否设置指定属性（大小写不敏感）。</summary>
        /// <param name="setCookie">Set-Cookie 头值。</param>
        /// <param name="attribute">属性名，如 HttpOnly。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool HasAttribute(StringView setCookie, StringView attribute) noexcept
        {
            const SizeType firstSemi = setCookie.IndexOf(';');
            if (firstSemi == InvalidIndex) { return false; }
            const StringView attrs = setCookie.SubView(firstSemi + 1);
            SizeType start = 0;
            for (SizeType i = 0; i <= attrs.Length(); ++i)
            {
                if (i != attrs.Length() && attrs[i] != ';') { continue; }
                const StringView part = attrs.SubView(start, i - start).Trim();
                const SizeType eq = part.IndexOf('=');
                const StringView key = eq == InvalidIndex ? part : part.SubView(0, eq);
                if (UrlSchemeValidate::EqualsAscii(key, attribute)) { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>校验 Cookie 名是否为合法 HTTP token。</summary>
        /// <param name="name">Cookie 名。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidName(StringView name) noexcept
        {
            return HttpHeaderBuild::IsToken(name);
        }

    };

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

    /// <summary>HTTP 日期解析与 IMF-fixdate 格式化工具。</summary>
    class HttpDateParseLite final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpDateParseLite() = delete;

        /// <summary>解析 IMF-fixdate 文本为 Unix 秒时间戳。</summary>
        /// <param name="text">形如 Sun, 06 Nov 1994 08:49:37 GMT 的日期。</param>
        /// <param name="epoch">输出 Unix 秒。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseImfFixdate(StringView text, Int64& epoch) noexcept
        {
            if (text.Length() < 29) { return false; }
            SizeType space = text.IndexOf(' ');
            if (space == InvalidIndex || space + 1 >= text.Length()) { return false; }
            StringView rest = text.SubView(space + 1);
            const SizeType s2 = rest.IndexOf(' ');
            if (s2 == InvalidIndex || s2 != 2) { return false; }
            UInt32 day = 0;
            for (SizeType i = 0; i < 2; ++i) { if (rest[i] < '0' || rest[i] > '9') { return false; } day = day * 10 + static_cast<UInt32>(rest[i] - '0'); }
            rest = rest.SubView(3);
            if (rest.Length() < 21) { return false; }
            static const char* kMonths[12] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
            Int32 month = 0;
            for (Int32 m = 0; m < 12; ++m) { if (rest.SubView(0, 3) == StringView(kMonths[m])) { month = m + 1; break; } }
            if (month == 0 || rest[3] != ' ') { return false; }
            UInt32 year = 0;
            for (SizeType i = 4; i < 8; ++i) { if (rest[i] < '0' || rest[i] > '9') { return false; } year = year * 10 + static_cast<UInt32>(rest[i] - '0'); }
            if (rest[8] != ' ' || rest[11] != ':' || rest[14] != ':' || rest[17] != ' ') { return false; }
            auto two = [&](SizeType at) -> Int32
            {
                if (rest[at] < '0' || rest[at] > '9' || rest[at + 1] < '0' || rest[at + 1] > '9') { return -1; }
                return (rest[at] - '0') * 10 + (rest[at + 1] - '0');
            };
            const Int32 hour = two(9), minute = two(12), second = two(15);
            if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 60 ||
                rest.SubView(18, 3) != StringView("GMT"))
            {
                return false;
            }
            // 日期合法性：年份范围、每月天数与闰年，以及星期名一致性。
            if (year < 1000 || year > 9999 || day < 1) { return false; }
            static const UInt8 kDaysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            UInt32 maxDay = kDaysInMonth[month - 1];
            if (month == 2 && ((year % 4u == 0 && year % 100u != 0) || year % 400u == 0)) { maxDay = 29; }
            if (day > maxDay) { return false; }
            static const char* kWeekdays[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
            const Int64 days = DaysFromCivil(static_cast<Int32>(year), month, static_cast<Int32>(day));
            const Int32 weekday = static_cast<Int32>(((days + 4) % 7 + 7) % 7);
            if (text.SubView(0, 3) != StringView(kWeekdays[weekday])) { return false; }
            epoch = days * 86400 + hour * 3600 + minute * 60 + second;
            return true;
        }

        /// <summary>将公历年月日转换为自 1970-01-01 起的天数。</summary>
        /// <param name="year">年份。</param>
        /// <param name="month">月份（1-12）。</param>
        /// <param name="day">日期（1-31）。</param>
        /// <returns>天数；可含负值。</returns>
        [[nodiscard]] static Int64 DaysFromCivil(Int32 year, Int32 month, Int32 day) noexcept
        {
            year -= month <= 2 ? 1 : 0;
            const Int32 era = (year >= 0 ? year : year - 399) / 400;
            const Int32 yoe = year - era * 400;
            const Int32 mp = month + (month > 2 ? -3 : 9);
            const Int32 doy = (153 * mp + 2) / 5 + day - 1;
            const Int32 doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
            return static_cast<Int64>(era) * 146097 + doe - 719468;
        }

        /// <summary>将 Unix 秒格式化为 IMF-fixdate 文本。</summary>
        /// <param name="epoch">Unix 秒时间戳。</param>
        /// <returns>形如 Sun, 06 Nov 1994 08:49:37 GMT 的文本。</returns>
        [[nodiscard]] static String FormatImfFixdate(Int64 epoch) noexcept
        {
            static const char* kDays[7] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
            static const char* kMonths[12] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
            Int64 days = epoch / 86400;
            Int32 sec = static_cast<Int32>(epoch % 86400);
            if (sec < 0) { sec += 86400; --days; }
            const Int32 hour = sec / 3600, minute = (sec % 3600) / 60, second = sec % 60;
            const Int32 dow = static_cast<Int32>((days + 4) % 7);
            Int32 z = static_cast<Int32>(days + 719468);
            const Int32 era = (z >= 0 ? z : z - 146096) / 146097;
            const Int32 doe = z - era * 146097;
            const Int32 yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
            const Int32 year = yoe + era * 400;
            const Int32 doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
            const Int32 mp = (5 * doy + 2) / 153;
            const Int32 day = doy - (153 * mp + 2) / 5 + 1;
            const Int32 month = mp + (mp < 10 ? 3 : -9);
            const Int32 y = year + (month <= 2 ? 1 : 0);
            char buf[64];
            const int n = std::snprintf(buf, sizeof(buf), "%s, %02d %s %04d %02d:%02d:%02d GMT",
                                        kDays[dow], day, kMonths[month - 1], y, hour, minute, second);
            return String(buf, static_cast<SizeType>(n));
        }

        /// <summary>判断文本是否为合法 IMF-fixdate。</summary>
        /// <param name="text">日期文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsHttpDate(StringView text) noexcept
        {
            Int64 epoch = 0;
            return ParseImfFixdate(text, epoch);
        }

        /// <summary>判断日期时间戳是否已过期。</summary>
        /// <param name="epoch">目标时间戳。</param>
        /// <param name="nowEpoch">当前时间戳。</param>
        /// <returns>已过期返回 true。</returns>
        [[nodiscard]] static bool IsExpired(Int64 epoch, Int64 nowEpoch) noexcept
        {
            return epoch <= nowEpoch;
        }

    };

    /// <summary>WWW-Authenticate 挑战头解析工具。</summary>
    class HttpAuthChallenge final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpAuthChallenge() = delete;

        /// <summary>提取认证挑战的方案名。</summary>
        /// <param name="challenge">WWW-Authenticate 头值。</param>
        /// <returns>方案名视图；空输入返回空视图。</returns>
        [[nodiscard]] static StringView Scheme(StringView challenge) noexcept
        {
            const SizeType space = challenge.IndexOf(' ');
            return space == InvalidIndex ? challenge.Trim() : challenge.SubView(0, space).Trim();
        }

        /// <summary>判断挑战头是否使用指定认证方案。</summary>
        /// <param name="challenge">挑战头值。</param>
        /// <param name="expected">期望方案名。</param>
        /// <returns>方案匹配返回 true。</returns>
        [[nodiscard]] static bool IsScheme(StringView challenge, StringView expected) noexcept
        {
            return UrlSchemeValidate::EqualsAscii(Scheme(challenge), expected);
        }

        /// <summary>提取挑战头中的带引号或无引号参数值。</summary>
        /// <param name="challenge">挑战头值。</param>
        /// <param name="key">参数名。</param>
        /// <returns>参数值视图；不存在返回空视图。</returns>
        [[nodiscard]] static StringView Param(StringView challenge, StringView key) noexcept
        {
            const SizeType first = challenge.IndexOf(' ');
            if (first == InvalidIndex) { return StringView(); }
            const StringView params = challenge.SubView(first + 1);
            SizeType start = 0;
            for (SizeType i = 0; i <= params.Length(); ++i)
            {
                if (i != params.Length() && params[i] != ',') { continue; }
                const StringView part = params.SubView(start, i - start).Trim();
                const SizeType eq = part.IndexOf('=');
                if (eq != InvalidIndex && UrlSchemeValidate::EqualsAscii(part.SubView(0, eq).Trim(), key))
                {
                    StringView value = part.SubView(eq + 1).Trim();
                    if (value.Length() >= 2 && value[0] == '"' && value[value.Length() - 1] == '"')
                    {
                        value = value.SubView(1, value.Length() - 2);
                    }
                    return value;
                }
                start = i + 1;
            }
            return StringView();
        }

        /// <summary>判断挑战头是否包含指定参数。</summary>
        /// <param name="challenge">挑战头值。</param>
        /// <param name="key">参数名。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool HasParam(StringView challenge, StringView key) noexcept
        {
            const SizeType first = challenge.IndexOf(' ');
            if (first == InvalidIndex) { return false; }
            const StringView params = challenge.SubView(first + 1);
            SizeType start = 0;
            for (SizeType i = 0; i <= params.Length(); ++i)
            {
                if (i != params.Length() && params[i] != ',') { continue; }
                const StringView part = params.SubView(start, i - start).Trim();
                const SizeType eq = part.IndexOf('=');
                const StringView k = eq == InvalidIndex ? part : part.SubView(0, eq).Trim();
                if (UrlSchemeValidate::EqualsAscii(k, key)) { return true; }
                start = i + 1;
            }
            return false;
        }

        /// <summary>提取挑战头中的 realm 参数。</summary>
        /// <param name="challenge">挑战头值。</param>
        /// <returns>realm 文本；未指定返回空视图。</returns>
        [[nodiscard]] static StringView Realm(StringView challenge) noexcept
        {
            return Param(challenge, StringView("realm"));
        }

    };

    /// <summary>Content-Type 媒体类型与参数解析工具。</summary>
    class HttpMediaTypeParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpMediaTypeParse() = delete;

        /// <summary>拆分媒体类型主类型与子类型（忽略参数）。</summary>
        /// <param name="header">Content-Type 头值。</param>
        /// <param name="type">输出主类型。</param>
        /// <param name="subtype">输出子类型。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Split(StringView header, String& type, String& subtype) noexcept
        {
            type.Clear(); subtype.Clear();
            const SizeType semi = header.IndexOf(';');
            const StringView main = (semi == InvalidIndex ? header : header.SubView(0, semi)).Trim();
            const SizeType slash = main.IndexOf('/');
            if (slash == InvalidIndex || slash == 0 || slash + 1 >= main.Length()) { return false; }
            if (!HttpHeaderBuild::IsToken(main.SubView(0, slash)) || !HttpHeaderBuild::IsToken(main.SubView(slash + 1))) { return false; }
            type = String(main.SubView(0, slash));
            subtype = String(main.SubView(slash + 1));
            return true;
        }

        /// <summary>提取媒体类型参数值（大小写不敏感）。</summary>
        /// <param name="header">Content-Type 头值。</param>
        /// <param name="key">参数名，如 charset。</param>
        /// <returns>参数值；未找到返回空视图。</returns>
        [[nodiscard]] static StringView Parameter(StringView header, StringView key) noexcept
        {
            const SizeType semi = header.IndexOf(';');
            if (semi == InvalidIndex) { return StringView(); }
            const StringView params = header.SubView(semi + 1);
            SizeType start = 0;
            for (SizeType i = 0; i <= params.Length(); ++i)
            {
                if (i != params.Length() && params[i] != ';') { continue; }
                const StringView part = params.SubView(start, i - start).Trim();
                const SizeType eq = part.IndexOf('=');
                if (eq != InvalidIndex && UrlSchemeValidate::EqualsAscii(part.SubView(0, eq).Trim(), key))
                {
                    StringView value = part.SubView(eq + 1).Trim();
                    if (value.Length() >= 2 && value[0] == '"' && value[value.Length() - 1] == '"')
                    { value = value.SubView(1, value.Length() - 2); }
                    return value;
                }
                start = i + 1;
            }
            return StringView();
        }

        /// <summary>提取 Content-Type 的 charset 参数。</summary>
        /// <param name="header">Content-Type 头值。</param>
        /// <returns>字符集名；未指定返回空视图。</returns>
        [[nodiscard]] static StringView Charset(StringView header) noexcept
        {
            return Parameter(header, StringView("charset"));
        }

        /// <summary>判断是否为 application/json 类型（含 +json 后缀）。</summary>
        /// <param name="header">Content-Type 头值。</param>
        /// <returns>JSON 类型返回 true。</returns>
        [[nodiscard]] static bool IsJson(StringView header) noexcept
        {
            String type, subtype;
            if (!Split(header, type, subtype)) { return false; }
            return UrlSchemeValidate::EqualsAscii(StringView(type.Data(), type.Length()), StringView("application")) &&
                   (UrlSchemeValidate::EqualsAscii(StringView(subtype.Data(), subtype.Length()), StringView("json")) ||
                    subtype.Length() > 5 && UrlSchemeValidate::EqualsAscii(StringView(subtype.Data() + subtype.Length() - 5, 5), StringView("+json")));
        }

        /// <summary>返回不含分号参数的纯媒体类型。</summary>
        /// <param name="header">Content-Type 头值。</param>
        /// <returns>纯媒体类型文本。</returns>
        [[nodiscard]] static String StripParameters(StringView header) noexcept
        {
            const SizeType semi = header.IndexOf(';');
            return String((semi == InvalidIndex ? header : header.SubView(0, semi)).Trim());
        }

    };

    /// <summary>HTTP 头部名规范化工具。</summary>
    class HeaderCaseNorm final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderCaseNorm() = delete;
        /// <summary>HTTP 头部名规范化（原地修改）。</summary>
        /// <param name="name">待处理字符串。</param>
        /// <returns>无返回值。</returns>
        static void Apply(String& name) noexcept
        {
                for (SizeType i = 0; i < name.Length(); ++i)
                {
                    if (name[i] >= 'A' && name[i] <= 'Z') { name[i] = static_cast<char>(name[i] + 32); }
                }
        }
        /// <summary>HTTP 头部名规范化并返回新串。</summary>
        /// <param name="input">输入视图。</param>
        /// <returns>处理结果。</returns>
        [[nodiscard]] static String Convert(StringView input) noexcept
        {
                String copy(input);
                Apply(copy);
                return copy;
        }
        /// <summary>判定两个字符串经处理后的结果是否一致。</summary>
        /// <param name="left">左侧文本。</param>
        /// <param name="right">右侧文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool Equivalent(StringView left, StringView right) noexcept
        {
            return Convert(left) == Convert(right);
        }
        /// <summary>判定文本经裁剪后是否为空。</summary>
        /// <param name="input">输入视图。</param>
        /// <returns>结果为空返回 true。</returns>
        [[nodiscard]] static bool IsEmpty(StringView input) noexcept
        {
            return Convert(input).IsEmpty();
        }
    };

    /// <summary>HTTP q 值解析工具。</summary>
    class HeaderQuality final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderQuality() = delete;
        /// <summary>解析 q 参数值（0 到 1，非法返回 -1）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>质量值或 -1。</returns>
        [[nodiscard]] static double Parse(StringView text) noexcept
        {
                if (text.IsEmpty() || text[0] != 'q') { return -1.0; }
                SizeType pos = 1;
                while (pos < text.Length() && (text[pos] == ' ' || text[pos] == '\t')) { ++pos; }
                if (pos >= text.Length() || text[pos] != '=') { return -1.0; }
                ++pos;
                while (pos < text.Length() && (text[pos] == ' ' || text[pos] == '\t')) { ++pos; }
                double value = 0.0;
                SizeType digits = 0;
                while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
                {
                    value = value * 10.0 + (text[pos] - '0');
                    ++pos; ++digits;
                    if (value > 1.0) { return -1.0; }
                }
                if (digits == 0) { return -1.0; }
                if (pos < text.Length() && text[pos] == '.')
                {
                    ++pos;
                    double scale = 0.1;
                    while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
                    {
                        value += (text[pos] - '0') * scale;
                        scale *= 0.1;
                        ++pos;
                    }
                }
                return value <= 1.0 ? value : -1.0;
        }
        /// <summary>判定 q 值是否达到阈值。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>达到阈值返回 true。</returns>
        [[nodiscard]] static bool IsAcceptable(StringView text, double threshold) noexcept
        {
            const double q = Parse(text); return q >= 0.0 && q >= threshold;
        }
        /// <summary>无 q 参数时返回默认质量 1.0，否则返回解析值。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>质量值。</returns>
        [[nodiscard]] static double Default(StringView text) noexcept
        {
            return text.IsEmpty() ? 1.0 : Parse(text);
        }
        /// <summary>判定文本是否含 q 参数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>包含 q= 前缀返回 true。</returns>
        [[nodiscard]] static bool HasQuality(StringView text) noexcept
        {
            return !text.IsEmpty() && text[0] == 'q' && text.Contains(StringView("q="));
        }
    };

    /// <summary>HTTP 逗号分隔令牌统计工具。</summary>
    class HeaderTokenSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderTokenSplit() = delete;
        /// <summary>统计逗号分隔的非空令牌数（忽略首尾空白）。</summary>
        /// <param name="text">输入头部值。</param>
        /// <returns>令牌个数。</returns>
        [[nodiscard]] static SizeType Count(StringView text) noexcept
        {
                SizeType count = 0, start = 0;
                for (SizeType i = 0; i <= text.Length(); ++i)
                {
                    if (i != text.Length() && text[i] != ',') { continue; }
                    StringView token = text.SubView(start, i - start).Trim();
                    if (!token.IsEmpty()) { ++count; }
                    start = i + 1;
                }
                return count;
        }
        /// <summary>取第 index 个非空令牌的裁剪视图。</summary>
        /// <param name="text">输入头部值。</param>
        /// <param name="index">零基序号。</param>
        /// <returns>令牌视图；越界返回空视图。</returns>
        [[nodiscard]] static StringView At(StringView text, SizeType index) noexcept
        {
                SizeType seen = 0, start = 0;
                for (SizeType i = 0; i <= text.Length(); ++i)
                {
                    if (i != text.Length() && text[i] != ',') { continue; }
                    StringView token = text.SubView(start, i - start).Trim();
                    if (!token.IsEmpty())
                    {
                        if (seen == index) { return token; }
                        ++seen;
                    }
                    start = i + 1;
                }
                return StringView();
        }
        /// <summary>判定令牌集合中是否含指定令牌（ASCII 大小写不敏感）。</summary>
        /// <param name="text">输入头部值。</param>
        /// <param name="target">目标令牌。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool ContainsToken(StringView text, StringView target) noexcept
        {
                SizeType start = 0;
                for (SizeType i = 0; i <= text.Length(); ++i)
                {
                    if (i != text.Length() && text[i] != ',') { continue; }
                    StringView token = text.SubView(start, i - start).Trim();
                    if (token.Length() == target.Length())
                    {
                        bool equal = true;
                        for (SizeType k = 0; k < token.Length(); ++k)
                        {
                            if ((token[k] | 32) != (target[k] | 32)) { equal = false; break; }
                        }
                        if (equal) { return true; }
                    }
                    start = i + 1;
                }
                return false;
        }
        /// <summary>把两个令牌用逗号连接（空白令牌跳过）。</summary>
        /// <param name="first">第一令牌。</param>
        /// <param name="second">第二令牌。</param>
        /// <returns>连接结果。</returns>
        [[nodiscard]] static String Join(StringView first, StringView second) noexcept
        {
                String result(first);
                if (!first.IsEmpty() && !second.IsEmpty()) { result.PushBack(','); }
                result.Append(second);
                return result;
        }
    };

    /// <summary>HTTP 头部值空白裁剪工具。</summary>
    class HeaderValueTrim final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HeaderValueTrim() = delete;
        /// <summary>HTTP 头部值空白裁剪（原地修改）。</summary>
        /// <param name="value">待处理字符串。</param>
        /// <returns>无返回值。</returns>
        static void Apply(String& value) noexcept
        {
                SizeType begin = 0;
                while (begin < value.Length() && (value[begin] == ' ' || value[begin] == '\t')) { ++begin; }
                SizeType end = value.Length();
                while (end > begin && (value[end - 1] == ' ' || value[end - 1] == '\t')) { --end; }
                value = value.SubString(begin, end - begin);
        }
        /// <summary>HTTP 头部值空白裁剪并返回新串。</summary>
        /// <param name="input">输入视图。</param>
        /// <returns>处理结果。</returns>
        [[nodiscard]] static String Convert(StringView input) noexcept
        {
                String copy(input);
                Apply(copy);
                return copy;
        }
        /// <summary>判定两个字符串经处理后的结果是否一致。</summary>
        /// <param name="left">左侧文本。</param>
        /// <param name="right">右侧文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool Equivalent(StringView left, StringView right) noexcept
        {
            return Convert(left) == Convert(right);
        }
        /// <summary>判定文本经裁剪后是否为空。</summary>
        /// <param name="input">输入视图。</param>
        /// <returns>结果为空返回 true。</returns>
        [[nodiscard]] static bool IsEmpty(StringView input) noexcept
        {
            return Convert(input).IsEmpty();
        }
    };

    /// <summary>HTTP 头字段拆分工具。</summary>
    class HttpFieldSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpFieldSplit() = delete;
        /// <summary>按首个冒号拆分 HTTP 头行并裁剪两侧空白。</summary>
        /// <param name="line">头行文本。</param>
        /// <param name="name">输出字段名视图。</param>
        /// <param name="value">输出字段值视图。</param>
        /// <returns>存在非空字段名返回 true。</returns>
        [[nodiscard]] static bool Split(StringView line, StringView& name, StringView& value)
        {
            name = StringView();
            value = StringView();
            SizeType colon = InvalidIndex;
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                if (line[i] == ':') { colon = i; break; }
            }
            if (colon == InvalidIndex) { return false; }
            SizeType nameBegin = 0, nameEnd = colon;
            while (nameBegin < nameEnd && IsBlank(line[nameBegin])) { ++nameBegin; }
            while (nameEnd > nameBegin && IsBlank(line[nameEnd - 1])) { --nameEnd; }
            if (nameBegin == nameEnd) { return false; }
            SizeType valueBegin = colon + 1, valueEnd = line.Length();
            while (valueBegin < valueEnd && IsBlank(line[valueBegin])) { ++valueBegin; }
            while (valueEnd > valueBegin && IsBlank(line[valueEnd - 1])) { --valueEnd; }
            name = line.SubView(nameBegin, nameEnd - nameBegin);
            value = line.SubView(valueBegin, valueEnd - valueBegin);
            return true;
        }
    private:
        /// <summary>是否为空格或制表符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>空白返回 true。</returns>
        [[nodiscard]] static bool IsBlank(char ch) noexcept
        {
            return ch == ' ' || ch == '\t';
        }
    };

    /// <summary>X-Forwarded-For 解析工具。</summary>
    class HttpForwardedFor final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpForwardedFor() = delete;
        /// <summary>提取链中最左侧客户端地址（不含端口）。</summary>
        /// <param name="header">X-Forwarded-For 值。</param>
        /// <param name="address">输出地址。</param>
        /// <returns>存在有效条目返回 true。</returns>
        [[nodiscard]] static bool FirstClient(StringView header, String& address)
        {
            address.Clear();
            address.Reserve(header.Length());
            SizeType end = 0;
            while (end < header.Length() && header[end] != ',') { ++end; }
            StringView item = header.SubString(0, end);
            SizeType s = 0, e = item.Length();
            while (s < e && (item[s] == ' ' || item[s] == '\t')) { ++s; }
            while (e > s && (item[e - 1] == ' ' || item[e - 1] == '\t')) { --e; }
            item = item.SubString(s, e - s);
            if (item.IsEmpty()) { return false; }
            if (item[0] == '[')
            {
                SizeType close = 1;
                while (close < item.Length() && item[close] != ']') { ++close; }
                if (close >= item.Length()) { return false; }
                item = item.SubString(1, close - 1);
            }
            else
            {
                SizeType colons = 0;
                SizeType last = InvalidIndex;
                for (SizeType i = 0; i < item.Length(); ++i)
                {
                    if (item[i] == ':') { ++colons; last = i; }
                }
                if (colons == 1) { item = item.SubString(0, last); }
            }
            if (item.IsEmpty()) { return false; }
            for (SizeType i = 0; i < item.Length(); ++i)
            {
                const char ch = item[i];
                if (ch <= ' ' || ch >= 0x7F) { return false; }
                address.PushBack(ch);
            }
            return true;
        }
    };

    /// <summary>HTTP 标准方法属性查询。</summary>
    class HttpMethodTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpMethodTable() = delete;

        /// <summary>大小写不敏感归一为标准大写方法名。</summary>
        /// <param name="method">输入方法名。</param>
        /// <param name="canonical">输出标准方法名。</param>
        /// <returns>属于已知标准方法返回 true。</returns>
        [[nodiscard]] static bool Canonical(StringView method, String& canonical)
        {
            canonical.Clear();
            static const char* const names[] = {
                "GET", "HEAD", "POST", "PUT", "DELETE", "CONNECT", "OPTIONS",
                "TRACE", "PATCH"
            };
            for (const char* name : names)
            {
                if (EqualsIgnoreCase(method, StringView(name)))
                {
                    canonical = String(name);
                    return true;
                }
            }
            return false;
        }

        /// <summary>判断是否为安全方法。</summary>
        /// <param name="method">方法名。</param>
        /// <returns>GET/HEAD/OPTIONS/TRACE 返回 true。</returns>
        [[nodiscard]] static bool IsSafe(StringView method) noexcept
        {
            return EqualsIgnoreCase(method, StringView("GET")) ||
                   EqualsIgnoreCase(method, StringView("HEAD")) ||
                   EqualsIgnoreCase(method, StringView("OPTIONS")) ||
                   EqualsIgnoreCase(method, StringView("TRACE"));
        }

        /// <summary>判断是否为幂等方法。</summary>
        /// <param name="method">方法名。</param>
        /// <returns>安全方法或 PUT/DELETE 返回 true。</returns>
        [[nodiscard]] static bool IsIdempotent(StringView method) noexcept
        {
            return IsSafe(method) ||
                   EqualsIgnoreCase(method, StringView("PUT")) ||
                   EqualsIgnoreCase(method, StringView("DELETE"));
        }

        /// <summary>判断是否属于标准方法表。</summary>
        /// <param name="method">方法名。</param>
        /// <returns>已知标准方法返回 true。</returns>
        [[nodiscard]] static bool IsKnown(StringView method) noexcept
        {
            String canonical;
            return Canonical(method, canonical);
        }

    private:
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>忽略大小写一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'a' && a <= 'z') { a = static_cast<char>(a - 'a' + 'A'); }
                if (b >= 'a' && b <= 'z') { b = static_cast<char>(b - 'a' + 'A'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };

    /// <summary>HTTP 请求行解析工具。</summary>
    class HttpRequestLine final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpRequestLine() = delete;
        /// <summary>按空格拆分 HTTP 请求行为方法、目标与版本三段。</summary>
        /// <param name="line">请求行文本。</param>
        /// <param name="method">输出请求方法。</param>
        /// <param name="target">输出请求目标。</param>
        /// <param name="version">输出协议版本。</param>
        /// <returns>恰好三段且均非空返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView line, String& method, String& target, String& version)
        {
            method.Clear(); target.Clear(); version.Clear();
            SizeType spaces[2] = {InvalidIndex, InvalidIndex}, count = 0;
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                if (line[i] == ' ')
                {
                    if (count == 2) { return false; }
                    spaces[count++] = i;
                }
            }
            if (count != 2) { return false; }
            for (SizeType k = 0; k < spaces[0]; ++k) { method.PushBack(line[k]); }
            for (SizeType k = spaces[0] + 1; k < spaces[1]; ++k) { target.PushBack(line[k]); }
            for (SizeType k = spaces[1] + 1; k < line.Length(); ++k) { version.PushBack(line[k]); }
            return !method.IsEmpty() && !target.IsEmpty() && !version.IsEmpty();
        }
    };

    /// <summary>HTTP 状态码类别工具。</summary>
    class HttpStatusClass final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpStatusClass() = delete;
        /// <summary>返回 HTTP 状态码所属的 1xx-5xx 类别号。</summary>
        /// <param name="status">三位状态码。</param>
        /// <returns>1 到 5 表示有效类别，其余返回 0。</returns>
        [[nodiscard]] static UInt8 ClassOf(UInt16 status)
        {
            if (status < 100 || status > 599) { return 0; }
            return static_cast<UInt8>(status / 100);
        }
        /// <summary>判断状态码是否属于 2xx 成功类别。</summary>
        /// <param name="status">三位状态码。</param>
        /// <returns>2xx 返回 true。</returns>
        [[nodiscard]] static bool IsSuccess(UInt16 status) { return ClassOf(status) == 2; }
    };

    /// <summary>HTTP 状态码分类与原因短语工具。</summary>
    class HttpStatusText final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpStatusText() = delete;
        /// <summary>是否 2xx。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>2xx 返回 true。</returns>
        [[nodiscard]] static bool IsSuccess(int status) noexcept
        {
            return status >= 200 && status < 300;
        }
        /// <summary>是否 3xx。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>3xx 返回 true。</returns>
        [[nodiscard]] static bool IsRedirect(int status) noexcept
        {
            return status >= 300 && status < 400;
        }
        /// <summary>是否 4xx/5xx。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>错误返回 true。</returns>
        [[nodiscard]] static bool IsError(int status) noexcept
        {
            return status >= 400 && status < 600;
        }
        /// <summary>取原因短语视图。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>短语视图，未知返回 "Unknown"。</returns>
        [[nodiscard]] static StringView Reason(int status) noexcept
        {
            switch (status)
            {
            case 200: return StringView("OK");
            case 201: return StringView("Created");
            case 204: return StringView("No Content");
            case 301: return StringView("Moved Permanently");
            case 302: return StringView("Found");
            case 304: return StringView("Not Modified");
            case 400: return StringView("Bad Request");
            case 401: return StringView("Unauthorized");
            case 403: return StringView("Forbidden");
            case 404: return StringView("Not Found");
            case 429: return StringView("Too Many Requests");
            case 500: return StringView("Internal Server Error");
            case 502: return StringView("Bad Gateway");
            case 503: return StringView("Service Unavailable");
            default: return StringView("Unknown");
            }
        }
    };

    /// <summary>HTTP 版本解析工具。</summary>
    class HttpVersionParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpVersionParse() = delete;
        /// <summary>解析形如 HTTP/1.1 的协议版本串。</summary>
        /// <param name="version">版本文本。</param>
        /// <param name="major">输出主版本号。</param>
        /// <param name="minor">输出次版本号。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView version, UInt8& major, UInt8& minor)
        {
            if (version.Length() < 8) { return false; }
            if (version[0] != 'H' || version[1] != 'T' || version[2] != 'T' ||
                version[3] != 'P' || version[4] != '/') { return false; }
            SizeType i = 5;
            UInt32 m = 0, n = 0;
            bool hasMajor = false;
            while (i < version.Length() && version[i] >= '0' && version[i] <= '9')
            {
                m = m * 10 + static_cast<UInt32>(version[i] - '0');
                hasMajor = true;
                ++i;
            }
            if (!hasMajor || i >= version.Length() || version[i] != '.') { return false; }
            ++i;
            bool hasMinor = false;
            while (i < version.Length() && version[i] >= '0' && version[i] <= '9')
            {
                n = n * 10 + static_cast<UInt32>(version[i] - '0');
                hasMinor = true;
                ++i;
            }
            if (!hasMinor || i != version.Length() || m > 255 || n > 255) { return false; }
            major = static_cast<UInt8>(m);
            minor = static_cast<UInt8>(n);
            return true;
        }
    };

    /// <summary>HTTP Via 代理链解析工具内核。</summary>
    class HttpViaParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpViaParse() = delete;
        /// <summary>拆分单个 Via 跳字段。</summary>
        /// <param name="hop">单个 hop 文本。</param>
        /// <param name="protocol">输出协议。</param>
        /// <param name="host">输出主机标识。</param>
        /// <param name="comment">输出括号注释。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool SplitHop(StringView hop, StringView& protocol, StringView& host, StringView& comment)
        {
            SizeType p = 0;
            while (p < hop.Length() && hop[p] == ' ') { ++p; }
            SizeType space = p;
            while (space < hop.Length() && hop[space] != ' ' && hop[space] != '(') { ++space; }
            if (space == p) { return false; }
            protocol = hop.SubView(p, space - p);
            p = space;
            while (p < hop.Length() && hop[p] == ' ') { ++p; }
            space = p;
            while (space < hop.Length() && hop[space] != ' ' && hop[space] != '(') { ++space; }
            if (space == p) { return false; }
            host = hop.SubView(p, space - p);
            comment = hop.SubView(space);
            return true;
        }
        /// <summary>统计逗号分隔的代理跳数。</summary>
        /// <param name="headerValue">Via 头值。</param>
        /// <returns>跳数，格式非法返回 0。</returns>
        static SizeType CountHops(StringView headerValue)
        {
            if (headerValue.IsEmpty()) { return 0; }
            SizeType count = 0, i = 0;
            const SizeType headerValueLength = headerValue.Length();
            while (i < headerValueLength)
            {
                SizeType end = i;
                int depth = 0;
                while (end < headerValue.Length())
                {
                    const char ch = headerValue[end];
                    if (ch == '(') { ++depth; }
                    else if (ch == ')' && depth > 0) { --depth; }
                    else if (ch == ',' && depth == 0) { break; }
                    ++end;
                }
                StringView proto, host, comment;
                if (!SplitHop(headerValue.SubView(i, end - i), proto, host, comment)) { return 0; }
                ++count;
                if (end >= headerValue.Length()) { break; }
                i = end + 1;
                if (i >= headerValue.Length()) { return 0; }
            }
            return count;
        }
    };

    /// <summary>扩展名与 MIME 类型映射工具。</summary>
    class MimeTypeTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MimeTypeTable() = delete;
        /// <summary>按扩展名（不含点，忽略大小写）查 MIME。</summary>
        /// <param name="ext">扩展名。</param>
        /// <returns>MIME 视图，未知返回 application/octet-stream。</returns>
        [[nodiscard]] static StringView ForExtension(StringView ext) noexcept
        {
            char lower[8] = {};
            SizeType len = ext.Length() < 7 ? ext.Length() : 7;
            for (SizeType i = 0; i < len; ++i)
            {
                char ch = ext[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                lower[i] = ch;
            }
            const StringView view(lower, len);
            if (view == StringView("html") || view == StringView("htm")) { return StringView("text/html"); }
            if (view == StringView("css")) { return StringView("text/css"); }
            if (view == StringView("js")) { return StringView("text/javascript"); }
            if (view == StringView("json")) { return StringView("application/json"); }
            if (view == StringView("png")) { return StringView("image/png"); }
            if (view == StringView("jpg") || view == StringView("jpeg")) { return StringView("image/jpeg"); }
            if (view == StringView("svg")) { return StringView("image/svg+xml"); }
            if (view == StringView("txt")) { return StringView("text/plain"); }
            if (view == StringView("zip")) { return StringView("application/zip"); }
            if (view == StringView("gz")) { return StringView("application/gzip"); }
            return StringView("application/octet-stream");
        }
        /// <summary>是否 text/* 或常见文本类型。</summary>
        /// <param name="mime">MIME 类型。</param>
        /// <returns>文本返回 true。</returns>
        [[nodiscard]] static bool IsText(StringView mime) noexcept
        {
            if (mime.StartsWith(StringView("text/"))) { return true; }
            return mime == StringView("application/json") || mime == StringView("application/xml") ||
                   mime == StringView("application/javascript");
        }
        /// <summary>是否 image/*。</summary>
        /// <param name="mime">MIME 类型。</param>
        /// <returns>图片返回 true。</returns>
        [[nodiscard]] static bool IsImage(StringView mime) noexcept
        {
            return mime.StartsWith(StringView("image/"));
        }
    };

    /// <summary>HTTP 状态行（"HTTP/1.1 200 OK"）拆分。</summary>
    /// <remarks>
    /// 固定三段结构，版本与状态码都做位置校验，原因短语允许为空；
    /// 输出全部是视图，不产生字符串分配。
    /// </remarks>
    struct HttpStatusLine
    {
        /// <summary>主版本号。</summary>
        Int32 MajorVersion = 0;
        /// <summary>次版本号。</summary>
        Int32 MinorVersion = 0;
        /// <summary>状态码。</summary>
        Int32 StatusCode = 0;
        /// <summary>原因短语视图。</summary>
        StringView Reason;
    };

    /// <summary>状态行解析器。</summary>
    class StatusLineSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StatusLineSplit() = delete;
        /// <summary>解析状态行。</summary>
        /// <param name="line">整行文本（不含 CRLF）。</param>
        /// <param name="value">输出拆分结果。</param>
        /// <returns>格式合法返回 true。</returns>
        static bool Parse(StringView line, HttpStatusLine& value) noexcept
        {
            value = HttpStatusLine();
            const StringView text = line.Trim();
            if (text.Length() < 12) { return false; }
            if (!(text.Data()[0] == 'H' && text.Data()[1] == 'T' && text.Data()[2] == 'T'
                  && text.Data()[3] == 'P' && text.Data()[4] == '/'))
            {
                return false;
            }
            if (text.Data()[5] < '0' || text.Data()[5] > '9') { return false; }
            if (text.Data()[6] != '.') { return false; }
            if (text.Data()[7] < '0' || text.Data()[7] > '9') { return false; }
            if (text.Data()[8] != ' ') { return false; }
            Int32 status = 0;
            for (SizeType i = 9; i < 12; ++i)
            {
                const char ch = text.Data()[i];
                if (ch < '0' || ch > '9') { return false; }
                status = status * 10 + (ch - '0');
            }
            if (text.Length() > 12 && text.Data()[12] != ' ') { return false; }
            value.MajorVersion = text.Data()[5] - '0';
            value.MinorVersion = text.Data()[7] - '0';
            value.StatusCode = status;
            value.Reason = text.Length() > 13 ? text.SubString(13) : StringView();
            return true;
        }
        /// <summary>状态码分类（1xx-5xx，其它返回 0）。</summary>
        /// <param name="statusCode">状态码。</param>
        /// <returns>分类号。</returns>
        [[nodiscard]] static Int32 StatusClass(Int32 statusCode) noexcept
        {
            if (statusCode < 100 || statusCode > 599) { return 0; }
            return statusCode / 100;
        }
    };
}
#endif  // ASL_NET_NETHTTPTOOLS_H
