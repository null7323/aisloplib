// ============================================================================
//  第 430 批：ScrollViewer 水平滚动
//  oracle：CanScrollHorizontally 下内容按自然宽度测量、MaxOffsetX 钳制；
//  Shift+滚轮与仅横向溢出时滚轮横向滚动；水平滑块绘制/拖拽/轨道翻页；
//  方向键纵向、左右键横向；默认关闭时行为与第 422 批一致。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiControls.h"

static void TestRound430()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体430 / 水平测量与偏移");
    {
        UiSurface surface(100, 100);
        auto* viewer = new ScrollViewer();
        auto* content = new Border();
        content->DesiredWidth = 300;
        content->DesiredHeight = 300;
        viewer->CanScrollHorizontally = true;
        viewer->AddChild(content);
        surface.SetRoot(viewer);
        surface.Render();

        CHECK(viewer->ContentWidth == 300);
        CHECK(viewer->MaxOffsetX() == 200);
        CHECK(viewer->HasHorizontalScrollBar());

        viewer->ScrollToX(-10);
        CHECK(viewer->ScrollOffsetX == 0);
        viewer->ScrollToX(9999);
        CHECK(viewer->ScrollOffsetX == 200);
        viewer->ScrollLeft(50);
        CHECK(viewer->ScrollOffsetX == 150);
        viewer->ScrollRight(50);
        CHECK(viewer->ScrollOffsetX == 200);
        viewer->ScrollToX(0);
    }

    CHECK_SECTION("本体430 / Shift 滚轮与仅横向滚动");
    {
        UiSurface surface(100, 100);
        auto* viewer = new ScrollViewer();
        auto* content = new Border();
        content->DesiredWidth = 300;
        content->DesiredHeight = 300;
        viewer->CanScrollHorizontally = true;
        viewer->AddChild(content);
        surface.SetRoot(viewer);
        surface.Render();

        surface.SetInputModifiers(GuiModifierKeys::Shift);
        CHECK(surface.HandleMouseWheel(50, 50, -120));
        CHECK(viewer->ScrollOffsetX == 36);          // 6 像素前进量 × 6
        CHECK(viewer->ScrollOffsetY == 0);
        CHECK(surface.HandleMouseWheel(50, 50, 120));
        CHECK(viewer->ScrollOffsetX == 0);
        surface.SetInputModifiers(GuiModifierKeys::None);

        CHECK(surface.HandleMouseWheel(50, 50, -120));
        CHECK(viewer->ScrollOffsetY > 0);            // 无 Shift 仍走纵向
        CHECK(viewer->ScrollOffsetX == 0);

        // 仅横向溢出：无 Shift 也滚横向
        UiSurface narrow(100, 100);
        auto* horizontalOnly = new ScrollViewer();
        auto* wide = new Border();
        wide->DesiredWidth = 300;
        wide->DesiredHeight = 100;
        horizontalOnly->CanScrollHorizontally = true;
        horizontalOnly->AddChild(wide);
        narrow.SetRoot(horizontalOnly);
        narrow.Render();
        CHECK(horizontalOnly->MaxOffset() == 0);
        CHECK(narrow.HandleMouseWheel(50, 50, -120));
        CHECK(horizontalOnly->ScrollOffsetX == 36);
        CHECK(horizontalOnly->ScrollOffsetY == 0);
    }

    CHECK_SECTION("本体430 / 水平滚动条绘制与拖拽");
    {
        UiSurface surface(100, 100);
        auto* viewer = new ScrollViewer();
        auto* content = new Border();
        content->DesiredWidth = 300;
        content->DesiredHeight = 300;
        viewer->CanScrollHorizontally = true;
        viewer->TrackColor = Drawing::Color::FromArgb(0xFF101010u);
        viewer->ThumbColor = Drawing::Color::FromArgb(0xFF808080u);
        viewer->AddChild(content);
        surface.SetRoot(viewer);
        surface.Render();

        const UiRect thumb = viewer->GetHorizontalThumbRect();
        CHECK(thumb.Width == 33);
        CHECK(thumb.Height == 6);
        CHECK(thumb.X == 0);
        CHECK(surface.Frame().Row(95)[10] == 0xFF808080u);
        CHECK(surface.Frame().Row(95)[90] == 0xFF101010u);

        CHECK(surface.HandleMousePressed(10, 95, UiMouseButton::Left));
        CHECK(surface.HandleMouseMove(60, 95));
        CHECK(viewer->ScrollOffsetX > 0);
        const Int32 afterDrag = viewer->ScrollOffsetX;
        CHECK(surface.HandleMouseReleased(60, 95, UiMouseButton::Left));
        (void)surface.HandleMouseMove(10, 95);
        CHECK(viewer->ScrollOffsetX == afterDrag);

        // 轨道翻页（点滑块右侧）
        viewer->ScrollToX(0);
        surface.Render();
        CHECK(surface.HandleMousePressed(80, 95, UiMouseButton::Left));
        (void)surface.HandleMouseReleased(80, 95, UiMouseButton::Left);
        CHECK(viewer->ScrollOffsetX == 100);
    }

    CHECK_SECTION("本体430 / 键盘滚动");
    {
        UiSurface surface(100, 100);
        auto* viewer = new ScrollViewer();
        auto* content = new Border();
        content->DesiredWidth = 300;
        content->DesiredHeight = 300;
        viewer->CanScrollHorizontally = true;
        viewer->AddChild(content);
        surface.SetRoot(viewer);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == viewer);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(viewer->ScrollOffsetY > 0);
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(viewer->ScrollOffsetY == 0);

        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(viewer->ScrollOffsetX == 36);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(viewer->ScrollOffsetX == 0);

        CHECK(surface.HandleKey(UiKey::PageDown, '\0'));
        CHECK(viewer->ScrollOffsetY == 100);
        CHECK(surface.HandleKey(UiKey::PageUp, '\0'));
        CHECK(viewer->ScrollOffsetY == 0);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(viewer->ScrollOffsetY == 200);
    }

    CHECK_SECTION("本体430 / 默认关闭横向滚动");
    {
        UiSurface surface(100, 100);
        auto* viewer = new ScrollViewer();
        auto* content = new Border();
        content->DesiredWidth = 300;
        content->DesiredHeight = 300;
        viewer->AddChild(content);
        surface.SetRoot(viewer);
        surface.Render();

        CHECK(!viewer->HasHorizontalScrollBar());
        CHECK(viewer->GetHorizontalThumbRect().Width == 0);
        CHECK(surface.HandleMouseWheel(50, 50, -120));
        CHECK(viewer->ScrollOffsetY > 0);
        CHECK(viewer->ScrollOffsetX == 0);
    }
}
