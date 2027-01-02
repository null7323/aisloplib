#pragma once

// ============================================================================
//  ASL/Net/Http/HttpClient.h
//  HTTP/1.1 客户端（对应 System.Net.Http 的常用子集）
//
//  提供
//  --------------------------------------------------------------------------
//    HttpMethod            —— GET / POST / PUT / DELETE / HEAD / PATCH
//    HttpStatusCode        —— 常用状态码常量
//    HttpHeaders           —— 大小写不敏感的头部集合（允许重复）
//    HttpContent           —— StringContent / ByteArrayContent / FormUrlEncodedContent
//    HttpRequestMessage    —— 方法、URI、头部、正文
//    HttpResponseMessage   —— 状态码、原因短语、头部、正文
//    HttpClient            —— SendAsync / GetAsync / PostAsync ...（返回 Task）
//
//  协议覆盖
//  --------------------------------------------------------------------------
//  * 请求：请求行 + Host / User-Agent / Accept / Connection: close；
//  * 响应：状态行、头部、Content-Length 或 Transfer-Encoding: chunked；
//    没有长度信息时读到连接关闭（HTTP/1.0 风格）；
//  * 自动跟随 301/302/303/307/308（303 改成 GET 并丢弃正文），
//    上限由 MaxAutomaticRedirections 控制；
//  * 超时通过 socket 的 SO_RCVTIMEO 实现（连接超时同理）；
//  * HTTPS：把 socket 包成 NetworkStream 后交给 Tls13Client（TLS 1.3 +
//    X25519 + AES-128-GCM，见 Net/Security/Tls13Client.h）。
//    请求/响应语义与 http 完全一致。
//    为什么不用 SslStream：它只实现了 TLS 1.2 的 RSA 密钥交换，而现代服务器
//    （Cloudflare / Akamai / 各大云）普遍已禁用静态 RSA kx，握手会被直接关闭。
//
//  不支持（明确说明）
//  --------------------------------------------------------------------------
//  * HTTP/2、代理、认证挑战、Cookie 容器（Cookie 头可以手工设置）；
//  * 服务端证书链的完整性校验依赖 SslStream 的既有策略（只做基本校验）。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Memory/Pointer.h"
#include "../../Net/Uri.h"
#include "../../Network/SocketPlatform.h"
#include "../../Network/Socket.h"
#include "../../Network/IPAddress.h"
#include "../../Network/Dns.h"
#include "../Sockets/Sockets.h"
#include "../Security/Tls13Client.h"
#include "../../Network/Tcp.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Threading/Task.h"

#include <functional>
#include <limits>
#include "../../Threading/TaskExtensions.h"
#include "../../Time/TimeSpan.h"

#include <cstdlib>
#include <memory>
#include <utility>

namespace ASL::Net::Http
{
    // ========================================================================
    //  异常
    // ========================================================================
    /// <summary>类型 <c>HttpRequestException</c>：职责与用法见下列公开成员。</summary>
    class HttpRequestException : public Runtime::Exception
    {
    public:
        /// <summary>提供 <c>HttpRequestException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        HttpRequestException()
            : Runtime::Exception(String("An error occurred while sending the request"))
        {}

        /// <summary>提供 <c>HttpRequestException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit HttpRequestException(String text)
            : Runtime::Exception(std::move(text))
        {}
    };

    // ========================================================================
    //  状态码
    // ========================================================================
    /// <summary>类型 <c>HttpStatusCode</c>：职责与用法见下列公开成员。</summary>
    enum class HttpStatusCode : Int32
    {
        /// <summary>枚举值 <c>Continue</c>。</summary>
        Continue = 100,
        /// <summary>枚举值 <c>SwitchingProtocols</c>。</summary>
        SwitchingProtocols = 101,
        /// <summary>枚举值 <c>Ok</c>。</summary>
        Ok = 200,
        /// <summary>枚举值 <c>Created</c>。</summary>
        Created = 201,
        /// <summary>枚举值 <c>Accepted</c>。</summary>
        Accepted = 202,
        /// <summary>枚举值 <c>NoContent</c>。</summary>
        NoContent = 204,
        /// <summary>枚举值 <c>PartialContent</c>。</summary>
        PartialContent = 206,
        /// <summary>枚举值 <c>MultipleChoices</c>。</summary>
        MultipleChoices = 300,
        /// <summary>枚举值 <c>MovedPermanently</c>。</summary>
        MovedPermanently = 301,
        /// <summary>枚举值 <c>Found</c>。</summary>
        Found = 302,
        /// <summary>枚举值 <c>SeeOther</c>。</summary>
        SeeOther = 303,
        /// <summary>枚举值 <c>NotModified</c>。</summary>
        NotModified = 304,
        /// <summary>枚举值 <c>TemporaryRedirect</c>。</summary>
        TemporaryRedirect = 307,
        /// <summary>枚举值 <c>PermanentRedirect</c>。</summary>
        PermanentRedirect = 308,
        /// <summary>枚举值 <c>BadRequest</c>。</summary>
        BadRequest = 400,
        /// <summary>枚举值 <c>Unauthorized</c>。</summary>
        Unauthorized = 401,
        /// <summary>枚举值 <c>Forbidden</c>。</summary>
        Forbidden = 403,
        /// <summary>枚举值 <c>NotFound</c>。</summary>
        NotFound = 404,
        /// <summary>枚举值 <c>MethodNotAllowed</c>。</summary>
        MethodNotAllowed = 405,
        /// <summary>枚举值 <c>RequestTimeout</c>。</summary>
        RequestTimeout = 408,
        /// <summary>枚举值 <c>Conflict</c>。</summary>
        Conflict = 409,
        /// <summary>枚举值 <c>Gone</c>。</summary>
        Gone = 410,
        /// <summary>枚举值 <c>LengthRequired</c>。</summary>
        LengthRequired = 411,
        /// <summary>枚举值 <c>PayloadTooLarge</c>。</summary>
        PayloadTooLarge = 413,
        /// <summary>枚举值 <c>UnsupportedMediaType</c>。</summary>
        UnsupportedMediaType = 415,
        /// <summary>枚举值 <c>UnprocessableEntity</c>。</summary>
        UnprocessableEntity = 422,
        /// <summary>枚举值 <c>TooManyRequests</c>。</summary>
        TooManyRequests = 429,
        /// <summary>枚举值 <c>InternalServerError</c>。</summary>
        InternalServerError = 500,
        /// <summary>枚举值 <c>NotImplemented</c>。</summary>
        NotImplemented = 501,
        /// <summary>枚举值 <c>BadGateway</c>。</summary>
        BadGateway = 502,
        /// <summary>枚举值 <c>ServiceUnavailable</c>。</summary>
        ServiceUnavailable = 503,
        /// <summary>枚举值 <c>GatewayTimeout</c>。</summary>
        GatewayTimeout = 504
    };

    /// <summary>HTTP 状态码 -&gt; 原因短语（对应 HttpResponseMessage.ReasonPhrase）</summary>
    class HttpReasonPhrase
    {
    public:
        /// <summary>提供 <c>Of</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="statusCode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const char* Of(Int32 statusCode) noexcept
        {
            switch (statusCode)
            {
            case 100: return "Continue";
            case 101: return "Switching Protocols";
            case 200: return "OK";
            case 201: return "Created";
            case 202: return "Accepted";
            case 204: return "No Content";
            case 206: return "Partial Content";
            case 301: return "Moved Permanently";
            case 302: return "Found";
            case 303: return "See Other";
            case 304: return "Not Modified";
            case 307: return "Temporary Redirect";
            case 308: return "Permanent Redirect";
            case 400: return "Bad Request";
            case 401: return "Unauthorized";
            case 403: return "Forbidden";
            case 404: return "Not Found";
            case 405: return "Method Not Allowed";
            case 408: return "Request Timeout";
            case 409: return "Conflict";
            case 410: return "Gone";
            case 413: return "Payload Too Large";
            case 415: return "Unsupported Media Type";
            case 422: return "Unprocessable Entity";
            case 429: return "Too Many Requests";
            case 500: return "Internal Server Error";
            case 501: return "Not Implemented";
            case 502: return "Bad Gateway";
            case 503: return "Service Unavailable";
            case 504: return "Gateway Timeout";
            default: return "Unknown";
            }
        }
    };

    // ========================================================================
    //  HttpMethod
    // ========================================================================
    /// <summary>类型 <c>HttpMethod</c>：职责与用法见下列公开成员。</summary>
    struct HttpMethod
    {
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        String Name;

        /// <summary>提供 <c>HttpMethod</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        HttpMethod() : Name("GET") {}
        /// <summary>提供 <c>HttpMethod</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit HttpMethod(String name) : Name(std::move(name)) {}

        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static HttpMethod Get() { return HttpMethod("GET"); }
        /// <summary>提供 <c>Post</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static HttpMethod Post() { return HttpMethod("POST"); }
        /// <summary>提供 <c>Put</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static HttpMethod Put() { return HttpMethod("PUT"); }
        /// <summary>移除 <c>Delete</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static HttpMethod Delete() { return HttpMethod("DELETE"); }
        /// <summary>提供 <c>Head</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static HttpMethod Head() { return HttpMethod("HEAD"); }
        /// <summary>提供 <c>Patch</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static HttpMethod Patch() { return HttpMethod("PATCH"); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const HttpMethod& other) const noexcept
        {
            return Name == other.Name;
        }
    };

