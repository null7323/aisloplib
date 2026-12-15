#pragma once

// ============================================================================
//  ASL/Net/Http/CachePolicy.h
//  HTTP 缓存新鲜度与条件请求决策（RFC 9111 / RFC 9110 §13）
//
//  为什么需要
//  --------------------------------------------------------------------------
//    Headers.h 已经能解析 Cache-Control / ETag 这类强类型头部值，但「拿到
//    这些值之后该不该用缓存、该不该回 304」仍散落在业务代码里，且很容易把
//    几条优先级写错。本头把决策收拢成一个函数 Evaluate。
//
//  关键优先级
//  --------------------------------------------------------------------------
//    1. 条件请求命中 → ReturnNotModified（If-None-Match 存在时**忽略**
//       If-Modified-Since，这是 RFC 9110 的硬性规则）；
//    2. no-store → BypassCache（连缓存都不该写）；
//    3. 仍在新鲜期 → ServeFresh；
//    4. 其余 → MustRevalidate。
//
//  新鲜度
//  --------------------------------------------------------------------------
//    lifetime = s-maxage（共享缓存）> max-age > Expires − ResponseTime > 0
//    age      = max(now − ResponseTime, Age 头)
//    no-cache 表示「每次必须验证」，因此即使未过期也不判为 fresh。
//
//  说明
//  --------------------------------------------------------------------------
//    * 所有时间按 UTC 的 Unix 秒比较，避免时区歧义；
//    * ETag 用弱比较（忽略 W/ 前缀），支持逗号列表与 *；
//    * If-Modified-Since 按秒精度比较（HTTP-date 本身只有秒精度）；
//    * 只做判定，不实现缓存存储。
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Time/DateTime.h"
#include "../../Time/TimeSpan.h"
#include "Headers.h"
#include "HttpDate.h"

#include <string>

namespace ASL::Net::Http
{
    /// <summary>缓存决策结果。</summary>
    enum class HttpCacheDecision : UInt8
    {
        /// <summary>no-store：不使用也不写入缓存。</summary>
        BypassCache,
        /// <summary>仍在新鲜期，可直接返回缓存副本。</summary>
        ServeFresh,
        /// <summary>需回源验证或重新获取。</summary>
        MustRevalidate,
        /// <summary>条件请求命中，返回 304 Not Modified。</summary>
        ReturnNotModified
    };

    /// <summary>一次缓存响应需要记录的元数据。</summary>
    struct HttpCacheSnapshot
    {
        /// <summary>收到响应的 UTC 时刻。</summary>
        Time::DateTime ResponseTimeUtc;
        /// <summary>Expires 头指定的过期时刻。</summary>
        Time::DateTime ExpiresUtc;
        /// <summary>Last-Modified 头指定的最后修改时刻。</summary>
        Time::DateTime LastModifiedUtc;
        /// <summary>是否设置了 Expires。</summary>
        bool HasExpires = false;
        /// <summary>是否设置了 Last-Modified。</summary>
        bool HasLastModified = false;
        /// <summary>响应里的 ETag（含引号或 W/ 前缀均可）。</summary>
        String ETag;
        /// <summary>Age 头（秒），没有则填 0。</summary>
        Int64 AgeSeconds = 0;
    };

    /// <summary>HTTP 缓存新鲜度与条件请求判定。</summary>
    class HttpCachePolicy final
    {
    private:
        /// <summary>去掉首尾空白。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>修剪后的文本。</returns>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            SizeType start = 0;
            SizeType end = text.size();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.substr(start, end - start);
        }

        /// <summary>把 ETag 规范化为「去掉 W/ 与首尾引号」的形式。</summary>
        /// <param name="tag">原始 ETag。</param>
        /// <returns>规范化后的值。</returns>
        [[nodiscard]] static std::string NormalizeTag(const std::string& tag)
        {
            std::string value = Trim(tag);
            if (value.size() >= 2 && (value[0] == 'W' || value[0] == 'w') && value[1] == '/')
            {
                value = Trim(value.substr(2));
            }
            if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
            {
                value = value.substr(1, value.size() - 2);
            }
            return value;
        }

