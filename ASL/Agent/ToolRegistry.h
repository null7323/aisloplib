#pragma once

/// <summary>
/// ASL/Agent/ToolRegistry.h —— 工具注册表（header-only）。
/// ToolCall 表示从 AI 响应中解析出的一次工具调用；ToolRegistry 用 ASL::Delegate
/// 维护处理器，支持按注册顺序生成 tools JSON、按名执行，以及 OpenAI 形状
/// tool_calls 的解析。仅依赖 Core/Types.h、Core/Delegate.h、String.h、
/// Collections/List.h、Serialization/Json.h、Agent/ToolSchema.h 与标准库。
/// </summary>

#include "../Core/Types.h"
#include "../Core/Delegate.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Serialization/Json.h"
#include "ToolSchema.h"

#include <utility>

namespace ASL::Agent
{
    /// <summary>从 AI 响应里解析出的一次工具调用。</summary>
    struct ToolCall final
    {
        /// <summary>调用标识（tool_call.id）。</summary>
        String Id;

        /// <summary>工具名（tool_call.function.name）。</summary>
        String Name;

        /// <summary>实参对象（tool_call.function.arguments 解析后的 JSON）。</summary>
        Serialization::JsonValue Arguments;
    };

    /// <summary>
    /// 工具注册表：按注册顺序维护工具定义与处理器；线程安全需由调用方保证。
    /// </summary>
    class ToolRegistry final
    {
    public:
        /// <summary>工具处理器：接收实参对象，返回工具执行结果文本。</summary>
        using Handler = Delegate<String(const Serialization::JsonValue&)>;

        /// <summary>注册工具；同名已存在时返回 false 且不覆盖既有处理器。</summary>
        /// <param name="name">工具名。</param>
        /// <param name="description">工具描述。</param>
        /// <param name="parametersSchema">参数的 JSON Schema（object）。</param>
        /// <param name="handler">处理器。</param>
        /// <returns>注册成功返回 true；同名冲突返回 false。</returns>
        bool Register(const String& name, const String& description,
                      const Serialization::JsonValue& parametersSchema, Handler handler)
        {
            Serialization::JsonValue function = Serialization::JsonValue::MakeObject();
            function.Set("name", Serialization::JsonValue(name));
            function.Set("description", Serialization::JsonValue(description));
            function.Set("parameters", parametersSchema);

            Serialization::JsonValue tool = Serialization::JsonValue::MakeObject();
            tool.Set("type", Serialization::JsonValue("function"));
            tool.Set("function", function);
            return RegisterEntry(name, tool, std::move(handler));
        }

        /// <summary>以参数描述列表的形式注册工具（便捷重载）。</summary>
        /// <param name="name">工具名。</param>
        /// <param name="description">工具描述。</param>
        /// <param name="parameters">参数描述列表；由 ToolSchema 转成参数 Schema。</param>
        /// <param name="handler">处理器。</param>
        /// <returns>注册成功返回 true；同名冲突返回 false。</returns>
        bool Register(const String& name, const String& description,
                      const Collections::List<ToolSchema::Parameter>& parameters, Handler handler)
        {
            return RegisterEntry(name, ToolSchema::Function(name, description, parameters),
                                 std::move(handler));
        }

        /// <summary>注销指定工具。</summary>
        /// <param name="name">工具名。</param>
        /// <returns>存在并移除返回 true；不存在返回 false。</returns>
        bool Unregister(const String& name) noexcept
        {
            const SizeType index = FindIndex(name);
            if (index == InvalidIndex)
            {
                return false;
            }
            entries_.Erase(entries_.Begin() + index);
            return true;
        }

        /// <summary>是否包含指定工具。</summary>
        /// <param name="name">工具名视图。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const StringView& name) const noexcept
        {
            return FindIndex(name) != InvalidIndex;
        }

        /// <summary>已注册工具数量。</summary>
        /// <returns>工具数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries_.Count();
        }

        /// <summary>清空所有已注册工具。</summary>
        void Clear() noexcept
        {
            entries_.Clear();
        }

        /// <summary>生成 OpenAI chat/completions 的 tools 数组（顺序与注册顺序一致）。</summary>
        /// <returns>tools JSON 数组。</returns>
        [[nodiscard]] Serialization::JsonValue ToolsJson() const
        {
            Serialization::JsonValue tools = Serialization::JsonValue::MakeArray();
            const SizeType entries_Count = entries_.Count();
            for (SizeType index = 0; index < entries_Count; ++index)
            {
                tools.Add(entries_[index].Definition);
            }
            return tools;
        }

