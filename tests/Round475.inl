// ============================================================================
//  第 475 批：WPF 通用属性、按钮水波纹与标签页美化
//  oracle：MaxWidth/MaxHeight 约束、XAML 属性覆盖、Ripple 生命周期、
//  主题给 TabControl/TabItem 的 Fluent 参数。
// ============================================================================
#include "../ASL/Gui/GuiThemes.h"
#include "../ASL/Gui/GuiXaml.h"

static void TestRound475()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体475 / MaxWidth/MaxHeight 约束");
    {
        Border element;
        element.DesiredWidth = 200;
        element.DesiredHeight = 100;
        element.MaxWidth = 80;
        element.MaxHeight = 40;
        element.Measure(UiSize(500, 500));
        CHECK(element.GetDesiredSize().Width == 80);
        CHECK(element.GetDesiredSize().Height == 40);

        // 上限与下限冲突时，下限优先
        element.MinWidth = 120;
        element.Measure(UiSize(500, 500));
        CHECK(element.GetDesiredSize().Width == 120);
    }

    CHECK_SECTION("本体475 / XAML 通用属性");
    {
        XamlContext context;
        UiSurface surface(200, 120);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Button Width=\"100\" MaxWidth=\"60\" MaxHeight=\"24\""
            "          ToolTip=\"保存\" IsHitTestVisible=\"False\"/>"
            "  <TextBlock Visibility=\"Collapsed\" Text=\"隐藏\"/>"
            "  <TextBlock Visibility=\"Visible\" Text=\"显示\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 3);
        if (root == nullptr) { return; }
        auto* button = dynamic_cast<Button*>(root->GetChildAt(0));
        auto* hidden = dynamic_cast<TextBlock*>(root->GetChildAt(1));
        auto* shown = dynamic_cast<TextBlock*>(root->GetChildAt(2));
        CHECK(button != nullptr);
        if (button != nullptr)
        {
            CHECK(button->MaxWidth == 60);
            CHECK(button->MaxHeight == 24);
            CHECK(button->ToolTip == String("保存"));
            CHECK(!button->IsHitTestVisible);
            button->Measure(UiSize(200, 100));
            CHECK(button->GetDesiredSize().Width <= 60);
        }
        CHECK(hidden != nullptr && hidden->Visibility == UiVisibility::Collapsed);
        CHECK(shown != nullptr && shown->Visibility == UiVisibility::Visible);
    }

    CHECK_SECTION("本体475 / 按钮水波纹");
    {
        Button button;
        button.Text = String("Ripple");
        button.RippleDurationMs = 300;
        CHECK(button.RippleEnabled);
        CHECK(!button.IsRippleActive(0));

        button.StartRipple(UiPoint(10, 8), 1000);
        CHECK(button.IsRippleActive(1000));
        CHECK(button.IsRippleActive(1299));
        CHECK(!button.IsRippleActive(1300));

        // 禁用后不产生波纹
        button.SetIsEnabled(false);
        button.StartRipple(UiPoint(10, 8), 2000);
        CHECK(!button.IsRippleActive(2000));
        button.SetIsEnabled(true);
    }

    CHECK_SECTION("本体475 / Fluent 标签页参数");
    {
        const GuiTheme light = GuiTheme::FluentLight();
        auto* tabs = new TabControl();
        auto* tab = new TabItem();
        tab->Header = String("Tab");
        tabs->AddTab(tab);
        Border root;
        root.AddChild(tabs);
        light.Apply(root);

        CHECK(tabs->TabCornerRadius == 6);
        CHECK(tabs->TabHoverBackground == light.Palette.SurfaceHover);
        CHECK(tabs->TabAccent == light.Palette.Accent);
        CHECK(tab->Background == light.Palette.SurfaceAlt);
        CHECK(tab->BorderBrush == light.Palette.Border);
        CHECK(tab->CornerRadius == 6);
        CHECK(tab->Padding.Left == 8);

        // 鼠标在标签条上移动时记录悬停下标
        tabs->Arrange(UiRect(0, 0, 240, 80));
        tabs->OnMouseMove(MouseMoveEventArgs{UiPoint(8, 8)});
        CHECK(tabs->HoverIndex == 0);
    }
}
