// ============================================================================
//  第 463 批：XAML 样式、资源与事件联动
//  oracle：ResourceDictionary/Style/Setter 解析、StaticResource 与 DynamicResource、
//  Click 事件注册表绑定、错误收集。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound463()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体463 / 资源字典与样式");
    {
        ResourceDictionary resources;
        StyleSheet styles;
        XamlContext context;
        context.Resources = &resources;
        context.Styles = &styles;
        UiSurface surface(240, 140);

        const String xaml(
            "<StackPanel Background=\"#FF101010\">"
            "  <ResourceDictionary>"
            "    <Color x:Key=\"Accent\">#FF335577</Color>"
            "    <Color x:Key=\"Hover\">#FF446688</Color>"
            "  </ResourceDictionary>"
            "  <Style TargetType=\"Button\" Key=\"Primary\">"
            "    <Setter Property=\"Background\" Value=\"{StaticResource Accent}\"/>"
            "    <Setter Property=\"HoverBackground\" Value=\"{StaticResource Hover}\"/>"
            "    <Setter Property=\"CornerRadius\" Value=\"6\"/>"
            "    <Setter Property=\"BorderThickness\" Value=\"2\"/>"
            "  </Style>"
            "  <Button Content=\"Save\" StyleKey=\"Primary\"/>"
            "</StackPanel>");
        CHECK(XamlLoader::Apply(xaml, surface, context));
        CHECK(!context.HasErrors());
        CHECK(resources.Count() == 2);
        CHECK(styles.RuleCount() == 1);

        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 1);
        auto* button = root != nullptr ? dynamic_cast<Button*>(root->GetChildAt(0)) : nullptr;
        CHECK(button != nullptr);
        if (button == nullptr) { return; }
        styles.Apply(*root);
        CHECK(button->Background == Drawing::Color::FromArgb(0xFF335577u));
        CHECK(button->HoverBackground == Drawing::Color::FromArgb(0xFF446688u));
        CHECK(button->CornerRadius == 6);
        CHECK(button->BorderThickness == 2);
    }

    CHECK_SECTION("本体463 / DynamicResource 自动刷新");
    {
        ResourceDictionary resources;
        StyleSheet styles;
        XamlContext context;
        context.Resources = &resources;
        context.Styles = &styles;
        resources.AddColor(String("Accent"), Drawing::Color::FromArgb(0xFF112233u));
        UiSurface surface(200, 100);

        CHECK(XamlLoader::Apply(String(
            "<StackPanel Background=\"{DynamicResource Accent}\">"
            "  <Button Content=\"OK\" BorderBrush=\"{DynamicResource Accent}\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        CHECK(resources.BindingCount() == 2);

        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr);
        auto* button = root != nullptr ? dynamic_cast<Button*>(root->GetChildAt(0)) : nullptr;
        CHECK(root != nullptr && root->Background == Drawing::Color::FromArgb(0xFF112233u));
        CHECK(button != nullptr && button->BorderBrush == Drawing::Color::FromArgb(0xFF112233u));

        resources.AddColor(String("Accent"), Drawing::Color::FromArgb(0xFF445566u));
        CHECK(root->Background == Drawing::Color::FromArgb(0xFF445566u));
        CHECK(button != nullptr && button->BorderBrush == Drawing::Color::FromArgb(0xFF445566u));
    }

    CHECK_SECTION("本体463 / Click 事件绑定");
    {
        XamlEventRegistry::Register(String("TestRound463.Save"),
            [](UiElement& source)
            {
                auto* button = dynamic_cast<Button*>(&source);
                if (button != nullptr) { button->Text = String("clicked"); }
            });
        XamlContext context;
        UiSurface surface(200, 100);
        CHECK(XamlLoader::Apply(String(
            "<Button Content=\"Save\" Click=\"TestRound463.Save\"/>"), surface, context));
        CHECK(!context.HasErrors());

        auto* button = dynamic_cast<Button*>(surface.GetRoot());
        CHECK(button != nullptr);
        if (button == nullptr) { return; }
        CHECK(button->Text == String("Save"));
        surface.Render();                       // 先布局，否则 finalRect 为空、点击命不中
        const MouseButtonEventArgs down(UiPoint(5, 5), UiMouseButton::Left);
        const MouseButtonEventArgs up(UiPoint(5, 5), UiMouseButton::Left);
        button->OnMousePressed(down);
        button->OnMouseReleased(up);
        CHECK(button->Text == String("clicked"));

        // 未注册处理器不崩溃，只是不触发
        XamlContext context2;
        UiSurface surface2(200, 100);
        CHECK(XamlLoader::Apply(String(
            "<Button Content=\"NoHandler\" Click=\"TestRound463.Missing\"/>"),
                                surface2, context2));
        auto* other = dynamic_cast<Button*>(surface2.GetRoot());
        CHECK(other != nullptr);
        surface2.Render();
        other->OnMousePressed(down);
        other->OnMouseReleased(up);
        CHECK(other->Text == String("NoHandler"));
    }

    CHECK_SECTION("本体463 / 样式错误与上下文要求");
    {
        XamlContext noResources;
        UiSurface surface(200, 100);
        CHECK(!XamlLoader::Apply(String(
            "<StackPanel><ResourceDictionary><Color x:Key=\"X\">#FFFFFFFF</Color>"
            "</ResourceDictionary></StackPanel>"), surface, noResources));
        CHECK(noResources.HasErrors());

        XamlContext noStyles;
        UiSurface surface2(200, 100);
        CHECK(!XamlLoader::Apply(String(
            "<StackPanel><Style TargetType=\"Button\"/></StackPanel>"),
                                 surface2, noStyles));
        CHECK(noStyles.HasErrors());

        XamlContext badEvent;
        UiSurface surface3(200, 100);
        CHECK(!XamlLoader::Apply(String(
            "<StackPanel MouseDown=\"Whatever\"/>"), surface3, badEvent));
        CHECK(badEvent.HasErrors());
    }
}
