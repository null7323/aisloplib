// ============================================================================
//  第 490 批：TabControl 标签关闭按钮
//  oracle：ShowCloseButtons 增加标签宽并给出关闭矩形、点击关闭按钮移除页
//  并修正选中、CanClose=false 不显示且拒绝关闭、TabClosing/TabClosed 顺序、
//  关闭默认关闭时行为不变。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiContainers.h"

static void TestRound490()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体490 / 关闭按钮布局与点击");
    {
        UiSurface surface(300, 100);
        auto* tabs = new TabControl();
        auto* first = new TabItem();
        first->Header = String("A");
        auto* second = new TabItem();
        second->Header = String("B");
        auto* third = new TabItem();
        third->Header = String("C");
        tabs->AddTab(first);
        tabs->AddTab(second);
        tabs->AddTab(third);
        tabs->ShowCloseButtons = true;
        surface.SetRoot(tabs);
        surface.Render();

        CHECK(tabs->TabCount() == 3);
        const UiRect header = tabs->GetTabRect(0);
        const Int32 expected = GuiFontMetrics::MeasureWidth(String("A").View(), 1) +
                               tabs->TabPaddingX * 2 + tabs->CloseButtonSize + 4;
        CHECK(header.Width == expected);

        const UiRect close = tabs->GetTabCloseRect(1);
        CHECK(close.Width == tabs->CloseButtonSize);
        CHECK(close.X > tabs->GetTabRect(1).X);

        int closedIndex = -1;
        int closingCount = 0;
        tabs->TabClosing = [&](TabControl&, TabItem* tab) {
            if (tab != nullptr) { ++closingCount; }
        };
        tabs->TabClosed = [&](TabControl&, Int32 index) { closedIndex = index; };

        CHECK(surface.HandleMousePressed(close.X + close.Width / 2,
                                         close.Y + close.Height / 2,
                                         UiMouseButton::Left));
        CHECK(tabs->TabCount() == 2);
        CHECK(closingCount == 1);
        CHECK(closedIndex == 1);
        CHECK(tabs->GetTab(0)->Header == String("A"));
        CHECK(tabs->GetTab(1)->Header == String("C"));
        CHECK(tabs->SelectedIndex == 0);

        // 关闭当前选中页：选中自动落到剩余页
        const UiRect closeFirst = tabs->GetTabCloseRect(0);
        CHECK(surface.HandleMousePressed(closeFirst.X + 2, closeFirst.Y + 2,
                                         UiMouseButton::Left));
        CHECK(tabs->TabCount() == 1);
        CHECK(tabs->SelectedIndex == 0);
        CHECK(tabs->GetTab(0)->Header == String("C"));
    }

    CHECK_SECTION("本体490 / CanClose 与关闭 API 边界");
    {
        UiSurface surface(300, 100);
        auto* control = new TabControl();
        auto* first = new TabItem();
        first->Header = String("C");
        auto* second = new TabItem();
        second->Header = String("D");
        second->CanClose = false;
        control->AddTab(first);
        control->AddTab(second);
        control->ShowCloseButtons = true;
        surface.SetRoot(control);
        surface.Render();

        CHECK(!control->CloseTab(-1));
        CHECK(!control->CloseTab(9));
        CHECK(control->GetTabCloseRect(1).Width == 0);
        CHECK(control->GetTabCloseRect(0).Width > 0);
        CHECK(!control->CloseTab(1));
        CHECK(control->TabCount() == 2);

        const UiRect header = control->GetTabRect(1);
        CHECK(surface.HandleMousePressed(header.X + header.Width - 4,
                                         header.Y + header.Height / 2,
                                         UiMouseButton::Left));
        CHECK(control->TabCount() == 2);
        CHECK(control->SelectedIndex == 1);
    }

    CHECK_SECTION("本体490 / 默认不显示关闭按钮");
    {
        UiSurface surface(300, 100);
        auto* control = new TabControl();
        auto* first = new TabItem();
        first->Header = String("One");
        auto* second = new TabItem();
        second->Header = String("Two");
        control->AddTab(first);
        control->AddTab(second);
        surface.SetRoot(control);
        surface.Render();

        CHECK(control->GetTabCloseRect(0).Width == 0);
        const Int32 plainWidth = control->GetTabRect(0).Width;
        control->ShowCloseButtons = true;
        surface.Render();
        CHECK(control->GetTabRect(0).Width ==
              plainWidth + control->CloseButtonSize + 4);
    }
}
