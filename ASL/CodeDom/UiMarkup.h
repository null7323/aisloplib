#pragma once

// ============================================================================
//  ASL/CodeDom/UiMarkup.h
//  声明式 GUI 标记：解析 → 实时控件树 / C++ 代码生成
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Graphics/Ui 已有完整的控件、布局与绘制，但手写控件树代码冗长。这里提供
//  一个极简标记语言，既能直接构建可用的 UiElement 树（工具/预览），也能生成
//  等价的 C++ 初始化代码（落盘到业务工程）。
//
//  语法
//  --------------------------------------------------------------------------
//      StackPanel spacing=8 padding=12 width=320 {
//          TextBlock text="Hello" fontScale=2
//          Button text="OK" name=ok
//          TextBox placeholder="Name" name=nameBox
//      }
//
//  * 节点：类型名 + 若干 `key=value` + 可选 `{ 子节点... }`；
//  * 字符串值用双引号，支持 \" \\ \n \t；数字为十进制；布尔写 true/false；
//  * 类型：StackPanel / Border / TextBlock / Button / CheckBox / TextBox /
//    Slider / ProgressBar / ScrollViewer；
//  * 通用属性：name（生成代码的变量名）、width、height、visible；
//  * 专用属性：StackPanel(spacing/padding/horizontal)、Border(padding/
//    borderThickness)、TextBlock(text/fontScale/wrap)、Button(text/enabled)、
//    CheckBox(text/checked)、TextBox(text/placeholder)、Slider(value)、
//    ProgressBar(value)；
//  * ScrollViewer 只能有一个子节点，其余容器可任意嵌套；
//  * name 必须是合法 C++ 标识符且文档内唯一；生成代码中根变量固定为 root。
// ============================================================================

#include "../String.h"
#include "../Graphics/Ui/UiControls.h"
#include "Lexer.h"

#include <cstdio>
#include <memory>
#include <vector>

namespace ASL::CodeDom
{
    /// <summary>标记解析 / 生成诊断。</summary>
    struct UiMarkupDiagnostic final
    {
        /// <summary>错误消息。</summary>
        String Message;
        /// <summary>源码行（1 起）。</summary>
        Int64 Line = 1;
        /// <summary>源码列（1 起）。</summary>
        Int64 Column = 1;
    };

    /// <summary>构建结果：控件树 + 名字索引。</summary>
    struct UiMarkupDocument final
    {
        /// <summary>根控件。</summary>
        std::unique_ptr<Graphics::Ui::UiElement> Root;
        /// <summary>name 属性到控件的索引。</summary>
        std::vector<std::pair<String, Graphics::Ui::UiElement*>> Names;

        /// <summary>按名字查找控件。</summary>
        [[nodiscard]] Graphics::Ui::UiElement* Find(StringView name) const noexcept
        {
            for (const auto& entry : Names)
            {
                if (entry.first == name) { return entry.second; }
            }
            return nullptr;
        }
    };

    /// <summary>标记语言解析与代码生成。</summary>
    class UiMarkup final
    {
    private:
        /// <summary>类型 <c>ValueKind</c>：职责与用法见下列公开成员。</summary>
        enum class ValueKind : UInt8
        {
            /// <summary>枚举值 <c>Text</c>。</summary>
            Text = 0,
            /// <summary>枚举值 <c>Number</c>。</summary>
            Number = 1,
            /// <summary>枚举值 <c>Identifier</c>。</summary>
            Identifier = 2
        };

        /// <summary>类型 <c>Attribute</c>：职责与用法见下列公开成员。</summary>
        struct Attribute final
        {
            /// <summary>字段 <c>Key</c>：保存所属类型的状态。</summary>
            String Key;
            /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
            String Value;
            /// <summary>字段 <c>Kind</c>：保存所属类型的状态。</summary>
            ValueKind Kind = ValueKind::Text;
            /// <summary>字段 <c>Line</c>：保存所属类型的状态。</summary>
            Int64 Line = 1;
            /// <summary>字段 <c>Column</c>：保存所属类型的状态。</summary>
            Int64 Column = 1;
        };

