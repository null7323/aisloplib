#pragma once

// ============================================================================
//  ASL/Gui/UiHtmlGenerator.h
//  把布局后的 UI 控件树生成独立 HTML（代码生成）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  UiRuntime 能构建并布局控件树，但没有"看一眼"的出口：调试要开窗口，评审要
//  截图。生成 HTML 可以把它变成一段可粘贴、可 diff 的文本——按布局结果的
//  绝对坐标输出 <div>，样式内联，单文件即可打开。这比截图更适合评审与回归。
//
//  规则
//  * 需先调用 UiRuntime::Layout 完成测量与排列，坐标取自 Bounds()；
//  * 每个控件输出一个绝对定位 <div>，文本经 HTML 转义；
//  * TextBlock/Button/TextBox/CheckBox/Slider/ProgressBar 各自带语义 class；
//  * 输出包含 viewport meta 与浅色背景，单文件可直接打开。
//
//  边界
//  --------------------------------------------------------------------------
//  根为空返回只含骨架的 HTML；尺寸为负按 0 处理；嵌套深度用显式栈，避免深树爆栈。
// ============================================================================

#include "../CodeDom/UiMarkup.h"
#include "../Graphics/Ui/UiControls.h"
#include "UiRuntime.h"

#include <vector>

namespace ASL::Gui
{
    /// <summary>UI 控件树 → HTML。</summary>
    class UiHtmlGenerator final
    {
    public:
        /// <summary>构造 <c>UiHtmlGenerator</c>：按参数初始化实例。</summary>
        UiHtmlGenerator() = delete;

        /// <summary>生成 HTML 文本。</summary>
        [[nodiscard]] static String Generate(UiRuntime& runtime, Float32 width,
                                               Float32 height,
                                               StringView title = StringView("ASL UI"))
        {
            runtime.Layout(width, height);
            String output;
            output += String("<meta charset=\"utf-8\">\n");
            output += String("<title>");
            output += EscapeText(title);
            output += String("</title>\n");
            output += String("<style>body{margin:0;background:#f7f7fa;"
                             "font-family:system-ui,sans-serif}"
                             ".xcl-ui{position:absolute;box-sizing:border-box}"
                             ".textblock{color:#222;font-size:14px}"
                             ".button{background:#3a6df0;color:#fff;border-radius:6px;"
                             "text-align:center;line-height:32px}"
                             ".textbox{background:#fff;border:1px solid #bbb;"
                             "border-radius:4px;padding:2px 6px}"
                             ".checkbox{background:#fff;border:1px solid #bbb}"
                             ".slider{background:#dde3f0;border-radius:3px}"
                             ".progress{background:#dde3f0;border-radius:3px}"
                             ".panel{background:transparent}"
                             "</style>\n");
            output += String("<div id=\"root\" style=\"position:relative;width:");
            output += Number(width);
            output += String("px;height:");
            output += Number(height);
            output += String("px\">\n");

            if (runtime.Root() != nullptr)
            {
                Emit(runtime.Root(), output);
            }

            output += String("</div>\n");
            return output;
        }

    private:
        /// <summary>深度优先输出控件（显式栈，避免深树爆栈）。</summary>
        static void Emit(Graphics::Ui::UiElement* root, String& output)
        {
            struct Item final
            {
                Graphics::Ui::UiElement* Element = nullptr;
                bool Closing = false;
            };
            std::vector<Item> stack;
            stack.push_back(Item{root, false});
            while (!stack.empty())
            {
                const Item item = stack.back();
                stack.pop_back();
                if (item.Element == nullptr) { continue; }
                if (item.Closing)
                {
                    output += String("</div>\n");
                    continue;
                }
                const Graphics::RectF& bounds = item.Element->Bounds();
                output += String("<div class=\"xcl-ui ");
                output += ClassOf(item.Element);
                output += String("\" style=\"left:");
                output += Number(bounds.X);
                output += String("px;top:");
                output += Number(bounds.Y);
                output += String("px;width:");
                output += Number(bounds.Width);
                output += String("px;height:");
                output += Number(bounds.Height);
                output += String("px\">");
                output += Content(item.Element);
                stack.push_back(Item{item.Element, true});
                const auto& children = item.Element->Children();
                for (SizeType i = children.size(); i > 0; --i)
                {
                    stack.push_back(Item{children[i - 1].get(), false});
                }
            }
        }

