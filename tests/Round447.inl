// ============================================================================
//  第 447 批：TreeView 焦点与滚动
//  oracle：内容超出视口时显示滚动条并按比例绘制滑块；滚轮 3 行滚动；
//  End 选择末节点并自动滚入视口；展开节点后内容高与最大偏移同步增长。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiNavigation.h"

static void TestRound447()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体447 / 滚动条与滚轮");
    {
        UiSurface surface(100, 60);
        auto* tree = new TreeView();
        tree->TrackColor = Drawing::Color::FromArgb(0xFF101010u);
        tree->ThumbColor = Drawing::Color::FromArgb(0xFF808080u);
        for (Int32 index = 0; index < 8; ++index)
        {
            auto* item = new TreeViewItem();
            item->Text = String("item");
            tree->AddItem(item);
        }
        surface.SetRoot(tree);
        surface.Render();

        CHECK(tree->IsFocusable());
        CHECK(tree->MaxOffset() == 8 * 11 - 60);
        CHECK(tree->HasScrollBar());
        const UiRect thumb = tree->GetThumbRect();
        CHECK(thumb.Width == 4);
        CHECK(thumb.Height == 60 * 60 / 88);
        CHECK(surface.Frame().Row(5)[97] == 0xFF808080u);
        CHECK(surface.Frame().Row(50)[97] == 0xFF101010u);

        CHECK(surface.HandleMouseWheel(50, 30, -120));
        CHECK(tree->ScrollOffsetY == 28);       // 3 行 → 30，钳到 28
        CHECK(surface.HandleMouseWheel(50, 30, 120));
        CHECK(tree->ScrollOffsetY == 0);
        tree->ScrollTo(-5);
        CHECK(tree->ScrollOffsetY == 0);
        tree->ScrollTo(999);
        CHECK(tree->ScrollOffsetY == 28);
        tree->ScrollTo(0);
    }

    CHECK_SECTION("本体447 / 键盘选择自动滚入");
    {
        UiSurface surface(100, 60);
        auto* tree = new TreeView();
        for (Int32 index = 0; index < 8; ++index)
        {
            auto* item = new TreeViewItem();
            item->Text = String("item");
            tree->AddItem(item);
        }
        surface.SetRoot(tree);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == tree);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(tree->SelectedItem == tree->ItemAt(7));
        CHECK(tree->ScrollOffsetY == 28);

        // 展开第一个节点后内容变高
        auto* first = tree->ItemAt(0);
        auto* child = new TreeViewItem();
        child->Text = String("child");
        first->AddItem(child);
        first->ToggleExpanded();
        surface.Render();
        CHECK(tree->MaxOffset() == 9 * 11 - 60);
    }
}
