// ============================================================================
//  第 470 批：XAML 布局属性（Margin / Grid / Dock / Canvas）
//  oracle：Margin 与内边距参与布局矩形、Grid 行列定义与单元格定位、
//  DockPanel 停靠、Canvas 显式坐标。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound470()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体470 / Margin 参与布局");
    {
        XamlContext context;
        UiSurface surface(200, 120);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Border Width=\"100\" Height=\"40\" Margin=\"10,20,0,0\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 1);
        if (root == nullptr) { return; }
        auto* child = dynamic_cast<Border*>(root->GetChildAt(0));
        CHECK(child != nullptr);
        surface.Render();
        if (child == nullptr) { return; }
        CHECK(child->Margin.Left == 10);
        CHECK(child->Margin.Top == 20);
        CHECK(child->GetFinalRect().X == 10);
        CHECK(child->GetFinalRect().Y == 20);
    }

    CHECK_SECTION("本体470 / Grid 行列定义与单元格");
    {
        XamlContext context;
        UiSurface surface(300, 200);
        CHECK(XamlLoader::Apply(String(
            "<Grid>"
            "  <Grid.RowDefinitions>"
            "    <RowDefinition Height=\"40\"/>"
            "    <RowDefinition Height=\"*\"/>"
            "  </Grid.RowDefinitions>"
            "  <Grid.ColumnDefinitions>"
            "    <ColumnDefinition Width=\"100\"/>"
            "    <ColumnDefinition Width=\"2*\"/>"
            "  </Grid.ColumnDefinitions>"
            "  <TextBlock Grid.Row=\"1\" Grid.Column=\"1\" Text=\"cell\"/>"
            "  <TextBlock Grid.Row=\"0\" Grid.Column=\"0\" Text=\"corner\"/>"
            "</Grid>"), surface, context));
        CHECK(!context.HasErrors());
        auto* grid = dynamic_cast<Grid*>(surface.GetRoot());
        CHECK(grid != nullptr && grid->ChildCount() == 2);
        if (grid == nullptr) { return; }
        surface.Render();
        auto* cell = dynamic_cast<TextBlock*>(grid->GetChildAt(0));
        auto* corner = dynamic_cast<TextBlock*>(grid->GetChildAt(1));
        CHECK(cell != nullptr && corner != nullptr);
        if (cell == nullptr || corner == nullptr) { return; }
        CHECK(cell->GetFinalRect().X == 100);
        CHECK(cell->GetFinalRect().Y == 40);
        CHECK(cell->GetFinalRect().Width == 200);
        CHECK(cell->GetFinalRect().Height == 160);
        CHECK(corner->GetFinalRect().X == 0);
        CHECK(corner->GetFinalRect().Y == 0);
        CHECK(corner->GetFinalRect().Width == 100);
        CHECK(corner->GetFinalRect().Height == 40);
    }

    CHECK_SECTION("本体470 / DockPanel 停靠");
    {
        XamlContext context;
        UiSurface surface(200, 120);
        CHECK(XamlLoader::Apply(String(
            "<DockPanel>"
            "  <Button Dock=\"Top\" Content=\"top\" Height=\"30\"/>"
            "  <Button Dock=\"Left\" Content=\"left\" Width=\"40\"/>"
            "  <Button Content=\"fill\"/>"
            "</DockPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* dock = dynamic_cast<DockPanel*>(surface.GetRoot());
        CHECK(dock != nullptr && dock->ChildCount() == 3);
        if (dock == nullptr) { return; }
        surface.Render();
        auto* top = dynamic_cast<Button*>(dock->GetChildAt(0));
        auto* left = dynamic_cast<Button*>(dock->GetChildAt(1));
        auto* fill = dynamic_cast<Button*>(dock->GetChildAt(2));
        CHECK(top != nullptr && left != nullptr && fill != nullptr);
        if (top == nullptr || left == nullptr || fill == nullptr) { return; }
        CHECK(top->GetFinalRect().Y == 0);
        CHECK(top->GetFinalRect().Width == 200);
        CHECK(left->GetFinalRect().X == 0);
        CHECK(left->GetFinalRect().Y == 30);
        CHECK(fill->GetFinalRect().X == 40);
        CHECK(fill->GetFinalRect().Y == 30);
    }

    CHECK_SECTION("本体470 / Canvas 坐标");
    {
        XamlContext context;
        UiSurface surface(200, 120);
        CHECK(XamlLoader::Apply(String(
            "<Canvas>"
            "  <Border Canvas.Left=\"12\" Canvas.Top=\"18\" Width=\"40\" Height=\"30\"/>"
            "  <Border Canvas.Left=\"60\" Width=\"20\" Height=\"10\"/>"
            "</Canvas>"), surface, context));
        CHECK(!context.HasErrors());
        auto* canvas = dynamic_cast<Canvas*>(surface.GetRoot());
        CHECK(canvas != nullptr && canvas->ChildCount() == 2);
        if (canvas == nullptr) { return; }
        surface.Render();
        auto* first = dynamic_cast<Border*>(canvas->GetChildAt(0));
        auto* second = dynamic_cast<Border*>(canvas->GetChildAt(1));
        CHECK(first != nullptr && second != nullptr);
        if (first == nullptr || second == nullptr) { return; }
        CHECK(first->GetFinalRect().X == 12);
        CHECK(first->GetFinalRect().Y == 18);
        CHECK(first->GetFinalRect().Width == 40);
        CHECK(first->GetFinalRect().Height == 30);
        CHECK(second->GetFinalRect().X == 60);
        CHECK(second->GetFinalRect().Y == 0);
    }
}
