// ============================================================================
//  ASL/Net/JsonRpcDispatcher.h
//  JSON-RPC 2.0 分派器：方法表 + 请求校验 + 单条/批量响应
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Net/ 已有 HTTP 路由与中间件，但没有"把 JSON 请求翻译成处理函数编号"的层。
//  JSON-RPC 2.0 的出错分支比看上去多：解析失败、非法请求、未知方法、参数类型、
//  通知（无 id 不应有响应）、批量请求（空数组要报错、通知要跳过）。把这些规则
//  写死在一个分派器里，网络服务框架就只需要把响应文本塞回 HTTP body。
//
//  约定
//  --------------------------------------------------------------------------
//    * 方法名大小写敏感；重复注册报错；注册返回调用方标签（处理函数编号）；
//    * params 只校验"是数组或对象"，具体形参由处理函数自己解释；
//    * 通知（没有 id 成员）不产生响应，批量中只有通知时整体返回 null；
//    * 错误码沿用规范：-32700 / -32600 / -32601 / -32602。
// ============================================================================
#ifndef ASL_NET_JSONRPCDISPATCHER_H
#define ASL_NET_JSONRPCDISPATCHER_H

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Serialization/Json.h"
#include "../String.h"

#include <utility>

namespace ASL::Net
{
    /// <summary>JSON-RPC 2.0 标准错误码。</summary>
    struct JsonRpcErrorCodes final
    {
        /// <summary>JSON 解析失败。</summary>
        static constexpr Int32 ParseError = -32700;
        /// <summary>请求对象不合法。</summary>
        static constexpr Int32 InvalidRequest = -32600;
        /// <summary>方法不存在。</summary>
        static constexpr Int32 MethodNotFound = -32601;
        /// <summary>参数不合法。</summary>
        static constexpr Int32 InvalidParams = -32602;
    };

    /// <summary>JSON-RPC 2.0 分派器。</summary>
    class JsonRpcDispatcher final
    {
    public:
        /// <summary>注册一个方法。</summary>
        /// <param name="method">方法名。</param>
        /// <param name="tag">调用方标签（通常映射到处理函数）。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        bool Register(StringView method, Int32 tag, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const String name(method.Trim());
            if (name.IsEmpty())
            {
                SetError(error, "方法名不能为空");
                return false;
            }
            for (SizeType index = 0; index < entries.Count(); ++index)
            {
                if (entries[index].Method == name)
                {
                    SetNamedError(error, "方法重复注册：", name);
                    return false;
                }
            }
            Entry entry;
            entry.Method = name;
            entry.Tag = tag;
            entries.PushBack(std::move(entry));
            return true;
        }

        /// <summary>已注册方法数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries.Count(); }

        /// <summary>清空方法表。</summary>
        void Clear() noexcept { entries.Clear(); }

        /// <summary>查询方法标签。</summary>
        /// <param name="method">方法名。</param>
        /// <param name="tag">输出标签。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool TryFind(StringView method, Int32& tag) const
        {
            const String name(method);
            const SizeType entriesCount = entries.Count();
            for (SizeType index = 0; index < entriesCount; ++index)
            {
                if (entries[index].Method == name)
                {
                    tag = entries[index].Tag;
                    return true;
                }
            }
            return false;
        }

        /// <summary>分派一个已解析的请求。</summary>
        /// <param name="request">请求值（对象或数组）。</param>
        /// <returns>响应值；通知或全通知批量返回 null。</returns>
        [[nodiscard]] Serialization::JsonValue Dispatch(
            const Serialization::JsonValue& request) const
        {
            using Serialization::JsonValue;
            if (request.IsArray())
            {
                if (request.Count() == 0)
                {
                    return MakeError(JsonRpcErrorCodes::InvalidRequest,
                                     String("Invalid Request"), JsonValue(nullptr));
                }
                JsonValue responses = JsonValue::MakeArray();
                const SizeType requestCount = request.Count();
                for (SizeType index = 0; index < requestCount; ++index)
                {
                    const JsonValue single = HandleSingle(request[index]);
                    if (!single.IsNull()) { responses.Add(single); }
                }
                if (responses.Count() == 0) { return JsonValue(nullptr); }
                return responses;
            }
            return HandleSingle(request);
        }

