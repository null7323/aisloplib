// ============================================================================
//  第 484 批：Grid 行列间距、RelativePanel 兄弟边对齐与脚本对象互操作
//  oracle：间距参与测量与排列、边对齐覆盖面板对齐、对象字段双向转换。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"
#include "../ASL/Scripting/NativeInterop.h"

static void TestRound484()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体484 / Grid 行列间距");
    {
        auto* grid = new Grid();
        grid->AddColumn(GridLength::Pixels(30));
        grid->AddColumn(GridLength::Pixels(30));
        grid->AddRow(GridLength::Pixels(20));
        grid->AddRow(GridLength::Pixels(20));
        grid->ColumnSpacing = 10;
        grid->RowSpacing = 6;
        auto* a = new Border();
        auto* b = new Border();
        auto* c = new Border();
        grid->AddChild(a);
        grid->AddChild(b);
        grid->AddChild(c);
        grid->SetCell(a, 0, 0);
        grid->SetCell(b, 1, 0);
        grid->SetCell(c, 0, 1);

        grid->Measure(UiSize(100, 100));
        CHECK(grid->GetDesiredSize().Width == 70);    // 30 + 10 + 30
        CHECK(grid->GetDesiredSize().Height == 46);   // 20 + 6 + 20
        grid->Arrange(UiRect(0, 0, 100, 100));
        CHECK(a->GetFinalRect().X == 0);
        CHECK(b->GetFinalRect().X == 40);             // 30 + 10
        CHECK(b->GetFinalRect().Width == 30);
        CHECK(c->GetFinalRect().Y == 26);             // 20 + 6
        CHECK(c->GetFinalRect().Height == 20);
    }

    CHECK_SECTION("本体484 / RelativePanel 兄弟边对齐");
    {
        auto* relative = new RelativePanel();
        relative->Padding = UiThickness(10, 10, 10, 10);
        auto* a = new Border();
        a->Name = String("A");
        a->DesiredWidth = 20;
        a->DesiredHeight = 10;
        auto* b = new Border();
        b->DesiredWidth = 10;
        b->DesiredHeight = 10;
        auto* c = new Border();
        c->DesiredWidth = 10;
        c->DesiredHeight = 10;
        relative->AddChild(a);
        relative->AddChild(b);
        relative->AddChild(c);
        relative->SetAlignWith(b, 0, String("A"));    // AlignLeftWith A
        relative->SetAlignWith(c, 2, String("A"));    // AlignRightWith A
        relative->SetAlignWith(c, 1, String("A"));    // AlignTopWith A

        relative->Measure(UiSize(200, 100));
        relative->Arrange(UiRect(0, 0, 200, 100));
        CHECK(a->GetFinalRect().X == 10);
        CHECK(b->GetFinalRect().X == 10);             // 左对齐 A
        CHECK(c->GetFinalRect().X == 20);             // A.right(30) - 10
        CHECK(c->GetFinalRect().Y == 10);             // 顶对齐 A
    }

    CHECK_SECTION("本体484 / Grid 与 RelativePanel 的 XAML 属性");
    {
        XamlContext context;
        UiSurface surface(240, 160);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Grid ColumnSpacing=\"8\" RowSpacing=\"6\" Height=\"60\">"
            "    <Border Grid.Row=\"0\" Grid.Column=\"0\" Width=\"20\"/>"
            "    <Border Grid.Row=\"0\" Grid.Column=\"1\" Width=\"20\"/>"
            "  </Grid>"
            "  <RelativePanel Height=\"60\">"
            "    <Border Name=\"Base\" Width=\"20\" Height=\"10\"/>"
            "    <Border Width=\"10\" Height=\"10\" RelativePanel.AlignLeftWith=\"Base\"/>"
            "  </RelativePanel>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 2);
        if (root == nullptr) { return; }
        auto* grid = dynamic_cast<Grid*>(root->GetChildAt(0));
        auto* relative = dynamic_cast<RelativePanel*>(root->GetChildAt(1));
        CHECK(grid != nullptr && grid->ColumnSpacing == 8 && grid->RowSpacing == 6);
        CHECK(relative != nullptr && relative->ChildCount() == 2);
        if (relative == nullptr) { return; }
        relative->Measure(UiSize(200, 60));
        relative->Arrange(UiRect(0, 0, 200, 60));
        CHECK(relative->GetChildAt(0)->GetFinalRect().X == 0);
        CHECK(relative->GetChildAt(1)->GetFinalRect().X == 0);
    }

    CHECK_SECTION("本体484 / 脚本对象字段互操作");
    {
        using namespace ASL::Scripting;
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("({ x: 1, name: 'n' })"), result));
        CHECK(result.Success);
        const auto fields = Interop::ToFields(engine.Runtime(), result.Value);
        CHECK(fields.size() == 2);
        CHECK(fields[0].first == String("x"));
        CHECK(fields[0].second.AsNumber() == 1.0);
        CHECK(fields[1].first == String("name"));
        CHECK(fields[1].second.AsString() == String("n"));

        engine.SetGlobal(StringView("cfg"),
                         Interop::FromNumberFields(engine.Runtime(),
                                                   {{String("a"), 2.0},
                                                    {String("b"), 3.5}}));
        ScriptResult sum;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("cfg.a + cfg.b"), sum));
        CHECK(sum.Success && sum.Value.AsNumber() == 5.5);
    }
}
