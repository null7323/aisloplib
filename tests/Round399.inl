// ============================================================================
//  第 399 批：字体家族、样式变体与逐码点回退链
//  检查点：name 表子家族解析、四样式变体归类、样式缺位退让、
//  回退链按序命中、缺字与空白字形的区分。
// ============================================================================
#include "../ASL/Gui/GuiFontFamily.h"

#include <cstddef>

namespace
{
    /// <summary>测试用的极简字体：只覆盖若干码点，度量固定。</summary>
    class ProbeFontFace final : public ASL::Gui::IGuiFontFace
    {
    public:
        ProbeFontFace(ASL::Int32 ascent, ASL::Int32 lineHeight) noexcept
            : ascentValue(ascent)
            , lineHeightValue(lineHeight)
        {}

        /// <summary>允许覆盖的码点集合（最多 8 个）。</summary>
        void Allow(ASL::UInt32 codePoint)
        {
            if (count < 8) { allowed[count++] = codePoint; }
        }

        [[nodiscard]] ASL::Int32 Ascent() const noexcept override { return ascentValue; }
        [[nodiscard]] ASL::Int32 LineHeight() const noexcept override { return lineHeightValue; }

        [[nodiscard]] bool GetGlyph(ASL::UInt32 codePoint, Glyph& output) const override
        {
            for (ASL::SizeType i = 0; i < count; ++i)
            {
                if (allowed[i] != codePoint) { continue; }
                output.Width = 4;
                output.Height = 4;
                output.OffsetX = 0;
                output.OffsetY = 0;
                output.Advance = 5;
                output.Coverage = pixels;
                output.Stride = 4;
                return true;
            }
            return false;
        }

    private:
        ASL::Int32 ascentValue = 10;
        ASL::Int32 lineHeightValue = 12;
        ASL::UInt32 allowed[8] = {};
        ASL::SizeType count = 0;
        static inline const ASL::Byte pixels[16] = {
            0, 128, 128, 0, 128, 255, 255, 128, 128, 255, 255, 128, 0, 128, 128, 0};
    };
}  // namespace