    // ========================================================================
    //  HttpHeaders
    // ========================================================================
    /// <summary>类型 <c>HttpHeaders</c>：职责与用法见下列公开成员。</summary>
    /// <remarks>内存布局：头名与头值连续存放于单块字符缓冲，槽位表只存四个 32 位
    /// 偏移/长度（每头 16 字节、整集合一次分配），相比每头两个堆 String 显著降低
    /// 高延迟网络场景的常驻内存与分配次数。Entries() 仍返回
    /// List&lt;pair&lt;String,String&gt;&gt; 以兼容既有调用方（惰性生成），新代码优先用
    /// ForEach 走零分配视图遍历。</remarks>
    class HttpHeaders
    {
    private:
        /// <summary>槽位：头名与头值在字符块中的偏移/长度。</summary>
        struct Slot final
        {
            /// <summary>头名偏移。</summary>
            UInt32 nameOffset = 0;
            /// <summary>头名长度。</summary>
            UInt32 nameLength = 0;
            /// <summary>头值偏移。</summary>
            UInt32 valueOffset = 0;
            /// <summary>头值长度。</summary>
            UInt32 valueLength = 0;
        };

        /// <summary>头名与头值的连续字符存储。</summary>
        std::vector<char> block;
        /// <summary>槽位表（保持插入顺序）。</summary>
        std::vector<Slot> slots;
        /// <summary>Entries() 兼容视图（惰性重建）。</summary>
        mutable Collections::List<std::pair<String, String>> viewEntries;
        /// <summary>兼容视图是否与当前内容一致。</summary>
        mutable bool viewValid = true;

        /// <summary>大小写不敏感比较（缓冲数据 vs 键视图）。</summary>
        /// <param name="data">缓冲中的文本。</param>
        /// <param name="length">文本长度。</param>
        /// <param name="key">键视图。</param>
        /// <returns>忽略 ASCII 大小写后相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCaseView(const char* data, SizeType length,
                                                       const StringView& key) noexcept
        {
            if (length != key.Length())
            {
                return false;
            }
            for (SizeType i = 0; i < length; ++i)
            {
                char a = data[i];
                char b = key[i];
                if (a >= 'A' && a <= 'Z')
                {
                    a = static_cast<char>(a - 'A' + 'a');
                }
                if (b >= 'A' && b <= 'Z')
                {
                    b = static_cast<char>(b - 'A' + 'a');
                }
                if (a != b)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>把字节追加到字符块并返回起始偏移。</summary>
        /// <param name="data">源数据（可为 nullptr，此时 length 必须为 0）。</param>
        /// <param name="length">字节数。</param>
        /// <returns>追加后的偏移。</returns>
        UInt32 AppendBlock(const char* data, SizeType length)
        {
            const UInt32 offset = static_cast<UInt32>(block.size());
            if (length != 0)
            {
                // 几何扩容：vector::insert 的精确增长会让连续 Add 退化成多次重分配
                const SizeType needed = block.size() + length;
                if (needed > block.capacity())
                {
                    SizeType grown = block.capacity() == 0 ? 96u : block.capacity() * 2u;
                    if (grown < needed)
                    {
                        grown = needed;
                    }
                    block.reserve(grown);
                }
                block.insert(block.end(), data, data + length);
            }
            return offset;
        }

        /// <summary>按名查找槽位下标。</summary>
        /// <param name="name">头名视图。</param>
        /// <returns>槽位下标；不存在返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType FindSlot(const StringView& name) const noexcept
        {
            for (SizeType index = 0; index < slots.size(); ++index)
            {
                const Slot& slot = slots[index];
                if (EqualsIgnoreCaseView(block.data() + slot.nameOffset, slot.nameLength, name))
                {
                    return index;
                }
            }
            return InvalidIndex;
        }

        /// <summary>惰性重建 Entries() 兼容视图。</summary>
        void EnsureView() const
        {
            if (viewValid)
            {
                return;
            }
            viewEntries.Clear();
            for (const Slot& slot : slots)
            {
                viewEntries.PushBack(std::make_pair(
                    String(block.data() + slot.nameOffset, slot.nameLength),
                    String(block.data() + slot.valueOffset, slot.valueLength)));
            }
            viewValid = true;
        }

    public:
        /// <summary>构造空头部集合。</summary>
        HttpHeaders() = default;

        /// <summary>追加一个头部（允许同名重复）。</summary>
        /// <param name="name">头名。</param>
        /// <param name="value">头值。</param>
        void Add(const String& name, const String& value)
        {
            AddView(name.View(), value.View());
        }

        /// <summary>追加一个头部（视图入参，零临时 String）。</summary>
        /// <param name="name">头名视图。</param>
        /// <param name="value">头值视图。</param>
        void AddView(const StringView& name, const StringView& value)
        {
            Slot slot;
            slot.nameLength = static_cast<UInt32>(name.Length());
            slot.valueLength = static_cast<UInt32>(value.Length());
            slot.nameOffset = AppendBlock(name.Data(), name.Length());
            slot.valueOffset = AppendBlock(value.Data(), value.Length());
            slots.push_back(slot);
            viewValid = false;
        }

        /// <summary>覆盖同名头部（保留第一个位置）；不存在则追加。</summary>
        /// <param name="name">头名。</param>
        /// <param name="value">头值。</param>
        void Set(const String& name, const String& value)
        {
            SetView(name.View(), value.View());
        }

        /// <summary>覆盖同名头部（视图入参）；新值不长于旧值时原地覆写。</summary>
        /// <param name="name">头名视图。</param>
        /// <param name="value">头值视图。</param>
        void SetView(const StringView& name, const StringView& value)
        {
            const SizeType index = FindSlot(name);
            if (index == InvalidIndex)
            {
                AddView(name, value);
                return;
            }
            Slot& slot = slots[index];
            if (value.Length() <= slot.valueLength)
            {
                if (value.Length() != 0)
                {
                    std::memcpy(block.data() + slot.valueOffset, value.Data(), value.Length());
                }
                slot.valueLength = static_cast<UInt32>(value.Length());
            }
            else
            {
                slot.valueOffset = AppendBlock(value.Data(), value.Length());
                slot.valueLength = static_cast<UInt32>(value.Length());
            }
            viewValid = false;
        }

        /// <summary>按名读取头值（第一次匹配，大小写不敏感）。</summary>
        /// <param name="name">头名。</param>
        /// <param name="value">输出头值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool TryGet(const String& name, String& value) const
        {
            return TryGetView(name.View(), value);
        }

        /// <summary>按名读取头值（视图键，零分配查找）。</summary>
        /// <param name="name">头名视图。</param>
        /// <param name="value">输出头值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool TryGetView(const StringView& name, String& value) const
        {
            const SizeType index = FindSlot(name);
            if (index == InvalidIndex)
            {
                return false;
            }
            const Slot& slot = slots[index];
            value = String(block.data() + slot.valueOffset, slot.valueLength);
            return true;
        }

        /// <summary>读取头值；不存在返回空串。</summary>
        /// <param name="name">头名。</param>
        /// <returns>头值或空串。</returns>
        [[nodiscard]] String GetOrEmpty(const String& name) const
        {
            String value;
            (void)TryGet(name, value);
            return value;
        }

        /// <summary>判断指定头是否存在（大小写不敏感）。</summary>
        /// <param name="name">头名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const String& name) const noexcept
        {
            return FindSlot(name.View()) != InvalidIndex;
        }

        /// <summary>判断指定头是否存在（视图键，零分配）。</summary>
        /// <param name="name">头名视图。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool ContainsView(const StringView& name) const noexcept
        {
            return FindSlot(name) != InvalidIndex;
        }

        /// <summary>移除第一个同名头部。</summary>
        /// <param name="name">头名。</param>
        /// <returns>移除成功返回 true。</returns>
        bool Remove(const String& name)
        {
            const SizeType index = FindSlot(name.View());
            if (index == InvalidIndex)
            {
                return false;
            }
            slots.erase(slots.begin() + static_cast<std::ptrdiff_t>(index));
            viewValid = false;
            return true;
        }

        /// <summary>清空全部头部（释放内容，保留当前缓冲容量以便复用）。</summary>
        void Clear() noexcept
        {
            slots.clear();
            block.clear();
            viewEntries.Clear();
            viewValid = true;
        }

        /// <summary>取得头部数量。</summary>
        /// <returns>头部条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return slots.size();
        }

        /// <summary>取得兼容的头列表视图（惰性生成，调用方应优先用 ForEach）。</summary>
        /// <returns>头名/值对列表常量引用。</returns>
        [[nodiscard]] const Collections::List<std::pair<String, String>>& Entries() const noexcept
        {
            EnsureView();
            return viewEntries;
        }

        template <typename Fn>
        /// <summary>零分配遍历全部头部（回调收到头名与头值的视图）。</summary>
        /// <typeparam name="Fn">可调用类型：接受两个 StringView 参数的回调。</typeparam>
        /// <param name="fn">遍历回调。</param>
        void ForEach(Fn&& fn) const
        {
            for (const Slot& slot : slots)
            {
                fn(StringView(block.data() + slot.nameOffset, slot.nameLength),
                   StringView(block.data() + slot.valueOffset, slot.valueLength));
            }
        }

        /// <summary>序列化为头部行（每行以 CRLF 结尾）。</summary>
        /// <returns>头部文本。</returns>
        [[nodiscard]] String ToHeaderText() const
        {
            SizeType total = 0;
            for (const Slot& slot : slots)
            {
                total += static_cast<SizeType>(slot.nameLength) + 2u +
                         static_cast<SizeType>(slot.valueLength) + 2u;
            }
            StringBuilder builder(total);
            for (const Slot& slot : slots)
            {
                builder.Append(block.data() + slot.nameOffset, slot.nameLength);
                builder.Append(": ");
                builder.Append(block.data() + slot.valueOffset, slot.valueLength);
                builder.Append("\r\n");
            }
            return builder.ToStringMove();
        }

        /// <summary>取得字符块与槽位表的当前内存占用（诊断用）。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType MemoryUsage() const noexcept
        {
            return block.size() + slots.size() * sizeof(Slot);
        }
    };

