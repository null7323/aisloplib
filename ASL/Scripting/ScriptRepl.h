#pragma once

// ============================================================================
//  ASL/Scripting/ScriptRepl.h
//  脚本交互式求值会话（REPL）—— 逐行输入、历史记录、内建命令与语言切换
//
//  职责
//  --------------------------------------------------------------------------
//  * 按行喂入代码并调用 ScriptEngine 编译执行，汇总输出值 / print 输出 / 错误；
//  * 支持冒号命令：:help、:history、:globals、:language、:reset、:clear、:quit；
//  * 记录历史输入（空行不入历史），供宿主渲染命令回溯；
//  * 仅负责读取-求值-打印循环的会话状态，终端 / 管道 IO 由调用方决定。
// ============================================================================

#include "ScriptEngine.h"

#include <memory>

namespace ASL::Scripting
{
    /// <summary>交互式脚本求值会话。</summary>
    class ScriptRepl final
    {
    public:
        /// <summary>一次输入的处理结果。</summary>
        struct ReplResponse final
        {
            /// <summary>会话是否继续（:quit 等命令为 false）。</summary>
            bool Continue = true;
            /// <summary>本次输入是否成功执行或识别。</summary>
            bool Success = true;
            /// <summary>输入是否按内建命令处理。</summary>
            bool IsCommand = false;
            /// <summary>脚本 print 产生的输出。</summary>
            String Output;
            /// <summary>表达式值 / return 值的文本表示；无值或失败时为空。</summary>
            String Value;
            /// <summary>命令反馈或脚本错误消息。</summary>
            String Error;
        };

        /// <summary>构造会话并指定初始语言前端。</summary>
        /// <param name="language">初始脚本语言。</param>
        explicit ScriptRepl(ScriptLanguage language = ScriptLanguage::JavaScript)
            : language_(language)
        {
        }

        /// <summary>取底层脚本引擎（可注册宿主函数或预设全局）。</summary>
        /// <returns>脚本引擎引用。</returns>
        [[nodiscard]] ScriptEngine& Engine() noexcept { return *engine_; }

        /// <summary>取底层脚本引擎（只读）。</summary>
        /// <returns>脚本引擎常量引用。</returns>
        [[nodiscard]] const ScriptEngine& Engine() const noexcept { return *engine_; }

        /// <summary>取当前语言前端。</summary>
        /// <returns>当前语言。</returns>
        [[nodiscard]] ScriptLanguage Language() const noexcept { return language_; }

        /// <summary>切换语言前端（不重置已有全局状态）。</summary>
        /// <param name="language">目标语言。</param>
        void SetLanguage(ScriptLanguage language) noexcept { language_ = language; }

        /// <summary>取历史输入记录。</summary>
        /// <returns>按输入顺序保存的历史行。</returns>
        [[nodiscard]] const Collections::List<String>& History() const noexcept
        {
            return history_;
        }

        /// <summary>清空历史记录。</summary>
        void ClearHistory() noexcept { history_.Clear(); }

        /// <summary>重建空白脚本引擎（清空全局与输出，保留语言与历史）。</summary>
        void ResetSession()
        {
            engine_.reset(new ScriptEngine());
        }

        /// <summary>处理一行输入（命令或脚本）。</summary>
        /// <param name="line">单行输入文本（可含前后空白）。</param>
        /// <returns>处理结果。</returns>
        [[nodiscard]] ReplResponse Feed(StringView line)
        {
            ReplResponse response;
            const StringView trimmed = line.Trim();
            if (trimmed.IsEmpty()) { return response; }
            history_.PushBack(String(trimmed));
            if (trimmed[0] == ':')
            {
                response.IsCommand = true;
                response.Success = HandleCommand(trimmed.SubView(1), response);
                return response;
            }
            engine_->ClearOutput();
            ScriptResult result;
            const bool ok = engine_->Run(language_, trimmed, result);
            response.Output = result.Output;
            if (!ok)
            {
                response.Success = false;
                response.Error = result.Error.IsEmpty() ? String("evaluation failed") : result.Error;
                return response;
            }
            response.Value = FormatValue(result.Value);
            return response;
        }

        /// <summary>内建命令帮助文本。</summary>
        /// <returns>多行帮助说明（不含末尾换行）。</returns>
        [[nodiscard]] static String HelpText()
        {
            return String(
                ":help                 显示本帮助\n"
                ":history              列出历史输入\n"
                ":globals              列出当前全局名\n"
                ":language <js|ts|lua> 切换语言前端\n"
                ":reset                重置脚本会话\n"
                ":clear                清空历史记录\n"
                ":quit                 结束会话");
        }