        /// <summary>类型 <c>Node</c>：职责与用法见下列公开成员。</summary>
        struct Node final
        {
            /// <summary>字段 <c>Type</c>：保存所属类型的状态。</summary>
            String Type;
            /// <summary>字段 <c>Attributes</c>：保存所属类型的状态。</summary>
            std::vector<Attribute> Attributes;
            /// <summary>字段 <c>Children</c>：保存所属类型的状态。</summary>
            std::vector<std::unique_ptr<Node>> Children;
            /// <summary>字段 <c>Line</c>：保存所属类型的状态。</summary>
            Int64 Line = 1;
            /// <summary>字段 <c>Column</c>：保存所属类型的状态。</summary>
            Int64 Column = 1;
        };

        /// <summary>类型 <c>Parser</c>：职责与用法见下列公开成员。</summary>
        struct Parser final
        {
            /// <summary>字段 <c>Tokens</c>：保存所属类型的状态。</summary>
            std::vector<CodeDom::Token> Tokens;
            /// <summary>字段 <c>Position</c>：保存所属类型的状态。</summary>
            SizeType Position = 0;
            /// <summary>字段 <c>Diagnostic</c>：保存所属类型的状态。</summary>
            UiMarkupDiagnostic& Diagnostic;

            /// <summary>函数 <c>Parser</c>：按参数完成对应操作。</summary>
            /// <param name="source">输入参数 <c>source</c>。</param>
            /// <param name="diagnostic">输入参数 <c>diagnostic</c>。</param>
            /// <returns>操作结果。</returns>
            Parser(StringView source, UiMarkupDiagnostic& diagnostic)
                : Diagnostic(diagnostic)
            {
                CodeDom::Lexer lexer(source);
                for (;;)
                {
                    CodeDom::Token token = lexer.Next();
                    const bool end = token.Kind == CodeDom::TokenKind::End;
                    if (token.Kind != CodeDom::TokenKind::Comment)
                    {
                        Tokens.push_back(std::move(token));
                    }
                    if (end) { break; }
                }
            }

            /// <summary>函数 <c>Peek</c>：按参数完成对应操作。</summary>
            /// <param name="offset">输入参数 <c>offset</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] const CodeDom::Token& Peek(SizeType offset = 0) const noexcept
            {
                const SizeType index = Position + offset;
                return (index < Tokens.size()) ? Tokens[index] : Tokens.back();
            }
            /// <summary>函数 <c>Consume</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] CodeDom::Token Consume() noexcept
            {
                const SizeType index = Position;
                if (Position + 1 < Tokens.size()) { ++Position; }
                return Tokens[index];
            }
            /// <summary>函数 <c>Fail</c>：按参数完成对应操作。</summary>
            /// <param name="token">输入参数 <c>token</c>。</param>
            /// <param name="message">输入参数 <c>message</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool Fail(const CodeDom::Token& token, const char* message)
            {
                Diagnostic.Message = String(message);
                Diagnostic.Line = token.Line;
                Diagnostic.Column = token.Column;
                return false;
            }
            /// <summary>函数 <c>Fail</c>：按参数完成对应操作。</summary>
            /// <param name="message">输入参数 <c>message</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool Fail(const char* message) { return Fail(Peek(), message); }
            /// <summary>函数 <c>IsPunct</c>：按参数完成对应操作。</summary>
            /// <param name="text">输入参数 <c>text</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool IsPunct(const char* text) const noexcept
            {
                const CodeDom::Token& token = Peek();
                return token.Kind == CodeDom::TokenKind::Punctuator
                    && StringView(token.Text) == StringView(text);
            }

            /// <summary>函数 <c>IsIdentifierStart</c>：按参数完成对应操作。</summary>
            /// <param name="c">输入参数 <c>c</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static bool IsIdentifierStart(char c) noexcept
            {
                return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
            }
            /// <summary>函数 <c>IsIdentifierPart</c>：按参数完成对应操作。</summary>
            /// <param name="c">输入参数 <c>c</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static bool IsIdentifierPart(char c) noexcept
            {
                return IsIdentifierStart(c) || (c >= '0' && c <= '9');
            }

