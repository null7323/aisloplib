// ============================================================================
//  第 445 批：Splitter 键盘调整
//  oracle：方向键/翻页键产生 Dragged 增量；累计位移按 [Minimum, Maximum] 钳制；
//  Home/End 到端点；超限时不再触发回调；鼠标拖拽与键盘共享同一累计状态。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInteraction.h"

static void TestRound445()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体445 / 键盘步进与端点");
    {
        UiSurface surface(100, 100);
        auto* splitter = new Splitter();
        splitter->Minimum = -5;
        splitter->Maximum = 20;
        splitter->SmallChange = 2;
        splitter->LargeChange = 10;
        Int32 events = 0;
        Int32 total = 0;
        Int32 lastDelta = 0;
        splitter->Dragged = [&](Splitter&, Int32 delta)
        {
            ++events;
            total += delta;
            lastDelta = delta;
        };
        surface.SetRoot(splitter);
        surface.Render();

        CHECK(splitter->IsFocusable());
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == splitter);

        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(lastDelta == 2);
        CHECK(surface.HandleKey(UiKey::PageUp, '\0'));
        CHECK(lastDelta == 10);
        CHECK(surface.HandleKey(UiKey::PageUp, '\0'));
        CHECK(lastDelta == 8);            // 只剩 8 到上限
        CHECK(total == 20);
        CHECK(events == 3);

        CHECK(surface.HandleKey(UiKey::Right, '\0'));   // 已在上限
        CHECK(events == 3);

        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(lastDelta == -25);
        CHECK(total == -5);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(lastDelta == 25);
        CHECK(total == 20);

        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(total == 18);
        CHECK(surface.HandleKey(UiKey::PageDown, '\0'));
        CHECK(total == 8);
        CHECK(events == 7);
    }

    CHECK_SECTION("本体445 / 鼠标与键盘共享累计");
    {
        UiSurface surface(100, 100);
        auto* splitter = new Splitter();
        splitter->Minimum = 0;
        splitter->Maximum = 15;
        Int32 events = 0;
        Int32 total = 0;
        splitter->Dragged = [&](Splitter&, Int32 delta)
        {
            ++events;
            total += delta;
        };
        surface.SetRoot(splitter);
        surface.Render();

        CHECK(surface.HandleMousePressed(50, 50, UiMouseButton::Left));
        CHECK(surface.HandleMouseMove(60, 50));
        CHECK(splitter->IsDragging());
        CHECK(total == 10);
        CHECK(surface.HandleMouseReleased(60, 50, UiMouseButton::Left));
        CHECK(!splitter->IsDragging());

        splitter->Reset();
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(total == 25);   // 10 + 15
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(events == 2);
    }
}
