// ============================================================================
//  第 570 批：SelectorBar / RadioButtons / AnnotatedScrollBar
//  oracle：等宽分段布局与选中回调、单选组的圆环/键盘、滚动条的值映射/
//  注释刻度/点击与键盘滚轮、渲染取样与 XAML 接入。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound570()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体570 / 选择条布局");
    {
        auto* selector = new SelectorBar();
        selector->Items.PushBack(String("Day"));
        selector->Items.PushBack(String("Week"));
        selector->Items.PushBack(String("Month"));
        const UiSize size = selector->MeasureOverride(UiSize(0, 0));
        CHECK(size.Width == 3 * selector->MinItemWidth);
        CHECK(size.Height == selector->BarHeight);
        selector->Arrange(UiRect(0, 0, 302, 32));
        CHECK(selector->ItemRect(0).Width == 100);
        CHECK(selector->ItemRect(1).X == 100);
        CHECK(selector->ItemRect(2).X == 200);
        CHECK(selector->ItemRect(2).Width == 102);
        CHECK(selector->ItemRect(3).IsEmpty());
        delete selector;
    }

    CHECK_SECTION("本体570 / 选择条选中与交互");
    {
        auto* selector = new SelectorBar();
        selector->Items.PushBack(String("A"));
        selector->Items.PushBack(String("B"));
        selector->Items.PushBack(String("C"));
        selector->Arrange(UiRect(0, 0, 300, 32));
        Int32 calls = 0;
        Int32 last = -1;
        selector->SelectedIndexChanged.Add([&calls, &last](SelectorBar&, Int32 index)
        {
            ++calls;
            last = index;
        });
        CHECK(selector->Select(1));
        CHECK(calls == 1 && last == 1);
        CHECK(!selector->Select(1));
        CHECK(selector->Select(9));
        CHECK(last == 2);
        CHECK(selector->Select(-4));
        CHECK(last == 0);
        CHECK(selector->IndicatorRect().Width == selector->ItemRect(0).Width - 16);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        const UiRect third = selector->ItemRect(2);
        press.Position = UiPoint(third.X + 10, third.Y + 10);
        CHECK(selector->OnMousePressed(press));
        CHECK(last == 2);

        KeyEventArgs key;
        key.Key = UiKey::Left;
        CHECK(selector->OnKeyPressed(key));
        CHECK(last == 1);
        key.Key = UiKey::Home;
        CHECK(selector->OnKeyPressed(key));
        CHECK(last == 0);
        key.Key = UiKey::End;
        CHECK(selector->OnKeyPressed(key));
        CHECK(last == 2);

        selector->IsEnabled = false;
        press.Position = UiPoint(third.X + 10, third.Y + 10);
        CHECK(!selector->OnMousePressed(press));
        delete selector;
    }

    CHECK_SECTION("本体570 / 选择条渲染与 XAML");
    {
        UiSurface surface(320, 40);
        auto* selector = new SelectorBar();
        selector->Items.PushBack(String("One"));
        selector->Items.PushBack(String("Two"));
        selector->Items.PushBack(String("Three"));
        selector->Background = Drawing::Color::FromArgb(0xFFFF00FFu);
        selector->SelectedBackground = Drawing::Color::FromArgb(0xFF00FFFFu);
        selector->IndicatorColor = Drawing::Color::FromArgb(0xFF00FF00u);
        selector->Select(1);
        surface.SetRoot(selector);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF00FFu);
        const UiRect selected = selector->ItemRect(1);
        CHECK(surface.Frame().Row(selected.Y + 4)[static_cast<SizeType>(selected.X + 4)] ==
              0xFF00FFFFu);
        const UiRect indicator = selector->IndicatorRect();
        CHECK(surface.Frame().Row(indicator.Y)[static_cast<SizeType>(indicator.X + 2)] ==
              0xFF00FF00u);

        XamlContext context;
        UiSurface xamlSurface(320, 120);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><SelectorBar Items=\"A,B,C\" SelectedIndex=\"2\"/></StackPanel>"),
            xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* panel = dynamic_cast<StackPanel*>(xamlSurface.GetRoot());
        CHECK(panel != nullptr && panel->ChildCount() == 1);
        if (panel != nullptr)
        {
            auto* bar = dynamic_cast<SelectorBar*>(panel->GetChildAt(0));
            CHECK(bar != nullptr && bar->Items.Count() == 3);
            CHECK(bar != nullptr && bar->SelectedIndex == 2);
        }
    }

    CHECK_SECTION("本体570 / 单选组布局与选中");
    {
        auto* radios = new RadioButtons();
        radios->AddItem(String("Low"));
        radios->AddItem(String("Medium"));
        radios->AddItem(String("High"));
        CHECK(radios->Items.Count() == 3);
        const UiSize size = radios->MeasureOverride(UiSize(300, 0));
        CHECK(size.Width == 300);
        CHECK(size.Height == 3 * 28 + 2 * 4);
        radios->Arrange(UiRect(0, 0, 300, 92));
        CHECK(radios->ItemRect(1).Y == 32);
        CHECK(radios->ItemRect(2).Y == 64);
        CHECK(radios->ItemRect(3).IsEmpty());
        CHECK(radios->IndicatorRect(0).Width == 14);
        CHECK(radios->IndicatorRect(0).Y == radios->ItemRect(0).Y + 7);

        Int32 calls = 0;
        Int32 last = -2;
        radios->SelectionChanged.Add([&calls, &last](RadioButtons&, Int32 index)
        {
            ++calls;
            last = index;
        });
        CHECK(radios->Select(1));
        CHECK(calls == 1 && last == 1);
        CHECK(!radios->Select(1));
        CHECK(!radios->Select(4));
        CHECK(!radios->Select(-2));
        CHECK(radios->Select(-1));
        CHECK(last == -1);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        const UiRect high = radios->ItemRect(2);
        press.Position = UiPoint(high.X + 40, high.Y + 10);
        CHECK(radios->OnMousePressed(press));
        CHECK(last == 2);

        KeyEventArgs key;
        key.Key = UiKey::Up;
        CHECK(radios->OnKeyPressed(key));
        CHECK(last == 1);
        key.Key = UiKey::Home;
        CHECK(radios->OnKeyPressed(key));
        CHECK(last == 0);
        key.Key = UiKey::End;
        CHECK(radios->OnKeyPressed(key));
        CHECK(last == 2);
        delete radios;
    }

    CHECK_SECTION("本体570 / 单选组渲染与 XAML");
    {
        UiSurface surface(200, 100);
        auto* radios = new RadioButtons();
        radios->AddItem(String("Alpha"));
        radios->AddItem(String("Beta"));
        radios->IndicatorColor = Drawing::Color::FromArgb(0xFF00FFFFu);
        radios->Background = Drawing::Color::FromArgb(0xFFFF00FFu);
        radios->Select(0);
        surface.SetRoot(radios);
        surface.Render();
        const UiRect ring = radios->IndicatorRect(0);
        CHECK(surface.Frame().Row(ring.Y + ring.Height / 2)
                             [static_cast<SizeType>(ring.X + 1)] == 0xFF00FFFFu);
        CHECK(surface.Frame().Row(ring.Y + ring.Height / 2)
                             [static_cast<SizeType>(ring.X + ring.Width / 2)] ==
              0xFF00FFFFu);
        CHECK(surface.Frame().Row(ring.Y + 4)[static_cast<SizeType>(ring.X + 4)] ==
              0xFFFF00FFu);

        XamlContext context;
        UiSurface xamlSurface(240, 160);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><RadioButtons Items=\"One,Two,Three\" SelectedIndex=\"1\"/></StackPanel>"),
            xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* panel = dynamic_cast<StackPanel*>(xamlSurface.GetRoot());
        CHECK(panel != nullptr && panel->ChildCount() == 1);
        if (panel != nullptr)
        {
            auto* group = dynamic_cast<RadioButtons*>(panel->GetChildAt(0));
            CHECK(group != nullptr && group->Items.Count() == 3);
            CHECK(group != nullptr && group->SelectedIndex == 1);
        }
    }

    CHECK_SECTION("本体570 / 注释滚动条映射");
    {
        auto* scrollbar = new AnnotatedScrollBar();
        scrollbar->Minimum = 0;
        scrollbar->Maximum = 100;
        scrollbar->Arrange(UiRect(0, 0, 20, 200));
        CHECK(scrollbar->TrackRect().X == 4);
        CHECK(scrollbar->TrackRect().Width == 12);
        CHECK(scrollbar->TrackRect().Height == 200);
        CHECK(scrollbar->ValueToY(0) == 0);
        CHECK(scrollbar->ValueToY(50) == 100);
        CHECK(scrollbar->ValueToY(100) == 200);
        CHECK(scrollbar->ThumbRect().Y == 0);
        CHECK(scrollbar->ThumbRect().Height == 24);

        Int32 calls = 0;
        Int32 last = -1;
        scrollbar->ValueChanged.Add([&calls, &last](AnnotatedScrollBar&, Int32 value)
        {
            ++calls;
            last = value;
        });
        CHECK(scrollbar->SetValue(50));
        CHECK(calls == 1 && last == 50);
        CHECK(scrollbar->ThumbRect().Y == 88);
        CHECK(!scrollbar->SetValue(50));
        CHECK(scrollbar->SetValue(500));
        CHECK(last == 100);
        CHECK(scrollbar->SetValue(-50));
        CHECK(last == 0);
        CHECK(scrollbar->StepBy(5));
        CHECK(last == 5);

        scrollbar->AddAnnotation(25);
        scrollbar->AddAnnotation(75);
        CHECK(scrollbar->Annotations.Count() == 2);
        CHECK(scrollbar->AnnotationRect(0).Y == 50);
        CHECK(scrollbar->AnnotationRect(1).Y == 150);
        CHECK(scrollbar->AnnotationRect(2).IsEmpty());

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(10, 100);
        CHECK(scrollbar->OnMousePressed(press));
        CHECK(last == 50);
        delete scrollbar;
    }

    CHECK_SECTION("本体570 / 注释滚动条键盘与渲染");
    {
        UiSurface surface(24, 200);
        auto* scrollbar = new AnnotatedScrollBar();
        scrollbar->Minimum = 0;
        scrollbar->Maximum = 100;
        scrollbar->TrackColor = Drawing::Color::FromArgb(0xFFFF00FFu);
        scrollbar->ThumbColor = Drawing::Color::FromArgb(0xFF00FFFFu);
        scrollbar->AnnotationColor = Drawing::Color::FromArgb(0xFF00FF00u);
        scrollbar->SetValue(50);
        scrollbar->AddAnnotation(25);
        surface.SetRoot(scrollbar);
        surface.Render();
        CHECK(surface.Frame().Row(10)[static_cast<SizeType>(scrollbar->TrackRect().X)] ==
              0xFFFF00FFu);
        const UiRect thumb = scrollbar->ThumbRect();
        CHECK(surface.Frame().Row(thumb.Y + 2)[static_cast<SizeType>(thumb.X + 2)] ==
              0xFF00FFFFu);
        const UiRect tick = scrollbar->AnnotationRect(0);
        CHECK(surface.Frame().Row(tick.Y)[static_cast<SizeType>(tick.X + 1)] ==
              0xFF00FF00u);

        KeyEventArgs key;
        key.Key = UiKey::Up;
        CHECK(scrollbar->OnKeyPressed(key));
        CHECK(scrollbar->Value == 51);
        key.Key = UiKey::PageDown;
        CHECK(scrollbar->OnKeyPressed(key));
        CHECK(scrollbar->Value == 41);
        key.Key = UiKey::Home;
        CHECK(scrollbar->OnKeyPressed(key));
        CHECK(scrollbar->Value == 0);
        key.Key = UiKey::End;
        CHECK(scrollbar->OnKeyPressed(key));
        CHECK(scrollbar->Value == 100);
        MouseWheelEventArgs wheel;
        wheel.Delta = -120;
        CHECK(scrollbar->OnMouseWheel(wheel));
        CHECK(scrollbar->Value == 99);

        XamlContext context;
        UiSurface xamlSurface(200, 120);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><AnnotatedScrollBar Minimum=\"10\" Maximum=\"90\" Value=\"40\"/></StackPanel>"),
            xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* panel = dynamic_cast<StackPanel*>(xamlSurface.GetRoot());
        CHECK(panel != nullptr && panel->ChildCount() == 1);
        if (panel != nullptr)
        {
            auto* bar = dynamic_cast<AnnotatedScrollBar*>(panel->GetChildAt(0));
            CHECK(bar != nullptr && bar->Minimum == 10);
            CHECK(bar != nullptr && bar->Maximum == 90);
            CHECK(bar != nullptr && bar->Value == 40);
        }
    }
}
