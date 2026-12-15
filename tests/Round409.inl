// ============================================================================
//  第 409 批：默认界面字体与文本渲染质量
//  检查点：默认字体选择（不是黑体）、拉丁 + 中日韩回退链、空格不被替换成 '?'、
//  字形纵向位置（基线/下伸部/破折号）、覆盖度 gamma 映射。
// ============================================================================
#include "../ASL/Gui/GuiFontService.h"

namespace
{
    /// <summary>在给定字体上量出某个字符串的绘制像素范围（相对基线）。</summary>
    /// <param name="face">字体。</param>
    /// <param name="utf8">UTF-8 文本。</param>
    /// <param name="topRelative">输出：最上一行相对基线的偏移（向上为负）。</param>
    /// <param name="bottomRelative">输出：最下一行相对基线的偏移。</param>
    /// <returns>画到了像素返回 true。</returns>
    bool MeasureVerticalExtent(const ASL::Gui::IGuiFontFace* face, const char* utf8,
                               ASL::Int32& topRelative, ASL::Int32& bottomRelative)
    {
        using namespace ASL;
        using namespace ASL::Gui;
        Imaging::Image<UInt32> image(48, 72, 0xFF202020u);
        RenderContext context(image);
        context.SetFontFace(face);
        const Int32 baseline = 24 + face->Ascent();
        context.DrawText(StringView(utf8), 8, 24, Drawing::Color::FromArgb(0xFFFFFFFFu));

        Int32 first = -1;
        Int32 last = -1;
        for (SizeType y = 0; y < image.Height(); ++y)
        {
            const UInt32* row = image.Row(y);
            for (SizeType x = 0; x < image.Width(); ++x)
            {
                if (row[x] != 0xFF202020u)
                {
                    if (first < 0) { first = static_cast<Int32>(y); }
                    last = static_cast<Int32>(y);
                    break;
                }
            }
        }
        topRelative = first - baseline;
        bottomRelative = last - baseline;
        return first >= 0;
    }
}  // namespace

