#pragma once

// ============================================================================
//  ASL/Net/WebClient.h
//  WebClient —— 对应 System.Net.WebClient
//
//  为什么只做 WebClient，不做 WebRequest / WebResponse
//  --------------------------------------------------------------------------
//  .NET 的 WebRequest/WebResponse 是一套“协议可插拔”的抽象（HttpWebRequest
//  继承它、FtpWebRequest 也继承它），WebClient 只是它上面的便捷壳。
//  本库已经有 HttpClient + HttpRequestMessage/HttpResponseMessage 表达同样的
//  东西；再造一层 WebRequest 抽象只会多出两个没人实现的派生类和一堆虚函数。
//  所以这里把 WebClient 直接建在 HttpClient 上：一次请求 = 一条 HttpResponseMessage，
//  调用方要细节就直接用 HttpClient。
//
//  支持
//  --------------------------------------------------------------------------
//  * DownloadString / DownloadData / DownloadFile（GET）
//  * UploadString / UploadData / UploadFile（POST，可指定方法）
//  * Headers（对应 WebClient.Headers）、Timeout
//  * http 与 https（https 走 TLS 1.3，见 Net/Security/Tls13Client.h）
//  * 非 2xx 响应抛 WebException（与 .NET 一致，而不是静默返回错误页）
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 没有 Encoding 属性：本库的 String 是 UTF-8 字节串，下载即按 UTF-8 解释；
//  * 没有异步方法（DownloadStringTaskAsync 等）——需要异步就用 HttpClient 的 Task 版本；
//  * 没有代理 / CookieContainer / 凭据。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../IO/File.h"
#include "Uri.h"
#include "Http/HttpClient.h"

#include <cstring>

namespace ASL::Net
{
    // ========================================================================
    //  WebException（对应 System.Net.WebException）
    // ========================================================================
    /// <summary>类型 <c>WebException</c>：职责与用法见下列公开成员。</summary>
    class WebException : public Runtime::SystemException
    {
    private:
        /// <summary>保存 <c>statusCodeValue</c> 的状态；类型与取值范围见声明。</summary>
        Int32 statusCodeValue = 0;

    public:
        /// <summary>提供 <c>WebException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WebException() noexcept
            : Runtime::SystemException(String("The remote server returned an error."))
        {}

        /// <summary>提供 <c>WebException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit WebException(String text) noexcept
            : Runtime::SystemException(std::move(text))
        {}

        /// <summary>提供 <c>WebException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="statusCode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WebException(String text, Int32 statusCode) noexcept
            : Runtime::SystemException(std::move(text))
            , statusCodeValue(statusCode)
        {}

        /// <summary>HTTP 状态码（0 表示请求根本没走到响应阶段）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 StatusCode() const noexcept
        {
            return statusCodeValue;
        }
    };

    // ========================================================================
    //  WebClient
    // ========================================================================
    /// <summary>类型 <c>WebClient</c>：职责与用法见下列公开成员。</summary>
    class WebClient
    {
    private:
        /// <summary>保存 <c>client</c> 的状态；类型与取值范围见声明。</summary>
        Http::HttpClient client;

        /// <summary>提供 <c>BytesToText</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String BytesToText(const Collections::List<Byte>& bytes)
        {
            if (bytes.IsEmpty())
            {
                return String();
            }
            return String(reinterpret_cast<const char*>(bytes.Data()), bytes.Count());
        }

        /// <summary>提供 <c>TextToBytes</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> TextToBytes(const String& text)
        {
            Collections::List<Byte> bytes;
            bytes.Resize(text.Length());
            if (!text.IsEmpty())
            {
                // 一次整段拷贝：UTF-8 字节串按字节语义逐位对应
                std::memcpy(bytes.Data(), text.CStr(), text.Length());
            }
            return bytes;
        }

        /// <summary>发一次请求；非 2xx 抛 WebException</summary>
        [[nodiscard]] Http::HttpResponseMessage Execute(const String& address,
                                                        const Http::HttpMethod& method,
                                                        const Collections::List<Byte>& body,
                                                        const String& contentType)
        {
            Http::HttpRequestMessage request(method, Uri(address));

            // 把 WebClient.Headers 复制到这条请求上（.NET 的 Headers 是“每次请求都带”）
            client.DefaultRequestHeaders().ForEach(
                [&request](const StringView& name, const StringView& value)
                {
                    request.Headers.SetView(name, value);
                });

            if (!body.IsEmpty())
            {
                request.Content = Memory::MakeShared<Http::ByteArrayContent>(body.Data(),
                                                                             body.Count());
                if (!contentType.IsEmpty())
                {
                    request.Content->Headers().Set(String("Content-Type"), contentType);
                }
            }

            Http::HttpResponseMessage response = client.Send(request);
            if (response.StatusCode < 200 || response.StatusCode > 299)
            {
                StringBuilder message;
                message.Append("The remote server returned an error: ");
                message.Append(static_cast<Int64>(response.StatusCode));
                if (!response.ReasonPhrase.IsEmpty())
                {
                    message.Append(' ');
                    message.Append(response.ReasonPhrase.CStr(), response.ReasonPhrase.Length());
                }
                Runtime::ThrowHelper::Throw<WebException>(message.ToString(), response.StatusCode);
            }
            return response;
        }

