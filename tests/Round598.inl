// ============================================================================
//  第 598 批：ContentDialog 隐藏按钮修复、文本命中优化、窗口管理 API
//  oracle：隐藏主按钮时次按钮占据首个可见槽位；IndexAtX 与 CharOffsetX 一致；
//  窗口枚举/查询 API 不崩溃且对无效句柄安全。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"
#include "../ASL/OSLibrary/OSLibrary.h"

static void TestRound598()
{
    using namespace ASL;
    using namespace ASL::Gui;
    using namespace ASL::OSLibrary::Windows;

    CHECK_SECTION("本体598 / 隐藏主按钮时的槽位与结果");
    {
        ContentDialog dialog;
        dialog.PrimaryButtonText = String();
        dialog.SecondaryButtonText = String("取消");
        dialog.CloseButtonText = String("关闭");
        dialog.Arrange(UiRect(0, 0, 500, 300));
        dialog.Show();
        const UiRect first = dialog.ButtonRect(0);
        CHECK(first.Width > 0);

        Int32 secondaryCount = 0;
        ContentDialog::DialogResult closed = ContentDialog::DialogResult::None;
        (void)dialog.SecondaryButtonClick.Add([&secondaryCount](ContentDialog&)
        { ++secondaryCount; });
        (void)dialog.Closed.Add([&closed](ContentDialog&, ContentDialog::DialogResult r)
        { closed = r; });

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(first.X + 2, first.Y + 2);
        CHECK(dialog.OnMousePressed(press));
        CHECK(secondaryCount == 1);
        CHECK(closed == ContentDialog::DialogResult::Secondary);
        CHECK(!dialog.IsOpen);

        // 只剩关闭按钮时，Enter 不应该触发主按钮回调
        dialog.PrimaryButtonText = String();
        dialog.SecondaryButtonText = String();
        dialog.Show();
        KeyEventArgs enter;
        enter.Key = UiKey::Enter;
        CHECK(dialog.OnKeyPressed(enter));
        CHECK(closed == ContentDialog::DialogResult::Close);
    }

    CHECK_SECTION("本体598 / SelectableTextBlock 命中一致性");
    {
        SelectableTextBlock block;
        block.Text = String("Hello ASL 中文");
        block.Measure(UiSize(400, 30));
        block.Arrange(UiRect(0, 0, 400, 30));
        for (SizeType index = 0; index <= block.Text.Length(); ++index)
        {
            const Int32 offset = block.CharOffsetX(index);
            CHECK(block.IndexAtX(offset) == index);
            if (index > 0)
            {
                CHECK(block.IndexAtX(offset - 1) == index - 1);
            }
        }
    }

    CHECK_SECTION("本体598 / 窗口查询 API");
    {
        const WindowHandle invalid;
        CHECK(!invalid.IsValid());
        CHECK(Windowing::GetTitle(invalid).IsEmpty());
        CHECK(Windowing::GetClassName(invalid).IsEmpty());
        CHECK(!Windowing::IsVisible(invalid));
        CHECK(Windowing::GetRect(invalid).Width == 0);
        CHECK(Windowing::FindByTitle(StringView("__no_such_window__")).IsValid() == false);

        const auto windows = Windowing::EnumerateTopLevel();
        for (const WindowInfo& info : windows)
        {
            CHECK(info.Handle.IsValid());
            CHECK(Windowing::GetRect(info.Handle).Width >= 0);
        }
        const WindowHandle foreground = Windowing::Foreground();
        (void)Windowing::SetForeground(foreground);   // 不强制改变焦点
        CHECK(true);
    }
}
