// ============================================================================
//  第 389 批：强调色派生、主题过渡动画与主题管理器
//  oracle：派生色通道关系、过渡中点通道值、零时长直达、中途改道、
//  注册表覆盖与主题+样式表应用顺序。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound389()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体389 / 强调色派生");
    {
        const Drawing::Color base = Drawing::Color::FromArgb(0xFF4F8CFFu);
        const AccentPalette palette = AccentPalette::From(base);
        CHECK(palette.Base == base);
        CHECK(palette.Hover.R > base.R);
        CHECK(palette.Hover.G > base.G);
        CHECK(palette.Hover.B >= base.B);
        CHECK(palette.Pressed.R < base.R);
        CHECK(palette.Pressed.G < base.G);
        CHECK(palette.Soft.A == 0x33);
        CHECK(palette.Soft.R == base.R);
        CHECK(palette.Soft.G == base.G);
        CHECK(palette.Soft.B == base.B);
        CHECK(palette.OnAccent == Drawing::Color::White);

        const AccentPalette warm =
            AccentPalette::From(Drawing::Color::FromArgb(0xFFFFD400u));
        CHECK(warm.OnAccent == Drawing::Color::Black);
        CHECK(warm.Base == Drawing::Color::FromArgb(0xFFFFD400u));
    }

    CHECK_SECTION("本体389 / 主题过渡");
    {
        AnimatedTheme animation;
        animation.Easing = EaseLinear;
        const GuiTheme dark = GuiTheme::Dark();
        const GuiTheme light = GuiTheme::Light();
        CHECK(animation.Sample().Palette.Window == dark.Palette.Window);
        CHECK(!animation.IsAnimating());

        animation.TransitionTo(light, 1.0);
        CHECK(animation.IsAnimating());
        CHECK(animation.Progress() == 0.0f);
        CHECK(animation.Sample().Palette.Window == dark.Palette.Window);

        animation.Advance(0.5);
        CHECK(animation.IsAnimating());
        CHECK(animation.Progress() > 0.49f && animation.Progress() < 0.51f);
        const GuiTheme middle = animation.Sample();
        CHECK(middle.Palette.Window.R == 0x89);
        CHECK(middle.Palette.Window.G == 0x89);
        CHECK(middle.Palette.Window.B == 0x89);
        CHECK(middle.Palette.Accent.R == 40);
        CHECK(middle.Palette.Accent.G == 130);
        CHECK(middle.Palette.Accent.B == 235);

        animation.Advance(1.0);
        CHECK(!animation.IsAnimating());
        CHECK(animation.Progress() == 1.0f);
        CHECK(animation.Sample().Palette.Window == light.Palette.Window);
        CHECK(animation.Target().Palette.Accent == light.Palette.Accent);

        AnimatedTheme instant;
        instant.Easing = EaseLinear;
        instant.TransitionTo(light, 0.0);
        CHECK(!instant.IsAnimating());
        CHECK(instant.Sample().Palette.Window == light.Palette.Window);

        // 中途改道：新起点应等于改道瞬间的取样值
        AnimatedTheme redirect;
        redirect.Easing = EaseLinear;
        redirect.TransitionTo(light, 1.0);
        redirect.Advance(0.5);
        const Drawing::Color snapshot = redirect.Sample().Palette.Window;
        GuiTheme custom = GuiTheme::Dark();
        custom.Palette.Window = Drawing::Color::Black;
        redirect.TransitionTo(custom, 0.5);
        CHECK(redirect.Sample().Palette.Window == snapshot);
        redirect.Advance(0.5);
        CHECK(redirect.Sample().Palette.Window == Drawing::Color::Black);
        CHECK(!redirect.IsAnimating());

        AnimatedTheme immediate;
        immediate.SetImmediate(light);
        CHECK(!immediate.IsAnimating());
        CHECK(immediate.Sample().Palette.Window == light.Palette.Window);
        immediate.Advance(1.0);
        CHECK(immediate.Sample().Palette.Window == light.Palette.Window);
    }

    CHECK_SECTION("本体389 / 主题管理器");
    {
        ThemeManager manager;
        CHECK(manager.ThemeCount() == 2);
        CHECK(manager.Has(String("Dark")));
        CHECK(manager.Has(String("Light")));
        CHECK(!manager.Has(String("Ocean")));
        CHECK(manager.CurrentThemeName() == String("Dark"));
        CHECK(manager.CurrentTheme().Palette.Window
              == GuiTheme::Dark().Palette.Window);

        CHECK(manager.SetTheme(String("Light")));
        CHECK(manager.CurrentThemeName() == String("Light"));
        CHECK(manager.CurrentTheme().Palette.Window
              == GuiTheme::Light().Palette.Window);
        CHECK(!manager.SetTheme(String("Missing")));
        CHECK(manager.CurrentThemeName() == String("Light"));

        GuiTheme ocean = GuiTheme::Light();
        ocean.Palette.Accent = Drawing::Color::FromArgb(0xFF00897Bu);
        manager.Register(String("Ocean"), ocean);
        CHECK(manager.ThemeCount() == 3);
        CHECK(manager.Has(String("Ocean")));
        CHECK(manager.SetTheme(String("Ocean")));
        CHECK(manager.CurrentTheme().Palette.Accent
              == Drawing::Color::FromArgb(0xFF00897Bu));

        GuiTheme oceanDark = ocean;
        oceanDark.Palette.Accent = Drawing::Color::FromArgb(0xFFFF8800u);
        manager.Register(String("Ocean"), oceanDark);
        CHECK(manager.ThemeCount() == 3);
        CHECK(manager.SetTheme(String("Ocean")));
        CHECK(manager.CurrentTheme().Palette.Accent
              == Drawing::Color::FromArgb(0xFFFF8800u));

        StackPanel root;
        auto* title = new TextBlock();
        title->Text = String("Hello");
        title->StyleKey = String("accent");
        root.AddChild(title);
        manager.SetTheme(String("Light"));
        manager.Apply(root);
        CHECK(root.Background == GuiTheme::Light().Palette.Window);
        CHECK(title->Foreground == GuiTheme::Light().Palette.TextPrimary);

        StyleSheet sheet;
        StyleRule rule;
        rule.Selector.Key = String("accent");
        rule.Setters.Foreground = Drawing::Color::FromArgb(0xFFAA0000u);
        sheet.Add(rule);
        manager.ApplyStyled(root, sheet);
        CHECK(title->Foreground == Drawing::Color::FromArgb(0xFFAA0000u));
        CHECK(root.Background == GuiTheme::Light().Palette.Window);

        SegmentedControl segmented;
        segmented.Segments = {String("A"), String("B")};
        Switch toggle;
        RatingControl rating;
        manager.SetTheme(String("Light"));
        manager.Apply(segmented);
        manager.Apply(toggle);
        manager.Apply(rating);
        CHECK(segmented.BackgroundColor
              == GuiTheme::Light().Palette.SurfaceAlt);
        CHECK(segmented.BorderColor == GuiTheme::Light().Palette.Border);
        CHECK(segmented.HoverBackground
              == GuiTheme::Light().Palette.SurfaceHover);
        CHECK(segmented.SelectedBackground
              == GuiTheme::Light().Palette.Accent);
        CHECK(toggle.OffColor == GuiTheme::Light().Palette.Border);
        CHECK(toggle.OnColor == GuiTheme::Light().Palette.Accent);
        CHECK(rating.EmptyColor == GuiTheme::Light().Palette.Border);
        CHECK(rating.StarColor == GuiTheme::Light().Palette.Accent);
    }
}
