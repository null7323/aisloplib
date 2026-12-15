// ============================================================================
//  第 590 批：Carousel 封面流轮播
//  oracle：居中/侧项矩形与缩放、循环偏移、选择/翻页、鼠标箭头与侧项、
//          滚轮与键盘、渲染层次与 XAML。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound590()
{
    using namespace ASL;
    using namespace ASL::Gui;

    const auto make = [](bool looping)
    {
        auto* carousel = new Carousel();
        carousel->Items.PushBack(String("A"));
        carousel->Items.PushBack(String("B"));
        carousel->Items.PushBack(String("C"));
        carousel->IsLooping = looping;
        carousel->NormalizeSelection();
        carousel->Measure(UiSize(400, 220));
        carousel->Arrange(UiRect(0, 0, 400, 220));
        return carousel;
    };

    CHECK_SECTION("轮播590 / 矩形与循环偏移");
    {
        Carousel* carousel = make(true);
        CHECK(carousel->Items.Count() == 3);
        CHECK(carousel->SelectedIndex == 0);
        const UiRect center = carousel->CenterRect();
        CHECK(center.X == 100 && center.Y == 40);
        CHECK(center.Width == 200 && center.Height == 140);
        CHECK(carousel->RelativeOffset(0) == 0);
        CHECK(carousel->RelativeOffset(1) == 1);
        CHECK(carousel->RelativeOffset(2) == -1);
        const UiRect right = carousel->ItemRect(1);
        CHECK(right.X == 220 && right.Y == 71);
        CHECK(right.Width == 140 && right.Height == 98);
        const UiRect left = carousel->ItemRect(2);
        CHECK(left.X == 40 && left.Y == 71);
        CHECK(carousel->ItemRect(2).X == left.X);
        CHECK(carousel->ItemRect(2).Y == left.Y);
        CHECK(carousel->ItemRect(2).Width == left.Width);
        CHECK(carousel->ItemRect(2).Height == left.Height);
        CHECK(carousel->LeftArrowRect().X == 8);
        CHECK(carousel->RightArrowRect().X == 368);
        CHECK(carousel->LeftArrowRect().Height == 24);

        Carousel* linear = make(false);
        CHECK(linear->RelativeOffset(1) == 1);
        CHECK(linear->RelativeOffset(2) == 2);
        CHECK(linear->ItemRect(2).IsEmpty());
        CHECK(!linear->Previous());
        CHECK(linear->Next());
        CHECK(linear->SelectedIndex == 1);
        delete linear;
        delete carousel;
    }

    CHECK_SECTION("轮播590 / 选择与翻页");
    {
        Carousel* carousel = make(true);
        Int32 changes = 0;
        carousel->SelectionChanged.Add([&](Carousel&, Int32) { ++changes; });
        CHECK(carousel->Next());
        CHECK(carousel->SelectedIndex == 1);
        CHECK(changes == 1);
        CHECK(carousel->Previous());
        CHECK(carousel->SelectedIndex == 0);
        CHECK(carousel->Previous());
        CHECK(carousel->SelectedIndex == 2);
        CHECK(!carousel->SetSelectedIndex(2));
        CHECK(carousel->SetSelectedIndex(0));
        CHECK(carousel->SetSelectedIndex(9));
        CHECK(carousel->SelectedIndex == 2);
        CHECK(carousel->SetSelectedIndex(-9));
        CHECK(carousel->SelectedIndex == 0);
        CHECK(carousel->Next());
        CHECK(carousel->SelectedIndex == 1);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(380, 110);
        CHECK(carousel->OnMousePressed(press));
        CHECK(carousel->SelectedIndex == 2);
        press.Position = UiPoint(20, 110);
        CHECK(carousel->OnMousePressed(press));
        CHECK(carousel->SelectedIndex == 1);
        // 点击右侧项（下标 2，选中 1 时其矩形为 220..360）
        press.Position = UiPoint(230, 90);
        CHECK(carousel->OnMousePressed(press));
        CHECK(carousel->SelectedIndex == 2);
        // 此时左侧项为下标 1（x=40..180），点击切到 1
        press.Position = UiPoint(60, 90);
        CHECK(carousel->OnMousePressed(press));
        CHECK(carousel->SelectedIndex == 1);

        MouseWheelEventArgs wheel;
        wheel.Delta = 120;
        CHECK(carousel->OnMouseWheel(wheel));
        CHECK(carousel->SelectedIndex == 0);
        wheel.Delta = -120;
        CHECK(carousel->OnMouseWheel(wheel));
        CHECK(carousel->SelectedIndex == 1);

        KeyEventArgs key;
        key.Key = UiKey::Right;
        CHECK(carousel->OnKeyPressed(key));
        CHECK(carousel->SelectedIndex == 2);
        key.Key = UiKey::Left;
        CHECK(carousel->OnKeyPressed(key));
        CHECK(carousel->SelectedIndex == 1);
        key.Key = UiKey::End;
        CHECK(carousel->OnKeyPressed(key));
        CHECK(carousel->SelectedIndex == 2);
        key.Key = UiKey::Home;
        CHECK(carousel->OnKeyPressed(key));
        CHECK(carousel->SelectedIndex == 0);
        key.Key = UiKey::Escape;
        (void)carousel->OnKeyPressed(key);
        CHECK(carousel->SelectedIndex == 0);
        delete carousel;
    }

    CHECK_SECTION("轮播590 / 渲染与 XAML");
    {
        UiSurface surface(400, 220);
        auto* carousel = new Carousel();
        carousel->Items.PushBack(String("A"));
        carousel->Items.PushBack(String("B"));
        carousel->Items.PushBack(String("C"));
        carousel->NormalizeSelection();
        carousel->ItemBackground = Drawing::Color::FromArgb(0xFFFF00FFu);
        carousel->ShowArrows = false;
        surface.SetRoot(carousel);
        surface.Render();
        CHECK(surface.Frame().Row(50)[110] == 0xFFFF00FFu);
        const UInt32 side = surface.Frame().Row(80)[330];
        CHECK(((side >> 16) & 0xFFu) < 0xFFu);

        XamlContext context;
        UiSurface xamlSurface(400, 240);
        CHECK(XamlLoader::Apply(String(
            "<Carousel Items=\"A,B,C\" SelectedIndex=\"1\" ItemWidth=\"180\" "
            "ItemHeight=\"120\" SideScalePercent=\"60\" Spacing=\"70\" "
            "IsLooping=\"False\" ShowArrows=\"False\"/>"), xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* xamlCarousel = dynamic_cast<Carousel*>(xamlSurface.GetRoot());
        CHECK(xamlCarousel != nullptr);
        if (xamlCarousel != nullptr)
        {
            CHECK(xamlCarousel->Items.Count() == 3);
            CHECK(xamlCarousel->SelectedIndex == 1);
            CHECK(xamlCarousel->ItemWidth == 180);
            CHECK(xamlCarousel->ItemHeight == 120);
            CHECK(xamlCarousel->SideScalePercent == 60);
            CHECK(xamlCarousel->Spacing == 70);
            CHECK(!xamlCarousel->IsLooping);
            CHECK(!xamlCarousel->ShowArrows);
        }
    }
}