        /// <summary>把脚本值格式化为展示文本。</summary>
        /// <param name="value">值。</param>
        /// <returns>文本表示；Undefined 为 "undefined"。</returns>
        [[nodiscard]] String FormatValue(const ScriptValue& value)
        {
            switch (value.Type())
            {
            case ScriptType::Undefined:
                return String("undefined");
            case ScriptType::Null:
                return String("null");
            case ScriptType::String:
                return value.AsString();
            case ScriptType::Function:
                return String("[function]");
            case ScriptType::Native:
                return String("[native function]");
            default:
                return ScriptValueToJson(engine_->Runtime(), value).ToText(false);
            }
        }

    private:
        /// <summary>脚本引擎实例（重置时整对象替换）。</summary>
        std::unique_ptr<ScriptEngine> engine_{new ScriptEngine()};
        /// <summary>当前语言前端。</summary>
        ScriptLanguage language_ = ScriptLanguage::JavaScript;
        /// <summary>历史输入。</summary>
        Collections::List<String> history_;

        /// <summary>执行冒号命令；命令名不区分大小写。</summary>
        /// <param name="command">去掉前导冒号后的命令文本。</param>
        /// <param name="response">输出：写入反馈消息或错误。</param>
        /// <returns>命令是否被识别且执行成功。</returns>
        bool HandleCommand(StringView command, ReplResponse& response)
        {
            const StringView trimmed = command.Trim();
            SizeType cut = 0;
            while (cut < trimmed.Length() && trimmed[cut] != ' ' && trimmed[cut] != '\t') { ++cut; }
            const StringView name = trimmed.SubView(0, cut);
            const StringView argument = trimmed.SubView(cut).Trim();

            if (EqualsIgnoreCase(name, StringView("help")) ||
                EqualsIgnoreCase(name, StringView("h")) ||
                name == StringView("?"))
            {
                response.Error = HelpText();
                return true;
            }
            if (EqualsIgnoreCase(name, StringView("quit")) ||
                EqualsIgnoreCase(name, StringView("exit")) ||
                name == StringView("q"))
            {
                response.Continue = false;
                response.Error = String("bye");
                return true;
            }
            if (EqualsIgnoreCase(name, StringView("history")))
            {
                String output;
                for (SizeType i = 0; i < history_.Count(); ++i)
                {
                    if (i + 1 == history_.Count()) { break; }  // 当前命令自身不计入
                    if (!output.IsEmpty()) { output.PushBack('\n'); }
                    AppendNumber(output, static_cast<Int32>(i + 1));
                    output.Append(String(": "));
                    output.Append(history_[i]);
                }
                response.Error = std::move(output);
                return true;
            }
            if (EqualsIgnoreCase(name, StringView("globals")))
            {
                const std::vector<String> names = engine_->GlobalNames();
                String output;
                for (SizeType i = 0; i < names.size(); ++i)
                {
                    if (i > 0) { output.PushBack('\n'); }
                    output.Append(names[i]);
                }
                response.Error = std::move(output);
                return true;
            }
            if (EqualsIgnoreCase(name, StringView("reset")))
            {
                ResetSession();
                response.Error = String("session reset");
                return true;
            }
            if (EqualsIgnoreCase(name, StringView("clear")))
            {
                ClearHistory();
                response.Error = String("history cleared");
                return true;
            }
            if (EqualsIgnoreCase(name, StringView("language")))
            {
                if (EqualsIgnoreCase(argument, StringView("js")) ||
                    EqualsIgnoreCase(argument, StringView("javascript")))
                {
                    language_ = ScriptLanguage::JavaScript;
                    response.Error = String("language: javascript");
                    return true;
                }
                if (EqualsIgnoreCase(argument, StringView("ts")) ||
                    EqualsIgnoreCase(argument, StringView("typescript")))
                {
                    language_ = ScriptLanguage::TypeScript;
                    response.Error = String("language: typescript");
                    return true;
                }
                if (EqualsIgnoreCase(argument, StringView("lua")))
                {
                    language_ = ScriptLanguage::Lua;
                    response.Error = String("language: lua");
                    return true;
                }
                if (EqualsIgnoreCase(argument, StringView("py")) ||
                    EqualsIgnoreCase(argument, StringView("python")))
                {
                    language_ = ScriptLanguage::Python;
                    response.Error = String("language: python");
                    return true;
                }
                response.Error = String("usage: :language <js|ts|lua|py>");
                return false;
            }
            response.Error = String("unknown command: ") + String(name) + String(" (try :help)");
            return false;
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左侧文本。</param>
        /// <param name="right">右侧文本。</param>
        /// <returns>忽略大小写后内容相同返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }

        /// <summary>追加十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">非负整数。</param>
        static void AppendNumber(String& output, Int32 value)
        {
            char buffer[16];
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