        /// <summary>从 String 取 std::string（空串不触碰空指针）。</summary>
        /// <param name="text">字符串。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return text.IsEmpty()
                 ? std::string()
                 : std::string(text.Data(), text.Length());
        }

    public:
        /// <summary>计算响应的新鲜期长度。</summary>
        /// <param name="cacheControl">Cache-Control 头部值。</param>
        /// <param name="snapshot">响应元数据。</param>
        /// <param name="sharedCache">是否为共享（代理）缓存。</param>
        /// <returns>新鲜期；无明确指示时为零。</returns>
        [[nodiscard]] static Time::TimeSpan FreshnessLifetime(
            const Headers::CacheControlHeaderValue& cacheControl,
            const HttpCacheSnapshot& snapshot, bool sharedCache = false)
        {
            const Int64 unset = Headers::CacheControlHeaderValue::Unset;
            if (sharedCache && cacheControl.SharedMaxAgeSeconds() != unset)
            {
                return Time::TimeSpan::FromSeconds(cacheControl.SharedMaxAgeSeconds());
            }
            if (cacheControl.MaxAgeSeconds() != unset)
            {
                return Time::TimeSpan::FromSeconds(cacheControl.MaxAgeSeconds());
            }
            if (snapshot.HasExpires)
            {
                const double seconds =
                    (snapshot.ExpiresUtc - snapshot.ResponseTimeUtc).TotalSeconds();
                if (seconds > 0.0)
                {
                    return Time::TimeSpan::FromSeconds(static_cast<Int64>(seconds));
                }
            }
            return Time::TimeSpan::FromSeconds(0);
        }

        /// <summary>计算缓存副本的当前年龄。</summary>
        /// <param name="snapshot">响应元数据。</param>
        /// <param name="nowUtc">当前 UTC 时刻。</param>
        /// <returns>年龄（非负）。</returns>
        [[nodiscard]] static Time::TimeSpan CurrentAge(const HttpCacheSnapshot& snapshot,
                                                       const Time::DateTime& nowUtc)
        {
            const double apparent = (nowUtc - snapshot.ResponseTimeUtc).TotalSeconds();
            const double age = apparent > 0.0 ? apparent : 0.0;
            const double headerAge = snapshot.AgeSeconds > 0
                                   ? static_cast<double>(snapshot.AgeSeconds) : 0.0;
            return Time::TimeSpan::FromSeconds(
                static_cast<Int64>(age > headerAge ? age : headerAge));
        }

        /// <summary>缓存副本是否仍然新鲜。</summary>
        /// <param name="cacheControl">Cache-Control 头部值。</param>
        /// <param name="snapshot">响应元数据。</param>
        /// <param name="nowUtc">当前 UTC 时刻。</param>
        /// <param name="sharedCache">是否为共享缓存。</param>
        /// <returns>可直接使用时 true。</returns>
        [[nodiscard]] static bool IsFresh(
            const Headers::CacheControlHeaderValue& cacheControl,
            const HttpCacheSnapshot& snapshot, const Time::DateTime& nowUtc,
            bool sharedCache = false)
        {
            if (cacheControl.NoStore() || cacheControl.NoCache()) { return false; }
            const double lifetime = FreshnessLifetime(cacheControl, snapshot,
                                                      sharedCache).TotalSeconds();
            if (lifetime <= 0.0) { return false; }
            return CurrentAge(snapshot, nowUtc).TotalSeconds() < lifetime;
        }

        /// <summary>弱比较 If-None-Match 与响应 ETag。</summary>
        /// <param name="ifNoneMatch">If-None-Match 头部原文（可含列表 / W/ / *）。</param>
        /// <param name="etag">响应 ETag。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] static bool ETagMatches(const String& ifNoneMatch, const String& etag)
        {
            const std::string header = Trim(ToStd(ifNoneMatch));
            const std::string current = NormalizeTag(ToStd(etag));
            if (header.empty() || current.empty()) { return false; }
            if (header == "*") { return true; }
            SizeType start = 0;
            while (start <= header.size())
            {
                const SizeType comma = header.find(',', start);
                const std::string item = header.substr(
                    start, comma == std::string::npos ? std::string::npos : comma - start);
                if (NormalizeTag(item) == current) { return true; }
                if (comma == std::string::npos) { break; }
                start = comma + 1;
            }
            return false;
        }

        /// <summary>条件请求是否应返回 304。</summary>
        /// <param name="ifNoneMatch">If-None-Match 头部原文；为空表示未带。</param>
        /// <param name="ifModifiedSince">If-Modified-Since 头部原文；为空表示未带。</param>
        /// <param name="snapshot">响应元数据（ETag / Last-Modified）。</param>
        /// <returns>应返回 304 时 true。</returns>
        [[nodiscard]] static bool IsNotModified(const String& ifNoneMatch,
                                                const String& ifModifiedSince,
                                                const HttpCacheSnapshot& snapshot)
        {
            if (!ifNoneMatch.IsEmpty())
            {
                return ETagMatches(ifNoneMatch, snapshot.ETag);
            }
            if (ifModifiedSince.IsEmpty() || !snapshot.HasLastModified) { return false; }
            Time::DateTime since;
            if (!HttpDate::TryParse(ifModifiedSince, since)) { return false; }
            return snapshot.LastModifiedUtc.ToUnixTimeSeconds() <=
                   since.ToUnixTimeSeconds();
        }

        /// <summary>综合判定一次请求应走的缓存分支。</summary>
        /// <param name="cacheControl">响应里的 Cache-Control。</param>
        /// <param name="snapshot">缓存副本元数据。</param>
        /// <param name="nowUtc">当前 UTC 时刻。</param>
        /// <param name="ifNoneMatch">请求的 If-None-Match，可为空。</param>
        /// <param name="ifModifiedSince">请求的 If-Modified-Since，可为空。</param>
        /// <param name="sharedCache">是否为共享缓存。</param>
        /// <returns>缓存决策。</returns>
        [[nodiscard]] static HttpCacheDecision Evaluate(
            const Headers::CacheControlHeaderValue& cacheControl,
            const HttpCacheSnapshot& snapshot, const Time::DateTime& nowUtc,
            const String& ifNoneMatch = String(),
            const String& ifModifiedSince = String(), bool sharedCache = false)
        {
            const bool conditional = !ifNoneMatch.IsEmpty() || !ifModifiedSince.IsEmpty();
            if (conditional && IsNotModified(ifNoneMatch, ifModifiedSince, snapshot))
            {
                return HttpCacheDecision::ReturnNotModified;
            }
            if (cacheControl.NoStore()) { return HttpCacheDecision::BypassCache; }
            if (IsFresh(cacheControl, snapshot, nowUtc, sharedCache))
            {
                return HttpCacheDecision::ServeFresh;
            }
            return HttpCacheDecision::MustRevalidate;
        }
    };
}