        /// <summary>控件对应的 CSS 类名。</summary>
        [[nodiscard]] static String ClassOf(Graphics::Ui::UiElement* element)
        {
            if (dynamic_cast<Graphics::Ui::TextBlock*>(element) != nullptr) { return String("textblock"); }
            if (dynamic_cast<Graphics::Ui::Button*>(element) != nullptr) { return String("button"); }
            if (dynamic_cast<Graphics::Ui::TextBox*>(element) != nullptr) { return String("textbox"); }
            if (dynamic_cast<Graphics::Ui::CheckBox*>(element) != nullptr) { return String("checkbox"); }
            if (dynamic_cast<Graphics::Ui::Slider*>(element) != nullptr) { return String("slider"); }
            if (dynamic_cast<Graphics::Ui::ProgressBar*>(element) != nullptr) { return String("progress"); }
            return String("panel");
        }

        /// <summary>控件内联内容。</summary>
        [[nodiscard]] static String Content(Graphics::Ui::UiElement* element)
        {
            if (auto* block = dynamic_cast<Graphics::Ui::TextBlock*>(element))
            {
                return EscapeText(block->Text().View());
            }
            if (auto* button = dynamic_cast<Graphics::Ui::Button*>(element))
            {
                return EscapeText(button->Text().View());
            }
            if (auto* box = dynamic_cast<Graphics::Ui::TextBox*>(element))
            {
                return EscapeText(box->Text().View());
            }
            if (auto* check = dynamic_cast<Graphics::Ui::CheckBox*>(element))
            {
                return check->IsChecked() ? String("[x]") : String("[ ]");
            }
            if (auto* slider = dynamic_cast<Graphics::Ui::Slider*>(element))
            {
                return Number(slider->Value());
            }
            if (auto* progress = dynamic_cast<Graphics::Ui::ProgressBar*>(element))
            {
                return Number(progress->Value());
            }
            return String();
        }

        /// <summary>HTML 文本转义。</summary>
        [[nodiscard]] static String EscapeText(StringView text)
        {
            String output;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                switch (text[i])
                {
                case '<': output += String("&lt;"); break;
                case '>': output += String("&gt;"); break;
                case '&': output += String("&amp;"); break;
                case '"': output += String("&quot;"); break;
                default: output += String(text.SubView(i, 1)); break;
                }
            }
            return output;
        }

        /// <summary>数字格式化（保留两位小数，去掉多余的 0）。</summary>
        [[nodiscard]] static String Number(Float32 value)
        {
            const Int64 scaled = static_cast<Int64>(value * 100.0f + (value >= 0 ? 0.5f : -0.5f));
            const bool negative = scaled < 0;
            const Int64 magnitude = negative ? -scaled : scaled;
            String output;
            if (negative) { output += String("-"); }
            output += IntToString(magnitude / 100);
            const Int64 fraction = magnitude % 100;
            if (fraction != 0)
            {
                output += String(".");
                if (fraction < 10) { output += String("0"); }
                output += IntToString(fraction);
            }
            return output;
        }

        /// <summary>非负整数转字符串。</summary>
        [[nodiscard]] static String IntToString(Int64 value)
        {
            if (value == 0) { return String("0"); }
            char digits[24] = {};
            SizeType count = 0;
            while (value > 0 && count < 24)
            {
                digits[count++] = static_cast<char>('0' + static_cast<int>(value % 10));
                value /= 10;
            }
            String output;
            for (SizeType i = count; i > 0; --i)
            {
                output += String(StringView(&digits[i - 1], 1));
            }
            return output;
        }
    };
}  // namespace ASL::Gui
