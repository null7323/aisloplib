// ============================================================================
//  第 498 批：Calendar Shift+方向键扩展区间
//  oracle：Shift+左右/上下逐日扩展、Shift+PageDown 跨月扩展、锚点固定为
//  区间起点、松开 Shift 后恢复单日选择并清除区间。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInputControls.h"

static void TestRound498()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体498 / Shift+左右与上下");
    {
        UiSurface surface(200, 180);
        auto* calendar = new Calendar();
        calendar->AllowRangeSelection = true;
        calendar->SetSelectedDate(2024, 1, 10);
        surface.SetRoot(calendar);
        surface.SetFocusedElement(calendar);

        surface.SetInputModifiers(GuiModifierKeys::Shift);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(calendar->HasRange);
        CHECK(calendar->SelectedDay == 11);
        CHECK(calendar->RangeStartDay == 10);
        CHECK(calendar->IsDayInRange(10) && calendar->IsDayInRange(11));

        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(calendar->SelectedDay == 12);
        CHECK(calendar->RangeStartDay == 10);

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(calendar->SelectedDay == 19);
        CHECK(calendar->RangeStartDay == 10);
        CHECK(calendar->IsDayInRange(15));

        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(calendar->SelectedDay == 18);
        CHECK(calendar->RangeStartDay == 10);
        surface.SetInputModifiers(GuiModifierKeys::None);

        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(calendar->SelectedDay == 19);
        CHECK(!calendar->HasRange);
    }

    CHECK_SECTION("本体498 / Shift+PageDown 跨月");
    {
        UiSurface surface(200, 180);
        auto* calendar = new Calendar();
        calendar->AllowRangeSelection = true;
        calendar->SetSelectedDate(2024, 1, 19);
        surface.SetRoot(calendar);
        surface.SetFocusedElement(calendar);

        surface.SetInputModifiers(GuiModifierKeys::Shift);
        CHECK(surface.HandleKey(UiKey::PageDown, '\0'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(calendar->Month == 2);
        CHECK(calendar->SelectedDay == 19);
        CHECK(calendar->HasRange);
        CHECK(calendar->IsDayInRange(1));
        CHECK(calendar->IsDayInRange(19));
        CHECK(!calendar->IsDayInRange(20));

        CHECK(surface.HandleKey(UiKey::PageDown, '\0'));
        CHECK(calendar->Month == 3);
        CHECK(calendar->SelectedDay == 19);
        CHECK(!calendar->HasRange);
    }
}
