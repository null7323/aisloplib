// ============================================================================
//  第 468 批：大字号文本按目标像素尺寸栅格化
//  oracle：ForScale 生成真正的放大字体变体、度量与绘制同口径、
//  大字号字形是抗锯齿的（不是块状最近邻拉伸）、回退链一起放大。
// ============================================================================
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Gui/GuiTextLayout.h"

static void TestRound468()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体468 / ForScale 生成放大变体");
    {
        auto face = SystemFontFace::Load(String("Segoe UI"), 12.0f);
        CHECK(face.Get() != nullptr);
        if (face.Get() == nullptr) { return; }

        CHECK(face->ForScale(1) == face.Get());
        const IGuiFontFace* doubled = face->ForScale(2);
        const IGuiFontFace* tripled = face->ForScale(3);
        CHECK(doubled != nullptr && doubled != face.Get());
        CHECK(tripled != nullptr && tripled != face.Get());

        IGuiFontFace::Glyph baseGlyph;
        IGuiFontFace::Glyph doubleGlyph;
        IGuiFontFace::Glyph tripleGlyph;
        CHECK(face->GetGlyph('A', baseGlyph));
        CHECK(doubled->GetGlyph('A', doubleGlyph));
        CHECK(tripled->GetGlyph('A', tripleGlyph));

        // 放大变体是重新栅格化的：步进与高度都按倍数增长（允许 ±1 取整）
        CHECK(doubleGlyph.Advance >= baseGlyph.Advance * 2 - 1);
        CHECK(doubleGlyph.Advance <= baseGlyph.Advance * 2 + 1);
        CHECK(tripleGlyph.Advance >= baseGlyph.Advance * 3 - 2);
        CHECK(tripleGlyph.Advance <= baseGlyph.Advance * 3 + 2);
        CHECK(doubled->Ascent() > face->Ascent());
        CHECK(tripled->LineHeight() > doubled->LineHeight());
    }

    CHECK_SECTION("本体468 / 度量与绘制同口径");
    {
        auto face = SystemFontFace::Load(String("Segoe UI"), 12.0f);
        if (face.Get() == nullptr) { return; }
        const StringView text("AVWa");

        const Int32 baseWidth = GuiTextMeasure::Width(face.Get(), text, 1);
        const Int32 doubleWidth = GuiTextMeasure::Width(face.Get(), text, 2);
        const Int32 tripleWidth = GuiTextMeasure::Width(face.Get(), text, 3);
        CHECK(baseWidth > 0);
        CHECK(doubleWidth >= baseWidth * 2 - 4);
        CHECK(doubleWidth <= baseWidth * 2 + 4);
        CHECK(tripleWidth >= baseWidth * 3 - 6);
        CHECK(tripleWidth <= baseWidth * 3 + 6);

        // 行高也用放大变体，而不是小字体行高 × 倍数
        const IGuiFontFace* tripled = face->ForScale(3);
        CHECK(GuiTextMeasure::LineHeight(face.Get(), 3) == tripled->LineHeight());

        // 逐字累加 == 整串测量（同一套字形，不能出现两套口径）
        Int32 sum = 0;
        for (SizeType i = 0; i < text.Length(); ++i)
        {
            sum += GuiTextMeasure::Width(face.Get(), text.SubView(i, 1), 3);
        }
        CHECK(sum == tripleWidth);
    }

    CHECK_SECTION("本体468 / 回退链整体放大");
    {
        const IGuiFontFace* chain = FontService::DefaultFace();
        CHECK(chain != nullptr);
        if (chain == nullptr) { return; }
        const IGuiFontFace* scaled = chain->ForScale(3);
        CHECK(scaled != nullptr && scaled != chain);

        IGuiFontFace::Glyph cjkBase;
        IGuiFontFace::Glyph cjkScaled;
        if (chain->GetGlyph(0x4E2Du, cjkBase) && scaled->GetGlyph(0x4E2Du, cjkScaled))
        {
            // 中文字形来自回退字体，也必须一起放大
            CHECK(cjkScaled.Advance >= cjkBase.Advance * 3 - 2);
            CHECK(cjkScaled.Width > cjkBase.Width);
        }
        CHECK(chain->ForScale(1) == chain);
    }

    CHECK_SECTION("本体468 / 大字号是抗锯齿而非块状放大");
    {
        auto face = SystemFontFace::Load(String("Segoe UI"), 12.0f);
        if (face.Get() == nullptr) { return; }
        UiSurface surface(200, 100);
        surface.SetFontFace(face.Get());
        auto* block = new TextBlock();
        block->Text = String("W");
        block->FontScale = 3;
        block->Foreground = Drawing::Color::White;
        block->Background = Drawing::Color::Black;
        surface.SetRoot(block);
        surface.Render();

        // 统计字形区域内出现的中间灰度级数量：块状放大只有「全黑/全白」两档，
        // 真正的抗锯齿栅格化会出现大量中间值。
        Int32 levels = 0;
        bool seen[256] = {false};
        Int32 inkMinX = 1000;
        Int32 inkMaxX = -1;
        for (Int32 y = 0; y < 100; ++y)
        {
            const UInt32* row = surface.Frame().Row(static_cast<SizeType>(y));
            for (Int32 x = 0; x < 200; ++x)
            {
                const UInt32 value = row[static_cast<SizeType>(x)] & 0xFFu;
                if (value == 0) { continue; }
                if (!seen[value]) { seen[value] = true; ++levels; }
                if (x < inkMinX) { inkMinX = x; }
                if (x > inkMaxX) { inkMaxX = x; }
            }
        }
        CHECK(levels > 8);                       // 有丰富的中间灰度
        CHECK(inkMaxX > inkMinX);

        // 墨迹宽度应接近该字的原生放大步进（而不是把 12px 字形拉伸 3 倍后的宽度）
        IGuiFontFace::Glyph glyph;
        const IGuiFontFace* scaled = face->ForScale(3);
        CHECK(scaled->GetGlyph('W', glyph));
        const Int32 inkWidth = inkMaxX - inkMinX + 1;
        CHECK(inkWidth <= glyph.Width + 2);
        CHECK(inkWidth >= glyph.Width - 2);
    }
}
