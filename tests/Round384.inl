// ============================================================================
//  第 384 批：进阶布局、进阶图表与关键帧故事板
//  oracle：布局检查最终矩形与像素；图表检查网格/单元格/仪表环像素；
//  轨道与故事板检查插值端点、缓动与回绕。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound384()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体384 / 叠放布局");
    {
        UiSurface surface(200, 100);
        auto* overlay = new OverlayPanel();
        auto* center = new Border();
        center->DesiredWidth = 80;
        center->DesiredHeight = 40;
        center->HorizontalAlignment = UiHorizontalAlignment::Center;
        center->VerticalAlignment = UiVerticalAlignment::Center;
        center->Background = Drawing::Color::FromArgb(0xFFCC0000u);
        auto* corner = new Border();
        corner->DesiredWidth = 40;
        corner->DesiredHeight = 20;
        corner->HorizontalAlignment = UiHorizontalAlignment::Left;
        corner->VerticalAlignment = UiVerticalAlignment::Top;
        corner->Background = Drawing::Color::FromArgb(0xFF0000CCu);
        auto* hidden = new Border();
        hidden->Visibility = UiVisibility::Collapsed;
        hidden->Background = Drawing::Color::White;
        overlay->AddChild(center);
        overlay->AddChild(corner);
        overlay->AddChild(hidden);
        surface.SetRoot(overlay);
        surface.Render();

        CHECK(std::string(overlay->GetTypeName()) == "OverlayPanel");
        const UiRect& centered = center->GetFinalRect();
        CHECK(centered.X == 60 && centered.Y == 30);
        CHECK(centered.Width == 80 && centered.Height == 40);
        const UiRect& topLeft = corner->GetFinalRect();
        CHECK(topLeft.X == 0 && topLeft.Y == 0);
        CHECK(topLeft.Width == 40 && topLeft.Height == 20);
        CHECK(hidden->GetFinalRect().Width == 0);
        CHECK(surface.Frame().Row(50)[100] == 0xFFCC0000u);
        CHECK(surface.Frame().Row(5)[5] == 0xFF0000CCu);
        CHECK(surface.Frame().Row(80)[20] == 0xFF202020u);
    }

    CHECK_SECTION("本体384 / 比例约束布局");
    {
        UiSurface surface(400, 100);
        auto* panel = new AspectRatioPanel();
        panel->AspectRatio = 2.0;
        auto* content = new Border();
        content->Background = Drawing::Color::FromArgb(0xFF00AA00u);
        panel->AddChild(content);
        surface.SetRoot(panel);
        surface.Render();

        CHECK(std::string(panel->GetTypeName()) == "AspectRatioPanel");
        const UiRect& box = content->GetFinalRect();
        CHECK(box.X == 100 && box.Y == 0);
        CHECK(box.Width == 200 && box.Height == 100);
        CHECK(surface.Frame().Row(50)[200] == 0xFF00AA00u);
        CHECK(surface.Frame().Row(50)[50] == 0xFF202020u);

        UiSurface square(100, 100);
        auto* squarePanel = new AspectRatioPanel();
        squarePanel->AspectRatio = 1.0;
        squarePanel->AddChild(new Border());
        square.SetRoot(squarePanel);
        square.Render();
        const UiRect& squareBox = squarePanel->GetChildAt(0)->GetFinalRect();
        CHECK(squareBox.Width == 100 && squareBox.Height == 100);
        CHECK(squareBox.X == 0 && squareBox.Y == 0);
    }

    CHECK_SECTION("本体384 / 百分比定位布局");
    {
        UiSurface surface(200, 100);
        auto* panel = new PercentPanel();
        auto* left = new Border();
        left->Background = Drawing::Color::FromArgb(0xFFAA0000u);
        auto* right = new Border();
        right->Background = Drawing::Color::FromArgb(0xFF0000AAu);
        auto* small = new Border();
        small->Background = Drawing::Color::FromArgb(0xFF00AA00u);
        panel->AddChild(left);
        panel->AddChild(right);
        panel->AddChild(small);

        PercentSlot leftSlot;
        leftSlot.Width = 0.5;
        leftSlot.Height = 0.5;
        panel->SetSlot(0, leftSlot);
        PercentSlot rightSlot;
        rightSlot.X = 0.5;
        rightSlot.Y = 0.5;
        rightSlot.Width = 0.5;
        rightSlot.Height = 0.5;
        panel->SetSlot(1, rightSlot);
        PercentSlot clampedSlot;
        clampedSlot.X = 0.8;
        clampedSlot.Y = 0.8;
        clampedSlot.Width = 0.5;
        clampedSlot.Height = 0.5;
        panel->SetSlot(2, clampedSlot);
        CHECK(panel->SlotCount() == 3);
        CHECK(panel->GetSlot(2).Width > 0.19 && panel->GetSlot(2).Width < 0.21);
        CHECK(panel->GetSlot(2).Height > 0.19 && panel->GetSlot(2).Height < 0.21);
        CHECK(panel->GetSlot(5).Width == 1.0);

        surface.SetRoot(panel);
        surface.Render();
        CHECK(std::string(panel->GetTypeName()) == "PercentPanel");
        const UiRect& leftRect = left->GetFinalRect();
        CHECK(leftRect.X == 0 && leftRect.Y == 0);
        CHECK(leftRect.Width == 100 && leftRect.Height == 50);
        const UiRect& rightRect = right->GetFinalRect();
        CHECK(rightRect.X == 100 && rightRect.Y == 50);
        CHECK(rightRect.Width == 100 && rightRect.Height == 50);
        const UiRect& smallRect = small->GetFinalRect();
        CHECK(smallRect.X == 160 && smallRect.Y == 80);
        CHECK(smallRect.Width == 40 && smallRect.Height == 20);
        CHECK(surface.Frame().Row(25)[25] == 0xFFAA0000u);
        CHECK(surface.Frame().Row(75)[125] == 0xFF0000AAu);
        CHECK(surface.Frame().Row(90)[170] == 0xFF00AA00u);
    }

    CHECK_SECTION("本体384 / 折线图");
    {
        UiSurface surface(120, 80);
        auto* chart = new LineChart();
        chart->Values = {0.0, 1.0, 0.5};
        chart->AutoRange = false;
        chart->Minimum = 0.0;
        chart->Maximum = 1.0;
        chart->GridDivisions = 4;
        chart->GridColor = Drawing::Color::FromArgb(0xFF102030u);
        chart->Stroke = Drawing::Color::FromArgb(0xFF0000FFu);
        chart->MarkerColor = Drawing::Color::White;
        chart->MarkerSize = 3;
        chart->Fill = Drawing::Color::Transparent;
        surface.SetRoot(chart);
        surface.Render();

        CHECK(std::string(chart->GetTypeName()) == "LineChart");
        CHECK(surface.Frame().Row(8)[100] == 0xFF102030u);
        CHECK(surface.Frame().Row(24)[20] == 0xFF102030u);
        CHECK(surface.Frame().Row(71)[8] == 0xFFFFFFFFu);
        CHECK(surface.Frame().Row(8)[59] == 0xFFFFFFFFu);
        CHECK(surface.Frame().Row(40)[111] == 0xFFFFFFFFu);

        // 空数据只画背景，不崩溃
        UiSurface empty(60, 40);
        auto* blank = new LineChart();
        blank->ShowGrid = false;
        blank->Minimum = 0.0;
        blank->Maximum = 1.0;
        empty.SetRoot(blank);
        empty.Render();
        CHECK(empty.Frame().Row(20)[30] == 0xFF202020u);
    }

    CHECK_SECTION("本体384 / 热力图");
    {
        UiSurface surface(100, 60);
        auto* heatmap = new Heatmap();
        heatmap->Values = {0.0, 1.0, 0.5, 0.0};
        heatmap->Columns = 2;
        heatmap->Rows = 2;
        heatmap->Gap = 0;
        heatmap->CornerRadius = 0;
        heatmap->AutoRange = false;
        heatmap->Minimum = 0.0;
        heatmap->Maximum = 1.0;
        heatmap->LowColor = Drawing::Color::Black;
        heatmap->HighColor = Drawing::Color::White;
        surface.SetRoot(heatmap);
        surface.Render();

        CHECK(std::string(heatmap->GetTypeName()) == "Heatmap");
        CHECK(surface.Frame().Row(17)[27] == 0xFF000000u);
        CHECK(surface.Frame().Row(17)[73] == 0xFFFFFFFFu);
        CHECK(surface.Frame().Row(43)[27] == 0xFF7F7F7Fu);
        CHECK(surface.Frame().Row(43)[73] == 0xFF000000u);
        CHECK(surface.Frame().Row(0)[0] == 0xFF202020u);
    }

    CHECK_SECTION("本体384 / 半圆仪表");
    {
        UiSurface surface(160, 96);
        auto* gauge = new GaugeChart();
        gauge->Value = 0.5f;
        gauge->Thickness = 8;
        gauge->ShowTicks = false;
        gauge->TrackColor = Drawing::Color::FromArgb(0xFF333333u);
        gauge->IndicatorColor = Drawing::Color::FromArgb(0xFF00FF00u);
        surface.SetRoot(gauge);
        surface.Render();

        CHECK(std::string(gauge->GetTypeName()) == "GaugeChart");
        CHECK(surface.Frame().Row(92)[152] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(92)[8] == 0xFF333333u);

        gauge->Value = 1.0f;
        surface.Render();
        CHECK(surface.Frame().Row(92)[8] == 0xFF00FF00u);

        gauge->Value = 0.0f;
        surface.Render();
        CHECK(surface.Frame().Row(92)[152] == 0xFF333333u);

        gauge->ShowTicks = true;
        gauge->TickColor = Drawing::Color::FromArgb(0xFFFF0000u);
        gauge->Value = 0.75f;
        surface.Render();
        CHECK(surface.Frame().Row(94)[157] == 0xFFFF0000u);
    }

    CHECK_SECTION("本体384 / 浮点关键帧轨道");
    {
        FloatTrack track;
        CHECK(track.Duration() == 0.0);
        CHECK(track.Sample(0.5) == 0.0f);
        track.Add(2.0, 20.0f);
        track.Add(0.0, 0.0f);
        track.Add(1.0, 10.0f);
        CHECK(track.Keyframes.size() == 3);
        CHECK(track.Keyframes[0].Time == 0.0);
        CHECK(track.Keyframes[1].Time == 1.0);
        CHECK(track.Keyframes[2].Time == 2.0);
        CHECK(track.Duration() == 2.0);
        CHECK(track.Sample(0.5) == 5.0f);
        CHECK(track.Sample(1.5) == 15.0f);
        CHECK(track.Sample(-1.0) == 0.0f);
        CHECK(track.Sample(9.0) == 20.0f);

        FloatTrack looped;
        looped.Loop = true;
        looped.Add(0.0, 0.0f);
        looped.Add(1.0, 10.0f);
        CHECK(looped.Sample(2.5) == 5.0f);

        FloatTrack eased;
        eased.Add(0.0, 0.0f);
        eased.Add(1.0, 10.0f, EaseInCubic);
        CHECK(eased.Sample(0.5) == 1.25f);
        CHECK(eased.Sample(1.0) == 10.0f);
    }

    CHECK_SECTION("本体384 / 颜色关键帧轨道");
    {
        ColorTrack track;
        CHECK(track.Sample(0.0).IsTransparent());
        track.Add(1.0, Drawing::Color::White);
        track.Add(0.0, Drawing::Color::Black);
        CHECK(track.Keyframes.size() == 2);
        CHECK(track.Keyframes[0].Value == Drawing::Color::Black);
        const Drawing::Color middle = track.Sample(0.5);
        CHECK(middle.R == 128 && middle.G == 128 && middle.B == 128);
        CHECK(track.Sample(0.0) == Drawing::Color::Black);

        ColorTrack looped;
        looped.Loop = true;
        looped.Add(0.0, Drawing::Color::Black);
        looped.Add(1.0, Drawing::Color::White);
        const Drawing::Color quarter = looped.Sample(1.25);
        CHECK(quarter.R == 64);
        CHECK(looped.Duration() == 1.0);

        ColorTrack accent;
        accent.Add(0.5, Drawing::Color::FromArgb(0xFF102030u));
        accent.Add(0.0, Drawing::Color::FromArgb(0xFF102030u));
        accent.Add(0.5, Drawing::Color::FromArgb(0xFFD0E0F0u));
        CHECK(accent.Keyframes.size() == 3);
        CHECK(accent.Keyframes[1].Value == Drawing::Color::FromArgb(0xFF102030u));
        CHECK(accent.Keyframes[2].Value == Drawing::Color::FromArgb(0xFFD0E0F0u));
    }

    CHECK_SECTION("本体384 / 顺序故事板");
    {
        Storyboard board;
        StoryboardStep first;
        first.Duration = 1.0;
        first.Numbers.From = 0.0f;
        first.Numbers.To = 10.0f;
        first.Colors.From = Drawing::Color::Black;
        first.Colors.To = Drawing::Color::White;
        first.AnimateColor = true;
        StoryboardStep second;
        second.Duration = 1.0;
        second.Numbers.From = 10.0f;
        second.Numbers.To = 20.0f;
        second.Colors.From = Drawing::Color::White;
        second.Colors.To = Drawing::Color::FromArgb(0xFFFF0000u);
        second.AnimateColor = true;
        board.Steps.push_back(first);
        board.Steps.push_back(second);

        CHECK(board.CurrentStepIndex() == 0);
        CHECK(board.Progress() == 0.0f);
        board.Advance(0.5);
        CHECK(board.CurrentStepIndex() == 0);
        CHECK(board.Progress() == 0.5f);
        CHECK(board.SampleNumber() == 5.0f);
        const Drawing::Color halfway = board.SampleColor();
        CHECK(halfway.R == 128 && halfway.G == 128 && halfway.B == 128);
        CHECK(!board.Finished());

        board.Advance(1.0);
        CHECK(board.CurrentStepIndex() == 1);
        CHECK(board.Progress() == 0.5f);
        CHECK(board.SampleNumber() == 15.0f);
        const Drawing::Color shifted = board.SampleColor();
        CHECK(shifted.R == 255 && shifted.G == 128 && shifted.B == 128);

        board.Advance(10.0);
        CHECK(board.Finished());
        CHECK(board.CurrentStepIndex() == 1);
        CHECK(board.Progress() == 1.0f);
        CHECK(board.SampleNumber() == 20.0f);

        board.Reset();
        CHECK(!board.Finished());
        CHECK(board.CurrentStepIndex() == 0);
        CHECK(board.Progress() == 0.0f);

        Storyboard looped;
        looped.Loop = true;
        StoryboardStep single;
        single.Duration = 1.0;
        single.Numbers.To = 1.0f;
        looped.Steps.push_back(single);
        looped.Advance(2.5);
        CHECK(!looped.Finished());
        CHECK(looped.Progress() == 0.5f);
        CHECK(looped.SampleNumber() == 0.5f);

        Storyboard instant;
        StoryboardStep zero;
        zero.Duration = 0.0;
        StoryboardStep normal;
        normal.Duration = 1.0;
        normal.Numbers.To = 4.0f;
        instant.Steps.push_back(zero);
        instant.Steps.push_back(normal);
        instant.Advance(0.5);
        CHECK(instant.CurrentStepIndex() == 1);
        CHECK(instant.Progress() == 0.5f);
        CHECK(instant.SampleNumber() == 2.0f);

        Storyboard emptyBoard;
        emptyBoard.Advance(1.0);
        CHECK(emptyBoard.Progress() == 1.0f);
        CHECK(emptyBoard.SampleColor().IsTransparent());
    }

    CHECK_SECTION("本体384 / 往返补间");
    {
        YoyoTransition yoyo;
        yoyo.Tween.From = 0.0f;
        yoyo.Tween.To = 10.0f;
        yoyo.Duration = 0.5;
        CHECK(yoyo.Progress() == 0.0f);
        yoyo.Advance(0.25);
        CHECK(yoyo.Sample() == 5.0f);
        yoyo.Advance(0.5);
        CHECK(yoyo.Sample() == 5.0f);
        yoyo.Advance(0.25);
        CHECK(yoyo.Sample() == 0.0f);
        yoyo.Advance(1.0);
        CHECK(yoyo.Sample() == 0.0f);

        YoyoTransition reversed;
        reversed.Tween.From = 0.0f;
        reversed.Tween.To = 10.0f;
        reversed.Duration = 0.5;
        reversed.StartReversed = true;
        CHECK(reversed.Progress() == 1.0f);
        CHECK(reversed.Sample() == 10.0f);
        reversed.Advance(0.25);
        CHECK(reversed.Sample() == 5.0f);
    }

    CHECK_SECTION("本体384 / 主题钩子");
    {
        const Drawing::Color accent = Drawing::Color::FromArgb(0xFF7C3AEDu);
        LineChart chart;
        chart.ApplyThemeAccent(accent);
        CHECK(chart.Stroke == accent);
        CHECK(chart.Fill.A == 0x33 && chart.Fill.R == accent.R);

        Heatmap heatmap;
        heatmap.ApplyThemeAccent(accent);
        CHECK(heatmap.HighColor == accent);

        GaugeChart gauge;
        gauge.ApplyThemeAccent(accent);
        CHECK(gauge.IndicatorColor == accent);
        gauge.ApplyThemeForeground(Drawing::Color::White);
        CHECK(gauge.CaptionColor == Drawing::Color::White);
    }
}
