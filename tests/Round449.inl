// ============================================================================
//  第 449 批：ToastHost 通知堆叠与 ModalDialog 键盘
//  oracle：右上/右下堆叠坐标；超时自动移除并上移；MaxToasts 删除最旧；
//  模态框 Enter 确认、Esc 取消并触发结果；两者均可聚焦。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiOverlays.h"

static void TestRound449()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体449 / 通知堆叠");
    {
        UiSurface surface(300, 200);
        auto* host = new ToastHost();
        host->Placement = ToastHost::PlacementMode::TopRight;
        host->Show(String("Hello"), GuiSeverity::Info, 3.0);
        host->Show(String("World"), GuiSeverity::Success, 10.0);
        surface.SetRoot(host);
        surface.Render();

        CHECK(host->Count() == 2);
        CHECK(host->At(0)->GetFinalRect().Width == 105);
        CHECK(host->At(0)->GetFinalRect().X == 183);
        CHECK(host->At(0)->GetFinalRect().Y == 12);
        CHECK(host->At(1)->GetFinalRect().Y == 64);
        CHECK(surface.Frame().Row(20)[200] == 0xFF252526u);

        host->Placement = ToastHost::PlacementMode::BottomRight;
        host->InvalidateMeasure();
        surface.Render();
        CHECK(host->At(0)->GetFinalRect().Y == 92);
        CHECK(host->At(1)->GetFinalRect().Y == 144);
    }

    CHECK_SECTION("本体449 / 自动移除与上限");
    {
        UiSurface surface(300, 200);
        auto* host = new ToastHost();
        host->Show(String("A"), GuiSeverity::Info, 1.0);
        host->Show(String("B"), GuiSeverity::Info, 10.0);
        surface.SetRoot(host);
        surface.Render();

        host->Advance(0.5);
        CHECK(host->Count() == 2);
        host->Advance(1.0);                 // A 到期
        CHECK(host->Count() == 1);
        CHECK(host->At(0)->Message == String("B"));
        surface.Render();
        CHECK(host->At(0)->GetFinalRect().Y == 12);

        host->MaxToasts = 2;
        host->Show(String("C"), GuiSeverity::Warning, 5.0);
        host->Show(String("D"), GuiSeverity::Error, 5.0);
        CHECK(host->Count() == 2);
        CHECK(host->At(0)->Message == String("C"));
        CHECK(host->At(1)->Message == String("D"));
    }

    CHECK_SECTION("本体449 / 模态框键盘");
    {
        UiSurface surface(400, 300);
        auto* dialog = new ModalDialog();
        dialog->Title = String("Confirm");
        dialog->Message = String("Proceed?");
        Int32 results = 0;
        bool lastResult = false;
        dialog->AddResultHandler([&results, &lastResult](ModalDialog&, bool confirmed)
        {
            ++results;
            lastResult = confirmed;
        });
        surface.SetRoot(dialog);
        dialog->Open();
        surface.Render();
        CHECK(dialog->IsFocusable());
        surface.SetFocusedElement(dialog);

        CHECK(surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(!dialog->IsOpen);
        CHECK(results == 1);
        CHECK(lastResult);

        dialog->Open();
        CHECK(surface.HandleKey(UiKey::Escape, '\0'));
        CHECK(!dialog->IsOpen);
        CHECK(results == 2);
        CHECK(!lastResult);
    }
}
