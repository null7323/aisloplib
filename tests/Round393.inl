// ============================================================================
//  第 393 批：骨架屏、旋转指示器与步骤条
//  oracle：像素检查骨架条/高光移动、旋转弧随角度变化、步骤圆三态、
//  连接线、标签与点击事件。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound393()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体393 / 骨架屏");
    {
        UiSurface surface(240, 60);
        auto* skeleton = new Skeleton();
        skeleton->Lines = 3;
        skeleton->LineHeight = 10;
        skeleton->Gap = 8;
        skeleton->CornerRadius = 0;
        skeleton->BaseColor = Drawing::Color::FromArgb(0xFF2D2D30u);
        skeleton->HighlightColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        surface.SetRoot(skeleton);
        surface.Render();

        CHECK(std::string(skeleton->GetTypeName()) == "Skeleton");
        CHECK(skeleton->GetDesiredSize().Height == 46);
        CHECK(surface.Frame().Row(5)[100] == 0xFF2D2D30u);
        CHECK(surface.Frame().Row(5)[230] == 0xFF2D2D30u);
        CHECK(surface.Frame().Row(41)[100] == 0xFF2D2D30u);
        CHECK(surface.Frame().Row(41)[200] == 0xFF202020u);
        CHECK(skeleton->Phase() == 0.0);

        skeleton->Advance(0.5);
        CHECK(skeleton->Phase() > 0.19 && skeleton->Phase() < 0.21);
        surface.Render();
        CHECK(surface.Frame().Row(5)[30] == 0xFF3E3E42u);
        CHECK(surface.Frame().Row(5)[100] == 0xFF2D2D30u);

        skeleton->Advance(0.5);
        surface.Render();
        CHECK(surface.Frame().Row(5)[100] == 0xFF3E3E42u);

        skeleton->Reset();
        CHECK(skeleton->Phase() == 0.0);
        skeleton->Advance(-1.0);
        CHECK(skeleton->Phase() == 0.0);

        UiSurface empty(120, 40);
        auto* blank = new Skeleton();
        blank->Lines = 0;
        empty.SetRoot(blank);
        empty.Render();
        CHECK(blank->GetDesiredSize().Height == 0);
        CHECK(empty.Frame().Row(10)[60] == 0xFF202020u);
    }

    CHECK_SECTION("本体393 / 旋转指示器");
    {
        UiSurface surface(30, 30);
        auto* spinner = new BusySpinner();
        spinner->Thickness = 3;
        spinner->IndicatorColor = Drawing::Color::FromArgb(0xFF00FF00u);
        spinner->TrackColor = Drawing::Color::FromArgb(0xFF333333u);
        spinner->SpeedDegrees = 360.0;
        surface.SetRoot(spinner);
        surface.Render();

        CHECK(std::string(spinner->GetTypeName()) == "BusySpinner");
        CHECK(spinner->AngleDegrees() == 0.0);
        CHECK(surface.Frame().Row(15)[27] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(3)[15] == 0xFF333333u);
        CHECK(surface.Frame().Row(15)[15] == 0xFF202020u);

        spinner->Advance(0.25);
        CHECK(spinner->AngleDegrees() > 89.0 && spinner->AngleDegrees() < 91.0);
        surface.Render();
        CHECK(surface.Frame().Row(15)[27] == 0xFF333333u);
        CHECK(surface.Frame().Row(27)[15] == 0xFF00FF00u);

        spinner->Advance(10.0);
        CHECK(spinner->AngleDegrees() >= 0.0);
        CHECK(spinner->AngleDegrees() < 360.0);
        spinner->Advance(-5.0);
    }

    CHECK_SECTION("本体393 / 步骤条");
    {
        UiSurface surface(300, 40);
        auto* stepper = new StepIndicator();
        stepper->Steps = {String("One"), String("Two"), String("Three")};
        stepper->CurrentStep = 1;
        stepper->Radius = 8;
        stepper->CompletedColor = Drawing::Color::FromArgb(0xFF22C55Eu);
        stepper->PendingColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        stepper->ConnectorColor = Drawing::Color::FromArgb(0xFF606060u);
        stepper->LabelColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        stepper->CurrentLabelColor = Drawing::Color::White;
        Int32 selected = -1;
        (void)stepper->AddStepHandler(
            [&selected](StepIndicator&, Int32 index) { selected = index; });
        surface.SetRoot(stepper);
        surface.Render();

        CHECK(std::string(stepper->GetTypeName()) == "StepIndicator");
        CHECK(stepper->GetDesiredSize().Height
              == GuiFont::MeasureHeight(1) + 28);
        CHECK(surface.Frame().Row(6)[44] == 0xFF22C55Eu);
        CHECK(surface.Frame().Row(6)[144] == 0xFF22C55Eu);
        CHECK(surface.Frame().Row(6)[244] == 0xFF3E3E42u);
        CHECK(surface.Frame().Row(10)[100] == 0xFF606060u);

        SizeType currentLabelPixels = 0;
        for (SizeType y = 20; y < 30; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 130; x < 170; ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++currentLabelPixels; }
            }
        }
        CHECK(currentLabelPixels > 0);

        CHECK(surface.HandleMousePressed(250, 10, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(250, 10, UiMouseButton::Left));
        CHECK(stepper->CurrentStep == 2);
        CHECK(selected == 2);
        surface.Render();
        CHECK(surface.Frame().Row(6)[244] == 0xFF22C55Eu);

        stepper->SetCurrentStep(99);
        CHECK(stepper->CurrentStep == 2);
        CHECK(selected == 2);
        stepper->SetCurrentStep(0);
        CHECK(stepper->CurrentStep == 0);
        CHECK(selected == 0);

        stepper->Clear();
        CHECK(stepper->Steps.empty());
        CHECK(stepper->MeasureOverride(UiSize(300, 40)).Width == 0);
        surface.Render();
    }

    CHECK_SECTION("本体393 / 主题钩子");
    {
        const Drawing::Color accent = Drawing::Color::FromArgb(0xFF7C3AEDu);
        Skeleton skeleton;
        skeleton.ApplyThemeSurface(accent, Drawing::Color::Black,
                                   Drawing::Color::White);
        CHECK(skeleton.BaseColor == accent);
        CHECK(skeleton.HighlightColor == Drawing::Color::White);

        BusySpinner spinner;
        spinner.ApplyThemeAccent(accent);
        CHECK(spinner.IndicatorColor == accent);

        StepIndicator stepper;
        stepper.ApplyThemeAccent(accent);
        CHECK(stepper.CompletedColor == accent);
        stepper.ApplyThemeSurface(Drawing::Color::Black,
                                  Drawing::Color::FromArgb(0xFF404040u),
                                  Drawing::Color::White);
        CHECK(stepper.PendingColor == Drawing::Color::FromArgb(0xFF404040u));
        CHECK(stepper.ConnectorColor == Drawing::Color::FromArgb(0xFF404040u));
    }
}
