// ============================================================================
//  第 394 批：数据表格与属性表
//  oracle：像素检查表头/斑马纹/选中行/网格线，点击与 MoveSelection 驱动
//  选中变化；属性表检查名称列、值列、分隔线与测量。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound394()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体394 / 数据表格");
    {
        UiSurface surface(300, 120);
        auto* grid = new DataGrid();
        grid->Columns = {String("Name"), String("Status"), String("Owner")};
        grid->ColumnWidths = {100, 120, 80};
        grid->Rows = {{String("build"), String("ok"), String("ada")},
                      {String("deploy"), String("run"), String("lin")},
                      {String("verify"), String("wait"), String("sam")}};
        grid->HeaderHeight = 24;
        grid->RowHeight = 24;
        grid->HeaderBackground = Drawing::Color::FromArgb(0xFF333333u);
        grid->RowBackground = Drawing::Color::FromArgb(0xFF252526u);
        grid->AlternateRowBackground = Drawing::Color::FromArgb(0xFF2A2A2Au);
        grid->SelectedBackground = Drawing::Color::FromArgb(0xFF446688u);
        grid->GridLineColor = Drawing::Color::FromArgb(0xFF101010u);
        grid->Foreground = Drawing::Color::White;
        grid->HeaderForeground = Drawing::Color::FromArgb(0xFFCCCCCCu);
        Int32 selected = -1;
        (void)grid->AddSelectHandler(
            [&selected](DataGrid&, Int32 row) { selected = row; });
        surface.SetRoot(grid);
        surface.Render();

        CHECK(std::string(grid->GetTypeName()) == "DataGrid");
        CHECK(grid->GetDesiredSize().Width == 300);
        CHECK(grid->GetDesiredSize().Height == 96);
        CHECK(surface.Frame().Row(20)[60] == 0xFF333333u);
        CHECK(surface.Frame().Row(30)[10] == 0xFF252526u);
        CHECK(surface.Frame().Row(54)[10] == 0xFF2A2A2Au);
        CHECK(surface.Frame().Row(78)[10] == 0xFF252526u);
        CHECK(surface.Frame().Row(30)[100] == 0xFF101010u);
        CHECK(surface.Frame().Row(24)[150] == 0xFF101010u);

        SizeType headerText = 0;
        for (SizeType y = 6; y < 18; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 5; x < 95; ++x)
            {
                if (row[x] == 0xFFCCCCCCu) { ++headerText; }
            }
        }
        CHECK(headerText > 0);
        SizeType cellText = 0;
        for (SizeType y = 32; y < 40; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 5; x < 95; ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++cellText; }
            }
        }
        CHECK(cellText > 0);

        CHECK(surface.HandleMousePressed(150, 60, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(150, 60, UiMouseButton::Left));
        CHECK(grid->SelectedRow == 1);
        CHECK(selected == 1);
        surface.Render();
        CHECK(surface.Frame().Row(54)[10] == 0xFF446688u);

        // 第 458 批起表头点击会按该列排序（数据本来有序，顺序不变），
        // 因此按下被消费并返回 true；抬起仍不选中任何行。
        CHECK(surface.HandleMousePressed(150, 10, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(150, 10, UiMouseButton::Left)
              == false);
        CHECK(grid->SelectedRow == 1);

        grid->MoveSelection(1);
        CHECK(grid->SelectedRow == 2);
        CHECK(selected == 2);
        grid->MoveSelection(1);
        CHECK(grid->SelectedRow == 2);
        grid->MoveSelection(-10);
        CHECK(grid->SelectedRow == 0);
        CHECK(selected == 0);
        grid->MoveSelection(-1);
        CHECK(grid->SelectedRow == 0);
        grid->SetSelectedRow(-1);
        CHECK(grid->SelectedRow == -1);
        CHECK(selected == -1);

        grid->ClearRows();
        CHECK(grid->Rows.empty());
        CHECK(grid->SelectedRow == -1);
        grid->MoveSelection(1);
        CHECK(grid->SelectedRow == -1);
        CHECK(grid->MeasureOverride(UiSize(300, 120)).Height == 24);

        DataGrid empty;
        CHECK(empty.MeasureOverride(UiSize(300, 120)).Width == 320);
    }

    CHECK_SECTION("本体394 / 属性表");
    {
        UiSurface surface(260, 80);
        auto* table = new PropertyGrid();
        table->NameWidth = 100;
        table->RowHeight = 24;
        table->RowBackground = Drawing::Color::FromArgb(0xFF252526u);
        table->AlternateRowBackground = Drawing::Color::FromArgb(0xFF2A2A2Au);
        table->BorderColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        table->NameColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        table->ValueColor = Drawing::Color::FromArgb(0xFFF5F5F5u);
        table->Add(String("version"), String("2.4.0"));
        table->Add(String("channel"), String("stable"));
        table->Add(String("owner"), String("platform"));
        surface.SetRoot(table);
        surface.Render();

        CHECK(std::string(table->GetTypeName()) == "PropertyGrid");
        CHECK(surface.Frame().Row(5)[10] == 0xFF252526u);
        CHECK(surface.Frame().Row(30)[10] == 0xFF2A2A2Au);
        CHECK(surface.Frame().Row(54)[10] == 0xFF252526u);
        CHECK(surface.Frame().Row(10)[100] == 0xFF3F3F46u);
        CHECK(surface.Frame().Row(0)[150] == 0xFF3F3F46u);

        SizeType namePixels = 0;
        SizeType valuePixels = 0;
        for (SizeType y = 6; y < 18; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 5; x < 95; ++x)
            {
                if (row[x] == 0xFFB0B0B0u) { ++namePixels; }
            }
            for (SizeType x = 105; x < 200; ++x)
            {
                if (row[x] == 0xFFF5F5F5u) { ++valuePixels; }
            }
        }
        CHECK(namePixels > 0);
        CHECK(valuePixels > 0);

        const Int32 widest = GuiFont::MeasureWidth(ASL::StringView("platform"), 1);
        const UiSize measured = table->MeasureOverride(UiSize(260, 80));
        CHECK(measured.Width == 100 + widest + 16);
        CHECK(measured.Height == 72);

        table->Clear();
        CHECK(table->Entries.empty());
        CHECK(table->MeasureOverride(UiSize(260, 80)).Height == 0);
        surface.Render();
    }

    CHECK_SECTION("本体394 / 主题钩子");
    {
        const Drawing::Color accent = Drawing::Color::FromArgb(0xFF7C3AEDu);
        DataGrid grid;
        grid.ApplyThemeSurface(accent, Drawing::Color::Black,
                               Drawing::Color::White);
        CHECK(grid.HeaderBackground == accent);
        CHECK(grid.RowBackground == accent);
        CHECK(grid.GridLineColor == Drawing::Color::Black);
        CHECK(grid.AlternateRowBackground == Drawing::Color::White);
        grid.ApplyThemeForeground(Drawing::Color::White);
        CHECK(grid.Foreground == Drawing::Color::White);

        PropertyGrid table;
        table.ApplyThemeSurface(accent, Drawing::Color::Black,
                                Drawing::Color::White);
        CHECK(table.RowBackground == accent);
        CHECK(table.BorderColor == Drawing::Color::Black);
        CHECK(table.AlternateRowBackground == Drawing::Color::White);
        table.ApplyThemeForeground(Drawing::Color::White);
        CHECK(table.ValueColor == Drawing::Color::White);
    }
}
