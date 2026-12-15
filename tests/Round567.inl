// ============================================================================
//  第 567 批：TabView 可关闭标签
//  oracle：标签宽度/矩形、选中回调、关闭按钮与选中项调整、加号请求、
//  键盘左右/Home/End/Delete/Insert、空列表、渲染与 XAML 接入。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound567()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体567 / 布局与选中");
    {
        TabView view;
        CHECK(view.AddTab(String("One")) == 0);
        CHECK(view.AddTab(String("Two")) == 1);
        CHECK(view.AddTab(String("Three")) == 2);
        CHECK(view.SelectedIndex == 0);
        view.Arrange(UiRect(0, 0, 400, 120));

        const Int32 width0 = view.TabWidth(0);
        CHECK(width0 >= view.TabMinWidth);
        CHECK(width0 <= view.TabMaxWidth);
        CHECK(view.TabRect(0).X == 0);
        CHECK(view.TabRect(1).X == width0);
        CHECK(view.TabRect(3).Width == 0);
        CHECK(view.AddButtonRect().X == view.TabRect(0).Width +
                                        view.TabRect(1).Width +
                                        view.TabRect(2).Width);
        const UiRect close = view.CloseButtonRect(0);
        CHECK(close.Width > 0);
        CHECK(close.X > view.TabRect(0).X);
        CHECK(view.ContentRect().Y == view.TabHeight);
        CHECK(view.ContentRect().Height == 120 - view.TabHeight);

        Int32 selected = -1;
        Int32 changes = 0;
        view.SelectedIndexChanged.Add([&selected, &changes](TabView&, Int32 index)
        {
            selected = index;
            ++changes;
        });
        CHECK(view.SelectTab(2));
        CHECK(view.SelectedIndex == 2);
        CHECK(selected == 2 && changes == 1);
        CHECK(!view.SelectTab(2));
        CHECK(changes == 1);
        CHECK(!view.SelectTab(99));    // 钳制到末项，已在该项则无变化
        CHECK(view.SelectedIndex == 2);
    }

    CHECK_SECTION("本体567 / 关闭与新增");
    {
        TabView view;
        view.AddTab(String("A"));
        view.AddTab(String("B"));
        view.AddTab(String("C"));
        view.Arrange(UiRect(0, 0, 400, 120));

        Int32 closed = -1;
        Int32 addRequests = 0;
        view.TabClosed.Add([&closed](TabView&, Int32 index) { closed = index; });
        view.AddRequested.Add([&addRequests](TabView&) { ++addRequests; });

        (void)view.SelectTab(2);
        CHECK(view.CloseTab(0));       // 关闭左侧标签，选中项左移
        CHECK(view.Items.Count() == 2);
        CHECK(view.SelectedIndex == 1);
        CHECK(closed == 0);
        CHECK(view.Items[0] == String("B"));

        CHECK(view.CloseTab(1));       // 关闭当前项，选中钳制到新的末项
        CHECK(view.Items.Count() == 1);
        CHECK(view.SelectedIndex == 0);
        CHECK(closed == 1);
        CHECK(!view.CloseTab(5));

        // 鼠标点关闭按钮关闭第 0 项
        CHECK(view.CloseTab(0));
        CHECK(view.Items.Count() == 0);
        CHECK(view.SelectedIndex == -1);
        CHECK(!view.SelectTab(0));

        // 加号按钮点击
        view.AddTab(String("New"));
        view.Arrange(UiRect(0, 0, 400, 120));
        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        const UiRect add = view.AddButtonRect();
        press.Position = UiPoint(add.X + add.Width / 2, add.Y + add.Height / 2);
        CHECK(view.OnMousePressed(press));
        CHECK(addRequests == 1);

        // Insert 也触发新增
        KeyEventArgs insert;
        insert.Key = UiKey::Insert;
        CHECK(view.OnKeyPressed(insert));
        CHECK(addRequests == 2);
    }

    CHECK_SECTION("本体567 / 鼠标与键盘");
    {
        TabView view;
        view.AddTab(String("A"));
        view.AddTab(String("B"));
        view.AddTab(String("C"));
        view.Arrange(UiRect(0, 0, 400, 120));

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        const UiRect second = view.TabRect(1);
        press.Position = UiPoint(second.X + 6, second.Y + 6);
        CHECK(view.OnMousePressed(press));
        CHECK(view.SelectedIndex == 1);

        KeyEventArgs key;
        key.Key = UiKey::Left;
        CHECK(view.OnKeyPressed(key));
        CHECK(view.SelectedIndex == 0);
        key.Key = UiKey::End;
        CHECK(view.OnKeyPressed(key));
        CHECK(view.SelectedIndex == 2);
        key.Key = UiKey::Home;
        CHECK(view.OnKeyPressed(key));
        CHECK(view.SelectedIndex == 0);
        key.Key = UiKey::Delete;
        CHECK(view.OnKeyPressed(key));
        CHECK(view.Items.Count() == 2);
        CHECK(view.SelectedIndex == 0);

        // 关闭按钮点击
        const UiRect close = view.CloseButtonRect(0);
        press.Position = UiPoint(close.X + close.Width / 2,
                                 close.Y + close.Height / 2);
        CHECK(view.OnMousePressed(press));
        CHECK(view.Items.Count() == 1);
    }

    CHECK_SECTION("本体567 / 渲染");
    {
        UiSurface surface(300, 120);
        auto* view = new TabView();
        view->AddTab(String("Alpha"));
        view->AddTab(String("Beta"));
        view->SelectedIndex = 1;
        view->SelectedTabBackground = Drawing::Color::FromArgb(0xFFFF00FFu);
        view->AddRequested.Add([](TabView&) {});
        surface.SetRoot(view);
        surface.Render();
        const UiRect selectedTab = view->TabRect(1);
        bool found = false;
        for (Int32 y = selectedTab.Y; y < selectedTab.Y + selectedTab.Height && !found; ++y)
        {
            for (Int32 x = selectedTab.X; x < selectedTab.X + selectedTab.Width; ++x)
            {
                if (surface.Frame().Row(y)[static_cast<SizeType>(x)] ==
                    0xFFFF00FFu)
                {
                    found = true;
                    break;
                }
            }
        }
        CHECK(found);
    }

    CHECK_SECTION("本体567 / XAML 接入");
    {
        XamlContext context;
        UiSurface surface(400, 200);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "<TabView Items=\"One,Two,Three\" SelectedIndex=\"2\"/>"
            "<TabView Items=\"Solo\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 2);
        if (root == nullptr) { return; }
        auto* tabs = dynamic_cast<TabView*>(root->GetChildAt(0));
        CHECK(tabs != nullptr);
        if (tabs != nullptr)
        {
            CHECK(tabs->Items.Count() == 3);
            CHECK(tabs->Items[2] == String("Three"));
            CHECK(tabs->SelectedIndex == 2);
        }
        auto* solo = dynamic_cast<TabView*>(root->GetChildAt(1));
        CHECK(solo != nullptr);
        if (solo != nullptr)
        {
            CHECK(solo->Items.Count() == 1);
            CHECK(solo->SelectedIndex == 0);
        }
    }
}
