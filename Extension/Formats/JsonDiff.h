#pragma once

// ============================================================================
//  Extension/JsonDiff.h
//  JSON 结构差异与 RFC 6902 Patch 生成
//
//  与现有模块的分工
//  --------------------------------------------------------------------------
//    JsonPointer.h 提供 RFC 6901 指针与 RFC 6902 Patch 的**应用**；
//    本头补上相反方向：比较两份 JSON，列出变化，并生成可被
//    JsonPatch::Apply 直接应用的 Patch 数组。手写 JSON diff 最容易错在：
//    对象键顺序不同就报差异、数组删除按升序输出导致后续索引偏移、
//    以及键名里的 / 与 ~ 没有按 RFC 6901 转义。
//
//  规则
//  --------------------------------------------------------------------------
//    * 对象按**键集合**比较，与键顺序无关；只在左 → Removed，只在右 → Added，
//      两侧都有 → 递归；
//    * 数组按索引比较；多出的元素删除时**从高索引到低索引**输出，
//      保证 Patch 依次应用时不会错位；
//    * 类型不同（对象 / 数组 / 标量之间）整体视为 Replaced；
//    * 路径使用 RFC 6901 转义（~ → ~0，/ → ~1），根文档路径为空串；
//    * 值文本取 JsonElement 的紧凑原文，因此字符串会带引号并正确转义。
//
//  命名空间按功能命名为 ASL::Serialization，不带 Extension 层。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/Collections/List.h"
#include "../../ASL/Serialization/JsonDocument.h"
#include "../../ASL/String.h"
#include "JsonPointer.h"

#include <string>
#include <utility>
#include <vector>

namespace ASL::Serialization
{
    /// <summary>一处 JSON 变化。</summary>
    enum class JsonChangeKind : UInt8
    {
        /// <summary>右侧新增。</summary>
        Added,
        /// <summary>右侧删除。</summary>
        Removed,
        /// <summary>值被替换（含类型变化）。</summary>
        Replaced
    };

    /// <summary>一条 JSON 差异。</summary>
    struct JsonChange
    {
        /// <summary>RFC 6901 指针（根为空串）。</summary>
        String Path;
        /// <summary>变化类型。</summary>
        JsonChangeKind Kind = JsonChangeKind::Replaced;
        /// <summary>左侧原文（Added 时为空）。</summary>
        String OldJson;
        /// <summary>右侧原文（Removed 时为空）。</summary>
        String NewJson;
    };

    /// <summary>JSON 结构差异。</summary>
    class JsonDiff final
    {
    private:
        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>JSON 字符串转义（含引号）。</summary>
        /// <param name="text">原文。</param>
        /// <returns>带引号的 JSON 字符串。</returns>
        [[nodiscard]] static std::string Quote(const std::string& text)
        {
            static const char* const hex = "0123456789abcdef";
            std::string result;
            result += '"';
            for (const char c : text)
            {
                const unsigned char u = static_cast<unsigned char>(c);
                switch (c)
                {
                    case '"': result += "\\\""; break;
                    case '\\': result += "\\\\"; break;
                    case '\b': result += "\\b"; break;
                    case '\f': result += "\\f"; break;
                    case '\n': result += "\\n"; break;
                    case '\r': result += "\\r"; break;
                    case '\t': result += "\\t"; break;
                    default:
                        if (u < 0x20)
                        {
                            result += "\\u00";
                            result += hex[(u >> 4) & 0x0F];
                            result += hex[u & 0x0F];
                        }
                        else { result += c; }
                        break;
                }
            }
            result += '"';
            return result;
        }

