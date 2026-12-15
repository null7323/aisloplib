#pragma once

// ============================================================================
//  Extension/Agent/ScriptTool.h
//  Agent 工具：run_script —— 让模型经工具调用执行脚本并拿回 JSON 结果
//
//  参数：
//    language  —— js / ts / lua / bf
//    source    —— 源码；返回值通过 JSON 交回
//    arguments —— 可选 JSON 对象文本，作为脚本全局 args
//
//  返回紧凑 JSON：
//    {"ok":true,"value":<脚本返回值转 JSON>,"printed":"..."}  （printed 仅非空时出现）
//    {"ok":false,"error":"..."}
//
//  每次调用会保存并恢复全局 args，避免污染同一引擎中的其它脚本状态。
// ============================================================================

#include "../../ASL/Agent/ToolHelpers.h"
#include "../../ASL/Agent/ToolRegistry.h"
#include "../../ASL/Scripting/ScriptEngine.h"
#include "../../ASL/Scripting/NativeInterop.h"

namespace ASL::Agent
{
    /// <summary>脚本执行工具的注册与执行辅助。</summary>
    class ScriptTool final
    {
    public:
        /// <summary>语言枚举转工具参数文本。</summary>
        /// <param name="language">语言。</param>
        /// <returns>js/ts/lua/bf。</returns>
        [[nodiscard]] static String LanguageName(Scripting::ScriptLanguage language)
        {
            switch (language)
            {
            case Scripting::ScriptLanguage::JavaScript: return String("js");
            case Scripting::ScriptLanguage::TypeScript: return String("ts");
            case Scripting::ScriptLanguage::Lua: return String("lua");
            case Scripting::ScriptLanguage::Brainfuck: return String("bf");
            default: return String("js");
            }
        }

        /// <summary>工具参数文本转语言枚举。</summary>
        /// <param name="text">js/ts/lua/bf（大小写不敏感）。</param>
        /// <param name="language">解析结果。</param>
        /// <returns>识别成功返回 true。</returns>
        [[nodiscard]] static bool ParseLanguage(const StringView& text,
                                                Scripting::ScriptLanguage& language)
        {
            const String trimmed = String(text).Trim();
            String lower;
            for (SizeType index = 0; index < trimmed.Length(); ++index)
            {
                char ch = trimmed[index];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                lower.PushBack(ch);
            }
            if (lower == String("js")) { language = Scripting::ScriptLanguage::JavaScript; return true; }
            if (lower == String("ts")) { language = Scripting::ScriptLanguage::TypeScript; return true; }
            if (lower == String("lua")) { language = Scripting::ScriptLanguage::Lua; return true; }
            if (lower == String("bf")) { language = Scripting::ScriptLanguage::Brainfuck; return true; }
            return false;
        }

        /// <summary>执行脚本并生成标准结果 JSON。</summary>
        /// <param name="engine">复用的脚本引擎。</param>
        /// <param name="language">语言。</param>
        /// <param name="source">源码。</param>
        /// <param name="argumentsJson">JSON 对象文本（空 = 无参数）。</param>
        /// <returns>结果 JSON 文本。</returns>
        [[nodiscard]] static String Execute(Scripting::ScriptEngine& engine,
                                            Scripting::ScriptLanguage language,
                                            const String& source,
                                            const String& argumentsJson)
        {
            Serialization::JsonValue arguments = Serialization::JsonValue::MakeObject();
            if (!argumentsJson.IsEmpty() && argumentsJson != String("{}"))
            {
                String parseError;
                if (!Serialization::JsonValue::TryParse(argumentsJson, arguments, &parseError))
                {
                    return ErrorJson(String("invalid arguments JSON: ") + parseError);
                }
                if (!arguments.IsObject())
                {
                    return ErrorJson(String("arguments must be a JSON object"));
                }
            }

            const bool hadArgs = engine.HasGlobal(StringView("args"));
            const Scripting::ScriptValue previous =
                hadArgs ? engine.GetGlobal(StringView("args")) : Scripting::ScriptValue::Undefined();
            engine.SetGlobal(StringView("args"),
                             Scripting::JsonToScriptValue(engine.Runtime(), arguments));

            Scripting::ScriptResult result;
            const bool ok = engine.Run(language, StringView(source), result);
            if (hadArgs)
            {
                engine.SetGlobal(StringView("args"), previous);
            }
            else
            {
                (void)engine.RemoveGlobal(StringView("args"));
            }

            Serialization::JsonValue root = Serialization::JsonValue::MakeObject();
            if (!ok)
            {
                root.Set("ok", Serialization::JsonValue(false));
                root.Set("error", Serialization::JsonValue(
                    result.Error.IsEmpty() ? String("script execution failed") : result.Error));
                return root.ToText();
            }
            root.Set("ok", Serialization::JsonValue(true));
            root.Set("value", Scripting::ScriptValueToJson(engine.Runtime(), result.Value));
            if (!result.Output.IsEmpty())
            {
                root.Set("printed", Serialization::JsonValue(result.Output));
            }
            return root.ToText();
        }

        /// <summary>注册 run_script 工具。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <param name="engine">执行脚本的引擎。</param>
        /// <param name="name">工具名（默认 run_script）。</param>
        /// <returns>注册成功返回 true；同名已存在返回 false。</returns>
        [[nodiscard]] static bool Register(ToolRegistry& registry,
                                           Scripting::ScriptEngine& engine,
                                           const String& name = String("run_script"))
        {
            Collections::List<String> languages;
            languages.PushBack(String("js"));
            languages.PushBack(String("ts"));
            languages.PushBack(String("lua"));
            languages.PushBack(String("bf"));
            return registry.Register(
                name,
                String("Execute a script with the shared ScriptEngine and return its value as JSON. "
                       "Languages: js (JavaScript subset), ts (TypeScript subset), lua (Lua subset), "
                       "bf (Brainfuck, value is undefined). The JSON object in 'arguments' is exposed "
                       "as the global 'args'. Result: {\"ok\":true,\"value\":...} or "
                       "{\"ok\":false,\"error\":\"...\"}."),
                ToolHelpers::Params({
                    ToolHelpers::Choice(String("language"), String("Script language."), languages),
                    ToolHelpers::Text(String("source"), String("Script source code.")),
                    ToolHelpers::Text(String("arguments"),
                                      String("Optional JSON object passed as global 'args'."),
                                      false)}),
                [&engine](const Serialization::JsonValue& callArguments)
                {
                    const String languageText = callArguments.Get("language").AsString();
                    Scripting::ScriptLanguage language = Scripting::ScriptLanguage::JavaScript;
                    if (!ParseLanguage(StringView(languageText), language))
                    {
                        return ErrorJson(String("unsupported language: ") + languageText);
                    }
                    const Serialization::JsonValue sourceValue = callArguments.Get("source");
                    if (!sourceValue.IsString())
                    {
                        return ErrorJson(String("source must be a string"));
                    }
                    return Execute(engine, language, sourceValue.AsString(),
                                   callArguments.Get("arguments").AsString());
                });
        }

    private:
        [[nodiscard]] static String ErrorJson(const String& message)
        {
            Serialization::JsonValue root = Serialization::JsonValue::MakeObject();
            root.Set("ok", Serialization::JsonValue(false));
            root.Set("error", Serialization::JsonValue(message));
            return root.ToText();
        }
    };
}  // namespace ASL::Agent
