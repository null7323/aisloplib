// ============================================================================
//  第 512 批：NumericUpDown 前缀/后缀与回绕
//  oracle：DisplayText 拼接前后缀且不影响解析、StepBy 按倍数步进、
//  回绕在区间两端循环（含大步数）、关闭回绕时仍钳制、反向区间的确定行为。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInputControls.h"

static void TestRound512()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体512 / 前后缀");
    {
        NumericUpDown control;
        control.Minimum = 0;
        control.Maximum = 100;
        control.SetValue(5);
        CHECK(control.DisplayText() == String("5"));

        control.Prefix = String("$");
        control.Suffix = String(" USD");
        CHECK(control.DisplayText() == String("$5 USD"));

        // 编辑态显示原始缓冲，前后缀不参与解析
        CHECK(control.OnKeyPressed(KeyEventArgs{UiKey::None, '7'}));
        CHECK(control.EditingText() == String("7"));
        CHECK(control.DisplayText() == String("7"));
        CHECK(control.CommitEdit());
        CHECK(control.Value == 7);
        CHECK(control.DisplayText() == String("$7 USD"));
    }

    CHECK_SECTION("本体512 / StepBy");
    {
        NumericUpDown control;
        control.Minimum = 0;
        control.Maximum = 100;
        control.Step = 2;
        control.SetValue(5);
        control.StepBy(3);
        CHECK(control.Value == 11);
        control.StepBy(-4);
        CHECK(control.Value == 3);
        control.StepBy(1000);
        CHECK(control.Value == 100);
    }

    CHECK_SECTION("本体512 / 回绕");
    {
        NumericUpDown control;
        control.Minimum = 0;
        control.Maximum = 10;
        control.Step = 1;
        control.IsWrapEnabled = true;
        control.SetValue(10);
        control.StepBy(1);
        CHECK(control.Value == 0);
        control.StepBy(-1);
        CHECK(control.Value == 10);

        control.SetValue(9);
        control.StepBy(5);   // 14 -> 0 + (14-10-1)%11 = 3
        CHECK(control.Value == 3);

        control.IsWrapEnabled = false;
        control.SetValue(10);
        control.StepBy(1);
        CHECK(control.Value == 10);
        control.StepBy(-20);
        CHECK(control.Value == 0);
    }

    CHECK_SECTION("本体512 / 滚轮与反向区间");
    {
        UiSurface surface(120, 40);
        auto* control = new NumericUpDown();
        control->Minimum = 0;
        control->Maximum = 10;
        control->Step = 1;
        control->IsWrapEnabled = true;
        control->SetValue(10);
        surface.SetRoot(control);
        surface.Render();
        CHECK(surface.HandleMouseWheel(10, 10, 120));
        CHECK(control->Value == 0);

        NumericUpDown reversed;
        reversed.Minimum = 5;
        reversed.Maximum = 1;
        reversed.SetValue(3);
        CHECK(reversed.Value == 5);
        reversed.StepBy(10);
        CHECK(reversed.Value == 5);
    }
}
