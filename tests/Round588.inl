// ============================================================================
//  第 588 批：RefreshContainer 下拉刷新容器
//  oracle：初始布局、拖动进度与钳制、阈值触发/回弹、刷新状态回调、
//          键盘 Ctrl+R、渲染与 XAML。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound588()
{
    using namespace ASL;
    using namespace ASL::Gui;

    const auto make = [](Int32 width, Int32 height)
    {
        auto* refresh = new RefreshContainer();
        auto* content = new Border();
        content->DesiredWidth = width;
        content->DesiredHeight = height;
        content->Background = Drawing::Color::FromArgb(0xFF00FF00u);
        refresh->SetContent(content);
        refresh->Measure(UiSize(width, height + refresh->IndicatorHeight));
        refresh->Arrange(UiRect(0, 0, width, height));
        return refresh;
    };

    CHECK_SECTION("刷新588 / 初始布局与拖动进度");
    {
        RefreshContainer* refresh = make(200, 100);
        CHECK(refresh->ChildCount() == 1);
        CHECK(refresh->Content() != nullptr);
        CHECK(!refresh->IsRefreshing);
        CHECK(refresh->ContentShift() == 0);
        CHECK(refresh->ContentRect().Y == 0);
        CHECK(refresh->ContentRect().Height == 100);
        CHECK(refresh->IndicatorRect().IsEmpty());
        CHECK(refresh->PullProgress() == 0.0f);

        MouseButtonEventArgs press;
        press.Position = UiPoint(10, 10);
        press.Button = UiMouseButton::Left;
        (void)refresh->OnMousePressed(press);
        MouseMoveEventArgs move;
        move.Position = UiPoint(10, 42);
        CHECK(refresh->OnMouseMove(move));
        CHECK(refresh->PullDistance == 32);
        CHECK(refresh->ContentShift() == 32);
        CHECK(refresh->ContentRect().Y == 32);
        CHECK(refresh->IndicatorRect().Height == 32);
        CHECK(refresh->PullProgress() == 0.5f);
        refresh->Arrange(UiRect(0, 0, 200, 100));
        CHECK(refresh->Content()->GetFinalRect().Y == 32);

        move.Position = UiPoint(10, 400);
        CHECK(refresh->OnMouseMove(move));
        CHECK(refresh->PullDistance == refresh->MaxPullDistance);
        CHECK(refresh->ContentShift() == refresh->MaxPullDistance);

        // 小位移不进入拖动
        RefreshContainer* small = make(200, 100);
        MouseButtonEventArgs smallPress;
        smallPress.Position = UiPoint(10, 10);
        (void)small->OnMousePressed(smallPress);
        MouseMoveEventArgs smallMove;
        smallMove.Position = UiPoint(10, 14);
        CHECK(!small->OnMouseMove(smallMove));
        CHECK(small->PullDistance == 0);
        delete small;
        delete refresh;
    }

    CHECK_SECTION("刷新588 / 阈值触发与回弹");
    {
        RefreshContainer* refresh = make(200, 100);
        Int32 requested = 0;
        Int32 changedTrue = 0;
        Int32 changedFalse = 0;
        refresh->RefreshRequested.Add([&](RefreshContainer&) { ++requested; });
        refresh->RefreshingChanged.Add([&](RefreshContainer&, bool value)
        {
            if (value) { ++changedTrue; }
            else { ++changedFalse; }
        });
        MouseButtonEventArgs press;
        press.Position = UiPoint(10, 10);
        (void)refresh->OnMousePressed(press);
        MouseMoveEventArgs move;
        move.Position = UiPoint(10, 30);
        (void)refresh->OnMouseMove(move);
        MouseButtonEventArgs release;
        release.Position = UiPoint(10, 30);
        CHECK(refresh->OnMouseReleased(release));
        CHECK(!refresh->IsRefreshing);
        CHECK(refresh->PullDistance == 0);
        CHECK(requested == 0 && changedTrue == 0);

        (void)refresh->OnMousePressed(press);
        move.Position = UiPoint(10, 90);
        (void)refresh->OnMouseMove(move);
        CHECK(refresh->PullDistance == 80);
        CHECK(refresh->OnMouseReleased(release));
        CHECK(refresh->IsRefreshing);
        CHECK(requested == 1 && changedTrue == 1);
        CHECK(refresh->ContentShift() == refresh->IndicatorHeight);
        CHECK(refresh->ContentRect().Y == refresh->IndicatorHeight);
        CHECK(refresh->PullProgress() == 1.0f);
        refresh->Arrange(UiRect(0, 0, 200, 100));
        CHECK(refresh->Content()->GetFinalRect().Y == refresh->IndicatorHeight);

        // 刷新中不响应拖动
        MouseMoveEventArgs ignored;
        ignored.Position = UiPoint(10, 200);
        CHECK(!refresh->OnMouseMove(ignored));
        CHECK(!refresh->BeginRefresh());
        CHECK(refresh->EndRefresh());
        CHECK(!refresh->EndRefresh());
        CHECK(changedFalse == 1);
        CHECK(!refresh->IsRefreshing);
        CHECK(refresh->ContentShift() == 0);
        delete refresh;
    }

    CHECK_SECTION("刷新588 / 键盘与渲染");
    {
        RefreshContainer* refresh = make(200, 100);
        KeyEventArgs key;
        key.Character = 'r';
        key.Modifiers = GuiModifierKeys::Control;
        CHECK(refresh->OnKeyPressed(key));
        CHECK(refresh->IsRefreshing);
        KeyEventArgs plain;
        plain.Character = 'r';
        CHECK(!refresh->OnKeyPressed(plain));
        delete refresh;

        UiSurface surface(200, 120);
        auto* view = new RefreshContainer();
        auto* content = new Border();
        content->DesiredWidth = 200;
        content->DesiredHeight = 120;
        content->Background = Drawing::Color::FromArgb(0xFF00FF00u);
        view->SetContent(content);
        view->IndicatorBackground = Drawing::Color::FromArgb(0xFFFF00FFu);
        view->ProgressColor = Drawing::Color::FromArgb(0xFF0000FFu);
        CHECK(view->BeginRefresh());
        surface.SetRoot(view);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF00FFu);
        CHECK(surface.Frame().Row(45)[5] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(33)[20] == 0xFF0000FFu);

        XamlContext context;
        UiSurface xamlSurface(300, 200);
        CHECK(XamlLoader::Apply(String(
            "<RefreshContainer PullThreshold=\"80\" IndicatorHeight=\"32\" "
            "MaxPullDistance=\"150\" IsRefreshing=\"True\"><Border Height=\"100\"/></RefreshContainer>"),
            xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* xamlRefresh = dynamic_cast<RefreshContainer*>(xamlSurface.GetRoot());
        CHECK(xamlRefresh != nullptr);
        if (xamlRefresh != nullptr)
        {
            CHECK(xamlRefresh->PullThreshold == 80);
            CHECK(xamlRefresh->IndicatorHeight == 32);
            CHECK(xamlRefresh->MaxPullDistance == 150);
            CHECK(xamlRefresh->IsRefreshing);
            CHECK(xamlRefresh->ChildCount() == 1);
        }
    }
}
