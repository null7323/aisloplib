// ============================================================================
//  第 439 批：ToolTip 方位、偏移、跟随鼠标与字体缩放
//  oracle：Bottom/Top/Right/Left 四种摆放及越界翻转；OffsetX/OffsetY 生效；
//  FollowMouse 使用鼠标点 + 偏移；FontScale 参与测量与绘制；边界夹回父矩形。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInteraction.h"

static void TestRound439()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体439 / 四种方位");
    {
        UiSurface surface(200, 200);
        auto* panel = new StackPanel();
        auto* tip = new ToolTip();
        tip->Text = String("Hi");
        panel->AddChild(tip);
        surface.SetRoot(panel);
        surface.Render();

        tip->SetAnchor(UiRect(50, 50, 40, 20));
        tip->Placement = ToolTip::PlacementMode::Bottom;
        tip->Arrange(UiRect());
        CHECK(tip->GetFinalRect().X == 56);
        CHECK(tip->GetFinalRect().Y == 70);
        CHECK(tip->GetFinalRect().Width == 27);
        CHECK(tip->GetFinalRect().Height == 17);

        tip->Placement = ToolTip::PlacementMode::Top;
        tip->Arrange(UiRect());
        CHECK(tip->GetFinalRect().X == 56);
        CHECK(tip->GetFinalRect().Y == 33);

        tip->Placement = ToolTip::PlacementMode::Right;
        tip->Arrange(UiRect());
        CHECK(tip->GetFinalRect().X == 90);
        CHECK(tip->GetFinalRect().Y == 51);

        tip->Placement = ToolTip::PlacementMode::Left;
        tip->Arrange(UiRect());
        CHECK(tip->GetFinalRect().X == 23);
        CHECK(tip->GetFinalRect().Y == 51);
    }

    CHECK_SECTION("本体439 / 偏移、翻转与边界夹回");
    {
        UiSurface surface(200, 200);
        auto* panel = new StackPanel();
        auto* tip = new ToolTip();
        tip->Text = String("Hi");
        panel->AddChild(tip);
        surface.SetRoot(panel);
        surface.Render();

        tip->SetAnchor(UiRect(50, 50, 40, 20));
        tip->Placement = ToolTip::PlacementMode::Top;
        tip->OffsetY = 5;
        tip->Arrange(UiRect());
        CHECK(tip->GetFinalRect().Y == 28);

        // 下方放不下 → 翻到上方
        tip->Placement = ToolTip::PlacementMode::Bottom;
        tip->OffsetY = 0;
        tip->SetAnchor(UiRect(50, 190, 40, 5));
        tip->Arrange(UiRect());
        CHECK(tip->GetFinalRect().Y == 173);

        // 右侧越界 → 夹回父矩形内部
        tip->SetAnchor(UiRect(190, 50, 0, 20));
        tip->Arrange(UiRect());
        CHECK(tip->GetFinalRect().X == 173);
    }

    CHECK_SECTION("本体439 / 跟随鼠标与字体缩放");
    {
        UiSurface surface(200, 200);
        auto* panel = new StackPanel();
        auto* tip = new ToolTip();
        tip->Text = String("Hi");
        panel->AddChild(tip);
        surface.SetRoot(panel);
        surface.Render();

        tip->FollowMouse = true;
        tip->SetMousePosition(UiPoint(10, 10));
        tip->OffsetX = 8;
        tip->OffsetY = 16;
        tip->Arrange(UiRect());
        CHECK(tip->GetFinalRect().X == 18);
        CHECK(tip->GetFinalRect().Y == 26);

        ToolTip scaled;
        scaled.Text = String("Hi");
        scaled.FontScale = 2;
        const UiSize size = scaled.MeasureOverride(UiSize(0, 0));
        CHECK(size.Width == 38);
        CHECK(size.Height == 24);

        ToolTip elided;
        elided.Text = String("Hello");
        elided.MaxWidth = 25;
        CHECK(elided.MeasureOverride(UiSize(0, 0)).Width == 25);
    }

    CHECK_SECTION("本体439 / 显示延迟保持");
    {
        ToolTip tip;
        tip.Text = String("tip");
        tip.ShowDelayMs = 500;
        CHECK(!tip.IsOpen());
        tip.Advance(300);
        CHECK(!tip.IsOpen());
        tip.Advance(200);
        CHECK(tip.IsOpen());
        tip.IsHovered = false;
        tip.Advance(16);
        CHECK(!tip.IsOpen());
    }
}
