// ============================================================================
//  第 392 批：信息条、面包屑、工具栏与分隔线
//  oracle：像素检查级别色条/图标/关闭按钮、面包屑选中下划线与悬停、
//  工具栏子元素位置与分隔线像素；点击驱动关闭/导航事件。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound392()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体392 / 信息条");
    {
        UiSurface surface(320, 64);
        auto* bar = new InfoBar();
        bar->Severity = GuiSeverity::Warning;
        bar->Text = String("Storage");
        bar->Detail = String("free 4 percent");
        bar->BackgroundColor = Drawing::Color::FromArgb(0xFF252526u);
        bar->WarningColor = Drawing::Color::FromArgb(0xFFF59E0Bu);
        bar->Foreground = Drawing::Color::White;
        bar->CloseColor = Drawing::Color::White;
        Int32 closed = 0;
        (void)bar->AddCloseHandler([&closed](InfoBar&) { ++closed; });
        surface.SetRoot(bar);
        surface.Render();

        CHECK(std::string(bar->GetTypeName()) == "InfoBar");
        CHECK(surface.Frame().Row(32)[2] == 0xFFF59E0Bu);
        CHECK(surface.Frame().Row(25)[20] == 0xFFF59E0Bu);
        CHECK(surface.Frame().Row(0)[100] == 0xFF252526u);
        CHECK(bar->GetDesiredSize().Height >= 40);

        SizeType textPixels = 0;
        for (SizeType y = 20; y < 34; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 40; x < 160; ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++textPixels; }
            }
        }
        CHECK(textPixels > 5);

        SizeType closePixels = 0;
        for (SizeType y = 26; y < 38; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 292; x < 312; ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++closePixels; }
            }
        }
        CHECK(closePixels > 0);

        CHECK(surface.HandleMousePressed(302, 32, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(302, 32, UiMouseButton::Left));
        CHECK(!bar->IsOpen);
        CHECK(closed == 1);
        bar->Measure(UiSize(320, 64));
        bar->Arrange(UiRect(0, 0, 320, 64));
        surface.Render();
        CHECK(surface.Frame().Row(10)[10] == 0xFF202020u);
        CHECK(surface.HandleMousePressed(302, 32, UiMouseButton::Left) == false);

        UiSurface success(200, 40);
        auto* okBar = new InfoBar();
        okBar->Severity = GuiSeverity::Success;
        okBar->Text = String("Saved");
        okBar->SuccessColor = Drawing::Color::FromArgb(0xFF22C55Eu);
        success.SetRoot(okBar);
        success.Render();
        CHECK(success.Frame().Row(20)[2] == 0xFF22C55Eu);

        UiSurface error(200, 40);
        auto* badBar = new InfoBar();
        badBar->Severity = GuiSeverity::Error;
        badBar->Text = String("Failed");
        badBar->ErrorColor = Drawing::Color::FromArgb(0xFFEF4444u);
        error.SetRoot(badBar);
        error.Render();
        CHECK(error.Frame().Row(20)[2] == 0xFFEF4444u);
    }

    CHECK_SECTION("本体392 / 面包屑");
    {
        UiSurface surface(400, 24);
        auto* breadcrumb = new BreadcrumbBar();
        breadcrumb->Foreground = Drawing::Color::FromArgb(0xFFB0B0B0u);
        breadcrumb->SelectedForeground = Drawing::Color::FromArgb(0xFF4F8CFFu);
        breadcrumb->HoverForeground = Drawing::Color::White;
        breadcrumb->SeparatorColor = Drawing::Color::FromArgb(0xFF707070u);
        breadcrumb->AddItem(String("Home"));
        breadcrumb->AddItem(String("Projects"));
        breadcrumb->AddItem(String("Alpha"));
        Int32 selected = -1;
        (void)breadcrumb->AddSelectHandler(
            [&selected](BreadcrumbBar&, Int32 index) { selected = index; });
        breadcrumb->SetSelected(2);
        CHECK(selected == 2);
        surface.SetRoot(breadcrumb);
        surface.Render();

        CHECK(std::string(breadcrumb->GetTypeName()) == "BreadcrumbBar");
        CHECK(breadcrumb->GetDesiredSize().Height
              == GuiFont::MeasureHeight(1) + 8);
        const Int32 homeWidth =
            GuiFont::MeasureWidth(ASL::StringView("Home"), 1);
        const Int32 separatorWidth =
            GuiFont::MeasureWidth(ASL::StringView(">"), 1);

        CHECK(surface.HandleMousePressed(5, 12, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(5, 12, UiMouseButton::Left));
        CHECK(breadcrumb->SelectedIndex == 0);
        CHECK(selected == 0);
        surface.Render();
        CHECK(surface.Frame().Row(16)[7] == 0xFF4F8CFFu);
        SizeType separatorPixels = 0;
        for (SizeType y = 6; y < 16; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = static_cast<SizeType>(homeWidth + 12);
                 x < static_cast<SizeType>(homeWidth + 12 + separatorWidth + 8);
                 ++x)
            {
                if (row[x] == 0xFF707070u) { ++separatorPixels; }
            }
        }
        CHECK(separatorPixels > 0);

        const Int32 secondCell = homeWidth + 12 + separatorWidth + 12;
        CHECK(surface.HandleMouseMove(secondCell + 4, 12));
        surface.Render();
        SizeType hoverPixels = 0;
        for (SizeType y = 6; y < 16; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = static_cast<SizeType>(secondCell);
                 x < static_cast<SizeType>(secondCell + 70); ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++hoverPixels; }
            }
        }
        CHECK(hoverPixels > 0);

        breadcrumb->SetSelected(99);
        CHECK(breadcrumb->SelectedIndex == 2);
        breadcrumb->Clear();
        CHECK(breadcrumb->SelectedIndex == -1);
        CHECK(breadcrumb->MeasureOverride(UiSize(400, 24)).Width == 0);
    }

    CHECK_SECTION("本体392 / 工具栏");
    {
        UiSurface surface(300, 60);
        auto* toolbar = new ToolBar();
        toolbar->Background = Drawing::Color::FromArgb(0xFF2D2D30u);
        toolbar->Spacing = 6;
        const Int32 widths[3] = {40, 50, 60};
        const Int32 heights[3] = {20, 24, 20};
        const UInt32 colors[3] = {0xFFAA0000u, 0xFF00AA00u, 0xFF0000AAu};
        for (Int32 index = 0; index < 3; ++index)
        {
            auto* child = new Border();
            child->DesiredWidth = widths[index];
            child->DesiredHeight = heights[index];
            child->Background = Drawing::Color::FromArgb(colors[index]);
            toolbar->AddChild(child);
        }
        surface.SetRoot(toolbar);
        surface.Render();

        CHECK(std::string(toolbar->GetTypeName()) == "ToolBar");
        CHECK(toolbar->GetChildAt(0)->GetFinalRect().X == 6);
        CHECK(toolbar->GetChildAt(0)->GetFinalRect().Y == 20);
        CHECK(toolbar->GetChildAt(0)->GetFinalRect().Width == 40);
        CHECK(toolbar->GetChildAt(0)->GetFinalRect().Height == 20);
        CHECK(toolbar->GetChildAt(1)->GetFinalRect().X == 52);
        CHECK(toolbar->GetChildAt(1)->GetFinalRect().Y == 18);
        CHECK(toolbar->GetChildAt(1)->GetFinalRect().Height == 24);
        CHECK(toolbar->GetChildAt(2)->GetFinalRect().X == 108);
        CHECK(surface.Frame().Row(25)[10] == 0xFFAA0000u);
        CHECK(surface.Frame().Row(30)[60] == 0xFF00AA00u);
        CHECK(surface.Frame().Row(25)[120] == 0xFF0000AAu);
        CHECK(surface.Frame().Row(50)[250] == 0xFF2D2D30u);
    }

    CHECK_SECTION("本体392 / 分隔线");
    {
        UiSurface surface(200, 20);
        auto* divider = new Divider();
        divider->Orientation = UiOrientation::Horizontal;
        divider->Label = String("OR");
        divider->LineColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        divider->LabelColor = Drawing::Color::White;
        surface.SetRoot(divider);
        surface.Render();

        CHECK(std::string(divider->GetTypeName()) == "Divider");
        CHECK(surface.Frame().Row(10)[10] == 0xFF3F3F46u);
        CHECK(surface.Frame().Row(10)[190] == 0xFF3F3F46u);
        SizeType labelPixels = 0;
        for (SizeType y = 6; y < 14; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 90; x < 112; ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++labelPixels; }
            }
        }
        CHECK(labelPixels > 0);

        UiSurface plain(40, 6);
        auto* line = new Divider();
        line->LineColor = Drawing::Color::FromArgb(0xFF808080u);
        plain.SetRoot(line);
        plain.Render();
        CHECK(plain.Frame().Row(3)[20] == 0xFF808080u);
        CHECK(line->MeasureOverride(UiSize(40, 6)).Width == 40);

        UiSurface vertical(6, 40);
        auto* rail = new Divider();
        rail->Orientation = UiOrientation::Vertical;
        rail->Thickness = 2;
        rail->LineColor = Drawing::Color::FromArgb(0xFF606060u);
        vertical.SetRoot(rail);
        vertical.Render();
        CHECK(vertical.Frame().Row(20)[0] == 0xFF606060u);
        CHECK(vertical.Frame().Row(20)[1] == 0xFF606060u);
        CHECK(vertical.Frame().Row(20)[3] == 0xFF202020u);
        CHECK(rail->MeasureOverride(UiSize(6, 40)).Width == 2);
        CHECK(rail->MeasureOverride(UiSize(6, 40)).Height == 32);
    }
}
