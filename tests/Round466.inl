// ============================================================================
//  第 466 批：亮暗双套样式集
//  oracle：两套样式表分离、随主题自动切换、来回切换不残留、
//  应用通知与解绑。
// ============================================================================
#include "../ASL/Gui/GuiThemes.h"

static void TestRound466()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体466 / 两套样式分离");
    {
        ThemeStyleSet set;
        CHECK(set.RuleCount() == 0);
        CHECK(&set.For(true) != &set.For(false));

        StyleRule darkRule;
        darkRule.Selector.Type = String("TextBlock");
        darkRule.Setters.Background = Drawing::Color::FromArgb(0xFF101010u);
        set.AddRule(true, darkRule);

        StyleRule lightRule;
        lightRule.Selector.Type = String("TextBlock");
        lightRule.Setters.Background = Drawing::Color::FromArgb(0xFFF0F0F0u);
        set.AddRule(false, lightRule);

        CHECK(set.RuleCount() == 2);
        CHECK(set.DarkStyles.RuleCount() == 1);
        CHECK(set.LightStyles.RuleCount() == 1);
        set.Clear();
        CHECK(set.RuleCount() == 0);
    }

    CHECK_SECTION("本体466 / 手动应用");
    {
        ThemeStyleSet set;
        StyleRule darkRule;
        darkRule.Selector.Type = String("TextBlock");
        darkRule.Setters.Background = Drawing::Color::FromArgb(0xFF101010u);
        set.AddRule(true, darkRule);

        ThemeController controller;
        controller.SetPreset(GuiThemePreset::Fluent, true);
        Border root;
        auto* text = new TextBlock();
        root.AddChild(text);

        set.Apply(controller, root);
        CHECK(root.Background == GuiTheme::FluentDark().Palette.Window);
        CHECK(text->Background == Drawing::Color::FromArgb(0xFF101010u));
        CHECK(!GuiColorContrast::IsDark(text->Foreground));
    }

    CHECK_SECTION("本体466 / 跟随主题自动切换且不残留");
    {
        ThemeStyleSet set;
        StyleRule darkRule;
        darkRule.Selector.Type = String("TextBlock");
        darkRule.Setters.Background = Drawing::Color::FromArgb(0xFF101010u);
        darkRule.Setters.CornerRadius = 9;
        set.AddRule(true, darkRule);

        ThemeController controller;
        controller.SetPreset(GuiThemePreset::Fluent, true);
        Border root;
        auto* text = new TextBlock();
        root.AddChild(text);

        Int32 applied = 0;
        const auto appliedToken = set.AddAppliedHandler(
            [&applied](ThemeStyleSet&, bool) { ++applied; });
        const auto token = set.Bind(controller, root);
        CHECK(applied == 0);                        // Bind 只应用，不算「变化回放」
        CHECK(text->Background == Drawing::Color::FromArgb(0xFF101010u));
        CHECK(text->CornerRadius == 9);

        controller.SetDark(false);                  // 暗 → 亮：主题重置 + 亮色样式
        CHECK(applied == 1);
        CHECK(root.Background == GuiTheme::FluentLight().Palette.Window);
        CHECK(text->Background != Drawing::Color::FromArgb(0xFF101010u));
        CHECK(text->CornerRadius == 0);
        CHECK(GuiColorContrast::IsDark(text->Foreground));

        controller.SetDark(true);                   // 亮 → 暗：暗色样式回来
        CHECK(applied == 2);
        CHECK(text->Background == Drawing::Color::FromArgb(0xFF101010u));
        CHECK(text->CornerRadius == 9);

        set.Unbind();
        controller.SetDark(false);                  // 解绑后不再改这棵树
        CHECK(applied == 2);
        CHECK(text->Background == Drawing::Color::FromArgb(0xFF101010u));

        set.RemoveAppliedHandler(appliedToken);
        controller.RemoveThemeChangedHandler(token);
    }

    CHECK_SECTION("本体466 / 与 StyleKey 选择器配合");
    {
        ThemeStyleSet set;
        StyleRule primary;
        primary.Selector.Key = String("Primary");
        primary.Setters.Background = Drawing::Color::FromArgb(0xFF0078D4u);
        set.AddRule(false, primary);
        set.AddRule(true, primary);

        ThemeController controller;
        controller.SetPreset(GuiThemePreset::Fluent, false);
        Border root;
        auto* primaryButton = new Button();
        primaryButton->StyleKey = String("Primary");
        auto* plainButton = new Button();
        root.AddChild(primaryButton);
        root.AddChild(plainButton);

        set.Apply(controller, root);
        CHECK(primaryButton->Background == Drawing::Color::FromArgb(0xFF0078D4u));
        CHECK(plainButton->Background != Drawing::Color::FromArgb(0xFF0078D4u));
        // 强调色底自动配白字
        CHECK(!GuiColorContrast::IsDark(primaryButton->Foreground));
    }
}
