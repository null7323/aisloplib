#pragma once

// ============================================================================
//  Extension/Agent/ToolPrompt.h
//  从 ToolRegistry 的 JSON Schema 生成可直接注入 LLM 提示词的工具说明。
//
//  * Markdown() —— 人类可读列表（名称、描述、参数类型与必填标记）
//  * Compact()  —— 单行紧凑签名，适合系统提示词
//  * Section()  —— 带标题的 Markdown 片段
//  * Names()    —— 注册顺序的工具名
//  * Json()     —— 原始工具定义 JSON（可交给 PromptBuilder 模板变量）
//
//  单次遍历 ToolsJson() 生成全部文本，避免逐工具反复序列化。
// ============================================================================

#include "../../ASL/Agent/PromptBuilder.h"
#include "../../ASL/Agent/ToolRegistry.h"

namespace ASL::Agent
{
    /// <summary>工具注册表到提示词文本的转换器。</summary>
    class ToolPrompt final
    {
    public:
        /// <summary>生成 Markdown 工具列表。</summary>
        /// <param name="registry">工具注册表。</param>
        /// <returns>Markdown 文本；无工具时返回 "(no tools)"。</returns>
        [[nodiscard]] static String Markdown(const ToolRegistry& registry)
        {
            const Serialization::JsonValue tools = registry.ToolsJson();
            if (!tools.IsArray() || tools.Count() == 0) { return String("(no tools)"); }
            String output;
            for (SizeType index = 0; index < tools.Count(); ++index)
            {
                AppendMarkdownTool(tools[static_cast<SizeType>(index)], output);
            }
            return output;
        }

        /// <summary>生成紧凑的一行一个工具的签名列表。</summary>
        /// <param name="registry">工具注册表。</param>
        /// <returns>每行 `name(param:type,...) - description`。</returns>
        [[nodiscard]] static String Compact(const ToolRegistry& registry)
        {
            const Serialization::JsonValue tools = registry.ToolsJson();
            String output;
            for (SizeType index = 0; index < tools.Count(); ++index)
            {
                const Serialization::JsonValue function =
                    tools[static_cast<SizeType>(index)].Get("function");
                output.Append(String("- "));
                output.Append(function.Get("name").AsString());
                output.Append(String("("));
                AppendParameters(function, output, false);
                output.Append(String(") - "));
                output.Append(function.Get("description").AsString());
                output.Append(String("\n"));
            }
            return output;
        }

        /// <summary>生成带标题的 Markdown 提示词片段（可嵌入系统提示）。</summary>
        /// <param name="registry">工具注册表。</param>
        /// <param name="heading">标题；空串时使用 "## 可用工具"。</param>
        /// <returns>标题 + 工具列表。</returns>
        [[nodiscard]] static String Section(const ToolRegistry& registry,
                                            const String& heading = String())
        {
            String output = heading.IsEmpty() ? String("## 可用工具\n\n") : heading;
            if (!output.EndsWith(String("\n"))) { output.Append(String("\n\n")); }
            output.Append(Markdown(registry));
            return output;
        }

        /// <summary>按注册顺序取工具名。</summary>
        /// <param name="registry">工具注册表。</param>
        /// <returns>名称列表。</returns>
        [[nodiscard]] static Collections::List<String> Names(const ToolRegistry& registry)
        {
            Collections::List<String> names;
            const Serialization::JsonValue tools = registry.ToolsJson();
            for (SizeType index = 0; index < tools.Count(); ++index)
            {
                names.PushBack(tools[static_cast<SizeType>(index)]
                                   .Get("function").Get("name").AsString());
            }
            return names;
        }

        /// <summary>取工具定义 JSON（OpenAI function 形状数组）。</summary>
        /// <param name="registry">工具注册表。</param>
        /// <param name="pretty">是否美化输出。</param>
        /// <returns>JSON 文本。</returns>
        [[nodiscard]] static String Json(const ToolRegistry& registry, bool pretty = false)
        {
            return registry.ToolsJson().ToText(pretty);
        }

        /// <summary>把工具说明渲染进 PromptBuilder 模板的 {{tools}} 变量。</summary>
        /// <param name="registry">工具注册表。</param>
        /// <param name="templateText">包含 {{tools}} 的模板。</param>
        /// <param name="compact">true 用紧凑签名，false 用 Markdown 列表。</param>
        /// <returns>替换后的提示词。</returns>
        [[nodiscard]] static String RenderPrompt(const ToolRegistry& registry,
                                                  StringView templateText,
                                                  bool compact = false)
        {
            Collections::List<std::pair<String, String>> variables;
            variables.Add(std::make_pair(String("tools"),
                                         compact ? Compact(registry) : Markdown(registry)));
            return PromptBuilder::Render(templateText, variables);
        }

    private:
        [[nodiscard]] static bool IsRequired(const Serialization::JsonValue& required,
                                             const String& name)
        {
            if (!required.IsArray()) { return false; }
            for (SizeType index = 0; index < required.Count(); ++index)
            {
                if (required[static_cast<SizeType>(index)].AsString() == name) { return true; }
            }
            return false;
        }

        static void AppendParameters(const Serialization::JsonValue& function,
                                     String& output, bool markdown)
        {
            const Serialization::JsonValue schema = function.Get("parameters");
            const Serialization::JsonValue properties = schema.Get("properties");
            const Serialization::JsonValue required = schema.Get("required");
            if (!properties.IsObject()) { return; }
            const auto& members = properties.Members();
            for (SizeType index = 0; index < members.Count(); ++index)
            {
                if (index != 0) { output.Append(markdown ? String("\n") : String(",")); }
                const String& name = members[static_cast<SizeType>(index)].First;
                const Serialization::JsonValue& definition =
                    members[static_cast<SizeType>(index)].Second;
                const String type = definition.IsObject()
                                        ? definition.Get("type").AsString()
                                        : String();
                if (markdown)
                {
                    output.Append(String("  - `"));
                    output.Append(name);
                    output.Append(String("` ("));
                    output.Append(type.IsEmpty() ? String("any") : type);
                    output.Append(IsRequired(required, name) ? String(", required")
                                                            : String(", optional"));
                    output.Append(String(")"));
                    const String description = definition.IsObject()
                                                   ? definition.Get("description").AsString()
                                                   : String();
                    if (!description.IsEmpty())
                    {
                        output.Append(String("："));
                        output.Append(description);
                    }
                }
                else
                {
                    output.Append(name);
                    output.Append(IsRequired(required, name) ? String(":") : String("?:"));
                    output.Append(type.IsEmpty() ? String("any") : type);
                }
            }
        }

        static void AppendMarkdownTool(const Serialization::JsonValue& definition,
                                        String& output)
        {
            const Serialization::JsonValue function = definition.Get("function");
            output.Append(String("- **"));
            output.Append(function.Get("name").AsString());
            output.Append(String("**："));
            output.Append(function.Get("description").AsString());
            output.Append(String("\n"));
            AppendParameters(function, output, true);
            if (!function.Get("parameters").Get("properties").Members().IsEmpty())
            {
                output.Append(String("\n"));
            }
        }
    };
}  // namespace ASL::Agent