    // ========================================================================
    //  HttpContent
    // ========================================================================
    /// <summary>类型 <c>HttpContent</c>：职责与用法见下列公开成员。</summary>
    class HttpContent
    {
    protected:
        /// <summary>保存 <c>headers</c> 的状态；类型与取值范围见声明。</summary>
        HttpHeaders headers;

    public:
        /// <summary>提供 <c>~HttpContent</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~HttpContent() = default;

        /// <summary>尝试完成 <c>TryGetBytes</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] virtual bool TryGetBytes(Collections::List<Byte>& output) const = 0;

        /// <summary>尝试取得正文的只读连续视图，不复制数据。</summary>
        /// <param name="output">正文视图；成功时仅在内容对象生命周期内有效。</param>
        /// <returns>内容可直接暴露为连续内存时返回 true。</returns>
        [[nodiscard]] virtual bool TryGetSpan(Collections::Span<const Byte>& output) const noexcept
        {
            output = Collections::Span<const Byte>();
            return false;
        }

        /// <summary>提供 <c>Headers</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] HttpHeaders& Headers() noexcept
        {
            return headers;
        }

        /// <summary>提供 <c>Headers</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const HttpHeaders& Headers() const noexcept
        {
            return headers;
        }

        /// <summary>执行 <c>ReadAsString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ReadAsString() const
        {
            Collections::Span<const Byte> view;
            if (TryGetSpan(view))
            {
                return view.IsEmpty()
                           ? String()
                           : String(reinterpret_cast<const char*>(view.Data()), view.Count());
            }
            Collections::List<Byte> bytes;
            if (!TryGetBytes(bytes) || bytes.IsEmpty())
            {
                return String();
            }
            return String(reinterpret_cast<const char*>(bytes.Data()), bytes.Count());
        }

        /// <summary>提供 <c>ContentLength</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ContentLength() const
        {
            Collections::Span<const Byte> view;
            if (TryGetSpan(view))
            {
                return view.Count();
            }
            Collections::List<Byte> bytes;
            return TryGetBytes(bytes) ? bytes.Count() : 0;
        }
    };

    /// <summary>类型 <c>StringContent</c>：职责与用法见下列公开成员。</summary>
    class StringContent final : public HttpContent
    {
    private:
        /// <summary>保存 <c>text</c> 的状态；类型与取值范围见声明。</summary>
        String text;

    public:
        /// <summary>提供 <c>StringContent</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="mediaType">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit StringContent(String value, const String& mediaType = String("text/plain"))
            : text(std::move(value))
        {
            headers.Set(String("Content-Type"), mediaType + String("; charset=utf-8"));
        }

        /// <summary>尝试完成 <c>TryGetBytes</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetBytes(Collections::List<Byte>& output) const override
        {
            output.Clear();
            if (!text.IsEmpty())
            {
                output.PushRange(reinterpret_cast<const Byte*>(text.CStr()), text.Length());
            }
            return true;
        }

        /// <summary>函数 <c>TryGetSpan</c>：按参数完成对应操作。</summary>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TryGetSpan(Collections::Span<const Byte>& output) const noexcept override
        {
            output = Collections::Span<const Byte>(reinterpret_cast<const Byte*>(text.Data()),
                                                   text.Length());
            return true;
        }
    };

    /// <summary>类型 <c>ByteArrayContent</c>：职责与用法见下列公开成员。</summary>
    class ByteArrayContent final : public HttpContent
    {
    private:
        /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> buffer;

    public:
        /// <summary>提供 <c>ByteArrayContent</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ByteArrayContent(Collections::List<Byte> bytes)
            : buffer(std::move(bytes))
        {
            headers.Set(String("Content-Type"), String("application/octet-stream"));
        }

        /// <summary>提供 <c>ByteArrayContent</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ByteArrayContent(const Byte* data, SizeType length)
        {
            if (data != nullptr && length > 0)
            {
                buffer.PushRange(data, length);
            }
            headers.Set(String("Content-Type"), String("application/octet-stream"));
        }

        /// <summary>尝试完成 <c>TryGetBytes</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetBytes(Collections::List<Byte>& output) const override
        {
            output = buffer;
            return true;
        }

        /// <summary>函数 <c>TryGetSpan</c>：按参数完成对应操作。</summary>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TryGetSpan(Collections::Span<const Byte>& output) const noexcept override
        {
            output = Collections::Span<const Byte>(buffer.Data(), buffer.Count());
            return true;
        }
    };

    /// <summary>类型 <c>FormUrlEncodedContent</c>：职责与用法见下列公开成员。</summary>
    class FormUrlEncodedContent final : public HttpContent
    {
    private:
        /// <summary>保存 <c>encoded</c> 的状态；类型与取值范围见声明。</summary>
        String encoded;

    public:
        /// <summary>提供 <c>FormUrlEncodedContent</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FormUrlEncodedContent(const Collections::List<std::pair<String, String>>& values)
        {
            StringBuilder builder;
            bool first = true;
            for (const auto& pair : values)
            {
                if (!first)
                {
                    builder.Append('&');
                }
                first = false;
                builder.Append(Uri::EscapeDataString(pair.first).CStr());
                builder.Append('=');
                builder.Append(Uri::EscapeDataString(pair.second).CStr());
            }
            encoded = builder.ToString();
            headers.Set(String("Content-Type"), String("application/x-www-form-urlencoded"));
        }

        /// <summary>尝试完成 <c>TryGetBytes</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetBytes(Collections::List<Byte>& output) const override
        {
            output.Clear();
            if (!encoded.IsEmpty())
            {
                output.PushRange(reinterpret_cast<const Byte*>(encoded.CStr()), encoded.Length());
            }
            return true;
        }

        /// <summary>函数 <c>TryGetSpan</c>：按参数完成对应操作。</summary>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TryGetSpan(Collections::Span<const Byte>& output) const noexcept override
        {
            output = Collections::Span<const Byte>(reinterpret_cast<const Byte*>(encoded.Data()),
                                                   encoded.Length());
            return true;
        }
    };

    // ========================================================================
    //  请求 / 响应
    // ========================================================================
    /// <summary>类型 <c>HttpRequestMessage</c>：职责与用法见下列公开成员。</summary>
    class HttpRequestMessage
    {
    public:
        /// <summary>保存 <c>Method</c> 的状态；类型与取值范围见声明。</summary>
        HttpMethod Method;
        /// <summary>保存 <c>RequestUri</c> 的状态；类型与取值范围见声明。</summary>
        Uri RequestUri;
        /// <summary>保存 <c>Headers</c> 的状态；类型与取值范围见声明。</summary>
        HttpHeaders Headers;
        /// <summary>保存 <c>Content</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<HttpContent> Content;

        /// <summary>提供 <c>HttpRequestMessage</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        HttpRequestMessage() = default;

        /// <summary>提供 <c>HttpRequestMessage</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="method">其类型与用途由方法签名决定。</param>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        HttpRequestMessage(HttpMethod method, const Uri& uri)
            : Method(std::move(method))
            , RequestUri(uri)
        {}
    };

    /// <summary>类型 <c>HttpResponseMessage</c>：职责与用法见下列公开成员。</summary>
    class HttpResponseMessage
    {
    public:
        /// <summary>保存 <c>StatusCode</c> 的状态；类型与取值范围见声明。</summary>
        Int32 StatusCode;
        /// <summary>保存 <c>ReasonPhrase</c> 的状态；类型与取值范围见声明。</summary>
        String ReasonPhrase;
        /// <summary>保存 <c>Headers</c> 的状态；类型与取值范围见声明。</summary>
        HttpHeaders Headers;
        /// <summary>保存 <c>Content</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<HttpContent> Content;
        /// <summary>保存 <c>Version</c> 的状态；类型与取值范围见声明。</summary>
        String Version;

        /// <summary>提供 <c>HttpResponseMessage</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        HttpResponseMessage() noexcept
            : StatusCode(0)
            , Version("1.1")
        {}

        /// <summary>判断 <c>IsSuccessStatusCode</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSuccessStatusCode() const noexcept
        {
            return StatusCode >= 200 && StatusCode <= 299;
        }

