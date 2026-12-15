// ============================================================================
//  第 589 批：Pivot 页签导航
//  oracle：页签宽度/总宽/矩形、选择与自动可见、滚动钳制、鼠标/滚轮/键盘、
//          渲染（指示条与内容回调）与 XAML。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound589()
{
    using namespace ASL;
    using namespace ASL::Gui;

    const auto make = []()
    {
        auto* pivot = new Pivot();
        pivot->Items.PushBack(String("Home"));
        pivot->Items.PushBack(String("Files"));
        pivot->Items.PushBack(String("Settings"));
        pivot->NormalizeSelection();
        pivot->Measure(UiSize(200, 80));
        pivot->Arrange(UiRect(0, 0, 200, 80));
        return pivot;
    };

    CHECK_SECTION("页签589 / 宽度与布局");
    {
        Pivot* pivot = make();
        CHECK(pivot->Items.Count() == 3);
        CHECK(pivot->ItemWidth(0) == 90);
        CHECK(pivot->ItemWidth(1) == 90);
        CHECK(pivot->ItemWidth(2) == 90);
        CHECK(pivot->ItemWidth(3) == 0);
        CHECK(pivot->HeaderContentWidth() == 270);
        CHECK(pivot->MaxScroll() == 70);
        CHECK(pivot->SelectedIndex == 0);
        CHECK(pivot->HeaderRect(0).X == 0);
        CHECK(pivot->HeaderRect(1).X == 90);
        CHECK(pivot->HeaderRect(2).X == 180);
        CHECK(pivot->HeaderRect(0).Height == 40);
        CHECK(pivot->SelectedHeaderRect().X == 0);
        CHECK(pivot->ContentArea().Y == 40);
        CHECK(pivot->ContentArea().Height == 40);
        CHECK(pivot->GetDesiredSize().Width == 200);
        CHECK(pivot->GetDesiredSize().Height == 40);
        // 更长的文本会撑宽页签
        Pivot* wide = new Pivot();
        wide->Items.PushBack(String("A very long tab label"));
        wide->NormalizeSelection();
        CHECK(wide->ItemWidth(0) == 21 * 6 + wide->ItemPadding * 2);
        delete wide;
        delete pivot;
    }

    CHECK_SECTION("页签589 / 选择与滚动");
    {
        Pivot* pivot = make();
        Int32 changes = 0;
        Int32 lastIndex = -1;
        pivot->SelectionChanged.Add([&](Pivot&, Int32 index)
        {
            ++changes;
            lastIndex = index;
        });
        CHECK(pivot->SetSelectedIndex(2));
        CHECK(changes == 1 && lastIndex == 2);
        CHECK(pivot->ScrollOffset == 70);
        CHECK(pivot->HeaderRect(2).X == 110);
        CHECK(!pivot->SetSelectedIndex(2));
        CHECK(changes == 1);
        CHECK(pivot->SetSelectedIndex(-5));
        CHECK(pivot->SelectedIndex == 0);
        CHECK(pivot->ScrollOffset == 0);
        CHECK(pivot->SetScrollOffset(999));
        CHECK(pivot->ScrollOffset == 70);
        CHECK(!pivot->SetScrollOffset(70));
        CHECK(pivot->SetScrollOffset(0));

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(100, 10);
        CHECK(pivot->OnMousePressed(press));
        CHECK(pivot->SelectedIndex == 1);
        MouseWheelEventArgs wheel;
        wheel.Delta = -120;
        CHECK(pivot->OnMouseWheel(wheel));
        CHECK(pivot->ScrollOffset == pivot->WheelStep);
        wheel.Delta = 120;
        CHECK(pivot->OnMouseWheel(wheel));
        CHECK(pivot->ScrollOffset == 0);

        KeyEventArgs key;
        key.Key = UiKey::Right;
        CHECK(pivot->OnKeyPressed(key));
        CHECK(pivot->SelectedIndex == 2);
        key.Key = UiKey::Right;
        (void)pivot->OnKeyPressed(key);
        CHECK(pivot->SelectedIndex == 2);
        key.Key = UiKey::Left;
        CHECK(pivot->OnKeyPressed(key));
        CHECK(pivot->SelectedIndex == 1);
        key.Key = UiKey::Home;
        CHECK(pivot->OnKeyPressed(key));
        CHECK(pivot->SelectedIndex == 0);
        key.Key = UiKey::Left;
        (void)pivot->OnKeyPressed(key);
        CHECK(pivot->SelectedIndex == 0);
        pivot->IsLooping = true;
        key.Key = UiKey::Left;
        CHECK(pivot->OnKeyPressed(key));
        CHECK(pivot->SelectedIndex == 2);
        key.Key = UiKey::End;
        CHECK(pivot->OnKeyPressed(key));
        CHECK(pivot->SelectedIndex == 2);
        key.Key = UiKey::PageDown;
        (void)pivot->OnKeyPressed(key);
        CHECK(pivot->ScrollOffset == 70);
        key.Key = UiKey::PageUp;
        (void)pivot->OnKeyPressed(key);
        CHECK(pivot->ScrollOffset == 0);
        delete pivot;
    }

    CHECK_SECTION("页签589 / 渲染与 XAML");
    {
        UiSurface surface(200, 90);
        auto* pivot = new Pivot();
        pivot->Items.PushBack(String("One"));
        pivot->Items.PushBack(String("Two"));
        pivot->HeaderHeight = 40;
        pivot->HeaderBackground = Drawing::Color::FromArgb(0xFFFF00FFu);
        pivot->IndicatorColor = Drawing::Color::FromArgb(0xFF0000FFu);
        pivot->SelectedForeground = Drawing::Color::White;
        pivot->ContentRenderer.Add([](Pivot&, RenderContext& context, const UiRect& area)
        {
            context.FillRectangle(area, Drawing::Color::FromArgb(0xFF00FF00u));
        });
        surface.SetRoot(pivot);
        surface.Render();
        CHECK(pivot->SetSelectedIndex(1));
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF00FFu);
        // 选中项 "Two" 的矩形为 90..180，指示条在页签底部 3 像素
        CHECK(surface.Frame().Row(38)[100] == 0xFF0000FFu);
        CHECK(surface.Frame().Row(50)[5] == 0xFF00FF00u);

        XamlContext context;
        UiSurface xamlSurface(300, 200);
        CHECK(XamlLoader::Apply(String(
            "<Pivot Items=\"A,B,C\" SelectedIndex=\"1\" HeaderHeight=\"36\" "
            "ItemPadding=\"8\" IsLooping=\"True\"/>"), xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* xamlPivot = dynamic_cast<Pivot*>(xamlSurface.GetRoot());
        CHECK(xamlPivot != nullptr);
        if (xamlPivot != nullptr)
        {
            CHECK(xamlPivot->Items.Count() == 3);
            CHECK(xamlPivot->SelectedIndex == 1);
            CHECK(xamlPivot->HeaderHeight == 36);
            CHECK(xamlPivot->ItemPadding == 8);
            CHECK(xamlPivot->IsLooping);
        }
    }
}