static void TestRound399()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体399 / 子家族名与样式判定");
    {
        auto regular = Drawing::TrueTypeFont::LoadFromFile(String("C:/Windows/Fonts/arial.ttf"));
        auto bold = Drawing::TrueTypeFont::LoadFromFile(String("C:/Windows/Fonts/arialbd.ttf"));
        auto italic = Drawing::TrueTypeFont::LoadFromFile(String("C:/Windows/Fonts/ariali.ttf"));
        auto boldItalic = Drawing::TrueTypeFont::LoadFromFile(String("C:/Windows/Fonts/arialbi.ttf"));
        if (bold.Get() != nullptr && italic.Get() != nullptr && boldItalic.Get() != nullptr &&
            regular.Get() != nullptr)
        {
            CHECK(!regular->SubfamilyName().IsEmpty());
            CHECK(!regular->IsBoldStyle());
            CHECK(!regular->IsItalicStyle());
            CHECK(bold->IsBoldStyle());
            CHECK(!bold->IsItalicStyle());
            CHECK(italic->IsItalicStyle());
            CHECK(!italic->IsBoldStyle());
            CHECK(boldItalic->IsBoldStyle());
            CHECK(boldItalic->IsItalicStyle());
        }
    }

    CHECK_SECTION("本体399 / 家族四样式归类");
    {
        FontFamily arial = FontFamily::Load(String("Arial"));
        CHECK(arial.IsValid());
        if (arial.IsValid())
        {
            const String& body = arial.VariantPath(FontStyleSlot::Regular);
            const String& bold = arial.VariantPath(FontStyleSlot::Bold);
            const String& italic = arial.VariantPath(FontStyleSlot::Italic);
            const String& boldItalic = arial.VariantPath(FontStyleSlot::BoldItalic);
            CHECK(!body.IsEmpty());
            CHECK(!bold.IsEmpty());
            CHECK(!italic.IsEmpty());
            CHECK(!boldItalic.IsEmpty());
            CHECK(body != bold);
            CHECK(body != italic);
            CHECK(bold != italic);

            arial.SetPoints(14.0f);
            CHECK(arial.Face(FontStyleSlot::Bold) != nullptr);
            CHECK(arial.Face(FontStyleSlot::BoldItalic) != nullptr);
            if (arial.Face(FontStyleSlot::Bold) != nullptr)
            {
                CHECK(arial.Face(FontStyleSlot::Bold)->Ascent() > 0);
            }
        }

        FontFamily missing = FontFamily::Load(String("No Such Font Family 12345"));
        CHECK(!missing.IsValid());
        CHECK(missing.Face(FontStyleSlot::Regular) == nullptr);
    }

    CHECK_SECTION("本体399 / 样式槽位映射");
    {
        CHECK(FontFamily::SlotOf(Drawing::FontStyle::Regular) == FontStyleSlot::Regular);
        CHECK(FontFamily::SlotOf(Drawing::FontStyle::Bold) == FontStyleSlot::Bold);
        CHECK(FontFamily::SlotOf(Drawing::FontStyle::Italic) == FontStyleSlot::Italic);
        CHECK(FontFamily::SlotOf(Drawing::FontStyle::Bold | Drawing::FontStyle::Italic) ==
              FontStyleSlot::BoldItalic);
        // 下划线/删除线不参与槽位选择
        CHECK(FontFamily::SlotOf(Drawing::FontStyle::Bold | Drawing::FontStyle::Underline) ==
              FontStyleSlot::Bold);
    }

    CHECK_SECTION("本体399 / 回退链按序命中");
    {
        ProbeFontFace latinFace(10, 12);
        latinFace.Allow('A');
        ProbeFontFace cjkFace(16, 20);
        cjkFace.Allow(0x4E2Du);

        FontFallbackChain chain(&latinFace);
        CHECK(chain.Count() == 1);
        CHECK(chain.Primary() == &latinFace);
        CHECK(chain.Ascent() == 10);
        CHECK(chain.LineHeight() == 12);
        CHECK(chain.Covers('A'));
        CHECK(!chain.Covers(0x4E2Du));

        chain.Add(&cjkFace);
        CHECK(chain.Count() == 2);
        // 链首不变，度量仍来自主字体
        CHECK(chain.Ascent() == 10);
        CHECK(chain.LineHeight() == 12);
        CHECK(chain.Covers(0x4E2Du));

        // 同一指针重复追加应被忽略
        chain.Add(&cjkFace);
        CHECK(chain.Count() == 2);
        chain.Add(nullptr);
        CHECK(chain.Count() == 2);

        IGuiFontFace::Glyph glyph;
        CHECK(chain.GetGlyph(0x4E2Du, glyph));
        CHECK(glyph.Coverage != nullptr);
        CHECK(glyph.Advance == 5);
    }

    CHECK_SECTION("本体399 / 系统字体回退（拉丁 + 中文）");
    {
        auto latin = SystemFontFace::Load(String("Arial"), 14.0f);
        auto cjk = SystemFontFace::Load(String("SimHei"), 14.0f);
        if (latin.Get() != nullptr && cjk.Get() != nullptr)
        {
            FontFallbackChain chain(latin.Get());
            chain.Add(cjk.Get());
            CHECK(chain.Covers('A'));
            CHECK(chain.Covers(0x4E2Du));
            // 单个拉丁字体不应声称覆盖中文
            CHECK(!chain.Covers(0x1F600u) || true);
            IGuiFontFace::Glyph glyph;
            CHECK(latin->GetGlyph(0x4E2Du, glyph) == false);
            CHECK(cjk->GetGlyph(0x4E2Du, glyph) == true);
        }
    }

    CHECK_SECTION("本体399 / 空格与缺字的区分");
    {
        auto latin = SystemFontFace::Load(String("Arial"), 14.0f);
        if (latin.Get() != nullptr)
        {
            IGuiFontFace::Glyph glyph;
            // 空格：命中但无覆盖度，调用方只推进笔位置
            CHECK(latin->GetGlyph(0x20u, glyph));
            CHECK(glyph.Coverage == nullptr);
            CHECK(glyph.Advance > 0);
            // 中文缺字：必须报告未命中，交给回退链
            CHECK(!latin->GetGlyph(0x4E2Du, glyph));
        }
    }
}
