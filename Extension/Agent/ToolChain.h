#pragma once

// ============================================================================
//  Extension/Agent/ToolChain.h
//  工具链：按顺序执行多个已注册工具，并把前序结果注入后续参数。
//
//  链定义是 JSON 数组，每项：
//    {"tool":"slugify","arguments":{...},"as":"slug"}
//
//  * arguments 会先序列化为 JSON 文本，再用 Extension/Text/StringTemplate
//    渲染 {{alias}} / {{step0}} 等占位符，最后解析回 JSON 对象；
//  * 每个工具的结果同时写入 alias 与 stepN 变量（含完整结果文本）；
//  * 任一步失败立即停止，返回带 failedStep 的 JSON；
//  * 注册为 Agent 工具 run_chain 后，模型可以一次提交整条链。
// ============================================================================

#include "../../ASL/Agent/ToolHelpers.h"
#include "../../ASL/Agent/ToolRegistry.h"
#include "../Text/StringTemplate.h"

#include <string>
#include <utility>

namespace ASL::Agent
{
    /// <summary>顺序执行工具链并汇总结果。</summary>
    class ToolChain final
    {
    public:
        /// <summary>默认最大步数。</summary>
        static constexpr UInt32 DefaultMaxSteps = 32;

        /// <summary>执行工具链。</summary>
        /// <param name="registry">工具注册表。</param>
        /// <param name="chain">步骤数组 JSON。</param>
        /// <param name="maxSteps">最大步数（0 时用默认值）。</param>
        /// <returns>结果 JSON：成功为 {ok,results,outputs}，失败为
        /// {ok:false,failedStep,tool,error,results}。</returns>
        [[nodiscard]] static Serialization::JsonValue Run(
            const ToolRegistry& registry,
            const Serialization::JsonValue& chain,
            UInt32 maxSteps = 0)
        {
            Serialization::JsonValue results = Serialization::JsonValue::MakeArray();
            if (!chain.IsArray())
            {
                return Failure(String("chain must be a JSON array"), 0,
                               String(), results);
            }
            const UInt32 limit = maxSteps == 0 ? DefaultMaxSteps : maxSteps;
            if (chain.Count() > limit)
            {
                return Failure(String("chain exceeds maxSteps: ") +
                                   String(std::to_string(limit).c_str()),
                               0, String(), results);
            }

            Collections::List<std::pair<String, String>> variables;
            Text::StringTemplate renderer(String(""));
            for (SizeType index = 0; index < chain.Count(); ++index)
            {
                const Serialization::JsonValue step = chain[static_cast<SizeType>(index)];
                if (!step.IsObject())
                {
                    return Failure(String("step must be a JSON object"),
                                   static_cast<UInt32>(index), String(), results);
                }
                const String toolName = step.Get("tool").AsString();
                if (toolName.IsEmpty())
                {
                    return Failure(String("step.tool must not be empty"),
                                   static_cast<UInt32>(index), String(), results);
                }
                const Serialization::JsonValue original = step.Get("arguments");
                if (!original.IsNull() && !original.IsObject())
                {
                    return Failure(String("step.arguments must be a JSON object"),
                                   static_cast<UInt32>(index), toolName, results);
                }
                const String alias = step.Get("as").AsString().IsEmpty()
                                         ? toolName
                                         : step.Get("as").AsString();

                String rendered;
                if (original.IsObject())
                {
                    renderer = Text::StringTemplate(original.ToText());
                    for (const auto& variable : variables)
                    {
                        renderer.Set(variable.first, variable.second);
                    }
                    rendered = renderer.Render();
                }
                else
                {
                    rendered = String("{}");
                }

                Serialization::JsonValue arguments;
                String parseError;
                if (!Serialization::JsonValue::TryParse(rendered, arguments, &parseError) ||
                    !arguments.IsObject())
                {
                    return Failure(String("invalid rendered arguments: ") + parseError,
                                   static_cast<UInt32>(index), toolName, results);
                }

                String output;
                try
                {
                    if (!registry.TryExecute(StringView(toolName), arguments, output))
                    {
                        return Failure(String("unknown tool: ") + toolName,
                                       static_cast<UInt32>(index), toolName, results);
                    }
                }
                catch (const std::exception& ex)
                {
                    return Failure(String("tool exception: ") + String(ex.what()),
                                   static_cast<UInt32>(index), toolName, results);
                }
                catch (...)
                {
                    return Failure(String("unknown tool exception"),
                                   static_cast<UInt32>(index), toolName, results);
                }

                Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                entry.Set("tool", Serialization::JsonValue(toolName));
                entry.Set("as", Serialization::JsonValue(alias));
                entry.Set("result", Serialization::JsonValue(output));
                results.Add(entry);
                SetVariable(variables, alias, output);
                SetVariable(variables,
                            String("step") + String(std::to_string(index).c_str()),
                            output);
            }

            Serialization::JsonValue outputs = Serialization::JsonValue::MakeObject();
            for (const auto& variable : variables)
            {
                outputs.Set(variable.first, Serialization::JsonValue(variable.second));
            }
            Serialization::JsonValue root = Serialization::JsonValue::MakeObject();
            root.Set("ok", Serialization::JsonValue(true));
            root.Set("results", results);
            root.Set("outputs", outputs);
            return root;
        }

