#pragma once

// ============================================================================
//  ASL/Scripting/ScriptAssert.h
//  脚本断言运行器 —— 在脚本中提供 assert / assertEq / fail 并汇总断言报告
//
//  用途
//  --------------------------------------------------------------------------
//  宿主可以把一段脚本当作自测用例运行：脚本通过 assert 系列宿主函数检查
//  条件，运行器记录断言总数、失败消息与脚本自身的编译/运行错误。
//
//  语义
//  --------------------------------------------------------------------------
//  * 断言失败不会立即中断脚本（软失败），便于一次收集多条失败；
//  * assert 采用 JavaScript 真值规则（undefined/null/false/0/NaN/空串为假）；
//  * assertEq 按脚本值 JSON 文本比较（数字 2 与 2.0 文本可能不同）；
//  * Run 开始时清空报告，但保留引擎全局状态；ResetSession 重建引擎。
// ============================================================================

#include "ScriptEngine.h"

#include <memory>

namespace ASL::Scripting
{
    /// <summary>脚本断言运行器：注册断言宿主函数并汇总结果。</summary>
    class ScriptAssert final
    {
    public:
        /// <summary>一次脚本运行的断言报告。</summary>
        struct Report final
        {
            /// <summary>是否全部通过（无断言失败且无脚本错误）。</summary>
            bool Success = true;
            /// <summary>执行的断言总数（assert / assertEq / fail 均计数）。</summary>
            SizeType Assertions = 0;
            /// <summary>失败消息列表（按发生顺序）。</summary>
            Collections::List<String> Failures;
            /// <summary>脚本打印输出。</summary>
            String Output;
            /// <summary>脚本编译或运行错误；无错误时为空。</summary>
            String ScriptError;

            /// <summary>失败断言条数。</summary>
            /// <returns>Failures 列表长度。</returns>
            [[nodiscard]] SizeType FailureCount() const noexcept { return Failures.Count(); }
        };

        /// <summary>构造运行器并在内部引擎注册断言宿主函数。</summary>
        ScriptAssert()
        {
            Install();
        }

        /// <summary>取底层脚本引擎（可预设全局变量）。</summary>
        /// <returns>脚本引擎引用。</returns>
        [[nodiscard]] ScriptEngine& Engine() noexcept { return *engine_; }

        /// <summary>取底层脚本引擎（只读）。</summary>
        /// <returns>脚本引擎常量引用。</returns>
        [[nodiscard]] const ScriptEngine& Engine() const noexcept { return *engine_; }

        /// <summary>运行一段脚本并返回断言报告。</summary>
        /// <param name="source">脚本源码。</param>
        /// <param name="language">语言前端，默认 JavaScript。</param>
        /// <returns>本次运行的报告。</returns>
        [[nodiscard]] Report Run(StringView source,
                                 ScriptLanguage language = ScriptLanguage::JavaScript)
        {
            report_ = Report();
            engine_->ClearOutput();
            ScriptResult result;
            const bool ok = engine_->Run(language, source, result);
            report_.Output = result.Output;
            if (!ok)
            {
                report_.ScriptError = result.Error.IsEmpty()
                    ? String("script execution failed") : result.Error;
            }
            report_.Success = report_.Failures.IsEmpty() && report_.ScriptError.IsEmpty();
            return report_;
        }

        /// <summary>重建空白会话（重新注册断言函数，清空报告与全局状态）。</summary>
        void ResetSession()
        {
            engine_.reset(new ScriptEngine());
            Report cleared;
            report_ = cleared;
            Install();
        }

        /// <summary>格式化报告为多行文本。</summary>
        /// <param name="report">断言报告。</param>
        /// <returns>"assertions: A, failures: F" 汇总行 + 每条失败 + 可选脚本错误。</returns>
        [[nodiscard]] static String FormatReport(const Report& report)
        {
            String text("assertions: ");
            AppendNumber(text, static_cast<UInt64>(report.Assertions));
            text.Append(String(", failures: "));
            AppendNumber(text, static_cast<UInt64>(report.Failures.Count()));
            for (SizeType i = 0; i < report.Failures.Count(); ++i)
            {
                text.Append(String("\n  - "));
                text.Append(report.Failures[i]);
            }
            if (!report.ScriptError.IsEmpty())
            {
                text.Append(String("\nscript error: "));
                text.Append(report.ScriptError);
            }
            return text;
        }

