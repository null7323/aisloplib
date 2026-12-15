// ============================================================================
//  第 521 批：GuiWidgets 星级评分与可关闭标签片
//  oracle：Rating 的值钳制/回调/星矩形与命中映射/悬停预览/键盘操作/
//  只读与清零语义；Chip 的测量含关闭叉、点击分区、关闭幂等、Reopen 与
//  选中态着色。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiWidgets.h"

static void TestRound521()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto anyColorIn = [](UiSurface& surface, const UiRect& rect, UInt32 color)
    {
        const SizeType frameWidth = surface.Frame().Width();
        const SizeType frameHeight = surface.Frame().Height();
        for (Int32 y = rect.Y; y < rect.Y + rect.Height && y < static_cast<Int32>(frameHeight); ++y)
        {
            for (Int32 x = rect.X; x < rect.X + rect.Width && x < static_cast<Int32>(frameWidth); ++x)
            {
                if (x < 0 || y < 0) { continue; }
                if (surface.Frame().Row(y)[static_cast<SizeType>(x)] == color)
                {
                    return true;
                }
            }
        }
        return false;
    };

    CHECK_SECTION("本体521 / Rating 值与回调");
    {
        Rating rating;
        CHECK(rating.MaxValue == 5);
        CHECK(rating.Value == 0);
        CHECK(rating.ValueText() == String("0/5"));

        Int32 calls = 0;
        Int32 last = -1;
        rating.ValueChanged = [&calls, &last](Rating&, Int32 value)
        {
            ++calls;
            last = value;
        };
        rating.SetValue(3);
        CHECK(rating.Value == 3);
        CHECK(calls == 1 && last == 3);
        rating.SetValue(3);             // 相同值不重复回调
        CHECK(calls == 1);
        rating.SetValue(99);
        CHECK(rating.Value == 5);
        CHECK(calls == 2 && last == 5);
        rating.SetValue(-2);
        CHECK(rating.Value == 0);
        CHECK(calls == 3 && last == 0);

        // 收窄星数时当前值被钳制
        rating.SetValue(5);
        rating.SetMaxValue(3);
        CHECK(rating.MaxValue == 3);
        CHECK(rating.Value == 3);
        CHECK(rating.ValueText() == String("3/3"));
        rating.SetMaxValue(0);
        CHECK(rating.MaxValue == 1);    // 下限 1
    }

    CHECK_SECTION("本体521 / Rating 布局与命中");
    {
        UiSurface surface(200, 40);
        auto* rating = new Rating();
        rating->StarSize = 18;
        rating->Spacing = 2;
        rating->Measure(UiSize(200, 40));
        CHECK(rating->GetDesiredSize().Width == 5 * 18 + 4 * 2);
        surface.SetRoot(rating);
        surface.Render();

        const UiRect first = rating->GetStarRect(0);
        const UiRect second = rating->GetStarRect(1);
        const UiRect fifth = rating->GetStarRect(4);
        CHECK(first.Width == 18 && first.Height == 18);
        CHECK(second.X == first.X + 20);
        CHECK(fifth.X == first.X + 4 * 20);
        CHECK(rating->GetStarRect(5).Width == 0);
        CHECK(rating->GetStarRect(-1).Width == 0);

        // 命中：星中心 -> 星号；空隙归左星；右侧外 -> 满值；左侧外 -> 0
        CHECK(rating->ValueAt(first.X + 4) == 1);
        CHECK(rating->ValueAt(second.X + 9) == 2);
        CHECK(rating->ValueAt(second.X - 1) == 1);
        CHECK(rating->ValueAt(fifth.X + 17) == 5);
        CHECK(rating->ValueAt(fifth.X + 100) == 5);
        CHECK(rating->ValueAt(first.X - 1) == 0);

        // 点击第三颗星 -> 3；再次点击同值 -> 清零
        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(rating->GetStarRect(2).X + 9,
                                rating->GetStarRect(2).Y + 9);
        CHECK(rating->OnMousePressed(args));
        CHECK(rating->Value == 3);
        CHECK(rating->OnMousePressed(args));
        CHECK(rating->Value == 0);

        // 关闭清零后保持：同值点击不再变化
        rating->AllowClear = false;
        CHECK(rating->OnMousePressed(args));
        CHECK(rating->Value == 3);
        CHECK(rating->OnMousePressed(args));
        CHECK(rating->Value == 3);
    }

    CHECK_SECTION("本体521 / Rating 悬停与只读");
    {
        UiSurface surface(200, 40);
        auto* rating = new Rating();
        surface.SetRoot(rating);
        surface.Render();

        const UiRect third = rating->GetStarRect(2);
        CHECK(rating->OnMouseMove(MouseMoveEventArgs{
            UiPoint(third.X + 4, third.Y + 4)}));
        CHECK(rating->HoverValue == 3);
        rating->OnMouseMove(MouseMoveEventArgs{UiPoint(-10, -10)});
        CHECK(rating->HoverValue == -1);

        rating->IsReadOnly = true;
        CHECK(!rating->IsFocusable());
        rating->OnMouseMove(MouseMoveEventArgs{UiPoint(third.X + 4, third.Y + 4)});
        CHECK(rating->HoverValue == -1);
        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(third.X + 4, third.Y + 4);
        rating->SetValue(2);
        CHECK(!rating->OnMousePressed(args));
        CHECK(rating->Value == 2);
        CHECK(!rating->OnKeyPressed(KeyEventArgs{UiKey::Right, '\0'}));
        CHECK(rating->Value == 2);
    }

    CHECK_SECTION("本体521 / Rating 键盘与着色");
    {
        UiSurface surface(200, 40);
        auto* rating = new Rating();
        rating->FilledColor = Drawing::Color::FromArgb(0xFFFFAA00u);
        rating->EmptyColor = Drawing::Color::FromArgb(0xFF333333u);
        surface.SetRoot(rating);
        surface.Render();
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == rating);

        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(rating->Value == 1);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(rating->Value == 5);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));   // 上限钳制
        CHECK(rating->Value == 5);
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(rating->Value == 0);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));    // 下限钳制
        CHECK(rating->Value == 0);
        CHECK(surface.HandleKey(UiKey::Space, '\0'));   // 非满值 -> 满值
        CHECK(rating->Value == 5);
        CHECK(surface.HandleKey(UiKey::Space, '\0'));   // 满值 -> 清零
        CHECK(rating->Value == 0);

        rating->SetValue(2);
        surface.Render();
        CHECK(anyColorIn(surface, rating->GetStarRect(0), 0xFFFFAA00u));
        CHECK(anyColorIn(surface, rating->GetStarRect(1), 0xFFFFAA00u));
        CHECK(anyColorIn(surface, rating->GetStarRect(3), 0xFF333333u));
        CHECK(!anyColorIn(surface, rating->GetStarRect(3), 0xFFFFAA00u));
    }

    CHECK_SECTION("本体521 / Chip 布局与点击分区");
    {
        UiSurface surface(240, 60);
        auto* chip = new Chip();
        chip->SetText(String("alpha"));
        surface.SetRoot(chip);
        surface.Render();

        CHECK(String(chip->GetTypeName()) == String("Chip"));
        const UiRect box = chip->GetFinalRect();
        CHECK(box.Width > 0 && box.Height > 0);
        const UiRect close = chip->GetCloseRect();
        CHECK(close.Width == 8);
        CHECK(close.X + close.Width == box.X + box.Width - chip->Padding.Right);
        CHECK(close.Y >= box.Y && close.Y + close.Height <= box.Y + box.Height);

        Int32 clicks = 0;
        Int32 closes = 0;
        chip->Clicked = [&clicks](Chip&) { ++clicks; };
        chip->Closed = [&closes](Chip&) { ++closes; };

        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(box.X + chip->Padding.Left + 2, box.Y + box.Height / 2);
        CHECK(chip->OnMousePressed(args));
        CHECK(clicks == 1);
        CHECK(closes == 0);

        args.Position = UiPoint(close.X + close.Width / 2, close.Y + close.Height / 2);
        CHECK(chip->OnMousePressed(args));
        CHECK(closes == 1);
        CHECK(chip->IsClosed);
        CHECK(chip->Visibility == UiVisibility::Collapsed);
        // 关闭幂等：重复关闭不再回调
        chip->Close();
        CHECK(closes == 1);

        chip->Reopen();
        CHECK(!chip->IsClosed);
        CHECK(chip->Visibility == UiVisibility::Visible);
        chip->Close();
        CHECK(closes == 2);
    }

    CHECK_SECTION("本体521 / Chip 键盘与选中着色");
    {
        UiSurface surface(240, 60);
        auto* chip = new Chip();
        chip->SetText(String("beta"));
        chip->Background = Drawing::Color::FromArgb(0xFF2050A0u);
        chip->SelectedBackground = Drawing::Color::FromArgb(0xFFA05020u);
        surface.SetRoot(chip);
        surface.Render();
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == chip);

        Int32 clicks = 0;
        Int32 closes = 0;
        chip->Clicked = [&clicks](Chip&) { ++clicks; };
        chip->Closed = [&closes](Chip&) { ++closes; };
        CHECK(surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(clicks == 1);
        CHECK(surface.HandleKey(UiKey::Delete, '\0'));
        CHECK(closes == 1);
        CHECK(chip->IsClosed);

        chip->Reopen();
        chip->IsSelected = true;
        surface.Render();
        const UiRect box = chip->GetFinalRect();
        CHECK(anyColorIn(surface, UiRect(box.X + box.Width / 2, box.Y + 2, 1, 1),
                         0xFFA05020u));
        chip->IsSelected = false;
        surface.Render();
        CHECK(anyColorIn(surface, UiRect(box.X + box.Width / 2, box.Y + 2, 1, 1),
                         0xFF2050A0u));
        // 不显示关闭叉时测量变窄且命中矩形为空
        chip->InvalidateMeasure();
        chip->Measure(UiSize(240, 60));
        const Int32 widthWithClose = chip->GetDesiredSize().Width;
        chip->ShowCloseButton = false;
        chip->InvalidateMeasure();
        chip->Measure(UiSize(240, 60));
        CHECK(chip->GetCloseRect().Width == 0);
        CHECK(chip->GetDesiredSize().Width == widthWithClose - 12);
    }
}