        /// <summary>递归比较两个元素。</summary>
        /// <param name="left">左侧元素。</param>
        /// <param name="right">右侧元素。</param>
        /// <param name="path">当前指针。</param>
        /// <param name="changes">输出。</param>
        static void DiffElement(const JsonElement& left, const JsonElement& right,
                                const std::string& path,
                                std::vector<JsonChange>& changes)
        {
            if (left.GetRawText() == right.GetRawText()) { return; }
            const JsonValueKind leftKind = left.ValueKind();
            const JsonValueKind rightKind = right.ValueKind();
            if (leftKind != rightKind)
            {
                JsonChange change;
                change.Path = MakeString(path);
                change.Kind = JsonChangeKind::Replaced;
                change.OldJson = left.GetRawText();
                change.NewJson = right.GetRawText();
                changes.push_back(change);
                return;
            }
            if (leftKind == JsonValueKind::Object)
            {
                const Collections::List<JsonProperty> leftProperties =
                    left.EnumerateObject();
                for (SizeType i = 0; i < leftProperties.Count(); ++i)
                {
                    const JsonProperty& property = leftProperties[i];
                    const std::string childPath = path + "/" + ToStd(
                        JsonPointer::Escape(property.Name));
                    JsonElement rightValue;
                    if (!right.TryGetProperty(property.Name, rightValue))
                    {
                        JsonChange change;
                        change.Path = MakeString(childPath);
                        change.Kind = JsonChangeKind::Removed;
                        change.OldJson = property.Value.GetRawText();
                        changes.push_back(change);
                    }
                    else
                    {
                        DiffElement(property.Value, rightValue, childPath, changes);
                    }
                }
                const Collections::List<JsonProperty> rightProperties =
                    right.EnumerateObject();
                for (SizeType i = 0; i < rightProperties.Count(); ++i)
                {
                    const JsonProperty& property = rightProperties[i];
                    JsonElement leftValue;
                    if (left.TryGetProperty(property.Name, leftValue)) { continue; }
                    JsonChange change;
                    change.Path = MakeString(path + "/" +
                                             ToStd(JsonPointer::Escape(property.Name)));
                    change.Kind = JsonChangeKind::Added;
                    change.NewJson = property.Value.GetRawText();
                    changes.push_back(change);
                }
                return;
            }
            if (leftKind == JsonValueKind::Array)
            {
                const SizeType leftCount = left.GetArrayLength();
                const SizeType rightCount = right.GetArrayLength();
                const SizeType common = leftCount < rightCount ? leftCount : rightCount;
                for (SizeType i = 0; i < common; ++i)
                {
                    DiffElement(left[i], right[i], path + "/" + std::to_string(i), changes);
                }
                // 删除必须从高索引到低索引，否则后续索引会错位
                for (SizeType i = leftCount; i > common; --i)
                {
                    JsonChange change;
                    change.Path = MakeString(path + "/" + std::to_string(i - 1));
                    change.Kind = JsonChangeKind::Removed;
                    change.OldJson = left[i - 1].GetRawText();
                    changes.push_back(change);
                }
                for (SizeType i = common; i < rightCount; ++i)
                {
                    JsonChange change;
                    change.Path = MakeString(path + "/" + std::to_string(i));
                    change.Kind = JsonChangeKind::Added;
                    change.NewJson = right[i].GetRawText();
                    changes.push_back(change);
                }
                return;
            }
            JsonChange change;
            change.Path = MakeString(path);
            change.Kind = JsonChangeKind::Replaced;
            change.OldJson = left.GetRawText();
            change.NewJson = right.GetRawText();
            changes.push_back(change);
        }

    public:
        /// <summary>比较两份 JSON（带错误输出）。</summary>
        /// <param name="leftJson">左侧 JSON 文本。</param>
        /// <param name="rightJson">右侧 JSON 文本。</param>
        /// <param name="changes">成功时写入差异。</param>
        /// <param name="error">失败时写入原因。</param>
        /// <returns>两侧都能解析时 true。</returns>
        [[nodiscard]] static bool TryCompare(const String& leftJson,
                                             const String& rightJson,
                                             Collections::List<JsonChange>& changes,
                                             String* error = nullptr)
        {
            JsonDocument left;
            JsonDocument right;
            if (!JsonDocument::TryParse(leftJson, left))
            {
                if (error != nullptr) { *error = String("左侧 JSON 无法解析"); }
                return false;
            }
            if (!JsonDocument::TryParse(rightJson, right))
            {
                if (error != nullptr) { *error = String("右侧 JSON 无法解析"); }
                return false;
            }
            std::vector<JsonChange> raw;
            DiffElement(left.RootElement(), right.RootElement(), std::string(), raw);
            Collections::List<JsonChange> result;
            for (const JsonChange& change : raw) { result.Add(change); }
            changes = result;
            return true;
        }

        /// <summary>比较两份 JSON；任一侧解析失败返回空列表。</summary>
        /// <param name="leftJson">左侧 JSON 文本。</param>
        /// <param name="rightJson">右侧 JSON 文本。</param>
        /// <returns>差异列表。</returns>
        [[nodiscard]] static Collections::List<JsonChange> Compare(
            const String& leftJson, const String& rightJson)
        {
            Collections::List<JsonChange> changes;
            (void)TryCompare(leftJson, rightJson, changes);
            return changes;
        }

        /// <summary>生成 RFC 6902 Patch 数组。</summary>
        /// <param name="leftJson">左侧 JSON 文本。</param>
        /// <param name="rightJson">右侧 JSON 文本。</param>
        /// <returns>Patch JSON；解析失败时返回空串。</returns>
        [[nodiscard]] static String ToJsonPatch(const String& leftJson,
                                                const String& rightJson)
        {
            Collections::List<JsonChange> changes;
            if (!TryCompare(leftJson, rightJson, changes)) { return String(); }
            std::string patch = "[";
            for (SizeType i = 0; i < changes.Count(); ++i)
            {
                if (i != 0) { patch += ','; }
                const char* operation = changes[i].Kind == JsonChangeKind::Added
                                            ? "add"
                                            : (changes[i].Kind == JsonChangeKind::Removed
                                                   ? "remove"
                                                   : "replace");
                patch += "{\"op\":\"";
                patch += operation;
                patch += "\",\"path\":";
                patch += Quote(ToStd(changes[i].Path));
                if (changes[i].Kind != JsonChangeKind::Removed)
                {
                    patch += ",\"value\":";
                    patch += ToStd(changes[i].NewJson);
                }
                patch += '}';
            }
            patch += ']';
            return MakeString(patch);
        }
    };
}  // namespace ASL::Serialization
