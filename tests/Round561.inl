// ============================================================================
//  第 561 批：XCL → ASL 更名回归与导航控件键盘焦点框
//  oracle：更名后公共头/命名空间仍可编译；聚焦的 SplitView / NavigationView
//  绘制焦点轮廓，失焦不绘制。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound561()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体561 / 更名后的命名空间与头路径");
    {
        auto* panel = new StackPanel();
        panel->Spacing = 2;
        CHECK(String(panel->GetTypeName()) == String("StackPanel"));
        delete panel;
    }

    CHECK_SECTION("本体561 / SplitView 键盘焦点框");
    {
        auto* split = new SplitView();
        split->SetPane(new Border());
        split->SetContent(new Border());
        UiSurface surface(80, 60);
        surface.SetRoot(split);
        surface.Render();
        const UInt32 before = surface.Frame().Row(0)[0];
        surface.SetFocusedElement(split);
        surface.Render();
        CHECK(surface.Frame().Row(0)[0] == 0xFF4CC2FFu);
        CHECK(before != 0xFF4CC2FFu);
        surface.SetFocusedElement(nullptr);
        surface.Render();
        CHECK(surface.Frame().Row(0)[0] != 0xFF4CC2FFu);
    }

    CHECK_SECTION("本体561 / NavigationView 键盘焦点框");
    {
        auto* navigation = new NavigationView();
        navigation->AddItem(String("页"), new Border());
        UiSurface surface(120, 60);
        surface.SetRoot(navigation);
        surface.SetFocusedElement(navigation);
        surface.Render();
        CHECK(surface.Frame().Row(0)[0] == 0xFF4CC2FFu);
        CHECK(surface.Frame().Row(0)[119] == 0xFF4CC2FFu);
    }
}
