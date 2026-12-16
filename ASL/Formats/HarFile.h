// ============================================================================
//  ASL/Formats/HarFile.h
//  HTTP Archive（HAR 1.2）读取与生成。
//
//    * 结构：log（version/creator/entries）→ entry（request/response/timings）；
//    * 请求：method/url/httpVersion/headers/queryString/postData/bodySize；
//    * 响应：status/statusText/httpVersion/headers/content/redirectURL；
//    * 时间：startedDateTime、总耗时与 send/wait/receive 分段；
//    * 基于 Serialization::JsonValue 解析与序列化，非法结构返回 false。
//  仅覆盖调试/回放常用字段；pages、cache、cookies 等未建模（读取时忽略）。
// ============================================================================
#ifndef ASL_FORMATS_HARFILE_H
#define ASL_FORMATS_HARFILE_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Serialization/Json.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>HAR 中的名值对（头部或查询参数）。</summary>
    struct HarNameValue
    {
        /// <summary>名称。</summary>
        String Name;
        /// <summary>值。</summary>
        String Value;
    };

    /// <summary>HAR 请求。</summary>
    struct HarRequest
    {
        /// <summary>HTTP 方法。</summary>
        String Method;
        /// <summary>完整 URL。</summary>
        String Url;
        /// <summary>HTTP 版本。</summary>
        String HttpVersion;
        /// <summary>请求头。</summary>
        Collections::List<HarNameValue> Headers;
        /// <summary>查询参数。</summary>
        Collections::List<HarNameValue> QueryString;
        /// <summary>POST 数据 MIME 类型。</summary>
        String PostDataMimeType;
        /// <summary>POST 数据文本。</summary>
        String PostDataText;
        /// <summary>请求体字节数（-1 = 未知）。</summary>
        Int64 BodySize = -1;
    };

    /// <summary>HAR 响应。</summary>
    struct HarResponse
    {
        /// <summary>状态码。</summary>
        Int32 Status = 0;
        /// <summary>状态文本。</summary>
        String StatusText;
        /// <summary>HTTP 版本。</summary>
        String HttpVersion;
        /// <summary>响应头。</summary>
        Collections::List<HarNameValue> Headers;
        /// <summary>内容 MIME 类型。</summary>
        String ContentMimeType;
        /// <summary>内容文本。</summary>
        String ContentText;
        /// <summary>内容字节数（-1 = 未知）。</summary>
        Int64 ContentSize = -1;
        /// <summary>重定向目标。</summary>
        String RedirectUrl;
    };

    /// <summary>一条 HAR 记录。</summary>
    struct HarEntry
    {
        /// <summary>开始时间（ISO 8601 文本）。</summary>
        String StartedDateTime;
        /// <summary>总耗时（毫秒）。</summary>
        Float64 TimeMs = 0.0;
        /// <summary>发送耗时（毫秒）。</summary>
        Float64 SendMs = 0.0;
        /// <summary>等待耗时（毫秒）。</summary>
        Float64 WaitMs = 0.0;
        /// <summary>接收耗时（毫秒）。</summary>
        Float64 ReceiveMs = 0.0;
        /// <summary>请求。</summary>
        HarRequest Request;
        /// <summary>响应。</summary>
        HarResponse Response;
    };

    /// <summary>HAR 日志主体。</summary>
    struct HarLog
    {
        /// <summary>HAR 版本（默认 "1.2"）。</summary>
        String Version = String("1.2");
        /// <summary>创建者名称。</summary>
        String CreatorName;
        /// <summary>创建者版本。</summary>
        String CreatorVersion;
        /// <summary>记录列表。</summary>
        Collections::List<HarEntry> Entries;
    };

    /// <summary>HAR 文档。</summary>
    class HarFile
    {
    public:
        /// <summary>日志主体。</summary>
        HarLog Log;

        /// <summary>解析 HAR JSON 文本。</summary>
        /// <param name="json">输入 JSON。</param>
        /// <param name="out">解析结果；失败时保持不变。</param>
        /// <param name="error">可选错误信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView json, HarFile& out, String* error = nullptr)
        {
            Serialization::JsonValue root;
            const String text(json.Data(), json.Length());
            if (!Serialization::JsonValue::TryParse(text, root, error)) { return false; }
            if (!root.IsObject())
            {
                SetError(error, "HAR root must be an object");
                return false;
            }
            const Serialization::JsonValue* log = root.Find("log");
            if (log == nullptr || !log->IsObject())
            {
                SetError(error, "missing log object");
                return false;
            }
            HarFile result;
            ReadString(*log, "version", result.Log.Version);
            const Serialization::JsonValue* creator = log->Find("creator");
            if (creator != nullptr && creator->IsObject())
            {
                ReadString(*creator, "name", result.Log.CreatorName);
                ReadString(*creator, "version", result.Log.CreatorVersion);
            }
            const Serialization::JsonValue* entries = log->Find("entries");
            if (entries == nullptr || !entries->IsArray())
            {
                SetError(error, "missing entries array");
                return false;
            }
            const auto& items = entries->Items();
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                HarEntry entry;
                if (!ParseEntry(items[index], entry, error)) { return false; }
                result.Log.Entries.PushBack(std::move(entry));
            }
            out = std::move(result);
            return true;
        }

        /// <summary>生成 HAR JSON 文本。</summary>
        /// <param name="pretty">是否多行缩进输出。</param>
        /// <returns>JSON 文本。</returns>
        [[nodiscard]] String ToJson(bool pretty = true) const
        {
            Serialization::JsonValue root = Serialization::JsonValue::MakeObject();
            Serialization::JsonValue log = Serialization::JsonValue::MakeObject();
            log.Set(String("version"), Serialization::JsonValue(Log.Version));
            Serialization::JsonValue creator = Serialization::JsonValue::MakeObject();
            creator.Set(String("name"), Serialization::JsonValue(Log.CreatorName));
            creator.Set(String("version"), Serialization::JsonValue(Log.CreatorVersion));
            log.Set(String("creator"), std::move(creator));
            Serialization::JsonValue entries = Serialization::JsonValue::MakeArray();
            for (SizeType index = 0; index < Log.Entries.Count(); ++index)
            {
                entries.Add(BuildEntry(Log.Entries[index]));
            }
            log.Set(String("entries"), std::move(entries));
            root.Set(String("log"), std::move(log));
            return root.ToText(pretty, 2);
        }

    private:
        /// <summary>设置错误文本（无输出指针时忽略）。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">消息。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>读取对象中的字符串字段（类型不符时保持原值）。</summary>
        /// <param name="object">对象。</param>
        /// <param name="key">键。</param>
        /// <param name="out">输出。</param>
        static void ReadString(const Serialization::JsonValue& object, const char* key,
                               String& out)
        {
            const Serialization::JsonValue* value = object.Find(key);
            if (value != nullptr && value->Type() == Serialization::JsonType::String)
            {
                out = value->AsString();
            }
        }

        /// <summary>读取对象中的浮点字段。</summary>
        /// <param name="object">对象。</param>
        /// <param name="key">键。</param>
        /// <param name="out">输出。</param>
        static void ReadNumber(const Serialization::JsonValue& object, const char* key,
                               Float64& out)
        {
            const Serialization::JsonValue* value = object.Find(key);
            if (value != nullptr && value->Type() == Serialization::JsonType::Number)
            {
                out = value->AsNumber();
            }
        }

        /// <summary>读取对象中的整数字段。</summary>
        /// <param name="object">对象。</param>
        /// <param name="key">键。</param>
        /// <param name="out">输出。</param>
        /// <returns>读到返回 true。</returns>
        static bool ReadInteger(const Serialization::JsonValue& object, const char* key,
                                Int64& out)
        {
            const Serialization::JsonValue* value = object.Find(key);
            if (value == nullptr) { return false; }
            if (value->Type() != Serialization::JsonType::Number) { return false; }
            out = value->AsInteger();
            return true;
        }

        /// <summary>解析名值对数组。</summary>
        /// <param name="array">数组值。</param>
        /// <param name="out">输出列表。</param>
        /// <returns>合法返回 true。</returns>
        static bool ParseNameValues(const Serialization::JsonValue& array,
                                    Collections::List<HarNameValue>& out)
        {
            if (!array.IsArray()) { return false; }
            const auto& items = array.Items();
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                const Serialization::JsonValue& item = items[index];
                if (!item.IsObject()) { return false; }
                const Serialization::JsonValue* name = item.Find("name");
                if (name == nullptr || name->Type() != Serialization::JsonType::String)
                {
                    return false;
                }
                HarNameValue value;
                value.Name = name->AsString();
                ReadString(item, "value", value.Value);
                out.PushBack(std::move(value));
            }
            return true;
        }

        /// <summary>解析单个条目。</summary>
        /// <param name="value">条目值。</param>
        /// <param name="entry">输出。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>合法返回 true。</returns>
        static bool ParseEntry(const Serialization::JsonValue& value, HarEntry& entry,
                               String* error)
        {
            if (!value.IsObject())
            {
                SetError(error, "entry must be an object");
                return false;
            }
            ReadString(value, "startedDateTime", entry.StartedDateTime);
            ReadNumber(value, "time", entry.TimeMs);
            const Serialization::JsonValue* timings = value.Find("timings");
            if (timings != nullptr && timings->IsObject())
            {
                ReadNumber(*timings, "send", entry.SendMs);
                ReadNumber(*timings, "wait", entry.WaitMs);
                ReadNumber(*timings, "receive", entry.ReceiveMs);
            }
            const Serialization::JsonValue* request = value.Find("request");
            if (request == nullptr || !request->IsObject())
            {
                SetError(error, "entry.request must be an object");
                return false;
            }
            if (!ParseRequest(*request, entry.Request, error)) { return false; }
            const Serialization::JsonValue* response = value.Find("response");
            if (response == nullptr || !response->IsObject())
            {
                SetError(error, "entry.response must be an object");
                return false;
            }
            return ParseResponse(*response, entry.Response, error);
        }

        /// <summary>解析请求对象。</summary>
        /// <param name="value">对象。</param>
        /// <param name="request">输出。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>合法返回 true。</returns>
        static bool ParseRequest(const Serialization::JsonValue& value, HarRequest& request,
                                 String* error)
        {
            ReadString(value, "method", request.Method);
            ReadString(value, "url", request.Url);
            ReadString(value, "httpVersion", request.HttpVersion);
            const Serialization::JsonValue* headers = value.Find("headers");
            if (headers != nullptr && !ParseNameValues(*headers, request.Headers))
            {
                SetError(error, "request.headers must be an array of name/value objects");
                return false;
            }
            const Serialization::JsonValue* query = value.Find("queryString");
            if (query != nullptr && !ParseNameValues(*query, request.QueryString))
            {
                SetError(error, "request.queryString must be an array of name/value objects");
                return false;
            }
            const Serialization::JsonValue* postData = value.Find("postData");
            if (postData != nullptr && postData->IsObject())
            {
                ReadString(*postData, "mimeType", request.PostDataMimeType);
                ReadString(*postData, "text", request.PostDataText);
            }
            (void)ReadInteger(value, "bodySize", request.BodySize);
            return true;
        }

        /// <summary>解析响应对象。</summary>
        /// <param name="value">对象。</param>
        /// <param name="response">输出。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>合法返回 true。</returns>
        static bool ParseResponse(const Serialization::JsonValue& value,
                                  HarResponse& response, String* error)
        {
            const Serialization::JsonValue* status = value.Find("status");
            if (status != nullptr && status->Type() != Serialization::JsonType::Number)
            {
                SetError(error, "response.status must be a number");
                return false;
            }
            if (status != nullptr) { response.Status = static_cast<Int32>(status->AsInteger()); }
            ReadString(value, "statusText", response.StatusText);
            ReadString(value, "httpVersion", response.HttpVersion);
            const Serialization::JsonValue* headers = value.Find("headers");
            if (headers != nullptr && !ParseNameValues(*headers, response.Headers))
            {
                SetError(error, "response.headers must be an array of name/value objects");
                return false;
            }
            const Serialization::JsonValue* content = value.Find("content");
            if (content != nullptr && content->IsObject())
            {
                ReadString(*content, "mimeType", response.ContentMimeType);
                ReadString(*content, "text", response.ContentText);
                (void)ReadInteger(*content, "size", response.ContentSize);
            }
            ReadString(value, "redirectURL", response.RedirectUrl);
            return true;
        }

        /// <summary>构造名值对数组。</summary>
        /// <param name="items">列表。</param>
        /// <returns>JSON 数组。</returns>
        static Serialization::JsonValue BuildNameValues(
            const Collections::List<HarNameValue>& items)
        {
            Serialization::JsonValue array = Serialization::JsonValue::MakeArray();
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                Serialization::JsonValue item = Serialization::JsonValue::MakeObject();
                item.Set(String("name"), Serialization::JsonValue(items[index].Name));
                item.Set(String("value"), Serialization::JsonValue(items[index].Value));
                array.Add(std::move(item));
            }
            return array;
        }

        /// <summary>构造单个条目。</summary>
        /// <param name="entry">条目。</param>
        /// <returns>JSON 对象。</returns>
        static Serialization::JsonValue BuildEntry(const HarEntry& entry)
        {
            Serialization::JsonValue value = Serialization::JsonValue::MakeObject();
            value.Set(String("startedDateTime"),
                      Serialization::JsonValue(entry.StartedDateTime));
            value.Set(String("time"), Serialization::JsonValue(entry.TimeMs));
            Serialization::JsonValue timings = Serialization::JsonValue::MakeObject();
            timings.Set(String("send"), Serialization::JsonValue(entry.SendMs));
            timings.Set(String("wait"), Serialization::JsonValue(entry.WaitMs));
            timings.Set(String("receive"), Serialization::JsonValue(entry.ReceiveMs));
            value.Set(String("timings"), std::move(timings));

            Serialization::JsonValue request = Serialization::JsonValue::MakeObject();
            request.Set(String("method"), Serialization::JsonValue(entry.Request.Method));
            request.Set(String("url"), Serialization::JsonValue(entry.Request.Url));
            request.Set(String("httpVersion"),
                        Serialization::JsonValue(entry.Request.HttpVersion));
            request.Set(String("headers"), BuildNameValues(entry.Request.Headers));
            request.Set(String("queryString"), BuildNameValues(entry.Request.QueryString));
            if (!entry.Request.PostDataMimeType.IsEmpty() ||
                !entry.Request.PostDataText.IsEmpty())
            {
                Serialization::JsonValue postData = Serialization::JsonValue::MakeObject();
                postData.Set(String("mimeType"),
                             Serialization::JsonValue(entry.Request.PostDataMimeType));
                postData.Set(String("text"),
                             Serialization::JsonValue(entry.Request.PostDataText));
                request.Set(String("postData"), std::move(postData));
            }
            if (entry.Request.BodySize >= 0)
            {
                request.Set(String("bodySize"),
                            Serialization::JsonValue(entry.Request.BodySize));
            }
            value.Set(String("request"), std::move(request));

            Serialization::JsonValue response = Serialization::JsonValue::MakeObject();
            response.Set(String("status"), Serialization::JsonValue(
                                               static_cast<Int64>(entry.Response.Status)));
            response.Set(String("statusText"),
                         Serialization::JsonValue(entry.Response.StatusText));
            response.Set(String("httpVersion"),
                         Serialization::JsonValue(entry.Response.HttpVersion));
            response.Set(String("headers"), BuildNameValues(entry.Response.Headers));
            Serialization::JsonValue content = Serialization::JsonValue::MakeObject();
            content.Set(String("mimeType"),
                        Serialization::JsonValue(entry.Response.ContentMimeType));
            content.Set(String("text"), Serialization::JsonValue(entry.Response.ContentText));
            if (entry.Response.ContentSize >= 0)
            {
                content.Set(String("size"),
                            Serialization::JsonValue(entry.Response.ContentSize));
            }
            response.Set(String("content"), std::move(content));
            if (!entry.Response.RedirectUrl.IsEmpty())
            {
                response.Set(String("redirectURL"),
                             Serialization::JsonValue(entry.Response.RedirectUrl));
            }
            value.Set(String("response"), std::move(response));
            return value;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_HARFILE_H
