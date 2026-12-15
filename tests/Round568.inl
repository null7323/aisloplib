// ============================================================================
//  第 568 批：CommandBar 命令栏
//  oracle：条目布局/宽度、主要命令回调、禁用项、溢出菜单展开与选择、
//  外部点击关闭、键盘焦点/执行/菜单导航、渲染与 XAML 接入。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound568()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto makeBar = []()
    {
        auto* bar = new CommandBar();
        bar->PrimaryItems.PushBack(CommandBarItem{String("Run"), true});
        bar->PrimaryItems.PushBack(CommandBarItem{String("Stop"), true});
        bar->PrimaryItems.PushBack(CommandBarItem{String("Build"), true});
        bar->SecondaryItems.PushBack(CommandBarItem{String("Settings"), true});
        bar->SecondaryItems.PushBack(CommandBarItem{String("About"), true});
        return bar;
    };

    CHECK_SECTION("本体568 / 布局");
    {
        CommandBar* bar = makeBar();
        const UiSize size = bar->MeasureOverride(UiSize(1000, 100));
        CHECK(size.Height == 32);
        const Int32 width0 = bar->PrimaryWidth(0);
        CHECK(width0 > 0);
        CHECK(size.Width == bar->PrimaryWidth(0) + bar->PrimaryWidth(1) +
                                  bar->PrimaryWidth(2) + bar->OverflowWidth);
        bar->Arrange(UiRect(0, 0, 400, 32));
        CHECK(bar->PrimaryRect(0).X == 0);
        CHECK(bar->PrimaryRect(1).X == width0);
        CHECK(bar->PrimaryRect(3).Width == 0);
        CHECK(bar->OverflowRect().X == 400 - 32);
        CHECK(bar->OverflowRect().Width == 32);
        CHECK(bar->MenuRect().Y == 32);
        CHECK(bar->MenuRect().Width >= bar->MenuMinWidth);
        CHECK(bar->MenuRect().Height == 64);
        CHECK(bar->MenuItemRect(1).Y == bar->MenuRect().Y + 32);
        CHECK(bar->MenuItemRect(2).Width == 0);
        delete bar;
    }

    CHECK_SECTION("本体568 / 主要命令");
    {
        CommandBar* bar = makeBar();
        bar->Arrange(UiRect(0, 0, 400, 32));
        Int32 calls = 0;
        Int32 lastIndex = -1;
        String lastLabel;
        bar->ItemInvoked.Add([&calls, &lastIndex, &lastLabel](
                                 CommandBar&, const CommandBarItem& item, Int32 index)
        {
            ++calls;
            lastIndex = index;
            lastLabel = item.Label;
        });

        CHECK(bar->Invoke(0));
        CHECK(calls == 1 && lastIndex == 0 && lastLabel == String("Run"));

        bar->PrimaryItems[1].IsEnabled = false;
        CHECK(!bar->Invoke(1));
        CHECK(calls == 1);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        const UiRect build = bar->PrimaryRect(2);
        press.Position = UiPoint(build.X + build.Width / 2, build.Y + 8);
        CHECK(bar->OnMousePressed(press));
        CHECK(calls == 2 && lastIndex == 2 && lastLabel == String("Build"));
        delete bar;
    }

    CHECK_SECTION("本体568 / 溢出菜单");
    {
        CommandBar* bar = makeBar();
        bar->Arrange(UiRect(0, 0, 800, 32));
        Int32 calls = 0;
        Int32 lastIndex = -1;
        bar->ItemInvoked.Add([&calls, &lastIndex](CommandBar&,
                                                  const CommandBarItem&, Int32 index)
        {
            ++calls;
            lastIndex = index;
        });

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        const UiRect overflow = bar->OverflowRect();
        press.Position = UiPoint(overflow.X + 10, overflow.Y + 10);
        CHECK(bar->OnMousePressed(press));
        CHECK(bar->IsOverflowOpen);
        CHECK(bar->MenuIndex == 0);

        const UiRect about = bar->MenuItemRect(1);
        press.Position = UiPoint(about.X + 8, about.Y + 8);
        CHECK(bar->OnMousePressed(press));
        CHECK(!bar->IsOverflowOpen);
        CHECK(calls == 1);
        CHECK(lastIndex == 4);      // 3 个主要项之后的第 2 个溢出项

        // 再次展开后点击栏内空白处关闭
        press.Position = UiPoint(overflow.X + 10, overflow.Y + 10);
        CHECK(bar->OnMousePressed(press));
        CHECK(bar->IsOverflowOpen);
        press.Position = UiPoint(500, 8);
        CHECK(bar->OnMousePressed(press));
        CHECK(!bar->IsOverflowOpen);
        CHECK(calls == 1);
        delete bar;
    }

    CHECK_SECTION("本体568 / 键盘");
    {
        CommandBar* bar = makeBar();
        bar->Arrange(UiRect(0, 0, 800, 32));
        Int32 calls = 0;
        Int32 lastIndex = -1;
        bar->ItemInvoked.Add([&calls, &lastIndex](CommandBar&,
                                                  const CommandBarItem&, Int32 index)
        {
            ++calls;
            lastIndex = index;
        });

        KeyEventArgs key;
        key.Key = UiKey::Left;
        CHECK(bar->OnKeyPressed(key));
        CHECK(bar->FocusIndex == 0);
        key.Key = UiKey::Right;
        CHECK(bar->OnKeyPressed(key));
        CHECK(bar->FocusIndex == 1);
        key.Key = UiKey::Enter;
        CHECK(bar->OnKeyPressed(key));
        CHECK(calls == 1 && lastIndex == 1);

        // 焦点移到溢出按钮并展开
        bar->FocusIndex = 3;
        key.Key = UiKey::Enter;
        CHECK(bar->OnKeyPressed(key));
        CHECK(bar->IsOverflowOpen);
        CHECK(bar->MenuIndex == 0);
        key.Key = UiKey::Down;
        CHECK(bar->OnKeyPressed(key));
        CHECK(bar->MenuIndex == 1);
        key.Key = UiKey::Enter;
        CHECK(bar->OnKeyPressed(key));
        CHECK(calls == 2 && lastIndex == 4);
        CHECK(!bar->IsOverflowOpen);

        // Esc 关闭
        key.Key = UiKey::Enter;
        CHECK(bar->OnKeyPressed(key));
        CHECK(bar->IsOverflowOpen);
        key.Key = UiKey::Escape;
        CHECK(bar->OnKeyPressed(key));
        CHECK(!bar->IsOverflowOpen);

        // 禁用时不响应
        bar->IsEnabled = false;
        key.Key = UiKey::Enter;
        CHECK(!bar->OnKeyPressed(key));
        delete bar;
    }

    CHECK_SECTION("本体568 / 渲染");
    {
        UiSurface surface(400, 120);
        auto* bar = makeBar();
        bar->BarBackground = Drawing::Color::FromArgb(0xFFFF00FFu);
        bar->MenuBackground = Drawing::Color::FromArgb(0xFF00FFFFu);
        bar->FocusIndex = -1;          // 不绘制焦点悬停，便于按精确色取样
        bar->IsOverflowOpen = true;
        surface.SetRoot(bar);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF00FFu);
        const UiRect menu = bar->MenuRect();
        bool menuFound = false;
        for (Int32 y = menu.Y; y < menu.Y + menu.Height && !menuFound; ++y)
        {
            for (Int32 x = menu.X; x < menu.X + menu.Width; ++x)
            {
                if (surface.Frame().Row(y)[static_cast<SizeType>(x)] == 0xFF00FFFFu)
                {
                    menuFound = true;
                    break;
                }
            }
        }
        CHECK(menuFound);
    }

    CHECK_SECTION("本体568 / XAML 接入");
    {
        XamlContext context;
        UiSurface surface(400, 120);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><CommandBar Items=\"Run,Stop,Build\"/></StackPanel>"),
            surface, context));
        CHECK(!context.HasErrors());
        auto* panel = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(panel != nullptr && panel->ChildCount() == 1);
        if (panel == nullptr) { return; }
        auto* bar = dynamic_cast<CommandBar*>(panel->GetChildAt(0));
        CHECK(bar != nullptr);
        if (bar != nullptr)
        {
            CHECK(bar->PrimaryItems.Count() == 3);
            CHECK(bar->PrimaryItems[2].Label == String("Build"));
        }
    }
}
