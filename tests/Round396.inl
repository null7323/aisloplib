// ============================================================================
//  第 396 批：自动消失通知与模态对话框
//  oracle：像素检查通知色条/图标/文本与关闭按钮；倒计时自动关闭、
//  Show 重置、事件计数；对话框遮罩/居中/按钮命中与确认/取消结果。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound396()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体396 / 自动消失通知");
    {
        UiSurface surface(260, 60);
        auto* toast = new Toast();
        toast->Severity = GuiSeverity::Success;
        toast->BackgroundColor = Drawing::Color::FromArgb(0xFF252526u);
        toast->SuccessColor = Drawing::Color::FromArgb(0xFF22C55Eu);
        toast->Foreground = Drawing::Color::White;
        toast->CloseColor = Drawing::Color::White;
        Int32 closed = 0;
        (void)toast->AddClosedHandler([&closed](Toast&) { ++closed; });
        toast->Show(String("Deployed"), 2.0);
        surface.SetRoot(toast);
        surface.Render();

        CHECK(std::string(toast->GetTypeName()) == "Toast");
        CHECK(toast->IsOpen);
        CHECK(toast->Remaining() == 2.0);
        CHECK(surface.Frame().Row(30)[2] == 0xFF22C55Eu);
        CHECK(surface.Frame().Row(30)[22] == 0xFF22C55Eu);
        SizeType textPixels = 0;
        for (SizeType y = 20; y < 40; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 40; x < 180; ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++textPixels; }
            }
        }
        CHECK(textPixels > 5);

        toast->Advance(1.0);
        CHECK(toast->Remaining() > 0.99 && toast->Remaining() < 1.01);
        CHECK(closed == 0);
        toast->Advance(1.1);
        CHECK(!toast->IsOpen);
        CHECK(closed == 1);
        surface.Render();
        CHECK(surface.Frame().Row(10)[10] == 0xFF202020u);

        toast->Show(String("Saved"), 3.0);
        CHECK(toast->IsOpen);
        CHECK(toast->Remaining() == 3.0);
        surface.Render();
        CHECK(surface.HandleMousePressed(245, 30, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(245, 30, UiMouseButton::Left));
        CHECK(!toast->IsOpen);
        CHECK(closed == 2);

        toast->Show(String("Auto"), 0.5);
        toast->Advance(0.6);
        CHECK(!toast->IsOpen);
        CHECK(closed == 3);
        toast->Advance(1.0);
        CHECK(closed == 3);
    }

    CHECK_SECTION("本体396 / 模态对话框");
    {
        UiSurface surface(400, 260);
        auto* dialog = new ModalDialog();
        dialog->Title = String("Delete");
        dialog->Message = String("Remove service?");
        dialog->ScrimColor = Drawing::Color::FromArgb(0xFF101010u);
        dialog->BackgroundColor = Drawing::Color::FromArgb(0xFF252526u);
        dialog->ConfirmColor = Drawing::Color::FromArgb(0xFF22C55Eu);
        dialog->CancelBorder = Drawing::Color::FromArgb(0xFF3F3F46u);
        dialog->TitleColor = Drawing::Color::White;
        dialog->MessageColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        Int32 result = -1;
        Int32 results = 0;
        (void)dialog->AddResultHandler(
            [&result, &results](ModalDialog&, bool confirmed)
            {
                result = confirmed ? 1 : 0;
                ++results;
            });
        dialog->Open();
        surface.SetRoot(dialog);
        surface.Render();

        CHECK(std::string(dialog->GetTypeName()) == "ModalDialog");
        CHECK(dialog->IsOpen);
        CHECK(dialog->MeasureOverride(UiSize(400, 260)).Width == 320);
        CHECK(surface.Frame().Row(5)[5] == 0xFF101010u);
        CHECK(surface.Frame().Row(50)[50] == 0xFF252526u);
        CHECK(surface.Frame().Row(250)[395] == 0xFF101010u);

        SizeType titlePixels = 0;
        SizeType messagePixels = 0;
        for (SizeType y = 56; y < 72; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 56; x < 200; ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++titlePixels; }
            }
        }
        for (SizeType y = 84; y < 96; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 56; x < 220; ++x)
            {
                if (row[x] == 0xFFB0B0B0u) { ++messagePixels; }
            }
        }
        CHECK(titlePixels > 0);
        CHECK(messagePixels > 0);

        CHECK(surface.HandleMousePressed(228, 190, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(228, 190, UiMouseButton::Left));
        CHECK(dialog->IsOpen == false);
        CHECK(results == 1);
        CHECK(result == 1);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFF202020u);

        dialog->Open();
        surface.Render();
        CHECK(surface.HandleMousePressed(308, 190, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(308, 190, UiMouseButton::Left));
        CHECK(!dialog->IsOpen);
        CHECK(results == 2);
        CHECK(result == 0);

        dialog->Open();
        surface.Render();
        CHECK(surface.HandleMousePressed(20, 20, UiMouseButton::Left) == false);
        CHECK(surface.HandleMouseReleased(20, 20, UiMouseButton::Left) == false);
        CHECK(dialog->IsOpen);
        CHECK(results == 2);

        dialog->ShowCancel = false;
        surface.Render();
        CHECK(surface.HandleMousePressed(308, 190, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(308, 190, UiMouseButton::Left));
        CHECK(!dialog->IsOpen);
        CHECK(results == 3);
        CHECK(result == 1);
        CHECK(dialog->MeasureOverride(UiSize(400, 260)).Height == 0);
    }

    CHECK_SECTION("本体396 / 主题钩子");
    {
        const Drawing::Color accent = Drawing::Color::FromArgb(0xFF7C3AEDu);
        Toast toast;
        toast.ApplyThemeSurface(accent, Drawing::Color::Black,
                                Drawing::Color::White);
        CHECK(toast.BackgroundColor == accent);
        toast.ApplyThemeForeground(Drawing::Color::White);
        CHECK(toast.Foreground == Drawing::Color::White);

        ModalDialog dialog;
        dialog.ApplyThemeAccent(accent);
        CHECK(dialog.ConfirmColor == accent);
        dialog.ApplyThemeSurface(accent, Drawing::Color::Black,
                                 Drawing::Color::White);
        CHECK(dialog.BackgroundColor == accent);
        CHECK(dialog.CancelBorder == Drawing::Color::Black);
        dialog.ApplyThemeForeground(Drawing::Color::White);
        CHECK(dialog.TitleColor == Drawing::Color::White);
    }
}