        /// <summary>执行 JSON 文本形式的工具链。</summary>
        /// <param name="registry">工具注册表。</param>
        /// <param name="chainText">步骤数组 JSON 文本。</param>
        /// <param name="maxSteps">最大步数（0 用默认值）。</param>
        /// <returns>结果 JSON 文本。</returns>
        [[nodiscard]] static String RunText(const ToolRegistry& registry,
                                            const String& chainText,
                                            UInt32 maxSteps = 0)
        {
            Serialization::JsonValue chain;
            String parseError;
            if (!Serialization::JsonValue::TryParse(chainText, chain, &parseError))
            {
                return Failure(String("invalid chain JSON: ") + parseError, 0,
                               String(), Serialization::JsonValue::MakeArray()).ToText();
            }
            return Run(registry, chain, maxSteps).ToText();
        }

        /// <summary>注册 run_chain 工具。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <param name="name">工具名（默认 run_chain）。</param>
        /// <returns>注册成功返回 true。</returns>
        [[nodiscard]] static bool Register(ToolRegistry& registry,
                                           const String& name = String("run_chain"))
        {
            return registry.Register(
                name,
                String("Execute a JSON array of tool calls in order. Each step has "
                       "tool/arguments/as. Earlier outputs are available in later arguments "
                       "as {{alias}} or {{stepN}}. Returns {ok,results,outputs} or a failure "
                       "envelope with failedStep."),
                ToolHelpers::Params({
                    ToolHelpers::Text(String("steps"), String("Tool steps as a JSON array or array text.")),
                    ToolHelpers::WholeNumber(String("maxSteps"),
                                             String("Optional step limit (default 32)."),
                                             false)}),
                [&registry](const Serialization::JsonValue& arguments)
                {
                    const Serialization::JsonValue maxSteps = arguments.Get("maxSteps");
                    const UInt32 limit = maxSteps.IsNumber()
                                             ? static_cast<UInt32>(maxSteps.AsNumber())
                                             : 0u;
                    const Serialization::JsonValue steps = arguments.Get("steps");
                    if (steps.IsArray())
                    {
                        return Run(registry, steps, limit).ToText();
                    }
                    return RunText(registry, steps.AsString(), limit);
                });
        }

    private:
        [[nodiscard]] static Serialization::JsonValue Failure(const String& message,
                                                              UInt32 failedStep,
                                                              const String& toolName,
                                                              const Serialization::JsonValue& results)
        {
            Serialization::JsonValue root = Serialization::JsonValue::MakeObject();
            root.Set("ok", Serialization::JsonValue(false));
            root.Set("failedStep", Serialization::JsonValue(static_cast<Int64>(failedStep)));
            root.Set("tool", Serialization::JsonValue(toolName));
            root.Set("error", Serialization::JsonValue(message));
            root.Set("results", results);
            return root;
        }

        static void SetVariable(Collections::List<std::pair<String, String>>& variables,
                                const String& name, const String& value)
        {
            for (auto& variable : variables)
            {
                if (variable.first == name)
                {
                    variable.second = value;
                    return;
                }
            }
            variables.Add(std::make_pair(name, value));
        }
    };
}  // namespace ASL::Agent
