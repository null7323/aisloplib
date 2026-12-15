// ============================================================================
//  第 531 批：描述列表 DescriptionList
//  oracle：自动/固定标签列宽、测量尺寸、行矩形步进、标签/值双色渲染、
//  分隔线像素、空列表高度与 Clear。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiDataDisplay.h"

static void TestRound531()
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

    CHECK_SECTION("本体531 / 集合与测量");
    {
        DescriptionList list;
        CHECK(list.ItemCount() == 0);
        list.Measure(UiSize(400, 300));
        CHECK(list.GetDesiredSize().Height == list.Padding.Vertical());

        list.AddItem(String("Name"), String("ASL"));
        list.AddItem(String("Version"), String("1.0"));
        CHECK(list.ItemCount() == 2);
        const Int32 labelWidth = list.EffectiveLabelWidth();
        CHECK(labelWidth > 12);
        list.Measure(UiSize(400, 300));
        Int32 maxValueWidth = GuiFontMetrics::MeasureWidth(String("ASL").View(), 1);
        const Int32 versionWidth = GuiFontMetrics::MeasureWidth(String("1.0").View(), 1);
        if (versionWidth > maxValueWidth) { maxValueWidth = versionWidth; }
        CHECK(list.GetDesiredSize().Width ==
              labelWidth + maxValueWidth + list.Padding.Horizontal());
        CHECK(list.GetDesiredSize().Height == list.Padding.Vertical() + 2 * list.RowHeight);

        list.LabelWidth = 70;
        CHECK(list.EffectiveLabelWidth() == 70);
        list.Clear();
        CHECK(list.ItemCount() == 0);
    }

    CHECK_SECTION("本体531 / 行矩形");
    {
        UiSurface surface(300, 200);
        auto* list = new DescriptionList();
        list->RowHeight = 20;
        list->RowSpacing = 4;
        list->AddItem(String("A"), String("1"));
        list->AddItem(String("B"), String("2"));
        surface.SetRoot(list);
        surface.Render();

        const UiRect first = list->GetRowRect(0);
        const UiRect second = list->GetRowRect(1);
        CHECK(first.Height == 20);
        CHECK(second.Y == first.Y + 24);
        CHECK(list->GetRowRect(2).Width == 0);
        CHECK(list->GetRowRect(-1).Width == 0);
    }

    CHECK_SECTION("本体531 / 双列着色与分隔线");
    {
        UiSurface surface(300, 200);
        auto* panel = new StackPanel();
        auto* list = new DescriptionList();
        list->LabelColor = Drawing::Color::FromArgb(0xFF808080u);
        list->ValueColor = Drawing::Color::FromArgb(0xFF0000FFu);
        list->SeparatorColor = Drawing::Color::FromArgb(0xFFFF00FFu);
        list->ShowSeparators = true;
        list->AddItem(String("Label"), String("Value"));
        list->AddItem(String("Second"), String("Row"));
        panel->AddChild(list);
        surface.SetRoot(panel);
        surface.Render();

        const UiRect row = list->GetRowRect(0);
        const Int32 labelWidth = list->EffectiveLabelWidth();
        CHECK(anyColorIn(surface, UiRect(row.X, row.Y, labelWidth, row.Height),
                         0xFF808080u));
        CHECK(anyColorIn(surface, UiRect(row.X + labelWidth, row.Y,
                                        row.Width - labelWidth, row.Height),
                         0xFF0000FFu));
        // 分隔线位于 RowSpacing 的中点：第二行起始 - 2
        CHECK(list->ShowSeparators);
        const UiRect second = list->GetRowRect(1);
        CHECK(anyColorIn(surface, UiRect(second.X, second.Y - 5, second.Width, 6),
                         0xFFFF00FFu));
    }
}
