// ============================================================================
//  第 423 批：富文本超链接
//  oracle：链接片段使用链接色/下划线；LinkAt 只命中链接字形；点击只对链接
//  触发 LinkClicked，普通文本不消费事件。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiTextMore.h"

namespace
{
    ASL::Int32 CountColor(ASL::Gui::UiSurface& surface, ASL::UInt32 color)
    {
        ASL::Int32 count = 0;
        for (ASL::SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            const ASL::UInt32* row = surface.Frame().Row(y);
            for (ASL::SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (row[x] == color) { ++count; }
            }
        }
        return count;
    }
}  // namespace

static void TestRound423()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体423 / 链接渲染与命中");
    {
        UiSurface surface(240, 40);
        auto* rich = new RichTextBlock();
        rich->Foreground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        rich->LinkColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        rich->AddRun(String("Go "), Drawing::Color::Empty);
        rich->AddLinkRun(String("here"), String("https://example.com"));
        rich->AddRun(String(" now"), Drawing::Color::Empty);
        Int32 clicks = 0;
        String lastLink;
        rich->LinkClicked = [&clicks, &lastLink](const String& link)
        {
            ++clicks;
            lastLink = link;
        };
        surface.SetRoot(rich);
        surface.Render();

        CHECK(CountColor(surface, 0xFF4F8CFFu) > 5);    // 链接色
        CHECK(CountColor(surface, 0xFFFFFFFFu) > 5);    // 普通文本色

        const Int32 linkX = GuiFontMetrics::MeasureWidth(StringView("Go ")) + 2;
        CHECK(rich->LinkAt(UiPoint(linkX, 5)) == String("https://example.com"));
        CHECK(rich->LinkAt(UiPoint(2, 5)).IsEmpty());

        CHECK(surface.HandleMousePressed(linkX, 5, UiMouseButton::Left));
        CHECK(clicks == 1);
        CHECK(lastLink == String("https://example.com"));

        CHECK(!surface.HandleMousePressed(2, 5, UiMouseButton::Left));
        CHECK(clicks == 1);
    }

    CHECK_SECTION("本体423 / 换行链接仍可命中");
    {
        UiSurface surface(80, 120);
        auto* rich = new RichTextBlock();
        rich->Foreground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        rich->LinkColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        rich->Wrap = true;
        rich->AddLinkRun(String("a-long-link-target"), String("wrapped"));
        surface.SetRoot(rich);
        surface.Render();

        // 第一行第一个字形必定属于链接。
        CHECK(rich->LinkAt(UiPoint(1, 5)) == String("wrapped"));
        // 远低于内容高度处不命中。
        CHECK(rich->LinkAt(UiPoint(1, 110)).IsEmpty());
    }
}
