// ============================================================================
//  第 562 批：TabControl 禁用标签的键盘/鼠标行为
//  oracle：键盘循环跳过禁用与折叠标签；点击禁用标签不切换选中页。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound562()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto makeTabs = []()
    {
        auto* control = new TabControl();
        for (Int32 index = 0; index < 4; ++index)
        {
            auto* tab = new TabItem();
            tab->Header = String("页") + String(std::to_string(index).c_str());
            control->AddTab(tab);
        }
        control->GetTab(1)->IsEnabled = false;
        control->GetTab(2)->Visibility = UiVisibility::Collapsed;
        return control;
    };

    CHECK_SECTION("本体562 / 键盘跳过禁用与折叠");
    {
        auto* control = makeTabs();
        CHECK(control->SelectedIndex == 0);
        KeyEventArgs right;
        right.Key = UiKey::Right;
        CHECK(control->OnKeyPressed(right));
        CHECK(control->SelectedIndex == 3);   // 1 禁用、2 折叠都跳过
        KeyEventArgs left;
        left.Key = UiKey::Left;
        CHECK(control->OnKeyPressed(left));
        CHECK(control->SelectedIndex == 0);
        KeyEventArgs end;
        end.Key = UiKey::End;
        CHECK(control->OnKeyPressed(end));
        CHECK(control->SelectedIndex == 3);
        KeyEventArgs home;
        home.Key = UiKey::Home;
        CHECK(control->OnKeyPressed(home));
        CHECK(control->SelectedIndex == 0);
    }

    CHECK_SECTION("本体562 / Ctrl+Tab 循环");
    {
        auto* control = makeTabs();
        KeyEventArgs cycle;
        cycle.Key = UiKey::Tab;
        cycle.Modifiers = GuiModifierKeys::Control;
        CHECK(control->OnKeyPressed(cycle));
        CHECK(control->SelectedIndex == 3);
    }

    CHECK_SECTION("本体562 / 点击禁用标签不切换");
    {
        auto* control = makeTabs();
        control->DesiredWidth = 320;
        control->DesiredHeight = 120;
        control->Arrange(UiRect(0, 0, 320, 120));
        // 第二个标签头的中心：宽度由文字与内边距决定，取近似 40 像素处
        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(40, 10);
        const Int32 before = control->SelectedIndex;
        control->OnMousePressed(press);
        CHECK(control->SelectedIndex == before);
    }
}
