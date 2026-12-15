// ============================================================================
//  第 577 批：MasonryPanel / VirtualizingStackPanel
//  oracle：瀑布流列数/最短列放置、虚拟化面板的视口测量、滚动与键盘。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound577()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体577 / 瀑布流列数");
    {
        MasonryPanel panel;
        CHECK(panel.EffectiveColumns(400) == 2);
        CHECK(panel.EffectiveColumns(100) == 1);
        panel.Columns = 3;
        CHECK(panel.EffectiveColumns(100) == 3);
        panel.Columns = 0;
        panel.MinColumnWidth = 100;
        panel.ColumnSpacing = 10;
        CHECK(panel.EffectiveColumns(340) == 3);
        CHECK(panel.ColumnWidth(340, 0) == 106);
        CHECK(panel.ColumnWidth(340, 2) == 108);
    }

    CHECK_SECTION("本体577 / 瀑布流排列");
    {
        auto* panel = new MasonryPanel();
        panel->MinColumnWidth = 160;
        panel->ColumnSpacing = 8;
        panel->RowSpacing = 8;
        auto add = [panel](Int32 height)
        {
            auto* border = new Border();
            border->SetHeight(height);
            panel->AddChild(border);
        };
        add(50);
        add(80);
        add(30);
        add(60);
        const UiSize size = panel->MeasureOverride(UiSize(400, 400));
        CHECK(size.Width == 400);
        CHECK(size.Height == 148);
        panel->Arrange(UiRect(0, 0, 400, 300));
        CHECK(panel->GetChildAt(0)->GetFinalRect().Y == 0);
        CHECK(panel->GetChildAt(1)->GetFinalRect().X == 204);
        CHECK(panel->GetChildAt(2)->GetFinalRect().X == 0);
        CHECK(panel->GetChildAt(2)->GetFinalRect().Y == 58);
        CHECK(panel->GetChildAt(3)->GetFinalRect().X == 204);
        CHECK(panel->GetChildAt(3)->GetFinalRect().Y == 88);
        delete panel;
    }

    CHECK_SECTION("本体577 / 虚拟化测量与滚动");
    {
        auto* panel = new VirtualizingStackPanel();
        panel->ItemHeight = 28;
        for (Int32 index = 0; index < 10; ++index)
        {
            auto* border = new Border();
            border->SetHeight(28);
            panel->AddChild(border);
        }
        CHECK(panel->ExtentHeight() == 280);
        const UiSize size = panel->MeasureOverride(UiSize(300, 100));
        CHECK(size.Width == 300);
        CHECK(size.Height == 100);
        panel->Arrange(UiRect(0, 0, 300, 100));
        CHECK(panel->MaxScroll() == 180);
        CHECK(panel->FirstVisibleIndex() == 0);
        CHECK(panel->GetChildAt(0)->GetFinalRect().Y == 0);
        CHECK(panel->GetChildAt(3)->GetFinalRect().Y == 84);
        CHECK(panel->GetChildAt(4)->GetFinalRect().Width == 0);

        CHECK(panel->SetScrollOffset(56));
        CHECK(panel->FirstVisibleIndex() == 2);
        panel->Arrange(UiRect(0, 0, 300, 100));
        CHECK(panel->GetChildAt(2)->GetFinalRect().Y == 0);
        panel->ScrollToIndex(9);
        CHECK(panel->ScrollOffset == 180);
        CHECK(panel->SetScrollOffset(999) == false);
        CHECK(panel->ScrollOffset == 180);
        delete panel;
    }

    CHECK_SECTION("本体577 / 虚拟化滚轮与键盘");
    {
        auto* panel = new VirtualizingStackPanel();
        panel->ItemHeight = 20;
        panel->WheelStep = 40;
        for (Int32 index = 0; index < 20; ++index)
        {
            auto* border = new Border();
            border->SetHeight(20);
            panel->AddChild(border);
        }
        panel->Arrange(UiRect(0, 0, 200, 100));
        MouseWheelEventArgs wheel;
        wheel.Delta = -120;
        CHECK(panel->OnMouseWheel(wheel));
        CHECK(panel->ScrollOffset == 40);
        KeyEventArgs key;
        key.Key = UiKey::Down;
        CHECK(panel->OnKeyPressed(key));
        CHECK(panel->ScrollOffset == 60);
        key.Key = UiKey::PageDown;
        CHECK(panel->OnKeyPressed(key));
        CHECK(panel->ScrollOffset == 160);
        key.Key = UiKey::End;
        CHECK(panel->OnKeyPressed(key));
        CHECK(panel->ScrollOffset == panel->MaxScroll());
        key.Key = UiKey::Home;
        CHECK(panel->OnKeyPressed(key));
        CHECK(panel->ScrollOffset == 0);
        delete panel;
    }

    CHECK_SECTION("本体577 / XAML 接入");
    {
        XamlContext context;
        UiSurface surface(500, 300);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "<MasonryPanel Columns=\"2\" RowSpacing=\"6\">"
            "<Border Height=\"40\"/><Border Height=\"60\"/>"
            "</MasonryPanel>"
            "<VirtualizingStackPanel ItemHeight=\"20\" ScrollOffset=\"40\">"
            "<Border Height=\"20\"/><Border Height=\"20\"/><Border Height=\"20\"/>"
            "</VirtualizingStackPanel>"
            "</StackPanel>"),
            surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 2);
        if (root != nullptr && root->ChildCount() == 2)
        {
            auto* masonry = dynamic_cast<MasonryPanel*>(root->GetChildAt(0));
            CHECK(masonry != nullptr && masonry->Columns == 2);
            CHECK(masonry != nullptr && masonry->RowSpacing == 6);
            CHECK(masonry != nullptr && masonry->ChildCount() == 2);
            auto* virtualPanel =
                dynamic_cast<VirtualizingStackPanel*>(root->GetChildAt(1));
            CHECK(virtualPanel != nullptr && virtualPanel->ItemHeight == 20);
            CHECK(virtualPanel != nullptr && virtualPanel->ScrollOffset == 40);
            CHECK(virtualPanel != nullptr && virtualPanel->ChildCount() == 3);
        }
    }
}
