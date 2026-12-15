// ============================================================================
//  第 580 批：ToggleSplitButton 切换式分裂按钮
//  oracle：主体/箭头/菜单布局、按下状态、菜单选择、键盘、渲染与 XAML。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound580()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto make = []()
    {
        auto* button = new ToggleSplitButton();
        button->Text = String("Bold");
        button->Items.PushBack(String("Normal"));
        button->Items.PushBack(String("Italic"));
        button->Arrange(UiRect(0, 0, 200, 32));
        return button;
    };

    CHECK_SECTION("本体580 / 布局");
    {
        ToggleSplitButton* button = make();
        CHECK(button->MainRect().Width == 172);
        CHECK(button->SplitRect().X == 172);
        CHECK(button->SplitRect().Width == 28);
        CHECK(button->MenuRect().Y == 32);
        CHECK(button->MenuRect().Height == 56);
        CHECK(button->MenuRect().Width >= button->MenuMinWidth);
        CHECK(button->MenuItemRect(1).Y == 60);
        CHECK(button->MenuItemRect(2).IsEmpty());
        delete button;
    }

    CHECK_SECTION("本体580 / 切换与菜单");
    {
        ToggleSplitButton* button = make();
        Int32 checkedCalls = 0;
        bool lastChecked = false;
        Int32 invoked = -1;
        button->CheckedChanged.Add([&checkedCalls, &lastChecked](ToggleSplitButton&,
                                                                 bool checked)
        {
            ++checkedCalls;
            lastChecked = checked;
        });
        button->ItemInvoked.Add([&invoked](ToggleSplitButton&, Int32 index)
        {
            invoked = index;
        });
        CHECK(button->SetChecked(true));
        CHECK(checkedCalls == 1 && lastChecked);
        CHECK(!button->SetChecked(true));
        button->Toggle();
        CHECK(checkedCalls == 2 && !lastChecked);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(50, 10);
        CHECK(button->OnMousePressed(press));
        CHECK(button->IsChecked);
        press.Position = UiPoint(180, 10);
        CHECK(button->OnMousePressed(press));
        CHECK(button->IsOpen);
        const UiRect item = button->MenuItemRect(1);
        press.Position = UiPoint(item.X + 10, item.Y + 10);
        CHECK(button->OnMousePressed(press));
        CHECK(invoked == 1);
        CHECK(!button->IsOpen);
        delete button;
    }

    CHECK_SECTION("本体580 / 键盘");
    {
        ToggleSplitButton* button = make();
        Int32 invoked = -1;
        button->ItemInvoked.Add([&invoked](ToggleSplitButton&, Int32 index)
        {
            invoked = index;
        });
        KeyEventArgs key;
        key.Key = UiKey::Down;
        CHECK(button->OnKeyPressed(key));
        CHECK(button->IsOpen && button->SelectedIndex == 0);
        key.Key = UiKey::Down;
        CHECK(button->OnKeyPressed(key));
        CHECK(button->SelectedIndex == 1);
        key.Key = UiKey::Enter;
        CHECK(button->OnKeyPressed(key));
        CHECK(invoked == 1 && !button->IsOpen);

        key.Key = UiKey::Space;
        CHECK(button->OnKeyPressed(key));
        CHECK(button->IsChecked);
        key.Key = UiKey::Escape;
        CHECK(!button->OnKeyPressed(key));
        delete button;
    }

    CHECK_SECTION("本体580 / 渲染与 XAML");
    {
        // 根元素会被拉伸到整个表面，菜单绘制在本体下方；
        // 这里用 StackPanel 包一层，让按钮保持自身尺寸以便菜单落在表面内。
        UiSurface surface(300, 220);
        auto* button = new ToggleSplitButton();
        button->Text = String("Bold");
        button->Items.PushBack(String("One"));
        button->Background = Drawing::Color::FromArgb(0xFFFF00FFu);
        button->CheckedBackground = Drawing::Color::FromArgb(0xFFFF00FFu);
        button->MenuBackground = Drawing::Color::FromArgb(0xFF00FF00u);
        button->IsChecked = true;
        button->IsOpen = true;
        auto* host = new StackPanel();
        host->AddChild(button);
        surface.SetRoot(host);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF00FFu);
        const UiRect menu = button->MenuRect();
        CHECK(surface.Frame().Row(menu.Y + 2)[static_cast<SizeType>(menu.X + 2)] ==
              0xFF00FF00u);

        XamlContext context;
        UiSurface xamlSurface(300, 200);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><ToggleSplitButton Text=\"Bold\" IsChecked=\"True\" "
            "Items=\"Normal,Italic\" IsOpen=\"True\"/></StackPanel>"),
            xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* panel = dynamic_cast<StackPanel*>(xamlSurface.GetRoot());
        CHECK(panel != nullptr && panel->ChildCount() == 1);
        if (panel != nullptr)
        {
            auto* toggle = dynamic_cast<ToggleSplitButton*>(panel->GetChildAt(0));
            CHECK(toggle != nullptr && toggle->Text == String("Bold"));
            CHECK(toggle != nullptr && toggle->IsChecked);
            CHECK(toggle != nullptr && toggle->Items.Count() == 2);
            CHECK(toggle != nullptr && toggle->IsOpen);
        }
    }
}
