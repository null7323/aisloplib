// ============================================================================
//  第 465 批：Fluent 预设与自动对比色
//  oracle：亮度/对比度公式、可读前景选择、Fluent 亮暗调色板、
//  主题/样式/XAML 三条路径都能自动选文字色。
// ============================================================================
#include "../ASL/Gui/GuiThemes.h"
#include "../ASL/Gui/GuiXaml.h"

static void TestRound465()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体465 / 亮度与对比度");
    {
        const auto white = Drawing::Color::FromArgb(0xFFFFFFFFu);
        const auto black = Drawing::Color::FromArgb(0xFF000000u);
        CHECK(GuiColorContrast::Luminance(white) > 0.99f);
        CHECK(GuiColorContrast::Luminance(black) < 0.01f);
        CHECK(GuiColorContrast::Ratio(white, black) > 20.0f);
        CHECK(GuiColorContrast::IsDark(black));
        CHECK(!GuiColorContrast::IsDark(white));

        // 白底自动配深字，黑底自动配白字
        const auto onWhite = GuiColorContrast::BestForeground(white);
        const auto onBlack = GuiColorContrast::BestForeground(black);
        CHECK(GuiColorContrast::IsDark(onWhite));
        CHECK(!GuiColorContrast::IsDark(onBlack));
        CHECK(GuiColorContrast::Ratio(onWhite, white) > 4.5f);
        CHECK(GuiColorContrast::Ratio(onBlack, black) > 4.5f);

        // 强调色背景（中蓝）应该配白字
        const auto accent = Drawing::Color::FromArgb(0xFF0078D4u);
        CHECK(!GuiColorContrast::IsDark(GuiColorContrast::BestForeground(accent)));

        // 已有前景对比不足时被替换
        CHECK(GuiColorContrast::IsDark(
            GuiColorContrast::EnsureContrast(white, white)));
        CHECK(GuiColorContrast::EnsureContrast(black, white) == black);
    }

    CHECK_SECTION("本体465 / Fluent 亮暗预设");
    {
        const GuiTheme dark = GuiTheme::FluentDark();
        const GuiTheme light = GuiTheme::FluentLight();
        const GuiTheme classic = GuiTheme::Dark();

        CHECK(dark.Palette.Window == Drawing::Color::FromArgb(0xFF202020u));
        CHECK(light.Palette.Window == Drawing::Color::FromArgb(0xFFF3F3F3u));
        CHECK(dark.Palette.Window != classic.Palette.Window);
        CHECK(dark.Palette.TextPrimary == Drawing::Color::FromArgb(0xFFFFFFFFu));
        CHECK(light.Palette.TextPrimary == Drawing::Color::FromArgb(0xFF1A1A1Au));
        CHECK(dark.Palette.Accent == light.Palette.Accent);

        // Fluent 的正文对比度必须达到 AA
        CHECK(GuiColorContrast::Ratio(light.Palette.TextPrimary, light.Palette.Window) > 4.5f);
        CHECK(GuiColorContrast::Ratio(dark.Palette.TextPrimary, dark.Palette.Window) > 4.5f);
        CHECK(GuiColorContrast::Ratio(light.Palette.TextSecondary, light.Palette.Window) > 3.0f);
    }

    CHECK_SECTION("本体465 / 预设切换与订阅");
    {
        ThemeController controller;
        CHECK(controller.Preset() == GuiThemePreset::Classic);
        Int32 changes = 0;
        const auto token = controller.AddThemeChangedHandler(
            [&changes](ThemeController&) { ++changes; });

        controller.SetPreset(GuiThemePreset::Fluent, false);
        CHECK(changes == 1);
        CHECK(controller.Preset() == GuiThemePreset::Fluent);
        CHECK(!controller.IsDarkTheme());
        CHECK(controller.Current().Palette.Window ==
              GuiTheme::FluentLight().Palette.Window);

        controller.SetPreset(GuiThemePreset::Fluent, false);   // 同状态不通知
        CHECK(changes == 1);

        controller.SetDark(true);                             // 保留 Fluent 预设
        CHECK(changes == 2);
        CHECK(controller.Preset() == GuiThemePreset::Fluent);
        CHECK(controller.Current().Palette.Window ==
              GuiTheme::FluentDark().Palette.Window);

        controller.SetPreset(GuiThemePreset::Classic, true);
        CHECK(changes == 3);
        CHECK(controller.Current().Palette.Window == GuiTheme::Dark().Palette.Window);
        controller.RemoveThemeChangedHandler(token);
    }

    CHECK_SECTION("本体465 / 主题应用自动选文字色");
    {
        // 亮色主题：窗口浅、文字必须深
        Border lightRoot;
        GuiTheme::FluentLight().Apply(lightRoot);
        auto* lightText = new TextBlock();
        lightText->Text = String("Light");
        lightRoot.AddChild(lightText);
        GuiTheme::FluentLight().Apply(lightRoot);
        CHECK(GuiColorContrast::IsDark(lightText->Foreground));

        Border darkRoot;
        GuiTheme::FluentDark().Apply(darkRoot);
        auto* darkText = new TextBlock();
        darkText->Text = String("Dark");
        darkRoot.AddChild(darkText);
        GuiTheme::FluentDark().Apply(darkRoot);
        CHECK(!GuiColorContrast::IsDark(darkText->Foreground));

        // 文本自己铺了深色卡片：文字应该转白，而不是沿用窗口的深字
        Border cardRoot;
        auto* cardText = new TextBlock();
        cardText->Background = Drawing::Color::FromArgb(0xFF101010u);
        cardRoot.AddChild(cardText);
        GuiTheme::FluentLight().Apply(cardRoot);
        CHECK(!GuiColorContrast::IsDark(cardText->Foreground));
    }

    CHECK_SECTION("本体465 / 样式与 XAML 自动选色");
    {
        StyleSetters setters;
        setters.Background = Drawing::Color::FromArgb(0xFFF0F0F0u);
        TextBlock element;
        setters.ApplyTo(element);
        CHECK(GuiColorContrast::IsDark(element.Foreground));

        // 显式前景优先
        StyleSetters explicitSet;
        explicitSet.Background = Drawing::Color::FromArgb(0xFF101010u);
        explicitSet.Foreground = Drawing::Color::FromArgb(0xFFFF0000u);
        TextBlock second;
        explicitSet.ApplyTo(second);
        CHECK(second.Foreground == Drawing::Color::FromArgb(0xFFFF0000u));

        XamlContext context;
        UiSurface surface(160, 80);
        CHECK(XamlLoader::Apply(String(
            "<Border Background=\"#FFF8F8F8\"><TextBlock Text=\"Hi\"/></Border>"),
                                surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<Border*>(surface.GetRoot());
        CHECK(root != nullptr);
        if (root != nullptr)
        {
            auto* text = dynamic_cast<TextBlock*>(root->GetChildAt(0));
            CHECK(text != nullptr);
            // 浅底：XAML 没写 Foreground，也要给出深色字
            if (text != nullptr) { CHECK(GuiColorContrast::IsDark(text->Foreground)); }
        }

        // 显式 Foreground 写在 Background 前面也要生效（属性顺序无关）
        XamlContext context2;
        UiSurface surface2(160, 80);
        CHECK(XamlLoader::Apply(String(
            "<TextBlock Foreground=\"#FF00FF00\" Background=\"#FFFFFFFF\" Text=\"X\"/>"),
                                surface2, context2));
        auto* text2 = dynamic_cast<TextBlock*>(surface2.GetRoot());
        CHECK(text2 != nullptr && text2->Foreground == Drawing::Color::FromArgb(0xFF00FF00u));
    }
}
