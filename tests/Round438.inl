// ============================================================================
//  第 438 批：TabControl 键盘循环与 TabItem 助记符
//  oracle：TabControl 可聚焦；Ctrl+Tab / Ctrl+Shift+Tab 循环可见页并回绕；
//  Home/End/左右键跳过折叠页；TabItem 支持 Alt 助记符与可访问性名称回退。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiContainers.h"

static void TestRound438()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体438 / Tab 焦点与 Ctrl+Tab 循环");
    {
        UiSurface surface(240, 120);
        auto* tabs = new TabControl();
        auto* first = new TabItem();
        auto* second = new TabItem();
        auto* third = new TabItem();
        first->Header = String("One");
        second->Header = String("Two");
        third->Header = String("Three");
        tabs->AddTab(first);
        tabs->AddTab(second);
        tabs->AddTab(third);
        surface.SetRoot(tabs);
        surface.Render();

        CHECK(tabs->IsFocusable());
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == tabs);
        CHECK(tabs->SelectedIndex == 0);

        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::Tab, '\t'));
        CHECK(tabs->SelectedIndex == 1);
        CHECK(surface.HandleKey(UiKey::Tab, '\t'));
        CHECK(tabs->SelectedIndex == 2);
        CHECK(surface.HandleKey(UiKey::Tab, '\t'));
        CHECK(tabs->SelectedIndex == 0);   // 回绕

        surface.SetInputModifiers(GuiModifierKeys::Control | GuiModifierKeys::Shift);
        CHECK(surface.HandleKey(UiKey::Tab, '\t'));
        CHECK(tabs->SelectedIndex == 2);
        surface.SetInputModifiers(GuiModifierKeys::None);
    }

    CHECK_SECTION("本体438 / Home/End 与折叠页");
    {
        UiSurface surface(240, 120);
        auto* tabs = new TabControl();
        auto* first = new TabItem();
        auto* second = new TabItem();
        auto* third = new TabItem();
        first->Header = String("One");
        second->Header = String("Two");
        third->Header = String("Three");
        tabs->AddTab(first);
        tabs->AddTab(second);
        tabs->AddTab(third);
        third->SetVisibility(UiVisibility::Collapsed);
        surface.SetRoot(tabs);
        surface.Render();
        surface.SetFocusedElement(tabs);

        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(tabs->SelectedIndex == 1);   // 末个可见页
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(tabs->SelectedIndex == 0);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(tabs->SelectedIndex == 1);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(tabs->SelectedIndex == 1);   // 后面只有折叠页，保持不动
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(tabs->SelectedIndex == 0);
    }

    CHECK_SECTION("本体438 / TabItem 助记符与可访问性");
    {
        UiSurface surface(240, 120);
        auto* tabs = new TabControl();
        auto* first = new TabItem();
        auto* second = new TabItem();
        first->Header = String("Alpha");
        second->Header = String("Beta");
        tabs->AddTab(first);
        tabs->AddTab(second);
        second->SetAccessKey('b');

        CHECK(second->GetAutomationName() == String("Beta"));
        second->AutomationName = String("Second tab");
        CHECK(second->GetAutomationName() == String("Second tab"));

        surface.SetRoot(tabs);
        surface.Render();
        CHECK(tabs->SelectedIndex == 0);

        surface.SetInputModifiers(GuiModifierKeys::Alt);
        CHECK(surface.HandleKey(UiKey::None, 'b'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(tabs->SelectedIndex == 1);
        CHECK(second->IsSelected);
        CHECK(!first->IsSelected);
    }
}
