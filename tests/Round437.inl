// ============================================================================
//  第 437 批：ComboBox 下拉悬停、滚动与尺寸控制
//  oracle：展开后浮层可溢出控件且命中归控件；悬停行高亮；点击行选择并关闭；
//  End 选择自动滚动到可见；滚轮滚动下拉；DropDownWidth/MaxDropDownHeight 生效。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiControls.h"

static void TestRound437()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体437 / 展开、悬停与选择");
    {
        UiSurface surface(160, 80);
        auto* panel = new StackPanel();
        auto* combo = new ComboBox();
        combo->Items.PushBack(String("one"));
        combo->Items.PushBack(String("two"));
        combo->Items.PushBack(String("three"));
        combo->Items.PushBack(String("four"));
        combo->Items.PushBack(String("five"));
        combo->Items.PushBack(String("six"));
        combo->DropDownHeight = 30;
        combo->HoverColor = Drawing::Color::FromArgb(0xFFEDEDEDu);
        combo->SelectedBackground = Drawing::Color::FromArgb(0xFF0078D7u);
        panel->AddChild(combo);
        surface.SetRoot(panel);
        surface.Render();
        const Int32 dropY = combo->GetFinalRect().Y + combo->GetFinalRect().Height;
        CHECK(dropY == 10);
        CHECK(combo->HitTest(UiPoint(30, dropY + 5)) == nullptr);

        CHECK(surface.HandleMousePressed(10, 5, UiMouseButton::Left));
        CHECK(combo->IsDropDownOpen);
        CHECK(combo->HitTest(UiPoint(30, dropY + 5)) == combo);
        surface.Render();
        CHECK(surface.Frame().Row(dropY + 5)[30] == 0xFFFFFFFFu);   // 下拉背景

        CHECK(combo->OnMouseMove(MouseMoveEventArgs{UiPoint(30, dropY + 2)}));
        CHECK(combo->HoverIndex == 0);
        surface.Render();
        CHECK(surface.Frame().Row(dropY + 2)[30] == 0xFFEDEDEDu);

        // 点击第 3 行（three）
        CHECK(surface.HandleMousePressed(30, dropY + 2 * GuiFont::LineHeight + 1,
                                         UiMouseButton::Left));
        CHECK(!combo->IsDropDownOpen);
        CHECK(combo->SelectedIndex == 2);
        CHECK(combo->SelectedItem() == String("three"));
    }

    CHECK_SECTION("本体437 / 键盘滚动与滚轮");
    {
        UiSurface surface(160, 80);
        auto* panel = new StackPanel();
        auto* combo = new ComboBox();
        for (Int32 index = 0; index < 6; ++index)
        {
            combo->Items.PushBack(String("item"));
        }
        combo->DropDownHeight = 30;
        combo->SelectedBackground = Drawing::Color::FromArgb(0xFF0078D7u);
        panel->AddChild(combo);
        surface.SetRoot(panel);
        surface.Render();
        const Int32 dropY = combo->GetFinalRect().Y + combo->GetFinalRect().Height;

        CHECK(surface.HandleMousePressed(10, 5, UiMouseButton::Left));
        CHECK(combo->IsDropDownOpen);
        CHECK(surface.GetFocusedElement() == combo);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(combo->SelectedIndex == 5);
        CHECK(combo->DropDownScrollOffsetY == 3 * GuiFont::LineHeight);
        surface.Render();
        // 第 6 行（选中）滚入可视区底部
        CHECK(surface.Frame().Row(dropY + 2 * GuiFont::LineHeight + 2)[100] == 0xFF0078D7u);

        CHECK(surface.HandleMouseWheel(30, dropY + 5, 120));
        CHECK(combo->DropDownScrollOffsetY == 0);
        CHECK(surface.HandleMouseWheel(30, dropY + 5, -120));
        CHECK(combo->DropDownScrollOffsetY == 3 * GuiFont::LineHeight);
    }

    CHECK_SECTION("本体437 / 下拉宽度与最大高度");
    {
        ComboBox combo;
        combo.Items.PushBack(String("a"));
        combo.DropDownHeight = 100;
        combo.MaxDropDownHeight = 40;
        combo.DropDownWidth = 200;
        combo.DesiredWidth = 120;
        combo.Measure(UiSize(120, 80));
        combo.Arrange(UiRect(0, 0, 120, 20));
        CHECK(combo.GetDropDownRect().Width == 200);
        CHECK(combo.GetDropDownRect().Height == 40);
        CHECK(combo.MaxDropDownScroll() == 0);

        for (Int32 index = 0; index < 8; ++index)
        {
            combo.Items.PushBack(String("x"));
        }
        CHECK(combo.MaxDropDownScroll() == 9 * GuiFont::LineHeight - 40);
    }
}