        /// <summary>取最近一次运行的状态（不含历史）。</summary>
        /// <returns>内部报告副本。</returns>
        [[nodiscard]] Report LastReport() const { return report_; }

    private:
        /// <summary>内部脚本引擎。</summary>
        std::unique_ptr<ScriptEngine> engine_{new ScriptEngine()};
        /// <summary>最近一次运行报告。</summary>
        Report report_;

        /// <summary>向引擎注册 assert / assertEq / fail。</summary>
        void Install()
        {
            engine_->RegisterFunction(StringView("assert"),
                [this](ScriptRuntime&, const ScriptValue* arguments, SizeType count) -> ScriptValue
                {
                    ++report_.Assertions;
                    const bool ok = count > 0 && Truthy(arguments[0]);
                    if (!ok)
                    {
                        String message("assertion failed");
                        if (count > 1 && arguments[1].IsString())
                        {
                            message = arguments[1].AsString();
                        }
                        report_.Failures.PushBack(std::move(message));
                    }
                    return ScriptValue::Undefined();
                });
            engine_->RegisterFunction(StringView("assertEq"),
                [this](ScriptRuntime& runtime, const ScriptValue* arguments,
                       SizeType count) -> ScriptValue
                {
                    ++report_.Assertions;
                    const String actual = count > 0 ? JsonText(runtime, arguments[0])
                                                    : String("undefined");
                    const String expected = count > 1 ? JsonText(runtime, arguments[1])
                                                      : String("undefined");
                    if (count < 2 || actual != expected)
                    {
                        String message("expected ");
                        message.Append(expected);
                        message.Append(String(", got "));
                        message.Append(actual);
                        if (count > 2 && arguments[2].IsString())
                        {
                            message.Append(String(" — "));
                            message.Append(arguments[2].AsString());
                        }
                        report_.Failures.PushBack(std::move(message));
                    }
                    return ScriptValue::Undefined();
                });
            engine_->RegisterFunction(StringView("fail"),
                [this](ScriptRuntime& runtime, const ScriptValue* arguments,
                       SizeType count) -> ScriptValue
                {
                    ++report_.Assertions;
                    String message("fail() called");
                    if (count > 0)
                    {
                        message = arguments[0].IsString() ? arguments[0].AsString()
                                                          : JsonText(runtime, arguments[0]);
                    }
                    report_.Failures.PushBack(std::move(message));
                    return ScriptValue::Undefined();
                });
        }

        /// <summary>按 JavaScript 真值规则判定值。</summary>
        /// <param name="value">脚本值。</param>
        /// <returns>真值返回 true。</returns>
        [[nodiscard]] static bool Truthy(const ScriptValue& value)
        {
            switch (value.Type())
            {
            case ScriptType::Undefined:
            case ScriptType::Null:
                return false;
            case ScriptType::Boolean:
                return value.AsBoolean();
            case ScriptType::Number:
            {
                const Float64 number = value.AsNumber();
                return number != 0.0 && number == number;
            }
            case ScriptType::String:
                return !value.AsString().IsEmpty();
            default:
                return true;
            }
        }

        /// <summary>把值转成紧凑 JSON 文本用于差异提示。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">脚本值。</param>
        /// <returns>文本表示。</returns>
        [[nodiscard]] static String JsonText(ScriptRuntime& runtime, const ScriptValue& value)
        {
            if (value.IsUndefined()) { return String("undefined"); }
            return ScriptValueToJson(runtime, value).ToText(false);
        }

        /// <summary>追加十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">整数。</param>
        static void AppendNumber(String& output, UInt64 value)
        {
            char buffer[24];
            int count = 0;
            do
            {
                buffer[count++] = static_cast<char>('0' + value % 10);
                value /= 10;
            } while (value > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
        }
    };
}  // namespace ASL::Scripting
