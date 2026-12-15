#pragma once

// ============================================================================
//  Extension/Agent/ScriptBridge.h
//  Agent 工具注册表 ↔ Scripting 运行时桥
//
//  在脚本里直接调用 Agent 工具：
//    * callTool(name, argsJson?) -> 工具结果文本；失败抛脚本错误（宿主错误）
//    * hasTool(name)             -> 是否存在
//    * listTools()               -> 工具定义数组（name/description/parameters）
//
//  生命周期：注册进 ScriptEngine 的宿主函数只捕获 ToolRegistry/ScriptEngine
//  的裸指针，不捕获 ScriptBridge 的 this；桥对象析构后函数仍可安全调用
//  （由调用方保证 registry 与 engine 活得更久）。
// ============================================================================

#include "../../ASL/Agent/ToolRegistry.h"
#include "../../ASL/Scripting/ScriptEngine.h"
#include "../../ASL/Scripting/NativeInterop.h"

namespace ASL::Agent
{
    /// <summary>把工具注册表暴露给脚本引擎的桥接器。</summary>
    class ScriptBridge final
    {
    public:
        /// <summary>构造桥接器（不立即注册函数）。</summary>
        /// <param name="registry">工具注册表（须比脚本引擎活得久）。</param>
        /// <param name="engine">脚本引擎。</param>
        ScriptBridge(ToolRegistry& registry, Scripting::ScriptEngine& engine) noexcept
            : registry_(&registry), engine_(&engine)
        {}

        /// <summary>安装脚本宿主函数（重复调用无副作用）。</summary>
        void Install()
        {
            if (installed_) { return; }
            installed_ = true;
            ToolRegistry* registry = registry_;
            Scripting::ScriptEngine* engine = engine_;

            engine->RegisterFunction(
                StringView("callTool"),
                [registry](Scripting::ScriptRuntime& runtime,
                           const Scripting::ScriptValue* arguments,
                           SizeType count) -> Scripting::ScriptValue
                {
                    if (count < 1 || !arguments[0].IsString())
                    {
                        runtime.SetHostError(String("callTool(name, argsJson?): name must be a string"));
                        return Scripting::ScriptValue::Undefined();
                    }
                    String argsText("{}");
                    if (count >= 2 && !arguments[1].IsUndefined() &&
                        !arguments[1].IsNull())
                    {
                        if (arguments[1].IsString())
                        {
                            argsText = arguments[1].AsString();
                        }
                        else
                        {
                            argsText = Scripting::ScriptValueToJson(runtime, arguments[1]).ToText();
                        }
                    }
                    Serialization::JsonValue args;
                    String parseError;
                    if (!Serialization::JsonValue::TryParse(argsText, args, &parseError))
                    {
                        runtime.SetHostError(String("callTool: invalid JSON arguments: ") +
                                             parseError);
                        return Scripting::ScriptValue::Undefined();
                    }
                    if (!args.IsObject())
                    {
                        runtime.SetHostError(String("callTool: arguments must be a JSON object"));
                        return Scripting::ScriptValue::Undefined();
                    }
                    String result;
                    if (!registry->TryExecute(arguments[0].AsStringView(), args, result))
                    {
                        runtime.SetHostError(String("callTool: unknown tool ") +
                                             arguments[0].AsString());
                        return Scripting::ScriptValue::Undefined();
                    }
                    return Scripting::ScriptValue::Text(result);
                });

            engine->RegisterFunction(
                StringView("hasTool"),
                [registry](Scripting::ScriptRuntime&,
                           const Scripting::ScriptValue* arguments,
                           SizeType count) -> Scripting::ScriptValue
                {
                    if (count < 1 || !arguments[0].IsString())
                    {
                        return Scripting::ScriptValue::Boolean(false);
                    }
                    return Scripting::ScriptValue::Boolean(
                        registry->Contains(StringView(arguments[0].AsStringView())));
                });

            engine->RegisterFunction(
                StringView("listTools"),
                [registry](Scripting::ScriptRuntime& runtime,
                           const Scripting::ScriptValue*,
                           SizeType) -> Scripting::ScriptValue
                {
                    return Scripting::JsonToScriptValue(runtime, registry->ToolsJson());
                });
        }

        /// <summary>宿主侧执行工具并解析 JSON 实参。</summary>
        /// <param name="name">工具名。</param>
        /// <param name="argsJson">JSON 对象文本。</param>
        /// <param name="result">结果文本（成功写回）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>工具存在且执行成功返回 true。</returns>
        [[nodiscard]] bool TryCallTool(const StringView& name, const String& argsJson,
                                       String& result, String* error = nullptr) const
        {
            Serialization::JsonValue args;
            String parseError;
            if (!Serialization::JsonValue::TryParse(argsJson, args, &parseError))
            {
                if (error != nullptr) { *error = String("invalid JSON arguments: ") + parseError; }
                return false;
            }
            if (!args.IsObject())
            {
                if (error != nullptr) { *error = String("arguments must be a JSON object"); }
                return false;
            }
            if (!registry_->TryExecute(name, args, result))
            {
                if (error != nullptr) { *error = String("unknown tool ") + String(name); }
                return false;
            }
            return true;
        }

        /// <summary>执行脚本并把返回值转成 JSON 值。</summary>
        /// <param name="language">脚本语言。</param>
        /// <param name="source">脚本源码。</param>
        /// <param name="output">JSON 结果（成功写回）。</param>
        /// <param name="error">失败时的诊断文本（成功时清空）。</param>
        /// <param name="printed">可选：接收脚本 print 输出。</param>
        /// <returns>执行成功返回 true。</returns>
        [[nodiscard]] bool RunScript(Scripting::ScriptLanguage language,
                                     const String& source,
                                     Serialization::JsonValue& output,
                                     String& error, String* printed = nullptr) const
        {
            Scripting::ScriptResult result;
            if (!engine_->Run(language, StringView(source), result))
            {
                error = result.Error.IsEmpty() ? String("script execution failed") : result.Error;
                return false;
            }
            error = String();
            output = Scripting::ScriptValueToJson(engine_->Runtime(), result.Value);
            if (printed != nullptr) { *printed = result.Output; }
            return true;
        }

        /// <summary>是否已安装宿主函数。</summary>
        /// <returns>已安装返回 true。</returns>
        [[nodiscard]] bool Installed() const noexcept { return installed_; }

        /// <summary>关联的工具注册表。</summary>
        /// <returns>注册表引用。</returns>
        [[nodiscard]] ToolRegistry& Tools() noexcept { return *registry_; }

        /// <summary>关联的脚本引擎。</summary>
        /// <returns>引擎引用。</returns>
        [[nodiscard]] Scripting::ScriptEngine& Engine() noexcept { return *engine_; }

    private:
        ToolRegistry* registry_ = nullptr;
        Scripting::ScriptEngine* engine_ = nullptr;
        bool installed_ = false;
    };
}  // namespace ASL::Agent