        /// <summary>提供 <c>EnsureSuccessStatusCode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureSuccessStatusCode() const
        {
            if (IsSuccessStatusCode())
            {
                return;
            }
            StringBuilder builder;
            builder.Append("Response status code does not indicate success: ");
            builder.Append(static_cast<Int64>(StatusCode));
            if (!ReasonPhrase.IsEmpty())
            {
                builder.Append(" (");
                builder.Append(ReasonPhrase.CStr(), ReasonPhrase.Length());
                builder.Append(")");
            }
            Runtime::ThrowHelper::Throw<HttpRequestException>(builder.ToString());
        }

        /// <summary>执行 <c>ReadContentAsString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ReadContentAsString() const
        {
            return Content == nullptr ? String() : Content->ReadAsString();
        }
    };

    // ========================================================================
    //  Implementation：带缓冲的 socket 读取
    // ========================================================================
    namespace Implementation
    {
        // --------------------------------------------------------------------
        //  BodySink —— 流式正文的逐段接收器（SendStreaming 用）
        //
        //  每收到一段正文回调一次；返回 false 表示中止读取（用户取消等），
        //  客户端随后关闭连接且不缓存 keep-alive。
        // --------------------------------------------------------------------
        /// <summary>别名 <c>BodySink</c>：等价于声明中的目标类型。</summary>
        using BodySink = std::function<bool(const Byte* data, SizeType length)>;

        // --------------------------------------------------------------------
        //  HttpTransport —— 裸 TCP 或 TLS over TCP 的统一读写口
        //
        //  没有它的话，SocketReader 与请求发送两处都要各写一遍
        //  “有 TLS 走流、没 TLS 走 socket”的分支。
        // --------------------------------------------------------------------
        /// <summary>类型 <c>HttpTransport</c>：职责与用法见下列公开成员。</summary>
        class HttpTransport
        {
        private:
            /// <summary>保存 <c>client</c> 的状态；类型与取值范围见声明。</summary>
            Network::TcpClient client;
            /// <summary>保存 <c>networkStream</c> 的状态；类型与取值范围见声明。</summary>
            Net::Sockets::NetworkStream* networkStream = nullptr;
            /// <summary>保存 <c>tlsStream</c> 的状态；类型与取值范围见声明。</summary>
            Net::Security::Tls13Client* tlsStream = nullptr;

        public:
            /// <summary>提供 <c>HttpTransport</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            HttpTransport() = default;
            /// <summary>keep-alive 复用时携带的预读残留（SocketReader 交接）。</summary>
            Collections::List<Byte> pending;
            /// <summary>pending 的读取偏移。</summary>
            SizeType pendingOffset = 0;


            /// <summary>构造 <c>HttpTransport</c>：按参数初始化实例。</summary>
            /// <param name="arg1">输入参数 <c>const HttpTransport&amp;</c>。</param>
            HttpTransport(const HttpTransport&) = delete;
            /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
            HttpTransport& operator=(const HttpTransport&) = delete;

            /// <summary>提供 <c>~HttpTransport</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ~HttpTransport()
            {
                delete tlsStream;
                tlsStream = nullptr;
                delete networkStream;
                networkStream = nullptr;
            }

            /// <summary>提供 <c>Client</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Network::TcpClient& Client() noexcept
            {
                return client;
            }

            /// <summary>纯 TCP 连接（逐 endpoint 尝试）。</summary>
            bool ConnectTcp(const Collections::List<Network::IPEndPoint>& endpoints,
                            Int32 timeoutMilliseconds, const String& host, String& reason)
            {
                for (const Network::IPEndPoint& endpoint : endpoints)
                {
                    if (client.Connect(endpoint, timeoutMilliseconds) != Network::SocketError::None)
                    {
                        continue;
                    }
                    (void)client.GetSocket().SetReceiveTimeout(timeoutMilliseconds);
                    return true;
                }
                if (reason.IsEmpty())
                {
                    reason = String("Failed to connect to: ") + host;
                }
                return false;
            }

            /// <summary>在已建立的 TCP 连接上完成 TLS 握手。</summary>
            bool StartTls(const String& host, String& reason)
            {
                networkStream = new Net::Sockets::NetworkStream(client.GetSocket());
                tlsStream = new Net::Security::Tls13Client(*networkStream);
                try
                {
                    tlsStream->AuthenticateAsClient(host);
                    return true;
                }
                catch (const Runtime::Exception& error)
                {
                    reason = String("TLS handshake failed: ") + error.Message();
                    delete tlsStream;
                    tlsStream = nullptr;
                    delete networkStream;
                    networkStream = nullptr;
                    client.Close();
                    return false;
                }
            }

            /// <summary>连接并在 secure 时完成 TLS 握手（无代理路径）。</summary>
            bool Connect(const Collections::List<Network::IPEndPoint>& endpoints,
                         Int32 timeoutMilliseconds, const String& host, bool secure,
                         String& reason)
            {
                // 逐个 endpoint 尝试：TLS 握手失败也要换下一个，
                // 因为同一域名的不同边缘节点支持的证书/签名算法可能不一样。
                for (const Network::IPEndPoint& endpoint : endpoints)
                {
                    if (client.Connect(endpoint, timeoutMilliseconds) != Network::SocketError::None)
                    {
                        continue;
                    }
                    (void)client.GetSocket().SetReceiveTimeout(timeoutMilliseconds);

                    if (!secure)
                    {
                        return true;
                    }
                    if (StartTls(host, reason))
                    {
                        return true;
                    }
                }
                if (reason.IsEmpty())
                {
                    reason = String("Failed to connect to: ") + host;
                }
                return false;
            }

            /// <summary>通过代理建立 CONNECT 隧道（逐字节读取响应头，
            /// 避免 SocketReader 预读吞掉隧道数据）。</summary>
            /// <param name="targetHost">目标主机。</param>
            /// <param name="targetPort">目标端口。</param>
            /// <param name="reason">失败原因。</param>
            /// <returns>隧道建立成功时 true。</returns>
            bool SendConnectRequest(const String& targetHost, UInt16 targetPort,
                                    String& reason)
            {
                StringBuilder head;
                head.Append("CONNECT ");
                head.Append(targetHost.CStr(), targetHost.Length());
                head.Append(':');
                head.Append(static_cast<Int64>(targetPort));
                head.Append(" HTTP/1.1\r\n");
                head.Append("Host: ");
                head.Append(targetHost.CStr(), targetHost.Length());
                head.Append(':');
                head.Append(static_cast<Int64>(targetPort));
                head.Append("\r\n\r\n");
                String headText = head.ToString();
                if (!Write(headText.Data(), headText.Length()))
                {
                    reason = String("Failed to send CONNECT to proxy");
                    return false;
                }
                // 逐字节读到 CRLFCRLF 终止符；响应很小，逐字节读取
                // 保证隧道数据不被预读缓冲吞掉
                const Byte terminator[4] = { 13u, 10u, 13u, 10u };
                SizeType matched = 0;
                SizeType totalRead = 0;
                String responseText;
                while (totalRead < 8192)
                {
                    Byte single = 0;
                    const Int64 read = Read(&single, 1);
                    if (read <= 0)
                    {
                        break;
                    }
                    ++totalRead;
                    responseText.Append(static_cast<char>(single));
                    if (single == terminator[matched])
                    {
                        ++matched;
                        if (matched == 4u)
                        {
                            break;
                        }
                    }
                    else
                    {
                        matched = (single == terminator[0]) ? 1u : 0u;
                    }
                }
                if (matched != 4u)
                {
                    reason = String("Proxy CONNECT response incomplete");
                    return false;
                }
                // 状态行校验："HTTP/1.x 200" 才算成功
                const SizeType space = responseText.IndexOf(' ');
                if (space == InvalidIndex ||
                    responseText.SubString(space + 1, 3) != String("200"))
                {
                    reason = String("Proxy refused CONNECT: ") + responseText;
                    return false;
                }
                return true;
            }

            /// <summary>读；返回 0 表示对端关闭</summary>
            /// <param name="buffer">目标缓冲区。</param>
            /// <param name="capacity">容量上限。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Int64 Read(void* buffer, SizeType capacity) noexcept
            {
                if (tlsStream != nullptr)
                {
                    const Int64 read = tlsStream->Read(buffer, capacity);
                    return read > 0 ? read : 0;
                }
                Network::IoStatus status = client.Receive(buffer, capacity);
                if (status.IsClosed() || status.Transferred <= 0)
                {
                    return 0;
                }
                return static_cast<Int64>(status.Transferred);
            }

            /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
            /// <param name="data">其类型与用途由方法签名决定。</param>
            /// <param name="length">长度（元素个数或字节数）。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] bool Write(const void* data, SizeType length) noexcept
            {
                if (tlsStream != nullptr)
                {
                    // Tls13Client 失败时抛异常；这里转成返回值，保持调用点简单
                    try
                    {
                        tlsStream->Write(data, length);
                    }
                    catch (...)
                    {
                        return false;
                    }
                    return true;
                }
                return client.Send(data, length).IsSuccess();
            }
        };

        /// <summary>类型 <c>SocketReader</c>：职责与用法见下列公开成员。</summary>
        class SocketReader
        {
        private:
            /// <summary>保存 <c>transport</c> 的状态；类型与取值范围见声明。</summary>
            HttpTransport& transport;
            /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> buffer;
            /// <summary>保存 <c>offset</c> 的状态；类型与取值范围见声明。</summary>
            SizeType offset;

