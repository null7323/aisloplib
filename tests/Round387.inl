// ============================================================================
//  第 387 批：富文本、省略标签与跑马灯
//  oracle：像素检查多片段颜色/缩放/高亮/下划线、换行与换行符；
//  省略标签检查组合字符串；跑马灯检查偏移推进、暂停与画面变化。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound387()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体387 / 富文本片段");
    {
        UiSurface surface(300, 60);
        auto* rich = new RichTextBlock();
        rich->Wrap = false;
        rich->AddRun(String("AB"), Drawing::Color::FromArgb(0xFFFF0000u), 1,
                     true, Drawing::Color::FromArgb(0xFF00FF00u));
        rich->AddRun(String("CD"), Drawing::Color::FromArgb(0xFF0000FFu), 2);
        surface.SetRoot(rich);
        surface.Render();

        CHECK(std::string(rich->GetTypeName()) == "RichTextBlock");
        const Int32 firstGlyph = GuiFont::MeasureWidth(ASL::StringView("A"), 1);
        const Int32 secondGlyph = GuiFont::MeasureWidth(ASL::StringView("C"), 2);
        const Int32 largeHeight = GuiFont::MeasureHeight(2);
        CHECK(rich->GetDesiredSize().Width == firstGlyph * 2 + secondGlyph * 2);
        CHECK(rich->GetDesiredSize().Height == largeHeight);

        SizeType redPixels = 0;
        SizeType bluePixels = 0;
        SizeType highlightPixels = 0;
        for (SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (row[x] == 0xFFFF0000u) { ++redPixels; }
                if (row[x] == 0xFF0000FFu) { ++bluePixels; }
                if (row[x] == 0xFF00FF00u) { ++highlightPixels; }
            }
        }
        CHECK(redPixels > 5);
        CHECK(bluePixels > 5);
        CHECK(highlightPixels > 10);

        SizeType topRed = 0;
        SizeType topBlue = 0;
        const UInt32* topRow = surface.Frame().Row(0);
        for (SizeType x = 0; x < surface.Frame().Width(); ++x)
        {
            if (topRow[x] == 0xFFFF0000u) { ++topRed; }
            if (topRow[x] == 0xFF0000FFu) { ++topBlue; }
        }
        CHECK(topRed == 0);
        CHECK(topBlue > 0);

        SizeType underlinePixels = 0;
        const UInt32* underlineRow =
            surface.Frame().Row(static_cast<SizeType>(largeHeight + 1));
        for (SizeType x = 0; x < static_cast<SizeType>(firstGlyph * 2); ++x)
        {
            if (underlineRow[x] == 0xFFFF0000u) { ++underlinePixels; }
        }
        CHECK(underlinePixels > 0);
    }

    CHECK_SECTION("本体387 / 富文本换行");
    {
        UiSurface surface(80, 80);
        auto* rich = new RichTextBlock();
        rich->AddRun(String("ABCDEFGHIJKLMNOPQRSTUVWXYZ"),
                     Drawing::Color::White, 1);
        surface.SetRoot(rich);
        surface.Render();

        const Int32 lineHeight = GuiFont::MeasureHeight(1);
        CHECK(rich->GetDesiredSize().Height >= lineHeight * 2);
        CHECK(rich->GetDesiredSize().Width <= 80);

        SizeType secondLinePixels = 0;
        for (SizeType y = static_cast<SizeType>(lineHeight
                                                + rich->LineSpacing);
             y < static_cast<SizeType>(lineHeight * 2 + rich->LineSpacing);
             ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 0; x < 80; ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++secondLinePixels; }
            }
        }
        CHECK(secondLinePixels > 0);
    }

    CHECK_SECTION("本体387 / 富文本换行符");
    {
        UiSurface surface(80, 80);
        auto* rich = new RichTextBlock();
        rich->Wrap = false;
        rich->AddRun(String("A\nB"), Drawing::Color::White, 1);
        surface.SetRoot(rich);
        surface.Render();

        const Int32 lineHeight = GuiFont::MeasureHeight(1);
        CHECK(rich->GetDesiredSize().Height == lineHeight * 2 + rich->LineSpacing);
        SizeType firstLine = 0;
        SizeType secondLine = 0;
        for (SizeType y = 0; y < static_cast<SizeType>(lineHeight); ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 0; x < 80; ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++firstLine; }
            }
        }
        for (SizeType y = static_cast<SizeType>(lineHeight + rich->LineSpacing);
             y < static_cast<SizeType>(lineHeight * 2 + rich->LineSpacing); ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 0; x < 80; ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++secondLine; }
            }
        }
        CHECK(firstLine > 0);
        CHECK(secondLine > 0);
    }

    CHECK_SECTION("本体387 / 省略标签");
    {
        auto* label = new EllipsisLabel();
        label->Text = String("AAAAAA");
        label->Ellipsis = String("...");
        const Int32 glyphWidth = GuiFont::MeasureWidth(ASL::StringView("A"), 1);
        const Int32 ellipsisWidth =
            GuiFont::MeasureWidth(ASL::StringView("..."), 1);
        const ASL::String condensedText = label->Compose(glyphWidth * 3
                                                         + ellipsisWidth);
        const ASL::StringView condensed = condensedText.View();
        CHECK(std::string(condensed.Data(), condensed.Length()) == "AAA...");
        const ASL::String fullText = label->Compose(1000);
        const ASL::StringView full = fullText.View();
        CHECK(std::string(full.Data(), full.Length()) == "AAAAAA");
        CHECK(label->Compose(0).IsEmpty());
        CHECK(label->Compose(2).IsEmpty());

        UiSurface surface(100, 20);
        auto* longLabel = new EllipsisLabel();
        longLabel->Text = String("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
        longLabel->Foreground = Drawing::Color::White;
        surface.SetRoot(longLabel);
        surface.Render();
        CHECK(std::string(longLabel->GetTypeName()) == "EllipsisLabel");
        CHECK(longLabel->GetDesiredSize().Width <= 100);
        SizeType whitePixels = 0;
        for (SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++whitePixels; }
            }
        }
        CHECK(whitePixels > 0);
    }

    CHECK_SECTION("本体387 / 跑马灯");
    {
        UiSurface surface(100, 20);
        auto* marquee = new MarqueeText();
        marquee->Text = String("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
        marquee->Foreground = Drawing::Color::White;
        marquee->Speed = 40.0;
        marquee->Gap = 20;
        surface.SetRoot(marquee);
        surface.Render();
        CHECK(std::string(marquee->GetTypeName()) == "MarqueeText");
        CHECK(marquee->Offset() == 0.0);
        marquee->Advance(1.0);
        CHECK(marquee->Offset() == 40.0);
        marquee->Advance(-3.0);
        CHECK(marquee->Offset() == 40.0);
        marquee->Paused = true;
        marquee->Advance(1.0);
        CHECK(marquee->Offset() == 40.0);
        marquee->Paused = false;
        marquee->Reset();
        CHECK(marquee->Offset() == 0.0);
        const Int32 textWidth =
            GuiFont::MeasureWidth(marquee->Text.View(), 1);
        marquee->Advance(1000.0);
        CHECK(marquee->Offset() >= 0.0);
        CHECK(marquee->Offset() < static_cast<double>(textWidth
                                                       + marquee->Gap));

        // 偏移变化导致像素分布变化
        marquee->Reset();
        surface.Render();
        ASL::Int64 sumBefore = 0;
        for (SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (row[x] == 0xFFFFFFFFu)
                {
                    sumBefore += static_cast<ASL::Int64>(x);
                }
            }
        }
        marquee->Advance(0.25);
        surface.Render();
        ASL::Int64 sumAfter = 0;
        for (SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (row[x] == 0xFFFFFFFFu)
                {
                    sumAfter += static_cast<ASL::Int64>(x);
                }
            }
        }
        CHECK(sumBefore != sumAfter);
    }

    CHECK_SECTION("本体387 / 主题钩子");
    {
        RichTextBlock rich;
        rich.AddRun(String("A"), Drawing::Color::Black, 1);
        rich.AddRun(String("B"), Drawing::Color::Empty, 1);
        rich.ApplyThemeForeground(Drawing::Color::White);
        CHECK(rich.Foreground == Drawing::Color::White);
        CHECK(rich.Runs[0].Foreground == Drawing::Color::Black);
        CHECK(rich.Runs[1].Foreground.IsEmpty());

        UiSurface surface(40, 20);
        auto* inherited = new RichTextBlock();
        inherited->Wrap = false;
        inherited->Foreground = Drawing::Color::White;
        inherited->AddRun(String("A"), Drawing::Color::Empty, 1);
        surface.SetRoot(inherited);
        surface.Render();
        SizeType whitePixels = 0;
        for (SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++whitePixels; }
            }
        }
        CHECK(whitePixels > 0);

        EllipsisLabel label;
        label.ApplyThemeForeground(Drawing::Color::White);
        CHECK(label.Foreground == Drawing::Color::White);

        MarqueeText marquee;
        marquee.ApplyThemeForeground(Drawing::Color::White);
        CHECK(marquee.Foreground == Drawing::Color::White);
    }
}
