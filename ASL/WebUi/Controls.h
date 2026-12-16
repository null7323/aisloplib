#pragma once

// ============================================================================
//  ASL/WebUi/Controls.h
//  服务端控件：把 C++ 数据渲染成 HTML 片段（ Button / TextBox / CheckBox /
//  Select / Table / Form / Page ）。所有文本内容均经 Html::Escape。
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
            Collections::List<HtmlAttribute> attributes;
            attributes.PushBack(HtmlAttribute{String("type"), type});
            return Html::Element(StringView("button"), Html::Escape(StringView(text)),
                                 attributes);
        }

        /// <summary>文本输入框。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="value">当前值。</param>
        /// <param name="placeholder">占位文字。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String TextBox(const String& name, const String& value,
                                            const String& placeholder = String())
        {
            Collections::List<HtmlAttribute> attributes;
            attributes.PushBack(HtmlAttribute{String("name"), name});
            attributes.PushBack(HtmlAttribute{String("value"), value});
            if (!placeholder.IsEmpty())
            {
                attributes.PushBack(HtmlAttribute{String("placeholder"), placeholder});
            }
            attributes.PushBack(HtmlAttribute{String("type"), String("text")});
            return Html::VoidElement(StringView("input"), attributes);
        }

        /// <summary>复选框。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="label">显示文字。</param>
        /// <param name="checked">是否勾选。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String CheckBox(const String& name, const String& label,
                                             bool checked)
        {
            Collections::List<HtmlAttribute> attributes;
            attributes.PushBack(HtmlAttribute{String("type"), String("checkbox")});
            attributes.PushBack(HtmlAttribute{String("name"), name});
            if (checked)
            {
                attributes.PushBack(HtmlAttribute{String("checked"), String("checked")});
            }
            return Html::VoidElement(StringView("input"), attributes) +
                   Html::Escape(StringView(label));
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
            String body;
            for (const auto& option : options)
            {
                Collections::List<HtmlAttribute> attributes;
                attributes.PushBack(HtmlAttribute{String("value"), option.first});
                if (option.first == selected)
                {
                    attributes.PushBack(HtmlAttribute{String("selected"), String("selected")});
                }
                body.Append(Html::Element(StringView("option"),
                                          Html::Escape(StringView(option.second)),
                                          attributes));
            }
            Collections::List<HtmlAttribute> attributes;
            attributes.PushBack(HtmlAttribute{String("name"), name});
            return Html::Element(StringView("select"), body, attributes);
        }

        /// <summary>表格。</summary>
        /// <param name="headers">表头文字。</param>
        /// <param name="rows">行数据；每个元素为一行的单元格文本。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Table(
            const Collections::List<String>& headers,
            const Collections::List<Collections::List<String>>& rows)
        {
            String head;
            for (const String& header : headers)
            {
                head.Append(Html::Element(StringView("th"),
                                          Html::Escape(StringView(header))));
            }
            String body;
            for (const auto& row : rows)
            {
                String cells;
                for (const String& cell : row)
                {
                    cells.Append(Html::Element(StringView("td"),
                                               Html::Escape(StringView(cell))));
                }
                body.Append(Html::Element(StringView("tr"), cells));
            }
            return Html::Element(StringView("table"),
                                 Html::Element(StringView("thead"),
                                               Html::Element(StringView("tr"), head)) +
                                     Html::Element(StringView("tbody"), body));
        }

        /// <summary>表单。</summary>
        /// <param name="action">提交路径。</param>
        /// <param name="content">表单内容（已生成的控件片段）。</param>
        /// <param name="method">HTTP 方法（默认 POST）。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Form(const String& action, const String& content,
                                         const String& method = String("POST"))
        {
            Collections::List<HtmlAttribute> attributes;
            attributes.PushBack(HtmlAttribute{String("action"), action});
            attributes.PushBack(HtmlAttribute{String("method"), method});
            return Html::Element(StringView("form"), content, attributes);
        }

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
                           "td,th{border:1px solid #ccc;padding:6px 10px}"));
        }
    };
}  // namespace ASL::WebUi
