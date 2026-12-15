// ============================================================================
//  第 563 批：PipsPager / TwoPaneView / DropDownButton / ItemsRepeater / TeachingTip
//  oracle：分页圆点点击与环绕、双窗格三模式布局、下拉选择回填、虚拟化首可见行
//  与滚动、教学提示定位与关闭。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound563()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体563 / PipsPager");
    {
        PipsPager pager;
        pager.NumberOfPages = 4;
        pager.Measure(UiSize(200, 20));
        CHECK(pager.GetDesiredSize().Width == 4 * 8 + 3 * 6);
        pager.Arrange(UiRect(0, 0, 50, 10));
        CHECK(pager.PipRect(2).X == 2 * 14);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(2 * 14 + 4, 4);
        CHECK(pager.OnMousePressed(press));
        CHECK(pager.SelectedPageIndex == 2);

        KeyEventArgs right;
        right.Key = UiKey::Right;
        CHECK(pager.OnKeyPressed(right));
        CHECK(pager.SelectedPageIndex == 3);
        CHECK(pager.SetSelectedPage(4));      // 越界环绕到 0
        CHECK(pager.SelectedPageIndex == 0);
        CHECK(pager.SetSelectedPage(-1));     // 环绕到末页
        CHECK(pager.SelectedPageIndex == 3);
        KeyEventArgs home;
        home.Key = UiKey::Home;
        CHECK(pager.OnKeyPressed(home));
        CHECK(pager.SelectedPageIndex == 0);
    }

    CHECK_SECTION("本体563 / TwoPaneView 三种模式");
    {
        auto* view = new TwoPaneView();
        view->MinWideModeWidth = 600;
        view->MinTallModeHeight = 500;
        auto* pane1 = new Border();
        auto* pane2 = new Border();
        view->SetPane1(pane1);
        view->SetPane2(pane2);

        view->Pane1Length = 200;
        view->Measure(UiSize(800, 400));
        view->Arrange(UiRect(0, 0, 800, 400));
        CHECK(view->EffectiveMode == TwoPaneView::ViewMode::Wide);
        CHECK(pane1->GetFinalRect().Width == 200);
        CHECK(pane2->GetFinalRect().X == 200);
        CHECK(pane2->GetFinalRect().Width == 600);

        view->Measure(UiSize(400, 800));
        view->Arrange(UiRect(0, 0, 400, 800));
        CHECK(view->EffectiveMode == TwoPaneView::ViewMode::Tall);
        CHECK(pane1->GetFinalRect().Height == 400);
        CHECK(pane2->GetFinalRect().Y == 400);

        view->Priority = TwoPaneView::PanePriority::Pane2;
        view->Measure(UiSize(300, 300));
        view->Arrange(UiRect(0, 0, 300, 300));
        CHECK(view->EffectiveMode == TwoPaneView::ViewMode::Narrow);
        CHECK(pane2->GetFinalRect().Width == 300);
        CHECK(pane1->GetFinalRect().Width == 0);
    }

    CHECK_SECTION("本体563 / DropDownButton");
    {
        DropDownButton button;
        button.Text = String("选择");
        button.Items.PushBack(String("甲"));
        button.Items.PushBack(String("乙"));
        button.Arrange(UiRect(0, 0, 120, 28));
        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(20, 14);
        CHECK(button.OnMousePressed(press));
        CHECK(button.IsOpen);
        press.Position = UiPoint(20, 28 + 2 + 24 + 5);   // 第二行
        CHECK(button.OnMousePressed(press));
        CHECK(!button.IsOpen);
        CHECK(button.SelectedIndex == 1);
        CHECK(button.Text == String("乙"));

        KeyEventArgs down;
        down.Key = UiKey::Down;
        CHECK(button.OnKeyPressed(down));
        CHECK(button.SelectedIndex == 0);
        CHECK(button.Text == String("甲"));
    }

    CHECK_SECTION("本体563 / ItemsRepeater 虚拟化");
    {
        ItemsRepeater list;
        list.ItemCount = 100;
        list.ItemHeight = 20;
        list.Measure(UiSize(200, 100));
        list.Arrange(UiRect(0, 0, 200, 100));
        CHECK(list.ContentHeight() == 2000);
        CHECK(list.FirstVisibleIndex() == 0);
        CHECK(list.SetScrollOffset(200));
        CHECK(list.FirstVisibleIndex() == 10);
        CHECK(list.ItemRect(10).Y == 0);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(10, 45);
        CHECK(list.OnMousePressed(press));
        CHECK(list.SelectedIndex == 12);   // (45 + 200) / 20

        KeyEventArgs end;
        end.Key = UiKey::End;
        CHECK(list.OnKeyPressed(end));
        CHECK(list.SelectedIndex == 99);
        CHECK(list.ScrollOffset == list.MaxScroll());

        MouseWheelEventArgs wheel;
        wheel.Delta = 120;
        CHECK(list.OnMouseWheel(wheel));
        CHECK(list.ScrollOffset < list.MaxScroll());
    }

    CHECK_SECTION("本体563 / TeachingTip");
    {
        TeachingTip tip;
        tip.Target = UiRect(100, 50, 80, 30);
        tip.Placement = TeachingTip::TipPlacement::Bottom;
        tip.Title = String("提示");
        tip.Subtitle = String("这是说明");
        CHECK(tip.TipRect().X == 100 + (80 - 260) / 2);
        CHECK(tip.TipRect().Y == 50 + 30 + 8);
        tip.Open();
        CHECK(tip.IsOpen);
        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(tip.CloseButtonRect().X + 4,
                                 tip.CloseButtonRect().Y + 4);
        CHECK(tip.OnMousePressed(press));
        CHECK(!tip.IsOpen);
        tip.Open();
        KeyEventArgs escape;
        escape.Key = UiKey::Escape;
        CHECK(tip.OnKeyPressed(escape));
        CHECK(!tip.IsOpen);
    }

    CHECK_SECTION("本体563 / XAML 接入");
    {
        XamlContext context;
        UiSurface surface(800, 480);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <PipsPager NumberOfPages=\"3\" SelectedPageIndex=\"1\"/>"
            "  <TwoPaneView Pane1Length=\"120\" MinWideModeWidth=\"400\">"
            "    <Border/>"
            "    <Border/>"
            "  </TwoPaneView>"
            "  <DropDownButton Text=\"菜单\" IsOpen=\"True\"/>"
            "  <ItemsRepeater ItemCount=\"40\"/>"
            "  <TeachingTip Title=\"标题\" Subtitle=\"正文\" IsOpen=\"True\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 5);
        if (root == nullptr) { return; }
        auto* pager = dynamic_cast<PipsPager*>(root->GetChildAt(0));
        CHECK(pager != nullptr && pager->NumberOfPages == 3 &&
              pager->SelectedPageIndex == 1);
        auto* twoPane = dynamic_cast<TwoPaneView*>(root->GetChildAt(1));
        CHECK(twoPane != nullptr && twoPane->Pane1() != nullptr &&
              twoPane->Pane2() != nullptr && twoPane->Pane1Length == 120);
        auto* dropDown = dynamic_cast<DropDownButton*>(root->GetChildAt(2));
        CHECK(dropDown != nullptr && dropDown->Text == String("菜单") && dropDown->IsOpen);
        auto* repeater = dynamic_cast<ItemsRepeater*>(root->GetChildAt(3));
        CHECK(repeater != nullptr && repeater->ItemCount == 40);
        auto* tip = dynamic_cast<TeachingTip*>(root->GetChildAt(4));
        CHECK(tip != nullptr && tip->Title == String("标题") && tip->IsOpen);
    }
}
