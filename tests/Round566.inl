// ============================================================================
//  第 566 批：InfoBadge / NumberBox
//  oracle：徽标圆点/数字/上限显示与测量、数字框钳制/步进/环绕/小数位/后缀、
//  键盘/按钮/滚轮交互、XAML 工厂与属性。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound566()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体566 / InfoBadge");
    {
        InfoBadge badge;
        CHECK(badge.Value == -1);
        CHECK(badge.DisplayText().IsEmpty());
        UiSize size = badge.MeasureOverride(UiSize(100, 100));
        CHECK(size.Width == 8 && size.Height == 8);

        badge.SetValue(5);
        CHECK(badge.DisplayText() == String("5"));
        size = badge.MeasureOverride(UiSize(100, 100));
        CHECK(size.Height == 8);
        CHECK(size.Width >= 8);

        badge.SetValue(150);
        CHECK(badge.DisplayText() == String("99+"));
        badge.MaxDisplayValue = 500;
        CHECK(badge.DisplayText() == String("150"));

        badge.SetValue(-3);
        CHECK(badge.DisplayText().IsEmpty());
        CHECK(badge.MeasureOverride(UiSize(0, 0)).Width == 8);

        // 渲染：底色出现在徽标矩形内
        UiSurface surface(80, 40);
        auto* host = new InfoBadge();
        host->Value = 7;
        host->BadgeColor = Drawing::Color::FromArgb(0xFFFF00FFu);
        host->DotSize = 14;
        surface.SetRoot(host);
        surface.Render();
        const UiRect rect = host->GetFinalRect();
        bool found = false;
        for (Int32 y = rect.Y; y < rect.Y + rect.Height && !found; ++y)
        {
            for (Int32 x = rect.X; x < rect.X + rect.Width; ++x)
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

    CHECK_SECTION("本体566 / NumberBox 数值");
    {
        NumberBox box;
        CHECK(box.Value == 0.0);
        CHECK(box.FormatText() == String("0"));

        CHECK(!box.SetValue(0.0));
        CHECK(box.SetValue(150.0));
        CHECK(box.Value == 100.0);
        CHECK(box.FormatText() == String("100"));

        box.Minimum = -10.0;
        box.Maximum = 10.0;
        CHECK(box.SetValue(-20.0));
        CHECK(box.Value == -10.0);

        // 步进与环绕：10 + 1 = 11，按区间长度 20 环绕到 -9
        CHECK(box.SetValue(10.0));
        CHECK(box.StepBy(1));
        CHECK(box.Value == -9.0);
        box.IsWrap = false;
        CHECK(box.SetValue(10.0));
        CHECK(!box.StepBy(1));
        CHECK(box.Value == 10.0);

        // 小数位与后缀
        box.Minimum = 0.0;
        box.Maximum = 100.0;
        box.DecimalPlaces = 2;
        (void)box.SetValue(1.234);
        CHECK(box.FormatText() == String("1.23"));
        box.Suffix = String(" kg");
        CHECK(box.FormatText() == String("1.23 kg"));
        box.DecimalPlaces = 1;
        CHECK(box.FormatText() == String("1.2 kg"));

        box.Step = 0.1;
        (void)box.SetValue(1.2);
        CHECK(box.StepBy(1));
        CHECK(box.Value == 1.3);
        CHECK(box.FormatText() == String("1.3 kg"));
    }

    CHECK_SECTION("本体566 / NumberBox 交互");
    {
        NumberBox box;
        box.Minimum = 0.0;
        box.Maximum = 10.0;
        box.Step = 1.0;
        box.IsWrap = false;
        box.Arrange(UiRect(0, 0, 120, 28));
        CHECK(box.UpButtonRect().Width == 18);
        CHECK(box.UpButtonRect().X == 102);
        CHECK(box.DownButtonRect().Y == 14);
        CHECK(box.DownButtonRect().Height == 14);
        CHECK(box.ContentRect().Width == 120 - 12 - 18);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        (void)box.SetValue(4.0);
        press.Position = UiPoint(box.UpButtonRect().X + 8,
                                 box.UpButtonRect().Y + 7);
        CHECK(box.OnMousePressed(press));
        CHECK(box.Value == 5.0);
        press.Position = UiPoint(box.DownButtonRect().X + 8,
                                 box.DownButtonRect().Y + 7);
        CHECK(box.OnMousePressed(press));
        CHECK(box.Value == 4.0);

        KeyEventArgs key;
        key.Key = UiKey::Up;
        CHECK(box.OnKeyPressed(key));
        CHECK(box.Value == 5.0);
        key.Key = UiKey::Down;
        CHECK(box.OnKeyPressed(key));
        CHECK(box.Value == 4.0);
        key.Key = UiKey::PageUp;
        CHECK(box.OnKeyPressed(key));
        CHECK(box.Value == 10.0);      // 4 + 10 钳制到上限
        key.Key = UiKey::Home;
        CHECK(box.OnKeyPressed(key));
        CHECK(box.Value == 0.0);
        key.Key = UiKey::End;
        CHECK(box.OnKeyPressed(key));
        CHECK(box.Value == 10.0);

        MouseWheelEventArgs wheel;
        wheel.Delta = 120;
        box.IsWrap = true;             // End 之后为 10，开启环绕验证 10+1 → 1
        CHECK(box.OnMouseWheel(wheel));
        CHECK(box.Value == 1.0);       // 10 + 1 环绕到 1
        wheel.Delta = -120;
        CHECK(box.OnMouseWheel(wheel));
        CHECK(box.Value == 0.0);

        // 禁用：键盘与按钮都不响应
        box.IsEnabled = false;
        key.Key = UiKey::Up;
        CHECK(!box.OnKeyPressed(key));
        CHECK(!box.OnMouseWheel(wheel));
        const Float64 before = box.Value;
        (void)box.OnMousePressed(press);
        CHECK(box.Value == before);
    }

    CHECK_SECTION("本体566 / 关键交互数值复核");
    {
        NumberBox box;
        box.Minimum = 0.0;
        box.Maximum = 10.0;
        (void)box.SetValue(10.0);
        MouseWheelEventArgs wheel;
        wheel.Delta = 120;
        CHECK(box.OnMouseWheel(wheel));
        // 10 + 1 = 11，区间长度 10，环绕到 1
        CHECK(box.Value == 1.0);
    }

    CHECK_SECTION("本体566 / XAML 接入");
    {
        XamlContext context;
        UiSurface surface(300, 160);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "<NumberBox Value=\"5\" Minimum=\"0\" Maximum=\"10\" Step=\"2\" "
            "DecimalPlaces=\"1\" Suffix=\"%\"/>"
            "<NumberBox Maximum=\"10\" Value=\"50\"/>"
            "<InfoBadge Value=\"12\" MaxDisplayValue=\"9\" DotSize=\"10\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 3);
        if (root == nullptr) { return; }
        auto* first = dynamic_cast<NumberBox*>(root->GetChildAt(0));
        CHECK(first != nullptr);
        if (first != nullptr)
        {
            CHECK(first->Value == 5.0);
            CHECK(first->Step == 2.0);
            CHECK(first->DecimalPlaces == 1);
            CHECK(first->Suffix == String("%"));
            CHECK(first->FormatText() == String("5.0%"));
        }
        auto* clamped = dynamic_cast<NumberBox*>(root->GetChildAt(1));
        CHECK(clamped != nullptr);
        if (clamped != nullptr) { CHECK(clamped->Value == 10.0); }
        auto* badge = dynamic_cast<InfoBadge*>(root->GetChildAt(2));
        CHECK(badge != nullptr);
        if (badge != nullptr)
        {
            CHECK(badge->Value == 12);
            CHECK(badge->DotSize == 10);
            CHECK(badge->DisplayText() == String("9+"));
        }
    }
}
