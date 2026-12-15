// ============================================================================
//  第 528 批：标签输入框 TagEditor
//  oracle：AddTag 的裁剪/去重/上限、Remove/Clear 回调、字符输入与回车/逗号
//  提交、退格删除（缓冲为空时删最后一个标签）、关闭叉命中、自动折行与着色。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiWidgets.h"

static void TestRound528()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto anyColorIn = [](UiSurface& surface, const UiRect& rect, UInt32 color)
    {
        const SizeType frameWidth = surface.Frame().Width();
        const SizeType frameHeight = surface.Frame().Height();
        for (Int32 y = rect.Y; y < rect.Y + rect.Height && y < static_cast<Int32>(frameHeight); ++y)
        {
            for (Int32 x = rect.X; x < rect.X + rect.Width && x < static_cast<Int32>(frameWidth); ++x)
            {
                if (x < 0 || y < 0) { continue; }
                if (surface.Frame().Row(y)[static_cast<SizeType>(x)] == color)
                {
                    return true;
                }
            }
        }
        return false;
    };

    CHECK_SECTION("本体528 / 标签集合");
    {
        TagEditor editor;
        Int32 changes = 0;
        editor.TagsChanged = [&changes](TagEditor&) { ++changes; };

        CHECK(editor.AddTag(String("  alpha  ")));
        CHECK(editor.Tags.Count() == 1);
        CHECK(editor.Tags[0] == String("alpha"));
        CHECK(!editor.AddTag(String("alpha")));     // 重复
        CHECK(!editor.AddTag(String("   ")));       // 空白
        CHECK(editor.AddTag(String("beta")));
        CHECK(editor.Contains(String("beta")));
        CHECK(changes == 2);

        editor.MaxTags = 2;
        CHECK(!editor.AddTag(String("gamma")));
        editor.MaxTags = 0;

        CHECK(editor.RemoveTag(0));
        CHECK(editor.Tags.Count() == 1);
        CHECK(!editor.RemoveTag(5));
        CHECK(editor.RemoveTag(0));
        CHECK(editor.Tags.IsEmpty());
        CHECK(changes == 4);

        editor.AddTag(String("x"));
        editor.ClearTags();
        CHECK(editor.Tags.IsEmpty());
        editor.ClearTags();                         // 空集合不重复通知
        CHECK(changes == 6);
    }

    CHECK_SECTION("本体528 / 键盘输入与提交");
    {
        TagEditor editor;
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::None, 'a'}));
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::None, 'b'}));
        CHECK(editor.Text == String("ab"));
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::Enter, '\0'}));
        CHECK(editor.Tags.Count() == 1);
        CHECK(editor.Tags[0] == String("ab"));
        CHECK(editor.Text.IsEmpty());

        // 逗号提交
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::None, 'c'}));
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::None, ','}));
        CHECK(editor.Tags.Count() == 2);
        CHECK(editor.Tags[1] == String("c"));

        // 退格：先删字符，再删标签
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::None, 'x'}));
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::None, 'y'}));
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::Backspace, '\0'}));
        CHECK(editor.Text == String("x"));
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::Backspace, '\0'}));
        CHECK(editor.Text.IsEmpty());
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::Backspace, '\0'}));
        CHECK(editor.Tags.Count() == 1);
        CHECK(editor.Tags[0] == String("ab"));

        // Esc 清空缓冲
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::None, 'z'}));
        CHECK(editor.OnKeyPressed(KeyEventArgs{UiKey::Escape, '\0'}));
        CHECK(editor.Text.IsEmpty());

        // 只读时忽略键盘
        editor.IsReadOnly = true;
        CHECK(!editor.OnKeyPressed(KeyEventArgs{UiKey::None, 'q'}));
        CHECK(editor.Text.IsEmpty());
    }

    CHECK_SECTION("本体528 / 关闭叉命中");
    {
        UiSurface surface(300, 120);
        auto* panel = new StackPanel();
        auto* editor = new TagEditor();
        editor->AddTag(String("one"));
        editor->AddTag(String("two"));
        panel->AddChild(editor);
        surface.SetRoot(panel);
        surface.Render();

        const UiRect close = editor->GetTagCloseRect(0);
        CHECK(close.Width == 12);
        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(close.X + close.Width / 2, close.Y + close.Height / 2);
        CHECK(editor->OnMousePressed(args));
        CHECK(editor->Tags.Count() == 1);
        CHECK(editor->Tags[0] == String("two"));
    }

    CHECK_SECTION("本体528 / 自动折行");
    {
        UiSurface surface(120, 200);
        auto* editor = new TagEditor();
        editor->AddTag(String("AAAAAAAA"));
        editor->AddTag(String("BBBBBBBB"));
        editor->AddTag(String("CCCCCCCC"));
        surface.SetRoot(editor);
        surface.Render();

        const UiRect first = editor->GetTagRect(0);
        const UiRect second = editor->GetTagRect(1);
        const UiRect third = editor->GetTagRect(2);
        CHECK(first.Width > 0);
        CHECK(second.Y > first.Y);      // 宽度不足：每个标签独占一行
        CHECK(third.Y > second.Y);
        CHECK(editor->GetTagRect(3).Width == 0);
        CHECK(editor->GetInputRect().Width >= 60);
        CHECK(editor->GetFinalRect().Height > TagEditor().TagHeight);
    }

    CHECK_SECTION("本体528 / 着色与占位");
    {
        UiSurface surface(300, 120);
        auto* panel = new StackPanel();
        auto* editor = new TagEditor();
        editor->TagBackground = Drawing::Color::FromArgb(0xFFFF8000u);
        editor->PlaceholderColor = Drawing::Color::FromArgb(0xFF00FF00u);
        panel->AddChild(editor);
        surface.SetRoot(panel);
        surface.Render();

        CHECK(anyColorIn(surface, editor->GetInputRect(), 0xFF00FF00u));
        editor->AddTag(String("tag"));
        surface.Render();
        CHECK(anyColorIn(surface, editor->GetTagRect(0), 0xFFFF8000u));
        // 输入字符后占位文本消失
        editor->OnKeyPressed(KeyEventArgs{UiKey::None, 'k'});
        surface.Render();
        CHECK(!anyColorIn(surface, editor->GetInputRect(), 0xFF00FF00u));

        editor->Foreground = Drawing::Color::FromArgb(0xFF0000FFu);
        editor->OnKeyPressed(KeyEventArgs{UiKey::None, 'k'});
        surface.Render();
        CHECK(anyColorIn(surface, editor->GetInputRect(), 0xFF0000FFu));
    }
}
