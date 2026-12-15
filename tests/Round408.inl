// ============================================================================
//  第 408 批：多行文本编辑器
//  检查点：行数、插入/删除/换行、选区替换、Shift 选择、Home/End、上下移动保列、
//  复制/剪切/粘贴、只读、UTF-8 码点移动、鼠标定位插入点、选区与插入点像素。
// ============================================================================
#include "../ASL/Gui/GuiTextEditor.h"

namespace
{
    /// <summary>构造按键事件。</summary>
    ASL::Gui::KeyEventArgs MakeKey(ASL::Gui::UiKey key, char character = '\0',
                                  ASL::Gui::GuiModifierKeys modifiers = ASL::Gui::GuiModifierKeys::None)
    {
        ASL::Gui::KeyEventArgs args;
        args.Key = key;
        args.Character = character;
        args.Modifiers = modifiers;
        return args;
    }
}  // namespace

static void TestRound408()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体408 / 基本编辑");
    {
        TextEditor editor;
        editor.Text = String("hello\nworld");
        CHECK(editor.LineCount() == 2);

        editor.CaretIndex = 5;
        editor.InsertNewLine();
        CHECK(editor.Text == String("hello\n\nworld"));
        CHECK(editor.CaretIndex == 6);
        CHECK(editor.LineCount() == 3);

        editor.Text = String("abc");
        editor.CaretIndex = 3;
        editor.Backspace();
        CHECK(editor.Text == String("ab"));
        CHECK(editor.CaretIndex == 2);

        editor.CaretIndex = 0;
        editor.DeleteForward();
        CHECK(editor.Text == String("b"));
        CHECK(editor.CaretIndex == 0);

        editor.InsertText(StringView("XYZ"));
        CHECK(editor.Text == String("XYZb"));
        CHECK(editor.CaretIndex == 3);

        TextEditor readOnly;
        readOnly.Text = String("fixed");
        readOnly.IsReadOnly = true;
        readOnly.CaretIndex = 5;
        readOnly.InsertText(StringView("!"));
        readOnly.Backspace();
        CHECK(readOnly.Text == String("fixed"));
    }

    CHECK_SECTION("本体408 / 选区与替换");
    {
        TextEditor editor;
        editor.Text = String("0123456789");
        editor.CaretIndex = 2;
        editor.SelectionAnchor = 6;
        CHECK(editor.HasSelection());
        CHECK(editor.SelectionStart() == 2);
        CHECK(editor.SelectionEnd() == 6);
        CHECK(editor.SelectedText() == String("2345"));

        editor.InsertText(StringView("AB"));
        CHECK(editor.Text == String("01AB6789"));
        CHECK(editor.CaretIndex == 4);
        CHECK(!editor.HasSelection());

        // 反向选区同样正确
        editor.CaretIndex = 7;
        editor.SelectionAnchor = 4;
        CHECK(editor.SelectedText() == String("678"));

        editor.SelectAll();
        CHECK(editor.SelectedText() == String("01AB6789"));
        editor.ClearSelection();
        CHECK(!editor.HasSelection());
    }

    CHECK_SECTION("本体408 / 键盘导航");
    {
        TextEditor editor;
        editor.Text = String("abc\ndefgh\nij");

        editor.CaretIndex = 5;      // "defgh" 的 'd' 之后
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::Home)));
        CHECK(editor.CaretIndex == 4);
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::End)));
        CHECK(editor.CaretIndex == 9);

        // Shift+Left 建立选区
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::Left, '\0', GuiModifierKeys::Shift)));
        CHECK(editor.SelectionAnchor == 9);
        CHECK(editor.CaretIndex == 8);

        // Shift+Up 保持列位置（列 4）
        editor.CaretIndex = 9;
        editor.SelectionAnchor = -1;
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::Up)));
        CHECK(editor.CaretIndex == 3);   // "abc" 长度只有 3，夹到行尾

        // Ctrl+Home / Ctrl+End
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::Home, '\0', GuiModifierKeys::Control)));
        CHECK(editor.CaretIndex == 0);
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::End, '\0', GuiModifierKeys::Control)));
        CHECK(editor.CaretIndex == static_cast<Int32>(editor.Text.Length()));

        // Enter 换行，Backspace 删除换行
        editor.CaretIndex = 3;
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::Enter)));
        CHECK(editor.Text == String("abc\n\ndefgh\nij"));
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::Backspace)));
        CHECK(editor.Text == String("abc\ndefgh\nij"));

        // 字符输入
        editor.CaretIndex = 3;
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::None, 'X')));
        CHECK(editor.Text == String("abcX\ndefgh\nij"));
    }

    CHECK_SECTION("本体408 / 剪贴板");
    {
        TextEditor::ClipboardText = String();
        TextEditor editor;
        editor.Text = String("alpha beta");
        editor.CaretIndex = 0;
        editor.SelectionAnchor = 5;
        CHECK(editor.Copy());
        CHECK(TextEditor::ClipboardText == String("alpha"));

        CHECK(editor.Cut());
        CHECK(editor.Text == String(" beta"));
        CHECK(TextEditor::ClipboardText == String("alpha"));

        editor.CaretIndex = static_cast<Int32>(editor.Text.Length());
        CHECK(editor.Paste());
        CHECK(editor.Text == String(" betaalpha"));

        // 只读时不能剪切/粘贴
        editor.IsReadOnly = true;
        editor.SelectAll();
        CHECK(!editor.Cut());
        editor.CaretIndex = 0;
        CHECK(!editor.Paste());

        // Ctrl+C / Ctrl+V 走按键通道
        editor.IsReadOnly = false;
        editor.Text = String("xy");
        editor.CaretIndex = 0;
        editor.SelectionAnchor = 2;
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::None, 'c', GuiModifierKeys::Control)));
        CHECK(TextEditor::ClipboardText == String("xy"));
        editor.CaretIndex = 2;
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::None, 'v', GuiModifierKeys::Control)));
        CHECK(editor.Text == String("xyxy"));
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::None, 'a', GuiModifierKeys::Control)));
        CHECK(editor.HasSelection());
    }

    CHECK_SECTION("本体408 / UTF-8 码点边界");
    {
        TextEditor editor;
        editor.Text = String("中a文");
        CHECK(editor.OnKeyPressed(MakeKey(UiKey::End, '\0', GuiModifierKeys::Control)));
        CHECK(editor.CaretIndex == 7);      // 3 + 1 + 3
        editor.OnKeyPressed(MakeKey(UiKey::Left));
        CHECK(editor.CaretIndex == 4);      // 跳过 3 字节的「文」
        editor.OnKeyPressed(MakeKey(UiKey::Left));
        CHECK(editor.CaretIndex == 3);      // 跳过 1 字节的 'a'
        editor.OnKeyPressed(MakeKey(UiKey::Left));
        CHECK(editor.CaretIndex == 0);      // 跳过 3 字节的「中」
    }

    CHECK_SECTION("本体408 / 鼠标定位与绘制");
    {
        // 内嵌点阵：行高 10、字宽 6（GuiTextMeasure 对空字体的估算）
        UiSurface surface(200, 120);
        auto* editor = new TextEditor();
        editor->Text = String("abc\ndef");
        editor->DesiredWidth = 200;
        editor->DesiredHeight = 100;
        editor->Padding = 6;
        surface.SetRoot(editor);
        surface.Render();

        // 点第一行第 2 个字符附近（x = 6 + 12, y = 6 + 5）
        surface.HandleMousePressed(18, 11, UiMouseButton::Left);
        CHECK(editor->CaretIndex == 2);
        surface.HandleMouseReleased(18, 11, UiMouseButton::Left);

        // 点第二行行首（y = 6 + 10 + 5）
        surface.HandleMousePressed(6, 21, UiMouseButton::Left);
        CHECK(editor->CaretIndex == 4);
        surface.HandleMouseReleased(6, 21, UiMouseButton::Left);

        // 有焦点后应画出插入点：在插入点处出现前景色像素
        editor->Foreground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        surface.Render();
        bool caretFound = false;
        for (Int32 y = 16; y < 26; ++y)
        {
            for (Int32 x = 4; x < 10; ++x)
            {
                if (surface.Frame().Row(static_cast<SizeType>(y))[x] == 0xFFFFFFFFu)
                {
                    caretFound = true;
                }
            }
        }
        CHECK(caretFound);

        // 选区背景：Shift+Right 选择后应出现选区底色
        editor->SelectionBackground = Drawing::Color::FromArgb(0xFF00FF00u);
        editor->CaretIndex = 0;
        editor->SelectionAnchor = 3;
        surface.Render();
        bool selectionFound = false;
        for (Int32 y = 6; y < 16; ++y)
        {
            for (Int32 x = 6; x < 24; ++x)
            {
                if (surface.Frame().Row(static_cast<SizeType>(y))[x] == 0xFF00FF00u)
                {
                    selectionFound = true;
                }
            }
        }
        CHECK(selectionFound);
    }
}