            /// <summary>再收一批数据；返回 false 表示对端关闭或出错</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            bool Fill()
            {
                Byte chunk[8192];
                const Int64 read = transport.Read(chunk, sizeof(chunk));
                if (read <= 0)
                {
                    return false;
                }
                buffer.PushRange(chunk, static_cast<SizeType>(read));
                return true;
            }

        public:
            /// <summary>提供 <c>SocketReader</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="source">源对象或源数据。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit SocketReader(HttpTransport& source) noexcept
                : transport(source)
                , offset(0)
            {
                // keep-alive 复用：接走上一次请求预读的残留字节
                if (source.pending.IsEmpty() == false)
                {
                    buffer = source.pending;
                    offset = source.pendingOffset;
                    source.pending.Clear();
                    source.pendingOffset = 0;
                }
            }

            /// <summary>把未消费的预读残留交还 transport（keep-alive 复用前调用）。</summary>
            void DetachLeftover()
            {
                transport.pending.Clear();
                transport.pendingOffset = 0;
                const SizeType leftover = buffer.Count() - offset;
                if (leftover != 0)
                {
                    // 批量搬运残留：旧实现逐字节 Add，残留一大就变成纯拷贝循环
                    transport.pending.PushRange(buffer.Data() + offset, leftover);
                }
            }

            /// <summary>读一行（去掉 CRLF）</summary>
            /// <param name="line">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            bool ReadLine(String& line)
            {
                while (true)
                {
                    for (SizeType i = offset; i + 1 < buffer.Count(); ++i)
                    {
                        if (buffer[i] == '\r' && buffer[i + 1] == '\n')
                        {
                            SizeType length = i - offset;
                            line = String(reinterpret_cast<const char*>(buffer.Data() + offset), length);
                            offset = i + 2;
                            return true;
                        }
                    }
                    if (!Fill())
                    {
                        return false;
                    }
                }
            }

            /// <summary>读满 count 字节（先取缓冲里剩余的）</summary>
            /// <param name="destination">目标对象或目标缓冲区。</param>
            /// <param name="count">元素个数。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            bool ReadExact(void* destination, SizeType count)
            {
                Byte* target = static_cast<Byte*>(destination);
                SizeType copied = 0;
                if (offset < buffer.Count())
                {
                    SizeType available = buffer.Count() - offset;
                    SizeType take = available < count ? available : count;
                    std::memcpy(target, buffer.Data() + offset, take);
                    offset += take;
                    copied = take;
                }
                while (copied < count)
                {
                    const Int64 read = transport.Read(target + copied, count - copied);
                    if (read <= 0)
                    {
                        return false;
                    }
                    copied += static_cast<SizeType>(read);
                }
                return true;
            }

            /// <summary>读到连接关闭</summary>
            /// <param name="output">输出缓冲；成功时被写入结果。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            bool ReadToEnd(Collections::List<Byte>& output)
            {
                if (offset < buffer.Count())
                {
                    output.PushRange(buffer.Data() + offset, buffer.Count() - offset);
                    offset = buffer.Count();
                }
                Byte chunk[8192];
                while (true)
                {
                    const Int64 read = transport.Read(chunk, sizeof(chunk));
                    if (read <= 0)
                    {
                        return true;
                    }
                    output.PushRange(chunk, static_cast<SizeType>(read));
                }
            }

            /// <summary>读 count 字节并追加到输出</summary>
            /// <param name="output">输出缓冲；成功时被写入结果。</param>
            /// <param name="count">元素个数。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            /// <remarks>读不满（服务器提前关闭）时**保留已读到的真实字节**、
            /// 只去掉未填满的尾巴——先 Resize(count) 再补零会留下零尾巴污染
            /// 响应体，回滚到调用前长度则会丢掉真实数据。两种历史缺陷都由
            /// 这份"边读边填、失败时收缩到实际长度"的实现消除。</remarks>
            bool ReadInto(Collections::List<Byte>& output, SizeType count)
            {
                if (count == 0)
                {
                    return true;
                }
                const SizeType start = output.Count();
                output.Resize(start + count);
                SizeType filled = 0;
                // 必须先消费缓冲里未读的字节——响应头与正文常在同一分段到达，
                // 跳过缓冲直接读 transport 会丢掉正文开头并阻塞到对端关闭
                if (offset < buffer.Count())
                {
                    const SizeType available = buffer.Count() - offset;
                    const SizeType take = (available < count - filled)
                                               ? available
                                               : (count - filled);
                    std::memcpy(output.Data() + start, buffer.Data() + offset, take);
                    offset += take;
                    filled += take;
                }
                while (filled < count)
                {
                    const Int64 read = transport.Read(
                        output.Data() + start + filled, count - filled);
                    if (read <= 0)
                    {
                        output.Resize(start + filled);
                        return false;
                    }
                    filled += static_cast<SizeType>(read);
                }
                return true;
            }

            /// <summary>
            /// 读至多 maxBytes 字节追加到输出（少读不算失败）。
            /// 用于连接关闭定界的流式正文：读到 EOF 返回 false。
            /// </summary>
            /// <param name="output">输出列表（追加）。</param>
            /// <param name="maxBytes">本次最多读取的字节数（须大于 0）。</param>
            /// <returns>是否读到了数据。</returns>
            bool ReadSome(Collections::List<Byte>& output, SizeType maxBytes)
            {
                if (maxBytes == 0)
                {
                    return true;
                }
                if (offset < buffer.Count())
                {
                    const SizeType available = buffer.Count() - offset;
                    const SizeType take = available < maxBytes ? available : maxBytes;
                    output.PushRange(buffer.Data() + offset, take);
                    offset += take;
                    return true;
                }
                Byte chunk[8192];
                const SizeType want = maxBytes < sizeof(chunk) ? maxBytes
                                                               : static_cast<SizeType>(sizeof(chunk));
                const Int64 read = transport.Read(chunk, want);
                if (read <= 0)
                {
                    return false;
                }
                output.PushRange(chunk, static_cast<SizeType>(read));
                return true;
            }
        };

        /// <summary>判断 <c>IsRedirect</c> 描述的条件是否成立。</summary>
        /// <param name="statusCode">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] inline bool IsRedirect(Int32 statusCode) noexcept
        {
            return statusCode == 301 || statusCode == 302 || statusCode == 303 ||
                   statusCode == 307 || statusCode == 308;
        }

        /// <summary>去掉视图首尾 ASCII 空白（空格、制表符与回车）。</summary>
        /// <param name="text">输入文本视图。</param>
        /// <returns>裁剪后的子视图（不分配）。</returns>
        [[nodiscard]] inline StringView TrimAsciiView(const StringView& text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r'))
            {
                --end;
            }
            return text.SubView(start, end - start);
        }

        /// <summary>去掉字符串首尾 ASCII 空白并返回新串。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的新字符串。</returns>
        [[nodiscard]] inline String TrimAscii(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r'))
            {
                --end;
            }
            return text.SubString(start, end - start);
        }

        /// <summary>从输入构造或解析出 <c>ParseHexLength</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline bool ParseHexLength(const String& text, UInt64& value)
        {
            value = 0;
            SizeType index = 0;
            bool any = false;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                char character = text[index];
                UInt32 digit = 0;
                if (character >= '0' && character <= '9')
                {
                    digit = static_cast<UInt32>(character - '0');
                }
                else if (character >= 'a' && character <= 'f')
                {
                    digit = static_cast<UInt32>(character - 'a' + 10);
                }
                else if (character >= 'A' && character <= 'F')
                {
                    digit = static_cast<UInt32>(character - 'A' + 10);
                }
                else
                {
                    break;
                }
                // 溢出守卫：恶意服务器发送超长 chunk-size 行（如 40 个 F）会让
                // UInt64 静默回绕，后续 ReadInto 的 start+count 回绕会写越界
                if (value > ((std::numeric_limits<UInt64>::max)() - digit) / 16)
                {
                    return false;
                }
                value = value * 16 + digit;
                any = true;
                ++index;
            }
            return any;
        }