        /// <summary>分派一段请求文本。</summary>
        /// <param name="text">请求 JSON 文本。</param>
        /// <param name="error">可选错误说明（仅解析失败时填写）。</param>
        /// <returns>响应文本；通知返回空串。</returns>
        [[nodiscard]] String DispatchText(StringView text, String* error = nullptr) const
        {
            using Serialization::JsonValue;
            if (error != nullptr) { error->Clear(); }
            JsonValue request;
            String parseError;
            if (!JsonValue::TryParse(String(text), request, &parseError))
            {
                if (error != nullptr) { *error = parseError; }
                const JsonValue response =
                    MakeError(JsonRpcErrorCodes::ParseError, String("Parse error"),
                              JsonValue(nullptr));
                return response.ToText(false);
            }
            const JsonValue response = Dispatch(request);
            if (response.IsNull()) { return String(); }
            return response.ToText(false);
        }

        /// <summary>构造一个错误响应。</summary>
        /// <param name="code">错误码。</param>
        /// <param name="message">错误消息。</param>
        /// <param name="id">请求 id（可为 null）。</param>
        /// <returns>错误响应对象。</returns>
        [[nodiscard]] static Serialization::JsonValue MakeError(
            Int32 code, const String& message, const Serialization::JsonValue& id)
        {
            using Serialization::JsonValue;
            JsonValue error = JsonValue::MakeObject();
            error.Set("code", JsonValue(code));
            error.Set("message", JsonValue(message));
            JsonValue response = JsonValue::MakeObject();
            response.Set("jsonrpc", JsonValue("2.0"));
            response.Set("id", id);
            response.Set("error", std::move(error));
            return response;
        }

    private:
        /// <summary>方法表项。</summary>
        struct Entry
        {
            /// <summary>方法名。</summary>
            String Method;
            /// <summary>调用方标签。</summary>
            Int32 Tag = 0;
        };

        /// <summary>处理单条请求。</summary>
        /// <param name="request">请求值。</param>
        /// <returns>响应值；通知返回 null。</returns>
        [[nodiscard]] Serialization::JsonValue HandleSingle(
            const Serialization::JsonValue& request) const
        {
            using Serialization::JsonValue;
            if (!request.IsObject())
            {
                return MakeError(JsonRpcErrorCodes::InvalidRequest, String("Invalid Request"),
                                 JsonValue(nullptr));
            }
            const JsonValue* idValue = request.Find("id");
            const bool hasId = idValue != nullptr;
            JsonValue id = hasId ? *idValue : JsonValue(nullptr);
            const JsonValue* version = request.Find("jsonrpc");
            if (version == nullptr || !version->IsString() ||
                version->AsString() != String("2.0"))
            {
                return hasId ? MakeError(JsonRpcErrorCodes::InvalidRequest,
                                         String("Invalid Request"), id)
                             : MakeError(JsonRpcErrorCodes::InvalidRequest,
                                         String("Invalid Request"), JsonValue(nullptr));
            }
            const JsonValue* methodValue = request.Find("method");
            if (methodValue == nullptr || !methodValue->IsString() ||
                methodValue->AsString().IsEmpty())
            {
                return MakeError(JsonRpcErrorCodes::InvalidRequest, String("Invalid Request"),
                                 id);
            }
            const String method = methodValue->AsString();
            Int32 tag = 0;
            const bool known = TryFind(StringView(method), tag);
            if (!known)
            {
                // 通知里的未知方法不产生响应
                if (!hasId) { return JsonValue(nullptr); }
                return MakeError(JsonRpcErrorCodes::MethodNotFound,
                                 String("Method not found"), id);
            }
            const JsonValue* params = request.Find("params");
            if (params != nullptr && !params->IsArray() && !params->IsObject() &&
                !params->IsNull())
            {
                return MakeError(JsonRpcErrorCodes::InvalidParams, String("Invalid params"),
                                 id);
            }
            if (!hasId) { return JsonValue(nullptr); }
            JsonValue response = JsonValue::MakeObject();
            response.Set("jsonrpc", JsonValue("2.0"));
            response.Set("id", id);
            response.Set("result", JsonValue(tag));
            return response;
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

        /// <summary>方法表。</summary>
        Collections::List<Entry> entries;
    };
}  // namespace ASL::Net

#endif  // ASL_NET_JSONRPCDISPATCHER_H
