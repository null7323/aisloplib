#pragma once

// ============================================================================
//  ASL/Scripting/ScriptDiagnosticFormatter.h
//  脚本诊断格式化 —— 把 ScriptDiagnostic 列表渲染成带源码摘录的文本报告
//
//  设计
//  --------------------------------------------------------------------------
//  * 默认格式：每条诊断三行（位置+消息 / 摘录 / 脱字符），块间空行分隔；
//  * 紧凑格式：每条形如 "行:列: 消息"，便于日志与 IDE 跳转；
//  * 可限制显示条数并追加省略计数，保留总数摘要；
//  * 输入只读，不修改诊断列表；无诊断时返回空串。
// ============================================================================

#include "Bytecode.h"
#include "ScriptSourceMap.h"

namespace ASL::Scripting
{
    /// <summary>脚本诊断文本格式化器。</summary>
    class ScriptDiagnosticFormatter final
    {
    public:
        /// <summary>格式化选项。</summary>
        struct FormatOptions final
        {
            /// <summary>是否附带源码摘录与脱字符指示行。</summary>
            bool IncludeSource = true;
            /// <summary>是否在末尾追加总数/显示数摘要行。</summary>
            bool IncludeSummary = true;
            /// <summary>摘录围绕目标列保留的最大字符数。</summary>
            SizeType Context = 40;
            /// <summary>最多显示的诊断条数；0 表示不限制。</summary>
            SizeType MaxDiagnostics = 0;
        };

        /// <summary>以默认格式渲染诊断列表。</summary>
        /// <param name="source">对应源码文本。</param>
        /// <param name="diagnostics">诊断列表。</param>
        /// <param name="options">格式化选项。</param>
        /// <returns>格式化文本；无诊断时为空串。</returns>
        [[nodiscard]] static String Format(StringView source,
                                           const Collections::List<ScriptDiagnostic>& diagnostics,
                                           const FormatOptions& options)
        {
            const SizeType total = diagnostics.Count();
            if (total == 0) { return String(); }
            const ScriptSourceMap map(source);
            SizeType limit = total;
            if (options.MaxDiagnostics > 0 && options.MaxDiagnostics < limit)
            {
                limit = options.MaxDiagnostics;
            }
            String output;
            for (SizeType i = 0; i < limit; ++i)
            {
                if (i > 0) { output.Append(String("\n\n")); }
                const ScriptDiagnostic& diagnostic = diagnostics[i];
                if (!options.IncludeSource)
                {
                    output.Append(String("line "));
                    AppendInt(output, diagnostic.Line);
                    output.Append(String(", column "));
                    AppendInt(output, diagnostic.Column);
                    output.Append(String(": "));
                    output.Append(diagnostic.Message);
                }
                else
                {
                    output.Append(map.Format(diagnostic.Line, diagnostic.Column,
                                             StringView(diagnostic.Message), options.Context));
                }
            }
            if (limit < total)
            {
                output.Append(String("\n... "));
                AppendInt(output, static_cast<Int32>(total - limit));
                output.Append(String(" more diagnostic(s)"));
            }
            if (options.IncludeSummary)
            {
                output.Append(String("\ndiagnostics: "));
                AppendInt(output, static_cast<Int32>(total));
                output.Append(String(" (shown "));
                AppendInt(output, static_cast<Int32>(limit));
                output.Append(String(")"));
            }
            return output;
        }

        /// <summary>渲染编译模块自带的诊断列表。</summary>
        /// <param name="module">编译产物。</param>
        /// <param name="source">对应源码文本。</param>
        /// <param name="options">格式化选项。</param>
        /// <returns>格式化文本；无诊断时为空串。</returns>
        [[nodiscard]] static String FormatModule(const ScriptModule& module,
                                                 StringView source,
                                                 const FormatOptions& options)
        {
            return Format(source, module.Diagnostics, options);
        }

        /// <summary>以默认选项渲染诊断列表。</summary>
        /// <param name="source">对应源码文本。</param>
        /// <param name="diagnostics">诊断列表。</param>
        /// <returns>格式化文本；无诊断时为空串。</returns>
        [[nodiscard]] static String Format(StringView source,
                                           const Collections::List<ScriptDiagnostic>& diagnostics)
        {
            return Format(source, diagnostics, FormatOptions());
        }

        /// <summary>以默认选项渲染编译模块诊断。</summary>
        /// <param name="module">编译产物。</param>
        /// <param name="source">对应源码文本。</param>
        /// <returns>格式化文本；无诊断时为空串。</returns>
        [[nodiscard]] static String FormatModule(const ScriptModule& module, StringView source)
        {
            return Format(source, module.Diagnostics, FormatOptions());
        }

        /// <summary>紧凑单行格式："行:列: 消息"，逐行输出。</summary>
        /// <param name="diagnostics">诊断列表。</param>
        /// <param name="maxDiagnostics">最多显示条数；0 表示不限制。</param>
        /// <returns>每行一条诊断的文本；无诊断时为空串。</returns>
        [[nodiscard]] static String Compact(const Collections::List<ScriptDiagnostic>& diagnostics,
                                            SizeType maxDiagnostics = 0)
        {
            const SizeType total = diagnostics.Count();
            if (total == 0) { return String(); }
            SizeType limit = total;
            if (maxDiagnostics > 0 && maxDiagnostics < limit) { limit = maxDiagnostics; }
            String output;
            for (SizeType i = 0; i < limit; ++i)
            {
                if (i > 0) { output.PushBack('\n'); }
                const ScriptDiagnostic& diagnostic = diagnostics[i];
                AppendInt(output, diagnostic.Line);
                output.PushBack(':');
                AppendInt(output, diagnostic.Column);
                output.Append(String(": "));
                output.Append(diagnostic.Message);
            }
            if (limit < total)
            {
                output.Append(String("\n... "));
                AppendInt(output, static_cast<Int32>(total - limit));
                output.Append(String(" more"));
            }
            return output;
        }

        /// <summary>取首条诊断的紧凑文本（无诊断时返回空串）。</summary>
        /// <param name="diagnostics">诊断列表。</param>
        /// <returns>"行:列: 消息"；无诊断时为空串。</returns>
        [[nodiscard]] static String FirstLine(
            const Collections::List<ScriptDiagnostic>& diagnostics)
        {
            if (diagnostics.IsEmpty()) { return String(); }
            const ScriptDiagnostic& diagnostic = diagnostics.Front();
            String output;
            AppendInt(output, diagnostic.Line);
            output.PushBack(':');
            AppendInt(output, diagnostic.Column);
            output.Append(String(": "));
            output.Append(diagnostic.Message);
            return output;
        }

    private:
        /// <summary>追加十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">整数（负数带 '-'）。</param>
        static void AppendInt(String& output, Int32 value)
        {
            if (value < 0)
            {
                output.PushBack('-');
                value = -value;
            }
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
