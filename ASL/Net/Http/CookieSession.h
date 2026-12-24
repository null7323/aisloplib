#pragma once

// ============================================================================
//  ASL/Net/Http/CookieSession.h
//  HttpClient + Net::CookieContainer 的轻量会话封装。
// ============================================================================

#include "HttpClient.h"
#include "../../Net/Web.h"
#include "../../Time/TimeProvider.h"

namespace ASL::Net::Http
{
    /// <summary>类型 <c>CookieSession</c>：职责与用法见下列公开成员。</summary>
    class CookieSession final
    {
    private:
        HttpClient client;
        Net::CookieContainer cookies;
        Time::TimeProvider* clock = nullptr;

        [[nodiscard]] static bool IsCookieHeader(const String& name) noexcept
        {
            const String expected("Set-Cookie");
            if (name.Length() != expected.Length()) { return false; }
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                char left = name[i];
                char right = expected[i];
                if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left - 'A' + 'a'); }
                if (right >= 'A' && right <= 'Z') { right = static_cast<char>(right - 'A' + 'a'); }
                if (left != right) { return false; }
            }
            return true;
        }

        void StoreResponseCookies(const Uri& uri, const HttpResponseMessage& response)
        {
            for (const auto& entry : response.Headers.Entries())
            {
                if (IsCookieHeader(entry.first))
                {
                    cookies.SetCookies(uri, entry.second);
                }
            }
        }

    public:
        /// <summary>构造 <c>CookieSession</c>：按参数初始化实例。</summary>
        CookieSession() noexcept
            : clock(&Time::TimeProvider::System())
        {}

        /// <summary>构造 <c>CookieSession</c>：按参数初始化实例。</summary>
        /// <param name="provider">输入参数 <c>provider</c>。</param>
        explicit CookieSession(Time::TimeProvider& provider) noexcept
            : clock(&provider)
        {}

        /// <summary>函数 <c>Client</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] HttpClient& Client() noexcept { return client; }
        /// <summary>函数 <c>Client</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const HttpClient& Client() const noexcept { return client; }
        /// <summary>函数 <c>Cookies</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Net::CookieContainer& Cookies() noexcept { return cookies; }
        /// <summary>函数 <c>Cookies</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const Net::CookieContainer& Cookies() const noexcept { return cookies; }

        /// <summary>函数 <c>Clock</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Time::TimeProvider& Clock() const noexcept { return *clock; }
        /// <summary>函数 <c>SetClock</c>：按参数完成对应操作。</summary>
        /// <param name="provider">输入参数 <c>provider</c>。</param>
        /// <returns>操作结果。</returns>
        void SetClock(Time::TimeProvider& provider) noexcept { clock = &provider; }

        /// <summary>函数 <c>Send</c>：按参数完成对应操作。</summary>
        /// <param name="request">输入参数 <c>request</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] HttpResponseMessage Send(HttpRequestMessage request)
        {
            const Int32 redirects = client.MaxAutomaticRedirections();
            client.SetMaxAutomaticRedirections(0);
            try
            {
                const bool hadExplicitCookie = request.Headers.Contains(String("Cookie"));
                for (Int32 redirect = 0; ; ++redirect)
                {
                    const Uri requestUri = request.RequestUri.IsAbsoluteUri()
                                               ? request.RequestUri
                                               : client.BaseAddress().Resolve(request.RequestUri.ToString());
                    if (!hadExplicitCookie)
                    {
                        const String header = cookies.GetCookieHeader(requestUri, clock->GetUtcNow());
                        if (!header.IsEmpty())
                        {
                            request.Headers.Set(String("Cookie"), header);
                        }
                    }

                    HttpResponseMessage response = client.Send(request);
                    StoreResponseCookies(requestUri, response);
                    if (!Implementation::IsRedirect(response.StatusCode))
                    {
                        client.SetMaxAutomaticRedirections(redirects);
                        return response;
                    }
                    String location;
                    if (!response.Headers.TryGet(String("Location"), location) || location.IsEmpty() ||
                        redirect >= redirects)
                    {
                        client.SetMaxAutomaticRedirections(redirects);
                        return response;
                    }
                    request.RequestUri = requestUri.Resolve(location);
                    if (response.StatusCode == 303)
                    {
                        request.Method = HttpMethod::Get();
                        request.Content.Reset();
                    }
                    if (!hadExplicitCookie) { request.Headers.Remove(String("Cookie")); }
                }
            }
            catch (...)
            {
                client.SetMaxAutomaticRedirections(redirects);
                throw;
            }
        }

        /// <summary>函数 <c>SendAsync</c>：按参数完成对应操作。</summary>
        /// <param name="request">输入参数 <c>request</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Threading::Task<HttpResponseMessage> SendAsync(
            const HttpRequestMessage& request)
        {
            return Threading::TaskFactory::Run([this, request]() { return Send(request); });
        }
    };
}
