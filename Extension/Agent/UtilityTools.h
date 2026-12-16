#pragma once

// ============================================================================
//  Extension/Agent/UtilityTools.h
//  Agent 工具适配器：把 Extension 的文本/格式工具暴露给模型
//
//    * slugify        —— Extension/Text/Slug
//    * mask_secret    —— Extension/Text/SecretMask
//    * render_template—— Extension/Text/StringTemplate
//    * json_diff      —— Extension/Formats/JsonDiff（输出 RFC 6902 Patch）
// ============================================================================

#include "../../ASL/Agent/ToolHelpers.h"
#include "../../ASL/Agent/ToolRegistry.h"
#include "../Formats/JsonDiff.h"
#include "../Text/SecretMask.h"
#include "../Text/Slug.h"
#include "../Text/StringTemplate.h"

namespace ASL::Agent
{
    /// <summary>把 Extension 工具模块注册为 Agent 工具。</summary>
    class UtilityTools final
    {
    public:
        /// <summary>注册 "slugify"：生成 URL 别名。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>注册成功返回 true。</returns>
        [[nodiscard]] static bool RegisterSlugify(ToolRegistry& registry)
        {
            return registry.Register(
                String("slugify"),
                String("Generate a URL-safe slug from text."),
                ToolHelpers::Params({
                    ToolHelpers::Text(String("text"), String("Source text."))}),
                [](const Serialization::JsonValue& arguments)
                {
                    return Text::Slug::Generate(arguments.Get("text").AsString());
                });
        }

        /// <summary>注册 "mask_secret"：按类型脱敏敏感信息。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>注册成功返回 true。</returns>
        [[nodiscard]] static bool RegisterMaskSecret(ToolRegistry& registry)
        {
            Collections::List<String> kinds;
            kinds.PushBack(String("email"));
            kinds.PushBack(String("phone"));
            kinds.PushBack(String("token"));
            kinds.PushBack(String("id"));
            kinds.PushBack(String("bank"));
            kinds.PushBack(String("name"));
            return registry.Register(
                String("mask_secret"),
                String("Mask a sensitive value. kind is one of email/phone/token/id/bank/name."),
                ToolHelpers::Params({
                    ToolHelpers::Choice(String("kind"), String("Kind of secret."), kinds),
                    ToolHelpers::Text(String("value"), String("Value to mask."))}),
                [](const Serialization::JsonValue& arguments)
                {
                    const String kind = arguments.Get("kind").AsString();
                    const String value = arguments.Get("value").AsString();
                    if (kind == String("email")) { return Utility::SecretMask::Email(value); }
                    if (kind == String("phone")) { return Utility::SecretMask::Phone(value); }
                    if (kind == String("token")) { return Utility::SecretMask::Token(value); }
                    if (kind == String("id")) { return Utility::SecretMask::IdCard(value); }
                    if (kind == String("bank")) { return Utility::SecretMask::BankCard(value); }
                    if (kind == String("name")) { return Utility::SecretMask::Name(value); }
                    return String("unknown secret kind: ") + kind;
                });
        }

        /// <summary>注册 "render_template"：用 JSON 变量渲染模板。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>注册成功返回 true。</returns>
        [[nodiscard]] static bool RegisterRenderTemplate(ToolRegistry& registry)
        {
            return registry.Register(
                String("render_template"),
                String("Render a {{variable}} template with a JSON object of variables."),
                ToolHelpers::Params({
                    ToolHelpers::Text(String("template"), String("Template text.")),
                    ToolHelpers::Text(String("variables"), String("JSON object of variables."))}),
                [](const Serialization::JsonValue& arguments)
                {
                    Serialization::JsonValue variables = Serialization::JsonValue::MakeObject();
                    const String variablesText = arguments.Get("variables").AsString();
                    if (!variablesText.IsEmpty())
                    {
                        String error;
                        if (!Serialization::JsonValue::TryParse(variablesText, variables, &error))
                        {
                            return String("invalid variables JSON: ") + error;
                        }
                        if (!variables.IsObject())
                        {
                            return String("variables must be a JSON object");
                        }
                    }
                    Text::StringTemplate renderer(arguments.Get("template").AsString());
                    const auto& members = variables.Members();
                    for (SizeType index = 0; index < members.Count(); ++index)
                    {
                        const Serialization::JsonValue& value = members[index].Second;
                        renderer.Set(members[index].First,
                                     value.IsString() ? value.AsString() : value.ToText());
                    }
                    return renderer.Render();
                });
        }

        /// <summary>注册 "json_diff"：生成 RFC 6902 Patch。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>注册成功返回 true。</returns>
        [[nodiscard]] static bool RegisterJsonDiff(ToolRegistry& registry)
        {
            return registry.Register(
                String("json_diff"),
                String("Compare two JSON documents and return an RFC 6902 JSON Patch array. "
                       "Returns an 'invalid left/right JSON' message if parsing fails."),
                ToolHelpers::Params({
                    ToolHelpers::Text(String("left"), String("Left JSON document.")),
                    ToolHelpers::Text(String("right"), String("Right JSON document."))}),
                [](const Serialization::JsonValue& arguments)
                {
                    const String leftText = arguments.Get("left").AsString();
                    const String rightText = arguments.Get("right").AsString();
                    Serialization::JsonValue parsed;
                    String error;
                    if (!Serialization::JsonValue::TryParse(leftText, parsed, &error))
                    {
                        return String("invalid left JSON: ") + error;
                    }
                    if (!Serialization::JsonValue::TryParse(rightText, parsed, &error))
                    {
                        return String("invalid right JSON: ") + error;
                    }
                    return Serialization::JsonDiff::ToJsonPatch(leftText, rightText);
                });
        }

        /// <summary>注册全部扩展工具。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>全部注册成功返回 true（同名冲突不覆盖原处理器）。</returns>
        [[nodiscard]] static bool RegisterAll(ToolRegistry& registry)
        {
            bool ok = RegisterSlugify(registry);
            ok = RegisterMaskSecret(registry) && ok;
            ok = RegisterRenderTemplate(registry) && ok;
            ok = RegisterJsonDiff(registry) && ok;
            return ok;
        }
    };
}  // namespace ASL::Agent
