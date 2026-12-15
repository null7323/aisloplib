// ============================================================================
//  第 467 批：XAML 外链样式与双主题
//  oracle：StyleSheet Source 外链、Styles Theme 内联双套、错误处理、
//  切换主题后样式自动换装。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

#include <cstdio>

static void TestRound467()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体467 / 外链样式文件");
    {
        const String path("build/test_round467_styles.xaml");
        CHECK(IO::File::WriteAllText(path, String(
            "<StyleSheet>"
            "  <Styles Theme=\"Dark\">"
            "    <Style TargetType=\"Button\" StyleKey=\"Primary\">"
            "      <Setter Property=\"Background\" Value=\"#FF005A9E\"/>"
            "      <Setter Property=\"CornerRadius\" Value=\"8\"/>"
            "    </Style>"
            "  </Styles>"
            "  <Styles Theme=\"Light\">"
            "    <Style TargetType=\"Button\" StyleKey=\"Primary\">"
            "      <Setter Property=\"Background\" Value=\"#FF0078D4\"/>"
            "      <Setter Property=\"CornerRadius\" Value=\"8\"/>"
            "    </Style>"
            "  </Styles>"
            "</StyleSheet>")));

        ThemeStyleSet themeStyles;
        XamlContext context;
        context.ThemeStyles = &themeStyles;
        context.BasePath = String("build");
        UiSurface surface(200, 100);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><StyleSheet Source=\"test_round467_styles.xaml\"/>"
            "<Button Content=\"OK\" StyleKey=\"Primary\"/></StackPanel>"),
                                surface, context));
        CHECK(!context.HasErrors());
        CHECK(themeStyles.RuleCount() == 2);
        CHECK(themeStyles.DarkStyles.RuleCount() == 1);
        CHECK(themeStyles.LightStyles.RuleCount() == 1);
        std::remove(path.CStr());
    }

    CHECK_SECTION("本体467 / BasePath 解析");
    {
        const String path("build/test_round467_base.xaml");
        CHECK(IO::File::WriteAllText(path, String(
            "<Styles Theme=\"Dark\">"
            "  <Style TargetType=\"TextBlock\">"
            "    <Setter Property=\"Background\" Value=\"#FF101010\"/>"
            "  </Style>"
            "</Styles>")));

        ThemeStyleSet themeStyles;
        XamlContext context;
        context.ThemeStyles = &themeStyles;
        context.BasePath = String("build");
        UiSurface surface(120, 60);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><StyleSheet Source=\"test_round467_base.xaml\"/></StackPanel>"),
                                surface, context));
        CHECK(!context.HasErrors());
        CHECK(themeStyles.DarkStyles.RuleCount() == 1);
        std::remove(path.CStr());
    }

    CHECK_SECTION("本体467 / 内联双主题样式");
    {
        ThemeStyleSet themeStyles;
        XamlContext context;
        context.ThemeStyles = &themeStyles;
        UiSurface surface(240, 120);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Styles Theme=\"Dark\">"
            "    <Style TargetType=\"Button\" StyleKey=\"Primary\">"
            "      <Setter Property=\"Background\" Value=\"#FF005A9E\"/>"
            "    </Style>"
            "  </Styles>"
            "  <Styles Theme=\"Light\">"
            "    <Style TargetType=\"Button\" StyleKey=\"Primary\">"
            "      <Setter Property=\"Background\" Value=\"#FF0078D4\"/>"
            "    </Style>"
            "  </Styles>"
            "  <Button Content=\"Save\" StyleKey=\"Primary\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        CHECK(themeStyles.RuleCount() == 2);

        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 1);
        auto* button = root != nullptr ? dynamic_cast<Button*>(root->GetChildAt(0)) : nullptr;
        CHECK(button != nullptr);
        if (root == nullptr || button == nullptr) { return; }

        ThemeController controller;
        controller.SetPreset(GuiThemePreset::Fluent, true);
        const auto token = themeStyles.Bind(controller, *root);
        CHECK(button->Background == Drawing::Color::FromArgb(0xFF005A9Eu));

        controller.SetDark(false);
        CHECK(button->Background == Drawing::Color::FromArgb(0xFF0078D4u));
        controller.SetDark(true);
        CHECK(button->Background == Drawing::Color::FromArgb(0xFF005A9Eu));
        controller.RemoveThemeChangedHandler(token);
    }

    CHECK_SECTION("本体467 / 外链错误处理");
    {
        ThemeStyleSet themeStyles;
        XamlContext context;
        context.ThemeStyles = &themeStyles;
        context.BasePath = String("build");
        UiSurface surface(120, 60);
        CHECK(!XamlLoader::Apply(String(
            "<StackPanel><StyleSheet Source=\"no_such_styles.xaml\"/></StackPanel>"),
                                surface, context));
        CHECK(context.HasErrors());

        XamlContext noTheme;
        noTheme.Styles = new StyleSheet();
        UiSurface surface2(120, 60);
        CHECK(!XamlLoader::Apply(String(
            "<StackPanel><Styles Theme=\"Dark\"/></StackPanel>"), surface2, noTheme));
        CHECK(noTheme.HasErrors());
        delete noTheme.Styles;
    }
}
