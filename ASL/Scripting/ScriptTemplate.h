#pragma once

// ============================================================================
//  ASL/Scripting/ScriptTemplate.h
//  脚本模板渲染 —— 在文本模板中嵌入表达式并交由 ScriptEngine 求值
//
//  语法
//  --------------------------------------------------------------------------
//  默认使用 <c>${表达式}</c>；可通过 ScriptTemplate::Options 自定义起止定界符
//  （例如 <c>{{</c> 与 <c>}}</c>）。定界符之间的文本按 JavaScript 表达式在前端
//  求值，结果按值类型转成文本插入；其余部分原样输出。
//
//  失败语义
//  --------------------------------------------------------------------------
//  * 定界符为空、表达式未闭合、表达式编译/执行失败、严格模式下结果为 undefined
//    都返回 false，并在 error 写入原因；此时 output 保持不变（原子写出）。
//  * EscapeHtml 开启时对插入值做 HTML 实体转义（& < > " '）。
// ============================================================================

#include "ScriptEngine.h"

namespace ASL::Scripting
{
    /// <summary>脚本模板渲染器。</summary>
    class ScriptTemplate final
    {
    public:
        /// <summary>模板渲染选项。</summary>
        struct Options final
        {
            /// <summary>表达式起始定界符。</summary>
            String Open = String("${");
            /// <summary>表达式结束定界符。</summary>
            String Close = String("}");
            /// <summary>是否对表达式结果做 HTML 转义。</summary>
            bool EscapeHtml = false;
            /// <summary>严格模式：表达式求值为 undefined 时视为错误。</summary>
            bool Strict = false;
        };

        /// <summary>按选项渲染模板。</summary>
        /// <param name="engine">用于求值表达式的脚本引擎（通常已预设全局变量）。</param>
        /// <param name="templateText">模板文本。</param>
        /// <param name="options">渲染选项。</param>
        /// <param name="output">输出：成功时写入渲染结果；失败时保持不变。</param>
        /// <param name="error">输出：失败原因；成功时清空。</param>
        /// <returns>渲染成功返回 true。</returns>
        [[nodiscard]] static bool Render(ScriptEngine& engine, StringView templateText,
                                         const Options& options, String& output, String& error)
        {
            error.Clear();
            const StringView open(options.Open);
            const StringView close(options.Close);
            if (open.IsEmpty() || close.IsEmpty())
            {
                error = String("template delimiter must not be empty");
                return false;
            }
            String rendered;
            SizeType cursor = 0;
            const SizeType templateTextLength = templateText.Length();
            while (cursor < templateTextLength)
            {
                const SizeType hit = FindText(templateText, open, cursor);
                if (hit == InvalidIndex)
                {
                    rendered.Append(templateText.SubView(cursor));
                    break;
                }
                rendered.Append(templateText.SubView(cursor, hit - cursor));
                const SizeType expressionStart = hit + open.Length();
                const SizeType end = FindText(templateText, close, expressionStart);
                if (end == InvalidIndex)
                {
                    error = String("unclosed template expression at offset ");
                    AppendNumber(error, static_cast<UInt64>(hit));
                    return false;
                }
                const StringView expression = templateText.SubView(expressionStart,
                                                                    end - expressionStart).Trim();
                if (expression.IsEmpty())
                {
                    error = String("empty template expression at offset ");
                    AppendNumber(error, static_cast<UInt64>(hit));
                    return false;
                }
                engine.ClearOutput();
                ScriptResult result;
                if (!engine.Run(ScriptLanguage::JavaScript, expression, result))
                {
                    error = String("template expression failed: ");
                    error.Append(result.Error);
                    return false;
                }
                if (result.Value.IsUndefined())
                {
                    if (options.Strict)
                    {
                        error = String("template expression produced undefined: ");
                        error.Append(expression);
                        return false;
                    }
                }
                else
                {
                    const String text = ValueText(engine, result.Value);
                    rendered.Append(options.EscapeHtml ? EscapeHtml(text) : text);
                }
                cursor = end + close.Length();
            }
            output = std::move(rendered);
            return true;
        }

        /// <summary>以默认选项（<c>${...}</c>、不转义、非严格）渲染模板。</summary>
        /// <param name="engine">脚本引擎。</param>
        /// <param name="templateText">模板文本。</param>
        /// <param name="output">输出：渲染结果；失败时保持不变。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <returns>渲染成功返回 true。</returns>
        [[nodiscard]] static bool Render(ScriptEngine& engine, StringView templateText,
                                         String& output, String& error)
        {
            return Render(engine, templateText, Options(), output, error);
        }

        /// <summary>HTML 实体转义：&amp; &lt; &gt; &quot; &#39;。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>转义后文本。</returns>
        [[nodiscard]] static String EscapeHtml(StringView text)
        {
            String output;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                switch (text[i])
                {
                case '&': output.Append(String("&amp;")); break;
                case '<': output.Append(String("&lt;")); break;
                case '>': output.Append(String("&gt;")); break;
                case '"': output.Append(String("&quot;")); break;
                case '\'': output.Append(String("&#39;")); break;
                default: output.PushBack(text[i]); break;
                }
            }
            return output;
        }

    private:
        /// <summary>在文本中从指定位置起查找子串。</summary>
        /// <param name="text">被搜索文本。</param>
        /// <param name="needle">要查找的子串（非空）。</param>
        /// <param name="from">起始偏移。</param>
        /// <returns>首次出现的偏移；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindText(StringView text, StringView needle,
                                               SizeType from) noexcept
        {
            if (needle.IsEmpty() || from >= text.Length()) { return InvalidIndex; }
            if (needle.Length() > text.Length()) { return InvalidIndex; }
            const SizeType last = text.Length() - needle.Length();
            for (SizeType i = from; i <= last; ++i)
            {
                bool matched = true;
                const SizeType needleLength = needle.Length();
                for (SizeType k = 0; k < needleLength; ++k)
                {
                    if (text[i + k] != needle[k]) { matched = false; break; }
                }
                if (matched) { return i; }
            }
            return InvalidIndex;
        }

        /// <summary>把脚本值转成模板插入文本。</summary>
        /// <param name="engine">脚本引擎（提供运行时上下文）。</param>
        /// <param name="value">值。</param>
        /// <returns>文本表示。</returns>
        [[nodiscard]] static String ValueText(ScriptEngine& engine, const ScriptValue& value)
        {
            switch (value.Type())
            {
            case ScriptType::String: return value.AsString();
            case ScriptType::Null: return String("null");
            case ScriptType::Boolean: return value.AsBoolean() ? String("true") : String("false");
            case ScriptType::Number:
                return ScriptValueToJson(engine.Runtime(), value).ToText(false);
            case ScriptType::Function: return String("[function]");
            case ScriptType::Native: return String("[native function]");
            default: return String();
            }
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
