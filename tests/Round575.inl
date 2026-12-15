// ============================================================================
//  第 575 批：ColorSpectrum 颜色光谱
//  oracle：HSV/ARGB 互转、色板/色相条布局、鼠标取色、键盘调色、
//  渲染取样与 XAML 接入。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound575()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体575 / HSV 与 ARGB");
    {
        CHECK(ColorSpectrum::HsvToColor(0.0, 1.0, 1.0).ToArgb() == 0xFFFF0000u);
        CHECK(ColorSpectrum::HsvToColor(120.0, 1.0, 1.0).ToArgb() == 0xFF00FF00u);
        CHECK(ColorSpectrum::HsvToColor(240.0, 1.0, 1.0).ToArgb() == 0xFF0000FFu);
        CHECK(ColorSpectrum::HsvToColor(-120.0, 1.0, 1.0).ToArgb() ==
              ColorSpectrum::HsvToColor(240.0, 1.0, 1.0).ToArgb());
        CHECK(ColorSpectrum::HsvToColor(0.0, 0.0, 1.0).ToArgb() == 0xFFFFFFFFu);
        CHECK(ColorSpectrum::HsvToColor(0.0, 0.0, 0.0).ToArgb() == 0xFF000000u);

        Float64 hue = 0.0;
        Float64 saturation = 0.0;
        Float64 value = 0.0;
        ColorSpectrum::ColorToHsv(Drawing::Color::FromArgb(0xFFFF0000u), hue,
                                  saturation, value);
        CHECK(hue == 0.0);
        CHECK(saturation == 1.0);
        CHECK(value == 1.0);
        ColorSpectrum::ColorToHsv(Drawing::Color::FromArgb(0xFF00FF00u), hue,
                                  saturation, value);
        CHECK(hue == 120.0);
        ColorSpectrum::ColorToHsv(Drawing::Color::FromArgb(0xFF0000FFu), hue,
                                  saturation, value);
        CHECK(hue == 240.0);
        ColorSpectrum::ColorToHsv(Drawing::Color::FromArgb(0xFF808080u), hue,
                                  saturation, value);
        CHECK(saturation == 0.0);
        CHECK(hue == 0.0);
    }

    CHECK_SECTION("本体575 / 布局与取值");
    {
        auto* spectrum = new ColorSpectrum();
        spectrum->Hue = 120.0;
        spectrum->Saturation = 1.0;
        spectrum->Value = 1.0;
        const UiSize size = spectrum->MeasureOverride(UiSize(0, 0));
        CHECK(size.Width == spectrum->HueBarWidth + spectrum->Gap + 160);
        CHECK(size.Height == 160);
        spectrum->Arrange(UiRect(0, 0, 200, 160));
        CHECK(spectrum->SpectrumRect().Width == 172);
        CHECK(spectrum->HueRect().X == 180);
        CHECK(spectrum->HueRect().Width == 20);
        CHECK(spectrum->SelectedColor().ToArgb() == 0xFF00FF00u);
        const UiRect thumb = spectrum->ThumbRect();
        CHECK(thumb.Width == spectrum->ThumbRadius * 2);
        CHECK(thumb.X + thumb.Width / 2 == 171);
        CHECK(thumb.Y + thumb.Height / 2 == 0);

        spectrum->SetHsv(240.0, 0.5, 0.5);
        CHECK(spectrum->Hue == 240.0);
        CHECK(spectrum->Saturation == 0.5);
        CHECK(spectrum->Value == 0.5);
        spectrum->SetHsv(-10.0, 2.0, -1.0);
        CHECK(spectrum->Hue == 350.0);
        CHECK(spectrum->Saturation == 1.0);
        CHECK(spectrum->Value == 0.0);
        delete spectrum;
    }

    CHECK_SECTION("本体575 / 鼠标取色");
    {
        auto* spectrum = new ColorSpectrum();
        spectrum->Arrange(UiRect(0, 0, 200, 160));
        Int32 calls = 0;
        Drawing::Color last = Drawing::Color::Black;
        spectrum->ColorChanged.Add([&calls, &last](ColorSpectrum&, Drawing::Color color)
        {
            ++calls;
            last = color;
        });

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(spectrum->SpectrumRect().Width / 2, 80);
        CHECK(spectrum->OnMousePressed(press));
        CHECK(calls == 1);
        CHECK(last.ToArgb() == spectrum->SelectedColor().ToArgb());
        CHECK(spectrum->Saturation > 0.4 && spectrum->Saturation < 0.6);
        CHECK(spectrum->Value > 0.4 && spectrum->Value < 0.6);

        press.Position = UiPoint(spectrum->HueRect().X + 2, 80);
        CHECK(spectrum->OnMousePressed(press));
        CHECK(calls == 2);
        CHECK(spectrum->Hue > 180.0 && spectrum->Hue < 182.0);
        press.Position = UiPoint(spectrum->HueRect().X + 2, 159);
        CHECK(spectrum->OnMousePressed(press));
        CHECK(spectrum->Hue == 0.0 || spectrum->Hue > 350.0);

        spectrum->IsEnabled = false;
        const Int32 before = calls;
        press.Position = UiPoint(10, 10);
        CHECK(!spectrum->OnMousePressed(press));
        CHECK(calls == before);
        delete spectrum;
    }

    CHECK_SECTION("本体575 / 键盘与渲染");
    {
        UiSurface surface(200, 160);
        auto* spectrum = new ColorSpectrum();
        spectrum->Hue = 120.0;
        spectrum->BlockSize = 1;
        surface.SetRoot(spectrum);
        surface.Render();
        const UiRect board = spectrum->SpectrumRect();
        CHECK(surface.Frame().Row(board.Y)[static_cast<SizeType>(board.X + board.Width - 1)] ==
              0xFF00FF00u);
        const UiRect hueBar = spectrum->HueRect();
        const Drawing::Color expectedHue =
            ColorSpectrum::HsvToColor(2.0 * 360.0 / (hueBar.Height - 1), 1.0, 1.0);
        CHECK(surface.Frame().Row(hueBar.Y + 2)[static_cast<SizeType>(hueBar.X + 2)] ==
              expectedHue.ToArgb());

        spectrum->SetHsv(180.0, 0.5, 0.5);
        KeyEventArgs key;
        key.Key = UiKey::Right;
        CHECK(spectrum->OnKeyPressed(key));
        CHECK(spectrum->Hue == 181.0);
        key.Key = UiKey::Up;
        CHECK(spectrum->OnKeyPressed(key));
        CHECK(spectrum->Value > 0.5 && spectrum->Value < 0.52);
        key.Key = UiKey::PageDown;
        CHECK(spectrum->OnKeyPressed(key));
        CHECK(spectrum->Saturation < 0.5 && spectrum->Saturation > 0.44);
        key.Key = UiKey::Home;
        CHECK(spectrum->OnKeyPressed(key));
        CHECK(spectrum->Hue == 0.0);
        key.Key = UiKey::End;
        CHECK(spectrum->OnKeyPressed(key));
        CHECK(spectrum->Hue == 359.0);
    }

    CHECK_SECTION("本体575 / XAML 接入");
    {
        XamlContext context;
        UiSurface surface(300, 200);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><ColorSpectrum Hue=\"120\" Saturation=\"0.5\" Value=\"0.8\"/></StackPanel>"),
            surface, context));
        CHECK(!context.HasErrors());
        auto* panel = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(panel != nullptr && panel->ChildCount() == 1);
        if (panel != nullptr)
        {
            auto* spectrum = dynamic_cast<ColorSpectrum*>(panel->GetChildAt(0));
            CHECK(spectrum != nullptr);
            CHECK(spectrum != nullptr && spectrum->Hue == 120.0);
            CHECK(spectrum != nullptr && spectrum->Saturation == 0.5);
            CHECK(spectrum != nullptr &&
                  std::fabs(spectrum->Value - 0.8) < 1e-5);
        }
    }
}
