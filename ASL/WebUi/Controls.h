#pragma once

// ============================================================================
//  ASL/WebUi/Controls.h
//  服务端控件：把 C++ 数据渲染成 HTML 片段。
//  所有文本内容均经 Html::Escape；拼接走 StringBuilder 直写，
//  不构造临时 List<HtmlAttribute>，比逐段 String 拼接快数倍。
// ============================================================================

#include "Html.h"

namespace ASL::WebUi
{
    /// <summary>常用表单与展示控件的 HTML 生成器。</summary>
    class Controls final
    {
    public:
        /// <summary>按钮。</summary>
        /// <param name="text">按钮文字。</param>
        /// <param name="type">type 属性（button/submit）。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Button(const String& text,
                                           const String& type = String("button"))
        {
            StringBuilder out;
            out.Append("<button type=\"");
            Html::EscapeTo(out, StringView(type));
            out.Append("\">");
            Html::EscapeTo(out, StringView(text));
            out.Append("</button>");
            return out.ToStringMove();
        }

        /// <summary>带附加属性的按钮。</summary>
        /// <param name="text">按钮文字。</param>
        /// <param name="type">type 属性。</param>
        /// <param name="attributes">预拼属性片段（如 ` class="primary" id="ok"`）。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Button(const String& text, const String& type,
                                           StringView attributes)
        {
            StringBuilder head;
            head.Append(" type=\"");
            Html::EscapeTo(head, StringView(type));
            head.Append('"');
            head.Append(attributes);
            const String attrs = head.ToStringMove();
            return Html::TextElement(StringView("button"), StringView(text),
                                     StringView(attrs));
        }

        /// <summary>文本输入框。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="value">当前值。</param>
        /// <param name="placeholder">占位文字。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String TextBox(const String& name, const String& value,
                                            const String& placeholder = String())
        {
            StringBuilder out;
            out.Append("<input type=\"text\" name=\"");
            Html::EscapeTo(out, StringView(name));
            out.Append("\" value=\"");
            Html::EscapeTo(out, StringView(value));
            out.Append('"');
            if (!placeholder.IsEmpty())
            {
                out.Append(" placeholder=\"");
                Html::EscapeTo(out, StringView(placeholder));
                out.Append('"');
            }
            out.Append('>');
            return out.ToStringMove();
        }

        /// <summary>密码输入框。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="value">当前值（通常为空）。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String PasswordBox(StringView name, StringView value,
                                                StringView attributes = StringView())
        {
            StringBuilder out;
            out.Append("<input type=\"password\" name=\"");
            Html::EscapeTo(out, name);
            out.Append("\" value=\"");
            Html::EscapeTo(out, value);
            out.Append('"');
            out.Append(attributes);
            out.Append('>');
            return out.ToStringMove();
        }

        /// <summary>数字输入框。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="value">当前值。</param>
        /// <param name="attributes">预拼属性片段（如 ` min="0" max="100"`）。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String NumberBox(StringView name, StringView value,
                                              StringView attributes = StringView())
        {
            StringBuilder out;
            out.Append("<input type=\"number\" name=\"");
            Html::EscapeTo(out, name);
            out.Append("\" value=\"");
            Html::EscapeTo(out, value);
            out.Append('"');
            out.Append(attributes);
            out.Append('>');
            return out.ToStringMove();
        }

        /// <summary>邮箱输入框。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="value">当前值。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String EmailBox(StringView name, StringView value,
                                             StringView attributes = StringView())
        {
            StringBuilder out;
            out.Append("<input type=\"email\" name=\"");
            Html::EscapeTo(out, name);
            out.Append("\" value=\"");
            Html::EscapeTo(out, value);
            out.Append('"');
            out.Append(attributes);
            out.Append('>');
            return out.ToStringMove();
        }

        /// <summary>隐藏字段。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="value">字段值。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String HiddenInput(StringView name, StringView value)
        {
            StringBuilder out;
            out.Append("<input type=\"hidden\" name=\"");
            Html::EscapeTo(out, name);
            out.Append("\" value=\"");
            Html::EscapeTo(out, value);
            out.Append("\">");
            return out.ToStringMove();
        }

        /// <summary>多行文本输入框。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="value">初始内容，自动转义。</param>
        /// <param name="attributes">预拼属性片段（如 ` rows="5"`）。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String TextArea(StringView name, StringView value,
                                             StringView attributes = StringView())
        {
            StringBuilder out;
            out.Append("<textarea name=\"");
            Html::EscapeTo(out, name);
            out.Append('"');
            out.Append(attributes);
            out.Append('>');
            Html::EscapeTo(out, value);
            out.Append("</textarea>");
            return out.ToStringMove();
        }

        /// <summary>复选框。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="label">显示文字。</param>
        /// <param name="checked">是否勾选。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String CheckBox(const String& name, const String& label,
                                             bool checked)
        {
            StringBuilder out;
            out.Append("<input type=\"checkbox\" name=\"");
            Html::EscapeTo(out, StringView(name));
            out.Append('"');
            if (checked)
            {
                out.Append(" checked=\"checked\"");
            }
            out.Append("> ");
            Html::EscapeTo(out, StringView(label));
            return out.ToStringMove();
        }

        /// <summary>单选按钮。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="value">选项值。</param>
        /// <param name="label">显示文字。</param>
        /// <param name="checked">是否选中。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Radio(StringView name, StringView value,
                                          StringView label, bool checked)
        {
            StringBuilder out;
            out.Append("<input type=\"radio\" name=\"");
            Html::EscapeTo(out, name);
            out.Append("\" value=\"");
            Html::EscapeTo(out, value);
            out.Append('"');
            if (checked)
            {
                out.Append(" checked=\"checked\"");
            }
            out.Append("> ");
            Html::EscapeTo(out, label);
            return out.ToStringMove();
        }

        /// <summary>表单标签。</summary>
        /// <param name="forId">关联控件 id。</param>
        /// <param name="text">标签文字。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Label(StringView forId, StringView text,
                                          StringView attributes = StringView())
        {
            StringBuilder head;
            head.Append(" for=\"");
            Html::EscapeTo(head, forId);
            head.Append('"');
            head.Append(attributes);
            const String attrs = head.ToStringMove();
            return Html::TextElement(StringView("label"), text, StringView(attrs));
        }

        /// <summary>超链接。</summary>
        /// <param name="href">目标地址。</param>
        /// <param name="text">链接文字。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Link(StringView href, StringView text,
                                         StringView attributes = StringView())
        {
            StringBuilder head;
            head.Append(" href=\"");
            Html::EscapeTo(head, href);
            head.Append('"');
            head.Append(attributes);
            const String attrs = head.ToStringMove();
            return Html::TextElement(StringView("a"), text, StringView(attrs));
        }

        /// <summary>图片。</summary>
        /// <param name="src">图片地址。</param>
        /// <param name="alt">替代文字。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Image(StringView src, StringView alt,
                                          StringView attributes = StringView())
        {
            StringBuilder out;
            out.Append("<img src=\"");
            Html::EscapeTo(out, src);
            out.Append("\" alt=\"");
            Html::EscapeTo(out, alt);
            out.Append('"');
            out.Append(attributes);
            out.Append('>');
            return out.ToStringMove();
        }

        /// <summary>块容器 div（内容为已生成的片段）。</summary>
        /// <param name="content">HTML 片段。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Div(StringView content,
                                        StringView attributes = StringView())
        {
            return Html::Element(StringView("div"), content, attributes);
        }

        /// <summary>行内容器 span（文本自动转义）。</summary>
        /// <param name="text">纯文本。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Span(StringView text,
                                         StringView attributes = StringView())
        {
            return Html::TextElement(StringView("span"), text, attributes);
        }

        /// <summary>标题 h1..h6（层级自动钳制到 1..6）。</summary>
        /// <param name="level">标题层级。</param>
        /// <param name="text">标题文字。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Heading(int level, StringView text,
                                            StringView attributes = StringView())
        {
            if (level < 1) { level = 1; }
            if (level > 6) { level = 6; }
            const char tag[] = {'h', static_cast<char>('0' + level), '\0'};
            return Html::TextElement(StringView(tag), text, attributes);
        }

        /// <summary>段落（文本自动转义）。</summary>
        /// <param name="text">纯文本。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Paragraph(StringView text,
                                              StringView attributes = StringView())
        {
            return Html::TextElement(StringView("p"), text, attributes);
        }

        /// <summary>下拉选择。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="options">值/显示文字对。</param>
        /// <param name="selected">当前选中值。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Select(
            const String& name,
            const Collections::List<std::pair<String, String>>& options,
            const String& selected = String())
        {
            StringBuilder body;
            for (const auto& option : options)
            {
                body.Append("<option value=\"");
                Html::EscapeTo(body, StringView(option.first));
                body.Append('"');
                if (option.first == selected)
                {
                    body.Append(" selected=\"selected\"");
                }
                body.Append('>');
                Html::EscapeTo(body, StringView(option.second));
                body.Append("</option>");
            }
            const String optionsText = body.ToStringMove();
            StringBuilder out;
            out.Append("<select name=\"");
            Html::EscapeTo(out, StringView(name));
            out.Append("\">");
            out.Append(StringView(optionsText));
            out.Append("</select>");
            return out.ToStringMove();
        }

        /// <summary>列表（ul 或 ol）。</summary>
        /// <param name="ordered">为 true 生成 ol，否则生成 ul。</param>
        /// <param name="items">列表项文本（逐项转义）。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String List(bool ordered,
                                         const Collections::List<String>& items,
                                         StringView attributes = StringView())
        {
            StringBuilder body;
            for (const String& item : items)
            {
                body.Append("<li>");
                Html::EscapeTo(body, StringView(item));
                body.Append("</li>");
            }
            const String itemsText = body.ToStringMove();
            return Html::Element(ordered ? StringView("ol") : StringView("ul"),
                                 StringView(itemsText), attributes);
        }

        /// <summary>提示条。</summary>
        /// <param name="message">提示文字，自动转义。</param>
        /// <param name="kind">样式类别（info/success/warning/error）。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Alert(StringView message,
                                          StringView kind = StringView("info"))
        {
            StringBuilder head;
            head.Append(" class=\"alert alert-");
            Html::EscapeTo(head, kind);
            head.Append("\" role=\"alert\"");
            const String attrs = head.ToStringMove();
            return Html::TextElement(StringView("div"), message, StringView(attrs));
        }

        /// <summary>卡片容器（标题与内容）。</summary>
        /// <param name="title">卡片标题，自动转义。</param>
        /// <param name="body">卡片正文（已生成的片段）。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Card(StringView title, StringView body)
        {
            return Div(Html::TextElement(StringView("h3"), title) + String(body),
                       StringView(" class=\"card\""));
        }

        /// <summary>导航栏。</summary>
        /// <param name="links">显示文字与 URL 对。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Nav(
            const Collections::List<std::pair<String, String>>& links)
        {
            StringBuilder body;
            for (const auto& item : links)
            {
                body.Append(Link(StringView(item.second), StringView(item.first)));
            }
            const String linksText = body.ToStringMove();
            return Html::Element(StringView("nav"), StringView(linksText));
        }

        /// <summary>表格。</summary>
        /// <param name="headers">表头文字。</param>
        /// <param name="rows">行数据；每个元素为一行的单元格文本。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Table(
            const Collections::List<String>& headers,
            const Collections::List<Collections::List<String>>& rows)
        {
            StringBuilder head;
            for (const String& header : headers)
            {
                head.Append("<th>");
                Html::EscapeTo(head, StringView(header));
                head.Append("</th>");
            }
            StringBuilder body;
            for (const auto& row : rows)
            {
                body.Append("<tr>");
                for (const String& cell : row)
                {
                    body.Append("<td>");
                    Html::EscapeTo(body, StringView(cell));
                    body.Append("</td>");
                }
                body.Append("</tr>");
            }
            const String headText = head.ToStringMove();
            const String bodyText = body.ToStringMove();
            return Html::Element(
                StringView("table"),
                String("<thead><tr>") + headText + String("</tr></thead><tbody>") +
                    bodyText + String("</tbody>"));
        }

        /// <summary>带表格属性的表格。</summary>
        /// <param name="headers">表头文字。</param>
        /// <param name="rows">行数据。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Table(
            const Collections::List<String>& headers,
            const Collections::List<Collections::List<String>>& rows,
            StringView attributes)
        {
            StringBuilder head;
            for (const String& header : headers)
            {
                head.Append("<th>");
                Html::EscapeTo(head, StringView(header));
                head.Append("</th>");
            }
            StringBuilder body;
            for (const auto& row : rows)
            {
                body.Append("<tr>");
                for (const String& cell : row)
                {
                    body.Append("<td>");
                    Html::EscapeTo(body, StringView(cell));
                    body.Append("</td>");
                }
                body.Append("</tr>");
            }
            const String headText = head.ToStringMove();
            const String bodyText = body.ToStringMove();
            return Html::Element(
                StringView("table"),
                String("<thead><tr>") + headText + String("</tr></thead><tbody>") +
                    bodyText + String("</tbody>"),
                attributes);
        }

        /// <summary>表单。</summary>
        /// <param name="action">提交路径。</param>
        /// <param name="content">表单内容（已生成的控件片段）。</param>
        /// <param name="method">HTTP 方法（默认 POST）。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Form(const String& action, const String& content,
                                         const String& method = String("POST"))
        {
            StringBuilder out;
            out.Append("<form action=\"");
            Html::EscapeTo(out, StringView(action));
            out.Append("\" method=\"");
            Html::EscapeTo(out, StringView(method));
            out.Append("\">");
            out.Append(StringView(content));
            out.Append("</form>");
            return out.ToStringMove();
        }

        /// <summary>内联脚本块（内容按原样写入）。</summary>
        /// <param name="code">JavaScript 代码。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Script(StringView code)
        {
            return Html::Element(StringView("script"), code);
        }

        /// <summary>内联样式块（内容按原样写入）。</summary>
        /// <param name="css">CSS 文本。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Style(StringView css)
        {
            return Html::Element(StringView("style"), css);
        }

        /// <summary>换行元素。</summary>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Break() { return String("<br>"); }

        /// <summary>水平分隔线。</summary>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String HorizontalRule() { return String("<hr>"); }

        /// <summary>完整页面（带最小可读样式）。</summary>
        /// <param name="title">标题。</param>
        /// <param name="body">正文片段。</param>
        /// <returns>完整 HTML 文档。</returns>
        [[nodiscard]] static String Page(const String& title, const String& body)
        {
            return Html::Document(
                StringView(title), body,
                StringView("body{font:15px/1.6 system-ui,sans-serif;margin:2rem;"
                           "max-width:900px}table{border-collapse:collapse}"
                           "td,th{border:1px solid #ccc;padding:6px 10px}"
                           ".card,.alert{padding:12px 16px;border-radius:6px;margin:12px 0}"
                           ".card{border:1px solid #ddd}.alert{background:#f4f6f8}"));
        }

        /// <summary>完整页面并附加自定义样式。</summary>
        /// <param name="title">标题。</param>
        /// <param name="body">正文片段。</param>
        /// <param name="extraStyles">追加到默认样式之后的 CSS。</param>
        /// <returns>完整 HTML 文档。</returns>
        [[nodiscard]] static String Page(const String& title, const String& body,
                                         StringView extraStyles)
        {
            return Html::Document(
                StringView(title), body,
                String("body{font:15px/1.6 system-ui,sans-serif;margin:2rem;"
                       "max-width:900px}table{border-collapse:collapse}"
                       "td,th{border:1px solid #ccc;padding:6px 10px}"
                       ".card,.alert{padding:12px 16px;border-radius:6px;margin:12px 0}"
                       ".card{border:1px solid #ddd}.alert{background:#f4f6f8}") +
                    String(extraStyles));
        }
    };
}  // namespace ASL::WebUi
