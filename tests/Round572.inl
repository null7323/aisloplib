// ============================================================================
//  第 572 批：FlipView / ViewSwitcher
//  oracle：轮播布局、循环切页、导航按钮/圆点、滚轮与渲染；
//  视图切换条的返回按钮、等宽项、选中下划线、键盘与 XAML。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound572()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体572 / 轮播布局");
    {
        auto* flip = new FlipView();
        flip->Items.PushBack(String("One"));
        flip->Items.PushBack(String("Two"));
        flip->Items.PushBack(String("Three"));
        const UiSize size = flip->MeasureOverride(UiSize(0, 0));
        CHECK(size.Width == 320);
        CHECK(size.Height == 200);
        flip->Arrange(UiRect(0, 0, 320, 200));
        CHECK(flip->PreviousButtonRect().X == 0);
        CHECK(flip->NextButtonRect().X == 288);
        CHECK(flip->ContentRect().X == 32);
        CHECK(flip->ContentRect().Width == 256);
        CHECK(flip->DotRect(0).Y == 186);
        const Int32 firstCenter = flip->DotRect(0).X + flip->DotRect(0).Width / 2;
        const Int32 secondCenter = flip->DotRect(1).X + flip->DotRect(1).Width / 2;
        CHECK(secondCenter - firstCenter == flip->DotSize + flip->DotSpacing);
        CHECK(flip->DotRect(3).IsEmpty());
        delete flip;
    }

    CHECK_SECTION("本体572 / 轮播切页与交互");
    {
        auto* flip = new FlipView();
        flip->Items.PushBack(String("A"));
        flip->Items.PushBack(String("B"));
        flip->Items.PushBack(String("C"));
        flip->Arrange(UiRect(0, 0, 320, 200));
        Int32 calls = 0;
        Int32 last = -1;
        flip->SelectedIndexChanged.Add([&calls, &last](FlipView&, Int32 index)
        {
            ++calls;
            last = index;
        });
        CHECK(flip->GoTo(1));
        CHECK(calls == 1 && last == 1);
        CHECK(!flip->GoTo(1));
        CHECK(flip->GoTo(5));
        CHECK(last == 0);                    // 循环回首
        CHECK(flip->GoTo(-1));
        CHECK(last == 2);                    // 循环到末页
        flip->Next();
        CHECK(last == 0);
        flip->Previous();
        CHECK(last == 2);

        flip->IsLooping = false;
        CHECK(flip->GoTo(0));
        CHECK(flip->GoTo(9));
        CHECK(last == 2);
        CHECK(flip->GoTo(-4));
        CHECK(last == 0);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        const UiRect next = flip->NextButtonRect();
        press.Position = UiPoint(next.X + 10, next.Y + 10);
        CHECK(flip->OnMousePressed(press));
        CHECK(last == 1);
        const UiRect dot = flip->DotRect(2);
        press.Position = UiPoint(dot.X + 2, dot.Y + 2);
        CHECK(flip->OnMousePressed(press));
        CHECK(last == 2);

        KeyEventArgs key;
        key.Key = UiKey::Left;
        CHECK(flip->OnKeyPressed(key));
        CHECK(last == 1);
        key.Key = UiKey::Home;
        CHECK(flip->OnKeyPressed(key));
        CHECK(last == 0);
        key.Key = UiKey::End;
        CHECK(flip->OnKeyPressed(key));
        CHECK(last == 2);

        MouseWheelEventArgs wheel;
        wheel.Delta = 120;
        CHECK(flip->OnMouseWheel(wheel));
        CHECK(last == 1);
        wheel.Delta = -120;
        CHECK(flip->OnMouseWheel(wheel));
        CHECK(last == 2);
        delete flip;
    }

    CHECK_SECTION("本体572 / 轮播渲染与 XAML");
    {
        UiSurface surface(320, 200);
        auto* flip = new FlipView();
        flip->Items.PushBack(String("First"));
        flip->Items.PushBack(String("Second"));
        flip->Background = Drawing::Color::FromArgb(0xFFFF00FFu);
        flip->AccentColor = Drawing::Color::FromArgb(0xFF00FFFFu);
        flip->DotColor = Drawing::Color::FromArgb(0xFF808080u);
        flip->GoTo(1);
        surface.SetRoot(flip);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF00FFu);
        const UiRect dot = flip->DotRect(1);
        CHECK(surface.Frame().Row(dot.Y + 2)[static_cast<SizeType>(dot.X + 2)] ==
              0xFF00FFFFu);

        XamlContext context;
        UiSurface xamlSurface(320, 200);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><FlipView Items=\"P,Q,R\" SelectedIndex=\"1\"/></StackPanel>"),
            xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* panel = dynamic_cast<StackPanel*>(xamlSurface.GetRoot());
        CHECK(panel != nullptr && panel->ChildCount() == 1);
        if (panel != nullptr)
        {
            auto* view = dynamic_cast<FlipView*>(panel->GetChildAt(0));
            CHECK(view != nullptr && view->Items.Count() == 3);
            CHECK(view != nullptr && view->SelectedIndex == 1);
        }
    }

    CHECK_SECTION("本体572 / 视图切换条布局");
    {
        auto* switcher = new ViewSwitcher();
        switcher->Items.PushBack(String("Home"));
        switcher->Items.PushBack(String("Files"));
        switcher->Items.PushBack(String("Settings"));
        const UiSize size = switcher->MeasureOverride(UiSize(0, 0));
        CHECK(size.Width == 32 + 3 * 96);
        CHECK(size.Height == 36);
        switcher->Arrange(UiRect(0, 0, 320, 36));
        CHECK(switcher->BackButtonRect().Width == 32);
        CHECK(switcher->ItemRect(0).X == 32);
        CHECK(switcher->ItemRect(0).Width == 96);
        CHECK(switcher->ItemRect(2).X == 224);
        CHECK(switcher->ItemRect(3).IsEmpty());
        CHECK(switcher->IndicatorRect().X == switcher->ItemRect(0).X + 10);
        delete switcher;
    }

    CHECK_SECTION("本体572 / 视图切换条交互");
    {
        auto* switcher = new ViewSwitcher();
        switcher->Items.PushBack(String("A"));
        switcher->Items.PushBack(String("B"));
        switcher->Items.PushBack(String("C"));
        switcher->Arrange(UiRect(0, 0, 320, 36));
        Int32 selectionCalls = 0;
        Int32 last = -1;
        Int32 backCalls = 0;
        switcher->SelectedIndexChanged.Add([&selectionCalls, &last](ViewSwitcher&, Int32 index)
        {
            ++selectionCalls;
            last = index;
        });
        switcher->BackRequested.Add([&backCalls](ViewSwitcher&) { ++backCalls; });

        CHECK(switcher->Select(1));
        CHECK(selectionCalls == 1 && last == 1);
        CHECK(!switcher->Select(1));
        CHECK(switcher->Select(99));
        CHECK(last == 2);
        CHECK(switcher->Select(-5));
        CHECK(last == 0);

        switcher->RequestBack();
        CHECK(backCalls == 1);
        switcher->IsBackButtonEnabled = false;
        switcher->RequestBack();
        CHECK(backCalls == 1);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(10, 10);
        CHECK(switcher->OnMousePressed(press));
        CHECK(backCalls == 1);               // 返回按钮被禁用
        const UiRect second = switcher->ItemRect(1);
        press.Position = UiPoint(second.X + 10, second.Y + 10);
        CHECK(switcher->OnMousePressed(press));
        CHECK(last == 1);

        KeyEventArgs key;
        key.Key = UiKey::Right;
        CHECK(switcher->OnKeyPressed(key));
        CHECK(last == 2);
        key.Key = UiKey::Home;
        CHECK(switcher->OnKeyPressed(key));
        CHECK(last == 0);
        key.Key = UiKey::End;
        CHECK(switcher->OnKeyPressed(key));
        CHECK(last == 2);
        key.Key = UiKey::Backspace;
        CHECK(!switcher->OnKeyPressed(key));  // 返回按钮禁用
        switcher->IsBackButtonEnabled = true;
        CHECK(switcher->OnKeyPressed(key));
        CHECK(backCalls == 2);

        switcher->IsEnabled = false;
        key.Key = UiKey::Left;
        CHECK(!switcher->OnKeyPressed(key));
        delete switcher;
    }

    CHECK_SECTION("本体572 / 视图切换条渲染与 XAML");
    {
        UiSurface surface(320, 40);
        auto* switcher = new ViewSwitcher();
        switcher->Items.PushBack(String("One"));
        switcher->Items.PushBack(String("Two"));
        switcher->Background = Drawing::Color::FromArgb(0xFFFF00FFu);
        switcher->IndicatorColor = Drawing::Color::FromArgb(0xFF00FF00u);
        switcher->Select(0);
        surface.SetRoot(switcher);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF00FFu);
        const UiRect indicator = switcher->IndicatorRect();
        CHECK(surface.Frame().Row(indicator.Y)[static_cast<SizeType>(indicator.X + 2)] ==
              0xFF00FF00u);

        XamlContext context;
        UiSurface xamlSurface(320, 80);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><ViewSwitcher Items=\"X,Y,Z\" SelectedIndex=\"2\"/></StackPanel>"),
            xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* panel = dynamic_cast<StackPanel*>(xamlSurface.GetRoot());
        CHECK(panel != nullptr && panel->ChildCount() == 1);
        if (panel != nullptr)
        {
            auto* switcherView = dynamic_cast<ViewSwitcher*>(panel->GetChildAt(0));
            CHECK(switcherView != nullptr && switcherView->Items.Count() == 3);
            CHECK(switcherView != nullptr && switcherView->SelectedIndex == 2);
        }
    }
}
