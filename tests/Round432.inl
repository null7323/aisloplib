// ============================================================================
//  第 432 批：键盘焦点可视化
//  oracle：UiSurface 维护 IsKeyboardFocused；焦点虚线框绘制在 2 像素内缩处，
//  关闭 ShowFocusVisual 或禁用元素时消失；颜色/内缩可定制；焦点转移清除旧标记。
// ============================================================================
#include "../ASL/Gui/Gui.h"

static void TestRound432()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体432 / 焦点状态与虚线框");
    {
        UiSurface surface(120, 60);
        auto* box = new TextBox();
        surface.SetRoot(box);
        surface.Render();
        CHECK(!box->IsKeyboardFocused);

        surface.SetFocusedElement(box);
        CHECK(box->IsKeyboardFocused);
        CHECK(surface.GetFocusedElement() == box);
        surface.Render();
        CHECK(surface.Frame().Row(2)[2] == 0xFF0078D7u);   // 左上起点实线
        CHECK(surface.Frame().Row(2)[5] == 0xFF0078D7u);   // 4 实线内
        CHECK(surface.Frame().Row(2)[6] == 0xFF202020u);   // 间隔像素
        CHECK(surface.Frame().Row(2)[1] == 0xFF202020u);   // 内缩之外

        surface.SetFocusedElement(nullptr);
        CHECK(!box->IsKeyboardFocused);
        surface.Render();
        CHECK(surface.Frame().Row(2)[2] == 0xFF202020u);
    }

    CHECK_SECTION("本体432 / 关闭开关与禁用元素");
    {
        UiSurface surface(100, 40);
        auto* button = new Button();
        button->Text = String("OK");
        surface.SetRoot(button);
        surface.Render();
        surface.SetFocusedElement(button);
        surface.Render();
        CHECK(surface.Frame().Row(2)[2] == 0xFF0078D7u);

        button->ShowFocusVisual = false;
        surface.Render();
        CHECK(surface.Frame().Row(2)[2] != 0xFF0078D7u);
        CHECK(surface.Frame().Row(2)[2] == 0xFFE1E1E1u);   // 按钮常态底色

        button->ShowFocusVisual = true;
        button->IsEnabled = false;
        surface.Render();
        CHECK(surface.Frame().Row(2)[2] != 0xFF0078D7u);
    }

    CHECK_SECTION("本体432 / 自定义颜色与内缩");
    {
        UiSurface surface(120, 60);
        auto* box = new TextBox();
        box->FocusVisualColor = Drawing::Color::FromArgb(0xFFFF0000u);
        box->FocusVisualInset = 5;
        surface.SetRoot(box);
        surface.SetFocusedElement(box);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(2)[2] != 0xFFFF0000u);

        // 过大内缩被钳制到中心附近，不越界绘制（重绘不崩溃即可）
        box->FocusVisualInset = 1000;
        surface.Render();
        CHECK(box->FocusVisualInset == 1000);
        CHECK(surface.Frame().Row(29)[29] == 0xFFFF0000u);
    }

    CHECK_SECTION("本体432 / 焦点转移清除旧标记");
    {
        UiSurface surface(120, 120);
        auto* panel = new StackPanel();
        auto* first = new TextBox();
        auto* second = new TextBox();
        panel->AddChild(first);
        panel->AddChild(second);
        surface.SetRoot(panel);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(first->IsKeyboardFocused);
        CHECK(!second->IsKeyboardFocused);
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(!first->IsKeyboardFocused);
        CHECK(second->IsKeyboardFocused);
        surface.SetFocusedElement(nullptr);
        CHECK(!first->IsKeyboardFocused);
        CHECK(!second->IsKeyboardFocused);
    }
}
