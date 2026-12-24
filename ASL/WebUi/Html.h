#pragma once

// ============================================================================
//  ASL/WebUi/Html.h
//  轻量 HTML 生成：转义、属性、元素、完整文档。
//  所有动态文本一律转义，避免把普通字符串变成注入点。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../String.h"
#include "../Collections/List.h"

namespace ASL::WebUi
{
    /// <summary>HTML 属性（名值对）。</summary>
    struct HtmlAttribute final
    {
        /// <summary>属性名。</summary>
        String Name;
        /// <summary>属性值。</summary>
        String Value;
    };

    /// <summary>HTML 片段构造工具（全静态）。</summary>
    class Html final
    {
    public:
        /// <summary>转义 HTML 特殊字符（&amp; &lt; &gt; &quot; &apos;）。</summary>
        /// <param name="text">原文。</param>
        /// <returns>可安全放入文本节点或属性值的字符串。</returns>
        [[nodiscard]] static String Escape(StringView text)
        {
            String output;
            output.Reserve(text.Length() + 8);
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                switch (text[index])
                {
                case '&': output.Append(String("&amp;")); break;
                case '<': output.Append(String("&lt;")); break;
                case '>': output.Append(String("&gt;")); break;
                case '"': output.Append(String("&quot;")); break;
                case '\'': output.Append(String("&apos;")); break;
                default: output.PushBack(text[index]); break;
                }
            }
            return output;
        }

        /// <summary>构造一个属性片段（含前导空格）。</summary>
        /// <param name="attribute">属性。</param>
        /// <returns>` name="escaped-value"`。</returns>
        [[nodiscard]] static String Attribute(const HtmlAttribute& attribute)
        {
            return String(" ") + attribute.Name + String("=\"") +
                   Escape(StringView(attribute.Value)) + String("\"");
        }

        /// <summary>构造普通元素。</summary>
        /// <param name="tag">标签名。</param>
        /// <param name="content">已生成的内容（不会再次转义）。</param>
        /// <param name="attributes">属性列表。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Element(
            StringView tag, const String& content,
            const Collections::List<HtmlAttribute>& attributes = {})
        {
            String output = String("<") + String(tag);
            for (const HtmlAttribute& attribute : attributes)
            {
                output.Append(Attribute(attribute));
            }
            output.Append(String(">"));
            output.Append(content);
            output.Append(String("</") + String(tag) + String(">"));
            return output;
        }

        /// <summary>构造空元素（input/br/img 等）。</summary>
        /// <param name="tag">标签名。</param>
        /// <param name="attributes">属性列表。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String VoidElement(
            StringView tag, const Collections::List<HtmlAttribute>& attributes = {})
        {
            String output = String("<") + String(tag);
            for (const HtmlAttribute& attribute : attributes)
            {
                output.Append(Attribute(attribute));
            }
            output.Append(String(">"));
            return output;
        }

        /// <summary>生成完整 HTML 文档。</summary>
        /// <param name="title">标题（转义后写入 &lt;title&gt;）。</param>
        /// <param name="body">正文片段。</param>
        /// <param name="styles">可选内联 CSS（原样写入 &lt;style&gt;）。</param>
        /// <returns>完整文档字符串。</returns>
        [[nodiscard]] static String Document(StringView title, const String& body,
                                             StringView styles = StringView())
        {
            String output = String("<!DOCTYPE html><html><head><meta charset=\"utf-8\">");
            output.Append(Element(StringView("title"), Escape(title)));
            if (!styles.IsEmpty())
            {
                output.Append(Element(StringView("style"), String(styles)));
            }
            output.Append(String("</head><body>"));
            output.Append(body);
            output.Append(String("</body></html>"));
            return output;
        }
    };
}  // namespace ASL::WebUi
