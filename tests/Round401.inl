// ============================================================================
//  第 401 批：像素度量文本排版
//  检查点：像素测量、按宽度换行（英文单词/中文逐字/行尾空白裁剪/超长词硬断）、
//  省略号截断、两个控件在真实字体下的测量与绘制。
//  用固定度量的假字体保证断言与机器上装了什么字体无关。
// ============================================================================
#include "../ASL/Gui/GuiTextLayout.h"
#include "../ASL/Gui/GuiSystemFont.h"

#include <cstddef>

namespace
{
    /// <summary>固定度量字体：ASCII 6px/字，CJK 12px/字，行高 10，基线 8。</summary>
    class FixedMetricFace final : public ASL::Gui::IGuiFontFace
    {
    public:
        [[nodiscard]] ASL::Int32 Ascent() const noexcept override { return 8; }
        [[nodiscard]] ASL::Int32 LineHeight() const noexcept override { return 10; }

        [[nodiscard]] bool GetGlyph(ASL::UInt32 codePoint, Glyph& output) const override
        {
            if (codePoint == 0x0Au || codePoint == 0x0Du)
            {
                output = Glyph{};
                output.Advance = 0;
                return true;
            }
            output.Width = 1;
            output.Height = 1;
            output.OffsetX = 0;
            output.OffsetY = 0;
            output.Advance = codePoint >= 0x2E80u ? 12 : 6;
            output.Coverage = pixel;
            output.Stride = 1;
            return true;
        }

    private:
        static inline const ASL::Byte pixel[1] = {255};
    };
}  // namespace