        /// <summary>零分配解析十进制 Content-Length：跳过前导空白，读到非数字为止。</summary>
        /// <param name="text">Content-Length 头文本（可含空白）。</param>
        /// <returns>解析出的字节数；无数字或溢出时返回 0（按"无正文"处理）。</returns>
        /// <remarks>取代旧实现中为 strtoull 临时构造的 std::string，头解析热路径
        /// 不再产生堆分配。</remarks>
        [[nodiscard]] inline SizeType ParseContentLength(const String& text)
        {
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength &&
                   (text[index] == ' ' || text[index] == '\t'))
            {
                ++index;
            }
            if (index >= textLength || text[index] < '0' || text[index] > '9')
            {
                return 0;
            }
            UInt64 value = 0;
            while (index < textLength && text[index] >= '0' && text[index] <= '9')
            {
                const UInt32 digit = static_cast<UInt32>(text[index] - '0');
                if (value > ((std::numeric_limits<UInt64>::max)() - digit) / 10)
                {
                    return 0;
                }
                value = value * 10 + digit;
                ++index;
            }
            return static_cast<SizeType>(value);
        }

    }  // namespace Implementation

    // ========================================================================
    //  HttpClient
    // ========================================================================
    /// <summary>类型 <c>HttpClient</c>：职责与用法见下列公开成员。</summary>
    class HttpClient
    {
    private:
        /// <summary>保存 <c>baseAddress</c> 的状态；类型与取值范围见声明。</summary>
        Uri baseAddress;
        /// <summary>保存 <c>defaultRequestHeaders</c> 的状态；类型与取值范围见声明。</summary>
        HttpHeaders defaultRequestHeaders;
        /// <summary>保存 <c>timeout</c> 的状态；类型与取值范围见声明。</summary>
        Time::TimeSpan timeout;
        /// <summary>保存 <c>maxAutomaticRedirections</c> 的状态；类型与取值范围见声明。</summary>
        Int32 maxAutomaticRedirections;
        /// <summary>字段 <c>proxyHost</c>（空 = 不走代理）。</summary>
        String proxyHost;
        /// <summary>保存 <c>proxyPort</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 proxyPort = 0;
        /// <summary>字段 <c>keepAlive</c>（true = 复用连接，不发 Connection: close）。</summary>
        bool keepAlive = false;
        /// <summary>字段 <c>cachedTransport</c>（keep-alive 缓存的连接）。</summary>
        Memory::SharedPointer<Implementation::HttpTransport> cachedTransport;
        /// <summary>字段 <c>cachedConnectionKey</c>（缓存连接的 endpoint 键）。</summary>
        String cachedConnectionKey;

        /// <summary>提供 <c>TimeoutMilliseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 TimeoutMilliseconds() const noexcept
        {
            const Int64 milliseconds = static_cast<Int64>(timeout.TotalMilliseconds());
            return milliseconds <= 0 ? 100000 : static_cast<Int32>(milliseconds);
        }

        /// <summary>把另一个对象的内容合并进当前对象；冲突处理见实现。</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Uri CombineWithBase(const Uri& uri) const
        {
            if (uri.IsAbsoluteUri() || !baseAddress.IsAbsoluteUri())
            {
                return uri;
            }
            return baseAddress.Resolve(uri.ToString());
        }

        /// <summary>单次请求：建立连接 → 写请求 → 读响应</summary>
        /// <param name="request">其类型与用途由方法签名决定。</param>
        /// <param name="bodySink">
        /// 可选的流式正文接收器（SendStreaming 传入）：每收到一段正文回调一次，
        /// 返回 false 中止读取。流式路径不缓存 keep-alive 连接、不组装
        /// ByteArrayContent（正文已交给接收器）。
        /// </param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] HttpResponseMessage SendOnce(const HttpRequestMessage& request,
                                                  const Implementation::BodySink* bodySink = nullptr)
        {
            Uri target = CombineWithBase(request.RequestUri);
            if (!target.IsAbsoluteUri())
            {
                Runtime::ThrowHelper::Throw<HttpRequestException>(String("Request URI must be absolute"));
            }
            const bool secure = target.Scheme() == String("https");
            if (!secure && !(target.Scheme() == String("http")))
            {
                Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
                    String("Only http:// and https:// are supported by this client"));
            }

            UInt16 port = static_cast<UInt16>(target.Port() <= 0 ? (secure ? 443 : 80)
                                                                : target.Port());
            const bool viaProxy = HasProxy();
            // 注意：Host() 通常是原 URI 的切片，CStr() 不会在切片末尾截断，
            // 传给 getaddrinfo 会把端口与路径一起吃进去；这里复制成独立字符串。
            std::string hostText(target.Host().Data(), target.Host().Length());
            // keep-alive：优先复用缓存的连接（同 scheme://host:port 且代理配置一致）
            const String connectionKey = (viaProxy ? String(proxyHost) + String(":") +
                                          String(std::to_string(proxyPort).c_str()) +
                                          String(" -> ") : String()) +
                                         (secure ? String("https://") : String("http://")) +
                                         String(target.Host().Data(), target.Host().Length()) +
                                         String(":") +
                                         String(std::to_string(port).c_str());
            bool reused = false;
            Memory::SharedPointer<Implementation::HttpTransport> transportHolder;
            Implementation::HttpTransport* transportPtr = nullptr;
            if (keepAlive && cachedTransport != nullptr &&
                cachedConnectionKey == connectionKey)
            {
                transportHolder = cachedTransport;
                transportPtr = cachedTransport.Get();
                reused = true;
            }
            else
            {
                transportHolder = Memory::MakeShared<Implementation::HttpTransport>();
                transportPtr = transportHolder.Get();
            }
            Implementation::HttpTransport& transport = *transportPtr;
            String connectError;
            if (reused == false)
            {
            if (viaProxy)
            {
                std::string proxyHostText(proxyHost.Data(), proxyHost.Length());
                Collections::List<Network::IPEndPoint> proxyEndpoints =
                    Network::Dns::GetEndPoints(proxyHostText.c_str(), proxyPort);
                if (proxyEndpoints.IsEmpty())
                {
                    Runtime::ThrowHelper::Throw<HttpRequestException>(
                        String("Failed to resolve proxy: ") + proxyHost);
                }
                if (!transport.ConnectTcp(proxyEndpoints, TimeoutMilliseconds(), proxyHost,
                                          connectError))
                {
                    Runtime::ThrowHelper::Throw<HttpRequestException>(connectError);
                }
                if (secure)
                {
                    // 隧道建好后对目标主机做 TLS 握手
                    if (!transport.SendConnectRequest(target.Host(), port, connectError) ||
                        !transport.StartTls(target.Host(), connectError))
                    {
                        Runtime::ThrowHelper::Throw<HttpRequestException>(connectError);
                    }
                }
            }
            else
            {
                Collections::List<Network::IPEndPoint> endpoints =
                    Network::Dns::GetEndPoints(hostText.c_str(), port);
                if (endpoints.IsEmpty())
                {
                    Runtime::ThrowHelper::Throw<HttpRequestException>(
                        String("Failed to resolve host: ") + target.Host());
                }
                if (!transport.Connect(endpoints, TimeoutMilliseconds(), target.Host(), secure,
                                       connectError))
                {
                    Runtime::ThrowHelper::Throw<HttpRequestException>(connectError);
                }
            }
            }   // reused == false（新连接路径）

            // ---- 构造请求 ----
            // 连续正文直接借用内容对象的只读视图，避免 StringContent /
            // ByteArrayContent 在每次发送时先复制到临时 List<Byte>。
            Collections::List<Byte> body;
            Collections::Span<const Byte> bodySpan;
            bool hasBodySpan = false;
            if (request.Content != nullptr)
            {
                hasBodySpan = request.Content->TryGetSpan(bodySpan);
                if (!hasBodySpan)
                {
                    (void)request.Content->TryGetBytes(body);
                }
            }
            const SizeType bodyLength = hasBodySpan ? bodySpan.Count() : body.Count();

            String path = target.AbsolutePath();
            if (path.IsEmpty())
            {
                path = String("/");
            }
            if (!target.Query().IsEmpty())
            {
                path = path + String("?") + target.Query();
            }

            StringBuilder head;
            head.Append(request.Method.Name.CStr(), request.Method.Name.Length());
            head.Append(' ');
            if (viaProxy && !secure)
            {
                // 代理请求（RFC 7230 5.3.2）：请求目标为绝对形式
                String absolute = target.Scheme();
                absolute.Append("://");
                absolute.Append(target.Host());
                if (port != (secure ? 443 : 80))
                {
                    absolute.Append(':');
                    absolute.Append(static_cast<Int64>(port));
                }
                absolute.Append(path);
                head.Append(absolute.CStr(), absolute.Length());
            }
            else
            {
                head.Append(path.CStr(), path.Length());
            }
            head.Append(" HTTP/1.1\r\n");
            head.Append("Host: ");
            head.Append(target.Host().CStr(), target.Host().Length());
            if ((secure && port != 443) || (!secure && port != 80))
            {
                head.Append(':');
                head.Append(static_cast<Int64>(port));
            }
            head.Append("\r\n");
            head.Append("User-Agent: ASL-HttpClient/1.0\r\n");
            head.Append("Accept: */*\r\n");
            head.Append(keepAlive ? "Connection: keep-alive\r\n"
                                  : "Connection: close\r\n");

            // 默认头部（不覆盖请求里已显式设置的）；ForEach 零分配遍历视图
            defaultRequestHeaders.ForEach([&head, &request](const StringView& name, const StringView& value)
            {
                if (!request.Headers.ContainsView(name))
                {
                    head.Append(name.Data(), name.Length());
                    head.Append(": ");
                    head.Append(value.Data(), value.Length());
                    head.Append("\r\n");
                }
            });
            request.Headers.ForEach([&head](const StringView& name, const StringView& value)
            {
                head.Append(name.Data(), name.Length());
                head.Append(": ");
                head.Append(value.Data(), value.Length());
                head.Append("\r\n");
            });
            if (request.Content != nullptr)
            {
                request.Content->Headers().ForEach([&head](const StringView& name, const StringView& value)
                {
                    head.Append(name.Data(), name.Length());
                    head.Append(": ");
                    head.Append(value.Data(), value.Length());
                    head.Append("\r\n");
                });
                head.Append("Content-Length: ");
                head.Append(static_cast<Int64>(bodyLength));
                head.Append("\r\n");
            }
            head.Append("\r\n");

            String headText = head.ToString();
            const Byte* bodyData = hasBodySpan ? bodySpan.Data() : body.Data();
            const auto writeRequest = [&]() -> bool
            {
                if (!transport.Write(headText.Data(), headText.Length()))
                {
                    return false;
                }
                if (bodyLength != 0 && !transport.Write(bodyData, bodyLength))
                {
                    return false;
                }
                return true;
            };
            // 复用的连接可能已被服务器静默关闭（陈旧连接）：写失败时
            // 断开缓存、重新连接并重发一次
            if (writeRequest() == false)
            {
                if (reused == false)
                {
                    Runtime::ThrowHelper::Throw<HttpRequestException>(
                        String("Failed to send request"));
                }
                cachedTransport.Reset();
                cachedConnectionKey = String();
                transport.Client().Close();

                // 完整重连（代理 / TLS 路径都重走一遍）
                Implementation::HttpTransport fresh;
                if (viaProxy)
                {
                    std::string proxyHostText(proxyHost.Data(), proxyHost.Length());
                    Collections::List<Network::IPEndPoint> proxyEndpoints =
                        Network::Dns::GetEndPoints(proxyHostText.c_str(), proxyPort);
                    if (proxyEndpoints.IsEmpty() ||
                        !transport.ConnectTcp(proxyEndpoints, TimeoutMilliseconds(),
                                              proxyHost, connectError))
                    {
                        Runtime::ThrowHelper::Throw<HttpRequestException>(connectError);
                    }
                    if (secure && (!transport.SendConnectRequest(target.Host(), port,
                                                                 connectError) ||
                                   !transport.StartTls(target.Host(), connectError)))
                    {
                        Runtime::ThrowHelper::Throw<HttpRequestException>(connectError);
                    }
                }
                else
                {
                    Collections::List<Network::IPEndPoint> endpoints =
                        Network::Dns::GetEndPoints(hostText.c_str(), port);
                    if (endpoints.IsEmpty() ||
                        !transport.Connect(endpoints, TimeoutMilliseconds(),
                                           target.Host(), secure, connectError))
                    {
                        Runtime::ThrowHelper::Throw<HttpRequestException>(connectError);
                    }
                }
                if (writeRequest() == false)
                {
                    Runtime::ThrowHelper::Throw<HttpRequestException>(
                        String("Failed to send request after reconnect"));
                }
            }

            // ---- 读响应 ----
            Implementation::SocketReader reader(transport);
            String statusLine;
            if (!reader.ReadLine(statusLine))
            {
                Runtime::ThrowHelper::Throw<HttpRequestException>(String("Empty response"));
            }

            HttpResponseMessage response;
            // "HTTP/1.1 200 OK"
            SizeType firstSpace = statusLine.IndexOf(' ');
            if (firstSpace == InvalidIndex)
            {
                Runtime::ThrowHelper::Throw<HttpRequestException>(String("Malformed status line"));
            }
            response.Version = statusLine.SubString(5, firstSpace - 5);
            SizeType secondSpace = statusLine.IndexOf(' ', firstSpace + 1);
            String codeText = secondSpace == InvalidIndex
                                  ? statusLine.SubString(firstSpace + 1)
                                  : statusLine.SubString(firstSpace + 1, secondSpace - firstSpace - 1);
            std::string codeStd(codeText.Data(), codeText.Length());
            response.StatusCode = static_cast<Int32>(std::strtol(codeStd.c_str(), nullptr, 10));
            if (secondSpace != InvalidIndex)
            {
                response.ReasonPhrase = statusLine.SubString(secondSpace + 1);
            }
            else
            {
                response.ReasonPhrase = String(HttpReasonPhrase::Of(response.StatusCode));
            }

            while (true)
            {
                String line;
                if (!reader.ReadLine(line))
                {
                    break;
                }
                if (line.IsEmpty())
                {
                    break;
                }
                SizeType colon = line.IndexOf(':');
                if (colon == InvalidIndex)
                {
                    continue;
                }
                response.Headers.AddView(
                    line.SubView(0, colon),
                    Implementation::TrimAsciiView(line.SubView(colon + 1)));
            }

            // ---- 正文 ----
            Collections::List<Byte> content;
            String transferEncoding = response.Headers.GetOrEmpty(String("Transfer-Encoding"));
            String contentLengthText = response.Headers.GetOrEmpty(String("Content-Length"));
            bool streamAborted = false;

            if (response.StatusCode == 204 || response.StatusCode == 304 ||
                request.Method == HttpMethod::Head())
            {
                // 无正文
            }
            else if (bodySink != nullptr && response.StatusCode >= 200 &&
                     response.StatusCode < 300)
            {
                // 流式路径（仅 2xx）：每段正文直接交给接收器，不在客户端累积
                // 整块缓冲。非 2xx（含重定向）走下方缓冲路径——错误正文完整
                // 进入 Content，调用方在 SendStreaming 返回后可读出并诊断。
                // 块大小 16 KiB——对 SSE 是几条事件的粒度，对长下载也不会
                // 让回调过碎；接收器返回 false 即中止（例如用户取消）。
                constexpr SizeType kStreamBlock = 16 * 1024;
                // 复用同一块缓冲：逐块 Clear 后填新数据，避免每块都重新分配
                Collections::List<Byte> chunk;
                if (transferEncoding.Contains(String("chunked")))
                {
                    while (true)
                    {
                        String sizeLine;
                        if (!reader.ReadLine(sizeLine))
                        {
                            break;
                        }
                        UInt64 chunkSize = 0;
                        if (!Implementation::ParseHexLength(sizeLine, chunkSize))
                        {
                            break;
                        }
                        if (chunkSize == 0)
                        {
                            String trailer;
                            while (reader.ReadLine(trailer) && !trailer.IsEmpty())
                            {
                            }
                            break;
                        }
                        // 复用同一块缓冲：逐块 Clear 后填新数据，避免反复分配
                        chunk.Clear();
                        if (!reader.ReadInto(chunk, static_cast<SizeType>(chunkSize)))
                        {
                            break;
                        }
                        String terminator;
                        (void)reader.ReadLine(terminator);   // 块尾的 CRLF
                        if (!(*bodySink)(chunk.Data(), chunk.Count()))
                        {
                            streamAborted = true;
                            break;
                        }
                    }
                }
                else if (!contentLengthText.IsEmpty())
                {
                    const SizeType remaining = Implementation::ParseContentLength(contentLengthText);
                    SizeType delivered = 0;
                    // 复用同一块缓冲：逐块 Clear 后填新数据，避免每个 16KiB 块都新分配
                    Collections::List<Byte> block;
                    while (delivered < remaining && !streamAborted)
                    {
                        const SizeType take = remaining - delivered < kStreamBlock
                                                  ? remaining - delivered
                                                  : kStreamBlock;
                        block.Clear();
                        if (!reader.ReadInto(block, take))
                        {
                            break;
                        }
                        delivered += take;
                        if (!(*bodySink)(block.Data(), block.Count()))
                        {
                            streamAborted = true;
                        }
                    }
                }
                else
                {
                    // 连接关闭定界：读到 EOF 为止（ReadSome 少读不算失败）
                    Collections::List<Byte> block;
                    while (true)
                    {
                        block.Clear();
                        if (!reader.ReadSome(block, kStreamBlock))
                        {
                            break;
                        }
                        if (!(*bodySink)(block.Data(), block.Count()))
                        {
                            streamAborted = true;
                            break;
                        }
                    }
                }
            }
            else if (transferEncoding.Contains(String("chunked")))
            {
                while (true)
                {
                    String sizeLine;
                    if (!reader.ReadLine(sizeLine))
                    {
                        break;
                    }
                    UInt64 chunkSize = 0;
                    if (!Implementation::ParseHexLength(sizeLine, chunkSize))
                    {
                        break;
                    }
                    if (chunkSize == 0)
                    {
                        // 跳过 trailer
                        String trailer;
                        while (reader.ReadLine(trailer) && !trailer.IsEmpty())
                        {
                        }
                        break;
                    }
                    if (!reader.ReadInto(content, static_cast<SizeType>(chunkSize)))
                    {
                        break;
                    }
                    String terminator;
                    (void)reader.ReadLine(terminator);   // 块尾的 CRLF
                }
            }
            else if (!contentLengthText.IsEmpty())
            {
                const SizeType length = Implementation::ParseContentLength(contentLengthText);
                // Content-Length 已知：一次预留到位，避免正文收集过程中的反复扩容搬运
                content.Reserve(length);
                (void)reader.ReadInto(content, length);
            }
            else
            {
                (void)reader.ReadToEnd(content);
            }

            // 缓冲路径（含流式请求遇到非 2xx 时的错误正文）一律组装 Content；
            // 只有 2xx 流式路径 content 为空、保持 null。
            if (!content.IsEmpty() ||
                (bodySink == nullptr && request.Method != HttpMethod::Head()))
            {
                // 已收集缓冲整体移动进 ByteArrayContent：响应体不再被复制第二份，
                // 内存峰值从两份正文降为一份。
                response.Content = Memory::MakeShared<ByteArrayContent>(std::move(content));
                String contentType = response.Headers.GetOrEmpty(String("Content-Type"));
                if (!contentType.IsEmpty())
                {
                    response.Content->Headers().Set(String("Content-Type"), contentType);
                }
            }

            // ---- keep-alive 复用判定 ----
            // 流式路径不缓存连接：正文由接收器消费，且 SSE 等场景连接
            // 生命周期由服务端控制；中止读取时连接状态也不可复用。
            bool responseAllowsReuse = false;
            if (bodySink == nullptr && keepAlive && response.Version == String("1.1"))
            {
                const String connectionHeader =
                    response.Headers.GetOrEmpty(String("Connection"));
                responseAllowsReuse =
                    connectionHeader.Contains(String("close")) == false;
            }
            if (responseAllowsReuse)
            {
                reader.DetachLeftover();
                cachedTransport = transportHolder;
                cachedConnectionKey = connectionKey;
            }
            else
            {
                cachedTransport.Reset();
                cachedConnectionKey = String();
                transport.Client().Close();
            }
            return response;
}

    public:
        /// <summary>提供 <c>HttpClient</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        HttpClient() noexcept
            : timeout(Time::TimeSpan::FromMilliseconds(100000))
            , maxAutomaticRedirections(50)
        {}

        /// <summary>提供 <c>HttpClient</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit HttpClient(const Uri& address)
            : HttpClient()
        {
            baseAddress = address;
        }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>BaseAddress</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Uri& BaseAddress() noexcept { return baseAddress; }
        /// <summary>提供 <c>BaseAddress</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Uri& BaseAddress() const noexcept { return baseAddress; }

        /// <summary>提供 <c>DefaultRequestHeaders</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] HttpHeaders& DefaultRequestHeaders() noexcept { return defaultRequestHeaders; }
        /// <summary>提供 <c>DefaultRequestHeaders</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const HttpHeaders& DefaultRequestHeaders() const noexcept
        {
            return defaultRequestHeaders;
        }

        /// <summary>提供 <c>Timeout</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Time::TimeSpan Timeout() const noexcept { return timeout; }
        /// <summary>设置 <c>SetTimeout</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetTimeout(Time::TimeSpan value) noexcept { timeout = value; }

        /// <summary>提供 <c>MaxAutomaticRedirections</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 MaxAutomaticRedirections() const noexcept
        {
            return maxAutomaticRedirections;
        }

        /// <summary>设置 <c>SetMaxAutomaticRedirections</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetMaxAutomaticRedirections(Int32 value) noexcept
        {
            maxAutomaticRedirections = value < 0 ? 0 : value;
        }

        // --------------------------------------------------------------------
        // 同步发送（内部使用；对外暴露便于测试）
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Send</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="request">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        /// <summary>设置 HTTP 代理（http 目标走绝对 URI，https 目标先 CONNECT 隧道）。</summary>
        /// <param name="host">代理主机。</param>
        /// <param name="port">代理端口。</param>
        void SetProxy(const StringView& host, UInt16 port)
        {
            proxyHost = String(host);
            proxyPort = port;
        }

        /// <summary>清除代理设置。</summary>
        void ClearProxy() noexcept
        {
            proxyHost = String();
            proxyPort = 0;
        }

        /// <summary>是否配置了代理。</summary>
        /// <returns>已配置时 true。</returns>
        [[nodiscard]] bool HasProxy() const noexcept { return !proxyHost.IsEmpty(); }

        /// <summary>启用 / 禁用 keep-alive 连接复用（默认关闭，保持旧行为）。</summary>
        /// <param name="value">true = 复用连接。</param>
        void SetKeepAlive(bool value) noexcept { keepAlive = value; }

        /// <summary>是否启用 keep-alive 连接复用。</summary>
        /// <returns>启用时 true。</returns>
        [[nodiscard]] bool IsKeepAlive() const noexcept { return keepAlive; }

        /// <summary>关闭并释放 keep-alive 缓存的连接。</summary>
        /// <remarks>
        /// keep-alive 的连接由客户端持有，直到客户端析构才真正关闭。需要立刻让
        /// 对端看到 FIN 时必须显式调用：典型场景是测试里服务端要读到 EOF，或者
        /// 想强制下一次请求重新建连。不调用也不会泄漏，只是连接会多留一会儿。
        /// </remarks>
        void Close() noexcept
        {
            cachedTransport.Reset();
            cachedConnectionKey = String();
        }

        /// <summary>函数 <c>Send</c>：按参数完成对应操作。</summary>
        /// <param name="request">输入参数 <c>request</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] HttpResponseMessage Send(const HttpRequestMessage& request)
        {
            HttpRequestMessage current = request;
            for (Int32 redirect = 0; redirect <= maxAutomaticRedirections; ++redirect)
            {
                HttpResponseMessage response = SendOnce(current);
                if (!Implementation::IsRedirect(response.StatusCode))
                {
                    return response;
                }
                String location;
                if (!response.Headers.TryGet(String("Location"), location) || location.IsEmpty())
                {
                    return response;
                }
                Uri next = CombineWithBase(current.RequestUri).Resolve(location);
                current.RequestUri = next;
                if (response.StatusCode == 303)
                {
                    // 303 一律改成 GET，并按规范丢弃正文
                    current.Method = HttpMethod::Get();
                    current.Content.Reset();
                }
            }
            Runtime::ThrowHelper::Throw<HttpRequestException>(String("Too many redirects"));
        }

        /// <summary>流式发送：正文不经缓冲整存，逐段交给接收器。</summary>
        /// <param name="request">请求。</param>
        /// <param name="onChunk">
        /// 逐段接收器（chunked 按块、Content-Length 按 ≤16 KiB 分段、
        /// 连接关闭定界按读到的数据段）。返回 false 中止读取并关闭连接。
        /// </param>
        /// <returns>最终响应（状态码与头部可用；Content 恒为空——正文已交给接收器）。</returns>
        /// <remarks>
        /// 适用于 SSE / 长下载 / 大文件：不在客户端累积整块正文。
        /// 流式路径不缓存 keep-alive 连接（响应读毕即关闭）。
        /// 重定向自动跟随；极少见的"带正文的重定向"其正文也会进接收器，
        /// 接收器实现应只在状态码为 2xx 时才消费内容（见 AiClients 的用法）。
        /// </remarks>
        [[nodiscard]] HttpResponseMessage SendStreaming(const HttpRequestMessage& request,
                                                        Implementation::BodySink onChunk)
        {
            HttpRequestMessage current = request;
            for (Int32 redirect = 0; redirect <= maxAutomaticRedirections; ++redirect)
            {
                HttpResponseMessage response = SendOnce(current, &onChunk);
                if (!Implementation::IsRedirect(response.StatusCode))
                {
                    return response;
                }
                String location;
                if (!response.Headers.TryGet(String("Location"), location) || location.IsEmpty())
                {
                    return response;
                }
                Uri next = CombineWithBase(current.RequestUri).Resolve(location);
                current.RequestUri = next;
                if (response.StatusCode == 303)
                {
                    current.Method = HttpMethod::Get();
                    current.Content.Reset();
                }
            }
            Runtime::ThrowHelper::Throw<HttpRequestException>(String("Too many redirects"));
        }

        /// <summary>异步发送：工作线程里执行同步发送，返回 Task 句柄</summary>
        [[nodiscard]] Threading::Task<HttpResponseMessage> SendAsync(
            const HttpRequestMessage& request)
        {
            return Threading::TaskFactory::Run([this, request]() { return Send(request); });
        }

        // --------------------------------------------------------------------
        // 便捷方法
        // --------------------------------------------------------------------
        /// <summary>获取 <c>GetAsync</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="requestUri">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Threading::Task<HttpResponseMessage> GetAsync(const String& requestUri)
        {
            HttpRequestMessage request(HttpMethod::Get(), Uri(requestUri));
            return SendAsync(request);
        }

        /// <summary>获取 <c>GetAsync</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="requestUri">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Threading::Task<HttpResponseMessage> GetAsync(const Uri& requestUri)
        {
            HttpRequestMessage request(HttpMethod::Get(), requestUri);
            return SendAsync(request);
        }

        /// <summary>函数 <c>PostAsync</c>：按参数完成对应操作。</summary>
        /// <param name="requestUri">输入参数 <c>requestUri</c>。</param>
        /// <param name="content">输入参数 <c>content</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Threading::Task<HttpResponseMessage> PostAsync(
            const String& requestUri, Memory::SharedPointer<HttpContent> content)
        {
            HttpRequestMessage request(HttpMethod::Post(), Uri(requestUri));
            request.Content = std::move(content);
            return SendAsync(request);
        }

        /// <summary>函数 <c>PutAsync</c>：按参数完成对应操作。</summary>
        /// <param name="requestUri">输入参数 <c>requestUri</c>。</param>
        /// <param name="content">输入参数 <c>content</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Threading::Task<HttpResponseMessage> PutAsync(
            const String& requestUri, Memory::SharedPointer<HttpContent> content)
        {
            HttpRequestMessage request(HttpMethod::Put(), Uri(requestUri));
            request.Content = std::move(content);
            return SendAsync(request);
        }

        /// <summary>移除 <c>DeleteAsync</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="requestUri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Threading::Task<HttpResponseMessage> DeleteAsync(const String& requestUri)
        {
            HttpRequestMessage request(HttpMethod::Delete(), Uri(requestUri));
            return SendAsync(request);
        }

        /// <summary>取字符串（失败或非 2xx 时抛异常）</summary>
        /// <param name="requestUri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String GetString(const String& requestUri)
        {
            HttpResponseMessage response = GetAsync(requestUri).Result();
            response.EnsureSuccessStatusCode();
            return response.ReadContentAsString();
        }
    };
}  // namespace ASL::Net::Http
