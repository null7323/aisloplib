#pragma once

// ============================================================================
//  ASL/Serialization/JsonSchema.h
//  JSON Schema 校验（Draft 2020-12 常用子集）
//
//  能力边界
//  --------------------------------------------------------------------------
//    类型与常量：type（含类型数组）、enum、const、boolean schema（true/false）
//    数值：minimum / maximum / exclusiveMinimum / exclusiveMaximum / multipleOf
//    字符串：minLength / maxLength / pattern（UTF-8 码点计数，正则走 ASL::Text::Regex）
//    数组：items（schema 或 tuple 形式）/ prefixItems / minItems / maxItems /
//          uniqueItems / contains
//    对象：properties / required / additionalProperties / patternProperties /
//          propertyNames / minProperties / maxProperties / dependencies /
//          dependentRequired
//    组合：allOf / anyOf / oneOf / not / if-then-else / $ref（仅文档内 JSON Pointer）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. **不做"编译成指令"**：校验时直接遍历 schema 的 JSON 树。schema 通常只有
//     几 KB，遍历成本远低于词法分析带来的复杂度，而且 $ref 天然支持前向引用；
//  2. $ref 只支持文档内 `#/...`。远程引用需要网络与缓存策略，不属于内核职责
//     （遇到非 `#` 开头的 $ref 会直接报错，而不是静默通过）；
//  3. 校验**收集全部错误**而不是首个失败即返回，方便一次性把配置问题报全；
//     但设上限（默认 64 条），避免 oneOf 之类的组合爆炸把内存吃光；
//  4. 字符串长度按 Unicode 码点计数（JSON Schema 规定如此），不是字节数 ——
//     中文在 UTF-8 里占 3 字节，按字节算会把 "你好" 判成长度 6；
//  5. `format` 只作注解、不参与校验（规范允许实现选择不校验），避免把
//     "看起来像邮箱" 当成安全边界。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "../Text/RegularExpressions.h"
#include "JsonDocument.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Serialization
{
    /// <summary>一条校验错误。</summary>
    struct SchemaError final
    {
        /// <summary>实例中的位置（JSON Pointer，如 <c>/items/0/name</c>）。</summary>
        String InstancePath;
        /// <summary>触发错误的关键字（如 <c>type</c>、<c>required</c>）。</summary>
        String Keyword;
        /// <summary>人类可读的说明。</summary>
        String Message;
    };

    /// <summary>校验结果。</summary>
    struct SchemaValidationResult final
    {
        /// <summary>错误列表；为空表示校验通过。</summary>
        Collections::List<SchemaError> Errors;

        /// <summary>是否通过。</summary>
        /// <returns>没有错误时 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return Errors.IsEmpty(); }

        /// <summary>错误条数。</summary>
        /// <returns>Errors 的长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return Errors.Count(); }
    };

    /// <summary>JSON Schema 校验器。</summary>
    class JsonSchema final
    {
    public:
        /// <summary>校验时的错误上限，超过后不再继续收集。</summary>
        static constexpr SizeType MaxErrors = 64;
        /// <summary>$ref 嵌套深度上限（防御自引用死循环）。</summary>
        static constexpr Int32 MaxRefDepth = 64;

    private:
        /// <summary>schema 文档。</summary>
        JsonDocument document;
        /// <summary>是否已成功编译。</summary>
        bool ready = false;

        /// <summary>把 JSON Pointer 的一段做转义（<c>~</c> → <c>~0</c>、<c>/</c> → <c>~1</c>）。</summary>
        /// <param name="token">原始键名或下标。</param>
        /// <returns>转义结果。</returns>
        [[nodiscard]] static String EscapePointerToken(const String& token)
        {
            String result;
            const SizeType tokenLength = token.Length();
            for (SizeType index = 0; index < tokenLength; ++index)
            {
                const char character = token[index];
                if (character == '~')
                {
                    result += String("~0");
                }
                else if (character == '/')
                {
                    result += String("~1");
                }
                else
                {
                    result.PushBack(character);
                }
            }
            return result;
        }

        /// <summary>把一段拼到 JSON Pointer 后面。</summary>
        /// <param name="base">已有路径。</param>
        /// <param name="token">新的一段（未转义）。</param>
        /// <returns>拼接后的路径。</returns>
        [[nodiscard]] static String JoinPointer(const String& base, const String& token)
        {
            String result = base;
            result.PushBack('/');
            result += EscapePointerToken(token);
            return result;
        }

        /// <summary>统计 UTF-8 码点个数（JSON Schema 的长度单位）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>码点个数；非法字节按单字节计数。</returns>
        [[nodiscard]] static SizeType CodePointCount(const String& text) noexcept
        {
            SizeType count = 0;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const unsigned char lead = static_cast<unsigned char>(text[index]);
                SizeType width = 1;
                if ((lead & 0x80u) == 0)
                {
                    width = 1;
                }
                else if ((lead & 0xE0u) == 0xC0u)
                {
                    width = 2;
                }
                else if ((lead & 0xF0u) == 0xE0u)
                {
                    width = 3;
                }
                else if ((lead & 0xF8u) == 0xF0u)
                {
                    width = 4;
                }
                // 截断的多字节序列只消耗剩下的字节，避免越界
                if (index + width > text.Length())
                {
                    width = text.Length() - index;
                }
                index += width;
                ++count;
            }
            return count;
        }

        /// <summary>数值是否为整数（1.0 也算整数，与规范一致）。</summary>
        /// <param name="element">JSON 值。</param>
        /// <returns>是数字且小数部分为 0 时 true。</returns>
        [[nodiscard]] static bool IsIntegerValue(const JsonElement& element) noexcept
        {
            if (!element.IsNumber())
            {
                return false;
            }
            const double value = element.GetDouble();
            if (!std::isfinite(value))
            {
                return false;
            }
            return std::floor(value) == value;
        }

        /// <summary>两个 JSON 值是否语义相等（用于 enum / const / uniqueItems）。</summary>
        /// <param name="left">值 a。</param>
        /// <param name="right">值 b。</param>
        /// <returns>相等时 true。</returns>
        [[nodiscard]] static bool JsonEquals(const JsonElement& left, const JsonElement& right)
        {
            const JsonValueKind kind = left.ValueKind();
            if (kind != right.ValueKind())
            {
                return false;
            }
            switch (kind)
            {
                case JsonValueKind::Null:
                    return true;
                case JsonValueKind::True:
                case JsonValueKind::False:
                    return true;
                case JsonValueKind::Number:
                    return left.GetDouble() == right.GetDouble();
                case JsonValueKind::String:
                    return left.GetString() == right.GetString();
                default:
                    // 数组与对象按规范化文本比较：键序不同会被判为不等，
                    // 这是唯一不需要在核心里再实现一遍深度遍历的可行做法
                    return left.GetRawText() == right.GetRawText();
            }
        }

        /// <summary>取关键字的 schema（不存在或类型不符时返回 Undefined 元素）。</summary>
        /// <param name="schema">父 schema。</param>
        /// <param name="name">关键字名。</param>
        /// <param name="result">输出。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] static bool Lookup(const JsonElement& schema, const char* name,
                                         JsonElement& result)
        {
            return schema.TryGetProperty(String(name), result);
        }

        /// <summary>记录一条错误（超过上限后丢弃）。</summary>
        /// <param name="result">结果集。</param>
        /// <param name="path">实例路径。</param>
        /// <param name="keyword">关键字。</param>
        /// <param name="message">说明。</param>
        static void AddError(SchemaValidationResult& result, const String& path,
                             const char* keyword, String message)
        {
            if (result.Errors.Count() >= MaxErrors)
            {
                return;
            }
            SchemaError error;
            error.InstancePath = path;
            error.Keyword = String(keyword);
            error.Message = std::move(message);
            result.Errors.PushBack(std::move(error));
        }

        /// <summary>按名字校验类型。</summary>
        /// <param name="instance">实例值。</param>
        /// <param name="typeName">类型名。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] static bool MatchesTypeName(const JsonElement& instance,
                                                  const String& typeName)
        {
            const JsonValueKind kind = instance.ValueKind();
            if (typeName == String("null"))
            {
                return kind == JsonValueKind::Null;
            }
            if (typeName == String("boolean"))
            {
                return kind == JsonValueKind::True || kind == JsonValueKind::False;
            }
            if (typeName == String("object"))
            {
                return kind == JsonValueKind::Object;
            }
            if (typeName == String("array"))
            {
                return kind == JsonValueKind::Array;
            }
            if (typeName == String("number"))
            {
                return kind == JsonValueKind::Number;
            }
            if (typeName == String("integer"))
            {
                return IsIntegerValue(instance);
            }
            if (typeName == String("string"))
            {
                return kind == JsonValueKind::String;
            }
            return false;
        }

        /// <summary>实例的实际类型名（用于错误信息）。</summary>
        /// <param name="instance">实例值。</param>
        /// <returns>类型名。</returns>
        [[nodiscard]] static const char* TypeNameOf(const JsonElement& instance) noexcept
        {
            switch (instance.ValueKind())
            {
                case JsonValueKind::Null: return "null";
                case JsonValueKind::True:
                case JsonValueKind::False: return "boolean";
                case JsonValueKind::Number:
                    return IsIntegerValue(instance) ? "integer" : "number";
                case JsonValueKind::String: return "string";
                case JsonValueKind::Array: return "array";
                case JsonValueKind::Object: return "object";
                default: return "undefined";
            }
        }

        /// <summary>解析内部 $ref（只支持 <c>#/...</c>）。</summary>
        /// <param name="reference">引用文本。</param>
        /// <param name="target">输出。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] bool ResolveReference(const String& reference, JsonElement& target) const
        {
            if (reference.IsEmpty() || reference[0] != '#')
            {
                return false;   // 远程引用不支持
            }
            JsonElement current = document.RootElement();
            if (reference.Length() == 1)
            {
                target = current;
                return true;
            }
            if (reference[1] != '/')
            {
                return false;
            }
            SizeType position = 2;
            while (position <= reference.Length())
            {
                SizeType end = position;
                while (end < reference.Length() && reference[end] != '/')
                {
                    ++end;
                }
                const String raw = reference.SubString(position, end - position);
                // 反转义 ~1 -> /、~0 -> ~（顺序不能反）
                String token;
                for (SizeType index = 0; index < raw.Length(); ++index)
                {
                    const char character = raw[index];
                    if (character == '~' && index + 1 < raw.Length())
                    {
                        const char next = raw[index + 1];
                        if (next == '0')
                        {
                            token.PushBack('~');
                            ++index;
                            continue;
                        }
                        if (next == '1')
                        {
                            token.PushBack('/');
                            ++index;
                            continue;
                        }
                    }
                    token.PushBack(character);
                }
                if (current.IsObject())
                {
                    JsonElement next;
                    if (!current.TryGetProperty(token, next))
                    {
                        return false;
                    }
                    current = next;
                }
                else if (current.IsArray())
                {
                    // 数组下标
                    SizeType index = 0;
                    bool allDigits = !token.IsEmpty();
                    for (SizeType k = 0; k < token.Length(); ++k)
                    {
                        if (token[k] < '0' || token[k] > '9')
                        {
                            allDigits = false;
                            break;
                        }
                        index = index * 10 + static_cast<SizeType>(token[k] - '0');
                    }
                    if (!allDigits || index >= current.GetArrayLength())
                    {
                        return false;
                    }
                    current = current[index];
                }
                else
                {
                    return false;
                }
                if (end >= reference.Length())
                {
                    break;
                }
                position = end + 1;
            }
            target = current;
            return true;
        }

        /// <summary>校验一个实例节点。</summary>
        /// <param name="instance">实例值。</param>
        /// <param name="schema">对应 schema。</param>
        /// <param name="path">实例路径。</param>
        /// <param name="depth">$ref 深度。</param>
        /// <param name="result">结果集。</param>
        void ValidateNode(const JsonElement& instance, const JsonElement& schema,
                          const String& path, Int32 depth, SchemaValidationResult& result) const;

    public:
        /// <summary>构造空校验器（尚未编译）。</summary>
        JsonSchema() noexcept = default;

        /// <summary>解析 schema 文本。</summary>
        /// <param name="schemaText">schema 的 JSON 文本。</param>
        /// <param name="schema">输出。</param>
        /// <param name="errorMessage">可选输出：解析失败的原因。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool TryCompile(const String& schemaText, JsonSchema& schema,
                                             String* errorMessage = nullptr)
        {
            JsonDocument parsed;
            String parseError;
            if (!JsonDocument::TryParse(schemaText, parsed, JsonDocumentOptions(), &parseError))
            {
                if (errorMessage != nullptr)
                {
                    *errorMessage = parseError;
                }
                return false;
            }
            // schema 必须是对象或布尔值
            const JsonElement root = parsed.RootElement();
            const JsonValueKind kind = root.ValueKind();
            if (kind != JsonValueKind::Object && kind != JsonValueKind::True &&
                kind != JsonValueKind::False)
            {
                if (errorMessage != nullptr)
                {
                    *errorMessage = String("schema 根节点必须是对象或布尔值");
                }
                return false;
            }
            schema.document = std::move(parsed);
            schema.ready = true;
            if (errorMessage != nullptr)
            {
                *errorMessage = String();
            }
            return true;
        }

        /// <summary>是否已成功编译。</summary>
        /// <returns>编译过时 true。</returns>
        [[nodiscard]] bool IsReady() const noexcept { return ready; }

        /// <summary>校验一个 JSON 文本。</summary>
        /// <param name="instanceText">待校验的 JSON 文本。</param>
        /// <returns>校验结果；实例本身不是合法 JSON 时返回一条 json 错误。</returns>
        [[nodiscard]] SchemaValidationResult Validate(const String& instanceText) const
        {
            SchemaValidationResult result;
            if (!ready)
            {
                AddError(result, String(), "schema", String("schema 尚未编译"));
                return result;
            }
            JsonDocument instance;
            String parseError;
            if (!JsonDocument::TryParse(instanceText, instance, JsonDocumentOptions(),
                                        &parseError))
            {
                AddError(result, String(), "json", parseError);
                return result;
            }
            ValidateNode(instance.RootElement(), document.RootElement(), String(), 0, result);
            return result;
        }

        /// <summary>校验一个已解析的 JSON 元素。</summary>
        /// <param name="instance">实例值。</param>
        /// <returns>校验结果。</returns>
        [[nodiscard]] SchemaValidationResult ValidateElement(const JsonElement& instance) const
        {
            SchemaValidationResult result;
            if (!ready)
            {
                AddError(result, String(), "schema", String("schema 尚未编译"));
                return result;
            }
            ValidateNode(instance, document.RootElement(), String(), 0, result);
            return result;
        }
    };

    /// <summary>函数 <c>ValidateNode</c>：按参数完成对应操作。</summary>
    /// <param name="instance">输入参数 <c>instance</c>。</param>
    /// <param name="schema">输入参数 <c>schema</c>。</param>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <param name="depth">输入参数 <c>depth</c>。</param>
    /// <param name="result">输入参数 <c>result</c>。</param>
    /// <returns>操作结果。</returns>
    inline void JsonSchema::ValidateNode(const JsonElement& instance, const JsonElement& schema,
                                         const String& path, Int32 depth,
                                         SchemaValidationResult& result) const
    {
        if (result.Errors.Count() >= MaxErrors)
        {
            return;
        }
        if (depth > MaxRefDepth)
        {
            AddError(result, path, "$ref", String("$ref 嵌套过深（可能存在循环引用）"));
            return;
        }
        // 布尔 schema：true 恒通过，false 恒失败
        if (schema.ValueKind() == JsonValueKind::True)
        {
            return;
        }
        if (schema.ValueKind() == JsonValueKind::False)
        {
            AddError(result, path, "false", String("被 false schema 拒绝"));
            return;
        }
        if (!schema.IsObject())
        {
            // 非对象、非布尔的 schema 是无效 schema，按规范视为无约束
            return;
        }

        // ---- $ref（与同层的其它关键字可以共存，规范推荐忽略同层兄弟但这里都检查）----
        JsonElement keyword;
        if (Lookup(schema, "$ref", keyword) && keyword.IsString())
        {
            JsonElement target;
            if (!ResolveReference(keyword.GetString(), target))
            {
                AddError(result, path, "$ref",
                         String("无法解析引用：") + keyword.GetString());
            }
            else
            {
                ValidateNode(instance, target, path, depth + 1, result);
            }
        }

        // ---- type ----
        if (Lookup(schema, "type", keyword))
        {
            bool matched = false;
            if (keyword.IsString())
            {
                matched = MatchesTypeName(instance, keyword.GetString());
            }
            else if (keyword.IsArray())
            {
                const Collections::List<JsonElement> types = keyword.EnumerateArray();
                for (SizeType index = 0; index < types.Count(); ++index)
                {
                    if (types[index].IsString() &&
                        MatchesTypeName(instance, types[index].GetString()))
                    {
                        matched = true;
                        break;
                    }
                }
            }
            if (!matched)
            {
                AddError(result, path, "type",
                         String("期望类型与实际的 ") + String(TypeNameOf(instance)) +
                             String(" 不符"));
            }
        }

        // ---- enum / const ----
        if (Lookup(schema, "enum", keyword) && keyword.IsArray())
        {
            const Collections::List<JsonElement> options = keyword.EnumerateArray();
            bool found = false;
            for (SizeType index = 0; index < options.Count(); ++index)
            {
                if (JsonEquals(instance, options[index]))
                {
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                AddError(result, path, "enum", String("取值不在 enum 列举范围内"));
            }
        }
        if (Lookup(schema, "const", keyword))
        {
            if (!JsonEquals(instance, keyword))
            {
                AddError(result, path, "const", String("取值与 const 不一致"));
            }
        }

        // ---- 数值 ----
        if (instance.IsNumber())
        {
            const double value = instance.GetDouble();
            if (Lookup(schema, "minimum", keyword) && keyword.IsNumber() &&
                value < keyword.GetDouble())
            {
                AddError(result, path, "minimum", String("小于 minimum"));
            }
            if (Lookup(schema, "maximum", keyword) && keyword.IsNumber() &&
                value > keyword.GetDouble())
            {
                AddError(result, path, "maximum", String("大于 maximum"));
            }
            if (Lookup(schema, "exclusiveMinimum", keyword) && keyword.IsNumber() &&
                value <= keyword.GetDouble())
            {
                AddError(result, path, "exclusiveMinimum", String("未大于 exclusiveMinimum"));
            }
            if (Lookup(schema, "exclusiveMaximum", keyword) && keyword.IsNumber() &&
                value >= keyword.GetDouble())
            {
                AddError(result, path, "exclusiveMaximum", String("未小于 exclusiveMaximum"));
            }
            if (Lookup(schema, "multipleOf", keyword) && keyword.IsNumber())
            {
                const double divisor = keyword.GetDouble();
                if (divisor > 0.0)
                {
                    const double ratio = value / divisor;
                    const double nearest = std::round(ratio);
                    // 浮点除法会有误差，用相对容差判断"是否为整数倍"
                    if (std::fabs(ratio - nearest) > 1e-9 * std::max(1.0, std::fabs(ratio)))
                    {
                        AddError(result, path, "multipleOf", String("不是 multipleOf 的整数倍"));
                    }
                }
            }
        }

        // ---- 字符串 ----
        if (instance.IsString())
        {
            const String text = instance.GetString();
            const SizeType length = CodePointCount(text);
            if (Lookup(schema, "minLength", keyword) && keyword.IsNumber() &&
                length < static_cast<SizeType>(keyword.GetInt64()))
            {
                AddError(result, path, "minLength", String("长度小于 minLength"));
            }
            if (Lookup(schema, "maxLength", keyword) && keyword.IsNumber() &&
                length > static_cast<SizeType>(keyword.GetInt64()))
            {
                AddError(result, path, "maxLength", String("长度大于 maxLength"));
            }
            if (Lookup(schema, "pattern", keyword) && keyword.IsString())
            {
                if (!Text::Regex::IsMatch(text, keyword.GetString()))
                {
                    AddError(result, path, "pattern",
                             String("不匹配 pattern：") + keyword.GetString());
                }
            }
        }

        // ---- 数组 ----
        if (instance.IsArray())
        {
            const Collections::List<JsonElement> items = instance.EnumerateArray();
            if (Lookup(schema, "minItems", keyword) && keyword.IsNumber() &&
                items.Count() < static_cast<SizeType>(keyword.GetInt64()))
            {
                AddError(result, path, "minItems", String("元素少于 minItems"));
            }
            if (Lookup(schema, "maxItems", keyword) && keyword.IsNumber() &&
                items.Count() > static_cast<SizeType>(keyword.GetInt64()))
            {
                AddError(result, path, "maxItems", String("元素多于 maxItems"));
            }
            if (Lookup(schema, "uniqueItems", keyword) && keyword.ValueKind() == JsonValueKind::True)
            {
                bool duplicated = false;
                for (SizeType first = 0; first < items.Count() && !duplicated; ++first)
                {
                    for (SizeType second = first + 1; second < items.Count(); ++second)
                    {
                        if (JsonEquals(items[first], items[second]))
                        {
                            duplicated = true;
                            break;
                        }
                    }
                }
                if (duplicated)
                {
                    AddError(result, path, "uniqueItems", String("数组元素重复"));
                }
            }

            // prefixItems（2020-12）与 items 的 tuple 形式（draft-07）
            JsonElement prefix;
            bool hasPrefix = Lookup(schema, "prefixItems", prefix) && prefix.IsArray();
            JsonElement itemsSchema;
            const bool hasItems = Lookup(schema, "items", itemsSchema);
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                const String childPath = JoinPointer(path, String(std::to_string(index).c_str()));
                if (hasPrefix && index < prefix.GetArrayLength())
                {
                    ValidateNode(items[index], prefix[index], childPath, depth, result);
                    continue;
                }
                if (hasItems)
                {
                    if (itemsSchema.IsArray())
                    {
                        // draft-07 tuple：超出长度部分不受约束
                        if (index < itemsSchema.GetArrayLength())
                        {
                            ValidateNode(items[index], itemsSchema[index], childPath, depth,
                                         result);
                        }
                    }
                    else
                    {
                        ValidateNode(items[index], itemsSchema, childPath, depth, result);
                    }
                }
            }

            // contains：至少一个元素通过
            if (Lookup(schema, "contains", keyword))
            {
                bool any = false;
                for (SizeType index = 0; index < items.Count() && !any; ++index)
                {
                    SchemaValidationResult probe;
                    ValidateNode(items[index], keyword,
                                 JoinPointer(path, String(std::to_string(index).c_str())), depth,
                                 probe);
                    any = probe.IsValid();
                }
                if (!any)
                {
                    AddError(result, path, "contains", String("没有任何元素满足 contains"));
                }
            }
        }

        // ---- 对象 ----
        if (instance.IsObject())
        {
            const Collections::List<JsonProperty> members = instance.EnumerateObject();
            if (Lookup(schema, "minProperties", keyword) && keyword.IsNumber() &&
                members.Count() < static_cast<SizeType>(keyword.GetInt64()))
            {
                AddError(result, path, "minProperties", String("属性少于 minProperties"));
            }
            if (Lookup(schema, "maxProperties", keyword) && keyword.IsNumber() &&
                members.Count() > static_cast<SizeType>(keyword.GetInt64()))
            {
                AddError(result, path, "maxProperties", String("属性多于 maxProperties"));
            }

            // required
            JsonElement required;
            if (Lookup(schema, "required", required) && required.IsArray())
            {
                const Collections::List<JsonElement> names = required.EnumerateArray();
                for (SizeType index = 0; index < names.Count(); ++index)
                {
                    if (!names[index].IsString())
                    {
                        continue;
                    }
                    const String name = names[index].GetString();
                    bool present = false;
                    for (SizeType member = 0; member < members.Count(); ++member)
                    {
                        if (members[member].Name == name)
                        {
                            present = true;
                            break;
                        }
                    }
                    if (!present)
                    {
                        AddError(result, path, "required", String("缺少必需属性：") + name);
                    }
                }
            }

            JsonElement properties;
            JsonElement patternProperties;
            JsonElement additional;
            const bool hasProperties = Lookup(schema, "properties", properties) &&
                                       properties.IsObject();
            const bool hasPatterns = Lookup(schema, "patternProperties", patternProperties) &&
                                     patternProperties.IsObject();
            const bool hasAdditional = Lookup(schema, "additionalProperties", additional);
            const Collections::List<JsonProperty> patterns =
                hasPatterns ? patternProperties.EnumerateObject()
                            : Collections::List<JsonProperty>();

            for (SizeType member = 0; member < members.Count(); ++member)
            {
                const String& name = members[member].Name;
                const JsonElement value = members[member].Value;
                const String childPath = JoinPointer(path, name);
                bool matched = false;
                if (hasProperties)
                {
                    JsonElement propertySchema;
                    if (properties.TryGetProperty(name, propertySchema))
                    {
                        matched = true;
                        ValidateNode(value, propertySchema, childPath, depth, result);
                    }
                }
                for (SizeType index = 0; index < patterns.Count(); ++index)
                {
                    if (Text::Regex::IsMatch(name, patterns[index].Name))
                    {
                        matched = true;
                        ValidateNode(value, patterns[index].Value, childPath, depth, result);
                    }
                }
                if (!matched && hasAdditional)
                {
                    if (additional.ValueKind() == JsonValueKind::False)
                    {
                        AddError(result, childPath, "additionalProperties",
                                 String("不允许出现额外属性：") + name);
                    }
                    else if (additional.ValueKind() == JsonValueKind::True)
                    {
                        // 允许任意值
                    }
                    else
                    {
                        ValidateNode(value, additional, childPath, depth, result);
                    }
                }

                // propertyNames：属性名本身作为字符串实例校验
                JsonElement names;
                if (Lookup(schema, "propertyNames", names))
                {
                    // 属性名不是 JsonElement，这里只支持 pattern / minLength / maxLength
                    JsonElement constraint;
                    if (Lookup(names, "pattern", constraint) && constraint.IsString())
                    {
                        if (!Text::Regex::IsMatch(name, constraint.GetString()))
                        {
                            AddError(result, childPath, "propertyNames",
                                     String("属性名不匹配 pattern：") + name);
                        }
                    }
                    if (Lookup(names, "minLength", constraint) && constraint.IsNumber() &&
                        CodePointCount(name) < static_cast<SizeType>(constraint.GetInt64()))
                    {
                        AddError(result, childPath, "propertyNames",
                                 String("属性名过短：") + name);
                    }
                    if (Lookup(names, "maxLength", constraint) && constraint.IsNumber() &&
                        CodePointCount(name) > static_cast<SizeType>(constraint.GetInt64()))
                    {
                        AddError(result, childPath, "propertyNames",
                                 String("属性名过长：") + name);
                    }
                }
            }

            // 属性依赖：dependencies（draft-07）与 dependentRequired（2020-12）
            static const char* const dependencyKeys[2] = {"dependencies", "dependentRequired"};
            for (Int32 keyIndex = 0; keyIndex < 2; ++keyIndex)
            {
                JsonElement dependencies;
                if (!Lookup(schema, dependencyKeys[keyIndex], dependencies) ||
                    !dependencies.IsObject())
                {
                    continue;
                }
                const Collections::List<JsonProperty> entries = dependencies.EnumerateObject();
                for (SizeType entry = 0; entry < entries.Count(); ++entry)
                {
                    const String& trigger = entries[entry].Name;
                    bool present = false;
                    for (SizeType member = 0; member < members.Count(); ++member)
                    {
                        if (members[member].Name == trigger)
                        {
                            present = true;
                            break;
                        }
                    }
                    if (!present)
                    {
                        continue;
                    }
                    if (entries[entry].Value.IsArray())
                    {
                        const Collections::List<JsonElement> needed =
                            entries[entry].Value.EnumerateArray();
                        for (SizeType index = 0; index < needed.Count(); ++index)
                        {
                            if (!needed[index].IsString())
                            {
                                continue;
                            }
                            const String requiredName = needed[index].GetString();
                            bool found = false;
                            for (SizeType member = 0; member < members.Count(); ++member)
                            {
                                if (members[member].Name == requiredName)
                                {
                                    found = true;
                                    break;
                                }
                            }
                            if (!found)
                            {
                                AddError(result, path, "dependencies",
                                         String("存在 ") + trigger + String(" 时必须同时提供 ") +
                                             requiredName);
                            }
                        }
                    }
                    else
                    {
                        ValidateNode(instance, entries[entry].Value, path, depth, result);
                    }
                }
            }
        }

        // ---- 组合 ----
        JsonElement branch;
        if (Lookup(schema, "allOf", branch) && branch.IsArray())
        {
            const Collections::List<JsonElement> branches = branch.EnumerateArray();
            for (SizeType index = 0; index < branches.Count(); ++index)
            {
                ValidateNode(instance, branches[index], path, depth, result);
            }
        }
        if (Lookup(schema, "anyOf", branch) && branch.IsArray())
        {
            const Collections::List<JsonElement> branches = branch.EnumerateArray();
            bool any = false;
            for (SizeType index = 0; index < branches.Count() && !any; ++index)
            {
                SchemaValidationResult probe;
                ValidateNode(instance, branches[index], path, depth, probe);
                any = probe.IsValid();
            }
            if (!any)
            {
                AddError(result, path, "anyOf", String("不满足 anyOf 中任何一支"));
            }
        }
        if (Lookup(schema, "oneOf", branch) && branch.IsArray())
        {
            const Collections::List<JsonElement> branches = branch.EnumerateArray();
            SizeType matches = 0;
            for (SizeType index = 0; index < branches.Count(); ++index)
            {
                SchemaValidationResult probe;
                ValidateNode(instance, branches[index], path, depth, probe);
                if (probe.IsValid())
                {
                    ++matches;
                }
            }
            if (matches != 1)
            {
                AddError(result, path, "oneOf",
                         String("oneOf 命中了 ") + String(std::to_string(matches).c_str()) +
                             String(" 支，应恰好命中 1 支"));
            }
        }
        if (Lookup(schema, "not", branch))
        {
            SchemaValidationResult probe;
            ValidateNode(instance, branch, path, depth, probe);
            if (probe.IsValid())
            {
                AddError(result, path, "not", String("不应满足 not 指定的 schema"));
            }
        }
        JsonElement condition;
        if (Lookup(schema, "if", condition))
        {
            SchemaValidationResult probe;
            ValidateNode(instance, condition, path, depth, probe);
            const bool satisfied = probe.IsValid();
            JsonElement consequent;
            if (satisfied && Lookup(schema, "then", consequent))
            {
                ValidateNode(instance, consequent, path, depth, result);
            }
            else if (!satisfied && Lookup(schema, "else", consequent))
            {
                ValidateNode(instance, consequent, path, depth, result);
            }
        }
    }
}  // namespace ASL::Serialization
