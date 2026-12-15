// ============================================================================
//  第 558 批：共享尺寸组行列隔离、探测尺寸可配与 Ui 构造器补充
//  oracle：同名组在行列两个命名空间互不干扰；Table/Scroll/Split 生成的树可用。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound558()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体558 / 行列共享组隔离");
    {
        auto* root = new StackPanel();
        auto* first = new Grid();
        first->AddColumn(GridLength::Shared(String("S")));
        first->AddRow(GridLength::Shared(String("S")));
        auto* wide = new Border();
        wide->DesiredWidth = 120;
        wide->DesiredHeight = 20;
        first->AddChild(wide);
        first->SetCell(wide, 0, 0);
        root->AddChild(first);

        auto* second = new Grid();
        second->AddColumn(GridLength::Shared(String("S")));
        second->AddRow(GridLength::Shared(String("S")));
        auto* tall = new Border();
        tall->DesiredWidth = 40;
        tall->DesiredHeight = 60;
        second->AddChild(tall);
        second->SetCell(tall, 0, 0);
        root->AddChild(second);

        UiSurface surface(400, 200);
        surface.SetRoot(root);
        surface.Render();
        CHECK(Grid::SharedSizeValue(String("S"), false) == 120);
        CHECK(Grid::SharedSizeValue(String("S"), true) == 60);
        CHECK(wide->GetFinalRect().Width == 120);
        CHECK(tall->GetFinalRect().Height == 60);
        CHECK(tall->GetFinalRect().Width == 120);   // 列宽仍取列组最大
    }

    CHECK_SECTION("本体558 / 探测尺寸可配置");
    {
        Grid::SharedSizeProbeWidth = 64;
        Grid::SharedSizeProbeHeight = 48;
        auto* grid = new Grid();
        grid->AddColumn(GridLength::Shared(String("probe")));
        auto* child = new TextBlock();
        child->Text = String("共享尺寸探测宽度配置");
        grid->AddChild(child);
        grid->SetCell(child, 0, 0);
        UiSurface surface(300, 100);
        surface.SetRoot(grid);
        surface.Render();
        CHECK(Grid::SharedSizeValue(String("probe"), false) > 0);
        Grid::SharedSizeProbeWidth = 4096;
        Grid::SharedSizeProbeHeight = 4096;
    }

    CHECK_SECTION("本体558 / 无共享定义的 Grid 不写表");
    {
        auto* grid = new Grid();
        grid->AddColumn(GridLength::Star());
        grid->AddChild(new Border());
        UiSurface surface(200, 80);
        surface.SetRoot(grid);
        surface.Render();
        CHECK(Grid::SharedSizeValue(String("unused"), false) == 0);
    }

    CHECK_SECTION("本体558 / Ui 构造器 Table/Scroll/Split");
    {
        auto* table = Ui::Table(2, {new Border(), new Border(), new Border(), new Border()},
                                4, 4);
        table->Measure(UiSize(200, 100));
        table->Arrange(UiRect(0, 0, 200, 100));
        CHECK(table->ColumnSpacing == 4 && table->RowSpacing == 4);
        CHECK(table->ChildCount() == 4);
        CHECK(table->GetChildAt(0)->GetFinalRect().X <
              table->GetChildAt(1)->GetFinalRect().X);
        CHECK(table->GetChildAt(0)->GetFinalRect().Y <
              table->GetChildAt(2)->GetFinalRect().Y);

        auto* scroll = Ui::Scroll(Ui::Text(String("内容")));
        CHECK(scroll->ChildCount() == 1);

        auto* split = Ui::Split(Ui::Text(String("侧边")), Ui::Text(String("主体")));
        CHECK(split->Pane() != nullptr && split->Content() != nullptr);
    }

    CHECK_SECTION("本体558 / 绑定析构顺序安全");
    {
        PropertyBag model;
        model.Set(String("PaneOpen"), String("True"), String("PaneOpen"));
        XamlContext context;
        context.DataContext = &model;
        // surface 先于 context 析构：绑定不得再访问已销毁控件
        {
            UiSurface surface(200, 80);
            CHECK(XamlLoader::Apply(String(
                "<SplitView IsPaneOpen=\"{Binding PaneOpen, Mode=TwoWay}\">"
                "  <Border/><Border/>"
                "</SplitView>"), surface, context));
            CHECK(!context.HasErrors());
        }
        CHECK(true);

        // context 先于 surface 析构：事件触发时不得回调已销毁绑定
        UiSurface surface(200, 80);
        {
            XamlContext shortContext;
            shortContext.DataContext = &model;
            CHECK(XamlLoader::Apply(String(
                "<SplitView IsPaneOpen=\"{Binding PaneOpen, Mode=TwoWay}\">"
                "  <Border/><Border/>"
                "</SplitView>"), surface, shortContext));
        }
        auto* split = dynamic_cast<SplitView*>(surface.GetRoot());
        CHECK(split != nullptr);
        if (split != nullptr) { split->Close(); }
        CHECK(true);
    }
}
