// ============================================================================
//  第 422 批：鼠标滚轮路由与 ScrollViewer 滚动条
//  oracle：滚轮沿父链冒泡并滚动 3 行/格、越界钳制；滚动条按内容比例绘制；
//  滑块拖拽与轨道翻页改变偏移；隐藏滚动条后不再绘制且命中回落到内容。
// ============================================================================
#include "../ASL/Gui/Gui.h"

static void TestRound422()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体422 / 滚轮与偏移钳制");
    {
        UiSurface surface(100, 100);
        auto* viewer = new ScrollViewer();
        auto* content = new Border();
        content->DesiredHeight = 300;
        content->Background = Drawing::Color::Transparent;
        viewer->AddChild(content);
        surface.SetRoot(viewer);
        surface.Render();

        CHECK(viewer->ContentHeight == 300);
        CHECK(viewer->MaxOffset() == 200);
        CHECK(viewer->ScrollOffsetY == 0);

        CHECK(surface.HandleMouseWheel(50, 50, -120));
        CHECK(viewer->ScrollOffsetY > 0);
        CHECK(surface.HandleMouseWheel(50, 50, 120));
        CHECK(viewer->ScrollOffsetY == 0);

        for (Int32 index = 0; index < 20; ++index)
        {
            CHECK(surface.HandleMouseWheel(50, 50, -120));
        }
        CHECK(viewer->ScrollOffsetY == 200);

        viewer->ScrollTo(-5);
        CHECK(viewer->ScrollOffsetY == 0);
        viewer->ScrollTo(9999);
        CHECK(viewer->ScrollOffsetY == 200);

        // 内容不溢出时滚轮不被消费。
        viewer->ScrollTo(0);
        viewer->SetHeight(400);
        surface.Resize(100, 400);
        surface.Render();
        CHECK(!surface.HandleMouseWheel(50, 50, -120));
    }

    CHECK_SECTION("本体422 / 滚动条绘制与隐藏");
    {
        UiSurface surface(100, 100);
        auto* viewer = new ScrollViewer();
        auto* content = new Border();
        content->DesiredHeight = 300;
        viewer->AddChild(content);
        viewer->TrackColor = Drawing::Color::FromArgb(0xFF101010u);
        viewer->ThumbColor = Drawing::Color::FromArgb(0xFF808080u);
        surface.SetRoot(viewer);
        surface.Render();

        const UiRect thumb = viewer->GetThumbRect();
        CHECK(thumb.Width == 6);          // 8 - 两侧各 1
        CHECK(thumb.Height == 33);        // 100 * 100 / 300
        CHECK(thumb.Y == 0);
        CHECK(surface.Frame().Row(10)[95] == 0xFF808080u);
        CHECK(surface.Frame().Row(90)[95] == 0xFF101010u);

        viewer->ShowScrollBar = false;
        surface.Render();
        CHECK(surface.Frame().Row(10)[95] != 0xFF808080u);
        CHECK(surface.Frame().Row(90)[95] != 0xFF101010u);
    }

    CHECK_SECTION("本体422 / 滑块拖拽与轨道翻页");
    {
        UiSurface surface(100, 100);
        auto* viewer = new ScrollViewer();
        auto* content = new Border();
        content->DesiredHeight = 300;
        viewer->AddChild(content);
        surface.SetRoot(viewer);
        surface.Render();

        CHECK(surface.HandleMousePressed(95, 10, UiMouseButton::Left));
        CHECK(surface.HandleMouseMove(95, 60));
        CHECK(viewer->ScrollOffsetY > 0);
        CHECK(surface.HandleMouseReleased(95, 60, UiMouseButton::Left));
        const Int32 afterDrag = viewer->ScrollOffsetY;
        (void)surface.HandleMouseMove(95, 20);
        CHECK(viewer->ScrollOffsetY == afterDrag);

        viewer->ScrollTo(0);
        surface.Render();
        CHECK(surface.HandleMousePressed(95, 90, UiMouseButton::Left));
        (void)surface.HandleMouseReleased(95, 90, UiMouseButton::Left);
        CHECK(viewer->ScrollOffsetY == 100);   // 轨道翻一页 = 10 行
    }
}