        /// <summary>
        /// 生成 Anthropic Messages API 的 tools 数组：{"name","description",
        /// "input_schema"} 形状（与 OpenAI 的 {"type":"function","function":{...}} 不同）。
        /// </summary>
        /// <returns>Anthropic 形状的 tools JSON 数组（顺序与注册顺序一致）。</returns>
        /// <remarks>
        /// 第 73 轮新增，配合 AnthropicClient::ChatWithTools 使用。参数 Schema
        /// 直接取自注册时的 parametersSchema（OpenAI 与 Anthropic 的 input_schema
        /// 都是 JSON Schema object，无需转换）。
        /// </remarks>
        [[nodiscard]] Serialization::JsonValue ToolsJsonAnthropic() const
        {
            Serialization::JsonValue tools = Serialization::JsonValue::MakeArray();
            const SizeType entries_Count = entries_.Count();
            for (SizeType index = 0; index < entries_Count; ++index)
            {
                const Serialization::JsonValue& definition = entries_[index].Definition;
                const Serialization::JsonValue function = definition.Get("function");
                Serialization::JsonValue tool = Serialization::JsonValue::MakeObject();
                tool.Set("name", function.Get("name"));
                tool.Set("description", function.Get("description"));
                tool.Set("input_schema", function.Get("parameters"));
                tools.Add(std::move(tool));
            }
            return tools;
        }

        /// <summary>
        /// 生成 Gemini generateContent 的 tools 数组：
        /// [{"function_declarations":[{name,description,parameters}]}] 形状。
        /// </summary>
        /// <returns>Gemini 形状的 tools JSON 数组。</returns>
        /// <remarks>
        /// 第 74 轮新增，配合 GeminiClient::ChatWithTools 使用。parameters 与
        /// OpenAI/Anthropic 的 JSON Schema object 相同，直接取用。
        /// </remarks>
        [[nodiscard]] Serialization::JsonValue ToolsJsonGemini() const
        {
            Serialization::JsonValue declarations = Serialization::JsonValue::MakeArray();
            const SizeType entries_Count = entries_.Count();
            for (SizeType index = 0; index < entries_Count; ++index)
            {
                const Serialization::JsonValue& definition = entries_[index].Definition;
                const Serialization::JsonValue function = definition.Get("function");
                Serialization::JsonValue declaration = Serialization::JsonValue::MakeObject();
                declaration.Set("name", function.Get("name"));
                declaration.Set("description", function.Get("description"));
                declaration.Set("parameters", function.Get("parameters"));
                declarations.Add(std::move(declaration));
            }
            Serialization::JsonValue tools = Serialization::JsonValue::MakeArray();
            if (declarations.Count() > 0)
            {
                Serialization::JsonValue wrapper = Serialization::JsonValue::MakeObject();
                wrapper.Set("function_declarations", std::move(declarations));
                tools.Add(std::move(wrapper));
            }
            return tools;
        }

        /// <summary>
        /// 解析 Gemini 响应 candidates[0].content.parts 里的 functionCall
        /// （Gemini 工具调用协议）。
        /// </summary>
        /// <param name="rawResponse">generateContent 的完整响应 JSON。</param>
        /// <returns>解析出的调用列表；无 functionCall 块时为空。</returns>
        /// <remarks>
        /// Gemini 工具调用形状：parts[] 里 functionCall 携带 {"name","args"}——
        /// args 是**已解析的对象**（同 Anthropic 的 input）。一个 part 可能同时
        /// 含 text 与 functionCall？不会：functionCall 是独立 part。
        /// </remarks>
        [[nodiscard]] static Collections::List<ToolCall> ParseFunctionCalls(
            const Serialization::JsonValue& rawResponse)
        {
            Collections::List<ToolCall> calls;
            const Serialization::JsonValue candidates = rawResponse.Get("candidates");
            if (!candidates.IsArray() || candidates.Count() == 0)
            {
                return calls;
            }
            const Serialization::JsonValue content = candidates[0].Get("content");
            const Serialization::JsonValue parts = content.Get("parts");
            if (!parts.IsArray())
            {
                return calls;
            }
            for (SizeType index = 0; index < parts.Count(); ++index)
            {
                const Serialization::JsonValue& part = parts[index];
                const Serialization::JsonValue functionCall = part.Get("functionCall");
                if (!functionCall.IsObject())
                {
                    continue;
                }
                ToolCall call;
                call.Name = functionCall.Get("name").AsString();
                call.Arguments = functionCall.Get("args");
                calls.Add(std::move(call));
            }
            return calls;
        }

        /// <summary>
        /// 解析 Anthropic 响应 content 块里的 tool_use（Anthropic 工具调用协议）。
        /// </summary>
        /// <param name="rawResponse">Anthropic /messages 的完整响应 JSON。</param>
        /// <returns>解析出的调用列表；无 tool_use 块时为空。</returns>
        /// <remarks>
        /// Anthropic 工具调用形状：content[] 里 type=="tool_use" 的块携带
        /// {"id","name","input"}——input 是**已解析的对象**（不像 OpenAI 的
        /// arguments 是字符串），因此无需二次解析。
        /// </remarks>
        [[nodiscard]] static Collections::List<ToolCall> ParseToolUseBlocks(
            const Serialization::JsonValue& rawResponse)
        {
            Collections::List<ToolCall> calls;
            const Serialization::JsonValue content = rawResponse.Get("content");
            if (!content.IsArray())
            {
                return calls;
            }
            for (SizeType index = 0; index < content.Count(); ++index)
            {
                const Serialization::JsonValue& block = content[index];
                const Serialization::JsonValue blockType = block.Get("type");
                if (!blockType.IsString() ||
                    blockType.AsString() != String("tool_use"))
                {
                    continue;
                }
                ToolCall call;
                call.Id = block.Get("id").AsString();
                call.Name = block.Get("name").AsString();
                call.Arguments = block.Get("input");
                calls.Add(std::move(call));
            }
            return calls;
        }

