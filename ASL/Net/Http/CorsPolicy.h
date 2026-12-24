#pragma once

// ============================================================================
//  ASL/Net/Http/CorsPolicy.h
//  CORS 预检与响应头决策（Fetch §3.2 / RFC 6454 的 Origin 语义）
//
//  为什么需要
//  --------------------------------------------------------------------------
//    手写 CORS 最容易错在四处：Origin 白名单比较把端口与 scheme 漏掉、
//    Allow-Credentials 与 Access-Control-Allow-Origin: * 同时出现（浏览器
//    直接拒绝）、预检时未校验 Access-Control-Request-Headers、以及按 Origin
//    动态回显时忘记 Vary: Origin（导致 CDN 把某个站点的头发给另一个站点）。
//    本模块只做决策与头值生成，不碰 HTTP 传输。
//
//  规则
//  --------------------------------------------------------------------------
//    * 无 Origin → NoCorsHeaders（同源请求或服务端到服务端调用）；
//    * Origin 不在白名单 → Deny（不输出任何 CORS 头，让浏览器拦截）；
//    * 白名单支持精确 Origin、"*" 与 "*.example.com" 通配子域；
//    * 预检 = 显式标记 或 (OPTIONS 且带 Access-Control-Request-Method)；
//      预检会校验方法与请求头（safelist 头始终允许），任一不允许则 Deny；
//    * 凭据模式 + "*" 白名单时回显具体 Origin，绝不输出 "*" + credentials；
//    * 按 Origin 动态回显时 VaryOrigin = true（必须带 Vary: Origin）。
//
//  默认允许方法
//  --------------------------------------------------------------------------
//    GET / HEAD / POST（CORS-safelisted methods），AddAllowedMethod 追加。
//    Safelist 请求头：Accept / Accept-Language / Content-Language / Content-Type。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"

#include <string>
#include <vector>

namespace ASL::Net::Http
{
    /// <summary>CORS 处理结论。</summary>
    enum class CorsDecision : UInt8
    {
        /// <summary>无 Origin，无需输出 CORS 头。</summary>
        NoCorsHeaders,
        /// <summary>允许：按结果字段输出响应头。</summary>
        Allow,
        /// <summary>拒绝：不输出任何 CORS 头。</summary>
        Deny
    };

    /// <summary>一次请求里与 CORS 相关的输入。</summary>
    struct CorsRequest
    {
        /// <summary>Origin 请求头值；为空表示非 CORS 请求。</summary>
        String Origin;
        /// <summary>请求方法名（GET / POST / OPTIONS …）。</summary>
        String Method;
        /// <summary>Access-Control-Request-Method 头值。</summary>
        String AccessControlRequestMethod;
        /// <summary>Access-Control-Request-Headers 头值（逗号分隔）。</summary>
        String AccessControlRequestHeaders;
        /// <summary>显式标记为预检请求。</summary>
        bool IsPreflight = false;
    };

    /// <summary>应输出的 CORS 响应头值（空串表示不输出该项）。</summary>
    struct CorsResult
    {
        /// <summary>处理结论。</summary>
        CorsDecision Decision = CorsDecision::NoCorsHeaders;
        /// <summary>Access-Control-Allow-Origin。</summary>
        String AllowOrigin;
        /// <summary>Access-Control-Allow-Methods（仅预检）。</summary>
        String AllowMethods;
        /// <summary>Access-Control-Allow-Headers（仅预检）。</summary>
        String AllowHeaders;
        /// <summary>Access-Control-Expose-Headers（仅简单请求）。</summary>
        String ExposeHeaders;
        /// <summary>Access-Control-Max-Age（仅预检）。</summary>
        String MaxAge;
        /// <summary>是否输出 Access-Control-Allow-Credentials: true。</summary>
        bool AllowCredentials = false;
        /// <summary>是否必须输出 Vary: Origin。</summary>
        bool VaryOrigin = false;
    };

    /// <summary>CORS 策略配置与决策。</summary>
    class CorsPolicy final
    {
    private:
        /// <summary>Origin 白名单（已小写）。</summary>
        std::vector<std::string> origins_;
        /// <summary>允许的方法（大写）。</summary>
        std::vector<std::string> methods_;
        /// <summary>允许的请求头（小写）。</summary>
        std::vector<std::string> headers_;
        /// <summary>允许暴露的响应头（原始大小写）。</summary>
        std::vector<std::string> exposed_;
        /// <summary>是否允许凭据。</summary>
        bool allowCredentials_ = false;
        /// <summary>预检缓存秒数；0 表示不输出 Max-Age。</summary>
        Int32 maxAgeSeconds_ = 0;
        /// <summary>是否允许任意 Origin。</summary>
        bool allowAnyOrigin_ = false;

        /// <summary>ASCII 小写化。</summary>
        /// <param name="text">文本。</param>
        /// <returns>小写文本。</returns>
        [[nodiscard]] static std::string Lower(const std::string& text)
        {
            std::string result = text;
            for (char& c : result)
            {
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
            }
            return result;
        }

