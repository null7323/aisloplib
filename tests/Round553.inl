// ============================================================================
//  第 553 批：图标按钮的主题与前景色联动
//  oracle：Button::ApplyThemeForeground 虚函数、GuiColorApply 对 IconButton
//  同时写 Foreground/IconForeground、GuiTheme 的 IconButton 分支样式。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiWidgets.h"
#include "../ASL/Gui/GuiThemes.h"

static void TestRound553()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体553 / 前景色联动");
    {
        IconButton iconButton;
        CHECK(GuiColorApply::Foreground(iconButton,
                                        Drawing::Color::FromArgb(0xFFFF0000u)));
        CHECK(iconButton.Foreground.ToArgb() == 0xFFFF0000u);
        CHECK(iconButton.IconForeground.ToArgb() == 0xFFFF0000u);

        Button plain;
        CHECK(GuiColorApply::Foreground(plain,
                                        Drawing::Color::FromArgb(0xFF00FF00u)));
        CHECK(plain.Foreground.ToArgb() == 0xFF00FF00u);

        // 直接调用虚函数同样生效
        IconButton other;
        other.ApplyThemeForeground(Drawing::Color::FromArgb(0xFF0000FFu));
        CHECK(other.Foreground.ToArgb() == 0xFF0000FFu);
        CHECK(other.IconForeground.ToArgb() == 0xFF0000FFu);
    }

    CHECK_SECTION("本体553 / 主题样式");
    {
        const GuiTheme theme = GuiTheme::Light();
        auto* panel = new StackPanel();
        auto* iconButton = new IconButton();
        iconButton->Kind = GuiIconKind::Refresh;
        auto* button = new Button();
        button->SetText(String("Run"));
        auto* text = new TextBlock();
        text->Text = String("Title");
        panel->AddChild(iconButton);
        panel->AddChild(button);
        panel->AddChild(text);

        theme.Apply(*panel);

        CHECK(iconButton->NormalBackground.ToArgb() ==
              theme.Palette.SurfaceAlt.ToArgb());
        CHECK(iconButton->HoverBackground.ToArgb() ==
              theme.Palette.SurfaceHover.ToArgb());
        CHECK(iconButton->PressedBackground.ToArgb() ==
              theme.Palette.AccentPressed.ToArgb());
        CHECK(iconButton->ButtonBorder.ToArgb() == theme.Palette.Border.ToArgb());
        CHECK(iconButton->BorderBrush.ToArgb() == theme.Palette.Border.ToArgb());
        CHECK(iconButton->BorderThickness == 1);
        CHECK(iconButton->CornerRadius == 6);
        CHECK(iconButton->Padding.Left == 4);
        CHECK(iconButton->Padding.Top == 4);
        CHECK(iconButton->Padding.Right == 4);
        CHECK(iconButton->Padding.Bottom == 4);

        const Drawing::Color expected = GuiColorContrast::EnsureContrast(
            theme.Palette.TextPrimary, theme.Palette.SurfaceAlt);
        CHECK(iconButton->Foreground.ToArgb() == expected.ToArgb());
        CHECK(iconButton->IconForeground.ToArgb() == expected.ToArgb());

        // 普通按钮保持原样式
        CHECK(button->NormalBackground.ToArgb() == theme.Palette.SurfaceAlt.ToArgb());
        CHECK(button->CornerRadius == 6);
        CHECK(button->Padding.Left == 10);
        CHECK(button->Padding.Top == 5);

        // 文本块按自身背景（默认窗口色）取对比色
        CHECK(text->Foreground.ToArgb() ==
              GuiColorContrast::EnsureContrast(theme.Palette.TextPrimary,
                                               theme.Palette.Window).ToArgb());
    }

    CHECK_SECTION("本体553 / 主题覆盖显式图标色");
    {
        const GuiTheme theme = GuiTheme::FluentDark();
        IconButton button;
        button.IconForeground = Drawing::Color::FromArgb(0xFFFF0000u);
        theme.Apply(button);
        const Drawing::Color expected = GuiColorContrast::EnsureContrast(
            theme.Palette.TextPrimary, theme.Palette.SurfaceAlt);
        CHECK(button.IconForeground.ToArgb() == expected.ToArgb());
        CHECK(button.IconForeground.ToArgb() != 0xFFFF0000u);
    }
}
