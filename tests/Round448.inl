// ============================================================================
//  第 448 批：SegmentedControl / Switch / RatingControl 键盘操作
//  oracle：分段左右/Home/End 与边界钳制；开关空格/回车/Alt 助记符切换；
//  评分方向键增减、Home 清零、End 满星；三者均参与 Tab 焦点遍历。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInteractiveMore.h"

static void TestRound448()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体448 / 分段控件");
    {
        UiSurface surface(240, 40);
        auto* segmented = new SegmentedControl();
        segmented->Segments.push_back(String("Day"));
        segmented->Segments.push_back(String("Week"));
        segmented->Segments.push_back(String("Month"));
        Int32 changes = 0;
        segmented->AddSelectionHandler(
            [&changes](SegmentedControl&, Int32) { ++changes; });
        surface.SetRoot(segmented);
        surface.Render();

        CHECK(segmented->IsFocusable());
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == segmented);
        CHECK(segmented->SelectedIndex == 0);

        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(segmented->SelectedIndex == 1);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(segmented->SelectedIndex == 2);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(segmented->SelectedIndex == 2);
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(segmented->SelectedIndex == 0);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(segmented->SelectedIndex == 0);
        CHECK(changes == 3);
    }

    CHECK_SECTION("本体448 / 开关");
    {
        UiSurface surface(100, 40);
        auto* toggle = new Switch();
        Int32 changes = 0;
        toggle->AddToggleHandler([&changes](Switch&, bool) { ++changes; });
        surface.SetRoot(toggle);
        surface.Render();

        CHECK(toggle->IsFocusable());
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == toggle);
        CHECK(surface.HandleKey(UiKey::Space, '\0'));
        CHECK(toggle->IsOn);
        CHECK(surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(!toggle->IsOn);
        CHECK(changes == 2);

        toggle->SetAccessKey('s');
        surface.SetInputModifiers(GuiModifierKeys::Alt);
        CHECK(surface.HandleKey(UiKey::None, 's'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(toggle->IsOn);
        CHECK(changes == 3);
    }

    CHECK_SECTION("本体448 / 星级评分");
    {
        UiSurface surface(160, 40);
        auto* rating = new RatingControl();
        rating->Max = 5;
        Int32 changes = 0;
        rating->AddRateHandler([&changes](RatingControl&, Int32) { ++changes; });
        surface.SetRoot(rating);
        surface.Render();

        CHECK(rating->IsFocusable());
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == rating);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(rating->Value == 1);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(rating->Value == 2);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(rating->Value == 5);
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(rating->Value == 0);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(rating->Value == 0);
        CHECK(changes == 4);
    }
}