            /// <summary>函数 <c>Unescape</c>：按参数完成对应操作。</summary>
            /// <param name="text">输入参数 <c>text</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static String Unescape(StringView text)
            {
                String result;
                const SizeType textLength = text.Length();
                for (SizeType i = 0; i < textLength; ++i)
                {
                    if (text[i] != '\\' || i + 1 >= text.Length())
                    {
                        result.PushBack(text[i]);
                        continue;
                    }
                    const char next = text[i + 1];
                    ++i;
                    switch (next)
                    {
                    case 'n': result.PushBack('\n'); break;
                    case 't': result.PushBack('\t'); break;
                    case 'r': result.PushBack('\r'); break;
                    case '"': result.PushBack('"'); break;
                    case '\\': result.PushBack('\\'); break;
                    default:
                        result.PushBack('\\');
                        result.PushBack(next);
                        break;
                    }
                }
                return result;
            }

            /// <summary>函数 <c>ParseNode</c>：按参数完成对应操作。</summary>
            /// <param name="depth">输入参数 <c>depth</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] std::unique_ptr<Node> ParseNode(SizeType depth)
            {
                if (depth > 32) { (void)Fail("嵌套过深"); return nullptr; }
                if (Peek().Kind != CodeDom::TokenKind::Identifier)
                {
                    (void)Fail("需要控件类型");
                    return nullptr;
                }
                const CodeDom::Token type = Consume();
                auto node = std::make_unique<Node>();
                node->Type = String(type.Text);
                node->Line = type.Line;
                node->Column = type.Column;

                while (Peek().Kind == CodeDom::TokenKind::Identifier
                       && Peek(1).Kind == CodeDom::TokenKind::Punctuator
                       && StringView(Peek(1).Text) == "=")
                {
                    Attribute attribute;
                    attribute.Key = String(Peek().Text);
                    attribute.Line = Peek().Line;
                    attribute.Column = Peek().Column;
                    (void)Consume();   // key
                    (void)Consume();   // '='
                    const CodeDom::Token value = Peek();
                    if (value.Kind == CodeDom::TokenKind::String)
                    {
                        const StringView raw(value.Text);
                        if (raw.Length() < 2)
                        {
                            (void)Fail(value, "字符串未闭合");
                            return nullptr;
                        }
                        attribute.Kind = ValueKind::Text;
                        attribute.Value = Unescape(StringView(raw.Data() + 1,
                                                              raw.Length() - 2));
                    }
                    else if (value.Kind == CodeDom::TokenKind::Number)
                    {
                        attribute.Kind = ValueKind::Number;
                        attribute.Value = String(value.Text);
                    }
                    else if (value.Kind == CodeDom::TokenKind::Identifier)
                    {
                        attribute.Kind = ValueKind::Identifier;
                        attribute.Value = String(value.Text);
                    }
                    else
                    {
                        (void)Fail(value, "属性值非法");
                        return nullptr;
                    }
                    (void)Consume();
                    for (const Attribute& existing : node->Attributes)
                    {
                        if (existing.Key == attribute.Key)
                        {
                            (void)Fail(value, "属性重复");
                            return nullptr;
                        }
                    }
                    node->Attributes.push_back(std::move(attribute));
                }

                if (IsPunct("{"))
                {
                    (void)Consume();
                    while (!IsPunct("}"))
                    {
                        if (Peek().Kind == CodeDom::TokenKind::End)
                        {
                            (void)Fail("缺少右大括号");
                            return nullptr;
                        }
                        auto child = ParseNode(depth + 1);
                        if (child == nullptr) { return nullptr; }
                        node->Children.push_back(std::move(child));
                    }
                    (void)Consume();
                }
                return node;
            }

            /// <summary>函数 <c>ParseDocument</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] std::unique_ptr<Node> ParseDocument()
            {
                if (Peek().Kind == CodeDom::TokenKind::End)
                {
                    (void)Fail("文档为空");
                    return nullptr;
                }
                std::unique_ptr<Node> root = ParseNode(0);
                if (root == nullptr) { return nullptr; }
                if (Peek().Kind != CodeDom::TokenKind::End)
                {
                    (void)Fail("文档末尾有多余内容");
                    return nullptr;
                }
                return root;
            }
        };

