// ============================================================================
//  第 413 批：ZIndex 绘制顺序与 Grid 行列跨度
//  oracle：ZIndex 大者覆盖小者，命中测试同样取最上层；跨行列的子元素
//  占据各跨度的矩形，越界跨度按网格边界钳制。
// ============================================================================
#include "../ASL/Gui/Gui.h"

static void TestRound413()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体413 / ZIndex 绘制与命中顺序");
    {
        const UInt32 red = 0xFFFF0000u;
        const UInt32 blue = 0xFF0000FFu;
        UiSurface surface(40, 40);
        auto* grid = new Grid();
        auto* redBorder = new Border();
        redBorder->Background = Drawing::Color::FromArgb(red);
        auto* blueBorder = new Border();
        blueBorder->Background = Drawing::Color::FromArgb(blue);
        grid->AddChild(redBorder);
        grid->AddChild(blueBorder);
        surface.SetRoot(grid);
        surface.Render();
        // 相同 ZIndex 按插入顺序：后加入的蓝色在上。
        CHECK(surface.Frame().Row(20)[20] == blue);
        CHECK(grid->HitTest(UiPoint(20, 20)) == blueBorder);

        blueBorder->ZIndex = -1;
        surface.Render();
        CHECK(surface.Frame().Row(20)[20] == red);
        CHECK(grid->HitTest(UiPoint(20, 20)) == redBorder);

        redBorder->ZIndex = 3;
        blueBorder->ZIndex = 7;
        surface.Render();
        CHECK(surface.Frame().Row(20)[20] == blue);
        CHECK(grid->HitTest(UiPoint(20, 20)) == blueBorder);
    }

    CHECK_SECTION("本体413 / Grid 行列跨度");
    {
        UiSurface surface(100, 50);
        auto* grid = new Grid();
        grid->AddColumn(GridLength::Pixels(40));
        grid->AddColumn(GridLength::Pixels(60));
        grid->AddRow(GridLength::Pixels(20));
        grid->AddRow(GridLength::Pixels(30));
        auto* wide = new Border();
        auto* tall = new Border();
        auto* single = new Border();
        auto* clamped = new Border();
        grid->AddChild(wide);
        grid->AddChild(tall);
        grid->AddChild(single);
        grid->AddChild(clamped);
        grid->SetCell(wide, 0, 0, 2, 1);
        grid->SetCell(tall, 1, 0, 1, 2);
        grid->SetCell(single, 0, 1);
        grid->SetCell(clamped, 1, 1, 5, 5);
        surface.SetRoot(grid);
        surface.Render();

        const UiRect wideRect = wide->GetFinalRect();
        CHECK(wideRect.X == 0 && wideRect.Y == 0);
        CHECK(wideRect.Width == 100 && wideRect.Height == 20);

        const UiRect tallRect = tall->GetFinalRect();
        CHECK(tallRect.X == 40 && tallRect.Y == 0);
        CHECK(tallRect.Width == 60 && tallRect.Height == 50);

        const UiRect singleRect = single->GetFinalRect();
        CHECK(singleRect.X == 0 && singleRect.Y == 20);
        CHECK(singleRect.Width == 40 && singleRect.Height == 30);

        // 超出网格的跨度按边界钳制。
        const UiRect clampedRect = clamped->GetFinalRect();
        CHECK(clampedRect.X == 40 && clampedRect.Y == 20);
        CHECK(clampedRect.Width == 60 && clampedRect.Height == 30);
    }

    CHECK_SECTION("本体413 / 默认单元格行为不变");
    {
        UiSurface surface(80, 40);
        auto* grid = new Grid();
        grid->AddColumn(GridLength::Star(1));
        grid->AddColumn(GridLength::Star(1));
        grid->AddRow(GridLength::Star(1));
        auto* left = new Border();
        auto* right = new Border();
        grid->AddChild(left);
        grid->AddChild(right);
        surface.SetRoot(grid);
        surface.Render();
        // 未调用 SetCell 时默认落在 (0,0)。
        CHECK(left->GetFinalRect().X == 0 && left->GetFinalRect().Width == 40);
        CHECK(right->GetFinalRect().X == 0 && right->GetFinalRect().Width == 40);
        grid->SetCell(right, 1, 0);
        surface.Render();
        CHECK(left->GetFinalRect().X == 0 && left->GetFinalRect().Width == 40);
        CHECK(right->GetFinalRect().X == 40 && right->GetFinalRect().Width == 40);
    }
}
