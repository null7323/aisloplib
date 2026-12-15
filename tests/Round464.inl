// ============================================================================
//  第 464 批：XAML 端到端集成
//  oracle：内置控件全覆盖、完整 XAML（资源/样式/事件/动态资源/中文）生成可渲染
//  界面、非法输入干净失败、自定义控件 + 自定义样式属性贯通。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"
#include "../ASL/Gui/GuiFontService.h"

static void TestRound464()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体464 / 内置控件工厂全覆盖");
    {
        const char* types[] = {
            "StackPanel", "Grid", "Canvas", "WrapPanel", "DockPanel", "UniformGrid",
            "Border", "TextBlock", "Button", "TextBox", "CheckBox", "RadioButton",
            "ComboBox", "ProgressBar", "Slider", "Ellipse", "Rectangle",
        };
        for (const char* type : types)
        {
            CHECK(XamlElementFactory::IsRegistered(String(type)));
            UiElement* element = XamlElementFactory::Create(String(type));
            CHECK(element != nullptr);
            delete element;
        }
    }

    CHECK_SECTION("本体464 / 完整 XAML 端到端");
    {
        ResourceDictionary resources;
        StyleSheet styles;
        XamlContext context;
        context.Resources = &resources;
        context.Styles = &styles;
        int clicked = 0;
        XamlEventRegistry::Register(String("Round464.Save"),
            [&clicked](UiElement&) { ++clicked; });

        UiSurface surface(320, 200);
        if (const IGuiFontFace* font = FontService::DefaultFace())
        {
            surface.SetFontFace(font);
        }
        const String xaml(
            "<StackPanel Background=\"#FF202020\" Padding=\"4\">"
            "  <ResourceDictionary>"
            "    <Color x:Key=\"Accent\">#FF336699</Color>"
            "  </ResourceDictionary>"
            "  <Style TargetType=\"Button\" Key=\"Primary\">"
            "    <Setter Property=\"Background\" Value=\"{StaticResource Accent}\"/>"
            "    <Setter Property=\"CornerRadius\" Value=\"4\"/>"
            "  </Style>"
            "  <TextBlock Text=\"中文 XAML 端到端\" Height=\"20\"/>"
            "  <Border Height=\"50\" Background=\"{DynamicResource Accent}\">"
            "    <TextBlock Text=\"内容\"/>"
            "  </Border>"
            "  <Button Content=\"保存\" StyleKey=\"Primary\" Click=\"Round464.Save\" Height=\"24\"/>"
            "</StackPanel>");
        CHECK(XamlLoader::Apply(xaml, surface, context));
        CHECK(!context.HasErrors());
        styles.Apply(*surface.GetRoot());
        surface.Render();

        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 3);
        if (root != nullptr)
        {
            auto* button = dynamic_cast<Button*>(root->GetChildAt(2));
            CHECK(button != nullptr);
            if (button != nullptr)
            {
                CHECK(button->Background == Drawing::Color::FromArgb(0xFF336699u));
                button->OnMousePressed(MouseButtonEventArgs(
                    UiPoint(button->GetFinalRect().X + 4, button->GetFinalRect().Y + 4),
                    UiMouseButton::Left));
                button->OnMouseReleased(MouseButtonEventArgs(
                    UiPoint(button->GetFinalRect().X + 4, button->GetFinalRect().Y + 4),
                    UiMouseButton::Left));
            }
        }
        CHECK(clicked == 1);

        resources.AddColor(String("Accent"), Drawing::Color::FromArgb(0xFFAA5500u));
        auto* border = root != nullptr ? dynamic_cast<Border*>(root->GetChildAt(1)) : nullptr;
        CHECK(border != nullptr && border->Background == Drawing::Color::FromArgb(0xFFAA5500u));
    }

    CHECK_SECTION("本体464 / 非法输入干净失败");
    {
        XamlContext emptyContext;
        UiSurface surface(100, 60);
        CHECK(!XamlLoader::Apply(String(), surface, emptyContext));
        CHECK(emptyContext.HasErrors());

        XamlContext broken;
        UiSurface surface2(100, 60);
        CHECK(!XamlLoader::Apply(String("<StackPanel><Button></StackPanel>"),
                                 surface2, broken));
        CHECK(broken.HasErrors());
        CHECK(surface2.GetRoot() == nullptr);
    }

    CHECK_SECTION("本体464 / 自定义控件与样式属性贯通");
    {
        CHECK(XamlElementFactory::Register(
            String("Round464Card"), [] { return static_cast<UiElement*>(new Border()); }));
        CHECK(GuiStylePropertyRegistry::Register(
            String("Round464.Glow"),
            [](UiElement& element, const GuiStyleValue& value)
            {
                if (value.IsInt()) { element.ShadowRadius = value.IntValue; }
            }));
        CHECK(XamlPropertyBinder::Register(
            String("Glow"), [](UiElement& element, const String& value, XamlContext&)
            {
                element.ShadowRadius = XamlPropertyBinder::ParseInt(value);
                return true;
            }));

        StyleSheet styles;
        XamlContext context;
        context.Styles = &styles;
        UiSurface surface(200, 100);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Style TargetType=\"Border\" Key=\"GlowCard\">"
            "    <Setter Property=\"Round464.Glow\" Value=\"13\"/>"
            "  </Style>"
            "  <Round464Card Glow=\"5\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 1);
        auto* card = root != nullptr ? dynamic_cast<Border*>(root->GetChildAt(0)) : nullptr;
        CHECK(card != nullptr && card->ShadowRadius == 5);
        styles.Apply(*root);
        CHECK(card != nullptr && card->ShadowRadius == 13);
    }
}