        [[nodiscard]] static Collections::List<Byte> ExtractContent(
            const Http::HttpResponseMessage& response)
        {
            Collections::List<Byte> bytes;
            if (response.Content != nullptr)
            {
                (void)response.Content->TryGetBytes(bytes);
            }
            return bytes;
        }

    public:
        /// <summary>提供 <c>WebClient</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WebClient() = default;

        /// <summary>构造 <c>WebClient</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const WebClient&amp;</c>。</param>
        WebClient(const WebClient&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        WebClient& operator=(const WebClient&) = delete;

        /// <summary>每次请求都会带上的头部（对应 WebClient.Headers）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Http::HttpHeaders& Headers() noexcept
        {
            return client.DefaultRequestHeaders();
        }

        /// <summary>提供 <c>Headers</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Http::HttpHeaders& Headers() const noexcept
        {
            return client.DefaultRequestHeaders();
        }

        /// <summary>超时（毫秒）。.NET 的 WebClient 不直接暴露它，这里给出显式入口</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetTimeout(Int32 milliseconds)
        {
            client.SetTimeout(Time::TimeSpan::FromMilliseconds(milliseconds <= 0 ? 100000
                                                                               : milliseconds));
        }

        /// <summary>提供 <c>TimeoutMilliseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 TimeoutMilliseconds() const noexcept
        {
            const Int64 milliseconds = static_cast<Int64>(client.Timeout().TotalMilliseconds());
            return milliseconds <= 0 ? 100000 : static_cast<Int32>(milliseconds);
        }

        // ---- 下载 ----------------------------------------------------------

        /// <summary>提供 <c>DownloadString</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        /// <remarks>直接以内容视图构造结果字符串：下载正文全程只有一次拷贝，
        /// 不再经过中间的 List&lt;Byte&gt; 深拷贝。</remarks>
        [[nodiscard]] String DownloadString(const String& address)
        {
            const Http::HttpResponseMessage response =
                Execute(address, Http::HttpMethod::Get(), Collections::List<Byte>(), String());
            if (response.Content == nullptr)
            {
                return String();
            }
            Collections::Span<const Byte> span;
            if (!response.Content->TryGetSpan(span) || span.Count() == 0)
            {
                return String();
            }
            return String(reinterpret_cast<const char*>(span.Data()), span.Count());
        }

        /// <summary>提供 <c>DownloadData</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> DownloadData(const String& address)
        {
            return ExtractContent(Execute(address, Http::HttpMethod::Get(),
                                          Collections::List<Byte>(), String()));
        }

        /// <summary>下载到文件；写盘失败抛 Runtime::IOException</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="fileName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DownloadFile(const String& address, const String& fileName)
        {
            const Collections::List<Byte> bytes = DownloadData(address);
            if (!IO::File::WriteAllBytes(fileName, bytes))
            {
                Runtime::ThrowHelper::Throw<Runtime::IOException>(String("WebClient: failed to write to ") + fileName);
            }
        }

        // ---- 上传 ----------------------------------------------------------

        /// <summary>提供 <c>UploadString</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String UploadString(const String& address, const String& data)
        {
            return UploadString(address, String("POST"), data);
        }

        /// <summary>函数 <c>UploadString</c>：按参数完成对应操作。</summary>
        /// <param name="address">输入参数 <c>address</c>。</param>
        /// <param name="method">输入参数 <c>method</c>。</param>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] String UploadString(const String& address, const String& method,
                                          const String& data)
        {
            const Collections::List<Byte> body = TextToBytes(data);
            return BytesToText(ExtractContent(
                Execute(address, Http::HttpMethod(method), body,
                        String("text/plain; charset=utf-8"))));
        }

        /// <summary>函数 <c>UploadData</c>：按参数完成对应操作。</summary>
        /// <param name="address">输入参数 <c>address</c>。</param>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Collections::List<Byte> UploadData(const String& address, const void* data,
                                                         SizeType length)
        {
            Collections::List<Byte> body;
            body.Resize(length);
            if (length > 0)
            {
                std::memcpy(body.Data(), data, length);
            }
            return ExtractContent(Execute(address, Http::HttpMethod::Post(), body,
                                          String("application/octet-stream")));
        }

        /// <summary>上传文件内容（POST）</summary>
        [[nodiscard]] Collections::List<Byte> UploadFile(const String& address,
                                                         const String& fileName)
        {
            Collections::List<Byte> body;
            if (!IO::File::ReadAllBytes(fileName, body))
            {
                Runtime::ThrowHelper::Throw<Runtime::IOException>(String("WebClient: failed to read ") + fileName);
            }
            return ExtractContent(Execute(address, Http::HttpMethod::Post(), body,
                                          String("application/octet-stream")));
        }
    };
}  // namespace ASL::Net
