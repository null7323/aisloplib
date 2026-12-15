// ============================================================================
//  第 410 批：扩展区字符（cmap format 12）、等宽/符号字体与度量一致性
//  检查点：emoji/扩展区码点能解析出字形、等宽字体等宽、默认链覆盖符号、
//  控件布局度量与绘制度量一致。
// ============================================================================
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Gui/GuiTextLayout.h"
#include "../ASL/Drawing/TrueType.h"

static void TestRound410()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体410 / cmap format 12（扩展区与 emoji）");
    {
        auto emoji = Drawing::TrueTypeFont::LoadFromFile(String("C:/Windows/Fonts/seguiemj.ttf"));
        if (emoji.Get() != nullptr && emoji->IsValid())
        {
            // U+1F600 只在 (3,10) 的 format 12 分段表里；旧实现只认 format 4，
            // 扩展区字符一律落到 .notdef。
            CHECK(emoji->GlyphIndex(0x1F600u) != 0);
            CHECK(emoji->GlyphIndex(0x1F680u) != 0);
            // BMP 字符仍然可用（format 4 优先）
            CHECK(emoji->GlyphIndex('A') != 0);
        }

        // 普通字体不该被 format 12 影响：缺字仍然返回 0
        auto arial = Drawing::TrueTypeFont::LoadFromFile(String("C:/Windows/Fonts/arial.ttf"));
        if (arial.Get() != nullptr && arial->IsValid())
        {
            CHECK(arial->GlyphIndex('A') != 0);
            CHECK(arial->GlyphIndex(0x1F600u) == 0);
        }
    }

    CHECK_SECTION("本体410 / 等宽字体");
    {
        const String family = SystemFontCatalog::DefaultMonoFamily();
        if (!family.IsEmpty())
        {
            const IGuiFontFace* mono = FontService::DefaultMonoFace();
            CHECK(mono != nullptr);
            if (mono != nullptr)
            {
                IGuiFontFace::Glyph narrow;
                IGuiFontFace::Glyph wide;
                CHECK(mono->GetGlyph('i', narrow));
                CHECK(mono->GetGlyph('W', wide));
                // 等宽字体的核心特征：窄字与宽字步进一致
                CHECK(narrow.Advance == wide.Advance);
                // 与正文默认字体区分：正文的 i/W 步进通常不等宽
                const IGuiFontFace* body = FontService::DefaultFace();
                if (body != nullptr)
                {
                    IGuiFontFace::Glyph bodyNarrow;
                    IGuiFontFace::Glyph bodyWide;
                    if (body->GetGlyph('i', bodyNarrow) && body->GetGlyph('W', bodyWide))
                    {
                        CHECK(bodyNarrow.Advance != bodyWide.Advance);
                    }
                }
            }
        }
        CHECK(SystemFontCatalog::DefaultMonoFamilies().Count() >= 2);
    }

    CHECK_SECTION("本体410 / 默认链覆盖符号");
    {
        const IGuiFontFace* face = FontService::DefaultFace();
        CHECK(face != nullptr);
        if (face != nullptr && !SystemFontCatalog::DefaultSymbolFamily().IsEmpty())
        {
            IGuiFontFace::Glyph glyph;
            // 箭头与勾：拉丁与中文字体通常都没有，必须靠符号回退
            CHECK(face->GetGlyph(0x2192u, glyph));
            CHECK(glyph.Coverage != nullptr);
            CHECK(face->GetGlyph(0x2713u, glyph));
            CHECK(glyph.Coverage != nullptr);
        }
        // 主字体 + 中文 + 符号 = 2~3 个（缺字体时更少）
        const SizeType length = FontService::DefaultChainLength();
        CHECK(length >= 1);
        CHECK(length <= 3);
    }

    CHECK_SECTION("本体410 / 布局度量与绘制度量一致");
    {
        auto face = SystemFontFace::Load(String("Arial"), 12.0f);
        CHECK(face.Get() != nullptr);
        if (face.Get() != nullptr)
        {
            // 未设字体时按内嵌点阵（6px/字符）
            GuiFontMetrics::SetFace(nullptr);
            const Int32 bitmapWidth = GuiFontMetrics::MeasureWidth(StringView("Hello"));
            CHECK(GuiFontMetrics::GlyphHeight() == GuiFont::GlyphHeight);

            // 设了系统字体后，布局必须改用字形步进，且与排版模块的口径一致
            GuiFontMetrics::SetFace(face.Get());
            const Int32 faceWidth = GuiFontMetrics::MeasureWidth(StringView("Hello"));
            CHECK(faceWidth > 0);
            CHECK(faceWidth != bitmapWidth);
            CHECK(faceWidth == GuiTextMeasure::Width(face.Get(), StringView("Hello"), 1));
            CHECK(GuiFontMetrics::GlyphHeight() == face->Ascent());
            CHECK(GuiFontMetrics::LineHeight() == face->LineHeight());

            GuiFontMetrics::SetFace(nullptr);
            CHECK(GuiFontMetrics::MeasureWidth(StringView("Hello")) == bitmapWidth);
        }
    }

    CHECK_SECTION("本体410 / 界面字体切换后按钮重新测量");
    {
        const IGuiFontFace* face = FontService::DefaultFace();
        if (face != nullptr)
        {
            UiSurface plain(160, 40);
            auto* bare = new Button();
            bare->Text = String("OK");
            plain.SetRoot(bare);
            plain.Render();
            const auto bitmapSize = bare->GetDesiredSize();

            UiSurface styled(160, 40);
            auto* button = new Button();
            button->Text = String("OK");
            styled.SetRoot(button);
            styled.SetFontFace(face);
            styled.Render();
            const auto faceSize = button->GetDesiredSize();

            // 系统字体下的期望尺寸必须由字形步进决定，不能仍是点阵口径
            // Button 的公式：文本宽 + 内边距 + 左右各 8 像素的按钮内衬
            CHECK(faceSize.Width == GuiFontMetrics::MeasureWidth(StringView("OK")) +
                                         button->Padding.Horizontal() + 16);
            // 高度必须由行高决定（旧实现恒为 7 像素的点阵字高 + 8，系统字体直接溢出）
            CHECK(faceSize.Height == GuiFontMetrics::LineHeight() + button->Padding.Vertical() + 8);
            CHECK(bitmapSize.Width != faceSize.Width);
        }
    }
}
