// ============================================================================
//  第 555 批：SplitView（侧边栏）控件
//  oracle：Inline 压缩内容、Overlay 覆盖内容、紧凑宽度、右侧停靠、
//  命中测试顺序、XAML 子元素顺序与主题表面色。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound555()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto makeSplit = [](std::function<void(SplitView&)> configure)
    {
        auto* split = new SplitView();
        auto* pane = new Border();
        pane->Background = Drawing::Color::FromArgb(0xFFFF0000u);
        auto* content = new Border();
        content->Background = Drawing::Color::FromArgb(0xFF00FF00u);
        split->SetPane(pane);
        split->SetContent(content);
        configure(*split);
        return split;
    };

    CHECK_SECTION("本体555 / Inline 展开与折叠");
    {
        auto* split = makeSplit([](SplitView&) {});
        split->OpenPaneLength = 60;
        split->Measure(UiSize(200, 80));
        split->Arrange(UiRect(0, 0, 200, 80));
        CHECK(split->Pane() != nullptr && split->Content() != nullptr);
        CHECK(split->Pane()->GetFinalRect().Width == 60);
        CHECK(split->Content()->GetFinalRect().X == 60);
        CHECK(split->Content()->GetFinalRect().Width == 140);

        split->IsPaneOpen = false;
        split->Measure(UiSize(200, 80));
        split->Arrange(UiRect(0, 0, 200, 80));
        CHECK(split->Pane()->GetFinalRect().Width == 0);
        CHECK(split->Content()->GetFinalRect().X == 0);
        CHECK(split->Content()->GetFinalRect().Width == 200);
    }

    CHECK_SECTION("本体555 / Overlay 与紧凑模式");
    {
        auto* overlay = makeSplit([](SplitView& view)
        {
            view.Mode = SplitView::DisplayMode::Overlay;
        });
        overlay->OpenPaneLength = 50;
        overlay->Measure(UiSize(200, 80));
        overlay->Arrange(UiRect(0, 0, 200, 80));
        CHECK(overlay->Content()->GetFinalRect().X == 0);
        CHECK(overlay->Content()->GetFinalRect().Width == 200);
        CHECK(overlay->Pane()->GetFinalRect().Width == 50);

        UiSurface surface(200, 80);
        surface.SetRoot(overlay);
        surface.Render();
        CHECK(surface.Frame().Row(40)[10] == 0xFFFF0000u);   // 侧边浮在上层
        CHECK(surface.Frame().Row(40)[100] == 0xFF00FF00u);

        auto* compact = makeSplit([](SplitView& view)
        {
            view.Mode = SplitView::DisplayMode::CompactInline;
        });
        compact->CompactPaneLength = 32;
        compact->Measure(UiSize(200, 80));
        compact->Arrange(UiRect(0, 0, 200, 80));
        CHECK(compact->EffectivePaneLength() == 32);
        CHECK(compact->Content()->GetFinalRect().X == 32);
    }

    CHECK_SECTION("本体555 / 右侧停靠与命中");
    {
        auto* split = makeSplit([](SplitView& view)
        {
            view.PlacementSide = SplitView::PanePlacement::Right;
        });
        split->OpenPaneLength = 40;
        split->Measure(UiSize(200, 80));
        split->Arrange(UiRect(0, 0, 200, 80));
        CHECK(split->Pane()->GetFinalRect().X == 160);
        CHECK(split->Content()->GetFinalRect().X == 0);
        CHECK(split->HitTest(UiPoint(180, 40)) == split->Pane());
        CHECK(split->HitTest(UiPoint(20, 40)) == split->Content());
    }

    CHECK_SECTION("本体555 / XAML 与主题");
    {
        XamlContext context;
        UiSurface surface(240, 120);
        CHECK(XamlLoader::Apply(String(
            "<SplitView IsPaneOpen=\"True\" OpenPaneLength=\"70\""
            "           CompactPaneLength=\"24\" PanePlacement=\"Right\""
            "           SplitViewDisplayMode=\"Overlay\">"
            "  <Border Width=\"70\" Height=\"120\"/>"
            "  <Border/>"
            "</SplitView>"), surface, context));
        CHECK(!context.HasErrors());
        auto* split = dynamic_cast<SplitView*>(surface.GetRoot());
        CHECK(split != nullptr);
        if (split == nullptr) { return; }
        CHECK(split->IsPaneOpen && split->OpenPaneLength == 70);
        CHECK(split->CompactPaneLength == 24);
        CHECK(split->PlacementSide == SplitView::PanePlacement::Right);
        CHECK(split->Mode == SplitView::DisplayMode::Overlay);
        CHECK(split->Pane() != nullptr && split->Content() != nullptr);
        split->Measure(UiSize(240, 120));
        split->Arrange(UiRect(0, 0, 240, 120));
        CHECK(split->Pane()->GetFinalRect().X == 170);

        const GuiTheme theme = GuiTheme::FluentDark();
        // split 已由 surface 接管，不能再挂到另一个 root（双重所有权）
        theme.Apply(*split);
        CHECK(split->Background == theme.Palette.SurfaceAlt);
        CHECK(split->PaneBackground == theme.Palette.SurfaceAlt);
        CHECK(split->BorderBrush == theme.Palette.Border);
    }
}
