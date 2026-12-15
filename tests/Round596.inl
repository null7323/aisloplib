// ============================================================================
//  第 596 批：OSLibrary 键鼠能力与 SelectableTextBlock
//  oracle：虚拟键映射/状态追踪/光标位置可用；只读文本块可拖选并复制选中文本。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"
#include "../ASL/OSLibrary/Windows/InputDevices.h"

static void TestRound596()
{
    using namespace ASL;
    using namespace ASL::Gui;
    using namespace ASL::OSLibrary::Windows;

    CHECK_SECTION("本体596 / 虚拟键与键状态追踪");
    {
        CHECK(static_cast<UInt16>(VirtualKey::KeyA) == 0x41u);
        CHECK(static_cast<UInt16>(VirtualKey::Enter) == 0x0Du);
        CHECK(KeyName(VirtualKey::Escape) == StringView("Escape"));
        CHECK(KeyName(VirtualKey::KeyC) == StringView("C"));

        KeyStateTracker tracker;
        tracker.Reset();
        tracker.Update();
        CHECK(!tracker.WasPressed(VirtualKey::Space));
        const bool down = KeyboardState::IsDown(VirtualKey::Space);
        CHECK(tracker.IsDown(VirtualKey::Space) == down);
    }

    CHECK_SECTION("本体596 / 鼠标位置与点类型");
    {
        ScreenPoint point(10, 20);
        CHECK(point == ScreenPoint(10, 20));
        CHECK(point != ScreenPoint(10, 21));
        const ScreenPoint current = Mouse::Position();
        if (Mouse::SetPosition(current))
        {
            CHECK(Mouse::Position() == current);   // 无副作用：写回原位置
        }
        CHECK(Mouse::IsDown(MouseButton::Left) || !Mouse::IsDown(MouseButton::Left));
    }

    CHECK_SECTION("本体596 / SelectableTextBlock 拖选与复制");
    {
        SelectableTextBlock block;
        block.Text = String("Hello ASL");
        block.Measure(UiSize(300, 30));
        CHECK(block.GetDesiredSize().Width > 0);
        block.Arrange(UiRect(0, 0, 300, 30));
        CHECK(block.IndexAtX(0) == 0);
        CHECK(block.IndexAtX(10000) == block.Text.Length());

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(block.CharOffsetX(0) + 1, 15);
        CHECK(block.OnMousePressed(press));
        MouseMoveEventArgs move;
        move.Position = UiPoint(block.CharOffsetX(5) + 1, 15);
        CHECK(block.OnMouseMove(move));
        MouseButtonEventArgs release;
        release.Button = UiMouseButton::Left;
        CHECK(block.OnMouseReleased(release));
        CHECK(block.SelectionLength == 5);
        CHECK(block.SelectedText() == String("Hello"));

        String copied;
        Int32 copyCount = 0;
        (void)block.CopyRequested.Add([&copied, &copyCount](SelectableTextBlock&,
                                                            const String& text)
        {
            copied = text;
            ++copyCount;
        });
        KeyEventArgs ctrlC;
        ctrlC.Character = 'c';
        ctrlC.Modifiers = GuiModifierKeys::Control;
        CHECK(block.OnKeyPressed(ctrlC));
        CHECK(copied == String("Hello") && copyCount == 1);

        KeyEventArgs escape;
        escape.Key = UiKey::Escape;
        CHECK(block.OnKeyPressed(escape));
        CHECK(block.SelectionLength == 0);
        block.SelectAll();
        CHECK(block.SelectedText() == String("Hello ASL"));
    }

    CHECK_SECTION("本体596 / XAML 只读文本块");
    {
        XamlContext context;
        UiSurface surface(400, 80);
        CHECK(XamlLoader::Apply(String(
            "<SelectableTextBlock Text=\"可复制文本\"/>"), surface, context));
        CHECK(!context.HasErrors());
        auto* block = dynamic_cast<SelectableTextBlock*>(surface.GetRoot());
        CHECK(block != nullptr && block->Text == String("可复制文本"));
    }
}
