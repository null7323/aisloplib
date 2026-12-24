#pragma once

// ============================================================================
//  ASL/Dynamic/DynamicTemplate.h
//  动态值上下文模板渲染 —— 用 DynamicValue 的点路径替换 {{path}} 占位符
//
//  语法
//  --------------------------------------------------------------------------
//  * <c>{{user.name}}</c>：按点分隔对象键取值（花括号内侧空白会被修剪）；
//  * 不包含占位符的文本原样输出；单个花括号 <c>{x}</c> 不视为占位符；
//  * 缺失路径按 MissingPolicy 处理：Empty（空串）/ Keep（保留原占位符）/
//    Error（整体失败）。
//
//  输出规则
//  --------------------------------------------------------------------------
//  字符串取原文本；null 输出 "null"；数字 / 布尔 / 对象 / 数组输出紧凑 JSON 文本。
//  失败（未闭合占位符、空路径、Error 策略下的缺失路径）时输出保持不变。
// ============================================================================

#include "DynamicDispatch.h"

namespace ASL::Dynamic
{
    /// <summary>基于 DynamicValue 上下文的文本模板渲染器。</summary>
    class DynamicTemplate final
    {
    public:
        /// <summary>占位符路径缺失时的处理策略。</summary>
        enum class MissingPolicy : UInt8
        {
            /// <summary>替换为空串。</summary>
            Empty = 0,
            /// <summary>原样保留占位符（含两侧花括号）。</summary>
            Keep = 1,
            /// <summary>视为渲染错误并返回 false。</summary>
            Error = 2
        };

        /// <summary>渲染选项。</summary>
        struct Options final
        {
            /// <summary>是否对替换文本做 HTML 实体转义。</summary>
            bool EscapeHtml = false;
            /// <summary>缺失路径处理策略。</summary>
            MissingPolicy Missing = MissingPolicy::Empty;
        };

        /// <summary>按选项渲染模板。</summary>
        /// <param name="context">取值上下文（通常为对象）。</param>
        /// <param name="templateText">模板文本。</param>
        /// <param name="options">渲染选项。</param>
        /// <param name="output">输出：渲染结果；失败时保持不变。</param>
        /// <param name="error">输出：失败原因；成功时清空。</param>
        /// <returns>渲染成功返回 true。</returns>
        [[nodiscard]] static bool Render(const DynamicValue& context, StringView templateText,
                                         const Options& options, String& output, String& error)
        {
            error.Clear();
            String rendered;
            SizeType cursor = 0;
            const SizeType templateTextLength = templateText.Length();
            while (cursor < templateTextLength)
            {
                const SizeType open = templateText.SubView(cursor).IndexOf(StringView("{{"));
                if (open == InvalidIndex)
                {
                    rendered.Append(templateText.SubView(cursor));
                    break;
                }
                const SizeType openAbsolute = cursor + open;
                rendered.Append(templateText.SubView(cursor, openAbsolute - cursor));
                const SizeType closeRelative =
                    templateText.SubView(openAbsolute + 2).IndexOf(StringView("}}"));
                if (closeRelative == InvalidIndex)
                {
                    error = String("unclosed placeholder");
                    return false;
                }
                const SizeType close = openAbsolute + 2 + closeRelative;
                const StringView path =
                    templateText.SubView(openAbsolute + 2, close - openAbsolute - 2).Trim();
                if (path.IsEmpty())
                {
                    error = String("empty placeholder path");
                    return false;
                }
                const DynamicValue* value = nullptr;
                if (!ResolvePath(context, path, value))
                {
                    if (options.Missing == MissingPolicy::Error)
                    {
                        error = String("missing template value: ");
                        error.Append(path);
                        return false;
                    }
                    if (options.Missing == MissingPolicy::Keep)
                    {
                        rendered.Append(templateText.SubView(openAbsolute, close + 2 - openAbsolute));
                    }
                }
                else
                {
                    const String text = ValueText(*value);
                    rendered.Append(options.EscapeHtml ? EscapeHtml(text) : text);
                }
                cursor = close + 2;
            }
            output = std::move(rendered);
            return true;
        }

        /// <summary>以默认选项（缺失为空串、不转义）渲染模板。</summary>
        /// <param name="context">取值上下文。</param>
        /// <param name="templateText">模板文本。</param>
        /// <param name="output">输出：渲染结果；失败时保持不变。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <returns>渲染成功返回 true。</returns>
        [[nodiscard]] static bool Render(const DynamicValue& context, StringView templateText,
                                         String& output, String& error)
        {
            return Render(context, templateText, Options(), output, error);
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
        /// <summary>按点路径解析上下文中的值。</summary>
        /// <param name="context">根值。</param>
        /// <param name="path">点分隔路径（非空）。</param>
        /// <param name="output">输出：命中值指针。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ResolvePath(const DynamicValue& context, StringView path,
                                              const DynamicValue*& output)
        {
            const DynamicValue* current = &context;
            SizeType position = 0;
            while (position <= path.Length())
            {
                SizeType dot = position;
                while (dot < path.Length() && path[dot] != '.') { ++dot; }
                const StringView segment = path.SubView(position, dot - position);
                if (segment.IsEmpty() || !current->IsObject()) { return false; }
                const auto& members = current->Members();
                const DynamicValue* next = nullptr;
                for (SizeType i = 0; i < members.Count(); ++i)
                {
                    if (StringView(members[i].First) == segment)
                    {
                        next = &members[i].Second;
                        break;
                    }
                }
                if (next == nullptr) { return false; }
                current = next;
                if (dot >= path.Length()) { break; }
                position = dot + 1;
            }
            output = current;
            return true;
        }

        /// <summary>把值转成插入文本。</summary>
        /// <param name="value">值。</param>
        /// <returns>插入文本。</returns>
        [[nodiscard]] static String ValueText(const DynamicValue& value)
        {
            if (value.IsString()) { return value.AsString(); }
            if (value.IsNull()) { return String("null"); }
            return value.ToText(false);
        }
    };
}  // namespace ASL::Dynamic
