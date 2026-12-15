// ============================================================================
//  第 482 批：RelativePanel、WrapPanel 固定单元格与布局属性补齐
//  oracle：相对定位（面板边缘 / 兄弟元素）、固定单元格折行、XAML 附加属性。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound482()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体482 / WrapPanel 固定单元格");
    {
        auto* wrap = new WrapPanel();
        wrap->ItemWidth = 40;
        wrap->ItemHeight = 30;
        wrap->Spacing = 4;
        for (Int32 i = 0; i < 3; ++i)
        {
            auto* child = new Border();
            child->DesiredWidth = 10;
            child->DesiredHeight = 10;
            wrap->AddChild(child);
        }
        wrap->Measure(UiSize(100, 100));
        wrap->Arrange(UiRect(0, 0, 100, 100));
        CHECK(wrap->GetChildAt(0)->GetFinalRect().X == 0);
        CHECK(wrap->GetChildAt(1)->GetFinalRect().X == 44);
        CHECK(wrap->GetChildAt(2)->GetFinalRect().X == 0);   // 84+40 > 100 → 换行
        CHECK(wrap->GetChildAt(2)->GetFinalRect().Y == 34);
        CHECK(wrap->GetChildAt(0)->GetFinalRect().Width == 40);
        CHECK(wrap->GetChildAt(0)->GetFinalRect().Height == 30);
    }

    CHECK_SECTION("本体482 / RelativePanel 相对定位");
    {
        auto* relative = new RelativePanel();
        auto* a = new Border();
        a->Name = String("A");
        a->DesiredWidth = 20;
        a->DesiredHeight = 10;
        auto* b = new Border();
        b->DesiredWidth = 20;
        b->DesiredHeight = 10;
        auto* c = new Border();
        c->DesiredWidth = 30;
        c->DesiredHeight = 10;
        relative->AddChild(a);
        relative->AddChild(b);
        relative->AddChild(c);
        relative->SetPanelAlign(a, true, true, false, false);
        relative->SetRelation(b, 0, String("A"));            // RightOf A
        relative->SetRelation(c, 1, String("A"));            // Below A
        relative->SetPanelAlign(c, true, false, false, false);

        relative->Measure(UiSize(200, 100));
        relative->Arrange(UiRect(0, 0, 200, 100));
        CHECK(a->GetFinalRect().X == 0 && a->GetFinalRect().Y == 0);
        CHECK(b->GetFinalRect().X == 24);                    // 20 + Gap 4
        CHECK(b->GetFinalRect().Y == 0);
        CHECK(c->GetFinalRect().X == 0);
        CHECK(c->GetFinalRect().Y == 14);                    // 10 + Gap 4
    }

    CHECK_SECTION("本体482 / XAML 附加属性");
    {
        XamlContext context;
        UiSurface surface(240, 160);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <RelativePanel Width=\"200\" Height=\"80\" Gap=\"6\">"
            "    <Border Name=\"A\" Width=\"20\" Height=\"10\""
            "            RelativePanel.AlignLeftWithPanel=\"True\""
            "            RelativePanel.AlignTopWithPanel=\"True\"/>"
            "    <Border Name=\"B\" Width=\"20\" Height=\"10\""
            "            RelativePanel.RightOf=\"A\"/>"
            "  </RelativePanel>"
            "  <WrapPanel ItemWidth=\"30\" ItemHeight=\"20\">"
            "    <Border Width=\"5\" Height=\"5\"/>"
            "    <Border Width=\"5\" Height=\"5\"/>"
            "  </WrapPanel>"
            "  <UniformGrid Rows=\"1\" Columns=\"2\"/>"
            "  <DockPanel LastChildFill=\"False\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 4);
        if (root == nullptr) { return; }
        auto* relative = dynamic_cast<RelativePanel*>(root->GetChildAt(0));
        auto* wrap = dynamic_cast<WrapPanel*>(root->GetChildAt(1));
        auto* uniform = dynamic_cast<UniformGrid*>(root->GetChildAt(2));
        auto* dock = dynamic_cast<DockPanel*>(root->GetChildAt(3));
        CHECK(relative != nullptr && relative->Gap == 6);
        CHECK(wrap != nullptr && wrap->ItemWidth == 30 && wrap->ItemHeight == 20);
        CHECK(uniform != nullptr && uniform->Rows == 1 && uniform->Columns == 2);
        CHECK(dock != nullptr && !dock->LastChildFill);
        if (relative == nullptr) { return; }
        relative->Measure(UiSize(200, 80));
        relative->Arrange(UiRect(0, 0, 200, 80));
        CHECK(relative->GetChildAt(0)->GetFinalRect().X == 0);
        CHECK(relative->GetChildAt(1)->GetFinalRect().X == 26);   // 20 + Gap 6
    }
}
