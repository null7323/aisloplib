// ============================================================================
//  第 560 批：ControlBinding 目标析构感知与导航/分栏键盘
//  oracle：目标控件先销毁时不 UAF；Up/Down/Home/End/Escape/Enter 行为符合预期。
// ============================================================================
#include "../ASL/Gui/GuiBinding.h"
#include "../ASL/Gui/GuiXaml.h"

static void TestRound560()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体560 / 目标控件先于 ControlBinding 销毁");
    {
        ObservableValue<String> source(String("A"));
        BindingGroup group;
        {
            TextBlock target;
            group.BindText(source, target);
            CHECK(target.Text == String("A"));
        }
        // target 已销毁；group 析构与后续源变化都不得访问它
        source.Set(String("B"));
        CHECK(true);
    }

    CHECK_SECTION("本体560 / NavigationView 键盘导航");
    {
        auto* navigation = new NavigationView();
        navigation->AddHeader(String("分组"));
        navigation->AddItem(String("一"), new Border());
        navigation->AddItem(String("二"), new Border());
        navigation->AddItem(String("三"), new Border());
        CHECK(navigation->IsFocusable());
        CHECK(navigation->SelectedIndex == 1);   // 首个页面（0 是分组标题）

        KeyEventArgs down;
        down.Key = UiKey::Down;
        CHECK(navigation->OnKeyPressed(down));
        CHECK(navigation->SelectedIndex == 2);   // 跳过标题
        CHECK(navigation->OnKeyPressed(down));
        CHECK(navigation->SelectedIndex == 3);
        CHECK(navigation->OnKeyPressed(down));
        CHECK(navigation->SelectedIndex == 1);   // 回绕到首个页面

        KeyEventArgs end;
        end.Key = UiKey::End;
        CHECK(navigation->OnKeyPressed(end));
        CHECK(navigation->SelectedIndex == 3);
        KeyEventArgs home;
        home.Key = UiKey::Home;
        CHECK(navigation->OnKeyPressed(home));
        CHECK(navigation->SelectedIndex == 1);

        KeyEventArgs escape;
        escape.Key = UiKey::Escape;
        CHECK(navigation->OnKeyPressed(escape));
        CHECK(!navigation->IsPaneOpen);
        KeyEventArgs right;
        right.Key = UiKey::Right;
        CHECK(navigation->OnKeyPressed(right));
        CHECK(navigation->IsPaneOpen);
    }

    CHECK_SECTION("本体560 / SplitView 键盘开合");
    {
        auto* split = new SplitView();
        split->SetPane(new Border());
        split->SetContent(new Border());
        CHECK(split->IsFocusable());
        KeyEventArgs escape;
        escape.Key = UiKey::Escape;
        CHECK(split->OnKeyPressed(escape));
        CHECK(!split->IsPaneOpen);
        KeyEventArgs enter;
        enter.Key = UiKey::Enter;
        CHECK(split->OnKeyPressed(enter));
        CHECK(split->IsPaneOpen);
    }
}
