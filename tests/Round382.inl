// ============================================================================
//  第 382 批：GUI 主题 / 样式表 / 圆角渐变阴影
//  oracle：像素级检查圆角外角、渐变端点、描边与多层阴影；
//  样式检查主题默认值、选择器特异度与覆盖字段。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>
#include <vector>

static void TestRound382()
{
    using ASL::SizeType;
    using ASL::Imaging::Image;
    using namespace ASL::Gui;

    CHECK_SECTION("本体382 / 主题默认样式");
    {
        StackPanel root;
        auto* title = new TextBlock();
        title->Text = "Settings";
        auto* button = new Button();
        button->Text = "Apply";
        auto* textBox = new TextBox();
        textBox->Text = "value";
        auto* checkBox = new CheckBox();
        checkBox->Text = "Enable";
        auto* progress = new ProgressBar();
        progress->Value = 40.0;
        auto* slider = new Slider();
        slider->Value = 25.0;
        root.AddChild(title);
        root.AddChild(button);
        root.AddChild(textBox);
        root.AddChild(checkBox);
        root.AddChild(progress);
        root.AddChild(slider);

        const GuiTheme theme = GuiTheme::Dark();
        theme.Apply(root);
        CHECK(root.Background == theme.Palette.Window);
        CHECK(title->Foreground == theme.Palette.TextPrimary);
        CHECK(button->NormalBackground == theme.Palette.SurfaceAlt);
        CHECK(button->HoverBackground == theme.Palette.SurfaceHover);
        CHECK(button->PressedBackground == theme.Palette.AccentPressed);
        CHECK(button->BorderBrush == theme.Palette.Border);
        CHECK(button->CornerRadius == 6);
        CHECK(textBox->Background == theme.Palette.SurfaceAlt);
        CHECK(textBox->FocusBorder == theme.Palette.Accent);
        CHECK(textBox->CornerRadius == 4);
        CHECK(checkBox->CheckFill == theme.Palette.Accent);
        CHECK(progress->Fill == theme.Palette.Accent);
        CHECK(progress->TrackColor == theme.Palette.SurfaceHover);
        CHECK(slider->ThumbColor == theme.Palette.Accent);
        CHECK(slider->TrackColor == theme.Palette.Border);
    }

    CHECK_SECTION("本体382 / 样式表选择器与特异度");
    {
        StackPanel root;
        auto* title = new TextBlock();
        title->Text = "Title";
        title->StyleKey = "title";
        auto* muted = new TextBlock();
        muted->Text = "Muted";
        muted->Name = "status";
        auto* button = new Button();
        button->Text = "Go";
        button->StyleKey = "accent";
        root.AddChild(title);
        root.AddChild(muted);
        root.AddChild(button);

        const GuiTheme theme = GuiTheme::Light();
        theme.Apply(root);

        StyleSheet sheet;
        StyleRule typeRule;
        typeRule.Selector.Type = "TextBlock";
        typeRule.Setters.FontScale = 2;
        sheet.Add(typeRule);

        StyleRule keyRule;
        keyRule.Selector.Key = "title";
        keyRule.Setters.FontScale = 3;
        keyRule.Setters.Foreground = Drawing::Color::FromArgb(0xFF102030u);
        sheet.Add(keyRule);

        StyleRule nameRule;
        nameRule.Selector.Name = "status";
        nameRule.Setters.Foreground = theme.Palette.TextSecondary;
        sheet.Add(nameRule);

        StyleRule accentRule;
        accentRule.Selector.Key = "accent";
        accentRule.Setters.NormalBackground =
            Drawing::Color::FromArgb(0xFF7C3AEDu);
        accentRule.Setters.HoverBackground =
            Drawing::Color::FromArgb(0xFF8B5CF6u);
        accentRule.Setters.PressedBackground =
            Drawing::Color::FromArgb(0xFF6D28D9u);
        accentRule.Setters.Foreground = Drawing::Color::White;
        accentRule.Setters.CornerRadius = 10;
        sheet.Add(accentRule);

        CHECK(sheet.RuleCount() == 4);
        sheet.Apply(root);
        CHECK(title->FontScale == 3);
        CHECK(title->Foreground == Drawing::Color::FromArgb(0xFF102030u));
        CHECK(muted->FontScale == 2);
        CHECK(muted->Foreground == theme.Palette.TextSecondary);
        CHECK(button->NormalBackground
              == Drawing::Color::FromArgb(0xFF7C3AEDu));
        CHECK(button->Background
              == Drawing::Color::FromArgb(0xFF7C3AEDu));
        CHECK(button->HoverBackground
              == Drawing::Color::FromArgb(0xFF8B5CF6u));
        CHECK(button->Foreground == Drawing::Color::White);
        CHECK(button->CornerRadius == 10);
    }

    CHECK_SECTION("本体382 / 布局与类型名");
    {
        Button button;
        TextBlock text;
        TextBox box;
        CheckBox check;
        Slider slider;
        ProgressBar progress;
        StackPanel panel;
        Grid grid;
        Border border;
        CHECK(std::string(button.GetTypeName()) == "Button");
        CHECK(std::string(text.GetTypeName()) == "TextBlock");
        CHECK(std::string(box.GetTypeName()) == "TextBox");
        CHECK(std::string(check.GetTypeName()) == "CheckBox");
        CHECK(std::string(slider.GetTypeName()) == "Slider");
        CHECK(std::string(progress.GetTypeName()) == "ProgressBar");
        CHECK(std::string(panel.GetTypeName()) == "StackPanel");
        CHECK(std::string(grid.GetTypeName()) == "Grid");
        CHECK(std::string(border.GetTypeName()) == "Border");

        StyleSetters setters;
        setters.HasWidth = true;
        setters.Width = 240;
        setters.HasHeight = true;
        setters.Height = 120;
        setters.HasPadding = true;
        setters.Padding = UiThickness(8, 6, 8, 6);
        setters.CornerRadius = 12;
        setters.ApplyTo(button);
        CHECK(button.DesiredWidth == 240);
        CHECK(button.DesiredHeight == 120);
        CHECK(button.Padding.Left == 8 && button.Padding.Bottom == 6);
        CHECK(button.CornerRadius == 12);
    }

    CHECK_SECTION("本体382 / 圆角渐变与阴影像素");
    {
        Image<UInt32> frame(32, 32, 0xFF202020u);
        RenderContext context(frame);
        context.FillSoftShadow(UiRect(8, 6, 14, 12),
                               Drawing::Color::FromArgb(0x80000000u), 3, 2, 3);
        CHECK(frame.Row(0)[0] == 0xFF202020u);
        CHECK(frame.Row(23)[15] != 0xFF202020u);
        CHECK(frame.Row(23)[15] < 0xFF202020u);

        Image<UInt32> gradient(20, 20, 0xFF000000u);
        RenderContext gradientContext(gradient);
        gradientContext.FillRoundedVerticalGradient(
            UiRect(2, 2, 16, 16), Drawing::Color::Red,
            Drawing::Color::Blue, 6);
        const UInt32 top = gradient.Row(2)[9];
        const UInt32 bottom = gradient.Row(17)[9];
        CHECK(((top >> 16) & 0xFFu) > 200u);
        CHECK(((bottom) & 0xFFu) > 200u);
        CHECK(gradient.Row(2)[2] == 0xFF000000u);

        Image<UInt32> outline(20, 20, 0xFF000000u);
        RenderContext outlineContext(outline);
        outlineContext.DrawRoundedRectangleOutline(
            UiRect(2, 2, 16, 16), Drawing::Color::White, 6, 2);
        CHECK(outline.Row(2)[9] == 0xFFFFFFFFu);
        CHECK(outline.Row(10)[2] == 0xFFFFFFFFu);
        CHECK(outline.Row(10)[9] == 0xFF000000u);
        CHECK(outline.Row(2)[2] == 0xFF000000u);
    }

    CHECK_SECTION("本体382 / 元素渲染与自定义样式");
    {
        UiSurface surface(48, 36);
        auto* root = new Border();
        root->Background = Drawing::Color::FromArgb(0xFF3366CCu);
        root->CornerRadius = 12;
        root->BorderBrush = Drawing::Color::White;
        root->BorderThickness = 2;
        surface.SetRoot(root);
        surface.Render();
        auto& frame = surface.Frame();
        CHECK(frame.Row(18)[24] == 0xFF3366CCu);
        CHECK(frame.Row(0)[0] != 0xFF3366CCu);
        CHECK(frame.Row(0)[24] == 0xFFFFFFFFu);
        CHECK(frame.Row(18)[0] == 0xFFFFFFFFu);

        UiSurface gradientSurface(24, 24);
        auto* gradientRoot = new Border();
        gradientRoot->SetGradient(Drawing::Color::FromArgb(0xFFDD2222u),
                                  Drawing::Color::FromArgb(0xFF2222DDu));
        gradientSurface.SetRoot(gradientRoot);
        gradientSurface.Render();
        auto& gradientFrame = gradientSurface.Frame();
        CHECK(((gradientFrame.Row(0)[12] >> 16) & 0xFFu)
              > ((gradientFrame.Row(0)[12]) & 0xFFu));
        CHECK(((gradientFrame.Row(23)[12]) & 0xFFu)
              > ((gradientFrame.Row(23)[12] >> 16) & 0xFFu));

        UiSurface shadowSurface(40, 40);
        auto* panel = new StackPanel();
        auto* card = new Border();
        card->DesiredWidth = 16;
        card->DesiredHeight = 10;
        card->Margin = UiThickness(10, 10, 0, 0);
        card->Background = Drawing::Color::FromArgb(0xFF444444u);
        card->SetShadow(Drawing::Color::FromArgb(0x80000000u), 2, 2, 4);
        panel->AddChild(card);
        shadowSurface.SetRoot(panel);
        shadowSurface.Render();
        auto& shadowFrame = shadowSurface.Frame();
        CHECK(shadowFrame.Row(20)[28] < 0xFF202020u);
        CHECK(shadowFrame.Row(10)[10] == 0xFF444444u);
    }

    CHECK_SECTION("本体382 / 强调色主题");
    {
        const GuiTheme purple =
            GuiTheme::WithAccent(Drawing::Color::FromArgb(0xFF7C3AEDu));
        CHECK(purple.Palette.Accent == Drawing::Color::FromArgb(0xFF7C3AEDu));
        CHECK(purple.Palette.AccentHover != purple.Palette.Accent);
        CHECK(purple.Palette.AccentPressed != purple.Palette.Accent);
        CHECK(purple.Palette.Window
              == GuiTheme::Light().Palette.Window);
        CHECK(purple.Palette.Surface
              == GuiTheme::Light().Palette.Surface);
    }
}