        [[nodiscard]] static const Attribute* FindAttribute(const Node& node,
                                                            StringView key) noexcept
        {
            for (const Attribute& attribute : node.Attributes)
            {
                if (attribute.Key == key) { return &attribute; }
            }
            return nullptr;
        }

        [[nodiscard]] static bool FailAttribute(UiMarkupDiagnostic& diagnostic,
                                                const Attribute& attribute,
                                                const char* message)
        {
            diagnostic.Message = String(message);
            diagnostic.Line = attribute.Line;
            diagnostic.Column = attribute.Column;
            return false;
        }

        [[nodiscard]] static bool ParseNumber(const Attribute& attribute, Float64& value,
                                              UiMarkupDiagnostic& diagnostic)
        {
            if (attribute.Kind != ValueKind::Number)
            {
                return FailAttribute(diagnostic, attribute, "需要数字");
            }
            const StringView text(attribute.Value);
            Float64 result = 0.0;
            Float64 fraction = 0.1;
            bool afterDot = false;
            bool any = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == '.')
                {
                    if (afterDot)
                    {
                        return FailAttribute(diagnostic, attribute, "数字格式非法");
                    }
                    afterDot = true;
                    continue;
                }
                if (text[i] < '0' || text[i] > '9')
                {
                    return FailAttribute(diagnostic, attribute, "数字格式非法");
                }
                any = true;
                const Float64 digit = static_cast<Float64>(text[i] - '0');
                if (afterDot)
                {
                    result += digit * fraction;
                    fraction *= 0.1;
                }
                else
                {
                    result = result * 10.0 + digit;
                }
            }
            if (!any) { return FailAttribute(diagnostic, attribute, "数字格式非法"); }
            value = result;
            return true;
        }

        [[nodiscard]] static bool ParseBoolean(const Attribute& attribute, bool& value,
                                               UiMarkupDiagnostic& diagnostic)
        {
            if (attribute.Kind == ValueKind::Identifier)
            {
                if (attribute.Value == "true") { value = true; return true; }
                if (attribute.Value == "false") { value = false; return true; }
            }
            return FailAttribute(diagnostic, attribute, "需要 true/false");
        }

        [[nodiscard]] static bool IsKnownWidget(StringView type) noexcept
        {
            return type == "StackPanel" || type == "Border" || type == "TextBlock"
                || type == "Button" || type == "CheckBox" || type == "TextBox"
                || type == "Slider" || type == "ProgressBar" || type == "ScrollViewer";
        }

        [[nodiscard]] static bool Validate(const Node& node,
                                           UiMarkupDiagnostic& diagnostic,
                                           std::vector<String>* uniqueNames = nullptr)
        {
            if (!IsKnownWidget(StringView(node.Type)))
            {
                diagnostic.Message = String("未知控件类型");
                diagnostic.Line = node.Line;
                diagnostic.Column = node.Column;
                return false;
            }
            const bool stack = node.Type == "StackPanel";
            const bool border = node.Type == "Border";
            const bool textBlock = node.Type == "TextBlock";
            const bool button = node.Type == "Button";
            const bool check = node.Type == "CheckBox";
            const bool textBox = node.Type == "TextBox";
            const bool slider = node.Type == "Slider";
            const bool progress = node.Type == "ProgressBar";
            for (const Attribute& attribute : node.Attributes)
            {
                const StringView key(attribute.Key);
                bool known = key == "name" || key == "width" || key == "height"
                    || key == "visible";
                if (stack)
                {
                    known = known || key == "spacing" || key == "padding"
                        || key == "horizontal";
                }
                if (border)
                {
                    known = known || key == "padding" || key == "borderThickness";
                }
                if (textBlock)
                {
                    known = known || key == "text" || key == "fontScale" || key == "wrap";
                }
                if (button) { known = known || key == "text" || key == "enabled"; }
                if (check) { known = known || key == "text" || key == "checked"; }
                if (textBox) { known = known || key == "text" || key == "placeholder"; }
                if (slider || progress) { known = known || key == "value"; }
                if (!known) { return FailAttribute(diagnostic, attribute, "未知属性"); }

                if (key == "name")
                {
                    const StringView name(attribute.Value);
                    if (name.Length() == 0 || !Parser::IsIdentifierStart(name[0]))
                    {
                        return FailAttribute(diagnostic, attribute,
                                             "name 不是合法标识符");
                    }
                    for (SizeType i = 1; i < name.Length(); ++i)
                    {
                        if (!Parser::IsIdentifierPart(name[i]))
                        {
                            return FailAttribute(diagnostic, attribute,
                                                 "name 不是合法标识符");
                        }
                    }
                    if (uniqueNames != nullptr)
                    {
                        for (const String& existing : *uniqueNames)
                        {
                            if (existing == name)
                            {
                                return FailAttribute(diagnostic, attribute, "name 重复");
                            }
                        }
                        uniqueNames->push_back(String(name));
                    }
                }
                if (key == "width" || key == "height" || key == "spacing"
                    || key == "padding" || key == "borderThickness"
                    || key == "fontScale" || key == "value")
                {
                    Float64 number = 0.0;
                    if (!ParseNumber(attribute, number, diagnostic)) { return false; }
                }
                if (key == "horizontal" || key == "visible" || key == "wrap"
                    || key == "enabled" || key == "checked")
                {
                    bool flag = false;
                    if (!ParseBoolean(attribute, flag, diagnostic)) { return false; }
                }
            }
            if (node.Type == "ScrollViewer" && node.Children.size() > 1)
            {
                diagnostic.Message = String("ScrollViewer 只能有一个子节点");
                diagnostic.Line = node.Line;
                diagnostic.Column = node.Column;
                return false;
            }
            for (const auto& child : node.Children)
            {
                if (!Validate(*child, diagnostic, uniqueNames)) { return false; }
            }
            return true;
        }

        [[nodiscard]] static bool Apply(Graphics::Ui::UiElement& element, const Node& node,
                                        const Attribute& attribute,
                                        UiMarkupDiagnostic& diagnostic)
        {
            const StringView key(attribute.Key);
            Float64 number = 0.0;
            if (key == "width" || key == "height" || key == "spacing"
                || key == "padding" || key == "borderThickness"
                || key == "fontScale" || key == "value")
            {
                if (!ParseNumber(attribute, number, diagnostic)) { return false; }
            }
            bool flag = false;
            if (key == "visible" || key == "horizontal" || key == "wrap"
                || key == "enabled" || key == "checked")
            {
                if (!ParseBoolean(attribute, flag, diagnostic)) { return false; }
            }
            if (key == "name" || key == "text" || key == "placeholder"
                || key == "horizontal")
            {
                return true;
            }
            if (key == "width") { element.SetWidth(static_cast<Float32>(number)); return true; }
            if (key == "height") { element.SetHeight(static_cast<Float32>(number)); return true; }
            if (key == "visible")
            {
                element.SetVisibility(flag ? Graphics::Ui::Visibility::Visible
                                           : Graphics::Ui::Visibility::Collapsed);
                return true;
            }
            if (node.Type == "StackPanel")
            {
                auto& panel = static_cast<Graphics::Ui::StackPanel&>(element);
                if (key == "spacing")
                {
                    panel.SetSpacing(static_cast<Float32>(number));
                    return true;
                }
                if (key == "padding")
                {
                    panel.SetPadding(Graphics::Ui::Thickness(static_cast<Float32>(number)));
                    return true;
                }
            }
            if (node.Type == "Border")
            {
                auto& border = static_cast<Graphics::Ui::Border&>(element);
                if (key == "padding")
                {
                    border.SetPadding(Graphics::Ui::Thickness(static_cast<Float32>(number)));
                    return true;
                }
                if (key == "borderThickness")
                {
                    border.SetBorderThickness(static_cast<Float32>(number));
                    return true;
                }
            }
            if (node.Type == "TextBlock")
            {
                auto& block = static_cast<Graphics::Ui::TextBlock&>(element);
                if (key == "fontScale")
                {
                    block.SetFontScale(static_cast<Int32>(number));
                    return true;
                }
                if (key == "wrap") { block.SetWrap(flag); return true; }
            }
            if (node.Type == "Button" && key == "enabled")
            {
                static_cast<Graphics::Ui::Button&>(element).SetEnabled(flag);
                return true;
            }
            if (node.Type == "CheckBox" && key == "checked")
            {
                static_cast<Graphics::Ui::CheckBox&>(element).SetIsChecked(flag);
                return true;
            }
            if (node.Type == "TextBox" && key == "placeholder")
            {
                static_cast<Graphics::Ui::TextBox&>(element).SetPlaceholder(
                    attribute.Value);
                return true;
            }
            if (node.Type == "Slider" && key == "value")
            {
                static_cast<Graphics::Ui::Slider&>(element).SetValue(
                    static_cast<Float32>(number));
                return true;
            }
            if (node.Type == "ProgressBar" && key == "value")
            {
                static_cast<Graphics::Ui::ProgressBar&>(element).SetValue(
                    static_cast<Float32>(number));
                return true;
            }
            return true;
        }

        [[nodiscard]] static std::unique_ptr<Graphics::Ui::UiElement> BuildNode(
            const Node& node, UiMarkupDocument& document, UiMarkupDiagnostic& diagnostic)
        {
            const Attribute* horizontalAttribute = FindAttribute(node, "horizontal");
            const bool horizontal = horizontalAttribute != nullptr
                && horizontalAttribute->Value == "true";
            const Attribute* text = FindAttribute(node, "text");
            std::unique_ptr<Graphics::Ui::UiElement> element;
            if (node.Type == "StackPanel")
            {
                element = std::make_unique<Graphics::Ui::StackPanel>(
                    horizontal ? Graphics::Ui::Orientation::Horizontal
                               : Graphics::Ui::Orientation::Vertical);
            }
            else if (node.Type == "Border")
            {
                element = std::make_unique<Graphics::Ui::Border>();
            }
            else if (node.Type == "TextBlock")
            {
                element = std::make_unique<Graphics::Ui::TextBlock>(
                    text == nullptr ? String() : text->Value);
            }
            else if (node.Type == "Button")
            {
                element = std::make_unique<Graphics::Ui::Button>(
                    text == nullptr ? String() : text->Value);
            }
            else if (node.Type == "CheckBox")
            {
                element = std::make_unique<Graphics::Ui::CheckBox>(
                    text == nullptr ? String() : text->Value);
            }
            else if (node.Type == "TextBox")
            {
                element = std::make_unique<Graphics::Ui::TextBox>();
            }
            else if (node.Type == "Slider")
            {
                element = std::make_unique<Graphics::Ui::Slider>();
            }
            else if (node.Type == "ProgressBar")
            {
                element = std::make_unique<Graphics::Ui::ProgressBar>();
            }
            else if (node.Type == "ScrollViewer")
            {
                element = std::make_unique<Graphics::Ui::ScrollViewer>();
            }
            else
            {
                diagnostic.Message = String("未知控件类型");
                diagnostic.Line = node.Line;
                diagnostic.Column = node.Column;
                return nullptr;
            }

            if (const Attribute* textAttribute = FindAttribute(node, "text"))
            {
                if (node.Type == "TextBox")
                {
                    static_cast<Graphics::Ui::TextBox&>(*element).SetText(
                        textAttribute->Value);
                }
            }
            for (const Attribute& attribute : node.Attributes)
            {
                if (!Apply(*element, node, attribute, diagnostic)) { return nullptr; }
            }
            if (const Attribute* name = FindAttribute(node, "name"))
            {
                for (const auto& entry : document.Names)
                {
                    if (entry.first == name->Value)
                    {
                        (void)FailAttribute(diagnostic, *name, "name 重复");
                        return nullptr;
                    }
                }
                document.Names.push_back({name->Value, element.get()});
            }

            if (node.Type == "ScrollViewer")
            {
                if (!node.Children.empty())
                {
                    auto child = BuildNode(*node.Children[0], document, diagnostic);
                    if (child == nullptr) { return nullptr; }
                    static_cast<Graphics::Ui::ScrollViewer&>(*element).SetContent(
                        std::move(child));
                }
                return element;
            }
            for (const auto& childNode : node.Children)
            {
                auto child = BuildNode(*childNode, document, diagnostic);
                if (child == nullptr) { return nullptr; }
                element->AddChild(std::move(child));
            }
            return element;
        }

        static void AppendIndent(StringBuilder& builder, Int32 depth)
        {
            for (Int32 i = 0; i < depth * 4; ++i) { builder.Append(' '); }
        }

        static void AppendQuoted(StringBuilder& builder, StringView text)
        {
            builder.Append('"');
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                switch (text[i])
                {
                case '"': builder.Append("\\\""); break;
                case '\\': builder.Append("\\\\"); break;
                case '\n': builder.Append("\\n"); break;
                case '\t': builder.Append("\\t"); break;
                case '\r': builder.Append("\\r"); break;
                default: builder.Append(text[i]); break;
                }
            }
            builder.Append('"');
        }

        [[nodiscard]] static bool EmitAttributes(const Node& node, Int32 depth,
                                                 StringView variable,
                                                 StringBuilder& builder,
                                                 UiMarkupDiagnostic& diagnostic)
        {
            for (const Attribute& attribute : node.Attributes)
            {
                const StringView key(attribute.Key);
                if (key == "name" || key == "horizontal") { continue; }
                if (key == "text"
                    && (node.Type == "TextBlock" || node.Type == "Button"
                        || node.Type == "CheckBox"))
                {
                    continue;   // 已在构造函数里
                }
                AppendIndent(builder, depth);
                builder.Append(variable).Append("->");
                if (key == "width") { builder.Append("SetWidth("); }
                else if (key == "height") { builder.Append("SetHeight("); }
                else if (key == "visible") { builder.Append("SetVisibility("); }
                else if (key == "spacing") { builder.Append("SetSpacing("); }
                else if (key == "padding")
                {
                    builder.Append("SetPadding(ASL::Graphics::Ui::Thickness(");
                }
                else if (key == "borderThickness") { builder.Append("SetBorderThickness("); }
                else if (key == "fontScale") { builder.Append("SetFontScale("); }
                else if (key == "wrap") { builder.Append("SetWrap("); }
                else if (key == "enabled") { builder.Append("SetEnabled("); }
                else if (key == "checked") { builder.Append("SetIsChecked("); }
                else if (key == "text") { builder.Append("SetText("); }
                else if (key == "placeholder") { builder.Append("SetPlaceholder("); }
                else if (key == "value") { builder.Append("SetValue("); }
                else { return FailAttribute(diagnostic, attribute, "未知属性"); }

                if (key == "visible")
                {
                    builder.Append(attribute.Value == "true"
                        ? "ASL::Graphics::Ui::Visibility::Visible"
                        : "ASL::Graphics::Ui::Visibility::Collapsed");
                }
                else if (key == "wrap" || key == "enabled" || key == "checked")
                {
                    builder.Append(attribute.Value == "true" ? "true" : "false");
                }
                else if (key == "text" || key == "placeholder")
                {
                    builder.Append("ASL::String(");
                    AppendQuoted(builder, attribute.Value);
                    builder.Append(')');
                }
                else if (key == "padding")
                {
                    builder.Append(attribute.Value).Append(", ").Append(attribute.Value)
                        .Append(", ").Append(attribute.Value).Append(", ")
                        .Append(attribute.Value);
                    builder.Append("));\n");
                    continue;
                }
                else { builder.Append(attribute.Value); }
                builder.Append(");\n");
            }
            return true;
        }

        [[nodiscard]] static bool EmitNode(const Node& node, Int32 depth,
                                           StringBuilder& builder,
                                           std::vector<String>& usedNames,
                                           String& outVariable,
                                           UiMarkupDiagnostic& diagnostic,
                                           const String* forcedName = nullptr)
        {
            String variable;
            if (forcedName != nullptr) { variable = *forcedName; }
            else if (const Attribute* name = FindAttribute(node, "name"))
            {
                variable = name->Value;
            }
            else
            {
                char suffix[16];
                std::snprintf(suffix, sizeof(suffix), "%u",
                              static_cast<unsigned>(usedNames.size()));
                variable = String("node");
                variable.Append(suffix);
            }
            for (const String& used : usedNames)
            {
                if (used == variable)
                {
                    diagnostic.Message = String("生成变量名冲突");
                    diagnostic.Line = node.Line;
                    diagnostic.Column = node.Column;
                    return false;
                }
            }
            usedNames.push_back(variable);

            AppendIndent(builder, depth);
            builder.Append("auto ").Append(variable)
                .Append(" = std::make_unique<ASL::Graphics::Ui::").Append(node.Type);
            const Attribute* text = FindAttribute(node, "text");
            const Attribute* horizontal = FindAttribute(node, "horizontal");
            const bool isHorizontal = horizontal != nullptr && horizontal->Value == "true";
            if (node.Type == "StackPanel" && isHorizontal)
            {
                builder.Append(">(ASL::Graphics::Ui::Orientation::Horizontal);\n");
            }
            else if ((node.Type == "TextBlock" || node.Type == "Button"
                      || node.Type == "CheckBox") && text != nullptr)
            {
                builder.Append(">(ASL::String(");
                AppendQuoted(builder, text->Value);
                builder.Append("));\n");
            }
            else
            {
                builder.Append(">();\n");
            }
            if (!EmitAttributes(node, depth, variable, builder, diagnostic)) { return false; }

            for (const auto& child : node.Children)
            {
                String childVariable;
                if (!EmitNode(*child, depth + 1, builder, usedNames, childVariable,
                              diagnostic))
                {
                    return false;
                }
                AppendIndent(builder, depth);
                builder.Append(variable);
                if (node.Type == "ScrollViewer")
                {
                    builder.Append("->SetContent(std::move(").Append(childVariable)
                        .Append("));\n");
                }
                else
                {
                    builder.Append("->AddChild(std::move(").Append(childVariable)
                        .Append("));\n");
                }
            }
            outVariable = variable;
            return true;
        }

    public:
        /// <summary>解析并构建实时控件树。</summary>
        [[nodiscard]] static bool Build(StringView source, UiMarkupDocument& document,
                                        UiMarkupDiagnostic& diagnostic)
        {
            document = UiMarkupDocument{};
            diagnostic = UiMarkupDiagnostic{};
            Parser parser(source, diagnostic);
            std::unique_ptr<Node> root = parser.ParseDocument();
            if (root == nullptr) { return false; }
            if (!Validate(*root, diagnostic)) { return false; }
            document.Root = BuildNode(*root, document, diagnostic);
            return document.Root != nullptr;
        }

        /// <summary>解析并生成等价 C++ 初始化代码。</summary>
        [[nodiscard]] static bool GenerateCpp(StringView source, String& code,
                                              UiMarkupDiagnostic& diagnostic)
        {
            code = String();
            // 只解析一次：代码生成不需要实时控件树，避免 Build 后再解析一遍。
            Parser parser(source, diagnostic);
            std::unique_ptr<Node> root = parser.ParseDocument();
            if (root == nullptr) { return false; }
            std::vector<String> uniqueNames;
            if (!Validate(*root, diagnostic, &uniqueNames)) { return false; }

            StringBuilder builder;
            builder.Append("// Generated by ASL::CodeDom::UiMarkup\n");
            builder.Append("#include <memory>\n");
            builder.Append("#include \"ASL/Graphics/Ui/UiControls.h\"\n\n");
            builder.Append("std::unique_ptr<ASL::Graphics::Ui::UiElement> BuildUi()\n{\n");
            std::vector<String> usedNames;
            String rootVariable;
            const String forcedRoot("root");
            if (!EmitNode(*root, 1, builder, usedNames, rootVariable, diagnostic,
                          &forcedRoot))
            {
                return false;
            }
            builder.Append("    return root;\n}\n");
            code = builder.ToString();
            return true;
        }
    };
}  // namespace ASL::CodeDom
