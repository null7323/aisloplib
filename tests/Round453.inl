// ============================================================================
//  第 453 批：TextBox 水平滚动与光标可见
//  oracle：长文本超出视口时偏移按光标位置增长并钳制；Home/End、输入/退格、
//  撤销重做与鼠标定位都维持光标可见；短文本偏移恒为 0 且裁剪不改变输出。
// ============================================================================
#include "../ASL/Gui/Gui.h"

static void TestRound453()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体453 / 长文本 End 滚动");
    {
        UiSurface surface(60, 30);
        auto* box = new TextBox();
        box->Text = String("0123456789ABCDEFGHIJ");
        surface.SetRoot(box);
        surface.SetFocusedElement(box);
        surface.Render();

        const Int32 textWidth = GuiFontMetrics::MeasureWidth(box->Text.View(), 1);
        CHECK(box->ViewportWidth() == 52);          // 60 - 左右各 4
        CHECK(textWidth > box->ViewportWidth());
        CHECK(box->MaxScrollOffsetX() == textWidth + 1 - 52);
        CHECK(box->ScrollOffsetX == 0);

        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(box->CaretIndex() == box->Text.Length());
        CHECK(box->ScrollOffsetX == textWidth + 1 - 52);
        surface.Render();

        // 光标停在视口最右列（4 + 52 - 1 = 55），文本被裁剪到内框内
        CHECK(surface.Frame().Row(3)[55] == 0xFF000000u);
        CHECK(surface.Frame().Row(3)[56] == 0xFF202020u);

        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(box->ScrollOffsetX == 0);
        surface.Render();
        CHECK(surface.Frame().Row(3)[4] == 0xFF000000u);
    }

    CHECK_SECTION("本体453 / 输入与退格维持光标可见");
    {
        UiSurface surface(60, 30);
        auto* box = new TextBox();
        box->Text = String("abcdefghij");
        surface.SetRoot(box);
        surface.SetFocusedElement(box);
        surface.Render();

        box->SetCaretIndex(box->Text.Length());
        const Int32 before = box->ScrollOffsetX;
        CHECK(before > 0);
        CHECK(before == box->MaxScrollOffsetX());

        CHECK(surface.HandleKey(UiKey::None, 'X'));
        CHECK(box->Text.Length() == 11);
        CHECK(box->ScrollOffsetX > before);
        CHECK(box->ScrollOffsetX == box->MaxScrollOffsetX());

        CHECK(surface.HandleKey(UiKey::Backspace, '\0'));
        CHECK(box->Text.Length() == 10);
        CHECK(box->ScrollOffsetX == box->MaxScrollOffsetX());
        CHECK(box->ScrollOffsetX == before);

        CHECK(box->Undo());
        CHECK(box->Text.Length() == 11);
        CHECK(box->ScrollOffsetX == box->MaxScrollOffsetX());
        CHECK(box->Redo());
        CHECK(box->Text.Length() == 10);
    }

    CHECK_SECTION("本体453 / 短文本不滚动");
    {
        UiSurface surface(200, 30);
        auto* box = new TextBox();
        box->Text = String("abc");
        surface.SetRoot(box);
        surface.SetFocusedElement(box);
        surface.Render();

        CHECK(box->MaxScrollOffsetX() == 0);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(box->ScrollOffsetX == 0);
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(box->ScrollOffsetX == 0);

        // Home 后光标回到内框左端，短文本不产生任何滚动
        surface.Render();
        CHECK(surface.Frame().Row(3)[4] == 0xFF000000u);
    }

    CHECK_SECTION("本体453 / 滚动后鼠标定位");
    {
        UiSurface surface(60, 30);
        auto* box = new TextBox();
        box->Text = String("0123456789ABCDEFGHIJ");
        surface.SetRoot(box);
        surface.Render();

        box->SetCaretIndex(box->Text.Length());
        surface.Render();
        CHECK(box->ScrollOffsetX > 0);
        const Int32 offset = box->ScrollOffsetX;

        // 点击内框最左侧：映射到滚动偏移对应的字符，而不是第 0 个字符
        CHECK(surface.HandleMousePressed(4, 6, UiMouseButton::Left));
        CHECK(box->CaretIndex() > 0);
        const SizeType clicked = box->CaretIndex();
        const Int32 boundary =
            GuiFontMetrics::MeasureWidth(box->Text.View().SubView(0, clicked), 1);
        CHECK(boundary >= offset - 8 && boundary <= offset + 8);

        // 点击视口右端附近：插入点靠后
        CHECK(surface.HandleMousePressed(4 + box->ViewportWidth() - 2, 6,
                                         UiMouseButton::Left));
        CHECK(box->CaretIndex() > clicked);
    }
}
