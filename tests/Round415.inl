// ============================================================================
//  第 415 批：Tab 焦点遍历
//  oracle：Tab 按树序循环、Shift+Tab 反向；IsTabStop=false、禁用与不可见
//  元素被跳过；焦点转移时旧 TextBox 失焦；SetFocusedElement(nullptr) 清空。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiTextEditor.h"

static void TestRound415()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体415 / Tab 与 Shift+Tab 循环");
    {
        UiSurface surface(200, 120);
        auto* panel = new StackPanel();
        auto* first = new TextBox();
        first->Text = String("first");
        auto* editor = new TextEditor();
        editor->Text = String("editor");
        auto* last = new TextBox();
        last->Text = String("last");
        panel->AddChild(first);
        panel->AddChild(editor);
        panel->AddChild(last);
        surface.SetRoot(panel);
        surface.Render();

        CHECK(surface.GetFocusedElement() == nullptr);
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == first);
        CHECK(first->HasFocus);

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == editor);
        CHECK(!first->HasFocus);

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == last);

        // 循环回到第一个。
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == first);

        // Shift+Tab 反向：从第一个回到最后一个。
        surface.SetInputModifiers(GuiModifierKeys::Shift);
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == last);
        surface.SetInputModifiers(GuiModifierKeys::None);
    }

    CHECK_SECTION("本体415 / IsTabStop 与禁用元素");
    {
        UiSurface surface(200, 120);
        auto* panel = new StackPanel();
        auto* first = new TextBox();
        auto* skipped = new TextBox();
        auto* hidden = new TextBox();
        panel->AddChild(first);
        panel->AddChild(skipped);
        panel->AddChild(hidden);
        skipped->IsTabStop = false;
        hidden->SetVisibility(UiVisibility::Collapsed);
        surface.SetRoot(panel);
        surface.Render();

        surface.SetFocusedElement(first);
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        // 只有 first 可遍历：再次 Tab 仍停在 first。
        CHECK(surface.GetFocusedElement() == first);

        skipped->IsTabStop = true;
        surface.Render();
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == skipped);

        skipped->SetIsEnabled(false);
        surface.Render();
        surface.SetFocusedElement(first);
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == first);
    }

    CHECK_SECTION("本体415 / 直接设置与清空焦点");
    {
        UiSurface surface(160, 80);
        auto* box = new TextBox();
        box->Text = String("focus");
        surface.SetRoot(box);
        surface.Render();
        surface.SetFocusedElement(box);
        CHECK(surface.GetFocusedElement() == box);
        CHECK(box->HasFocus);
        surface.SetFocusedElement(nullptr);
        CHECK(surface.GetFocusedElement() == nullptr);
        CHECK(!box->HasFocus);
    }
}
