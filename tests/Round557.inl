// ============================================================================
//  第 557 批：Grid 共享尺寸组、NavigationView 折叠/标题/页脚与 Ui 构造器
//  oracle：同组列取最大值；折叠宽度与双向绑定；构造器生成的控件树可交互。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound557()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体557 / Grid 共享尺寸组");
    {
        auto makeGrid = [](Int32 width, Border*& cell)
        {
            auto* grid = new Grid();
            grid->AddColumn(GridLength::Shared(String("labels")));
            grid->AddColumn(GridLength::Star());
            cell = new Border();
            cell->DesiredWidth = width;
            cell->DesiredHeight = 10;
            grid->AddChild(cell);
            grid->SetCell(cell, 0, 0);
            return grid;
        };
        Border* firstCell = nullptr;
        Border* secondCell = nullptr;
        auto* root = new StackPanel();
        root->AddChild(makeGrid(120, firstCell));
        root->AddChild(makeGrid(60, secondCell));

        UiSurface surface(400, 120);
        surface.SetRoot(root);
        surface.Render();
        CHECK(Grid::SharedSizeValue(String("labels")) == 120);
        CHECK(firstCell->GetFinalRect().Width == 120);
        CHECK(secondCell->GetFinalRect().Width == 120);   // 同组取最大值
    }

    CHECK_SECTION("本体557 / 共享组 XAML 定义");
    {
        XamlContext context;
        UiSurface surface(300, 100);
        CHECK(XamlLoader::Apply(String(
            "<Grid>"
            "  <Grid.ColumnDefinitions>"
            "    <ColumnDefinition Width=\"Auto\" SharedSizeGroup=\"g2\"/>"
            "    <ColumnDefinition Width=\"*\"/>"
            "  </Grid.ColumnDefinitions>"
            "  <Border Width=\"80\" Grid.Column=\"0\"/>"
            "  <Border Grid.Column=\"1\"/>"
            "</Grid>"), surface, context));
        CHECK(!context.HasErrors());
        auto* grid = dynamic_cast<Grid*>(surface.GetRoot());
        CHECK(grid != nullptr && grid->ChildCount() == 2);
        surface.Render();
        CHECK(Grid::SharedSizeValue(String("g2")) == 80);
    }

    CHECK_SECTION("本体557 / NavigationView 分组、页脚与折叠");
    {
        auto* navigation = new NavigationView();
        navigation->PaneLength = 100;
        navigation->CollapsedPaneLength = 40;
        navigation->ItemHeight = 20;
        navigation->AddHeader(String("分组"));
        navigation->AddItem(String("页一"), new Border());
        navigation->AddItem(String("页二"), new Border());
        navigation->SetFooter(Ui::Text(String("设置")));
        CHECK(navigation->ItemCount() == 3);
        CHECK(navigation->Footer() != nullptr);
        navigation->Measure(UiSize(240, 100));
        navigation->Arrange(UiRect(0, 0, 240, 100));

        UiSurface surface(240, 100);
        surface.SetRoot(navigation);
        surface.Render();
        CHECK(surface.Frame().Row(5)[10] != 0xFF202020u);   // 分组标题
        CHECK(surface.Frame().Row(90)[10] != 0xFF202020u);  // 页脚文字

        navigation->TogglePane();
        CHECK(!navigation->IsPaneOpen);
        CHECK(navigation->EffectivePaneLength() == 40);
        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(10, 10);
        CHECK(navigation->OnMousePressed(press));   // 折叠态点侧栏展开
        CHECK(navigation->IsPaneOpen);
    }

    CHECK_SECTION("本体557 / NavigationView 开合双向绑定");
    {
        PropertyBag model;
        model.Set(String("PaneOpen"), String("True"), String("PaneOpen"));
        XamlContext context;
        context.DataContext = &model;
        UiSurface surface(200, 80);
        CHECK(XamlLoader::Apply(String(
            "<NavigationView IsPaneOpen=\"{Binding PaneOpen, Mode=TwoWay}\""
            "                PaneLength=\"60\">"
            "  <Border/>"
            "</NavigationView>"), surface, context));
        CHECK(!context.HasErrors());
        auto* navigation = dynamic_cast<NavigationView*>(surface.GetRoot());
        CHECK(navigation != nullptr);
        if (navigation == nullptr) { return; }
        CHECK(navigation->IsPaneOpen);
        navigation->TogglePane();
        String stored;
        CHECK(model.TryGetProperty(StringView("PaneOpen"), stored));
        CHECK(stored == String("False"));
    }

    CHECK_SECTION("本体557 / Ui 构造器");
    {
        Int32 clicks = 0;
        auto* button = Ui::Action(String("确定"), [&clicks](Button&) { ++clicks; });
        auto* panel = Ui::Stack({Ui::Text(String("标题")), button}, 4);
        CHECK(panel->Spacing == 4);
        CHECK(panel->ChildCount() == 2);
        CHECK(panel->GetChildAt(0)->AsTextBlock() != nullptr);
        CHECK(button->PerformClick());
        CHECK(clicks == 1);

        auto* boxed = Ui::Box(Ui::Text(String("内容")),
                              Drawing::Color::FromArgb(0xFF123456u));
        CHECK(boxed->ChildCount() == 1);
        CHECK(boxed->Background == Drawing::Color::FromArgb(0xFF123456u));
    }
}
