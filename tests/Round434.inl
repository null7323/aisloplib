// ============================================================================
//  第 434 批：Slider 刻度、吸附与垂直方向
//  oracle：刻度吸附取最近刻度并在端点钳制；键盘/滚轮步进经过吸附；
//  垂直方向按 Y 反向量取；刻度像素位置与方向一致。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiControls.h"

static void TestRound434()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体434 / 刻度吸附");
    {
        Slider slider;
        slider.Minimum = 0.0;
        slider.Maximum = 100.0;
        slider.TickFrequency = 10.0;
        slider.IsSnapToTickEnabled = true;
        slider.Value = 0.0;

        Int32 changes = 0;
        slider.ValueChanged = [&changes](Slider&, double) { ++changes; };

        slider.SetValue(24.0);
        CHECK(slider.Value == 20.0);
        slider.SetValue(26.0);
        CHECK(slider.Value == 30.0);
        slider.SetValue(95.0);
        CHECK(slider.Value == 100.0);
        slider.SetValue(-5.0);
        CHECK(slider.Value == 0.0);
        slider.SetValue(105.0);
        CHECK(slider.Value == 100.0);
        CHECK(changes == 5);

        // 最大值不在刻度上时仍以最大值为准
        slider.Maximum = 95.0;
        slider.Value = 0.0;
        slider.SetValue(95.0);
        CHECK(slider.Value == 95.0);
    }

    CHECK_SECTION("本体434 / 键盘与滚轮经过吸附");
    {
        UiSurface surface(120, 24);
        auto* slider = new Slider();
        slider->TickFrequency = 10.0;
        slider->IsSnapToTickEnabled = true;
        slider->SmallChange = 6.0;
        surface.SetRoot(slider);
        surface.SetFocusedElement(slider);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(slider->Value == 10.0);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(slider->Value == 0.0);
        CHECK(surface.HandleKey(UiKey::PageUp, '\0'));
        CHECK(slider->Value == 10.0);

        // 关闭吸附后滚轮按 SmallChange 精确步进
        slider->IsSnapToTickEnabled = false;
        slider->SetValue(50.0);
        CHECK(surface.HandleMouseWheel(50, 10, -120));
        CHECK(slider->Value == 44.0);
        CHECK(surface.HandleMouseWheel(50, 10, 120));
        CHECK(slider->Value == 50.0);
    }

    CHECK_SECTION("本体434 / 垂直方向");
    {
        Slider probe;
        probe.Orientation = Slider::OrientationType::Vertical;
        const UiSize size = probe.MeasureOverride(UiSize(200, 100));
        CHECK(size.Width == 24);
        CHECK(size.Height == 80);

        UiSurface surface(24, 100);
        auto* slider = new Slider();
        slider->Orientation = Slider::OrientationType::Vertical;
        slider->ThumbColor = Drawing::Color::FromArgb(0xFF008000u);
        surface.SetRoot(slider);
        surface.Render();

        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(12, 4);
        CHECK(slider->OnMousePressed(args));
        CHECK(slider->Value == 100.0);
        surface.Render();
        CHECK(surface.Frame().Row(6)[12] == 0xFF008000u);   // 滑块在顶部

        args.Position = UiPoint(12, 96);
        CHECK(slider->OnMousePressed(args));
        CHECK(slider->Value == 0.0);
        surface.Render();
        CHECK(surface.Frame().Row(94)[12] == 0xFF008000u);  // 滑块在底部
    }

    CHECK_SECTION("本体434 / 刻度绘制");
    {
        UiSurface surface(104, 24);
        auto* slider = new Slider();
        slider->ShowTicks = true;
        slider->TickFrequency = 25.0;
        slider->TickColor = Drawing::Color::FromArgb(0xFFFF0000u);
        surface.SetRoot(slider);
        surface.Render();

        // 刻度线 y = 14..17；x = 4 + fraction * 92
        CHECK(surface.Frame().Row(14)[27] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(14)[50] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(14)[73] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(14)[96] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(14)[28] != 0xFFFF0000u);
    }
}