static void TestRound401()
{
    using namespace ASL;
    using namespace ASL::Gui;

    const FixedMetricFace face;

    CHECK_SECTION("本体401 / 像素测量");
    {
        CHECK(GuiTextMeasure::Width(&face, StringView("abc")) == 18);
        CHECK(GuiTextMeasure::Width(&face, StringView("中文")) == 24);
        CHECK(GuiTextMeasure::Width(&face, StringView("a中")) == 18);
        CHECK(GuiTextMeasure::Width(&face, StringView(""), 1) == 0);

        const GuiTextMetrics twoLines = GuiTextMeasure::Measure(&face, StringView("a\nb"));
        CHECK(twoLines.LineCount == 2);
        CHECK(twoLines.Height == 20);
        CHECK(twoLines.MaxLineWidth == 6);

        const GuiTextMetrics empty = GuiTextMeasure::Measure(&face, StringView(""));
        CHECK(empty.LineCount == 1);
        CHECK(empty.MaxLineWidth == 0);
        CHECK(GuiTextMeasure::LineHeight(&face, 2) == 20);
    }

    CHECK_SECTION("本体401 / 按宽度换行");
    {
        GuiWordWrapper::Options options;
        options.MaxWidth = 30;
        options.Scale = 1;

        // 每个单词 18px、空格 6px：30px 内只能放一个词
        const auto words = GuiWordWrapper::Wrap(&face, StringView("aaa bbb ccc"), options);
        CHECK(words.Count() == 3);
        CHECK(words[0] == String("aaa"));
        CHECK(words[1] == String("bbb"));
        CHECK(words[2] == String("ccc"));

        // 中文逐字断行：每行 2 个字（24px）
        const auto cjk = GuiWordWrapper::Wrap(&face, StringView("中文测试换行"), options);
        CHECK(cjk.Count() == 3);
        CHECK(cjk[0] == String("中文"));
        CHECK(cjk[1] == String("测试"));
        CHECK(cjk[2] == String("换行"));

        // 行尾空白被裁掉
        const auto spaced = GuiWordWrapper::Wrap(&face, StringView("aa   bb"), options);
        CHECK(spaced.Count() == 2);
        CHECK(spaced[0] == String("aa"));
        CHECK(spaced[1] == String("bb"));

        // 超长单词硬断（30px 内 5 个 ASCII）
        const auto hard = GuiWordWrapper::Wrap(&face, StringView("abcdefgh"), options);
        CHECK(hard.Count() == 2);
        CHECK(hard[0] == String("abcde"));
        CHECK(hard[1] == String("fgh"));

        // 硬换行与空行保留
        const auto multiline = GuiWordWrapper::Wrap(&face, StringView("a\n\nb"), options);
        CHECK(multiline.Count() == 3);
        CHECK(multiline[1].IsEmpty());

        // 宽字符比整行还宽：独占一行、允许超宽
        GuiWordWrapper::Options narrow;
        narrow.MaxWidth = 8;
        const auto wide = GuiWordWrapper::Wrap(&face, StringView("中"), narrow);
        CHECK(wide.Count() == 1);
        CHECK(wide[0] == String("中"));

        // MaxWidth <= 0 返回空
        GuiWordWrapper::Options invalid;
        invalid.MaxWidth = 0;
        CHECK(GuiWordWrapper::Wrap(&face, StringView("abc"), invalid).IsEmpty());
    }

    CHECK_SECTION("本体401 / 省略号截断");
    {
        // "..." 占 18px；30px 内剩 12px 放 2 个 ASCII
        CHECK(GuiTextTruncator::Ellipsis(&face, StringView("abcdefgh"), 30) == String("ab..."));
        // 放得下就原样返回
        CHECK(GuiTextTruncator::Ellipsis(&face, StringView("abc"), 100) == String("abc"));
        // 只看第一行
        CHECK(GuiTextTruncator::Ellipsis(&face, StringView("abcdef\nxyz"), 30) == String("ab..."));
        // 宽度不足连省略号都放不下时为空/省略号
        const String tiny = GuiTextTruncator::Ellipsis(&face, StringView("abcdef"), 6);
        CHECK(tiny == String("..."));
        CHECK(GuiTextTruncator::Ellipsis(&face, StringView("abcdef"), 0).IsEmpty());
    }

    CHECK_SECTION("本体401 / WrappedText 控件");
    {
        WrappedText block;
        block.Font = &face;
        block.Text = String("aaa bbb");
        const UiSize measured = block.MeasureOverride(UiSize(30, 100));
        CHECK(measured.Height == 20);
        CHECK(measured.Width == 18);

        // 用内嵌点阵（无字体）也能测量
        WrappedText builtin;
        builtin.Text = String("abc");
        const UiSize builtinSize = builtin.MeasureOverride(UiSize(200, 100));
        CHECK(builtinSize.Height > 0);
        CHECK(builtinSize.Width > 0);
    }

    CHECK_SECTION("本体401 / EllipsisText 控件与渲染");
    {
        EllipsisText label;
        label.Font = &face;
        label.Text = String("abcdefgh");
        const UiSize measured = label.MeasureOverride(UiSize(40, 40));
        CHECK(measured.Width == 48);
        CHECK(measured.Height == 10);

        // 在真实表面上渲染：背景之外应出现像素
        UiSurface surface(80, 30);
        auto* block = new WrappedText();
        block->Font = &face;
        block->Text = String("abcdefgh ijklmnop");
        block->DesiredWidth = 40;
        block->DesiredHeight = 40;
        surface.SetRoot(block);
        surface.Render();
        int painted = 0;
        for (SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            for (SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (surface.Frame().Row(y)[x] != 0xFF202020u) { ++painted; }
            }
        }
        CHECK(painted > 0);

        // 有系统字体时做一次冒烟：中文换行不应崩溃且确实画了东西
        auto systemFace = SystemFontFace::Load(String("SimHei"), 12.0f);
        if (systemFace.Get() != nullptr)
        {
            UiSurface cjkSurface(120, 80);
            cjkSurface.SetFontFace(systemFace.Get());
            auto* cjkBlock = new WrappedText();
            cjkBlock->Text = String("这是一段需要自动换行的中文文本 mixed English.");
            cjkBlock->Foreground = Drawing::Color::FromArgb(0xFFFFFFFFu);
            cjkSurface.SetRoot(cjkBlock);
            cjkSurface.Render();
            int cjkPainted = 0;
            for (SizeType y = 0; y < cjkSurface.Frame().Height(); ++y)
            {
                for (SizeType x = 0; x < cjkSurface.Frame().Width(); ++x)
                {
                    if (cjkSurface.Frame().Row(y)[x] != 0xFF202020u) { ++cjkPainted; }
                }
            }
            CHECK(cjkPainted > 0);
        }
    }
}
