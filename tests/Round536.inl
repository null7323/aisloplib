// ============================================================================
//  第 536 批：ListView 列排序
//  oracle：表头点击升/降序切换、数值列按数值而非字典序、排序后清空选中、
//  无效列取消排序状态、表头排序箭头像素。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiNavigation.h"

static void TestRound536()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto anyColorIn = [](UiSurface& surface, const UiRect& rect, UInt32 color)
    {
        const SizeType frameWidth = surface.Frame().Width();
        const SizeType frameHeight = surface.Frame().Height();
        for (Int32 y = rect.Y; y < rect.Y + rect.Height && y < static_cast<Int32>(frameHeight); ++y)
        {
            for (Int32 x = rect.X; x < rect.X + rect.Width && x < static_cast<Int32>(frameWidth); ++x)
            {
                if (x < 0 || y < 0) { continue; }
                if (surface.Frame().Row(y)[static_cast<SizeType>(x)] == color)
                {
                    return true;
                }
            }
        }
        return false;
    };

    auto makeRow = [](const char* name, const char* score)
    {
        Collections::List<String> cells;
        cells.PushBack(String(name));
        cells.PushBack(String(score));
        return cells;
    };

    CHECK_SECTION("本体536 / 文本列升降序");
    {
        UiSurface surface(400, 200);
        auto* list = new ListView();
        ListViewColumn nameColumn;
        nameColumn.Header = String("Name");
        nameColumn.Width = 80;
        ListViewColumn scoreColumn;
        scoreColumn.Header = String("Score");
        scoreColumn.Width = 60;
        list->AddColumn(nameColumn);
        list->AddColumn(scoreColumn);
        list->AddRow(makeRow("b", "20"));
        list->AddRow(makeRow("a", "100"));
        list->AddRow(makeRow("c", "3"));
        surface.SetRoot(list);
        surface.Render();

        Int32 clickedColumn = -1;
        list->HeaderClicked = [&clickedColumn](ListView&, Int32 column)
        {
            clickedColumn = column;
        };
        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(40, 5);
        CHECK(list->OnMousePressed(args));
        CHECK(clickedColumn == 0);
        CHECK(list->SortColumn == 0);
        CHECK(list->SortAscending);
        CHECK(list->rows[0][0] == String("a"));
        CHECK(list->rows[1][0] == String("b"));
        CHECK(list->rows[2][0] == String("c"));
        CHECK(list->SelectedIndex == -1);

        CHECK(list->OnMousePressed(args));
        CHECK(list->SortColumn == 0);
        CHECK(!list->SortAscending);
        CHECK(list->rows[0][0] == String("c"));
        CHECK(list->rows[1][0] == String("b"));
        CHECK(list->rows[2][0] == String("a"));
    }

    CHECK_SECTION("本体536 / 数值列排序");
    {
        UiSurface surface(400, 200);
        auto* list = new ListView();
        ListViewColumn nameColumn;
        nameColumn.Width = 80;
        ListViewColumn scoreColumn;
        scoreColumn.Width = 60;
        list->AddColumn(nameColumn);
        list->AddColumn(scoreColumn);
        list->AddRow(makeRow("b", "20"));
        list->AddRow(makeRow("a", "100"));
        list->AddRow(makeRow("c", "3"));
        list->SelectedIndex = 2;
        surface.SetRoot(list);
        surface.Render();

        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(90, 5);
        CHECK(list->OnMousePressed(args));
        CHECK(list->SortColumn == 1);
        CHECK(list->SortAscending);
        CHECK(list->rows[0][1] == String("3"));
        CHECK(list->rows[1][1] == String("20"));
        CHECK(list->rows[2][1] == String("100"));
        CHECK(list->SelectedIndex == -1);

        list->SortByColumn(-1, true);
        CHECK(list->SortColumn == -1);
        list->SortByColumn(99, true);
        CHECK(list->SortColumn == -1);
    }

    CHECK_SECTION("本体536 / 表头箭头着色");
    {
        UiSurface surface(400, 200);
        auto* list = new ListView();
        ListViewColumn column;
        column.Width = 80;
        list->AddColumn(column);
        list->AddRow(makeRow("b", "1"));
        list->AddRow(makeRow("a", "2"));
        list->Foreground = Drawing::Color::FromArgb(0xFFFF0000u);
        list->HeaderBackground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        surface.SetRoot(list);
        surface.Render();
        // 未排序时表头无前景色（表头文本为空）
        CHECK(!anyColorIn(surface, UiRect(0, 0, 80, list->HeaderHeight), 0xFFFF0000u));
        list->SortByColumn(0, true);
        surface.Render();
        CHECK(anyColorIn(surface, UiRect(0, 0, 80, list->HeaderHeight), 0xFFFF0000u));
    }
}