        /// <summary>ASCII 大写化。</summary>
        /// <param name="text">文本。</param>
        /// <returns>大写文本。</returns>
        [[nodiscard]] static std::string Upper(const std::string& text)
        {
            std::string result = text;
            for (char& c : result)
            {
                if (c >= 'a' && c <= 'z') { c = static_cast<char>(c - 'a' + 'A'); }
            }
            return result;
        }

        /// <summary>修剪首尾空白。</summary>
        /// <param name="text">文本。</param>
        /// <returns>修剪结果。</returns>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            SizeType start = 0;
            SizeType end = text.size();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.substr(start, end - start);
        }

        /// <summary>按逗号切分并修剪。</summary>
        /// <param name="text">原文。</param>
        /// <returns>分项列表。</returns>
        [[nodiscard]] static std::vector<std::string> SplitList(const std::string& text)
        {
            std::vector<std::string> result;
            std::string current;
            for (const char c : text)
            {
                if (c == ',')
                {
                    const std::string item = Trim(current);
                    if (!item.empty()) { result.push_back(item); }
                    current.clear();
                }
                else { current.push_back(c); }
            }
            const std::string item = Trim(current);
            if (!item.empty()) { result.push_back(item); }
            return result;
        }

        /// <summary>把 String 转字节串（空串不触碰空指针）。</summary>
        /// <param name="text">字符串。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return text.IsEmpty()
                 ? std::string()
                 : std::string(text.Data(), text.Length());
        }

        /// <summary>把字节串转 String。</summary>
        /// <param name="text">字节串。</param>
        /// <returns>字符串。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return text.empty()
                 ? String()
                 : String(text.data(), static_cast<SizeType>(text.size()));
        }

        /// <summary>把列表拼成逗号分隔文本。</summary>
        /// <param name="items">列表。</param>
        /// <returns>拼接结果。</returns>
        [[nodiscard]] static String Join(const std::vector<std::string>& items)
        {
            std::string result;
            const SizeType itemsSize = items.size();
            for (SizeType i = 0; i < itemsSize; ++i)
            {
                if (i != 0) { result += ", "; }
                result += items[i];
            }
            return MakeString(result);
        }

        /// <summary>从 Origin 中取出 host（去掉 scheme / 路径 / 端口）。</summary>
        /// <param name="origin">已小写的 Origin。</param>
        /// <returns>host；解析失败返回空串。</returns>
        [[nodiscard]] static std::string OriginHost(const std::string& origin)
        {
            const SizeType scheme = origin.find("://");
            const SizeType hostStart = scheme == std::string::npos ? 0 : scheme + 3;
            SizeType hostEnd = origin.find('/', hostStart);
            if (hostEnd == std::string::npos) { hostEnd = origin.size(); }
            std::string host = origin.substr(hostStart, hostEnd - hostStart);
            if (!host.empty() && host[0] == '[')
            {
                const SizeType close = host.find(']');
                return close == std::string::npos ? host : host.substr(1, close - 1);
            }
            const SizeType colon = host.rfind(':');
            if (colon != std::string::npos) { host = host.substr(0, colon); }
            return host;
        }

        /// <summary>Origin 是否命中某条白名单项。</summary>
        /// <param name="pattern">白名单项。</param>
        /// <param name="origin">已小写 Origin。</param>
        /// <returns>命中时 true。</returns>
        [[nodiscard]] static bool OriginMatches(const std::string& pattern,
                                                const std::string& origin)
        {
            if (pattern == "*") { return true; }
            if (pattern == origin) { return true; }
            if (pattern.size() > 2 && pattern[0] == '*' && pattern[1] == '.')
            {
                const std::string suffix = pattern.substr(1);   // ".example.com"
                const std::string host = OriginHost(origin);
                return host.size() > suffix.size() &&
                       host.compare(host.size() - suffix.size(), suffix.size(), suffix) == 0;
            }
            return false;
        }

        /// <summary>构造一个 Deny 结果（不输出任何 CORS 头）。</summary>
        /// <returns>仅带 Deny 决策的结果。</returns>
        [[nodiscard]] static CorsResult Denied()
        {
            CorsResult result;
            result.Decision = CorsDecision::Deny;
            return result;
        }

        /// <summary>请求头是否为 CORS safelist 头。</summary>
        /// <param name="header">已小写的头名。</param>
        /// <returns>是 safelist 时 true。</returns>
        [[nodiscard]] static bool IsSafelistedHeader(const std::string& header)
        {
            return header == "accept" || header == "accept-language" ||
                   header == "content-language" || header == "content-type";
        }

        /// <summary>列表中是否包含某项。</summary>
        /// <param name="items">列表。</param>
        /// <param name="value">待查值。</param>
        /// <returns>包含时 true。</returns>
        [[nodiscard]] static bool Contains(const std::vector<std::string>& items,
                                           const std::string& value)
        {
            for (const std::string& item : items)
            {
                if (item == value) { return true; }
            }
            return false;
        }

    public:
        /// <summary>构造策略（默认允许 GET / HEAD / POST 方法）。</summary>
        CorsPolicy()
        {
            methods_.push_back("GET");
            methods_.push_back("HEAD");
            methods_.push_back("POST");
        }

        /// <summary>增加允许的 Origin（精确、* 或 *.example.com）。</summary>
        /// <param name="origin">Origin 值。</param>
        /// <returns>非空时 true；重复项不会重复添加。</returns>
        bool AddAllowedOrigin(const String& origin)
        {
            const std::string value = Lower(Trim(ToStd(origin)));
            if (value.empty()) { return false; }
            if (value == "*") { allowAnyOrigin_ = true; }
            if (!Contains(origins_, value)) { origins_.push_back(value); }
            return true;
        }

        /// <summary>增加允许的 HTTP 方法。</summary>
        /// <param name="method">方法名。</param>
        /// <returns>非空时 true。</returns>
        bool AddAllowedMethod(const String& method)
        {
            const std::string value = Upper(Trim(ToStd(method)));
            if (value.empty()) { return false; }
            if (!Contains(methods_, value)) { methods_.push_back(value); }
            return true;
        }

        /// <summary>增加允许的请求头（预检用）。</summary>
        /// <param name="header">头名。</param>
        /// <returns>非空时 true。</returns>
        bool AddAllowedHeader(const String& header)
        {
            const std::string value = Lower(Trim(ToStd(header)));
            if (value.empty()) { return false; }
            if (!Contains(headers_, value)) { headers_.push_back(value); }
            return true;
        }

        /// <summary>增加允许前端读取的响应头。</summary>
        /// <param name="header">头名。</param>
        /// <returns>非空时 true。</returns>
        bool AddExposedHeader(const String& header)
        {
            const std::string value = Trim(ToStd(header));
            if (value.empty()) { return false; }
            if (!Contains(exposed_, value)) { exposed_.push_back(value); }
            return true;
        }

        /// <summary>设置是否允许凭据（Cookie / Authorization）。</summary>
        /// <param name="allow">允许时 true。</param>
        void SetAllowCredentials(bool allow) noexcept { allowCredentials_ = allow; }

        /// <summary>设置预检结果可缓存的秒数（0 表示不输出 Max-Age）。</summary>
        /// <param name="seconds">秒数，负数按 0 处理。</param>
        void SetMaxAgeSeconds(Int32 seconds) noexcept
        {
            maxAgeSeconds_ = seconds < 0 ? 0 : seconds;
        }

        /// <summary>白名单 Origin 数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType OriginCount() const noexcept
        {
            return static_cast<SizeType>(origins_.size());
        }

        /// <summary>允许的方法数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType MethodCount() const noexcept
        {
            return static_cast<SizeType>(methods_.size());
        }

        /// <summary>对一次请求做 CORS 决策。</summary>
        /// <param name="request">请求里的 Origin / 方法 / 预检头。</param>
        /// <returns>决策与应输出的响应头值。</returns>
        [[nodiscard]] CorsResult Evaluate(const CorsRequest& request) const
        {
            CorsResult result;
            const std::string origin = Lower(Trim(ToStd(request.Origin)));
            if (origin.empty())
            {
                result.Decision = CorsDecision::NoCorsHeaders;
                return result;
            }
            bool allowed = false;
            for (const std::string& pattern : origins_)
            {
                if (OriginMatches(pattern, origin)) { allowed = true; break; }
            }
            if (!allowed)
            {
                result.Decision = CorsDecision::Deny;
                return result;
            }
            result.Decision = CorsDecision::Allow;

            // 凭据模式禁用通配符：必须回显具体 Origin
            if (allowAnyOrigin_ && !allowCredentials_)
            {
                result.AllowOrigin = String("*");
            }
            else
            {
                result.AllowOrigin = MakeString(origin);
                result.VaryOrigin = true;
            }
            result.AllowCredentials = allowCredentials_;

            const std::string method = Upper(Trim(ToStd(request.Method)));
            const std::string requestedMethod =
                Upper(Trim(ToStd(request.AccessControlRequestMethod)));
            const bool preflight = request.IsPreflight ||
                (method == "OPTIONS" && !requestedMethod.empty());
            if (!preflight)
            {
                result.ExposeHeaders = Join(exposed_);
                return result;
            }

            if (requestedMethod.empty() || !Contains(methods_, requestedMethod))
            {
                return Denied();
            }
            std::vector<std::string> requestedHeaders;
            for (const std::string& item : SplitList(ToStd(request.AccessControlRequestHeaders)))
            {
                const std::string header = Lower(item);
                if (IsSafelistedHeader(header) || Contains(headers_, header))
                {
                    requestedHeaders.push_back(item);
                }
                else
                {
                    return Denied();
                }
            }
            result.AllowMethods = Join(methods_);
            result.AllowHeaders = requestedHeaders.empty()
                                ? Join(headers_) : Join(requestedHeaders);
            if (maxAgeSeconds_ > 0)
            {
                result.MaxAge = MakeString(std::to_string(maxAgeSeconds_));
            }
            return result;
        }

    };
}
