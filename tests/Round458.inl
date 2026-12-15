// ============================================================================
//  第 458 批：DataGrid 排序与过滤
//  oracle：视图返回原始行下标，排序升降与稳定性、过滤大小写无关、
//  表头点击只排序不改选中、鼠标/键盘选中按视图映射回原始行。
// ============================================================================
#include "../ASL/Gui/GuiTables.h"

static void TestRound458()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto makeGrid = []() -> DataGrid*
    {
        auto* grid = new DataGrid();
        grid->Columns.push_back(String("Name"));
        grid->Columns.push_back(String("Value"));
        grid->Rows.push_back({String("pear"), String("2")});
        grid->Rows.push_back({String("Apple"), String("3")});
        grid->Rows.push_back({String("banana"), String("1")});
        grid->Rows.push_back({String("apricot"), String("4")});
        return grid;
    };

    CHECK_SECTION("本体458 / 视图与升降序");
    {
        DataGrid* grid = makeGrid();
        const std::vector<Int32> raw = grid->VisibleRows();
        CHECK(raw.size() == 4);
        CHECK(raw[0] == 0 && raw[3] == 3);

        CHECK(grid->SortBy(0));
        std::vector<Int32> view = grid->VisibleRows();
        CHECK(view.size() == 4);
        CHECK(view[0] == 1 && view[1] == 3 && view[2] == 2 && view[3] == 0);
        CHECK(grid->SortIndicator(0) == String("^"));
        CHECK(grid->SortIndicator(1).IsEmpty());

        CHECK(grid->SortBy(0));
        view = grid->VisibleRows();
        CHECK(view[0] == 0 && view[1] == 2 && view[2] == 3 && view[3] == 1);
        CHECK(grid->SortIndicator(0) == String("v"));

        CHECK(!grid->SortBy(9));              // 越界列不生效
        CHECK(grid->SortColumn == 0);
        grid->ResetView();
        CHECK(grid->SortColumn == -1);
        CHECK(grid->VisibleRowCount() == 4);
        delete grid;
    }

    CHECK_SECTION("本体458 / 过滤文本");
    {
        DataGrid* grid = makeGrid();
        CHECK(grid->SetFilter(String("PP")));  // ASCII 大小写无关
        std::vector<Int32> view = grid->VisibleRows();
        CHECK(view.size() == 1);
        CHECK(view[0] == 1);
        CHECK(grid->VisibleRowCount() == 1);
        CHECK(grid->SourceRow(0) == 1);
        CHECK(grid->SourceRow(1) == -1);
        CHECK(!grid->SetFilter(String("PP")));

        CHECK(grid->SetFilter(String("zzz")));
        CHECK(grid->VisibleRowCount() == 0);
        CHECK(grid->SourceRow(0) == -1);

        // 过滤 + 排序叠加（"a" 匹配全部四行，但排序仍按视图生效）
        CHECK(grid->SetFilter(String("a")));
        grid->SortBy(0);
        view = grid->VisibleRows();
        CHECK(view.size() == 4);
        CHECK(view[0] == 1);                   // Apple
        CHECK(view[1] == 3);                   // apricot
        CHECK(view[2] == 2);                   // banana
        CHECK(view[3] == 0);                   // pear

        grid->SetFilter(String());
        CHECK(grid->VisibleRowCount() == 4);
        delete grid;
    }

    CHECK_SECTION("本体458 / 表头点击只排序");
    {
        UiSurface surface(320, 140);
        auto* grid = makeGrid();
        surface.SetRoot(grid);
        surface.SetFocusedElement(grid);
        surface.Render();

        grid->SetSelectedRow(2);
        CHECK(surface.HandleMousePressed(20, 10, UiMouseButton::Left));
        CHECK(grid->SortColumn == 0);
        CHECK(grid->SortAscending);
        CHECK(grid->SelectedRow == 2);         // 点表头不改选中

        CHECK(surface.HandleMousePressed(20, 10, UiMouseButton::Left));
        CHECK(!grid->SortAscending);
        CHECK(grid->SelectedRow == 2);
    }

    CHECK_SECTION("本体458 / 鼠标选中映射回原始行");
    {
        UiSurface surface(320, 180);
        auto* grid = makeGrid();
        surface.SetRoot(grid);
        grid->SortBy(0);                       // 升序：1(Apple) 3(apricot) 2(banana) 0(pear)
        surface.Render();

        const Int32 y = grid->GetFinalRect().Y + grid->HeaderHeight +
                        grid->RowHeight / 2;   // 可见第 0 行
        CHECK(surface.HandleMousePressed(30, y, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(30, y, UiMouseButton::Left));
        CHECK(grid->SelectedRow == 1);         // 原始行号，不是可见行号

        const Int32 y3 = y + grid->RowHeight * 3;
        CHECK(surface.HandleMousePressed(30, y3, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(30, y3, UiMouseButton::Left));
        CHECK(grid->SelectedRow == 0);
    }

    CHECK_SECTION("本体458 / 键盘导航按可见行");
    {
        UiSurface surface(320, 180);
        auto* grid = makeGrid();
        surface.SetRoot(grid);
        surface.Render();

        grid->SetSelectedRow(0);
        grid->SortBy(0);                       // 原始 0 现在排到最后
        grid->MoveSelection(1);
        CHECK(grid->SelectedRow == 0);         // 已到最后一行，钳制不动
        grid->MoveSelection(-1);
        CHECK(grid->SelectedRow == 2);         // 上一行是 banana

        grid->SetFilter(String("PP"));         // 只剩 Apple（原始 1）
        grid->MoveSelection(1);
        CHECK(grid->SelectedRow == 1);
        CHECK(surface.Frame().Width() == 320);
    }
}
