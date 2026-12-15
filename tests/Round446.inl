// ============================================================================
//  第 446 批：ScrollBar 键盘与滚轮
//  oracle：方向键/翻页键/Home/End 改变 Value 并钳制；滚轮 3 步长；
//  无滚动余量时滚轮不消费；值变化通知只在真正变化时触发。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInteraction.h"

static void TestRound446()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体446 / 键盘与滚轮");
    {
        UiSurface surface(20, 100);
        auto* bar = new ScrollBar();
        bar->Maximum = 100;
        bar->ViewportSize = 20;
        bar->SmallChange = 2;
        Int32 changes = 0;
        bar->ValueChanged = [&changes](ScrollBar&) { ++changes; };
        surface.SetRoot(bar);
        surface.Render();

        CHECK(bar->IsFocusable());
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == bar);

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(bar->Value == 2);
        CHECK(surface.HandleKey(UiKey::PageDown, '\0'));
        CHECK(bar->Value == 22);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(bar->Value == 80);        // Maximum - ViewportSize
        CHECK(surface.HandleKey(UiKey::Up, '\0'));
        CHECK(bar->Value == 78);

        CHECK(surface.HandleMouseWheel(10, 50, -120));
        CHECK(bar->Value == 80);        // 78 + 6 被上限钳制
        CHECK(surface.HandleMouseWheel(10, 50, 120));
        CHECK(bar->Value == 74);

        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(bar->Value == 0);
        CHECK(surface.HandleKey(UiKey::PageUp, '\0'));
        CHECK(bar->Value == 0);         // 下限钳制
        CHECK(changes == 7);
    }

    CHECK_SECTION("本体446 / 无余量时不消费滚轮");
    {
        ScrollBar bar;
        bar.Maximum = 10;
        bar.ViewportSize = 20;
        MouseWheelEventArgs args;
        args.Delta = -120;
        CHECK(!bar.OnMouseWheel(args));
        CHECK(bar.Value == 0);
    }
}