static void TestRound409()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体409 / 默认界面字体不是黑体");
    {
        const String family = FontService::DefaultFamily();
        CHECK(!family.IsEmpty());
        // 微软雅黑在中文 Windows 上一定存在；它在的时候默认字体必须优先选它或 Segoe UI，
        // 不能退到黑体（SimHei 是 Win9x 时代的点阵风格字体）。
        if (!SystemFontCatalog::Resolve(String("Microsoft YaHei")).IsEmpty())
        {
            CHECK(!family.Equals(String("SimHei"), StringComparison::OrdinalIgnoreCase));
        }
        // 候选表首项必须是现代界面字体
        const Collections::List<String> candidates = SystemFontCatalog::DefaultUiFamilies();
        CHECK(candidates.Count() >= 3);
        if (candidates.Count() > 0)
        {
            const String first = candidates[0];
            CHECK(!first.Equals(String("SimHei"), StringComparison::OrdinalIgnoreCase));
        }
    }

    CHECK_SECTION("本体409 / 默认字体链覆盖拉丁与中日韩");
    {
        const IGuiFontFace* face = FontService::DefaultFace();
        CHECK(face != nullptr);
        if (face != nullptr)
        {
            IGuiFontFace::Glyph glyph;
            CHECK(face->GetGlyph('A', glyph));
            CHECK(glyph.Advance > 0);
            // 中文必须能画出来（走回退链），不能落到 '?' 兜底
            if (!SystemFontCatalog::Resolve(String("Microsoft YaHei")).IsEmpty())
            {
                CHECK(face->GetGlyph(0x4E2Du, glyph));
                CHECK(glyph.Coverage != nullptr);
            }
            // 空格：有步进、无覆盖度——被当成缺字的话整段文本的空格都会变成 '?'
            CHECK(face->GetGlyph(0x20u, glyph));
            CHECK(glyph.Coverage == nullptr);
            CHECK(glyph.Advance > 0);
        }
    }

    CHECK_SECTION("本体409 / 纯空格文本不绘制任何像素");
    {
        const IGuiFontFace* face = FontService::DefaultFace();
        if (face != nullptr)
        {
            Imaging::Image<UInt32> image(64, 24, 0xFF202020u);
            RenderContext context(image);
            context.SetFontFace(face);
            context.DrawText(StringView("    "), 4, 4, Drawing::Color::FromArgb(0xFFFFFFFFu));
            Int32 painted = 0;
            for (SizeType y = 0; y < image.Height(); ++y)
            {
                const UInt32* row = image.Row(y);
                for (SizeType x = 0; x < image.Width(); ++x)
                {
                    if (row[x] != 0xFF202020u) { ++painted; }
                }
            }
            CHECK(painted == 0);
        }
    }

    CHECK_SECTION("本体409 / 字形纵向位置按基线对齐");
    {
        auto face = SystemFontFace::Load(String("Microsoft YaHei"), 12.0f);
        if (!face.Get()) { face = SystemFontFace::Load(String("Arial"), 12.0f); }
        CHECK(face.Get() != nullptr);
        if (face.Get() != nullptr)
        {
            Int32 capitalTop = 0;
            Int32 capitalBottom = 0;
            Int32 descenderTop = 0;
            Int32 descenderBottom = 0;
            Int32 dashTop = 0;
            Int32 dashBottom = 0;
            CHECK(MeasureVerticalExtent(face.Get(), "A", capitalTop, capitalBottom));
            CHECK(MeasureVerticalExtent(face.Get(), "g", descenderTop, descenderBottom));
            CHECK(MeasureVerticalExtent(face.Get(), "\xE2\x80\x94", dashTop, dashBottom));

            // 大写字母贴在基线上（允许 1~2 像素的抗锯齿余量）
            CHECK(capitalBottom >= -3 && capitalBottom <= 2);
            // g/q/p 的下伸部必须真正落到基线以下——旧实现按「基线 − 高度」贴底，
            // 下伸部会被抬到基线上，看起来像字母浮起来。
            CHECK(descenderBottom > capitalBottom);
            // 破折号在字身中部，不能贴着基线（否则看起来像下划线）
            CHECK(dashBottom < capitalBottom - 1);
            CHECK(dashTop > capitalTop);
        }
    }

    CHECK_SECTION("本体409 / 覆盖度 gamma 映射");
    {
        const Float32 previous = SystemFontFace::CoverageGamma();
        // 恒等映射：0 仍然是 0（否则字形外框会被填白），255 仍然是 255
        SystemFontFace::SetCoverageGamma(1.0f);
        {
            auto face = SystemFontFace::Load(String("Arial"), 12.0f);
            if (face.Get() != nullptr)
            {
                IGuiFontFace::Glyph glyph;
                CHECK(face->GetGlyph('A', glyph));
                CHECK(glyph.Coverage != nullptr);
                bool hasZero = false;
                bool hasFull = false;
                for (Int32 row = 0; row < glyph.Height; ++row)
                {
                    for (Int32 column = 0; column < glyph.Width; ++column)
                    {
                        const Int32 value = glyph.Coverage[row * glyph.Stride + column];
                        if (value == 0) { hasZero = true; }
                        if (value == 255) { hasFull = true; }
                    }
                }
                CHECK(hasZero);
                CHECK(hasFull);
            }
        }

        // 校正后：中间覆盖度被抬高，但 0/255 端点不动
        SystemFontFace::SetCoverageGamma(1.45f);
        {
            auto face = SystemFontFace::Load(String("Arial"), 12.0f);
            if (face.Get() != nullptr)
            {
                IGuiFontFace::Glyph glyph;
                CHECK(face->GetGlyph('A', glyph));
                bool rangeOk = glyph.Coverage != nullptr;
                for (Int32 row = 0; row < glyph.Height && rangeOk; ++row)
                {
                    for (Int32 column = 0; column < glyph.Width; ++column)
                    {
                        const Int32 value = glyph.Coverage[row * glyph.Stride + column];
                        if (value < 0 || value > 255) { rangeOk = false; break; }
                    }
                }
                CHECK(rangeOk);
            }
        }
        SystemFontFace::SetCoverageGamma(previous);
    }

    CHECK_SECTION("本体409 / 字体别名（等线）");
    {
        // Deng.ttf 是 Win10 起的「等线」，家族名与文件名不同，靠别名表解析
        if (!SystemFontCatalog::Resolve(String("DengXian")).IsEmpty())
        {
            auto face = SystemFontFace::Load(String("DengXian"), 12.0f);
            CHECK(face.Get() != nullptr);
            if (face.Get() != nullptr)
            {
                IGuiFontFace::Glyph glyph;
                CHECK(face->GetGlyph(0x4E2Du, glyph));
            }
        }
        // 不存在的字体必须干净地失败
        CHECK(SystemFontCatalog::Resolve(String("NoSuchFontFamilyXyz")).IsEmpty());
        CHECK(SystemFontFace::Load(String("NoSuchFontFamilyXyz"), 12.0f).Get() == nullptr);
    }

    CHECK_SECTION("本体409 / 默认字体渲染冒烟");
    {
        const IGuiFontFace* face = FontService::DefaultFace();
        if (face != nullptr)
        {
            UiSurface surface(240, 40);
            surface.SetFontFace(face);
            auto* text = new TextBlock();
            text->Text = String("Default 默认字体 123");
            text->Foreground = Drawing::Color::FromArgb(0xFFFFFFFFu);
            surface.SetRoot(text);
            surface.Render();
            Int32 painted = 0;
            for (SizeType y = 0; y < 40; ++y)
            {
                const UInt32* row = surface.Frame().Row(y);
                for (SizeType x = 0; x < 240; ++x)
                {
                    if (row[x] != 0xFF202020u) { ++painted; }
                }
            }
            CHECK(painted > 100);
        }
    }
}