        /// <summary>
        /// 执行指定工具。处理器抛出的异常不做任何捕获，原样透传给调用方；
        /// 未找到工具或处理器为空时返回 false，且不修改 result。
        /// </summary>
        /// <param name="name">工具名视图。</param>
        /// <param name="arguments">实参对象。</param>
        /// <param name="result">结果写回位置（仅成功时写入）。</param>
        /// <returns>成功执行返回 true；工具不存在或处理器为空返回 false。</returns>
        [[nodiscard]] bool TryExecute(const StringView& name,
                                      const Serialization::JsonValue& arguments,
                                      String& result) const
        {
            const SizeType index = FindIndex(name);
            if (index == InvalidIndex)
            {
                return false;
            }
            // 复制处理器再调用：处理器内部可能注册/注销工具（例如脚本 defineTool），
            // 使 entries_ 重新分配；持有引用会导致悬垂调用。
            const Handler handler = entries_[index].Handle;
            if (handler.IsEmpty())
            {
                return false;
            }
            result = handler(arguments);
            return true;
        }

        /// <summary>
        /// 从 AI 响应的原始 JSON 中解析 tool_calls（OpenAI 形状：
        /// choices[0].message.tool_calls[]，每项含 id、type、function{name, arguments}）。
        /// arguments 是 JSON 字符串，逐项 TryParse；解析失败或非 function 类型的项跳过，
        /// 不影响其余项。
        /// </summary>
        /// <param name="rawResponse">AI 响应的原始 JSON。</param>
        /// <returns>解析出的工具调用列表（按响应中出现顺序）。</returns>
        [[nodiscard]] static Collections::List<ToolCall> ParseToolCalls(
            const Serialization::JsonValue& rawResponse)
        {
            Collections::List<ToolCall> calls;

            const Serialization::JsonValue choices = rawResponse.Get("choices");
            if (!choices.IsArray() || choices.Count() == 0)
            {
                return calls;
            }

            const Serialization::JsonValue message = choices[0].Get("message");
            const Serialization::JsonValue toolCalls = message.Get("tool_calls");
            if (!toolCalls.IsArray())
            {
                return calls;
            }

            for (SizeType index = 0; index < toolCalls.Count(); ++index)
            {
                const Serialization::JsonValue& item = toolCalls[index];
                const Serialization::JsonValue type = item.Get("type");
                if (!type.IsString() || type.AsString() != String("function"))
                {
                    continue;
                }

                const Serialization::JsonValue function = item.Get("function");
                const String argumentsText = function.Get("arguments").AsString();
                Serialization::JsonValue arguments;
                if (!Serialization::JsonValue::TryParse(argumentsText, arguments))
                {
                    continue;
                }

                ToolCall call;
                call.Id = item.Get("id").AsString();
                call.Name = function.Get("name").AsString();
                call.Arguments = std::move(arguments);
                calls.Add(std::move(call));
            }

            return calls;
        }

    private:
        /// <summary>一条注册记录。</summary>
        struct Entry final
        {
            /// <summary>工具名。</summary>
            String Name;
            /// <summary>工具定义 JSON（含 function 包裹）。</summary>
            Serialization::JsonValue Definition;
            /// <summary>处理器。</summary>
            Handler Handle;
        };

        /// <summary>按注册顺序保存的记录。</summary>
        Collections::List<Entry> entries_;

        /// <summary>查找名字对应的下标。</summary>
        /// <param name="name">工具名视图。</param>
        /// <returns>找到返回下标；否则返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType FindIndex(const StringView& name) const noexcept
        {
            const SizeType entries_Count = entries_.Count();
            for (SizeType index = 0; index < entries_Count; ++index)
            {
                if (entries_[index].Name.View() == name)
                {
                    return index;
                }
            }
            return InvalidIndex;
        }

        /// <summary>内部注册：处理同名冲突后追加记录。</summary>
        /// <param name="name">工具名。</param>
        /// <param name="definition">已构造好的工具定义 JSON。</param>
        /// <param name="handler">处理器。</param>
        /// <returns>注册成功返回 true；同名冲突返回 false。</returns>
        bool RegisterEntry(const String& name, const Serialization::JsonValue& definition,
                           Handler handler)
        {
            if (FindIndex(name) != InvalidIndex)
            {
                return false;
            }

            Entry entry;
            entry.Name = name;
            entry.Definition = definition;
            entry.Handle = std::move(handler);
            entries_.Add(std::move(entry));
            return true;
        }
    };
}  // namespace ASL::Agent
