// ============================================================================
//  第 595 批：DockingManager 四边停靠
//  oracle：边缘尺寸/隐藏影响中央矩形；分隔条拖动改尺寸；关闭通知与激活；
//  XAML 按 DockPanel.Dock 映射停靠边。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound595()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体595 / 四边布局与尺寸");
    {
        DockingManager manager;
        auto* left = new DockPane();
        left->Title = String("左");
        auto* top = new DockPane();
        auto* right = new DockPane();
        auto* bottom = new DockPane();
        auto* center = new DockPane();
        manager.SetPane(DockingManager::Edge::Left, left);
        manager.SetPane(DockingManager::Edge::Top, top);
        manager.SetPane(DockingManager::Edge::Right, right);
        manager.SetPane(DockingManager::Edge::Bottom, bottom);
        manager.SetPane(DockingManager::Edge::Center, center);
        manager.Measure(UiSize(800, 500));
        manager.Arrange(UiRect(0, 0, 800, 500));
        CHECK(manager.Pane(DockingManager::Edge::Left) == left);
        CHECK(left->GetFinalRect().Width == 120);
        CHECK(top->GetFinalRect().Height == 80);
        CHECK(right->GetFinalRect().X == 800 - 160);
        CHECK(bottom->GetFinalRect().Y == 500 - 80);
        CHECK(manager.CenterRect().X == 124);
        CHECK(manager.CenterRect().Y == 84);
        CHECK(manager.CenterRect().Width == 512);
        CHECK(manager.CenterRect().Height == 332);

        manager.SetEdgeVisible(DockingManager::Edge::Right, false);
        manager.Arrange(UiRect(0, 0, 800, 500));
        CHECK(manager.CenterRect().Width == 676);
        manager.SetEdgeSize(DockingManager::Edge::Left, 200);
        manager.Arrange(UiRect(0, 0, 800, 500));
        CHECK(manager.CenterRect().X == 204);
        CHECK(manager.CenterRect().Width == 596);
    }

    CHECK_SECTION("本体595 / 分隔条拖动与激活");
    {
        DockingManager manager;
        auto* left = new DockPane();
        manager.SetPane(DockingManager::Edge::Left, left);
        manager.Arrange(UiRect(0, 0, 600, 400));
        const UiRect splitter = manager.SplitterRect(DockingManager::Edge::Left);
        CHECK(splitter.X == 120 && splitter.Width == 4);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(splitter.X + 2, 200);
        CHECK(manager.OnMousePressed(press));
        MouseMoveEventArgs move;
        move.Position = UiPoint(200, 200);
        CHECK(manager.OnMouseMove(move));
        CHECK(manager.EdgeSize(DockingManager::Edge::Left) == 200);
        MouseButtonEventArgs release;
        release.Button = UiMouseButton::Left;
        manager.OnMouseReleased(release);

        CHECK(manager.SetActivePane(left));
        CHECK(left->IsActive && manager.ActivePane() == left);
        CHECK(manager.SetActivePane(nullptr));
        CHECK(!left->IsActive);
    }

    CHECK_SECTION("本体595 / 关闭通知与内容渲染");
    {
        auto* manager = new DockingManager();
        auto* left = new DockPane();
        auto* content = new Border();
        content->Background = Drawing::Color::FromArgb(0xFFFF0000u);
        left->SetContent(content);
        manager->SetPane(DockingManager::Edge::Left, left);
        Int32 closeCount = 0;
        (void)left->Closing.Add([&closeCount](DockPane&) { ++closeCount; });
        left->RequestClose();
        CHECK(closeCount == 1);

        manager->Arrange(UiRect(0, 0, 400, 300));
        UiSurface surface(400, 300);
        surface.SetRoot(manager);
        surface.Render();
        CHECK(surface.Frame().Row(150)[50] == 0xFFFF0000u);
    }

    CHECK_SECTION("本体595 / XAML 映射");
    {
        XamlContext context;
        UiSurface surface(600, 400);
        CHECK(XamlLoader::Apply(String(
            "<DockingManager>"
            "  <DockPane Title=\"左\" DockPanel.Dock=\"Left\"><Border/></DockPane>"
            "  <DockPane Title=\"上\" DockPanel.Dock=\"Top\"><Border/></DockPane>"
            "  <DockPane Title=\"右\" DockPanel.Dock=\"Right\"><Border/></DockPane>"
            "  <DockPane Title=\"下\" DockPanel.Dock=\"Bottom\"><Border/></DockPane>"
            "  <DockPane Title=\"中\"><Border/></DockPane>"
            "</DockingManager>"), surface, context));
        CHECK(!context.HasErrors());
        auto* manager = dynamic_cast<DockingManager*>(surface.GetRoot());
        CHECK(manager != nullptr);
        if (manager == nullptr) { return; }
        CHECK(manager->Pane(DockingManager::Edge::Left) != nullptr);
        CHECK(manager->Pane(DockingManager::Edge::Top) != nullptr);
        CHECK(manager->Pane(DockingManager::Edge::Right) != nullptr);
        CHECK(manager->Pane(DockingManager::Edge::Bottom) != nullptr);
        CHECK(manager->Pane(DockingManager::Edge::Center) != nullptr);
        CHECK(manager->Pane(DockingManager::Edge::Left)->Title == String("左"));
        CHECK(manager->Pane(DockingManager::Edge::Center)->Title == String("中"));
        CHECK(manager->Pane(DockingManager::Edge::Left)->Content() != nullptr);
    }
}
