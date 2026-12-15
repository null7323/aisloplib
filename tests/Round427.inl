// ============================================================================
//  第 427 批：控件键盘可达性
//  oracle：Button 空格/回车点击、CheckBox 空格切换、RadioButton 空格/方向键/
//  Alt 助记符、Slider 步进与端点钳制、ComboBox 上下选择与展开收起；
//  这些控件均参与 Tab 焦点遍历。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiControls.h"

static void TestRound427()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体427 / Button 键盘激活");
    {
        UiSurface surface(240, 100);
        auto* panel = new StackPanel();
        auto* button = new Button();
        button->Text = String("OK");
        panel->AddChild(button);
        surface.SetRoot(panel);
        surface.Render();

        Int32 clicks = 0;
        button->AddClickHandler([&clicks](Button&) { ++clicks; });
        CHECK(button->IsFocusable());

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == button);
        CHECK(surface.HandleKey(UiKey::Space, '\0'));
        CHECK(clicks == 1);
        CHECK(surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(clicks == 2);

        button->SetIsEnabled(false);
        CHECK(!surface.HandleKey(UiKey::Space, '\0'));
        CHECK(clicks == 2);
    }

    CHECK_SECTION("本体427 / CheckBox 空格切换");
    {
        UiSurface surface(240, 100);
        auto* box = new CheckBox();
        box->Text = String("Agree");
        surface.SetRoot(box);
        surface.Render();

        CHECK(box->IsFocusable());
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == box);
        CHECK(surface.HandleKey(UiKey::Space, '\0'));
        CHECK(box->IsChecked);
        CHECK(surface.HandleKey(UiKey::Space, '\0'));
        CHECK(!box->IsChecked);
    }

    CHECK_SECTION("本体427 / RadioButton 方向键与助记符");
    {
        UiSurface surface(240, 180);
        auto* panel = new StackPanel();
        auto* first = new RadioButton();
        auto* second = new RadioButton();
        auto* third = new RadioButton();
        first->Text = String("A");
        second->Text = String("B");
        third->Text = String("C");
        first->GroupName = String("mode");
        second->GroupName = String("mode");
        third->GroupName = String("mode");
        panel->AddChild(first);
        panel->AddChild(second);
        panel->AddChild(third);
        surface.SetRoot(panel);
        surface.Render();

        Int32 firstOn = 0;
        Int32 secondOn = 0;
        Int32 firstOff = 0;
        first->CheckedChanged = [&](RadioButton&, bool on) { if (on) { ++firstOn; } else { ++firstOff; } };
        second->CheckedChanged = [&](RadioButton&, bool on) { if (on) { ++secondOn; } };

        CHECK(first->IsFocusable());
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == first);
        CHECK(surface.HandleKey(UiKey::Space, '\0'));
        CHECK(first->IsChecked);
        CHECK(firstOn == 1);

        // 焦点仍在 first，但选择基准跟随已选项：Right 依次 B、C、回到 A
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(!first->IsChecked);
        CHECK(second->IsChecked);
        CHECK(firstOff == 1);
        CHECK(secondOn == 1);

        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(third->IsChecked);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(first->IsChecked);
        CHECK(firstOn == 2);

        // Alt+B 助记符选中第二项
        second->SetAccessKey('b');
        surface.SetInputModifiers(GuiModifierKeys::Alt);
        CHECK(surface.HandleKey(UiKey::None, 'b'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(second->IsChecked);
        CHECK(!first->IsChecked);
    }

    CHECK_SECTION("本体427 / Slider 键盘步进");
    {
        UiSurface surface(240, 100);
        auto* slider = new Slider();
        slider->Minimum = 0.0;
        slider->Maximum = 100.0;
        slider->Value = 50.0;
        surface.SetRoot(slider);
        surface.Render();

        Int32 changes = 0;
        double lastValue = -1.0;
        slider->ValueChanged = [&](Slider&, double value) { ++changes; lastValue = value; };

        CHECK(slider->IsFocusable());
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == slider);

        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(slider->Value == 51.0);
        CHECK(changes == 1);
        CHECK(lastValue == 51.0);

        CHECK(surface.HandleKey(UiKey::PageUp, '\0'));
        CHECK(slider->Value == 61.0);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(slider->Value == 60.0);

        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(slider->Value == 100.0);
        const Int32 changesAtMax = changes;
        CHECK(surface.HandleKey(UiKey::Right, '\0'));   // 上限钳制，不重复通知
        CHECK(slider->Value == 100.0);
        CHECK(changes == changesAtMax);

        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(slider->Value == 0.0);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));    // 下限钳制
        CHECK(slider->Value == 0.0);
    }

    CHECK_SECTION("本体427 / ComboBox 键盘选择");
    {
        UiSurface surface(240, 120);
        auto* combo = new ComboBox();
        combo->Items.PushBack(String("One"));
        combo->Items.PushBack(String("Two"));
        combo->Items.PushBack(String("Three"));
        surface.SetRoot(combo);
        surface.Render();

        Int32 changes = 0;
        combo->SelectionChanged = [&changes](ComboBox&, Int32) { ++changes; };

        CHECK(combo->IsFocusable());
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == combo);

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(combo->SelectedIndex == 0);
        CHECK(changes == 1);
        CHECK(combo->SelectedItem() == String("One"));

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(combo->SelectedIndex == 1);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(combo->SelectedIndex == 2);
        CHECK(surface.HandleKey(UiKey::Up, '\0'));
        CHECK(combo->SelectedIndex == 1);
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(combo->SelectedIndex == 0);

        CHECK(surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(combo->IsDropDownOpen);
        CHECK(surface.HandleKey(UiKey::Escape, '\0'));
        CHECK(!combo->IsDropDownOpen);
    }

    CHECK_SECTION("本体427 / 键盘控件参与 Tab 顺序");
    {
        UiSurface surface(240, 200);
        auto* panel = new StackPanel();
        auto* button = new Button();
        auto* slider = new Slider();
        auto* combo = new ComboBox();
        panel->AddChild(button);
        panel->AddChild(slider);
        panel->AddChild(combo);
        surface.SetRoot(panel);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == button);
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == slider);
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == combo);
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == button);
    }
}
