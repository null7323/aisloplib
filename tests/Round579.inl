// ============================================================================
//  第 579 批：SwipeControl 滑动操作容器
//  oracle：左右操作区布局、拖动展开/收起、操作回调、键盘、渲染与 XAML。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound579()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto make = []()
    {
        auto* swipe = new SwipeControl();
        swipe->StartActions.PushBack(String("Pin"));
        swipe->EndActions.PushBack(String("Delete"));
        swipe->EndActions.PushBack(String("More"));
        swipe->Arrange(UiRect(0, 0, 300, 56));
        return swipe;
    };

    CHECK_SECTION("本体579 / 操作区布局");
    {
        SwipeControl* swipe = make();
        CHECK(swipe->ContentRect().X == 0);
        CHECK(swipe->StartActionRect(0).X == 0);
        CHECK(swipe->StartActionRect(0).Width == 72);
        CHECK(swipe->StartActionRect(1).IsEmpty());
        CHECK(swipe->EndActionRect(0).X == 156);
        CHECK(swipe->EndActionRect(1).X == 228);
        CHECK(swipe->EndActionRect(2).IsEmpty());
        delete swipe;
    }

    CHECK_SECTION("本体579 / 拖动展开与回调");
    {
        SwipeControl* swipe = make();
        Int32 openCalls = 0;
        Int32 actionSide = -1;
        Int32 actionIndex = -1;
        swipe->OpenChanged.Add([&openCalls](SwipeControl&, bool) { ++openCalls; });
        swipe->ActionInvoked.Add([&actionSide, &actionIndex](SwipeControl&, Int32 side,
                                                             Int32 index)
        {
            actionSide = side;
            actionIndex = index;
        });

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(100, 20);
        CHECK(swipe->OnMousePressed(press));
        MouseButtonEventArgs release;
        release.Button = UiMouseButton::Left;
        release.Position = UiPoint(170, 20);
        CHECK(swipe->OnMouseReleased(release));
        CHECK(swipe->IsOpen);
        CHECK(swipe->OpenAtStart);
        CHECK(openCalls == 1);
        CHECK(swipe->ContentRect().X == 72);

        press.Position = UiPoint(20, 20);
        CHECK(swipe->OnMousePressed(press));
        CHECK(actionSide == 0 && actionIndex == 0);
        CHECK(!swipe->IsOpen);

        press.Position = UiPoint(200, 20);
        CHECK(swipe->OnMousePressed(press));
        release.Position = UiPoint(100, 20);
        CHECK(swipe->OnMouseReleased(release));
        CHECK(swipe->IsOpen && !swipe->OpenAtStart);
        press.Position = UiPoint(240, 20);
        CHECK(swipe->OnMousePressed(press));
        CHECK(actionSide == 1 && actionIndex == 1);
        CHECK(!swipe->IsOpen);
        delete swipe;
    }

    CHECK_SECTION("本体579 / 键盘与禁用");
    {
        SwipeControl* swipe = make();
        Int32 calls = 0;
        swipe->ActionInvoked.Add([&calls](SwipeControl&, Int32, Int32) { ++calls; });
        KeyEventArgs key;
        key.Key = UiKey::Right;
        CHECK(swipe->OnKeyPressed(key));
        CHECK(swipe->IsOpen && swipe->OpenAtStart);
        key.Key = UiKey::Enter;
        CHECK(swipe->OnKeyPressed(key));
        CHECK(calls == 1);
        CHECK(!swipe->IsOpen);

        key.Key = UiKey::Left;
        CHECK(swipe->OnKeyPressed(key));
        CHECK(swipe->IsOpen && !swipe->OpenAtStart);
        key.Key = UiKey::Escape;
        CHECK(swipe->OnKeyPressed(key));
        CHECK(!swipe->IsOpen);

        swipe->IsEnabled = false;
        key.Key = UiKey::Right;
        CHECK(!swipe->OnKeyPressed(key));
        delete swipe;
    }

    CHECK_SECTION("本体579 / 渲染与 XAML");
    {
        UiSurface surface(300, 56);
        auto* swipe = new SwipeControl();
        swipe->StartActions.PushBack(String("Pin"));
        swipe->EndActions.PushBack(String("Delete"));
        swipe->Background = Drawing::Color::FromArgb(0xFFFF00FFu);
        swipe->StartActionColor = Drawing::Color::FromArgb(0xFF00FFFFu);
        swipe->Open(true);
        surface.SetRoot(swipe);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFF00FFFFu);
        CHECK(surface.Frame().Row(5)[static_cast<SizeType>(100)] == 0xFFFF00FFu);

        XamlContext context;
        UiSurface xamlSurface(300, 100);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><SwipeControl StartActions=\"Pin,Mute\" EndActions=\"Delete\"/>"
            "</StackPanel>"), xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* panel = dynamic_cast<StackPanel*>(xamlSurface.GetRoot());
        CHECK(panel != nullptr && panel->ChildCount() == 1);
        if (panel != nullptr)
        {
            auto* control = dynamic_cast<SwipeControl*>(panel->GetChildAt(0));
            CHECK(control != nullptr && control->StartActions.Count() == 2);
            CHECK(control != nullptr && control->EndActions.Count() == 1);
        }
    }
}
