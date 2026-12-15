// ============================================================================
//  第 515 批：TreeView 展开/折叠与查找
//  oracle：ExpandAll/CollapseAll 作用于整棵子树、ExpandTo 只展开祖先、
//  VisibleCount/VisibleIndexOf 与可见序列一致、FindByText 能命中折叠子树。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiNavigation.h"

static void TestRound515()
{
    using namespace ASL;
    using namespace ASL::Gui;

    UiSurface surface(240, 240);
    auto* tree = new TreeView();
    auto* parent = new TreeViewItem();
    parent->Text = String("A");
    auto* childA = new TreeViewItem();
    childA->Text = String("A1");
    auto* childB = new TreeViewItem();
    childB->Text = String("A2");
    parent->AddItem(childA);
    parent->AddItem(childB);
    tree->AddItem(parent);
    auto* other = new TreeViewItem();
    other->Text = String("B");
    tree->AddItem(other);
    surface.SetRoot(tree);
    surface.Render();

    CHECK_SECTION("本体515 / 展开与折叠");
    {
        CHECK(tree->VisibleCount() == 2);
        tree->ExpandAll();
        surface.Render();
        CHECK(tree->VisibleCount() == 4);
        CHECK(parent->IsExpanded);

        tree->CollapseAll();
        surface.Render();
        CHECK(tree->VisibleCount() == 2);
        CHECK(!parent->IsExpanded);
    }

    CHECK_SECTION("本体515 / ExpandTo 与索引");
    {
        tree->ExpandTo(childB);
        surface.Render();
        CHECK(parent->IsExpanded);
        CHECK(tree->VisibleCount() == 4);
        CHECK(tree->VisibleIndexOf(parent) == 0);
        CHECK(tree->VisibleIndexOf(childA) == 1);
        CHECK(tree->VisibleIndexOf(childB) == 2);
        CHECK(tree->VisibleIndexOf(other) == 3);

        tree->CollapseAll();
        surface.Render();
        CHECK(tree->VisibleIndexOf(childB) == -1);
        CHECK(tree->VisibleIndexOf(other) == 1);
    }

    CHECK_SECTION("本体515 / 查找");
    {
        CHECK(tree->FindByText(String("A2")) == childB);
        CHECK(tree->FindByText(String("A1")) == childA);
        CHECK(tree->FindByText(String("B")) == other);
        CHECK(tree->FindByText(String("missing")) == nullptr);
        CHECK(tree->FindByText(String()) == nullptr);
    }
}
