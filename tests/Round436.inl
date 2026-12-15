// ============================================================================
//  第 436 批：NumericUpDown 焦点、文本输入、滚轮与提交
//  oracle：数字/负号启动编辑、回车提交并钳制、Esc 取消、退格删除；
//  编辑中滚轮先提交再步进；失焦自动提交；超长输入按上下界钳制。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInputControls.h"

static void TestRound436()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体436 / 文本编辑与提交");
    {
        UiSurface surface(160, 24);
        auto* number = new NumericUpDown();
        number->Value = 0;
        surface.SetRoot(number);
        surface.SetFocusedElement(number);
        CHECK(number->IsFocusable());
        CHECK(number->HasFocus);

        CHECK(surface.HandleKey(UiKey::None, '4'));
        CHECK(surface.HandleKey(UiKey::None, '2'));
        CHECK(number->IsEditing());
        CHECK(number->EditingText() == String("42"));
        CHECK(number->Value == 0);
        CHECK(number->CommitEdit());
        CHECK(number->Value == 42);
        CHECK(!number->IsEditing());

        number->OnKeyPressed(KeyEventArgs{UiKey::None, '9'});
        CHECK(number->IsEditing());
        CHECK(surface.HandleKey(UiKey::Escape, '\0'));
        CHECK(!number->IsEditing());
        CHECK(number->Value == 42);

        number->OnKeyPressed(KeyEventArgs{UiKey::None, '5'});
        number->OnKeyPressed(KeyEventArgs{UiKey::None, '0'});
        number->OnKeyPressed(KeyEventArgs{UiKey::Backspace, '\0'});
        number->OnKeyPressed(KeyEventArgs{UiKey::Enter, '\0'});
        CHECK(number->Value == 5);

        number->SetValue(10);
        number->OnKeyPressed(KeyEventArgs{UiKey::None, '-'});
        number->OnKeyPressed(KeyEventArgs{UiKey::None, '7'});
        number->OnKeyPressed(KeyEventArgs{UiKey::Enter, '\0'});
        CHECK(number->Value == 0);      // -7 钳制到下界
    }

    CHECK_SECTION("本体436 / 滚轮与失焦提交");
    {
        UiSurface surface(160, 60);
        auto* panel = new StackPanel();
        auto* number = new NumericUpDown();
        number->Value = 50;
        number->Step = 5;
        auto* next = new TextBox();
        panel->AddChild(number);
        panel->AddChild(next);
        surface.SetRoot(panel);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == number);
        CHECK(number->HasFocus);

        CHECK(surface.HandleMouseWheel(10, 10, -120));
        CHECK(number->Value == 45);
        CHECK(surface.HandleMouseWheel(10, 10, 120));
        CHECK(number->Value == 50);

        // 编辑中滚轮：先提交 7，再减 5
        number->OnKeyPressed(KeyEventArgs{UiKey::None, '7'});
        CHECK(surface.HandleMouseWheel(10, 10, -120));
        CHECK(number->Value == 2);
        CHECK(!number->IsEditing());

        // 失焦提交
        number->OnKeyPressed(KeyEventArgs{UiKey::None, '8'});
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == next);
        CHECK(!number->HasFocus);
        CHECK(number->Value == 8);
    }

    CHECK_SECTION("本体436 / 超长输入钳制");
    {
        NumericUpDown number;
        number.Minimum = 0;
        number.Maximum = 100;
        number.Value = 0;
        number.OnKeyPressed(KeyEventArgs{UiKey::None, '9'});
        for (Int32 index = 0; index < 12; ++index)
        {
            number.OnKeyPressed(KeyEventArgs{UiKey::None, '9'});
        }
        CHECK(number.EditingText().Length() == 11);
        number.OnKeyPressed(KeyEventArgs{UiKey::Enter, '\0'});
        CHECK(number.Value == 100);
        CHECK(number.EditingText().IsEmpty());
    }
}
