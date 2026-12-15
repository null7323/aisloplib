// ============================================================================
//  第 556 批：TextBox 文本对齐、SplitView 双向绑定与 NavigationView
//  oracle：右对齐的绘制起点/点击换算；侧栏开合回写视图模型；导航切换页面。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound556()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体556 / TextBox 文本对齐");
    {
        TextBox box;
        box.Text = String("Hi");
        box.DesiredWidth = 100;
        box.DesiredHeight = 20;
        box.Arrange(UiRect(0, 0, 100, 20));
        const Int32 width = GuiFontMetrics::MeasureWidth(StringView("Hi"), 1);
        const Int32 innerLeft = box.Padding.Left;
        const Int32 viewport = 100 - box.Padding.Horizontal();
        CHECK(box.TextStartX() == innerLeft);
        box.TextAlignment = UiTextAlignment::Right;
        CHECK(box.TextStartX() == innerLeft + viewport - width);
        box.TextAlignment = UiTextAlignment::Center;
        CHECK(box.TextStartX() == innerLeft + (viewport - width) / 2);

        // 右对齐时点击行尾仍落在末尾
        box.TextAlignment = UiTextAlignment::Right;
        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(box.TextStartX() + width - 1, 10);
        box.OnMousePressed(press);
        CHECK(box.GetCaretIndex() == 2);

        XamlContext context;
        UiSurface surface(120, 40);
        CHECK(XamlLoader::Apply(String(
            "<TextBox Text=\"abc\" TextAlignment=\"Right\"/>"), surface, context));
        CHECK(!context.HasErrors());
        auto* xamlBox = dynamic_cast<TextBox*>(surface.GetRoot());
        CHECK(xamlBox != nullptr &&
              xamlBox->TextAlignment == UiTextAlignment::Right);
    }

    CHECK_SECTION("本体556 / SplitView 开合双向绑定");
    {
        PropertyBag model;
        model.Set(String("PaneOpen"), String("True"), String("PaneOpen"));
        XamlContext context;
        context.DataContext = &model;
        UiSurface surface(200, 80);
        CHECK(XamlLoader::Apply(String(
            "<SplitView IsPaneOpen=\"{Binding PaneOpen, Mode=TwoWay}\""
            "           OpenPaneLength=\"60\">"
            "  <Border/>"
            "  <Border/>"
            "</SplitView>"), surface, context));
        CHECK(!context.HasErrors());
        auto* split = dynamic_cast<SplitView*>(surface.GetRoot());
        CHECK(split != nullptr);
        if (split == nullptr) { return; }
        CHECK(split->IsPaneOpen);

        split->Close();
        String stored;
        CHECK(model.TryGetProperty(StringView("PaneOpen"), stored));
        CHECK(stored == String("False"));

        model.Set(String("PaneOpen"), String("True"), String("PaneOpen"));
        CHECK(split->IsPaneOpen);
    }

    CHECK_SECTION("本体556 / NavigationView 导航");
    {
        auto* navigation = new NavigationView();
        navigation->PaneLength = 60;
        navigation->ItemHeight = 20;
        auto* first = new Border();
        first->Background = Drawing::Color::FromArgb(0xFFFF0000u);
        auto* second = new Border();
        second->Background = Drawing::Color::FromArgb(0xFF00FF00u);
        CHECK(navigation->AddItem(String("一"), first) == 0);
        CHECK(navigation->AddItem(String("二"), second) == 1);
        CHECK(navigation->SelectedIndex == 0);
        CHECK(navigation->CurrentPage() == first);

        navigation->Measure(UiSize(200, 80));
        navigation->Arrange(UiRect(0, 0, 200, 80));
        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(10, 30);       // 第二行
        CHECK(navigation->OnMousePressed(press));
        CHECK(navigation->SelectedIndex == 1);
        CHECK(navigation->CurrentPage() == second);

        UiSurface surface(200, 80);
        surface.SetRoot(navigation);
        surface.Render();
        CHECK(surface.Frame().Row(40)[100] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(5)[10] != 0xFF202020u);   // 侧栏已绘制
    }

    CHECK_SECTION("本体556 / NavigationView XAML");
    {
        XamlContext context;
        UiSurface surface(240, 120);
        CHECK(XamlLoader::Apply(String(
            "<NavigationView PaneLength=\"50\">"
            "  <Border Name=\"首页\" Background=\"#FFFF0000\"/>"
            "  <Border Name=\"设置\" Background=\"#FF00FF00\"/>"
            "</NavigationView>"), surface, context));
        CHECK(!context.HasErrors());
        auto* navigation = dynamic_cast<NavigationView*>(surface.GetRoot());
        CHECK(navigation != nullptr);
        if (navigation == nullptr) { return; }
        CHECK(navigation->PaneLength == 50);
        CHECK(navigation->ItemCount() == 2);
        CHECK(navigation->ItemAt(0).Header == String("首页"));
        CHECK(navigation->CurrentPage() != nullptr);
    }
}
