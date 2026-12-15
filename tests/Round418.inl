// ============================================================================
//  第 418 批：AccessKey 键盘助记符
//  oracle：Alt+字符触发可见且启用元素的 OnAccessKey；大小写不敏感；
//  无 Alt / 禁用 / 折叠时不触发；Button 点击与 CheckBox 切换语义正确。
// ============================================================================
#include "../ASL/Gui/Gui.h"

static void TestRound418()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体418 / Alt 助记符触发按钮");
    {
        UiSurface surface(240, 120);
        auto* panel = new StackPanel();
        auto* save = new Button();
        save->Text = String("Save");
        save->SetAccessKey('S');
        Int32 clickCount = 0;
        save->AddClickHandler([&clickCount](Button&) { ++clickCount; });
        panel->AddChild(save);
        surface.SetRoot(panel);
        surface.Render();

        CHECK(save->AccessKey == 's');   // 自动转小写
        save->SetAccessKey('\t');        // 非法字符按无
        CHECK(save->AccessKey == '\0');
        save->SetAccessKey('S');

        // 没有 Alt：不触发。
        CHECK(!surface.HandleKey(UiKey::None, 's'));
        CHECK(clickCount == 0);

        surface.SetInputModifiers(GuiModifierKeys::Alt);
        CHECK(surface.HandleKey(UiKey::None, 'S'));
        CHECK(clickCount == 1);
        CHECK(surface.HandleKey(UiKey::None, 's'));
        CHECK(clickCount == 2);
    }

    CHECK_SECTION("本体418 / 禁用与折叠不响应");
    {
        UiSurface surface(240, 120);
        auto* panel = new StackPanel();
        auto* save = new Button();
        save->SetAccessKey('S');
        Int32 clickCount = 0;
        save->AddClickHandler([&clickCount](Button&) { ++clickCount; });
        panel->AddChild(save);
        surface.SetRoot(panel);
        surface.Render();
        surface.SetInputModifiers(GuiModifierKeys::Alt);

        save->SetIsEnabled(false);
        CHECK(!surface.HandleKey(UiKey::None, 's'));
        CHECK(clickCount == 0);

        save->SetIsEnabled(true);
        save->SetVisibility(UiVisibility::Collapsed);
        surface.Render();
        CHECK(!surface.HandleKey(UiKey::None, 's'));
        CHECK(clickCount == 0);
    }

    CHECK_SECTION("本体418 / CheckBox 助记符切换");
    {
        UiSurface surface(240, 120);
        auto* check = new CheckBox();
        check->Text = String("Remember");
        check->SetAccessKey('R');
        Int32 changes = 0;
        check->AddCheckedHandler([&changes](CheckBox&, bool) { ++changes; });
        surface.SetRoot(check);
        surface.Render();
        surface.SetInputModifiers(GuiModifierKeys::Alt);

        CHECK(surface.HandleKey(UiKey::None, 'r'));
        CHECK(check->IsChecked);
        CHECK(changes == 1);
        CHECK(surface.HandleKey(UiKey::None, 'R'));
        CHECK(!check->IsChecked);
        CHECK(changes == 2);
    }
}
