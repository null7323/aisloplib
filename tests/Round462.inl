// ============================================================================
//  第 462 批：XAML 核心加载器
//  oracle：XAML → 控件树、内置工厂/属性、颜色与厚度解析、自定义扩展点、
//  错误收集与宽松模式。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound462()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体462 / 基本对象图");
    {
        XamlContext context;
        UiSurface surface(240, 120);
        const String xaml(
            "<StackPanel Orientation=\"Vertical\" Background=\"#FF202020\">"
            "  <TextBlock Text=\"Hello XAML\" Height=\"20\" Foreground=\"White\"/>"
            "  <Button Content=\"OK\" Width=\"80\" Height=\"24\" Background=\"#FF336699\"/>"
            "</StackPanel>");
        CHECK(XamlLoader::Apply(xaml, surface, context));
        CHECK(!context.HasErrors());

        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr);
        if (root == nullptr) { return; }
        CHECK(root->Orientation == UiOrientation::Vertical);
        CHECK(root->Background == Drawing::Color::FromArgb(0xFF202020u));
        CHECK(root->ChildCount() == 2);

        auto* text = dynamic_cast<TextBlock*>(root->GetChildAt(0));
        auto* button = dynamic_cast<Button*>(root->GetChildAt(1));
        CHECK(text != nullptr && button != nullptr);
        if (text != nullptr)
        {
            CHECK(text->Text == String("Hello XAML"));
            CHECK(text->DesiredHeight == 20);
        }
        if (button != nullptr)
        {
            CHECK(button->Text == String("OK"));
            CHECK(button->DesiredWidth == 80);
            CHECK(button->DesiredHeight == 24);
            CHECK(button->Background == Drawing::Color::FromArgb(0xFF336699u));
        }
        surface.Render();
        CHECK(surface.Frame().Width() == 240);
    }

    CHECK_SECTION("本体462 / 布局属性与颜色解析");
    {
        Drawing::Color color;
        CHECK(XamlPropertyBinder::ParseColor(String("Red"), color));
        CHECK(color == Drawing::Color::Red);
        CHECK(XamlPropertyBinder::ParseColor(String("#FFF"), color));
        CHECK(color == Drawing::Color::FromArgb(0xFFFFFFFFu));
        CHECK(XamlPropertyBinder::ParseColor(String("#102030"), color));
        CHECK(color == Drawing::Color::FromArgb(0xFF102030u));
        CHECK(XamlPropertyBinder::ParseColor(String("#80112233"), color));
        CHECK(color == Drawing::Color::FromArgb(0x80112233u));
        CHECK(!XamlPropertyBinder::ParseColor(String("not-a-color"), color));

        UiThickness thickness;
        CHECK(XamlPropertyBinder::ParseThickness(String("4"), thickness));
        CHECK(thickness.Left == 4 && thickness.Top == 4 &&
              thickness.Right == 4 && thickness.Bottom == 4);
        CHECK(XamlPropertyBinder::ParseThickness(String("1,2,3,4"), thickness));
        CHECK(thickness.Left == 1 && thickness.Top == 2 &&
              thickness.Right == 3 && thickness.Bottom == 4);
        CHECK(!XamlPropertyBinder::ParseThickness(String("a,b"), thickness));

        XamlContext context;
        UiSurface surface(200, 100);
        CHECK(XamlLoader::Apply(String(
            "<Border Margin=\"2,4,6,8\" Padding=\"5\" CornerRadius=\"7\" "
            "BorderBrush=\"#FF445566\" BorderThickness=\"2\" Opacity=\"0.5\" "
            "HorizontalAlignment=\"Center\" VerticalAlignment=\"Bottom\">"
            "  <Button Content=\"Inside\"/>"
            "</Border>"), surface, context));
        CHECK(!context.HasErrors());
        auto* border = dynamic_cast<Border*>(surface.GetRoot());
        CHECK(border != nullptr);
        if (border != nullptr)
        {
            CHECK(border->Margin.Left == 2 && border->Margin.Bottom == 8);
            CHECK(border->Padding.Top == 5);
            CHECK(border->CornerRadius == 7);
            CHECK(border->BorderThickness == 2);
            CHECK(border->Opacity == 0.5f);
            CHECK(border->HorizontalAlignment == UiHorizontalAlignment::Center);
            CHECK(border->VerticalAlignment == UiVerticalAlignment::Bottom);
            CHECK(border->BorderBrush == Drawing::Color::FromArgb(0xFF445566u));
            CHECK(border->ChildCount() == 1);
        }
    }

    CHECK_SECTION("本体462 / 自定义工厂与属性");
    {
        CHECK(XamlElementFactory::Register(
            String("XamlProbeButton"), []
            { return static_cast<UiElement*>(new Button()); }));
        CHECK(XamlElementFactory::IsRegistered(String("XamlProbeButton")));
        CHECK(XamlPropertyBinder::Register(
            String("ProbeRadius"), [](UiElement& element, const String& value, XamlContext&)
            {
                element.CornerRadius = XamlPropertyBinder::ParseInt(value);
                return true;
            }));
        CHECK(XamlPropertyBinder::IsRegistered(String("ProbeRadius")));

        XamlContext context;
        UiSurface surface(120, 60);
        CHECK(XamlLoader::Apply(String(
            "<XamlProbeButton Content=\"Custom\" ProbeRadius=\"9\"/>"), surface, context));
        CHECK(!context.HasErrors());
        auto* button = dynamic_cast<Button*>(surface.GetRoot());
        CHECK(button != nullptr);
        if (button != nullptr)
        {
            CHECK(button->Text == String("Custom"));
            CHECK(button->CornerRadius == 9);
        }
    }

    CHECK_SECTION("本体462 / 错误收集与宽松模式");
    {
        XamlContext strict;
        UiSurface surface(120, 60);
        CHECK(!XamlLoader::Apply(String(
            "<StackPanel><NoSuchControl/><Button Bogus=\"x\"/></StackPanel>"),
                                 surface, strict));
        CHECK(strict.HasErrors());
        CHECK(strict.Errors.Count() >= 2);
        CHECK(surface.GetRoot() == nullptr);

        XamlContext loose;
        loose.StrictProperties = false;
        UiSurface surface2(120, 60);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><Button Bogus=\"x\" Content=\"OK\"/></StackPanel>"),
                                surface2, loose));
        CHECK(!loose.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface2.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 1);
    }

    CHECK_SECTION("本体462 / 静态资源标记扩展");
    {
        ResourceDictionary resources;
        resources.AddColor(String("Accent"), Drawing::Color::FromArgb(0xFF00AAFFu));
        resources.AddString(String("Greeting"), String("Hi"));
        XamlContext context;
        context.Resources = &resources;
        UiSurface surface(200, 80);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel Background=\"{StaticResource Accent}\">"
            "  <TextBlock Text=\"{StaticResource Greeting}\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr);
        if (root != nullptr)
        {
            CHECK(root->Background == Drawing::Color::FromArgb(0xFF00AAFFu));
            auto* text = dynamic_cast<TextBlock*>(root->GetChildAt(0));
            CHECK(text != nullptr && text->Text == String("Hi"));
        }
    }
}
