// ASL/Formats/HarArchive.h
// HTTP Archive（HAR 1.2）
#ifndef ASL_FORMATS_HARARCHIVE_H
#define ASL_FORMATS_HARARCHIVE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Serialization/JsonDocument.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>HAR 中的一次请求。</summary>
    struct HarRequestEntry
    {
        /// <summary>HTTP 方法。</summary>
        String Method;
        /// <summary>请求 URL。</summary>
        String Url;
        /// <summary>响应状态码。</summary>
        Int32 Status = 0;
        /// <summary>耗时（毫秒）。</summary>
        Int64 TimeMilliseconds = 0;
    };

    /// <summary>HAR 摘要。</summary>
    struct HarArchive
    {
        /// <summary>HAR 版本（log.version）。</summary>
        String Version;
        /// <summary>创建者名称。</summary>
        String Creator;
        /// <summary>请求列表。</summary>
        Collections::List<HarRequestEntry> Entries;
    };

    /// <summary>HAR 解析器。</summary>
    /// <remarks>
    /// 只需沿 log → entries[] → request/response 取三层字段，
    /// 因此直接用 JSON DOM 读取而不再另建模型；缺失字段一律留默认值，
    /// 单个条目字段不全也不会影响其余条目。
    /// </remarks>
    class HarArchiveParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HarArchiveParser() = delete;
        /// <summary>解析 HAR 文本。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="archive">输出摘要。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, HarArchive& archive, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Serialization::JsonDocument parsed;
            if (!Serialization::JsonDocument::TryParse(String(text), parsed, {}, error))
            {
                return false;
            }
            Serialization::JsonElement log;
            if (!parsed.RootElement().TryGetProperty("log", log) || !log.IsObject())
            {
                if (error != nullptr) { *error = String("缺少 log 对象"); }
                return false;
            }
            HarArchive result;
            Serialization::JsonElement element;
            if (log.TryGetProperty("version", element)) { result.Version = element.GetString(); }
            Serialization::JsonElement creator;
            if (log.TryGetProperty("creator", creator) && creator.IsObject() &&
                creator.TryGetProperty("name", element))
            {
                result.Creator = element.GetString();
            }
            if (log.TryGetProperty("entries", element) && element.IsArray())
            {
                const Collections::List<Serialization::JsonElement> entries =
                    element.EnumerateArray();
                for (SizeType index = 0; index < entries.Count(); ++index)
                {
                    HarRequestEntry entry;
                    Serialization::JsonElement request;
                    if (entries[index].TryGetProperty("request", request))
                    {
                        if (request.TryGetProperty("method", element))
                        {
                            entry.Method = element.GetString();
                        }
                        if (request.TryGetProperty("url", element)) { entry.Url = element.GetString(); }
                    }
                    Serialization::JsonElement response;
                    if (entries[index].TryGetProperty("response", response) &&
                        response.TryGetProperty("status", element))
                    {
                        entry.Status = static_cast<Int32>(element.GetInt64());
                    }
                    if (entries[index].TryGetProperty("time", element))
                    {
                        entry.TimeMilliseconds = element.GetInt64();
                    }
                    result.Entries.PushBack(std::move(entry));
                }
            }
            archive = std::move(result);
            return true;
        }
        /// <summary>统计指定方法出现的次数。</summary>
        /// <param name="archive">摘要。</param>
        /// <param name="method">HTTP 方法。</param>
        /// <returns>次数。</returns>
        [[nodiscard]] static SizeType CountMethod(const HarArchive& archive, StringView method)
        {
            SizeType total = 0;
            for (SizeType index = 0; index < archive.Entries.Count(); ++index)
            {
                total += archive.Entries[index].Method == String(method) ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_FORMATS_HARARCHIVE_H
